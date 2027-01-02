/* QTranslate-style instant translation module for sniplite.
 *
 * Daemon side:
 *   - Optional WH_KEYBOARD_LL hook for Double-Ctrl (QTranslate's classic trigger)
 *   - Optional WH_MOUSE_LL hook + floating non-activating Q-badge for Mouse Mode
 *   - Safe selection grab via SendInput(Ctrl+C) with clipboard backup/restore
 *   - Pipe + file mapping dispatch to the short-lived helper (`sniplite.exe --translate`)
 *
 * Helper side (`sniplite.exe --translate`):
 *   - Zero-CRT WinHTTP HTTPS client (loaded lazily from System32)
 *   - Multi-provider translation: Google Translate (translation + phonetics + dictionary,
 *     with automatic mirror fallback & auto-swap) and MyMemory
 *   - Google TTS speech playback via lazily loaded winmm.dll (MCI)
 *   - Floating Popup window (Copy, Replace, Listen, Pin to screen, Swap, Expand, Pin popup)
 *   - QTranslate-style 2-pane Main Translator window (auto-translate debounce, Listen src/dst,
 *     Copy, Pin, Clear, Always-on-top, Light/Dark theme) */
#include "translate.h"
#include "dict.h"
#include "draw.h"
#include "image.h"
#include "lang.h"
#include "overlay.h"
#include "resource.h"
#include <dwmapi.h>
#include <math.h>
#include <winhttp.h>
#include <windowsx.h>

#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#endif
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef EM_SETCUEBANNER
#define EM_SETCUEBANNER 0x1501
#endif

/* ---- Shared language table --------------------------------------------------------- */

static const TransLang kTransLangs[] = {
    {L"vi",    S_TR_LANG_VI},
    {L"en",    S_TR_LANG_EN},
    {L"zh-CN", S_TR_LANG_ZH_CN},
    {L"zh-TW", S_TR_LANG_ZH_TW},
    {L"ja",    S_TR_LANG_JA},
    {L"ko",    S_TR_LANG_KO},
    {L"fr",    S_TR_LANG_FR},
    {L"de",    S_TR_LANG_DE},
    {L"es",    S_TR_LANG_ES},
    {L"ru",    S_TR_LANG_RU},
    {L"th",    S_TR_LANG_TH},
    {L"id",    S_TR_LANG_ID},
    {L"pt",    S_TR_LANG_PT},
    {L"it",    S_TR_LANG_IT},
};

int trans_lang_count(void) { return COUNTOF(kTransLangs); }
const TransLang *trans_lang_at(int i) { return &kTransLangs[CLAMPI(i, 0, COUNTOF(kTransLangs) - 1)]; }

static bool lang_same(const WCHAR *a, const WCHAR *b)
{
    if (!a || !b || !*a || !*b)
        return false;
    if (arg_eq(a, b))
        return true;
    /* Compare primary subtag (e.g. "en" vs "en-US", keeping "zh-CN" != "zh-TW") */
    const WCHAR *da = wcschr(a, L'-'), *db = wcschr(b, L'-');
    int la = da ? (int)(da - a) : lstrlenW(a);
    int lb = db ? (int)(db - b) : lstrlenW(b);
    if (la != lb || CompareStringOrdinal(a, la, b, lb, TRUE) != CSTR_EQUAL)
        return false;
    if (la == 2 && CompareStringOrdinal(a, 2, L"zh", 2, TRUE) == CSTR_EQUAL)
        return (!da || !db); /* "zh" matches either, "zh-CN" != "zh-TW" */
    return true;
}

int trans_lang_find(const WCHAR *code)
{
    if (!code || !*code)
        return -1;
    for (int i = 0; i < COUNTOF(kTransLangs); i++)
        if (arg_eq(code, kTransLangs[i].code))
            return i;
    for (int i = 0; i < COUNTOF(kTransLangs); i++)
        if (lang_same(code, kTransLangs[i].code))
            return i;
    return -1;
}

/* ---- Wire protocol between daemon and helper --------------------------------------- */

enum {
    TR_OP_POPUP = 1,
    TR_OP_WINDOW = 2,
    TR_OP_RELOAD = 3,
    TR_OP_CLOSE = 4,
    TR_OP_DICT = 5,
    TR_OP_DICT_RELEASE = 6,
};

typedef struct {
    uint32_t op;
    int32_t x, y;
    uint32_t chars;
    uint64_t map;
    uint64_t target;
} TransWire;

/* ====================================================================================
 *  DAEMON SIDE: Hooks (Double-Ctrl, Mouse Mode), Floating Q-Icon, Selection Grab, IPC
 * ==================================================================================== */

#define ICON_CLASS L"sniplite.trans.icon"
#define TIMER_ICON_HIDE 1

static struct {
    HINSTANCE inst;
    HWND daemon;
    Config cfg;
    bool aside;
    HHOOK kb_hook;
    HHOOK ms_hook;
    /* Double-Ctrl hook state */
    bool ctrl_down;
    bool ctrl_clean;
    DWORD last_ctrl_up;
    int ctrl_taps;
    /* Mouse mode hook state */
    bool ms_down;
    POINT ms_down_pt;
    DWORD ms_down_tick;
    POINT ms_last_up_pt;
    DWORD ms_last_up_tick;
    /* Floating Mouse Mode icon */
    HWND icon_hwnd;
    bool icon_hover;
    float icon_s;
    /* Selection grab guard */
    volatile LONG grab_busy;
    /* Helper process */
    SRWLOCK lock;
    HANDLE proc;
    HANDLE pipe;
} TD;

static int iabs32(int v) { return v < 0 ? -v : v; }

static void icon_hide(void)
{
    if (TD.icon_hwnd && IsWindowVisible(TD.icon_hwnd)) {
        KillTimer(TD.icon_hwnd, TIMER_ICON_HIDE);
        ShowWindow(TD.icon_hwnd, SW_HIDE);
        TD.icon_hover = false;
    }
}

static LRESULT CALLBACK kb_hook_proc(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && !TD.aside && !ov_active()) {
        const KBDLLHOOKSTRUCT *kb = (const KBDLLHOOKSTRUCT *)lp;
        if (!(kb->flags & LLKHF_INJECTED)) {
            bool is_ctrl = (kb->vkCode == VK_LCONTROL || kb->vkCode == VK_RCONTROL);
            if (wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN) {
                if (is_ctrl) {
                    if (!TD.ctrl_down) {
                        TD.ctrl_down = true;
                        TD.ctrl_clean = true;
                    }
                } else {
                    TD.ctrl_clean = false;
                    TD.ctrl_taps = 0;
                    if (TD.icon_hwnd && IsWindowVisible(TD.icon_hwnd))
                        PostMessageW(TD.daemon, WM_APP_TRANS_MOUSE, 0, 0);
                }
            } else if (wp == WM_KEYUP || wp == WM_SYSKEYUP) {
                if (is_ctrl) {
                    if (TD.ctrl_down && TD.ctrl_clean) {
                        DWORD now = GetTickCount();
                        if (TD.ctrl_taps == 1 && (now - TD.last_ctrl_up) <= 400) {
                            TD.ctrl_taps = 0;
                            PostMessageW(TD.daemon, WM_APP_TRANS_TRIGGER, TR_MODE_POPUP, 0);
                        } else {
                            TD.ctrl_taps = 1;
                            TD.last_ctrl_up = now;
                        }
                    } else {
                        TD.ctrl_taps = 0;
                    }
                    TD.ctrl_down = false;
                    TD.ctrl_clean = false;
                }
            }
        }
    }
    return CallNextHookEx(TD.kb_hook, code, wp, lp);
}

static LRESULT CALLBACK ms_hook_proc(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && !TD.aside && !ov_active()) {
        const MSLLHOOKSTRUCT *ms = (const MSLLHOOKSTRUCT *)lp;
        if (!(ms->flags & LLMHF_INJECTED)) {
            POINT pt = ms->pt;
            if (wp == WM_LBUTTONDOWN) {
                bool on_icon = false;
                if (TD.icon_hwnd && IsWindowVisible(TD.icon_hwnd)) {
                    RECT ir;
                    if (GetWindowRect(TD.icon_hwnd, &ir) && PtInRect(&ir, pt))
                        on_icon = true;
                    else
                        PostMessageW(TD.daemon, WM_APP_TRANS_MOUSE, 0, 0);
                }
                if (!on_icon) {
                    TD.ms_down = true;
                    TD.ms_down_pt = pt;
                    TD.ms_down_tick = GetTickCount();
                }
            } else if (wp == WM_LBUTTONUP) {
                if (TD.ms_down) {
                    TD.ms_down = false;
                    DWORD now = GetTickCount();
                    int dx = iabs32(pt.x - TD.ms_down_pt.x);
                    int dy = iabs32(pt.y - TD.ms_down_pt.y);
                    bool dragged = (dx >= 12 && dy <= 420 && (now - TD.ms_down_tick) < 5000);
                    bool dbl = (now - TD.ms_last_up_tick <= GetDoubleClickTime()) &&
                               iabs32(pt.x - TD.ms_last_up_pt.x) <= 6 &&
                               iabs32(pt.y - TD.ms_last_up_pt.y) <= 6;
                    TD.ms_last_up_tick = now;
                    TD.ms_last_up_pt = pt;
                    if (dragged || dbl)
                        PostMessageW(TD.daemon, WM_APP_TRANS_MOUSE, 1, MAKELPARAM((short)pt.x, (short)pt.y));
                }
            } else if (wp == WM_RBUTTONDOWN || wp == WM_MOUSEWHEEL || wp == WM_MBUTTONDOWN) {
                if (TD.icon_hwnd && IsWindowVisible(TD.icon_hwnd))
                    PostMessageW(TD.daemon, WM_APP_TRANS_MOUSE, 0, 0);
            }
        }
    }
    return CallNextHookEx(TD.ms_hook, code, wp, lp);
}

static void icon_paint(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT rc;
    GetClientRect(h, &rc);
    int w = rc.right, hgt = rc.bottom;
    Img im;
    if (img_create(&im, w, hgt)) {
        Surf s = surf_img(&im, 0, 0);
        uint32_t bg = TD.icon_hover ? 0x0D6EFD : 0x1A8CFF;
        d_fill(&s, rc, bg);
        d_frame(&s, rc, 1, 0x0B5ED7);
        int fsz = MAXI(12, (int)lroundf(14.f * TD.icon_s));
        HFONT f = CreateFontW(-fsz, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                              CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, T(FONT));
        HGDIOBJ of = SelectObject(im.dc, f);
        SetBkMode(im.dc, TRANSPARENT);
        SetTextColor(im.dc, RGB(255, 255, 255));
        DrawTextW(im.dc, L"Q", 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(im.dc, of);
        DeleteObject(f);
        GdiFlush();
        BitBlt(dc, 0, 0, w, hgt, im.dc, 0, 0, SRCCOPY);
        img_destroy(&im);
    }
    EndPaint(h, &ps);
}

static LRESULT CALLBACK icon_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE; /* keep focus and text selection intact in target app */
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        icon_paint(h);
        return 0;
    case WM_MOUSEMOVE:
        if (!TD.icon_hover) {
            TD.icon_hover = true;
            InvalidateRect(h, NULL, FALSE);
            SetTimer(h, TIMER_ICON_HIDE, 4000, NULL);
            TRACKMOUSEEVENT tme = {sizeof tme, TME_LEAVE, h, 0};
            TrackMouseEvent(&tme);
        }
        return 0;
    case WM_MOUSELEAVE:
        TD.icon_hover = false;
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_LBUTTONUP:
        icon_hide();
        trans_trigger(TR_MODE_POPUP);
        return 0;
    case WM_TIMER:
        if (wp == TIMER_ICON_HIDE)
            icon_hide();
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

void trans_mouse_event(WPARAM wp, LPARAM lp)
{
    if (wp == 0) {
        icon_hide();
        return;
    }
    if (!TD.cfg.trans_mouse_mode || TD.aside || ov_active())
        return;
    POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
    HWND under = WindowFromPoint(pt);
    if (!under)
        return;
    DWORD pid = 0;
    GetWindowThreadProcessId(under, &pid);
    if (pid == GetCurrentProcessId())
        return;
    WCHAR cls[64] = L"";
    GetClassNameW(under, cls, COUNTOF(cls));
    if (!wcsncmp(cls, L"sniplite.", 9))
        return;
    HWND root = GetAncestor(under, GA_ROOT);
    if (root) {
        GetClassNameW(root, cls, COUNTOF(cls));
        if (!lstrcmpW(cls, L"Progman") || !lstrcmpW(cls, L"WorkerW") ||
            !lstrcmpW(cls, L"Shell_TrayWnd") || !lstrcmpW(cls, L"Shell_SecondaryTrayWnd") ||
            !wcsncmp(cls, L"sniplite.", 9))
            return;
    }
    /* Only show when clicking in client area, never on titlebar/borders/scrollbars */
    DWORD_PTR ht = 0;
    if (!SendMessageTimeoutW(under, WM_NCHITTEST, 0, MAKELPARAM(pt.x, pt.y), SMTO_ABORTIFHUNG, 50, &ht) ||
        ht != HTCLIENT)
        return;
    if (!TD.icon_hwnd) {
        WNDCLASSW wc = {0};
        wc.lpfnWndProc = icon_proc;
        wc.hInstance = TD.inst;
        wc.hCursor = LoadCursorW(NULL, IDC_HAND);
        wc.lpszClassName = ICON_CLASS;
        RegisterClassW(&wc);
        TD.icon_hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED,
                                       ICON_CLASS, L"sniplite", WS_POPUP, 0, 0, 28, 28, NULL, NULL, TD.inst, NULL);
        if (!TD.icon_hwnd)
            return;
        int round = 2;
        DwmSetWindowAttribute(TD.icon_hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &round, sizeof round);
        SetWindowDisplayAffinity(TD.icon_hwnd, 0x11);
        SetLayeredWindowAttributes(TD.icon_hwnd, 0, 240, LWA_ALPHA);
    }
    TD.icon_s = dpi_scale_at(pt);
    int sz = MAXI(24, (int)lroundf(26.f * TD.icon_s));
    int off = (int)lroundf(14.f * TD.icon_s);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
    int x = CLAMPI(pt.x + off, mi.rcWork.left + 4, MAXI(mi.rcWork.left + 4, mi.rcWork.right - sz - 4));
    int y = CLAMPI(pt.y + off, mi.rcWork.top + 4, MAXI(mi.rcWork.top + 4, mi.rcWork.bottom - sz - 4));
    TD.icon_hover = false;
    SetWindowPos(TD.icon_hwnd, HWND_TOPMOST, x, y, sz, sz, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(TD.icon_hwnd, NULL, FALSE);
    SetTimer(TD.icon_hwnd, TIMER_ICON_HIDE, 3500, NULL);
}

/* ---- Daemon -> Helper pipe ---- */

static void trans_helper_drop(void)
{
    if (TD.proc) {
        CloseHandle(TD.proc);
        CloseHandle(TD.pipe);
        TD.proc = TD.pipe = NULL;
    }
}

static bool trans_helper_start(void)
{
    if (TD.proc && WaitForSingleObject(TD.proc, 0) == WAIT_TIMEOUT)
        return true;
    trans_helper_drop();
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE rd = NULL, wr = NULL;
    WCHAR exe[MAX_PATH * 2];
    if (!GetModuleFileNameW(NULL, exe, COUNTOF(exe)) || !CreatePipe(&rd, &wr, &sa, 0))
        return false;
    Str cmd = {0};
    str_add_quoted(&cmd, exe);
    str_add(&cmd, L" --translate");
    STARTUPINFOW si = {sizeof si};
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_FORCEOFFFEEDBACK;
    si.hStdInput = rd;
    PROCESS_INFORMATION pi;
    AllowSetForegroundWindow(ASFW_ANY);
    bool ok = cmd.p && spawn_inheriting(exe, cmd.p, &si, &rd, 1, &pi);
    str_free(&cmd);
    CloseHandle(rd);
    if (!ok) {
        CloseHandle(wr);
        return false;
    }
    CloseHandle(pi.hThread);
    TD.proc = pi.hProcess;
    TD.pipe = wr;
    return true;
}

static bool trans_send(uint32_t op, const WCHAR *text, POINT at, HWND target_wnd)
{
    TransWire wire = {op, at.x, at.y, 0, 0, (uint64_t)(UINT_PTR)target_wnd};
    HANDLE map = NULL;
    if (text && *text) {
        int len = lstrlenW(text);
        if (len > 32000)
            len = 32000;
        wire.chars = (uint32_t)len;
        size_t bytes = ((size_t)len + 1) * sizeof(WCHAR);
        map = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, (DWORD)bytes, NULL);
        WCHAR *view = map ? MapViewOfFile(map, FILE_MAP_WRITE, 0, 0, bytes) : NULL;
        if (!view) {
            if (map)
                CloseHandle(map);
            return false;
        }
        memcpy(view, text, (size_t)len * sizeof(WCHAR));
        view[len] = 0;
        UnmapViewOfFile(view);
    }
    bool ok = false;
    bool need_start = (op == TR_OP_POPUP || op == TR_OP_WINDOW || op == TR_OP_DICT);
    AcquireSRWLockExclusive(&TD.lock);
    for (int attempt = 0; attempt < 2 && !ok; attempt++) {
        if (!need_start ? !TD.proc : !trans_helper_start())
            break;
        HANDLE theirs = NULL;
        DWORD wrote = 0;
        if (map && !DuplicateHandle(GetCurrentProcess(), map, TD.proc, &theirs, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
            trans_helper_drop();
            continue;
        }
        wire.map = (uint64_t)(UINT_PTR)theirs;
        AllowSetForegroundWindow(GetProcessId(TD.proc));
        ok = WriteFile(TD.pipe, &wire, sizeof wire, &wrote, NULL) && wrote == sizeof wire;
        if (!ok)
            trans_helper_drop();
    }
    ReleaseSRWLockExclusive(&TD.lock);
    if (map)
        CloseHandle(map);
    return ok;
}

/* ---- Selection grabber (worker thread) ---- */

static bool clip_open_retry(void)
{
    for (int i = 0; i < 8; i++) {
        if (OpenClipboard(NULL))
            return true;
        Sleep(10);
    }
    return false;
}

static WCHAR *clip_read_text(void)
{
    WCHAR *res = NULL;
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !clip_open_retry())
        return NULL;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (h) {
        const WCHAR *p = GlobalLock(h);
        if (p) {
            res = wcs_dup(p, -1);
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return res;
}

static void clip_restore_raw(UINT fmt, const void *data, size_t size)
{
    if (!fmt || !data || !size)
        return;
    if (!clip_open_retry())
        return;
    EmptyClipboard();
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, size);
    if (g) {
        void *p = GlobalLock(g);
        if (p) {
            memcpy(p, data, size);
            GlobalUnlock(g);
            if (!SetClipboardData(fmt, g))
                GlobalFree(g);
        } else {
            GlobalFree(g);
        }
    }
    CloseClipboard();
}

static void send_key(WORD vk, bool up)
{
    INPUT in = {0};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
    SendInput(1, &in, sizeof in);
}

static void send_ctrl_key(WORD vk)
{
    /* Release Shift / Alt / Win if still logically held, then press Ctrl+<vk> */
    if (GetAsyncKeyState(VK_SHIFT) < 0) {
        send_key(VK_LSHIFT, true);
        send_key(VK_RSHIFT, true);
    }
    if (GetAsyncKeyState(VK_MENU) < 0) {
        send_key(VK_LMENU, true);
        send_key(VK_RMENU, true);
    }
    if (GetAsyncKeyState(VK_LWIN) < 0)
        send_key(VK_LWIN, true);
    if (GetAsyncKeyState(VK_RWIN) < 0)
        send_key(VK_RWIN, true);
    INPUT in[4] = {0};
    in[0].type = INPUT_KEYBOARD; in[0].ki.wVk = VK_CONTROL;
    in[1].type = INPUT_KEYBOARD; in[1].ki.wVk = vk;
    in[2].type = INPUT_KEYBOARD; in[2].ki.wVk = vk;         in[2].ki.dwFlags = KEYEVENTF_KEYUP;
    in[3].type = INPUT_KEYBOARD; in[3].ki.wVk = VK_CONTROL; in[3].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(4, in, sizeof in[0]);
}

static bool wcs_is_space(WCHAR c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; }

static WCHAR *trim_dup(const WCHAR *s)
{
    if (!s)
        return NULL;
    while (*s && wcs_is_space(*s))
        s++;
    int n = lstrlenW(s);
    while (n > 0 && wcs_is_space(s[n - 1]))
        n--;
    return n > 0 ? wcs_dup(s, n) : NULL;
}

typedef struct {
    int mode;
    POINT at;
    HWND target;
    UINT hk_vk;
} GrabJob;

static DWORD WINAPI grab_thread(void *arg)
{
    GrabJob *j = arg;
    /* Wait briefly for user to lift hotkey keys (Shift, Alt, Win, Q) so Ctrl+C lands cleanly */
    for (int i = 0; i < 16; i++) {
        bool down = (GetAsyncKeyState(VK_SHIFT) < 0) || (GetAsyncKeyState(VK_MENU) < 0) ||
                    (GetAsyncKeyState(VK_LWIN) < 0) || (GetAsyncKeyState(VK_RWIN) < 0) ||
                    (j->hk_vk && GetAsyncKeyState((int)j->hk_vk) < 0);
        if (!down)
            break;
        Sleep(15);
    }

    /* Backup current clipboard format (text / DIB / file list up to 16 MB) */
    UINT bak_fmt = 0;
    void *bak_data = NULL;
    size_t bak_size = 0;
    WCHAR *bak_text = NULL;
    if (clip_open_retry()) {
        static const UINT kFmts[] = {CF_UNICODETEXT, CF_HDROP, CF_DIB};
        for (int i = 0; i < COUNTOF(kFmts); i++) {
            if (IsClipboardFormatAvailable(kFmts[i])) {
                HANDLE h = GetClipboardData(kFmts[i]);
                SIZE_T sz = h ? GlobalSize(h) : 0;
                if (sz > 0 && sz <= (16u << 20)) {
                    void *src = GlobalLock(h);
                    if (src) {
                        bak_data = mem_alloc(sz);
                        if (bak_data) {
                            memcpy(bak_data, src, sz);
                            bak_fmt = kFmts[i];
                            bak_size = sz;
                            if (bak_fmt == CF_UNICODETEXT)
                                bak_text = trim_dup((const WCHAR *)bak_data);
                        }
                        GlobalUnlock(h);
                    }
                }
                break;
            }
        }
        CloseClipboard();
    }

    DWORD seq0 = GetClipboardSequenceNumber();
    send_ctrl_key('C');
    bool changed = false;
    for (int i = 0; i < 16; i++) {
        Sleep(15);
        if (GetClipboardSequenceNumber() != seq0) {
            changed = true;
            break;
        }
    }

    WCHAR *sel = NULL;
    if (changed) {
        WCHAR *raw = clip_read_text();
        sel = trim_dup(raw);
        mem_free(raw);
        if (bak_fmt)
            clip_restore_raw(bak_fmt, bak_data, bak_size);
    }

    if (sel) {
        uint32_t op = j->mode == TR_MODE_WINDOW ? TR_OP_WINDOW : j->mode == TR_MODE_DICT ? TR_OP_DICT : TR_OP_POPUP;
        trans_send(op, sel, j->at, j->target);
    } else if (j->mode == TR_MODE_DICT) {
        trans_send(TR_OP_DICT, bak_text && lstrlenW(bak_text) <= 64 && !wcschr(bak_text, L'\n') ? bak_text : L"", j->at, NULL);
    } else if (j->mode == TR_MODE_POPUP && bak_text) {
        /* Nothing newly selected: fall back to text already in clipboard */
        trans_send(TR_OP_POPUP, bak_text, j->at, NULL);
    } else {
        /* Open main translator window ready for typing */
        trans_send(TR_OP_WINDOW, L"", j->at, NULL);
    }

    mem_free(sel);
    mem_free(bak_text);
    mem_free(bak_data);
    mem_free(j);
    InterlockedExchange(&TD.grab_busy, 0);
    return 0;
}

void trans_init(HINSTANCE inst, HWND daemon)
{
    TD.inst = inst;
    TD.daemon = daemon;
    InitializeSRWLock(&TD.lock);
}

static void hooks_sync(void)
{
    bool want_kb = TD.cfg.trans_double_ctrl;
    bool want_ms = TD.cfg.trans_mouse_mode;
    if (want_kb && !TD.kb_hook)
        TD.kb_hook = SetWindowsHookExW(WH_KEYBOARD_LL, kb_hook_proc, TD.inst, 0);
    else if (!want_kb && TD.kb_hook) {
        UnhookWindowsHookEx(TD.kb_hook);
        TD.kb_hook = NULL;
    }
    if (want_ms && !TD.ms_hook)
        TD.ms_hook = SetWindowsHookExW(WH_MOUSE_LL, ms_hook_proc, TD.inst, 0);
    else if (!want_ms && TD.ms_hook) {
        UnhookWindowsHookEx(TD.ms_hook);
        TD.ms_hook = NULL;
        icon_hide();
    }
}

void trans_apply(const Config *cfg)
{
    TD.cfg = *cfg;
    hooks_sync();
    POINT z = {0, 0};
    trans_send(TR_OP_RELOAD, NULL, z, NULL);
}

void trans_set_aside(bool aside)
{
    TD.aside = aside;
    if (aside)
        icon_hide();
}

void trans_shutdown(void)
{
    if (TD.kb_hook) {
        UnhookWindowsHookEx(TD.kb_hook);
        TD.kb_hook = NULL;
    }
    if (TD.ms_hook) {
        UnhookWindowsHookEx(TD.ms_hook);
        TD.ms_hook = NULL;
    }
    if (TD.icon_hwnd) {
        DestroyWindow(TD.icon_hwnd);
        TD.icon_hwnd = NULL;
    }
    POINT z = {0, 0};
    trans_send(TR_OP_CLOSE, NULL, z, NULL);
    AcquireSRWLockExclusive(&TD.lock);
    trans_helper_drop();
    ReleaseSRWLockExclusive(&TD.lock);
}

void trans_trigger(int mode)
{
    if (ov_active())
        return;
    icon_hide();
    if (InterlockedCompareExchange(&TD.grab_busy, 1, 0) != 0)
        return;
    GrabJob *j = mem_alloc(sizeof *j);
    if (!j) {
        InterlockedExchange(&TD.grab_busy, 0);
        return;
    }
    j->mode = mode;
    GetCursorPos(&j->at);
    j->target = GetForegroundWindow();
    j->hk_vk = mode == TR_MODE_WINDOW ? TD.cfg.vk[HK_TRANS_WIN]
             : mode == TR_MODE_DICT   ? TD.cfg.vk[HK_DICT]
                                      : TD.cfg.vk[HK_TRANS_POPUP];
    HANDLE th = CreateThread(NULL, 0, grab_thread, j, 0, NULL);
    if (th)
        CloseHandle(th);
    else {
        mem_free(j);
        InterlockedExchange(&TD.grab_busy, 0);
    }
}

void trans_text(int mode, const WCHAR *text, POINT at, HWND target_wnd)
{
    icon_hide();
    uint32_t op = mode == TR_MODE_WINDOW ? TR_OP_WINDOW : mode == TR_MODE_DICT ? TR_OP_DICT : TR_OP_POPUP;
    trans_send(op, text ? text : L"", at, target_wnd);
}

void trans_dict_release(void)
{
    POINT z = {0, 0};
    trans_send(TR_OP_DICT_RELEASE, NULL, z, NULL);
}

/* ====================================================================================
 *  HELPER SIDE: WinHTTP, JSON Parser, Google & MyMemory Engines, TTS, Popup & Main UI
 * ==================================================================================== */

typedef HINTERNET(WINAPI *PFN_WHOpen)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD);
typedef HINTERNET(WINAPI *PFN_WHConnect)(HINTERNET, LPCWSTR, INTERNET_PORT, DWORD);
typedef HINTERNET(WINAPI *PFN_WHOpenRequest)(HINTERNET, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR *, DWORD);
typedef BOOL(WINAPI *PFN_WHSetTimeouts)(HINTERNET, int, int, int, int);
typedef BOOL(WINAPI *PFN_WHSend)(HINTERNET, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR);
typedef BOOL(WINAPI *PFN_WHReceive)(HINTERNET, LPVOID);
typedef BOOL(WINAPI *PFN_WHQueryHeaders)(HINTERNET, DWORD, LPCWSTR, LPVOID, LPDWORD, LPDWORD);
typedef BOOL(WINAPI *PFN_WHReadData)(HINTERNET, LPVOID, DWORD, LPDWORD);
typedef BOOL(WINAPI *PFN_WHClose)(HINTERNET);

static struct {
    PFN_WHOpen open;
    PFN_WHConnect connect;
    PFN_WHOpenRequest request;
    PFN_WHSetTimeouts timeouts;
    PFN_WHSend send;
    PFN_WHReceive receive;
    PFN_WHQueryHeaders headers;
    PFN_WHReadData read;
    PFN_WHClose close;
} TWH;

static bool twh_load(void)
{
    if (TWH.close)
        return true;
    HMODULE h = LoadLibraryExW(L"winhttp.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!h)
        return false;
#define G(f, n) TWH.f = (void *)GetProcAddress(h, n)
    G(open, "WinHttpOpen");
    G(connect, "WinHttpConnect");
    G(request, "WinHttpOpenRequest");
    G(timeouts, "WinHttpSetTimeouts");
    G(send, "WinHttpSendRequest");
    G(receive, "WinHttpReceiveResponse");
    G(headers, "WinHttpQueryHeaders");
    G(read, "WinHttpReadData");
#undef G
    PFN_WHClose cl = (PFN_WHClose)(void *)GetProcAddress(h, "WinHttpCloseHandle");
    if (!TWH.open || !TWH.connect || !TWH.request || !TWH.timeouts || !TWH.send || !TWH.receive || !TWH.headers ||
        !TWH.read || !cl)
        return false;
    TWH.close = cl;
    return true;
}

typedef struct {
    char *p;
    size_t n, cap;
} Bytes;

static bool bytes_add(Bytes *b, const void *src, size_t len)
{
    if (!len)
        return true;
    if (b->n + len + 1 > b->cap) {
        size_t nc = b->cap ? b->cap * 2 : 1024;
        while (nc < b->n + len + 1)
            nc *= 2;
        if (nc > (4u << 20))
            return false;
        char *p = mem_grow(b->p, nc);
        if (!p)
            return false;
        b->p = p;
        b->cap = nc;
    }
    memcpy(b->p + b->n, src, len);
    b->n += len;
    b->p[b->n] = 0;
    return true;
}

static void bytes_free(Bytes *b)
{
    mem_free(b->p);
    b->p = NULL;
    b->n = b->cap = 0;
}

static bool http_call(const WCHAR *host, const WCHAR *path, const WCHAR *method, const WCHAR *headers,
                      const void *body, DWORD body_len, DWORD *status, Bytes *out)
{
    *status = 0;
    memset(out, 0, sizeof *out);
    if (!twh_load())
        return false;
    const WCHAR *ua = L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36";
    HINTERNET s = TWH.open(ua, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        s = TWH.open(ua, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        return false;
    TWH.timeouts(s, 8000, 8000, 12000, 12000);
    HINTERNET c = TWH.connect(s, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET r = c ? TWH.request(c, method, path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : NULL;
    bool ok = false;
    if (r) {
        if (TWH.send(r, headers, headers ? (DWORD)-1 : 0, (LPVOID)body, body_len, body_len, 0) && TWH.receive(r, NULL)) {
            DWORD sz = sizeof *status;
            if (TWH.headers(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                            status, &sz, WINHTTP_NO_HEADER_INDEX) && *status == 200) {
                char buf[8192];
                DWORD got = 0;
                ok = true;
                while (TWH.read(r, buf, sizeof buf, &got) && got > 0) {
                    if (!bytes_add(out, buf, got)) {
                        ok = false;
                        break;
                    }
                }
            }
        }
        TWH.close(r);
    }
    if (c) TWH.close(c);
    TWH.close(s);
    if (!ok)
        bytes_free(out);
    return ok;
}

static bool url_encode_utf16(const WCHAR *text, int max_utf8, Bytes *out)
{
    int ulen = WideCharToMultiByte(CP_UTF8, 0, text, -1, NULL, 0, NULL, NULL);
    if (ulen <= 1)
        return false;
    char *u = mem_alloc((size_t)ulen);
    if (!u)
        return false;
    WideCharToMultiByte(CP_UTF8, 0, text, -1, u, ulen, NULL, NULL);
    int n = ulen - 1;
    if (max_utf8 > 0 && n > max_utf8) {
        n = max_utf8;
        while (n > 0 && ((unsigned char)u[n] & 0xC0) == 0x80)
            n--; /* never split a UTF-8 codepoint */
    }
    static const char hex[] = "0123456789ABCDEF";
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)u[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {
            bytes_add(out, &c, 1);
        } else {
            char e[3] = {'%', hex[c >> 4], hex[c & 15]};
            bytes_add(out, e, 3);
        }
    }
    mem_free(u);
    return out->n > 0;
}

/* ---- Minimal zero-CRT JSON scanner for UTF-8 responses ---- */

typedef struct {
    const char *p;
    const char *end;
} Js;

static void js_ws(Js *j)
{
    while (j->p < j->end && (*j->p == ' ' || *j->p == '\t' || *j->p == '\r' || *j->p == '\n'))
        j->p++;
}

static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void str_add_utf8(Str *out, const char *u, int len)
{
    if (len <= 0)
        return;
    int wn = MultiByteToWideChar(CP_UTF8, 0, u, len, NULL, 0);
    if (wn <= 0)
        return;
    WCHAR *w = mem_alloc((size_t)wn * sizeof(WCHAR));
    if (w) {
        MultiByteToWideChar(CP_UTF8, 0, u, len, w, wn);
        str_addn(out, w, wn);
        mem_free(w);
    }
}

/* Parse a JSON string literal into UTF-16 Str (appending if out != NULL). */
static bool js_string(Js *j, Str *out)
{
    js_ws(j);
    if (j->p >= j->end || *j->p != '"')
        return false;
    j->p++;
    Bytes raw = {0};
    while (j->p < j->end) {
        char c = *j->p++;
        if (c == '"') {
            if (out && raw.n)
                str_add_utf8(out, raw.p, (int)raw.n);
            bytes_free(&raw);
            return true;
        }
        if (c == '\\') {
            if (j->p >= j->end)
                break;
            char e = *j->p++;
            if (e == 'u' && j->end - j->p >= 4) {
                int h0 = hex_val(j->p[0]), h1 = hex_val(j->p[1]), h2 = hex_val(j->p[2]), h3 = hex_val(j->p[3]);
                if (h0 >= 0 && h1 >= 0 && h2 >= 0 && h3 >= 0) {
                    if (out && raw.n) {
                        str_add_utf8(out, raw.p, (int)raw.n);
                        raw.n = 0;
                    }
                    WCHAR w = (WCHAR)((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
                    if (out)
                        str_addn(out, &w, 1);
                    j->p += 4;
                    continue;
                }
            }
            char rep = e == 'n' ? '\n' : e == 'r' ? '\r' : e == 't' ? '\t' : e == 'b' ? '\b' : e == 'f' ? '\f' : e;
            if (out)
                bytes_add(&raw, &rep, 1);
        } else if (out) {
            bytes_add(&raw, &c, 1);
        }
    }
    bytes_free(&raw);
    return false;
}

static bool js_skip(Js *j);

static bool js_skip_array(Js *j)
{
    if (j->p >= j->end || *j->p != '[')
        return false;
    j->p++;
    js_ws(j);
    if (j->p < j->end && *j->p == ']') {
        j->p++;
        return true;
    }
    while (j->p < j->end) {
        if (!js_skip(j))
            return false;
        js_ws(j);
        if (j->p < j->end && *j->p == ',') {
            j->p++;
            continue;
        }
        if (j->p < j->end && *j->p == ']') {
            j->p++;
            return true;
        }
        return false;
    }
    return false;
}

static bool js_skip_object(Js *j)
{
    if (j->p >= j->end || *j->p != '{')
        return false;
    j->p++;
    js_ws(j);
    if (j->p < j->end && *j->p == '}') {
        j->p++;
        return true;
    }
    while (j->p < j->end) {
        if (!js_string(j, NULL))
            return false;
        js_ws(j);
        if (j->p >= j->end || *j->p != ':')
            return false;
        j->p++;
        if (!js_skip(j))
            return false;
        js_ws(j);
        if (j->p < j->end && *j->p == ',') {
            j->p++;
            continue;
        }
        if (j->p < j->end && *j->p == '}') {
            j->p++;
            return true;
        }
        return false;
    }
    return false;
}

static bool js_skip(Js *j)
{
    js_ws(j);
    if (j->p >= j->end)
        return false;
    char c = *j->p;
    if (c == '"') return js_string(j, NULL);
    if (c == '[') return js_skip_array(j);
    if (c == '{') return js_skip_object(j);
    while (j->p < j->end && *j->p != ',' && *j->p != ']' && *j->p != '}' &&
           *j->p != ' ' && *j->p != '\t' && *j->p != '\r' && *j->p != '\n')
        j->p++;
    return true;
}

/* ---- Translation Engines ---- */

typedef struct {
    bool ok;
    Str translated;   /* clean translated text (for Copy / Replace / Listen) */
    Str phonetic;     /* source/target pronunciation or transliteration */
    Str dict;         /* formatted dictionary entries by part-of-speech or offline dictionary */
    WCHAR detected[16];
    WCHAR actual_dst[16];
    WCHAR dict_pack[128];
    int service;
    bool swapped;     /* auto-swapped to secondary target */
    bool dict_no_packs;
} TransResult;

static void trans_result_free(TransResult *r)
{
    str_free(&r->translated);
    str_free(&r->phonetic);
    str_free(&r->dict);
    memset(r, 0, sizeof *r);
}

static const WCHAR *localize_pos(const WCHAR *pos)
{
    if (arg_eq(pos, L"noun")) return T(TR_POS_NOUN);
    if (arg_eq(pos, L"verb")) return T(TR_POS_VERB);
    if (arg_eq(pos, L"adjective")) return T(TR_POS_ADJ);
    if (arg_eq(pos, L"adverb")) return T(TR_POS_ADV);
    if (arg_eq(pos, L"preposition")) return T(TR_POS_PREP);
    if (arg_eq(pos, L"conjunction")) return T(TR_POS_CONJ);
    if (arg_eq(pos, L"pronoun")) return T(TR_POS_PRON);
    if (arg_eq(pos, L"interjection")) return T(TR_POS_INTERJ);
    return pos;
}

static bool parse_google_single(const char *data, size_t len, TransResult *res)
{
    Js j = {data, data + len};
    js_ws(&j);
    if (j.p >= j.end || *j.p != '[')
        return false;
    j.p++;
    /* Element 0: array of sentence segments */
    js_ws(&j);
    if (j.p < j.end && *j.p == '[') {
        j.p++;
        while (j.p < j.end) {
            js_ws(&j);
            if (*j.p == ']') {
                j.p++;
                break;
            }
            if (*j.p == '[') {
                j.p++;
                int idx = 0;
                while (j.p < j.end) {
                    js_ws(&j);
                    if (*j.p == ']') {
                        j.p++;
                        break;
                    }
                    if (idx == 0 && *j.p == '"') {
                        js_string(&j, &res->translated);
                    } else if ((idx == 3 || idx == 2) && *j.p == '"') {
                        Str ph = {0};
                        js_string(&j, &ph);
                        if (ph.n > 0 && (idx == 3 || !res->phonetic.n)) {
                            str_free(&res->phonetic);
                            res->phonetic = ph;
                        } else {
                            str_free(&ph);
                        }
                    } else {
                        js_skip(&j);
                    }
                    idx++;
                    js_ws(&j);
                    if (j.p < j.end && *j.p == ',')
                        j.p++;
                }
            } else {
                js_skip(&j);
            }
            js_ws(&j);
            if (j.p < j.end && *j.p == ',')
                j.p++;
        }
    } else {
        js_skip(&j);
    }
    js_ws(&j);
    if (j.p < j.end && *j.p == ',')
        j.p++;

    /* Element 1: optional dictionary array [[pos, [terms...], ...], ...] */
    js_ws(&j);
    if (j.p < j.end && *j.p == '[') {
        j.p++;
        while (j.p < j.end) {
            js_ws(&j);
            if (*j.p == ']') {
                j.p++;
                break;
            }
            if (*j.p == '[') {
                j.p++;
                Str pos = {0};
                int col = 0;
                while (j.p < j.end) {
                    js_ws(&j);
                    if (*j.p == ']') {
                        j.p++;
                        break;
                    }
                    if (col == 0 && *j.p == '"') {
                        js_string(&j, &pos);
                    } else if (col == 1 && *j.p == '[') {
                        j.p++;
                        int count = 0;
                        Str line = {0};
                        while (j.p < j.end) {
                            js_ws(&j);
                            if (*j.p == ']') {
                                j.p++;
                                break;
                            }
                            if (*j.p == '"' && count < 10) {
                                if (count)
                                    str_add(&line, L", ");
                                js_string(&j, &line);
                                count++;
                            } else {
                                js_skip(&j);
                            }
                            js_ws(&j);
                            if (j.p < j.end && *j.p == ',')
                                j.p++;
                        }
                        if (pos.n && line.n) {
                            if (res->dict.n)
                                str_add(&res->dict, L"\r\n");
                            str_add(&res->dict, L"\x25B8 ");
                            str_add(&res->dict, localize_pos(pos.p));
                            str_add(&res->dict, L": ");
                            str_add(&res->dict, line.p);
                        }
                        str_free(&line);
                    } else {
                        js_skip(&j);
                    }
                    col++;
                    js_ws(&j);
                    if (j.p < j.end && *j.p == ',')
                        j.p++;
                }
                str_free(&pos);
            } else {
                js_skip(&j);
            }
            js_ws(&j);
            if (j.p < j.end && *j.p == ',')
                j.p++;
        }
    } else {
        js_skip(&j);
    }
    js_ws(&j);
    if (j.p < j.end && *j.p == ',')
        j.p++;

    /* Element 2: detected source language code */
    js_ws(&j);
    if (j.p < j.end && *j.p == '"') {
        Str det = {0};
        js_string(&j, &det);
        if (det.n)
            lstrcpynW(res->detected, det.p, COUNTOF(res->detected));
        str_free(&det);
    }
    return res->translated.n > 0;
}

static bool google_once(const WCHAR *src, const WCHAR *dst, const WCHAR *text, TransResult *res)
{
    Bytes body = {0};
    bytes_add(&body, "q=", 2);
    if (!url_encode_utf16(text, 16000, &body)) {
        bytes_free(&body);
        return false;
    }
    static const struct {
        const WCHAR *host;
        const WCHAR *client;
    } kMirrors[] = {
        {L"clients5.google.com", L"dict-chrome-ex"},
        {L"translate.google.com", L"dict-chrome-ex"},
        {L"translate.googleapis.com", L"gtx"},
    };
    const WCHAR *hdr = L"Content-Type: application/x-www-form-urlencoded; charset=utf-8\r\n";
    bool ok = false;
    for (int i = 0; i < COUNTOF(kMirrors) && !ok; i++) {
        WCHAR path[256];
        wsprintfW(path, L"/translate_a/single?client=%s&sl=%s&tl=%s&dt=t&dt=bd&dt=rm", kMirrors[i].client, src, dst);
        DWORD status = 0;
        Bytes resp = {0};
        if (http_call(kMirrors[i].host, path, L"POST", hdr, body.p, (DWORD)body.n, &status, &resp)) {
            trans_result_free(res);
            ok = parse_google_single(resp.p, resp.n, res);
            bytes_free(&resp);
        }
    }
    bytes_free(&body);
    return ok;
}

/* Simple script heuristic for MyMemory when source is "auto". */
static const WCHAR *guess_lang(const WCHAR *text, const WCHAR *dst)
{
    int vi = 0, cjk = 0, jp = 0, ko = 0, ru = 0, th = 0;
    for (const WCHAR *p = text; *p; p++) {
        WCHAR c = *p;
        if ((c >= 0x1EA0 && c <= 0x1EF9) || c == 0x0110 || c == 0x0111 || c == 0x0102 || c == 0x0103 ||
            c == 0x01A0 || c == 0x01A1 || c == 0x01AF || c == 0x01B0)
            vi++;
        else if ((c >= 0x3040 && c <= 0x30FF))
            jp++;
        else if ((c >= 0xAC00 && c <= 0xD7AF))
            ko++;
        else if ((c >= 0x4E00 && c <= 0x9FFF))
            cjk++;
        else if ((c >= 0x0400 && c <= 0x04FF))
            ru++;
        else if ((c >= 0x0E00 && c <= 0x0E7F))
            th++;
    }
    if (vi >= 1) return L"vi";
    if (jp >= 1) return L"ja";
    if (ko >= 1) return L"ko";
    if (cjk >= 1) return L"zh-CN";
    if (ru >= 2) return L"ru";
    if (th >= 2) return L"th";
    return lang_same(dst, L"en") ? L"vi" : L"en";
}

static void decode_html_entities(Str *s)
{
    if (!s->n)
        return;
    Str out = {0};
    for (int i = 0; i < s->n; ) {
        if (s->p[i] == L'&') {
            if (!wcsncmp(s->p + i, L"&quot;", 6)) { str_add(&out, L"\""); i += 6; continue; }
            if (!wcsncmp(s->p + i, L"&amp;", 5))  { str_add(&out, L"&");  i += 5; continue; }
            if (!wcsncmp(s->p + i, L"&lt;", 4))   { str_add(&out, L"<");  i += 4; continue; }
            if (!wcsncmp(s->p + i, L"&gt;", 4))   { str_add(&out, L">");  i += 4; continue; }
            if (!wcsncmp(s->p + i, L"&#39;", 5))  { str_add(&out, L"'");  i += 5; continue; }
            if (!wcsncmp(s->p + i, L"&apos;", 6)) { str_add(&out, L"'");  i += 6; continue; }
        }
        str_addn(&out, s->p + i, 1);
        i++;
    }
    str_free(s);
    *s = out;
}

static bool mymemory_once(const WCHAR *src, const WCHAR *dst, const WCHAR *text, TransResult *res)
{
    Bytes enc = {0};
    if (!url_encode_utf16(text, 480, &enc)) {
        bytes_free(&enc);
        return false;
    }
    Str path = {0};
    str_add(&path, L"/get?q=");
    str_add_utf8(&path, enc.p, (int)enc.n);
    str_addf(&path, L"&langpair=%s|%s", src, dst);
    bytes_free(&enc);

    DWORD status = 0;
    Bytes resp = {0};
    bool ok = false;
    if (path.p && http_call(L"api.mymemory.translated.net", path.p, L"GET", NULL, NULL, 0, &status, &resp)) {
        /* Find "translatedText" key in JSON */
        const char *needle = "\"translatedText\"";
        int nlen = lstrlenA(needle);
        for (size_t i = 0; i + (size_t)nlen < resp.n; i++) {
            if (!memcmp(resp.p + i, needle, (size_t)nlen)) {
                Js j = {resp.p + i + nlen, resp.p + resp.n};
                js_ws(&j);
                if (j.p < j.end && *j.p == ':') {
                    j.p++;
                    trans_result_free(res);
                    ok = js_string(&j, &res->translated) && res->translated.n > 0;
                    if (ok) {
                        decode_html_entities(&res->translated);
                        lstrcpynW(res->detected, src, COUNTOF(res->detected));
                    }
                }
                break;
            }
        }
        bytes_free(&resp);
    }
    str_free(&path);
    return ok;
}

static const WCHAR *pick_swap_target(const WCHAR *dst, const WCHAR *alt, const WCHAR *cfg_dst)
{
    if (alt && *alt && !lang_same(alt, dst))
        return alt;
    if (cfg_dst && *cfg_dst && !lang_same(cfg_dst, dst))
        return cfg_dst;
    return lang_same(dst, L"en") ? L"vi" : L"en";
}

static bool is_short_dict_query(const WCHAR *s)
{
    if (!s || !*s) return false;
    int n = 0, spaces = 0;
    for (const WCHAR *p = s; *p; p++) {
        if (*p == L'\r' || *p == L'\n') return false;
        if (*p == L' ' || *p == L'\t') spaces++;
        if (++n > 64 || spaces > 5) return false;
    }
    return n > 0;
}

static bool th_dict_lookup_locked(const WCHAR *text, Str *out, WCHAR *pack, int pcap, WCHAR *src, int scap, bool *has_packs);

static void translate_run(int service, const WCHAR *src, const WCHAR *dst, const WCHAR *alt,
                          const WCHAR *cfg_dst, const WCHAR *text, bool attach_dict, TransResult *res)
{
    memset(res, 0, sizeof *res);
    res->service = service;
    lstrcpynW(res->actual_dst, dst, COUNTOF(res->actual_dst));
    if (!text || !*text)
        return;

    if (service == TR_SVC_DICT) {
        bool has_packs = false;
        WCHAR mpack[128] = L"", msrc[16] = L"";
        if (th_dict_lookup_locked(text, &res->translated, mpack, COUNTOF(mpack), msrc, COUNTOF(msrc), &has_packs)) {
            res->ok = true;
            lstrcpynW(res->dict_pack, mpack, COUNTOF(res->dict_pack));
            lstrcpynW(res->detected, msrc[0] ? msrc : guess_lang(text, dst), COUNTOF(res->detected));
            lstrcpynW(res->actual_dst, L"vi", COUNTOF(res->actual_dst));
        } else {
            res->ok = false;
            res->dict_no_packs = !has_packs;
        }
        return;
    }

    bool is_auto = arg_eq(src, L"auto");
    if (service == TR_SVC_MYMEMORY) {
        const WCHAR *eff_src = is_auto ? guess_lang(text, dst) : src;
        const WCHAR *eff_dst = dst;
        if (lang_same(eff_src, dst)) {
            eff_dst = pick_swap_target(dst, alt, cfg_dst);
            res->swapped = true;
        }
        lstrcpynW(res->actual_dst, eff_dst, COUNTOF(res->actual_dst));
        res->ok = mymemory_once(eff_src, eff_dst, text, res);
        res->service = service;
        lstrcpynW(res->actual_dst, eff_dst, COUNTOF(res->actual_dst));
    } else {
        res->ok = google_once(src, dst, text, res);
        if (res->ok && is_auto && res->detected[0] && lang_same(res->detected, dst)) {
            /* Smart bidirectional QTranslate Auto-Swap: e.g. VI->EN and EN->VI automatically! */
            const WCHAR *swap_to = pick_swap_target(dst, alt, cfg_dst);
            TransResult r2 = {0};
            if (google_once(res->detected, swap_to, text, &r2)) {
                trans_result_free(res);
                *res = r2;
                res->ok = true;
                lstrcpynW(res->actual_dst, swap_to, COUNTOF(res->actual_dst));
                res->swapped = true;
            } else {
                trans_result_free(&r2);
            }
        }
        res->service = service;
        if (!res->actual_dst[0])
            lstrcpynW(res->actual_dst, dst, COUNTOF(res->actual_dst));
    }

    /* Enrich short-word online translations with installed offline dictionary (or fallback if offline) */
    if (attach_dict && is_short_dict_query(text)) {
        Str off = {0};
        WCHAR mpack[128] = L"", msrc[16] = L"";
        bool has_packs = false;
        if (th_dict_lookup_locked(text, &off, mpack, COUNTOF(mpack), msrc, COUNTOF(msrc), &has_packs) && off.n > 0) {
            lstrcpynW(res->dict_pack, mpack, COUNTOF(res->dict_pack));
            if (res->ok) {
                str_free(&res->dict);
                res->dict = off;
            } else {
                str_free(&res->translated);
                res->translated = off;
                res->ok = true;
                res->service = TR_SVC_DICT;
                lstrcpynW(res->detected, msrc[0] ? msrc : guess_lang(text, dst), COUNTOF(res->detected));
                lstrcpynW(res->actual_dst, L"vi", COUNTOF(res->actual_dst));
            }
        } else {
            str_free(&off);
        }
    }
}

/* Normalize CR/LF for Win32 EDIT control (every \n becomes \r\n). */
static void format_display_text(const TransResult *r, Str *out)
{
    if (!r->ok) {
        if (r->service == TR_SVC_DICT)
            str_add(out, r->dict_no_packs ? T(D_NO_PACKS) : T(D_NOT_FOUND));
        else
            str_add(out, T(TR_FAILED));
        return;
    }
    for (int i = 0; i < r->translated.n; i++) {
        WCHAR c = r->translated.p[i];
        if (c == L'\n' && (i == 0 || r->translated.p[i - 1] != L'\r'))
            str_add(out, L"\r\n");
        else
            str_addn(out, &c, 1);
    }
    if (r->phonetic.n) {
        str_add(out, L"\r\n/");
        str_add(out, r->phonetic.p);
        str_add(out, L"/");
    }
    if (r->dict.n) {
        str_add(out, L"\r\n\r\n");
        str_add(out, T(TR_DICT_TITLE));
        str_add(out, L":\r\n");
        str_add(out, r->dict.p);
    }
}

/* ---- Google TTS via winmm.dll MCI ---- */

typedef DWORD(WINAPI *PFN_mciSendStringW)(LPCWSTR, LPWSTR, UINT, HWND);
static PFN_mciSendStringW g_mci;
static WCHAR g_tts_file[MAX_PATH];

static void tts_stop(void)
{
    if (g_mci)
        g_mci(L"close sniplite_tts", NULL, 0, NULL);
}

typedef struct {
    WCHAR lang[16];
    WCHAR *text;
    HWND notify_hwnd;
} TtsJob;

#define WM_APP_TR_JOB    (WM_APP + 30)
#define WM_APP_TR_RESULT (WM_APP + 31)
#define WM_APP_TR_EOF    (WM_APP + 32)
#define WM_APP_TR_TTS    (WM_APP + 33)

static DWORD WINAPI tts_thread(void *arg)
{
    TtsJob *j = arg;
    bool ok = false;
    if (!g_mci) {
        HMODULE m = LoadLibraryExW(L"winmm.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (m)
            g_mci = (PFN_mciSendStringW)(void *)GetProcAddress(m, "mciSendStringW");
    }
    if (g_mci && j->text && *j->text) {
        Bytes enc = {0};
        if (url_encode_utf16(j->text, 180, &enc)) {
            Str path = {0};
            str_addf(&path, L"/translate_tts?ie=UTF-8&client=tw-ob&tl=%s&q=", j->lang[0] ? j->lang : L"en");
            str_add_utf8(&path, enc.p, (int)enc.n);
            bytes_free(&enc);
            DWORD status = 0;
            Bytes mp3 = {0};
            if (path.p && http_call(L"translate.google.com", path.p, L"GET", NULL, NULL, 0, &status, &mp3) && mp3.n > 64) {
                WCHAR tmp[MAX_PATH];
                if (GetTempPathW(COUNTOF(tmp), tmp)) {
                    tts_stop();
                    wsprintfW(g_tts_file, L"%ssniplite_tts_%lu.mp3", tmp, GetCurrentProcessId());
                    HANDLE f = CreateFileW(g_tts_file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
                    DWORD w = 0;
                    if (f != INVALID_HANDLE_VALUE) {
                        bool wr = WriteFile(f, mp3.p, (DWORD)mp3.n, &w, NULL) && w == (DWORD)mp3.n;
                        CloseHandle(f);
                        if (wr) {
                            WCHAR cmd[MAX_PATH + 64];
                            wsprintfW(cmd, L"open \"%s\" type mpegvideo alias sniplite_tts", g_tts_file);
                            if (g_mci(cmd, NULL, 0, NULL) == 0 && g_mci(L"play sniplite_tts", NULL, 0, NULL) == 0)
                                ok = true;
                        }
                    }
                }
                bytes_free(&mp3);
            }
            str_free(&path);
        }
    }
    if (!ok && j->notify_hwnd)
        PostMessageW(j->notify_hwnd, WM_APP_TR_TTS, 0, 0);
    mem_free(j->text);
    mem_free(j);
    return 0;
}

static void tts_speak(const WCHAR *lang, const WCHAR *text, HWND notify)
{
    if (!text || !*text)
        return;
    TtsJob *j = mem_alloc(sizeof *j);
    if (!j)
        return;
    lstrcpynW(j->lang, lang && *lang && !arg_eq(lang, L"auto") ? lang : L"en", COUNTOF(j->lang));
    j->text = wcs_dup(text, MINI(lstrlenW(text), 200));
    j->notify_hwnd = notify;
    HANDLE th = CreateThread(NULL, 0, tts_thread, j, 0, NULL);
    if (th)
        CloseHandle(th);
    else {
        mem_free(j->text);
        mem_free(j);
    }
}

/* ---- Replace selected text in target app ---- */

typedef struct {
    HWND target;
} PasteJob;

static DWORD WINAPI paste_thread(void *arg)
{
    PasteJob *j = arg;
    Sleep(70);
    if (j->target && IsWindow(j->target)) {
        SetForegroundWindow(j->target);
        Sleep(50);
        send_ctrl_key('V');
    }
    mem_free(j);
    return 0;
}

/* ---- Helper UI state (Popup + Main Translator Window) ---- */

#define TR_HUB_CLASS   L"sniplite.trans.hub"
#define TR_POPUP_CLASS L"sniplite.trans.popup"
#define TR_WIN_CLASS   L"sniplite.trans.win"
#define TR_DICT_CLASS  L"sniplite.trans.dict"
#define TR_IDLE_MS     60000

#define TMR_TR_IDLE     1
#define TMR_TR_DEBOUNCE 2
#define TMR_TR_COPIED   3

/* Control IDs for Popup */
enum {
    PID_SRC = 101,
    PID_SWAP,
    PID_DST,
    PID_SVC,
    PID_PIN_POP,
    PID_DICT,
    PID_EXPAND,
    PID_CLOSE,
    PID_EDIT,
    PID_LISTEN,
    PID_COPY,
    PID_REPLACE,
    PID_PIN_SCR,
};

/* Control IDs for Main Translator Window */
enum {
    WID_SRC_EDIT = 201,
    WID_SRC_LANG,
    WID_SWAP,
    WID_DST_LANG,
    WID_SVC,
    WID_TRANSLATE,
    WID_TOP,
    WID_LISTEN_SRC,
    WID_LISTEN_DST,
    WID_COPY,
    WID_PIN_SCR,
    WID_DICT,
    WID_CLEAR,
    WID_DST_EDIT,
};

/* Control IDs for 2-Pane Offline Dictionary Window */
enum {
    DID_SEARCH = 301,
    DID_PACK,
    DID_STORE,
    DID_TOP,
    DID_LIST,
    DID_DEF,
    DID_LISTEN,
    DID_PIN_SCR,
    DID_TRANS,
    DID_COPY,
};

typedef struct {
    bool dark;
    COLORREF bg, bar, edit_bg, text, subtext, border;
    HBRUSH br_bg, br_bar, br_edit;
} Palette;

typedef struct {
    unsigned seq;
    int which; /* 0 = popup, 1 = main window */
    int service;
    bool attach_dict;
    WCHAR src[16], dst[16], alt[16], cfg_dst[16];
    WCHAR *text;
    TransResult res;
} AsyncTrans;

static struct {
    HINSTANCE inst;
    HWND hub;
    Config cfg;
    bool eof;
    DWORD idle;
    Palette pal;
    /* Shared offline dictionary engine (memory-mapped, protected by dict_lock) */
    SRWLOCK dict_lock;
    DictEngine *dict_eng;
    bool dict_inited;
    /* Popup window */
    HWND pop;
    HWND p_src, p_swap, p_dst, p_svc, p_pinpop, p_dict, p_expand, p_close;
    HWND p_edit, p_listen, p_copy, p_replace, p_pinscr;
    HFONT p_font, p_font_sm;
    float p_s;
    HWND p_target;
    bool p_pinned;
    bool p_combo_open;
    WCHAR *p_input;
    Str p_clean;       /* clean translated text for Copy/Replace/Listen/Pin */
    WCHAR p_det[16];   /* detected source lang */
    WCHAR p_act_dst[16];
    WCHAR p_status[160];
    unsigned p_seq;
    /* Main translator window */
    HWND win;
    HWND w_src_edit, w_dst_edit;
    HWND w_src_lang, w_swap, w_dst_lang, w_svc, w_go, w_top;
    HWND w_listen_src, w_listen_dst, w_copy, w_pinscr, w_dict, w_clear;
    HFONT w_font, w_font_sm;
    float w_s;
    bool w_topmost;
    bool w_ignore_change;
    Str w_clean;
    WCHAR w_det[16];
    WCHAR w_act_dst[16];
    WCHAR w_status[160];
    unsigned w_seq;
    /* 2-pane Offline Dictionary window */
    HWND dwin;
    HWND d_search, d_pack, d_store, d_top, d_list, d_def;
    HWND d_listen, d_pinscr, d_trans, d_copy;
    HFONT d_font, d_font_sm;
    float d_s;
    bool d_topmost;
    bool d_ignore_change;
    Str d_def_text;
    WCHAR d_word[128];
    WCHAR d_src[16];
    WCHAR d_status[180];
} TH;

static DictEngine *th_dict_ensure_locked(void)
{
    if (!TH.dict_inited) {
        TH.dict_eng = dict_open(TH.cfg.dict_disabled);
        TH.dict_inited = true;
    }
    return TH.dict_eng;
}

static void th_dict_release(void)
{
    AcquireSRWLockExclusive(&TH.dict_lock);
    dict_close(TH.dict_eng);
    TH.dict_eng = NULL;
    TH.dict_inited = false;
    ReleaseSRWLockExclusive(&TH.dict_lock);
}

static bool th_dict_lookup_locked(const WCHAR *text, Str *out, WCHAR *pack, int pcap, WCHAR *src, int scap, bool *has_packs)
{
    AcquireSRWLockExclusive(&TH.dict_lock);
    DictEngine *eng = th_dict_ensure_locked();
    if (has_packs) *has_packs = eng && dict_pack_count(eng) > 0;
    bool ok = eng && dict_lookup(eng, NULL, text, out, pack, pcap, src, scap);
    ReleaseSRWLockExclusive(&TH.dict_lock);
    return ok;
}

static void open_dict_store_settings(void)
{
    WCHAR exe[MAX_PATH];
    if (!GetModuleFileNameW(NULL, exe, COUNTOF(exe)))
        return;
    Str cmd = {0};
    str_add_quoted(&cmd, exe);
    str_add(&cmd, L" --settings dict");
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi;
    AllowSetForegroundWindow(ASFW_ANY);
    if (cmd.p && CreateProcessW(exe, cmd.p, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    str_free(&cmd);
}

static bool detect_dark_theme(int theme)
{
    if (theme == THEME_DARK)
        return true;
    if (theme == THEME_LIGHT)
        return false;
    typedef LSTATUS(WINAPI *PFN_RegGetValueW)(HKEY, LPCWSTR, LPCWSTR, DWORD, LPDWORD, PVOID, LPDWORD);
    HMODULE k = GetModuleHandleW(L"kernelbase.dll");
    PFN_RegGetValueW get = k ? (PFN_RegGetValueW)(void *)GetProcAddress(k, "RegGetValueW") : NULL;
    DWORD light = 1, n = sizeof light;
    if (get && get(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                   L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &n) == ERROR_SUCCESS)
        return !light;
    return false;
}

static void palette_update(void)
{
    bool dark = detect_dark_theme(TH.cfg.theme);
    if (TH.pal.br_bg) DeleteObject(TH.pal.br_bg);
    if (TH.pal.br_bar) DeleteObject(TH.pal.br_bar);
    if (TH.pal.br_edit) DeleteObject(TH.pal.br_edit);
    TH.pal.dark = dark;
    if (dark) {
        TH.pal.bg      = RGB(32, 32, 32);
        TH.pal.bar     = RGB(40, 40, 40);
        TH.pal.edit_bg = RGB(26, 26, 26);
        TH.pal.text    = RGB(240, 240, 240);
        TH.pal.subtext = RGB(165, 165, 165);
        TH.pal.border  = RGB(70, 70, 70);
    } else {
        TH.pal.bg      = RGB(247, 247, 247);
        TH.pal.bar     = RGB(243, 243, 243);
        TH.pal.edit_bg = RGB(255, 255, 255);
        TH.pal.text    = RGB(31, 31, 31);
        TH.pal.subtext = RGB(105, 105, 105);
        TH.pal.border  = RGB(210, 210, 210);
    }
    TH.pal.br_bg   = CreateSolidBrush(TH.pal.bg);
    TH.pal.br_bar  = CreateSolidBrush(TH.pal.bar);
    TH.pal.br_edit = CreateSolidBrush(TH.pal.edit_bg);
}

static void apply_control_theme(HWND ctl)
{
    typedef HRESULT(WINAPI *PFN_SetWindowTheme)(HWND, LPCWSTR, LPCWSTR);
    static PFN_SetWindowTheme set_theme;
    static bool tried;
    if (!tried) {
        tried = true;
        HMODULE ux = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (ux)
            set_theme = (PFN_SetWindowTheme)(void *)GetProcAddress(ux, "SetWindowTheme");
    }
    if (set_theme && ctl)
        set_theme(ctl, TH.pal.dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
}

static HFONT make_font(float s, float pt)
{
    return CreateFontW(-(int)lroundf(pt * s), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, T(FONT));
}

static int sc(float s, float v) { return (int)lroundf(v * s); }

static void fill_lang_combo(HWND cb, bool include_auto, const WCHAR *selected)
{
    SendMessageW(cb, CB_RESETCONTENT, 0, 0);
    int sel = 0;
    if (include_auto)
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)T(TR_AUTO));
    for (int i = 0; i < COUNTOF(kTransLangs); i++) {
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)g_tr[kTransLangs[i].name_s]);
        if (selected && arg_eq(selected, kTransLangs[i].code))
            sel = include_auto ? i + 1 : i;
    }
    if (include_auto && (!selected || arg_eq(selected, L"auto")))
        sel = 0;
    SendMessageW(cb, CB_SETCURSEL, (WPARAM)sel, 0);
}

static void combo_get_lang(HWND cb, bool include_auto, WCHAR *out, int cap)
{
    int idx = (int)SendMessageW(cb, CB_GETCURSEL, 0, 0);
    if (include_auto) {
        if (idx <= 0) {
            lstrcpynW(out, L"auto", cap);
            return;
        }
        idx--;
    }
    if (idx >= 0 && idx < COUNTOF(kTransLangs))
        lstrcpynW(out, kTransLangs[idx].code, cap);
    else
        lstrcpynW(out, include_auto ? L"auto" : L"vi", cap);
}

static void fill_svc_combo(HWND cb, int svc)
{
    SendMessageW(cb, CB_RESETCONTENT, 0, 0);
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)T(TR_SVC_GOOGLE));
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)T(TR_SVC_MYMEMORY));
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)T(TR_SVC_DICT));
    SendMessageW(cb, CB_SETCURSEL, (WPARAM)CLAMPI(svc, 0, TR_SVC_COUNT - 1), 0);
}

static const WCHAR *lang_display_name(const WCHAR *code)
{
    int i = trans_lang_find(code);
    return i >= 0 ? g_tr[kTransLangs[i].name_s] : (code && *code ? code : T(TR_AUTO));
}

static void pin_to_screen(const WCHAR *text)
{
    if (!text || !*text)
        return;
    HWND d = ipc_find();
    if (!d)
        return;
    WCHAR *argv[2] = {L"_pintext", (WCHAR *)text};
    Str reply = {0};
    ipc_call(d, 2, argv, &reply);
    str_free(&reply);
}

/* ---- Background translation worker ---- */

static DWORD WINAPI trans_worker(void *arg)
{
    AsyncTrans *a = arg;
    translate_run(a->service, a->src, a->dst, a->alt, a->cfg_dst, a->text, a->attach_dict, &a->res);
    PostMessageW(TH.hub, WM_APP_TR_RESULT, 0, (LPARAM)a);
    return 0;
}

static void start_translate(int which, const WCHAR *text)
{
    HWND h = which == 0 ? TH.pop : TH.win;
    if (!h)
        return;
    WCHAR *trimmed = trim_dup(text);
    if (!trimmed) {
        if (which == 0) {
            SetWindowTextW(TH.p_edit, T(TR_NO_TEXT));
            lstrcpynW(TH.p_status, T(TR_NO_TEXT), COUNTOF(TH.p_status));
            InvalidateRect(TH.pop, NULL, FALSE);
        } else {
            SetWindowTextW(TH.w_dst_edit, L"");
            TH.w_clean.n = 0;
            TH.w_status[0] = 0;
            InvalidateRect(TH.win, NULL, FALSE);
        }
        return;
    }
    AsyncTrans *a = mem_alloc(sizeof *a);
    if (!a) {
        mem_free(trimmed);
        return;
    }
    a->which = which;
    a->text = trimmed;
    a->attach_dict = TH.cfg.dict_in_translate;
    if (which == 0) {
        a->seq = ++TH.p_seq;
        a->service = (int)SendMessageW(TH.p_svc, CB_GETCURSEL, 0, 0);
        combo_get_lang(TH.p_src, true, a->src, COUNTOF(a->src));
        combo_get_lang(TH.p_dst, false, a->dst, COUNTOF(a->dst));
        lstrcpynW(a->alt, TH.cfg.trans_alt, COUNTOF(a->alt));
        lstrcpynW(a->cfg_dst, TH.cfg.trans_dst, COUNTOF(a->cfg_dst));
        lstrcpynW(TH.p_status, T(TR_WORKING), COUNTOF(TH.p_status));
        if (!GetWindowTextLengthW(TH.p_edit))
            SetWindowTextW(TH.p_edit, T(TR_WORKING));
        InvalidateRect(TH.pop, NULL, FALSE);
    } else {
        a->seq = ++TH.w_seq;
        a->service = (int)SendMessageW(TH.w_svc, CB_GETCURSEL, 0, 0);
        combo_get_lang(TH.w_src_lang, true, a->src, COUNTOF(a->src));
        combo_get_lang(TH.w_dst_lang, false, a->dst, COUNTOF(a->dst));
        lstrcpynW(a->alt, TH.cfg.trans_alt, COUNTOF(a->alt));
        lstrcpynW(a->cfg_dst, TH.cfg.trans_dst, COUNTOF(a->cfg_dst));
        lstrcpynW(TH.w_status, T(TR_WORKING), COUNTOF(TH.w_status));
        InvalidateRect(TH.win, NULL, FALSE);
    }
    HANDLE th = CreateThread(NULL, 0, trans_worker, a, 0, NULL);
    if (th)
        CloseHandle(th);
    else {
        mem_free(a->text);
        mem_free(a);
    }
}

/* ---- Forward declarations ---- */
static void main_win_open(const WCHAR *text);
static void dict_win_open(const WCHAR *word);

/* ---- Popup Window (`sniplite.trans.popup`) ---- */

static void popup_layout(void)
{
    if (!TH.pop)
        return;
    RECT rc;
    GetClientRect(TH.pop, &rc);
    float s = TH.p_s;
    int pad = sc(s, 8), top_h = sc(s, 36), bot_h = sc(s, 38);
    int ch = sc(s, 23), cy = (top_h - ch) / 2, gap = sc(s, 5);
    /* Top bar: [Src] [⇄] [Dst] [Svc] ... [Pin] [Dict] [Win] [×] */
    int cw_close = sc(s, 24), cw_exp = sc(s, 52), cw_dict = sc(s, 52), cw_pin = sc(s, 56);
    int right_x = rc.right - pad;
    right_x -= cw_close;
    SetWindowPos(TH.p_close, NULL, right_x, cy, cw_close, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    right_x -= gap + cw_exp;
    SetWindowPos(TH.p_expand, NULL, right_x, cy, cw_exp, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    right_x -= gap + cw_dict;
    SetWindowPos(TH.p_dict, NULL, right_x, cy, cw_dict, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    right_x -= gap + cw_pin;
    SetWindowPos(TH.p_pinpop, NULL, right_x, cy, cw_pin, ch, SWP_NOZORDER | SWP_NOACTIVATE);

    int avail = MAXI(sc(s, 180), right_x - pad - gap);
    int sw_w = sc(s, 24), svc_w = CLAMPI(avail * 28 / 100, sc(s, 68), sc(s, 102));
    int lang_w = MAXI(sc(s, 54), (avail - sw_w - svc_w - gap * 3) / 2);
    int x = pad;
    SetWindowPos(TH.p_src, NULL, x, cy, lang_w, sc(s, 220), SWP_NOZORDER | SWP_NOACTIVATE);
    x += lang_w + gap;
    SetWindowPos(TH.p_swap, NULL, x, cy, sw_w, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    x += sw_w + gap;
    SetWindowPos(TH.p_dst, NULL, x, cy, lang_w, sc(s, 220), SWP_NOZORDER | SWP_NOACTIVATE);
    x += lang_w + gap;
    SetWindowPos(TH.p_svc, NULL, x, cy, svc_w, sc(s, 120), SWP_NOZORDER | SWP_NOACTIVATE);

    /* Center edit box */
    SetWindowPos(TH.p_edit, NULL, pad, top_h + sc(s, 4), MAXI(20, rc.right - pad * 2),
                 MAXI(20, rc.bottom - top_h - bot_h - sc(s, 8)), SWP_NOZORDER | SWP_NOACTIVATE);

    /* Bottom bar: status on left, buttons on right: [Listen] [Pin] [Replace] [Copy] */
    int by = rc.bottom - bot_h + (bot_h - ch) / 2;
    int bw_copy = sc(s, 66), bw_rep = sc(s, 64), bw_pin = sc(s, 48), bw_lis = sc(s, 48);
    int rx = rc.right - pad;
    rx -= bw_copy;
    SetWindowPos(TH.p_copy, NULL, rx, by, bw_copy, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    if (TH.p_target && IsWindow(TH.p_target)) {
        rx -= gap + bw_rep;
        SetWindowPos(TH.p_replace, NULL, rx, by, bw_rep, ch, SWP_NOZORDER | SWP_NOACTIVATE);
        ShowWindow(TH.p_replace, SW_SHOW);
    } else {
        ShowWindow(TH.p_replace, SW_HIDE);
    }
    rx -= gap + bw_pin;
    SetWindowPos(TH.p_pinscr, NULL, rx, by, bw_pin, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    rx -= gap + bw_lis;
    SetWindowPos(TH.p_listen, NULL, rx, by, bw_lis, ch, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void popup_paint(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT rc;
    GetClientRect(h, &rc);
    float s = TH.p_s;
    int top_h = sc(s, 36), bot_h = sc(s, 38);
    FillRect(dc, &rc, TH.pal.br_edit);

    RECT top = {0, 0, rc.right, top_h};
    RECT bot = {0, rc.bottom - bot_h, rc.right, rc.bottom};
    FillRect(dc, &top, TH.pal.br_bar);
    FillRect(dc, &bot, TH.pal.br_bar);

    HBRUSH line = CreateSolidBrush(TH.pal.border);
    RECT l1 = {0, top_h - 1, rc.right, top_h};
    RECT l2 = {0, bot.top, rc.right, bot.top + 1};
    FillRect(dc, &l1, line);
    FillRect(dc, &l2, line);
    FrameRect(dc, &rc, line);
    DeleteObject(line);

    if (TH.p_status[0]) {
        HGDIOBJ of = SelectObject(dc, TH.p_font_sm);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, TH.pal.subtext);
        int right_limit = rc.right - sc(s, TH.p_target && IsWindow(TH.p_target) ? 258 : 190);
        RECT sr = {sc(s, 10), bot.top, MAXI(sc(s, 60), right_limit), bot.bottom};
        DrawTextW(dc, TH.p_status, -1, &sr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, of);
    }
    EndPaint(h, &ps);
}

static void popup_copy(void)
{
    if (!TH.p_clean.n)
        return;
    if (clip_put_text(TH.pop, TH.p_clean.p)) {
        lstrcpynW(TH.p_status, T(TR_COPIED), COUNTOF(TH.p_status));
        InvalidateRect(TH.pop, NULL, FALSE);
        SetTimer(TH.pop, TMR_TR_COPIED, 1500, NULL);
    }
}

static void popup_replace(void)
{
    if (!TH.p_clean.n || !TH.p_target || !IsWindow(TH.p_target))
        return;
    if (!clip_put_text(TH.pop, TH.p_clean.p))
        return;
    HWND tgt = TH.p_target;
    ShowWindow(TH.pop, SW_HIDE);
    PasteJob *pj = mem_alloc(sizeof *pj);
    if (pj) {
        pj->target = tgt;
        HANDLE th = CreateThread(NULL, 0, paste_thread, pj, 0, NULL);
        if (th)
            CloseHandle(th);
        else
            mem_free(pj);
    }
}

static void popup_swap_langs(void)
{
    WCHAR src[16], dst[16];
    combo_get_lang(TH.p_src, true, src, COUNTOF(src));
    combo_get_lang(TH.p_dst, false, dst, COUNTOF(dst));
    const WCHAR *new_src = dst;
    const WCHAR *new_dst = arg_eq(src, L"auto") ? (TH.p_det[0] ? TH.p_det : TH.cfg.trans_alt) : src;
    if (lang_same(new_src, new_dst))
        new_dst = lang_same(new_src, L"vi") ? L"en" : L"vi";
    fill_lang_combo(TH.p_src, true, new_src);
    fill_lang_combo(TH.p_dst, false, new_dst);
    if (TH.p_input)
        start_translate(0, TH.p_input);
}

static LRESULT CALLBACK popup_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        popup_paint(h);
        return 0;
    case WM_SIZE:
        popup_layout();
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = sc(TH.p_s, 380);
        mm->ptMinTrackSize.y = sc(TH.p_s, 170);
        return 0;
    }
    case WM_NCHITTEST: {
        POINT p = {(short)LOWORD(lp), (short)HIWORD(lp)};
        RECT rc;
        GetWindowRect(h, &rc);
        int b = sc(TH.p_s, 5);
        bool l = p.x < rc.left + b, r = p.x >= rc.right - b, t = p.y < rc.top + b, bt = p.y >= rc.bottom - b;
        if (t && l) return HTTOPLEFT;
        if (t && r) return HTTOPRIGHT;
        if (bt && l) return HTBOTTOMLEFT;
        if (bt && r) return HTBOTTOMRIGHT;
        if (l) return HTLEFT;
        if (r) return HTRIGHT;
        if (t) return HTTOP;
        if (bt) return HTBOTTOM;
        /* Drag top or bottom bar empty area to move popup */
        int py = p.y - rc.top;
        if (py < sc(TH.p_s, 36) || p.y >= rc.bottom - sc(TH.p_s, 38))
            return HTCAPTION;
        return HTCLIENT;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, TH.pal.text);
        SetBkColor((HDC)wp, TH.pal.edit_bg);
        return (LRESULT)TH.pal.br_edit;
    case WM_CTLCOLORBTN:
        SetTextColor((HDC)wp, TH.pal.text);
        SetBkColor((HDC)wp, TH.pal.bar);
        return (LRESULT)TH.pal.br_bar;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && !TH.p_pinned && !TH.p_combo_open) {
            HWND next = (HWND)lp;
            bool keep = false;
            if (next) {
                WCHAR cls[32] = L"";
                GetClassNameW(next, cls, COUNTOF(cls));
                if (!lstrcmpW(cls, L"ComboLBox") || next == h || IsChild(h, next))
                    keep = true;
            }
            if (!keep)
                ShowWindow(h, SW_HIDE);
        }
        return 0;
    case WM_TIMER:
        if (wp == TMR_TR_COPIED) {
            KillTimer(h, TMR_TR_COPIED);
            if (TH.p_det[0]) {
                wsprintfW(TH.p_status, L"%s \x2192 %s", lang_display_name(TH.p_det),
                          lang_display_name(TH.p_act_dst));
                InvalidateRect(h, NULL, FALSE);
            }
        }
        return 0;
    case WM_APP_TR_TTS:
        lstrcpynW(TH.p_status, T(TR_TTS_FAILED), COUNTOF(TH.p_status));
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id == PID_SRC || id == PID_DST || id == PID_SVC) {
            if (code == CBN_DROPDOWN) {
                TH.p_combo_open = true;
            } else if (code == CBN_CLOSEUP) {
                TH.p_combo_open = false;
            } else if (code == CBN_SELCHANGE && TH.p_input) {
                start_translate(0, TH.p_input);
            }
            return 0;
        }
        if (code != BN_CLICKED && id != IDCANCEL)
            return 0;
        switch (id) {
        case PID_CLOSE:
        case IDCANCEL:
            ShowWindow(h, SW_HIDE);
            break;
        case PID_SWAP:
            popup_swap_langs();
            break;
        case PID_PIN_POP:
            TH.p_pinned = SendMessageW(TH.p_pinpop, BM_GETCHECK, 0, 0) == BST_CHECKED;
            break;
        case PID_DICT: {
            WCHAR *txt = TH.p_input ? wcs_dup(TH.p_input, -1) : NULL;
            ShowWindow(h, SW_HIDE);
            dict_win_open(txt ? txt : L"");
            mem_free(txt);
            break;
        }
        case PID_EXPAND: {
            WCHAR *txt = TH.p_input ? wcs_dup(TH.p_input, -1) : NULL;
            ShowWindow(h, SW_HIDE);
            main_win_open(txt ? txt : L"");
            mem_free(txt);
            break;
        }
        case PID_COPY:
            popup_copy();
            break;
        case PID_REPLACE:
            popup_replace();
            break;
        case PID_PIN_SCR:
            if (TH.p_clean.n) {
                pin_to_screen(TH.p_clean.p);
                if (!TH.p_pinned)
                    ShowWindow(h, SW_HIDE);
            }
            break;
        case PID_LISTEN:
            if (TH.p_clean.n)
                tts_speak(TH.p_act_dst, TH.p_clean.p, h);
            break;
        }
        return 0;
    }
    case WM_CLOSE:
        ShowWindow(h, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static void popup_destroy(void)
{
    if (TH.pop) {
        DestroyWindow(TH.pop);
        TH.pop = NULL;
    }
    if (TH.p_font) { DeleteObject(TH.p_font); TH.p_font = NULL; }
    if (TH.p_font_sm) { DeleteObject(TH.p_font_sm); TH.p_font_sm = NULL; }
}

static void popup_ensure(float s)
{
    if (TH.pop && fabsf(TH.p_s - s) > 0.01f)
        popup_destroy();
    if (TH.pop)
        return;
    WNDCLASSW wc = {0};
    wc.style = CS_DROPSHADOW;
    wc.lpfnWndProc = popup_proc;
    wc.hInstance = TH.inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = TR_POPUP_CLASS;
    RegisterClassW(&wc);

    TH.p_s = s;
    TH.p_font = make_font(s, 14.f);
    TH.p_font_sm = make_font(s, 12.f);
    TH.pop = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_CONTROLPARENT,
                             TR_POPUP_CLASS, T(TR_TITLE), WS_POPUP | WS_CLIPCHILDREN,
                             0, 0, sc(s, 480), sc(s, 260), NULL, NULL, TH.inst, NULL);
    if (!TH.pop)
        return;
    int round = 2;
    DwmSetWindowAttribute(TH.pop, DWMWA_WINDOW_CORNER_PREFERENCE, &round, sizeof round);
    BOOL dark = TH.pal.dark ? TRUE : FALSE;
    DwmSetWindowAttribute(TH.pop, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof dark);

    DWORD cb = WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL;
    DWORD btn = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
    TH.p_src     = CreateWindowExW(0, L"COMBOBOX", NULL, cb, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_SRC, TH.inst, NULL);
    TH.p_swap    = CreateWindowExW(0, L"BUTTON", L"\x21C4", btn, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_SWAP, TH.inst, NULL);
    TH.p_dst     = CreateWindowExW(0, L"COMBOBOX", NULL, cb, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_DST, TH.inst, NULL);
    TH.p_svc     = CreateWindowExW(0, L"COMBOBOX", NULL, cb, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_SVC, TH.inst, NULL);
    TH.p_pinpop  = CreateWindowExW(0, L"BUTTON", T(TR_BTN_TOP), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE,
                                   0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_PIN_POP, TH.inst, NULL);
    TH.p_dict    = CreateWindowExW(0, L"BUTTON", T(D_BTN_DICT), btn, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_DICT, TH.inst, NULL);
    TH.p_expand  = CreateWindowExW(0, L"BUTTON", T(TR_BTN_EXPAND), btn, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_EXPAND, TH.inst, NULL);
    TH.p_close   = CreateWindowExW(0, L"BUTTON", L"\x00D7", btn, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_CLOSE, TH.inst, NULL);
    TH.p_edit    = CreateWindowExW(0, L"EDIT", NULL,
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL,
                                   0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_EDIT, TH.inst, NULL);
    TH.p_listen  = CreateWindowExW(0, L"BUTTON", T(TR_BTN_LISTEN), btn, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_LISTEN, TH.inst, NULL);
    TH.p_pinscr  = CreateWindowExW(0, L"BUTTON", T(TR_BTN_PIN), btn, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_PIN_SCR, TH.inst, NULL);
    TH.p_replace = CreateWindowExW(0, L"BUTTON", T(TR_BTN_REPLACE), btn, 0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_REPLACE, TH.inst, NULL);
    TH.p_copy    = CreateWindowExW(0, L"BUTTON", T(TR_BTN_COPY), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                   0, 0, 0, 0, TH.pop, (HMENU)(INT_PTR)PID_COPY, TH.inst, NULL);

    HWND ctls[] = {TH.p_src, TH.p_swap, TH.p_dst, TH.p_svc, TH.p_pinpop, TH.p_dict, TH.p_expand, TH.p_close,
                   TH.p_listen, TH.p_pinscr, TH.p_replace, TH.p_copy};
    for (int i = 0; i < COUNTOF(ctls); i++) {
        SendMessageW(ctls[i], WM_SETFONT, (WPARAM)TH.p_font_sm, 0);
        apply_control_theme(ctls[i]);
    }
    SendMessageW(TH.p_edit, WM_SETFONT, (WPARAM)TH.p_font, 0);
    SendMessageW(TH.p_edit, EM_SETLIMITTEXT, 0, 0);
    apply_control_theme(TH.p_edit);

    fill_lang_combo(TH.p_src, true, TH.cfg.trans_src);
    fill_lang_combo(TH.p_dst, false, TH.cfg.trans_dst);
    fill_svc_combo(TH.p_svc, TH.cfg.trans_service);
    TH.p_pinned = TH.cfg.trans_popup_pin;
    SendMessageW(TH.p_pinpop, BM_SETCHECK, TH.p_pinned ? BST_CHECKED : BST_UNCHECKED, 0);
}

static void popup_open(const WCHAR *text, POINT at, HWND target)
{
    float s = dpi_scale_at(at);
    popup_ensure(s);
    if (!TH.pop)
        return;
    TH.p_target = target;
    mem_free(TH.p_input);
    TH.p_input = wcs_dup(text ? text : L"", -1);
    TH.p_clean.n = 0;
    TH.p_det[0] = 0;
    lstrcpynW(TH.p_act_dst, TH.cfg.trans_dst, COUNTOF(TH.p_act_dst));
    /* Reset source/dest/service to user preferences when freshly opening hidden popup */
    if (!IsWindowVisible(TH.pop)) {
        fill_lang_combo(TH.p_src, true, TH.cfg.trans_src);
        fill_lang_combo(TH.p_dst, false, TH.cfg.trans_dst);
        fill_svc_combo(TH.p_svc, TH.cfg.trans_service);
        TH.p_pinned = TH.cfg.trans_popup_pin;
        SendMessageW(TH.p_pinpop, BM_SETCHECK, TH.p_pinned ? BST_CHECKED : BST_UNCHECKED, 0);
    }

    int pw = sc(s, 480), ph = sc(s, 260);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST), &mi);
    RECT wa = mi.rcWork;
    int x = CLAMPI(at.x + sc(s, 10), wa.left + sc(s, 8), MAXI(wa.left + sc(s, 8), wa.right - pw - sc(s, 8)));
    int y = at.y + sc(s, 18);
    if (y + ph > wa.bottom - sc(s, 8))
        y = at.y - ph - sc(s, 14);
    y = CLAMPI(y, wa.top + sc(s, 8), MAXI(wa.top + sc(s, 8), wa.bottom - ph - sc(s, 8)));

    SetWindowTextW(TH.p_edit, T(TR_WORKING));
    SetWindowPos(TH.pop, HWND_TOPMOST, x, y, pw, ph, SWP_SHOWWINDOW);
    popup_layout();
    SetForegroundWindow(TH.pop);
    SetFocus(TH.p_edit);
    start_translate(0, TH.p_input);
}

/* ---- Main 2-Pane Translator Window (`sniplite.trans.win` — QTranslate style) ---- */

static void main_win_layout(void)
{
    if (!TH.win)
        return;
    RECT rc;
    GetClientRect(TH.win, &rc);
    float s = TH.w_s;
    int pad = sc(s, 10), gap = sc(s, 6);
    int bar1_h = sc(s, 30), bar2_h = sc(s, 28), status_h = sc(s, 24);
    int mid_h = bar1_h + bar2_h + gap;
    int body_h = MAXI(sc(s, 120), rc.bottom - pad * 2 - mid_h - status_h);
    int top_h = body_h * 42 / 100;
    int bot_h = body_h - top_h;

    /* Top source edit */
    SetWindowPos(TH.w_src_edit, NULL, pad, pad, MAXI(40, rc.right - pad * 2), top_h, SWP_NOZORDER | SWP_NOACTIVATE);

    /* Middle toolbar row 1: [Src] [⇄] [Dst] [Svc] [Translate] [Top] */
    int y1 = pad + top_h + gap;
    int ch = sc(s, 24);
    int w_top = sc(s, 70), w_go = sc(s, 66), w_sw = sc(s, 28);
    int rx = rc.right - pad;
    rx -= w_top;
    SetWindowPos(TH.w_top, NULL, rx, y1, w_top, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    rx -= gap + w_go;
    SetWindowPos(TH.w_go, NULL, rx, y1, w_go, ch, SWP_NOZORDER | SWP_NOACTIVATE);

    int avail = MAXI(sc(s, 200), rx - pad - gap);
    int w_svc = CLAMPI(avail * 28 / 100, sc(s, 84), sc(s, 120));
    int w_lang = MAXI(sc(s, 72), (avail - w_sw - w_svc - gap * 3) / 2);
    int x = pad;
    SetWindowPos(TH.w_src_lang, NULL, x, y1, w_lang, sc(s, 220), SWP_NOZORDER | SWP_NOACTIVATE);
    x += w_lang + gap;
    SetWindowPos(TH.w_swap, NULL, x, y1, w_sw, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    x += w_sw + gap;
    SetWindowPos(TH.w_dst_lang, NULL, x, y1, w_lang, sc(s, 220), SWP_NOZORDER | SWP_NOACTIVATE);
    x += w_lang + gap;
    SetWindowPos(TH.w_svc, NULL, x, y1, w_svc, sc(s, 120), SWP_NOZORDER | SWP_NOACTIVATE);

    /* Middle toolbar row 2: [Listen src] [Listen dst] [Copy] [Pin] [Dict] ... [Clear] */
    int y2 = y1 + bar1_h;
    int bch = sc(s, 23);
    int bw1 = sc(s, 74), bw2 = sc(s, 74), bw3 = sc(s, 68), bw4 = sc(s, 54), bw_dict = sc(s, 60), bw5 = sc(s, 54);
    x = pad;
    SetWindowPos(TH.w_listen_src, NULL, x, y2, bw1, bch, SWP_NOZORDER | SWP_NOACTIVATE);
    x += bw1 + gap;
    SetWindowPos(TH.w_listen_dst, NULL, x, y2, bw2, bch, SWP_NOZORDER | SWP_NOACTIVATE);
    x += bw2 + gap;
    SetWindowPos(TH.w_copy, NULL, x, y2, bw3, bch, SWP_NOZORDER | SWP_NOACTIVATE);
    x += bw3 + gap;
    SetWindowPos(TH.w_pinscr, NULL, x, y2, bw4, bch, SWP_NOZORDER | SWP_NOACTIVATE);
    x += bw4 + gap;
    SetWindowPos(TH.w_dict, NULL, x, y2, bw_dict, bch, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(TH.w_clear, NULL, rc.right - pad - bw5, y2, bw5, bch, SWP_NOZORDER | SWP_NOACTIVATE);

    /* Bottom result edit */
    int y3 = y2 + bar2_h;
    SetWindowPos(TH.w_dst_edit, NULL, pad, y3, MAXI(40, rc.right - pad * 2), MAXI(40, bot_h), SWP_NOZORDER | SWP_NOACTIVATE);
}

static void main_win_paint(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT rc;
    GetClientRect(h, &rc);
    FillRect(dc, &rc, TH.pal.br_bg);
    float s = TH.w_s;
    int sh = sc(s, 24);
    RECT sb = {sc(s, 10), rc.bottom - sh, rc.right - sc(s, 10), rc.bottom};
    if (TH.w_status[0]) {
        HGDIOBJ of = SelectObject(dc, TH.w_font_sm);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, TH.pal.subtext);
        DrawTextW(dc, TH.w_status, -1, &sb, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, of);
    }
    EndPaint(h, &ps);
}

static WCHAR *get_edit_text(HWND ed)
{
    int n = GetWindowTextLengthW(ed);
    WCHAR *t = mem_alloc(((size_t)n + 1) * sizeof(WCHAR));
    if (t)
        GetWindowTextW(ed, t, n + 1);
    return t;
}

static void main_win_translate_now(void)
{
    KillTimer(TH.win, TMR_TR_DEBOUNCE);
    WCHAR *t = get_edit_text(TH.w_src_edit);
    if (t) {
        start_translate(1, t);
        mem_free(t);
    }
}

static void main_win_swap(void)
{
    WCHAR src[16], dst[16];
    combo_get_lang(TH.w_src_lang, true, src, COUNTOF(src));
    combo_get_lang(TH.w_dst_lang, false, dst, COUNTOF(dst));
    const WCHAR *new_src = dst;
    const WCHAR *new_dst = arg_eq(src, L"auto") ? (TH.w_det[0] ? TH.w_det : TH.cfg.trans_alt) : src;
    if (lang_same(new_src, new_dst))
        new_dst = lang_same(new_src, L"vi") ? L"en" : L"vi";
    fill_lang_combo(TH.w_src_lang, true, new_src);
    fill_lang_combo(TH.w_dst_lang, false, new_dst);
    /* If there is already a translation, move it into source box for reverse translation */
    if (TH.w_clean.n) {
        TH.w_ignore_change = true;
        SetWindowTextW(TH.w_src_edit, TH.w_clean.p);
        TH.w_ignore_change = false;
    }
    main_win_translate_now();
}

static void main_win_copy(void)
{
    if (!TH.w_clean.n)
        return;
    if (clip_put_text(TH.win, TH.w_clean.p)) {
        lstrcpynW(TH.w_status, T(TR_COPIED), COUNTOF(TH.w_status));
        InvalidateRect(TH.win, NULL, FALSE);
    }
}

static LRESULT CALLBACK main_win_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        main_win_paint(h);
        return 0;
    case WM_SIZE:
        main_win_layout();
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = sc(TH.w_s, 480);
        mm->ptMinTrackSize.y = sc(TH.w_s, 320);
        return 0;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, TH.pal.text);
        SetBkColor((HDC)wp, TH.pal.edit_bg);
        return (LRESULT)TH.pal.br_edit;
    case WM_CTLCOLORBTN:
        SetTextColor((HDC)wp, TH.pal.text);
        SetBkColor((HDC)wp, TH.pal.bg);
        return (LRESULT)TH.pal.br_bg;
    case WM_TIMER:
        if (wp == TMR_TR_DEBOUNCE) {
            KillTimer(h, TMR_TR_DEBOUNCE);
            main_win_translate_now();
        }
        return 0;
    case WM_APP_TR_TTS:
        lstrcpynW(TH.w_status, T(TR_TTS_FAILED), COUNTOF(TH.w_status));
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id == WID_SRC_EDIT && code == EN_CHANGE && !TH.w_ignore_change && TH.cfg.trans_instant) {
            SetTimer(h, TMR_TR_DEBOUNCE, 600, NULL);
            return 0;
        }
        if ((id == WID_SRC_LANG || id == WID_DST_LANG || id == WID_SVC) && code == CBN_SELCHANGE) {
            main_win_translate_now();
            return 0;
        }
        if (code != BN_CLICKED)
            return 0;
        switch (id) {
        case WID_TRANSLATE:
            main_win_translate_now();
            break;
        case WID_SWAP:
            main_win_swap();
            break;
        case WID_TOP:
            TH.w_topmost = SendMessageW(TH.w_top, BM_GETCHECK, 0, 0) == BST_CHECKED;
            SetWindowPos(h, TH.w_topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            break;
        case WID_COPY:
            main_win_copy();
            break;
        case WID_PIN_SCR:
            if (TH.w_clean.n)
                pin_to_screen(TH.w_clean.p);
            break;
        case WID_DICT: {
            WCHAR *t = get_edit_text(TH.w_src_edit);
            dict_win_open(t ? t : L"");
            mem_free(t);
            break;
        }
        case WID_CLEAR:
            TH.w_ignore_change = true;
            SetWindowTextW(TH.w_src_edit, L"");
            TH.w_ignore_change = false;
            SetWindowTextW(TH.w_dst_edit, L"");
            TH.w_clean.n = 0;
            TH.w_status[0] = 0;
            InvalidateRect(h, NULL, FALSE);
            SetFocus(TH.w_src_edit);
            break;
        case WID_LISTEN_SRC: {
            WCHAR *t = get_edit_text(TH.w_src_edit);
            WCHAR src[16];
            combo_get_lang(TH.w_src_lang, true, src, COUNTOF(src));
            if (t && *t)
                tts_speak(arg_eq(src, L"auto") ? (TH.w_det[0] ? TH.w_det : L"en") : src, t, h);
            mem_free(t);
            break;
        }
        case WID_LISTEN_DST:
            if (TH.w_clean.n)
                tts_speak(TH.w_act_dst, TH.w_clean.p, h);
            break;
        }
        return 0;
    }
    case WM_CLOSE:
        ShowWindow(h, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static void main_win_destroy(void)
{
    if (TH.win) {
        DestroyWindow(TH.win);
        TH.win = NULL;
    }
    if (TH.w_font) { DeleteObject(TH.w_font); TH.w_font = NULL; }
    if (TH.w_font_sm) { DeleteObject(TH.w_font_sm); TH.w_font_sm = NULL; }
}

static void main_win_ensure(float s)
{
    if (TH.win)
        return;
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = main_win_proc;
    wc.hInstance = TH.inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadImageW(TH.inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    wc.lpszClassName = TR_WIN_CLASS;
    RegisterClassW(&wc);

    TH.w_s = s;
    TH.w_font = make_font(s, 15.f);
    TH.w_font_sm = make_font(s, 12.f);
    int ww = sc(s, 620), wh = sc(s, 450);
    POINT pt;
    GetCursorPos(&pt);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
    int x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - ww) / 2;
    int y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - wh) / 2;

    TH.win = CreateWindowExW(WS_EX_APPWINDOW | WS_EX_CONTROLPARENT, TR_WIN_CLASS, T(TR_TITLE),
                             WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, ww, wh, NULL, NULL, TH.inst, NULL);
    if (!TH.win)
        return;
    BOOL dark = TH.pal.dark ? TRUE : FALSE;
    DwmSetWindowAttribute(TH.win, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof dark);

    DWORD cb = WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL;
    DWORD btn = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
    TH.w_src_edit   = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", NULL,
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                      0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_SRC_EDIT, TH.inst, NULL);
    TH.w_src_lang   = CreateWindowExW(0, L"COMBOBOX", NULL, cb, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_SRC_LANG, TH.inst, NULL);
    TH.w_swap       = CreateWindowExW(0, L"BUTTON", L"\x21C4", btn, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_SWAP, TH.inst, NULL);
    TH.w_dst_lang   = CreateWindowExW(0, L"COMBOBOX", NULL, cb, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_DST_LANG, TH.inst, NULL);
    TH.w_svc        = CreateWindowExW(0, L"COMBOBOX", NULL, cb, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_SVC, TH.inst, NULL);
    TH.w_go         = CreateWindowExW(0, L"BUTTON", T(TR_BTN_TRANSLATE), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                      0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_TRANSLATE, TH.inst, NULL);
    TH.w_top        = CreateWindowExW(0, L"BUTTON", T(TR_BTN_TOP), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE,
                                      0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_TOP, TH.inst, NULL);
    TH.w_listen_src = CreateWindowExW(0, L"BUTTON", T(TR_BTN_LISTEN_SRC), btn, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_LISTEN_SRC, TH.inst, NULL);
    TH.w_listen_dst = CreateWindowExW(0, L"BUTTON", T(TR_BTN_LISTEN_DST), btn, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_LISTEN_DST, TH.inst, NULL);
    TH.w_copy       = CreateWindowExW(0, L"BUTTON", T(TR_BTN_COPY), btn, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_COPY, TH.inst, NULL);
    TH.w_pinscr     = CreateWindowExW(0, L"BUTTON", T(TR_BTN_PIN), btn, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_PIN_SCR, TH.inst, NULL);
    TH.w_dict       = CreateWindowExW(0, L"BUTTON", T(D_BTN_DICT), btn, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_DICT, TH.inst, NULL);
    TH.w_clear      = CreateWindowExW(0, L"BUTTON", T(TR_BTN_CLEAR), btn, 0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_CLEAR, TH.inst, NULL);
    TH.w_dst_edit   = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", NULL,
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL,
                                      0, 0, 0, 0, TH.win, (HMENU)(INT_PTR)WID_DST_EDIT, TH.inst, NULL);

    HWND ctls[] = {TH.w_src_lang, TH.w_swap, TH.w_dst_lang, TH.w_svc, TH.w_go, TH.w_top,
                   TH.w_listen_src, TH.w_listen_dst, TH.w_copy, TH.w_pinscr, TH.w_dict, TH.w_clear};
    for (int i = 0; i < COUNTOF(ctls); i++) {
        SendMessageW(ctls[i], WM_SETFONT, (WPARAM)TH.w_font_sm, 0);
        apply_control_theme(ctls[i]);
    }
    SendMessageW(TH.w_src_edit, WM_SETFONT, (WPARAM)TH.w_font, 0);
    SendMessageW(TH.w_src_edit, EM_SETLIMITTEXT, 0, 0);
    SendMessageW(TH.w_dst_edit, WM_SETFONT, (WPARAM)TH.w_font, 0);
    SendMessageW(TH.w_dst_edit, EM_SETLIMITTEXT, 0, 0);
    apply_control_theme(TH.w_src_edit);
    apply_control_theme(TH.w_dst_edit);

    fill_lang_combo(TH.w_src_lang, true, TH.cfg.trans_src);
    fill_lang_combo(TH.w_dst_lang, false, TH.cfg.trans_dst);
    fill_svc_combo(TH.w_svc, TH.cfg.trans_service);
    main_win_layout();
}

static void main_win_open(const WCHAR *text)
{
    POINT pt;
    GetCursorPos(&pt);
    main_win_ensure(dpi_scale_at(pt));
    if (!TH.win)
        return;
    if (text && *text) {
        /* Normalize \n -> \r\n for source edit box */
        Str norm = {0};
        for (int i = 0; text[i]; i++) {
            if (text[i] == L'\n' && (i == 0 || text[i - 1] != L'\r'))
                str_add(&norm, L"\r\n");
            else
                str_addn(&norm, text + i, 1);
        }
        TH.w_ignore_change = true;
        SetWindowTextW(TH.w_src_edit, norm.p ? norm.p : L"");
        TH.w_ignore_change = false;
        str_free(&norm);
    }
    ShowWindow(TH.win, IsIconic(TH.win) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(TH.win);
    SetFocus(TH.w_src_edit);
    if (text && *text)
        main_win_translate_now();
}

/* ---- 2-Pane Offline Dictionary Window (`sniplite.trans.dict`) ---- */

static void dict_selected_pack_id(WCHAR *out, int cap)
{
    out[0] = 0;
    if (!TH.d_pack)
        return;
    int idx = (int)SendMessageW(TH.d_pack, CB_GETCURSEL, 0, 0);
    if (idx <= 0)
        return; /* 0 = All enabled packs */
    AcquireSRWLockExclusive(&TH.dict_lock);
    DictEngine *eng = th_dict_ensure_locked();
    int seen = 0;
    for (int i = 0; eng && i < dict_pack_count(eng); i++) {
        const DictPackInfo *p = dict_pack_at(eng, i);
        if (!p->enabled)
            continue;
        if (++seen == idx) {
            lstrcpynW(out, p->id, cap);
            break;
        }
    }
    ReleaseSRWLockExclusive(&TH.dict_lock);
}

static void dict_fill_pack_combo(void)
{
    if (!TH.d_pack)
        return;
    WCHAR prev[64] = L"";
    dict_selected_pack_id(prev, COUNTOF(prev));
    SendMessageW(TH.d_pack, CB_RESETCONTENT, 0, 0);
    SendMessageW(TH.d_pack, CB_ADDSTRING, 0, (LPARAM)T(D_ALL_PACKS));
    int sel = 0, enabled_cnt = 0;
    AcquireSRWLockExclusive(&TH.dict_lock);
    DictEngine *eng = th_dict_ensure_locked();
    for (int i = 0; eng && i < dict_pack_count(eng); i++) {
        const DictPackInfo *p = dict_pack_at(eng, i);
        if (!p->enabled)
            continue;
        enabled_cnt++;
        SendMessageW(TH.d_pack, CB_ADDSTRING, 0, (LPARAM)p->name);
        if (prev[0] && arg_eq(prev, p->id))
            sel = enabled_cnt;
    }
    ReleaseSRWLockExclusive(&TH.dict_lock);
    SendMessageW(TH.d_pack, CB_SETCURSEL, (WPARAM)sel, 0);
}

static void dict_suggest_cb(const WCHAR *word, void *ctx)
{
    (void)ctx;
    SendMessageW(TH.d_list, LB_ADDSTRING, 0, (LPARAM)word);
}

static void dict_show_word(const WCHAR *word)
{
    if (!TH.dwin)
        return;
    WCHAR pack_id[64] = L"", mpack[128] = L"", msrc[16] = L"";
    dict_selected_pack_id(pack_id, COUNTOF(pack_id));

    Str res = {0};
    int npacks = 0;
    bool found = false;
    AcquireSRWLockExclusive(&TH.dict_lock);
    DictEngine *eng = th_dict_ensure_locked();
    npacks = eng ? dict_pack_count(eng) : 0;
    if (eng && word && *word)
        found = dict_lookup(eng, pack_id[0] ? pack_id : NULL, word, &res, mpack, COUNTOF(mpack), msrc, COUNTOF(msrc));
    ReleaseSRWLockExclusive(&TH.dict_lock);

    str_free(&TH.d_def_text);
    lstrcpynW(TH.d_word, word ? word : L"", COUNTOF(TH.d_word));
    lstrcpynW(TH.d_src, msrc[0] ? msrc : guess_lang(TH.d_word, L"vi"), COUNTOF(TH.d_src));

    if (npacks == 0) {
        SetWindowTextW(TH.d_def, T(D_NO_PACKS));
        wsprintfW(TH.d_status, T(D_PACKS_LOADED), 0);
    } else if (!word || !*word) {
        SetWindowTextW(TH.d_def, L"");
        wsprintfW(TH.d_status, T(D_PACKS_LOADED), npacks);
    } else if (found && res.n) {
        TH.d_def_text = res;
        memset(&res, 0, sizeof res);
        SetWindowTextW(TH.d_def, TH.d_def_text.p);
        lstrcpynW(TH.d_status, mpack[0] ? mpack : T(TR_SVC_DICT), COUNTOF(TH.d_status));
    } else {
        SetWindowTextW(TH.d_def, T(D_NOT_FOUND));
        wsprintfW(TH.d_status, T(D_PACKS_LOADED), npacks);
    }
    str_free(&res);
    InvalidateRect(TH.dwin, NULL, FALSE);
}

static void dict_on_query_change(bool lookup_now)
{
    if (!TH.dwin)
        return;
    WCHAR *q = get_edit_text(TH.d_search);
    WCHAR *trimmed = trim_dup(q);
    mem_free(q);

    WCHAR pack_id[64] = L"";
    dict_selected_pack_id(pack_id, COUNTOF(pack_id));

    SendMessageW(TH.d_list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(TH.d_list, LB_RESETCONTENT, 0, 0);
    int npacks = 0, nsug = 0;
    AcquireSRWLockExclusive(&TH.dict_lock);
    DictEngine *eng = th_dict_ensure_locked();
    npacks = eng ? dict_pack_count(eng) : 0;
    if (eng && npacks > 0)
        nsug = dict_suggest(eng, pack_id[0] ? pack_id : NULL, trimmed ? trimmed : L"", 50, dict_suggest_cb, NULL);
    ReleaseSRWLockExclusive(&TH.dict_lock);
    SendMessageW(TH.d_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(TH.d_list, NULL, TRUE);

    if (npacks == 0) {
        dict_show_word(L"");
    } else if (trimmed && *trimmed) {
        /* Try exact/morphological lookup first; if none while typing, preview top suggestion */
        WCHAR mpack[128] = L"", msrc[16] = L"";
        Str res = {0};
        AcquireSRWLockExclusive(&TH.dict_lock);
        DictEngine *e2 = th_dict_ensure_locked();
        bool exact = e2 && dict_lookup(e2, pack_id[0] ? pack_id : NULL, trimmed, &res, mpack, COUNTOF(mpack), msrc, COUNTOF(msrc));
        ReleaseSRWLockExclusive(&TH.dict_lock);
        if (exact && res.n) {
            str_free(&TH.d_def_text);
            TH.d_def_text = res;
            memset(&res, 0, sizeof res);
            lstrcpynW(TH.d_word, trimmed, COUNTOF(TH.d_word));
            lstrcpynW(TH.d_src, msrc[0] ? msrc : guess_lang(trimmed, L"vi"), COUNTOF(TH.d_src));
            SetWindowTextW(TH.d_def, TH.d_def_text.p);
            lstrcpynW(TH.d_status, mpack[0] ? mpack : T(TR_SVC_DICT), COUNTOF(TH.d_status));
            if (nsug > 0) SendMessageW(TH.d_list, LB_SETCURSEL, 0, 0);
            InvalidateRect(TH.dwin, NULL, FALSE);
        } else if (!lookup_now && nsug > 0) {
            WCHAR top[128] = L"";
            SendMessageW(TH.d_list, LB_SETCURSEL, 0, 0);
            SendMessageW(TH.d_list, LB_GETTEXT, 0, (LPARAM)top);
            dict_show_word(top);
        } else {
            dict_show_word(trimmed);
        }
        str_free(&res);
    } else {
        dict_show_word(L"");
    }
    mem_free(trimmed);
}

static void dict_win_layout(void)
{
    if (!TH.dwin)
        return;
    RECT rc;
    GetClientRect(TH.dwin, &rc);
    float s = TH.d_s;
    int pad = sc(s, 10), gap = sc(s, 6);
    int top_h = sc(s, 36), bot_h = sc(s, 38), ch = sc(s, 24);
    int ty = (top_h - ch) / 2;

    int w_top = sc(s, 64), w_store = sc(s, 96), w_pack = CLAMPI(rc.right * 26 / 100, sc(s, 130), sc(s, 200));
    int rx = rc.right - pad;
    rx -= w_top;
    SetWindowPos(TH.d_top, NULL, rx, ty, w_top, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    rx -= gap + w_store;
    SetWindowPos(TH.d_store, NULL, rx, ty, w_store, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    rx -= gap + w_pack;
    SetWindowPos(TH.d_pack, NULL, rx, ty, w_pack, sc(s, 200), SWP_NOZORDER | SWP_NOACTIVATE);
    int w_search = MAXI(sc(s, 100), rx - pad - gap);
    SetWindowPos(TH.d_search, NULL, pad, ty, w_search, ch, SWP_NOZORDER | SWP_NOACTIVATE);

    /* Body split-pane: left suggestion listbox + right definition viewer */
    int body_y = top_h + sc(s, 4);
    int body_h = MAXI(sc(s, 80), rc.bottom - top_h - bot_h - sc(s, 8));
    int list_w = CLAMPI((rc.right - pad * 2) * 32 / 100, sc(s, 150), sc(s, 240));
    SetWindowPos(TH.d_list, NULL, pad, body_y, list_w, body_h, SWP_NOZORDER | SWP_NOACTIVATE);
    int def_x = pad + list_w + gap;
    SetWindowPos(TH.d_def, NULL, def_x, body_y, MAXI(sc(s, 120), rc.right - def_x - pad), body_h, SWP_NOZORDER | SWP_NOACTIVATE);

    /* Bottom bar: status on left, [Listen] [Pin] [Translate] [Copy] on right */
    int by = rc.bottom - bot_h + (bot_h - ch) / 2;
    int bw_copy = sc(s, 72), bw_tr = sc(s, 62), bw_pin = sc(s, 54), bw_lis = sc(s, 54);
    int brx = rc.right - pad;
    brx -= bw_copy;
    SetWindowPos(TH.d_copy, NULL, brx, by, bw_copy, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    brx -= gap + bw_tr;
    SetWindowPos(TH.d_trans, NULL, brx, by, bw_tr, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    brx -= gap + bw_pin;
    SetWindowPos(TH.d_pinscr, NULL, brx, by, bw_pin, ch, SWP_NOZORDER | SWP_NOACTIVATE);
    brx -= gap + bw_lis;
    SetWindowPos(TH.d_listen, NULL, brx, by, bw_lis, ch, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void dict_win_paint(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT rc;
    GetClientRect(h, &rc);
    float s = TH.d_s;
    int top_h = sc(s, 36), bot_h = sc(s, 38);
    FillRect(dc, &rc, TH.pal.br_bg);
    RECT top = {0, 0, rc.right, top_h};
    RECT bot = {0, rc.bottom - bot_h, rc.right, rc.bottom};
    FillRect(dc, &top, TH.pal.br_bar);
    FillRect(dc, &bot, TH.pal.br_bar);
    HBRUSH line = CreateSolidBrush(TH.pal.border);
    RECT l1 = {0, top_h - 1, rc.right, top_h};
    RECT l2 = {0, bot.top, rc.right, bot.top + 1};
    FillRect(dc, &l1, line);
    FillRect(dc, &l2, line);
    DeleteObject(line);
    if (TH.d_status[0]) {
        HGDIOBJ of = SelectObject(dc, TH.d_font_sm);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, TH.pal.subtext);
        RECT sr = {sc(s, 10), bot.top, MAXI(sc(s, 80), rc.right - sc(s, 276)), bot.bottom};
        DrawTextW(dc, TH.d_status, -1, &sr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, of);
    }
    EndPaint(h, &ps);
}

static void dict_win_copy(void)
{
    if (!TH.d_def_text.n)
        return;
    if (clip_put_text(TH.dwin, TH.d_def_text.p)) {
        lstrcpynW(TH.d_status, T(TR_COPIED), COUNTOF(TH.d_status));
        InvalidateRect(TH.dwin, NULL, FALSE);
    }
}

static LRESULT CALLBACK dict_win_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        dict_win_paint(h);
        return 0;
    case WM_SIZE:
        dict_win_layout();
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = sc(TH.d_s, 540);
        mm->ptMinTrackSize.y = sc(TH.d_s, 360);
        return 0;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, TH.pal.text);
        SetBkColor((HDC)wp, TH.pal.edit_bg);
        return (LRESULT)TH.pal.br_edit;
    case WM_CTLCOLORBTN:
        SetTextColor((HDC)wp, TH.pal.text);
        SetBkColor((HDC)wp, TH.pal.bar);
        return (LRESULT)TH.pal.br_bar;
    case WM_APP_TR_TTS:
        lstrcpynW(TH.d_status, T(TR_TTS_FAILED), COUNTOF(TH.d_status));
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id == DID_SEARCH && code == EN_CHANGE && !TH.d_ignore_change) {
            dict_on_query_change(false);
            return 0;
        }
        if (id == DID_PACK && code == CBN_SELCHANGE) {
            dict_on_query_change(true);
            return 0;
        }
        if (id == DID_LIST && (code == LBN_SELCHANGE || code == LBN_DBLCLK)) {
            int sel = (int)SendMessageW(TH.d_list, LB_GETCURSEL, 0, 0);
            if (sel >= 0) {
                WCHAR w[128] = L"";
                SendMessageW(TH.d_list, LB_GETTEXT, (WPARAM)sel, (LPARAM)w);
                if (w[0]) {
                    if (code == LBN_DBLCLK) {
                        TH.d_ignore_change = true;
                        SetWindowTextW(TH.d_search, w);
                        TH.d_ignore_change = false;
                    }
                    dict_show_word(w);
                }
            }
            return 0;
        }
        if (code != BN_CLICKED)
            return 0;
        switch (id) {
        case DID_STORE:
            open_dict_store_settings();
            break;
        case DID_TOP:
            TH.d_topmost = SendMessageW(TH.d_top, BM_GETCHECK, 0, 0) == BST_CHECKED;
            SetWindowPos(h, TH.d_topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            break;
        case DID_LISTEN:
            if (TH.d_word[0])
                tts_speak(TH.d_src, TH.d_word, h);
            break;
        case DID_PIN_SCR:
            if (TH.d_def_text.n)
                pin_to_screen(TH.d_def_text.p);
            break;
        case DID_TRANS: {
            WCHAR *t = get_edit_text(TH.d_search);
            main_win_open(TH.d_word[0] ? TH.d_word : (t ? t : L""));
            mem_free(t);
            break;
        }
        case DID_COPY:
            dict_win_copy();
            break;
        }
        return 0;
    }
    case WM_CLOSE:
        ShowWindow(h, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static void dict_win_destroy(void)
{
    if (TH.dwin) {
        DestroyWindow(TH.dwin);
        TH.dwin = NULL;
    }
    if (TH.d_font) { DeleteObject(TH.d_font); TH.d_font = NULL; }
    if (TH.d_font_sm) { DeleteObject(TH.d_font_sm); TH.d_font_sm = NULL; }
}

static void dict_win_ensure(float s)
{
    if (TH.dwin)
        return;
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = dict_win_proc;
    wc.hInstance = TH.inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadImageW(TH.inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    wc.lpszClassName = TR_DICT_CLASS;
    RegisterClassW(&wc);

    TH.d_s = s;
    TH.d_font = make_font(s, 15.f);
    TH.d_font_sm = make_font(s, 12.f);
    int ww = sc(s, 720), wh = sc(s, 480);
    POINT pt;
    GetCursorPos(&pt);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
    int x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - ww) / 2;
    int y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - wh) / 2;

    TH.dwin = CreateWindowExW(WS_EX_APPWINDOW | WS_EX_CONTROLPARENT, TR_DICT_CLASS, T(D_TITLE),
                              WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, ww, wh, NULL, NULL, TH.inst, NULL);
    if (!TH.dwin)
        return;
    BOOL dark = TH.pal.dark ? TRUE : FALSE;
    DwmSetWindowAttribute(TH.dwin, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof dark);

    DWORD btn = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
    TH.d_search = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", NULL,
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                  0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_SEARCH, TH.inst, NULL);
    TH.d_pack   = CreateWindowExW(0, L"COMBOBOX", NULL,
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                                  0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_PACK, TH.inst, NULL);
    TH.d_store  = CreateWindowExW(0, L"BUTTON", T(D_STORE_BTN), btn, 0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_STORE, TH.inst, NULL);
    TH.d_top    = CreateWindowExW(0, L"BUTTON", T(TR_BTN_TOP), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE,
                                  0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_TOP, TH.inst, NULL);
    TH.d_list   = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                  0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_LIST, TH.inst, NULL);
    TH.d_def    = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", NULL,
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL,
                                  0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_DEF, TH.inst, NULL);
    TH.d_listen = CreateWindowExW(0, L"BUTTON", T(TR_BTN_LISTEN), btn, 0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_LISTEN, TH.inst, NULL);
    TH.d_pinscr = CreateWindowExW(0, L"BUTTON", T(TR_BTN_PIN), btn, 0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_PIN_SCR, TH.inst, NULL);
    TH.d_trans  = CreateWindowExW(0, L"BUTTON", T(TR_BTN_TRANSLATE), btn, 0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_TRANS, TH.inst, NULL);
    TH.d_copy   = CreateWindowExW(0, L"BUTTON", T(TR_BTN_COPY), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                  0, 0, 0, 0, TH.dwin, (HMENU)(INT_PTR)DID_COPY, TH.inst, NULL);

    HWND sm[] = {TH.d_pack, TH.d_store, TH.d_top, TH.d_listen, TH.d_pinscr, TH.d_trans, TH.d_copy};
    for (int i = 0; i < COUNTOF(sm); i++) {
        SendMessageW(sm[i], WM_SETFONT, (WPARAM)TH.d_font_sm, 0);
        apply_control_theme(sm[i]);
    }
    SendMessageW(TH.d_search, WM_SETFONT, (WPARAM)TH.d_font, 0);
    SendMessageW(TH.d_search, EM_SETCUEBANNER, TRUE, (LPARAM)T(D_SEARCH_HINT));
    SendMessageW(TH.d_list, WM_SETFONT, (WPARAM)TH.d_font, 0);
    SendMessageW(TH.d_def, WM_SETFONT, (WPARAM)TH.d_font, 0);
    SendMessageW(TH.d_def, EM_SETLIMITTEXT, 0, 0);
    apply_control_theme(TH.d_search);
    apply_control_theme(TH.d_list);
    apply_control_theme(TH.d_def);
    dict_win_layout();
}

static void dict_win_open(const WCHAR *word)
{
    POINT pt;
    GetCursorPos(&pt);
    dict_win_ensure(dpi_scale_at(pt));
    if (!TH.dwin)
        return;
    dict_fill_pack_combo();
    if (word && *word) {
        /* Trim to first line (max 120 chars) for dictionary search */
        WCHAR q[128];
        int o = 0;
        for (const WCHAR *p = word; *p && *p != L'\r' && *p != L'\n' && o < 120; p++)
            q[o++] = *p;
        q[o] = 0;
        TH.d_ignore_change = true;
        SetWindowTextW(TH.d_search, q);
        TH.d_ignore_change = false;
    }
    ShowWindow(TH.dwin, IsIconic(TH.dwin) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(TH.dwin);
    SetFocus(TH.d_search);
    SendMessageW(TH.d_search, EM_SETSEL, 0, -1);
    dict_on_query_change(true);
}

/* ---- Result handling & Helper hub ---- */

static void on_trans_result(AsyncTrans *a)
{
    Str disp = {0};
    format_display_text(&a->res, &disp);
    const WCHAR *svc_name = a->res.service == TR_SVC_DICT     ? (a->res.dict_pack[0] ? a->res.dict_pack : T(TR_SVC_DICT))
                          : a->res.service == TR_SVC_MYMEMORY ? T(TR_SVC_MYMEMORY)
                                                              : T(TR_SVC_GOOGLE);

    if (a->which == 0 && TH.pop && a->seq == TH.p_seq) {
        SetWindowTextW(TH.p_edit, disp.p ? disp.p : L"");
        str_free(&TH.p_clean);
        if (a->res.ok) {
            TH.p_clean = a->res.translated;
            memset(&a->res.translated, 0, sizeof a->res.translated);
            lstrcpynW(TH.p_det, a->res.detected[0] ? a->res.detected : a->src, COUNTOF(TH.p_det));
            lstrcpynW(TH.p_act_dst, a->res.actual_dst, COUNTOF(TH.p_act_dst));
            if (a->res.swapped)
                fill_lang_combo(TH.p_dst, false, a->res.actual_dst);
            wsprintfW(TH.p_status, L"%s \x2192 %s \x00B7 %s", lang_display_name(TH.p_det),
                      lang_display_name(TH.p_act_dst), svc_name);
            /* Auto-expand popup height slightly if dictionary entries are present */
            if (a->res.dict.n && IsWindowVisible(TH.pop)) {
                RECT wr;
                GetWindowRect(TH.pop, &wr);
                int want_h = sc(TH.p_s, 360);
                if (wr.bottom - wr.top < want_h) {
                    MONITORINFO mi = {sizeof mi};
                    GetMonitorInfoW(MonitorFromWindow(TH.pop, MONITOR_DEFAULTTONEAREST), &mi);
                    int y = wr.top;
                    if (y + want_h > mi.rcWork.bottom - sc(TH.p_s, 8))
                        y = MAXI(mi.rcWork.top + sc(TH.p_s, 8), mi.rcWork.bottom - want_h - sc(TH.p_s, 8));
                    SetWindowPos(TH.pop, NULL, wr.left, y, wr.right - wr.left, want_h, SWP_NOZORDER | SWP_NOACTIVATE);
                }
            }
        } else {
            lstrcpynW(TH.p_status, T(TR_FAILED), COUNTOF(TH.p_status));
        }
        InvalidateRect(TH.pop, NULL, FALSE);
    } else if (a->which == 1 && TH.win && a->seq == TH.w_seq) {
        SetWindowTextW(TH.w_dst_edit, disp.p ? disp.p : L"");
        str_free(&TH.w_clean);
        if (a->res.ok) {
            TH.w_clean = a->res.translated;
            memset(&a->res.translated, 0, sizeof a->res.translated);
            lstrcpynW(TH.w_det, a->res.detected[0] ? a->res.detected : a->src, COUNTOF(TH.w_det));
            lstrcpynW(TH.w_act_dst, a->res.actual_dst, COUNTOF(TH.w_act_dst));
            if (a->res.swapped)
                fill_lang_combo(TH.w_dst_lang, false, a->res.actual_dst);
            wsprintfW(TH.w_status, L"%s \x2192 %s \x00B7 %s", lang_display_name(TH.w_det),
                      lang_display_name(TH.w_act_dst), svc_name);
        } else {
            lstrcpynW(TH.w_status, T(TR_FAILED), COUNTOF(TH.w_status));
        }
        InvalidateRect(TH.win, NULL, FALSE);
    }
    str_free(&disp);
    trans_result_free(&a->res);
    mem_free(a->text);
    mem_free(a);
}

static void on_wire_job(TransWire *w)
{
    WCHAR *text = NULL;
    if (w->map) {
        HANDLE map = (HANDLE)(UINT_PTR)w->map;
        const WCHAR *view = MapViewOfFile(map, FILE_MAP_READ, 0, 0, ((SIZE_T)w->chars + 1) * sizeof(WCHAR));
        if (view) {
            text = wcs_dup(view, (int)w->chars);
            UnmapViewOfFile(view);
        }
        CloseHandle(map);
    }
    TH.idle = GetTickCount();
    if (w->op == TR_OP_POPUP) {
        POINT at = {w->x, w->y};
        popup_open(text, at, (HWND)(UINT_PTR)w->target);
    } else if (w->op == TR_OP_WINDOW) {
        main_win_open(text);
    } else if (w->op == TR_OP_DICT) {
        dict_win_open(text);
    } else if (w->op == TR_OP_DICT_RELEASE) {
        th_dict_release();
    } else if (w->op == TR_OP_RELOAD) {
        lang_init(NULL);
        config_load(&TH.cfg);
        palette_update();
        th_dict_release();
        /* Recreate windows cleanly on next open so new language/theme applies everywhere */
        if (TH.pop && !IsWindowVisible(TH.pop))
            popup_destroy();
        if (TH.win && !IsWindowVisible(TH.win))
            main_win_destroy();
        if (TH.dwin) {
            if (IsWindowVisible(TH.dwin)) {
                dict_fill_pack_combo();
                dict_on_query_change(true);
            } else {
                dict_win_destroy();
            }
        }
    } else if (w->op == TR_OP_CLOSE) {
        PostQuitMessage(0);
    }
    mem_free(text);
    mem_free(w);
}

static bool helper_busy(void)
{
    return (TH.pop && IsWindowVisible(TH.pop)) || (TH.win && IsWindowVisible(TH.win)) ||
           (TH.dwin && IsWindowVisible(TH.dwin));
}

static LRESULT CALLBACK trans_hub_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_APP_TR_JOB:
        on_wire_job((TransWire *)lp);
        return 0;
    case WM_APP_TR_RESULT:
        on_trans_result((AsyncTrans *)lp);
        return 0;
    case WM_APP_TR_EOF:
        TH.eof = true;
        return 0;
    case WM_TIMER:
        if (wp == TMR_TR_IDLE) {
            if (helper_busy())
                TH.idle = GetTickCount();
            else if (TH.eof || GetTickCount() - TH.idle > TR_IDLE_MS)
                PostQuitMessage(0);
        }
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static DWORD WINAPI trans_pipe_thread(void *arg)
{
    (void)arg;
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    for (;;) {
        TransWire *w = mem_alloc(sizeof *w);
        DWORD got = 0;
        if (!w || !ReadFile(in, w, sizeof *w, &got, NULL) || got != sizeof *w) {
            mem_free(w);
            break;
        }
        PostMessageW(TH.hub, WM_APP_TR_JOB, 0, (LPARAM)w);
    }
    PostMessageW(TH.hub, WM_APP_TR_EOF, 0, 0);
    return 0;
}

/* `sniplite.exe --translate-cli [--service google|mymemory] [--from <l>] [--to <l>] <text>` */
static int trans_cli_run(int argc, WCHAR **argv)
{
    Config cfg;
    config_load(&cfg);
    int svc = cfg.trans_service;
    WCHAR src[16], dst[16];
    lstrcpynW(src, cfg.trans_src, COUNTOF(src));
    lstrcpynW(dst, cfg.trans_dst, COUNTOF(dst));
    Str input = {0};
    for (int i = 2; i < argc; i++) {
        if (arg_eq(argv[i], L"--service") && i + 1 < argc) {
            const WCHAR *sv = argv[++i];
            svc = arg_eq(sv, L"mymemory") ? TR_SVC_MYMEMORY : arg_eq(sv, L"dict") ? TR_SVC_DICT : TR_SVC_GOOGLE;
        } else if (arg_eq(argv[i], L"--from") && i + 1 < argc) {
            lstrcpynW(src, argv[++i], COUNTOF(src));
        } else if (arg_eq(argv[i], L"--to") && i + 1 < argc) {
            lstrcpynW(dst, argv[++i], COUNTOF(dst));
        } else {
            if (input.n)
                str_add(&input, L" ");
            str_add(&input, argv[i]);
        }
    }
    if (!input.n) {
        str_free(&input);
        return EXIT_USAGE;
    }
    InitializeSRWLock(&TH.dict_lock);
    TH.cfg = cfg;
    TransResult r;
    translate_run(svc, src, dst, cfg.trans_alt, cfg.trans_dst, input.p, cfg.dict_in_translate, &r);
    th_dict_release();
    str_free(&input);
    Str out = {0};
    format_display_text(&r, &out);
    str_add(&out, L"\r\n");
    int n = WideCharToMultiByte(CP_UTF8, 0, out.p, out.n, NULL, 0, NULL, NULL);
    char *u = n > 0 ? mem_alloc((size_t)n) : NULL;
    DWORD wrote = 0;
    if (u) {
        WideCharToMultiByte(CP_UTF8, 0, out.p, out.n, u, n, NULL, NULL);
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), u, (DWORD)n, &wrote, NULL);
        mem_free(u);
    }
    bool ok = r.ok;
    str_free(&out);
    trans_result_free(&r);
    return ok ? EXIT_OK : EXIT_FAIL;
}

int trans_helper(int argc, WCHAR **argv)
{
    if (argc > 1 && arg_eq(argv[1], L"--translate-cli"))
        return trans_cli_run(argc, argv);

    TH.inst = GetModuleHandleW(NULL);
    InitializeSRWLock(&TH.dict_lock);
    config_load(&TH.cfg);
    palette_update();

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = trans_hub_proc;
    wc.hInstance = TH.inst;
    wc.lpszClassName = TR_HUB_CLASS;
    RegisterClassW(&wc);
    TH.hub = CreateWindowExW(0, TR_HUB_CLASS, NULL, 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, TH.inst, NULL);
    if (!TH.hub)
        return EXIT_FAIL;
    TH.idle = GetTickCount();
    HANDLE th = CreateThread(NULL, 0, trans_pipe_thread, NULL, 0, NULL);
    if (!th)
        return EXIT_FAIL;
    CloseHandle(th);
    SetTimer(TH.hub, TMR_TR_IDLE, 2000, NULL);

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        /* Popup keyboard shortcuts */
        if (TH.pop && IsWindowVisible(TH.pop) && (m.hwnd == TH.pop || IsChild(TH.pop, m.hwnd))) {
            if (m.message == WM_KEYDOWN) {
                bool ctrl = GetKeyState(VK_CONTROL) < 0;
                bool shift = GetKeyState(VK_SHIFT) < 0;
                if (m.wParam == VK_ESCAPE) {
                    ShowWindow(TH.pop, SW_HIDE);
                    continue;
                }
                if (ctrl && m.wParam == 'A' && m.hwnd == TH.p_edit) {
                    SendMessageW(TH.p_edit, EM_SETSEL, 0, -1);
                    continue;
                }
                if (ctrl && shift && m.wParam == 'C') {
                    popup_copy();
                    continue;
                }
                if (ctrl && m.wParam == 'R') {
                    popup_replace();
                    continue;
                }
                if (ctrl && m.wParam == 'I') {
                    popup_swap_langs();
                    continue;
                }
            }
            if (IsDialogMessageW(TH.pop, &m))
                continue;
        }
        /* Main translator window keyboard shortcuts */
        if (TH.win && IsWindowVisible(TH.win) && (m.hwnd == TH.win || IsChild(TH.win, m.hwnd))) {
            if (m.message == WM_KEYDOWN) {
                bool ctrl = GetKeyState(VK_CONTROL) < 0;
                bool shift = GetKeyState(VK_SHIFT) < 0;
                if (m.wParam == VK_ESCAPE) {
                    ShowWindow(TH.win, SW_HIDE);
                    continue;
                }
                if (ctrl && m.wParam == VK_RETURN) {
                    main_win_translate_now();
                    continue;
                }
                if (ctrl && shift && m.wParam == 'C') {
                    main_win_copy();
                    continue;
                }
                if (ctrl && m.wParam == 'I') {
                    main_win_swap();
                    continue;
                }
                if (ctrl && m.wParam == 'A' && (m.hwnd == TH.w_src_edit || m.hwnd == TH.w_dst_edit)) {
                    SendMessageW(m.hwnd, EM_SETSEL, 0, -1);
                    continue;
                }
            }
            if (IsDialogMessageW(TH.win, &m))
                continue;
        }
        /* Offline Dictionary window keyboard shortcuts */
        if (TH.dwin && IsWindowVisible(TH.dwin) && (m.hwnd == TH.dwin || IsChild(TH.dwin, m.hwnd))) {
            if (m.message == WM_KEYDOWN) {
                bool ctrl = GetKeyState(VK_CONTROL) < 0;
                bool shift = GetKeyState(VK_SHIFT) < 0;
                if (m.wParam == VK_ESCAPE) {
                    ShowWindow(TH.dwin, SW_HIDE);
                    continue;
                }
                if (m.hwnd == TH.d_search && (m.wParam == VK_DOWN || m.wParam == VK_UP)) {
                    int cnt = (int)SendMessageW(TH.d_list, LB_GETCOUNT, 0, 0);
                    if (cnt > 0) {
                        int cur = (int)SendMessageW(TH.d_list, LB_GETCURSEL, 0, 0);
                        int nxt = m.wParam == VK_DOWN ? (cur < 0 ? 0 : MINI(cnt - 1, cur + 1)) : MAXI(0, cur - 1);
                        SendMessageW(TH.d_list, LB_SETCURSEL, (WPARAM)nxt, 0);
                        WCHAR w[128] = L"";
                        SendMessageW(TH.d_list, LB_GETTEXT, (WPARAM)nxt, (LPARAM)w);
                        if (w[0]) dict_show_word(w);
                    }
                    continue;
                }
                if (m.hwnd == TH.d_search && m.wParam == VK_RETURN) {
                    dict_on_query_change(true);
                    continue;
                }
                if (ctrl && (m.wParam == 'F' || m.wParam == 'L')) {
                    SetFocus(TH.d_search);
                    SendMessageW(TH.d_search, EM_SETSEL, 0, -1);
                    continue;
                }
                if (ctrl && shift && m.wParam == 'C') {
                    dict_win_copy();
                    continue;
                }
                if (ctrl && m.wParam == 'A' && (m.hwnd == TH.d_search || m.hwnd == TH.d_def)) {
                    SendMessageW(m.hwnd, EM_SETSEL, 0, -1);
                    continue;
                }
            }
            if (IsDialogMessageW(TH.dwin, &m))
                continue;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    tts_stop();
    if (g_tts_file[0])
        DeleteFileW(g_tts_file);
    th_dict_release();
    popup_destroy();
    main_win_destroy();
    dict_win_destroy();
    mem_free(TH.p_input);
    str_free(&TH.p_clean);
    str_free(&TH.w_clean);
    str_free(&TH.d_def_text);
    if (TH.pal.br_bg) DeleteObject(TH.pal.br_bg);
    if (TH.pal.br_bar) DeleteObject(TH.pal.br_bar);
    if (TH.pal.br_edit) DeleteObject(TH.pal.br_edit);
    return EXIT_OK;
}
