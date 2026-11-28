/* Captist-style screen recorder: launcher, WASAPI audio + GDI screen capture,
 * real-time H.264/AAC encoding via Windows Media Foundation, input event logging
 * (cursor, clicks, shortcut captions), and Captist floating recording notch. */
#pragma GCC optimize("O2")
#include "record.h"
#include "draw.h"
#include "image.h"
#include "lang.h"
#include "overlay.h"
#include "ov_layout.inc"
#include "settings.h"
#include "shot.h"
#include <dwmapi.h>
#include <initguid.h>
#include <math.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <windowsx.h>

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x11
#endif
#ifndef WAVE_FORMAT_IEEE_FLOAT
#define WAVE_FORMAT_IEEE_FLOAT 3
#endif
#ifndef WAVE_FORMAT_EXTENSIBLE
#define WAVE_FORMAT_EXTENSIBLE 0xFFFE
#endif

static const GUID kSubTypeFloat = {0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};

#define REC_NOTCH_CLASS  L"sniplite.rec.notch"
#define REC_FRAME_CLASS  L"sniplite.rec.frame"
#define REC_LAUNCH_CLASS L"sniplite.rec.launcher"
#define WM_APP_REC_STOP  (WM_APP + 40)
#define WM_APP_REC_DONE  (WM_APP + 41)

/* ---- Media Foundation + OLE32 + WinMM lazy loader ---------------------------------- */

bool rec_api_init(RecApi *a)
{
    memset(a, 0, sizeof *a);
    a->ole32 = LoadLibraryExW(L"ole32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    a->mfplat = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    a->mfrw = LoadLibraryExW(L"mfreadwrite.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    a->winmm = LoadLibraryExW(L"winmm.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!a->ole32 || !a->mfplat || !a->mfrw) {
        rec_api_free(a);
        return false;
    }
#define G(m, f, n) a->f = (void *)GetProcAddress(a->m, n)
    G(ole32, CoInitializeEx, "CoInitializeEx");
    G(ole32, CoUninitialize, "CoUninitialize");
    G(ole32, CoCreateInstance, "CoCreateInstance");
    G(ole32, CoTaskMemFree, "CoTaskMemFree");
    G(mfplat, MFStartup, "MFStartup");
    G(mfplat, MFShutdown, "MFShutdown");
    G(mfplat, MFCreateMediaType, "MFCreateMediaType");
    G(mfplat, MFCreateMemoryBuffer, "MFCreateMemoryBuffer");
    G(mfplat, MFCreateSample, "MFCreateSample");
    G(mfplat, MFCreateAttributes, "MFCreateAttributes");
    G(mfrw, MFCreateSinkWriterFromURL, "MFCreateSinkWriterFromURL");
    G(mfrw, MFCreateSourceReaderFromURL, "MFCreateSourceReaderFromURL");
    if (a->winmm) {
        G(winmm, timeBeginPeriod, "timeBeginPeriod");
        G(winmm, timeEndPeriod, "timeEndPeriod");
    }
#undef G
    if (!a->CoInitializeEx || !a->CoUninitialize || !a->CoCreateInstance || !a->CoTaskMemFree ||
        !a->MFStartup || !a->MFShutdown || !a->MFCreateMediaType || !a->MFCreateMemoryBuffer ||
        !a->MFCreateSample || !a->MFCreateAttributes || !a->MFCreateSinkWriterFromURL ||
        !a->MFCreateSourceReaderFromURL) {
        rec_api_free(a);
        return false;
    }
    a->ok = true;
    return true;
}

void rec_api_free(RecApi *a)
{
    if (a->mfrw) FreeLibrary(a->mfrw);
    if (a->mfplat) FreeLibrary(a->mfplat);
    if (a->winmm) FreeLibrary(a->winmm);
    if (a->ole32) FreeLibrary(a->ole32);
    memset(a, 0, sizeof *a);
}

void rec_cleanup_dir(const WCHAR *dir)
{
    if (!dir || !dir[0])
        return;
    WCHAR pat[MAX_PATH], sub[MAX_PATH];
    if (lstrlenW(dir) + 16 >= MAX_PATH)
        return;
    wsprintfW(pat, L"%s\\*", dir);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!lstrcmpW(fd.cFileName, L".") || !lstrcmpW(fd.cFileName, L".."))
                continue;
            wsprintfW(sub, L"%s\\%s", dir, fd.cFileName);
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                DeleteFileW(sub);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir);
}

/* ---- Daemon side (runs in main sniplite.exe background process) --------------------- */

extern uint8_t O[];
void finish(int act);

uint8_t rec_picking;

static struct {
    HINSTANCE inst;
    HWND daemon;
    Config cfg;
    HANDLE proc;
} RD;

void record_init(HINSTANCE inst, HWND daemon)
{
    RD.inst = inst;
    RD.daemon = daemon;
    config_defaults(&RD.cfg);
}

void record_apply(const Config *cfg)
{
    RD.cfg = *cfg;
}

bool record_is_active(void)
{
    if (RD.proc && WaitForSingleObject(RD.proc, 0) == WAIT_TIMEOUT)
        return FindWindowW(REC_NOTCH_CLASS, NULL) != NULL;
    if (RD.proc) {
        CloseHandle(RD.proc);
        RD.proc = NULL;
    }
    return FindWindowW(REC_NOTCH_CLASS, NULL) != NULL;
}

bool record_stop(void)
{
    HWND notch = FindWindowW(REC_NOTCH_CLASS, NULL);
    if (!notch)
        return false;
    PostMessageW(notch, WM_APP_REC_STOP, 0, 0);
    return true;
}

void record_shutdown(void)
{
    HWND notch = FindWindowW(REC_NOTCH_CLASS, NULL);
    if (notch)
        PostMessageW(notch, WM_APP_REC_STOP, 1, 0);
    HWND ln = FindWindowW(REC_LAUNCH_CLASS, NULL);
    if (ln)
        PostMessageW(ln, WM_CLOSE, 0, 0);
    if (RD.proc) {
        CloseHandle(RD.proc);
        RD.proc = NULL;
    }
}

static bool spawn_rec_proc(const WCHAR *args)
{
    WCHAR exe[MAX_PATH];
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH))
        return false;
    Str cmd = {0};
    str_add_quoted(&cmd, exe);
    str_add(&cmd, args);
    STARTUPINFOW si = {sizeof si};
    si.dwFlags = STARTF_FORCEOFFFEEDBACK;
    PROCESS_INFORMATION pi;
    AllowSetForegroundWindow(ASFW_ANY);
    bool ok = cmd.p && CreateProcessW(exe, cmd.p, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
    str_free(&cmd);
    if (!ok)
        return false;
    CloseHandle(pi.hThread);
    if (RD.proc)
        CloseHandle(RD.proc);
    RD.proc = pi.hProcess;
    return true;
}

void record_open_launcher(void)
{
    HWND open = FindWindowW(REC_LAUNCH_CLASS, NULL);
    if (open) {
        ShowWindow(open, SW_RESTORE);
        SetForegroundWindow(open);
        return;
    }
    WCHAR exe[MAX_PATH];
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH))
        return;
    Str cmd = {0};
    str_add_quoted(&cmd, exe);
    str_add(&cmd, L" --record-launcher");
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi;
    AllowSetForegroundWindow(ASFW_ANY);
    if (cmd.p && CreateProcessW(exe, cmd.p, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    str_free(&cmd);
}

void record_toggle_or_launch(void)
{
    if (record_is_active()) {
        record_stop();
        return;
    }
    if (ov_active()) {
        finish(ACT_RECORD);
        return;
    }
    record_open_launcher();
}

void record_begin_pick(void)
{
    if (record_is_active() || ov_active())
        return;
    rec_picking = 1;
    if (!ov_begin())
        rec_picking = 0;
}

void record_follow(void)
{
    if (!rec_picking)
        return;
    int phase = *(int32_t *)(O + OV_PHASE);
    int drag = *(int32_t *)(O + OV_DRAG);
    if (phase != PH_EDIT || drag != DR_NONE)
        return;
    rec_picking = 0;
    PostMessageW(*(HWND *)(O + OV_DAEMON), WM_APP_REC_THEN, 0, 0);
}

bool record_begin_rect(RECT rc, int fps, bool sys_audio, bool mic, bool auto_zoom, bool keys)
{
    if (record_is_active())
        return false;
    int vx = GetSystemMetrics(SM_XVIRTUALSCREEN), vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN), vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    RECT vs = {vx, vy, vx + vw, vy + vh};
    rc = rect_isect(rc, vs);
    int w = (rc.right - rc.left) & ~1;
    int h = (rc.bottom - rc.top) & ~1;
    if (w < 64 || h < 64)
        return false;
    if (fps < 15 || fps > 60)
        fps = RD.cfg.rec_fps ? RD.cfg.rec_fps : 30;
    int flags = (sys_audio ? 1 : 0) | (mic ? 2 : 0) | (auto_zoom ? 4 : 0) | (keys ? 8 : 0);
    WCHAR args[160];
    wsprintfW(args, L" --record %d %d %d %d %d %d", (int)rc.left, (int)rc.top, w, h, fps, flags);
    return spawn_rec_proc(args);
}

void record_begin_from_overlay(void)
{
    const Shot *sh = (const Shot *)(O + OV_SHOT);
    const RECT *sel = (const RECT *)(O + OV_SEL);
    RECT rc = {sh->vx + sel->left, sh->vy + sel->top, sh->vx + sel->right, sh->vy + sel->bottom};
    Config c;
    config_load(&c);
    RD.cfg = c;
    record_begin_rect(rc, c.rec_fps, c.rec_sys_audio, c.rec_mic, c.rec_auto_zoom, c.rec_keys);
}

/* ---- Helper 1: Captist Launcher (`--record-launcher`) ------------------------------ */

enum {
    LC_AREA = 1001,
    LC_FULL,
    LC_WIN,
    LC_WINLIST,
    LC_FPS,
    LC_SYS,
    LC_MIC,
    LC_ZOOM,
    LC_KEYS,
    LC_START,
    LC_CANCEL
};

typedef struct {
    HWND hwnd;
    RECT rc;
    WCHAR title[128];
} LaunchWin;

static struct {
    HINSTANCE inst;
    HWND dlg, btn_start, btn_cancel, cb_win, cb_fps;
    Config cfg;
    float s;
    HFONT f_title, f_ui;
    HBRUSH br_bg, br_card;
    LaunchWin wins[64];
    int n_wins;
    int mode; /* 0 area, 1 full, 2 window */
} LNC;

static int lpx(float v) { return (int)lroundf(v * LNC.s); }

static BOOL CALLBACK launch_enum_cb(HWND h, LPARAM lp)
{
    (void)lp;
    if (LNC.n_wins >= COUNTOF(LNC.wins))
        return FALSE;
    if (!IsWindowVisible(h) || IsIconic(h))
        return TRUE;
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
    if (ex & WS_EX_TOOLWINDOW)
        return TRUE;
    WCHAR title[128];
    if (!GetWindowTextW(h, title, COUNTOF(title)) || !title[0])
        return TRUE;
    WCHAR cls[64] = L"";
    GetClassNameW(h, cls, COUNTOF(cls));
    if (!lstrcmpW(cls, L"Progman") || !lstrcmpW(cls, L"WorkerW") || !wcsncmp(cls, L"sniplite.", 9))
        return TRUE;
    RECT rc;
    if (!GetWindowRect(h, &rc))
        return TRUE;
    if (DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &rc, sizeof rc) != S_OK)
        GetWindowRect(h, &rc);
    if (rc.right - rc.left < 64 || rc.bottom - rc.top < 64)
        return TRUE;
    LaunchWin *w = &LNC.wins[LNC.n_wins++];
    w->hwnd = h;
    w->rc = rc;
    lstrcpynW(w->title, title, COUNTOF(w->title));
    return TRUE;
}

static void launch_start(void)
{
    LNC.cfg.rec_sys_audio = IsDlgButtonChecked(LNC.dlg, LC_SYS) == BST_CHECKED;
    LNC.cfg.rec_mic = IsDlgButtonChecked(LNC.dlg, LC_MIC) == BST_CHECKED;
    LNC.cfg.rec_auto_zoom = IsDlgButtonChecked(LNC.dlg, LC_ZOOM) == BST_CHECKED;
    LNC.cfg.rec_keys = IsDlgButtonChecked(LNC.dlg, LC_KEYS) == BST_CHECKED;
    int fi = (int)SendMessageW(LNC.cb_fps, CB_GETCURSEL, 0, 0);
    LNC.cfg.rec_fps = fi == 1 ? 60 : 30;
    config_set_rec(&LNC.cfg);

    HWND d = ipc_find();
    if (!d) {
        DestroyWindow(LNC.dlg);
        return;
    }
    if (LNC.mode == 0) {
        DestroyWindow(LNC.dlg);
        Sleep(140); /* let launcher window vanish before overlay snapshot */
        WCHAR *av[1] = {L"_recpick"};
        Str r = {0};
        ipc_call(d, 1, av, &r);
        str_free(&r);
        return;
    }
    RECT rc = {0};
    if (LNC.mode == 1) {
        POINT pt;
        GetCursorPos(&pt);
        MONITORINFO mi = {sizeof mi};
        GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
        rc = mi.rcMonitor;
    } else {
        int sel = (int)SendMessageW(LNC.cb_win, CB_GETCURSEL, 0, 0);
        if (sel >= 0 && sel < LNC.n_wins) {
            LaunchWin *w = &LNC.wins[sel];
            if (IsIconic(w->hwnd))
                ShowWindow(w->hwnd, SW_RESTORE);
            SetForegroundWindow(w->hwnd);
            rc = w->rc;
        } else {
            POINT pt;
            GetCursorPos(&pt);
            MONITORINFO mi = {sizeof mi};
            GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
            rc = mi.rcMonitor;
        }
    }
    DestroyWindow(LNC.dlg);
    Sleep(120); /* let launcher window vanish before first frame */
    WCHAR srect[64], sfps[16], sflags[16];
    wsprintfW(srect, L"%d,%d,%d,%d", (int)rc.left, (int)rc.top, (int)(rc.right - rc.left), (int)(rc.bottom - rc.top));
    wsprintfW(sfps, L"%d", LNC.cfg.rec_fps);
    int flags = (LNC.cfg.rec_sys_audio ? 1 : 0) | (LNC.cfg.rec_mic ? 2 : 0) | (LNC.cfg.rec_auto_zoom ? 4 : 0) |
                (LNC.cfg.rec_keys ? 8 : 0);
    wsprintfW(sflags, L"%d", flags);
    WCHAR *av[7] = {L"record", L"--rect", srect, L"--fps", sfps, L"--flags", sflags};
    Str r = {0};
    ipc_call(d, 7, av, &r);
    str_free(&r);
}

static LRESULT CALLBACK launch_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, RGB(240, 240, 245));
        SetBkColor(dc, RGB(28, 28, 34));
        return (LRESULT)LNC.br_bg;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        FillRect(dc, &rc, LNC.br_bg);
        /* Top accent bar + red recording dot */
        int dot = lpx(10);
        Img im;
        if (img_create(&im, lpx(20), lpx(20))) {
            Surf s = surf_img(&im, 0, 0);
            d_fill(&s, (RECT){0, 0, im.w, im.h}, 0x1C1C22);
            d_disc(&s, (float)im.w * 0.5f, (float)im.h * 0.5f, (float)dot * 0.5f, 0xEF4444, 255);
            GdiFlush();
            BitBlt(dc, lpx(14), lpx(14), im.w, im.h, im.dc, 0, 0, SRCCOPY);
            img_destroy(&im);
        }
        HGDIOBJ of = SelectObject(dc, LNC.f_title);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(248, 248, 252));
        RECT tr = {lpx(38), lpx(12), rc.right - lpx(16), lpx(36)};
        DrawTextW(dc, T(REC_TITLE), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, of);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *di = (const DRAWITEMSTRUCT *)lp;
        if (di->CtlID == LC_START || di->CtlID == LC_CANCEL) {
            bool prim = di->CtlID == LC_START;
            bool down = (di->itemState & ODS_SELECTED) != 0;
            COLORREF bg = prim ? (down ? RGB(195, 42, 42) : RGB(225, 56, 56))
                               : (down ? RGB(68, 68, 78) : RGB(52, 52, 60));
            HBRUSH br = CreateSolidBrush(bg);
            FillRect(di->hDC, &di->rcItem, br);
            DeleteObject(br);
            SetBkMode(di->hDC, TRANSPARENT);
            SetTextColor(di->hDC, RGB(255, 255, 255));
            HGDIOBJ of = SelectObject(di->hDC, LNC.f_ui);
            WCHAR txt[64];
            GetWindowTextW(di->hwndItem, txt, COUNTOF(txt));
            RECT tr = di->rcItem;
            DrawTextW(di->hDC, txt, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(di->hDC, of);
            return TRUE;
        }
        break;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == LC_AREA || id == LC_FULL || id == LC_WIN) {
            LNC.mode = id - LC_AREA;
            EnableWindow(LNC.cb_win, LNC.mode == 2);
            return 0;
        }
        if (id == LC_START) {
            launch_start();
            return 0;
        }
        if (id == LC_CANCEL) {
            DestroyWindow(h);
            return 0;
        }
        break;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            DestroyWindow(h);
            return 0;
        }
        if (wp == VK_RETURN) {
            launch_start();
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static HWND make_ctl(const WCHAR *cls, const WCHAR *text, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, lpx(x), lpx(y), lpx(w), lpx(h), LNC.dlg,
                             (HMENU)(INT_PTR)id, LNC.inst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)LNC.f_ui, FALSE);
    return c;
}

static int run_launcher(HINSTANCE inst)
{
    HWND prev = FindWindowW(REC_LAUNCH_CLASS, NULL);
    if (prev) {
        ShowWindow(prev, SW_RESTORE);
        SetForegroundWindow(prev);
        return 0;
    }
    LNC.inst = inst;
    config_load(&LNC.cfg);
    POINT pt;
    GetCursorPos(&pt);
    LNC.s = dpi_scale_at(pt);
    LNC.br_bg = CreateSolidBrush(RGB(28, 28, 34));
    LNC.f_title = CreateFontW(-lpx(15), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                              CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, T(FONT));
    LNC.f_ui = CreateFontW(-lpx(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, T(FONT));

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = launch_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, 0);
    wc.lpszClassName = REC_LAUNCH_CLASS;
    RegisterClassW(&wc);

    int W = lpx(370), H = lpx(334);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
    int X = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - W) / 2;
    int Y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - H) / 2;

    LNC.dlg = CreateWindowExW(WS_EX_TOPMOST | WS_EX_APPWINDOW, REC_LAUNCH_CLASS, T(REC_TITLE),
                              WS_POPUP | WS_CAPTION | WS_SYSMENU, X, Y, W, H, NULL, NULL, inst, NULL);
    if (!LNC.dlg)
        return 1;
    BOOL dark = TRUE;
    DwmSetWindowAttribute(LNC.dlg, 20, &dark, sizeof dark);
    int round = 2;
    DwmSetWindowAttribute(LNC.dlg, DWMWA_WINDOW_CORNER_PREFERENCE, &round, sizeof round);
    RECT cr;
    GetClientRect(LNC.dlg, &cr);
    SetWindowPos(LNC.dlg, NULL, 0, 0, W + (W - cr.right), H + (H - cr.bottom), SWP_NOMOVE | SWP_NOZORDER);

    make_ctl(L"STATIC", T(REC_SRC_LABEL), 0, 16, 46, 338, 18, 0);
    HWND r0 = make_ctl(L"BUTTON", T(REC_SRC_AREA), BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 20, 68, 330, 20, LC_AREA);
    make_ctl(L"BUTTON", T(REC_SRC_FULL), BS_AUTORADIOBUTTON | WS_TABSTOP, 20, 92, 330, 20, LC_FULL);
    make_ctl(L"BUTTON", T(REC_SRC_WIN), BS_AUTORADIOBUTTON | WS_TABSTOP, 20, 116, 110, 20, LC_WIN);
    LNC.cb_win = make_ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 134, 114, 220, 180, LC_WINLIST);

    LNC.n_wins = 0;
    EnumWindows(launch_enum_cb, 0);
    for (int i = 0; i < LNC.n_wins; i++)
        SendMessageW(LNC.cb_win, CB_ADDSTRING, 0, (LPARAM)LNC.wins[i].title);
    if (LNC.n_wins > 0)
        SendMessageW(LNC.cb_win, CB_SETCURSEL, 0, 0);
    EnableWindow(LNC.cb_win, FALSE);
    SendMessageW(r0, BM_SETCHECK, BST_CHECKED, 0);

    make_ctl(L"STATIC", T(REC_FPS_LABEL), 0, 16, 150, 120, 18, 0);
    LNC.cb_fps = make_ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 144, 147, 90, 90, LC_FPS);
    SendMessageW(LNC.cb_fps, CB_ADDSTRING, 0, (LPARAM)L"30 fps");
    SendMessageW(LNC.cb_fps, CB_ADDSTRING, 0, (LPARAM)L"60 fps");
    SendMessageW(LNC.cb_fps, CB_SETCURSEL, LNC.cfg.rec_fps >= 50 ? 1 : 0, 0);

    HWND cs = make_ctl(L"BUTTON", T(REC_SYS_AUDIO), BS_AUTOCHECKBOX | WS_TABSTOP, 20, 180, 330, 20, LC_SYS);
    HWND cm = make_ctl(L"BUTTON", T(REC_MIC), BS_AUTOCHECKBOX | WS_TABSTOP, 20, 204, 330, 20, LC_MIC);
    HWND cz = make_ctl(L"BUTTON", T(REC_AUTO_ZOOM), BS_AUTOCHECKBOX | WS_TABSTOP, 20, 228, 330, 20, LC_ZOOM);
    HWND ck = make_ctl(L"BUTTON", T(REC_KEYS_OPT), BS_AUTOCHECKBOX | WS_TABSTOP, 20, 252, 330, 20, LC_KEYS);
    SendMessageW(cs, BM_SETCHECK, LNC.cfg.rec_sys_audio ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(cm, BM_SETCHECK, LNC.cfg.rec_mic ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(cz, BM_SETCHECK, LNC.cfg.rec_auto_zoom ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(ck, BM_SETCHECK, LNC.cfg.rec_keys ? BST_CHECKED : BST_UNCHECKED, 0);

    LNC.btn_start = make_ctl(L"BUTTON", T(REC_START_BTN), BS_OWNERDRAW | WS_TABSTOP, 16, 286, 226, 34, LC_START);
    LNC.btn_cancel = make_ctl(L"BUTTON", T(REC_DISCARD_BTN), BS_OWNERDRAW | WS_TABSTOP, 252, 286, 102, 34, LC_CANCEL);

    /* Dark theme checkboxes via uxtheme off? Actually SetWindowTheme("", "") makes dark text readable */
    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (ux) {
        typedef HRESULT(WINAPI *PFN_SWT)(HWND, LPCWSTR, LPCWSTR);
        PFN_SWT swt = (PFN_SWT)(void *)GetProcAddress(ux, "SetWindowTheme");
        if (swt) {
            HWND cbs[] = {r0, GetDlgItem(LNC.dlg, LC_FULL), GetDlgItem(LNC.dlg, LC_WIN), cs, cm, cz, ck};
            for (int i = 0; i < COUNTOF(cbs); i++)
                swt(cbs[i], L"", L"");
        }
    }

    ShowWindow(LNC.dlg, SW_SHOW);
    SetForegroundWindow(LNC.dlg);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(LNC.dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    DeleteObject(LNC.f_title);
    DeleteObject(LNC.f_ui);
    DeleteObject(LNC.br_bg);
    return 0;
}

/* ---- Helper 2: Live Recorder (`--record x y w h fps flags`) -------------------------- */

typedef struct {
    IMMDevice *dev;
    IAudioClient *client;
    IAudioCaptureClient *cap;
    int rate, ch, bits;
    bool is_float;
    bool active;
} WasapiIn;

static struct {
    HINSTANCE inst;
    RecApi api;
    RECT rc;
    int w, h, fps;
    bool sys_audio, mic, auto_zoom, want_keys;
    WCHAR dir[MAX_PATH], raw_mp4[MAX_PATH], meta_bin[MAX_PATH];

    HWND notch, frame;
    float s;
    Img notch_img;
    int hover_btn, down_btn; /* 0 none, 1 pause, 2 stop, 3 discard */
    bool drag_notch;
    POINT drag_pt, win_pt;

    volatile LONG paused;
    volatile LONG stopping;
    volatile LONG discard;
    CRITICAL_SECTION sw_cs;
    CRITICAL_SECTION meta_cs;
    IMFSinkWriter *sw;
    DWORD vid_stream, aud_stream;
    bool has_audio;

    LARGE_INTEGER qpc_freq, qpc_start;
    int64_t paused_ticks, pause_begin_tick;

    RecCursorSample *cur;
    uint32_t n_cur, cap_cur;
    RecClickEvent *clicks;
    uint32_t n_click, cap_click;
    RecKeyEvent *keys;
    uint32_t n_key, cap_key;

    HHOOK ms_hook, kb_hook;
    HANDLE vid_thread, aud_thread;
} R;

static int rpx(float v) { return (int)lroundf(v * R.s); }

static uint32_t rec_elapsed_ms(void)
{
    if (!R.qpc_freq.QuadPart)
        return 0;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    int64_t pt = R.paused_ticks;
    if (R.paused && R.pause_begin_tick)
        pt += now.QuadPart - R.pause_begin_tick;
    int64_t dt = now.QuadPart - R.qpc_start.QuadPart - pt;
    if (dt < 0)
        dt = 0;
    return (uint32_t)((uint64_t)dt * 1000ULL / (uint64_t)R.qpc_freq.QuadPart);
}

static void push_cursor(uint32_t t_ms, POINT pt, uint8_t shape)
{
    EnterCriticalSection(&R.meta_cs);
    if (R.n_cur >= R.cap_cur) {
        uint32_t nc = R.cap_cur ? R.cap_cur * 2 : 2048;
        RecCursorSample *p = mem_grow(R.cur, (size_t)nc * sizeof *p);
        if (!p) {
            LeaveCriticalSection(&R.meta_cs);
            return;
        }
        R.cur = p;
        R.cap_cur = nc;
    }
    RecCursorSample *s = &R.cur[R.n_cur++];
    s->t_ms = t_ms;
    s->nx = (float)(pt.x - R.rc.left) / (float)R.w;
    s->ny = (float)(pt.y - R.rc.top) / (float)R.h;
    s->visible = (pt.x >= R.rc.left && pt.x < R.rc.right && pt.y >= R.rc.top && pt.y < R.rc.bottom) ? 1 : 0;
    if (s->nx < 0.0f) s->nx = 0.0f;
    if (s->nx > 1.0f) s->nx = 1.0f;
    if (s->ny < 0.0f) s->ny = 0.0f;
    if (s->ny > 1.0f) s->ny = 1.0f;
    s->shape = shape;
    LeaveCriticalSection(&R.meta_cs);
}

static void push_click(uint32_t t_ms, POINT pt, uint8_t btn)
{
    if (pt.x < R.rc.left || pt.x >= R.rc.right || pt.y < R.rc.top || pt.y >= R.rc.bottom)
        return;
    /* Ignore clicks on our own recording notch */
    if (R.notch) {
        RECT nr;
        if (GetWindowRect(R.notch, &nr) && PtInRect(&nr, pt))
            return;
    }
    EnterCriticalSection(&R.meta_cs);
    if (R.n_click >= R.cap_click) {
        uint32_t nc = R.cap_click ? R.cap_click * 2 : 256;
        RecClickEvent *p = mem_grow(R.clicks, (size_t)nc * sizeof *p);
        if (!p) {
            LeaveCriticalSection(&R.meta_cs);
            return;
        }
        R.clicks = p;
        R.cap_click = nc;
    }
    RecClickEvent *c = &R.clicks[R.n_click++];
    c->t_ms = t_ms;
    c->nx = (float)(pt.x - R.rc.left) / (float)R.w;
    c->ny = (float)(pt.y - R.rc.top) / (float)R.h;
    c->button = btn;
    LeaveCriticalSection(&R.meta_cs);
}

static void format_key_label(DWORD vk, WCHAR *out, int cap)
{
    out[0] = 0;
    bool ctrl = GetAsyncKeyState(VK_CONTROL) < 0;
    bool alt = GetAsyncKeyState(VK_MENU) < 0;
    bool shift = GetAsyncKeyState(VK_SHIFT) < 0;
    bool win = GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0;
    bool is_mod = (vk == VK_LCONTROL || vk == VK_RCONTROL || vk == VK_CONTROL ||
                   vk == VK_LMENU || vk == VK_RMENU || vk == VK_MENU ||
                   vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_SHIFT ||
                   vk == VK_LWIN || vk == VK_RWIN);
    if (is_mod)
        return;
    bool special = (vk >= VK_F1 && vk <= VK_F24) || vk == VK_RETURN || vk == VK_ESCAPE ||
                   vk == VK_TAB || vk == VK_DELETE || vk == VK_BACK || vk == VK_SPACE;
    /* Only show shortcut combos (Ctrl/Alt/Win) or special navigation keys to stay clean & safe */
    if (!ctrl && !alt && !win && !special)
        return;
    WCHAR buf[64] = L"";
    if (ctrl) lstrcatW(buf, L"Ctrl + ");
    if (alt) lstrcatW(buf, L"Alt + ");
    if (shift) lstrcatW(buf, L"Shift + ");
    if (win) lstrcatW(buf, L"Win + ");
    WCHAR k[24] = L"";
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        k[0] = (WCHAR)vk;
        k[1] = 0;
    } else if (vk >= VK_F1 && vk <= VK_F24) {
        wsprintfW(k, L"F%u", (unsigned)(vk - VK_F1 + 1));
    } else if (vk == VK_RETURN) lstrcpyW(k, L"Enter");
    else if (vk == VK_ESCAPE) lstrcpyW(k, L"Esc");
    else if (vk == VK_TAB) lstrcpyW(k, L"Tab");
    else if (vk == VK_SPACE) lstrcpyW(k, L"Space");
    else if (vk == VK_BACK) lstrcpyW(k, L"Backspace");
    else if (vk == VK_DELETE) lstrcpyW(k, L"Del");
    else if (vk == VK_LEFT) lstrcpyW(k, L"Left");
    else if (vk == VK_RIGHT) lstrcpyW(k, L"Right");
    else if (vk == VK_UP) lstrcpyW(k, L"Up");
    else if (vk == VK_DOWN) lstrcpyW(k, L"Down");
    if (!k[0])
        return;
    lstrcatW(buf, k);
    lstrcpynW(out, buf, cap);
}

static void push_key(uint32_t t_ms, DWORD vk)
{
    if (!R.want_keys)
        return;
    WCHAR lbl[32];
    format_key_label(vk, lbl, COUNTOF(lbl));
    if (!lbl[0])
        return;
    EnterCriticalSection(&R.meta_cs);
    if (R.n_key > 0 && t_ms - R.keys[R.n_key - 1].t_ms < 120 && !lstrcmpW(R.keys[R.n_key - 1].label, lbl)) {
        LeaveCriticalSection(&R.meta_cs);
        return;
    }
    if (R.n_key >= R.cap_key) {
        uint32_t nc = R.cap_key ? R.cap_key * 2 : 256;
        RecKeyEvent *p = mem_grow(R.keys, (size_t)nc * sizeof *p);
        if (!p) {
            LeaveCriticalSection(&R.meta_cs);
            return;
        }
        R.keys = p;
        R.cap_key = nc;
    }
    RecKeyEvent *k = &R.keys[R.n_key++];
    k->t_ms = t_ms;
    lstrcpynW(k->label, lbl, COUNTOF(k->label));
    LeaveCriticalSection(&R.meta_cs);
}

static LRESULT CALLBACK rec_ms_proc(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && !R.paused && !R.stopping) {
        const MSLLHOOKSTRUCT *ms = (const MSLLHOOKSTRUCT *)lp;
        if (!(ms->flags & LLMHF_INJECTED)) {
            uint8_t btn = wp == WM_LBUTTONDOWN ? 1 : wp == WM_RBUTTONDOWN ? 2 : wp == WM_MBUTTONDOWN ? 3 : 0;
            if (btn)
                push_click(rec_elapsed_ms(), ms->pt, btn);
        }
    }
    return CallNextHookEx(R.ms_hook, code, wp, lp);
}

static LRESULT CALLBACK rec_kb_proc(int code, WPARAM wp, LPARAM lp)
{
    if (code == HC_ACTION && !R.paused && !R.stopping && (wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN)) {
        const KBDLLHOOKSTRUCT *kb = (const KBDLLHOOKSTRUCT *)lp;
        if (!(kb->flags & LLKHF_INJECTED))
            push_key(rec_elapsed_ms(), kb->vkCode);
    }
    return CallNextHookEx(R.kb_hook, code, wp, lp);
}

static uint8_t detect_cursor_shape(void)
{
    static HCURSOR c_ibeam, c_hand, c_cross;
    if (!c_ibeam) {
        c_ibeam = LoadCursorW(NULL, IDC_IBEAM);
        c_hand = LoadCursorW(NULL, IDC_HAND);
        c_cross = LoadCursorW(NULL, IDC_CROSS);
    }
    CURSORINFO ci = {sizeof ci};
    if (!GetCursorInfo(&ci) || !(ci.flags & CURSOR_SHOWING))
        return 0;
    if (ci.hCursor == c_ibeam) return 1;
    if (ci.hCursor == c_hand) return 2;
    if (ci.hCursor == c_cross) return 3;
    return 0;
}

/* ---- WASAPI Audio Capture + 48kHz Stereo Resampler -------------------------------- */

static bool wasapi_open(WasapiIn *w, bool loopback)
{
    memset(w, 0, sizeof *w);
    IMMDeviceEnumerator *en = NULL;
    if (FAILED(R.api.CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, &IID_IMMDeviceEnumerator,
                                      (void **)&en)) || !en)
        return false;
    HRESULT hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, loopback ? eRender : eCapture, eConsole, &w->dev);
    IMMDeviceEnumerator_Release(en);
    if (FAILED(hr) || !w->dev)
        return false;
    hr = IMMDevice_Activate(w->dev, &IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&w->client);
    if (FAILED(hr) || !w->client) {
        IMMDevice_Release(w->dev);
        w->dev = NULL;
        return false;
    }
    WAVEFORMATEX *pwfx = NULL;
    hr = IAudioClient_GetMixFormat(w->client, &pwfx);
    if (FAILED(hr) || !pwfx) {
        IAudioClient_Release(w->client);
        IMMDevice_Release(w->dev);
        memset(w, 0, sizeof *w);
        return false;
    }
    w->rate = (int)pwfx->nSamplesPerSec;
    w->ch = (int)pwfx->nChannels;
    w->bits = (int)pwfx->wBitsPerSample;
    if (pwfx->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
        w->is_float = true;
    } else if (pwfx->wFormatTag == WAVE_FORMAT_EXTENSIBLE && pwfx->cbSize >= 22) {
        const WAVEFORMATEXTENSIBLE *ex = (const WAVEFORMATEXTENSIBLE *)pwfx;
        w->is_float = memcmp(&ex->SubFormat, &kSubTypeFloat, sizeof(GUID)) == 0;
    }
    DWORD flags = loopback ? AUDCLNT_STREAMFLAGS_LOOPBACK : 0;
    hr = IAudioClient_Initialize(w->client, AUDCLNT_SHAREMODE_SHARED, flags, 1000000, 0, pwfx, NULL);
    R.api.CoTaskMemFree(pwfx);
    if (FAILED(hr)) {
        IAudioClient_Release(w->client);
        IMMDevice_Release(w->dev);
        memset(w, 0, sizeof *w);
        return false;
    }
    hr = IAudioClient_GetService(w->client, &IID_IAudioCaptureClient, (void **)&w->cap);
    if (FAILED(hr) || !w->cap) {
        IAudioClient_Release(w->client);
        IMMDevice_Release(w->dev);
        memset(w, 0, sizeof *w);
        return false;
    }
    if (FAILED(IAudioClient_Start(w->client))) {
        IAudioCaptureClient_Release(w->cap);
        IAudioClient_Release(w->client);
        IMMDevice_Release(w->dev);
        memset(w, 0, sizeof *w);
        return false;
    }
    w->active = true;
    return true;
}

static void wasapi_close(WasapiIn *w)
{
    if (w->client) {
        IAudioClient_Stop(w->client);
        if (w->cap) IAudioCaptureClient_Release(w->cap);
        IAudioClient_Release(w->client);
    }
    if (w->dev) IMMDevice_Release(w->dev);
    memset(w, 0, sizeof *w);
}

/* Read available frames from WasapiIn, resample to 48kHz stereo float into out[max_frames*2] */
static int wasapi_read_48k(WasapiIn *w, float *out, int max_frames, bool discard)
{
    if (!w->active || !w->cap)
        return 0;
    int written = 0;
    UINT32 pkt = 0;
    while (SUCCEEDED(IAudioCaptureClient_GetNextPacketSize(w->cap, &pkt)) && pkt > 0) {
        BYTE *data = NULL;
        UINT32 nf = 0;
        DWORD flags = 0;
        if (FAILED(IAudioCaptureClient_GetBuffer(w->cap, &data, &nf, &flags, NULL, NULL)))
            break;
        if (!discard && nf > 0 && written < max_frames) {
            bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0 || !data;
            int dst_n = (int)((int64_t)nf * 48000 / MAXI(1, w->rate));
            if (dst_n < 1) dst_n = 1;
            if (written + dst_n > max_frames)
                dst_n = max_frames - written;
            for (int i = 0; i < dst_n; i++) {
                float fl = 0.0f, fr = 0.0f;
                if (!silent) {
                    int si = (int)((int64_t)i * w->rate / 48000);
                    if (si >= (int)nf) si = (int)nf - 1;
                    if (w->is_float && w->bits == 32) {
                        const float *fp = (const float *)data + si * w->ch;
                        fl = fp[0];
                        fr = w->ch > 1 ? fp[1] : fp[0];
                    } else if (!w->is_float && w->bits == 16) {
                        const int16_t *sp = (const int16_t *)data + si * w->ch;
                        fl = (float)sp[0] / 32768.0f;
                        fr = (float)(w->ch > 1 ? sp[1] : sp[0]) / 32768.0f;
                    } else if (!w->is_float && w->bits == 32) {
                        const int32_t *ip = (const int32_t *)data + si * w->ch;
                        fl = (float)ip[0] / 2147483648.0f;
                        fr = (float)(w->ch > 1 ? ip[1] : ip[0]) / 2147483648.0f;
                    } else if (!w->is_float && w->bits == 24) {
                        const uint8_t *bp = data + si * w->ch * 3;
                        int32_t v0 = ((int32_t)(int8_t)bp[2] << 16) | ((int32_t)bp[1] << 8) | bp[0];
                        int32_t v1 = w->ch > 1 ? (((int32_t)(int8_t)bp[5] << 16) | ((int32_t)bp[4] << 8) | bp[3]) : v0;
                        fl = (float)v0 / 8388608.0f;
                        fr = (float)v1 / 8388608.0f;
                    }
                }
                out[(written + i) * 2 + 0] = fl;
                out[(written + i) * 2 + 1] = fr;
            }
            written += dst_n;
        }
        IAudioCaptureClient_ReleaseBuffer(w->cap, nf);
    }
    return written;
}

typedef struct {
    WasapiIn sys, mic;
} AudioCtx;

static DWORD WINAPI audio_thread(void *arg)
{
    AudioCtx *ac = arg;
    R.api.CoInitializeEx(NULL, COINIT_MULTITHREADED);
    enum { BUF_FRAMES = 4800 };
    float *b_sys = mem_alloc(BUF_FRAMES * 2 * sizeof(float));
    float *b_mic = mem_alloc(BUF_FRAMES * 2 * sizeof(float));
    int16_t *pcm = mem_alloc(BUF_FRAMES * 2 * sizeof(int16_t));
    if (!b_sys || !b_mic || !pcm) {
        mem_free(b_sys);
        mem_free(b_mic);
        mem_free(pcm);
        R.api.CoUninitialize();
        return 0;
    }
    uint64_t samples_written = 0;
    while (!R.stopping) {
        Sleep(16);
        bool p = R.paused != 0;
        int ns = ac->sys.active ? wasapi_read_48k(&ac->sys, b_sys, BUF_FRAMES, p) : 0;
        int nm = ac->mic.active ? wasapi_read_48k(&ac->mic, b_mic, BUF_FRAMES, p) : 0;
        if (p)
            continue;
        uint32_t ms = rec_elapsed_ms();
        uint64_t target = (uint64_t)ms * 48ULL;
        int n = MAXI(ns, nm);
        if (samples_written + (uint64_t)n < target) {
            int pad = (int)MINI((uint64_t)BUF_FRAMES, target - samples_written);
            if (pad > n)
                n = pad;
        }
        if (n <= 0)
            continue;
        if (n > BUF_FRAMES)
            n = BUF_FRAMES;
        for (int i = 0; i < n; i++) {
            float l = (i < ns ? b_sys[i * 2] : 0.0f) + (i < nm ? b_mic[i * 2] : 0.0f);
            float r = (i < ns ? b_sys[i * 2 + 1] : 0.0f) + (i < nm ? b_mic[i * 2 + 1] : 0.0f);
            if (l > 1.0f) l = 1.0f; else if (l < -1.0f) l = -1.0f;
            if (r > 1.0f) r = 1.0f; else if (r < -1.0f) r = -1.0f;
            pcm[i * 2 + 0] = (int16_t)lroundf(l * 32767.0f);
            pcm[i * 2 + 1] = (int16_t)lroundf(r * 32767.0f);
        }
        DWORD bytes = (DWORD)(n * 4);
        IMFMediaBuffer *buf = NULL;
        IMFSample *smp = NULL;
        if (SUCCEEDED(R.api.MFCreateMemoryBuffer(bytes, &buf)) && buf) {
            BYTE *dst = NULL;
            if (SUCCEEDED(IMFMediaBuffer_Lock(buf, &dst, NULL, NULL)) && dst) {
                memcpy(dst, pcm, bytes);
                IMFMediaBuffer_Unlock(buf);
                IMFMediaBuffer_SetCurrentLength(buf, bytes);
                if (SUCCEEDED(R.api.MFCreateSample(&smp)) && smp) {
                    LONGLONG ts = (LONGLONG)(samples_written * 10000000ULL / 48000ULL);
                    LONGLONG dur = (LONGLONG)((uint64_t)n * 10000000ULL / 48000ULL);
                    IMFSample_AddBuffer(smp, buf);
                    IMFSample_SetSampleTime(smp, ts);
                    IMFSample_SetSampleDuration(smp, dur);
                    EnterCriticalSection(&R.sw_cs);
                    if (!R.stopping && R.sw)
                        IMFSinkWriter_WriteSample(R.sw, R.aud_stream, smp);
                    LeaveCriticalSection(&R.sw_cs);
                    IMFSample_Release(smp);
                }
            }
            IMFMediaBuffer_Release(buf);
        }
        samples_written += (uint64_t)n;
    }
    mem_free(b_sys);
    mem_free(b_mic);
    mem_free(pcm);
    R.api.CoUninitialize();
    return 0;
}

static DWORD WINAPI video_thread(void *arg)
{
    (void)arg;
    R.api.CoInitializeEx(NULL, COINIT_MULTITHREADED);
    Img cap;
    if (!img_create(&cap, R.w, R.h)) {
        R.api.CoUninitialize();
        return 1;
    }
    DWORD frame_bytes = (DWORD)(R.w * R.h * 4);
    double period_ms = 1000.0 / (double)R.fps;
    double next_ms = 0.0;
    LONGLONG last_ts = -1;
    LONGLONG frame_dur = 10000000LL / R.fps;

    while (!R.stopping) {
        if (R.paused) {
            Sleep(25);
            continue;
        }
        uint32_t ms = rec_elapsed_ms();
        if ((double)ms < next_ms) {
            int wait = (int)(next_ms - (double)ms);
            if (wait > 0)
                Sleep((DWORD)MINI(wait, 30));
            continue;
        }
        ms = rec_elapsed_ms();
        while (next_ms <= (double)ms)
            next_ms += period_ms;

        HDC scr = GetDC(NULL);
        if (scr) {
            BitBlt(cap.dc, 0, 0, R.w, R.h, scr, R.rc.left, R.rc.top, SRCCOPY | CAPTUREBLT);
            ReleaseDC(NULL, scr);
        }
        GdiFlush();

        POINT pt;
        GetCursorPos(&pt);
        push_cursor(ms, pt, detect_cursor_shape());

        IMFMediaBuffer *buf = NULL;
        IMFSample *smp = NULL;
        if (SUCCEEDED(R.api.MFCreateMemoryBuffer(frame_bytes, &buf)) && buf) {
            BYTE *dst = NULL;
            if (SUCCEEDED(IMFMediaBuffer_Lock(buf, &dst, NULL, NULL)) && dst) {
                memcpy(dst, cap.px, frame_bytes);
                IMFMediaBuffer_Unlock(buf);
                IMFMediaBuffer_SetCurrentLength(buf, frame_bytes);
                if (SUCCEEDED(R.api.MFCreateSample(&smp)) && smp) {
                    LONGLONG ts = (LONGLONG)ms * 10000LL;
                    if (ts <= last_ts)
                        ts = last_ts + 10000LL;
                    last_ts = ts;
                    IMFSample_AddBuffer(smp, buf);
                    IMFSample_SetSampleTime(smp, ts);
                    IMFSample_SetSampleDuration(smp, frame_dur);
                    EnterCriticalSection(&R.sw_cs);
                    if (!R.stopping && R.sw)
                        IMFSinkWriter_WriteSample(R.sw, R.vid_stream, smp);
                    LeaveCriticalSection(&R.sw_cs);
                    IMFSample_Release(smp);
                }
            }
            IMFMediaBuffer_Release(buf);
        }
    }
    img_destroy(&cap);
    R.api.CoUninitialize();
    return 0;
}

/* ---- Captist Floating Top Notch (`sniplite.rec.notch`) & Region Frame --------------- */

static RECT notch_btn_rect(int btn)
{
    /* Notch size: ~248 x 36 logical px; buttons on the right */
    int bw = rpx(26), bh = rpx(24), gap = rpx(4);
    int y = (R.notch_img.h - bh) / 2;
    if (btn == 3) { /* Discard X */
        int x = R.notch_img.w - rpx(8) - bw;
        return (RECT){x, y, x + bw, y + bh};
    }
    if (btn == 2) { /* Stop ■ */
        int sw = rpx(56);
        int x = R.notch_img.w - rpx(8) - bw - gap - sw;
        return (RECT){x, y, x + sw, y + bh};
    }
    /* Pause/Resume */
    int sw = rpx(56);
    int x = R.notch_img.w - rpx(8) - bw - gap - sw - gap - bw;
    return (RECT){x, y, x + bw, y + bh};
}

static int notch_hit(POINT p)
{
    for (int i = 1; i <= 3; i++) {
        RECT r = notch_btn_rect(i);
        if (PtInRect(&r, p))
            return i;
    }
    return 0;
}

static void notch_paint(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    int w = R.notch_img.w, hgt = R.notch_img.h;
    Surf s = surf_img(&R.notch_img, 0, 0);
    d_fill(&s, (RECT){0, 0, w, hgt}, 0x18181E);
    d_frame(&s, (RECT){0, 0, w, hgt}, 1, 0x3A3A46);

    uint32_t ms = rec_elapsed_ms();
    int sec = (int)(ms / 1000);
    bool blink = R.paused ? true : ((ms / 500) & 1) == 0;
    uint32_t dot_c = R.paused ? 0xF59E0B : (blink ? 0xEF4444 : 0x991B1B);
    d_disc(&s, (float)rpx(18), (float)hgt * 0.5f, (float)rpx(5), dot_c, 255);

    /* Buttons */
    for (int i = 1; i <= 3; i++) {
        RECT br = notch_btn_rect(i);
        uint32_t bg = i == 2 ? (R.down_btn == 2 ? 0xB91C1C : R.hover_btn == 2 ? 0xDC2626 : 0xEF4444)
                             : (R.down_btn == i ? 0x3F3F4E : R.hover_btn == i ? 0x32323E : 0x262630);
        d_fill(&s, br, bg);
        float cx = (float)(br.left + br.right) * 0.5f;
        float cy = (float)(br.top + br.bottom) * 0.5f;
        if (i == 1) {
            if (R.paused) {
                float tri[] = {cx - rpx(3), cy - rpx(5), cx + rpx(5), cy, cx - rpx(3), cy + rpx(5)};
                d_convex(&s, tri, 3, 0xF4F4F5, 255);
            } else {
                int pw = MAXI(2, rpx(3)), ph = rpx(10), pg = MAXI(2, rpx(2));
                d_fill(&s, (RECT){(int)cx - pg - pw, (int)cy - ph / 2, (int)cx - pg, (int)cy + ph / 2}, 0xF4F4F5);
                d_fill(&s, (RECT){(int)cx + pg, (int)cy - ph / 2, (int)cx + pg + pw, (int)cy + ph / 2}, 0xF4F4F5);
            }
        } else if (i == 3) {
            d_icon(&s, IC_CLOSE, (float)(br.left + rpx(4)), (float)(br.top + rpx(3)), (float)(br.bottom - br.top - rpx(6)),
                   0xD4D4D8);
        }
    }

    WCHAR tbuf[32];
    wsprintfW(tbuf, L"%02d:%02d", sec / 60, sec % 60);
    HFONT f = CreateFontW(-rpx(14), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                          CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    HFONT fs = CreateFontW(-rpx(12), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, T(FONT));
    HGDIOBJ of = SelectObject(R.notch_img.dc, f);
    SetBkMode(R.notch_img.dc, TRANSPARENT);
    SetTextColor(R.notch_img.dc, RGB(248, 248, 252));
    RECT b1 = notch_btn_rect(1);
    RECT tr = {rpx(30), 0, b1.left - rpx(6), hgt};
    DrawTextW(R.notch_img.dc, tbuf, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    SelectObject(R.notch_img.dc, fs);
    RECT b2 = notch_btn_rect(2);
    DrawTextW(R.notch_img.dc, T(REC_STOP_BTN), -1, &b2, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(R.notch_img.dc, of);
    DeleteObject(f);
    DeleteObject(fs);

    GdiFlush();
    BitBlt(dc, 0, 0, w, hgt, R.notch_img.dc, 0, 0, SRCCOPY);
    EndPaint(h, &ps);
}

static void toggle_pause(void)
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!R.paused) {
        R.pause_begin_tick = now.QuadPart;
        InterlockedExchange(&R.paused, 1);
    } else {
        if (R.pause_begin_tick)
            R.paused_ticks += now.QuadPart - R.pause_begin_tick;
        R.pause_begin_tick = 0;
        InterlockedExchange(&R.paused, 0);
    }
    InvalidateRect(R.notch, NULL, FALSE);
}

static LRESULT CALLBACK notch_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_PAINT:
        notch_paint(h);
        return 0;
    case WM_TIMER:
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_APP_REC_STOP:
        if (wp)
            InterlockedExchange(&R.discard, 1);
        PostQuitMessage(0);
        return 0;
    case WM_MOUSEMOVE: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        if (R.drag_notch) {
            POINT c;
            GetCursorPos(&c);
            SetWindowPos(h, NULL, R.win_pt.x + c.x - R.drag_pt.x, R.win_pt.y + c.y - R.drag_pt.y, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        int hit = notch_hit(pt);
        if (hit != R.hover_btn) {
            R.hover_btn = hit;
            InvalidateRect(h, NULL, FALSE);
        }
        TRACKMOUSEEVENT tme = {sizeof tme, TME_LEAVE, h, 0};
        TrackMouseEvent(&tme);
        return 0;
    }
    case WM_MOUSELEAVE:
        R.hover_btn = 0;
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_LBUTTONDOWN: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int hit = notch_hit(pt);
        SetCapture(h);
        if (hit) {
            R.down_btn = hit;
            InvalidateRect(h, NULL, FALSE);
        } else {
            R.drag_notch = true;
            GetCursorPos(&R.drag_pt);
            RECT wr;
            GetWindowRect(h, &wr);
            R.win_pt.x = wr.left;
            R.win_pt.y = wr.top;
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int was = R.down_btn;
        bool was_drag = R.drag_notch;
        R.drag_notch = false;
        R.down_btn = 0;
        if (GetCapture() == h)
            ReleaseCapture();
        if (was_drag)
            return 0;
        int hit = notch_hit(pt);
        InvalidateRect(h, NULL, FALSE);
        if (hit && hit == was) {
            if (hit == 1)
                toggle_pause();
            else if (hit == 2)
                PostQuitMessage(0);
            else if (hit == 3) {
                InterlockedExchange(&R.discard, 1);
                PostQuitMessage(0);
            }
        }
        return 0;
    }
    case WM_CAPTURECHANGED:
        R.drag_notch = false;
        R.down_btn = 0;
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static LRESULT CALLBACK frame_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        HBRUSH br = CreateSolidBrush(RGB(239, 68, 68));
        FillRect(dc, &ps.rcPaint, br);
        DeleteObject(br);
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static bool write_meta_file(uint32_t duration_ms)
{
    HANDLE f = CreateFileW(R.meta_bin, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    RecMetaHeader hdr = {0};
    hdr.magic = REC_MAGIC;
    hdr.version = REC_META_VER;
    hdr.rec_x = R.rc.left;
    hdr.rec_y = R.rc.top;
    hdr.rec_w = R.w;
    hdr.rec_h = R.h;
    hdr.fps = R.fps;
    hdr.duration_ms = duration_ms;
    hdr.has_audio = R.has_audio ? 1 : 0;
    hdr.n_cur = R.n_cur;
    hdr.n_click = R.n_click;
    hdr.n_key = R.n_key;

    DWORD wr = 0;
    bool ok = WriteFile(f, &hdr, sizeof hdr, &wr, NULL) && wr == sizeof hdr;
    if (ok && R.n_cur)
        ok = WriteFile(f, R.cur, R.n_cur * sizeof *R.cur, &wr, NULL) && wr == R.n_cur * sizeof *R.cur;
    if (ok && R.n_click)
        ok = WriteFile(f, R.clicks, R.n_click * sizeof *R.clicks, &wr, NULL) && wr == R.n_click * sizeof *R.clicks;
    if (ok && R.n_key)
        ok = WriteFile(f, R.keys, R.n_key * sizeof *R.keys, &wr, NULL) && wr == R.n_key * sizeof *R.keys;
    CloseHandle(f);
    return ok;
}

static bool try_setup_sink_writer(bool hw_xform)
{
    R.sw = NULL;
    IMFAttributes *attr = NULL;
    R.api.MFCreateAttributes(&attr, 1);
    if (attr)
        IMFAttributes_SetUINT32(attr, &MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, hw_xform ? TRUE : FALSE);
    HRESULT hr = R.api.MFCreateSinkWriterFromURL(R.raw_mp4, NULL, attr, &R.sw);
    if (attr)
        IMFAttributes_Release(attr);
    if (FAILED(hr) || !R.sw)
        return false;

    IMFMediaType *vout = NULL, *vin = NULL;
    if (FAILED(R.api.MFCreateMediaType(&vout)) || FAILED(R.api.MFCreateMediaType(&vin))) {
        if (vout) IMFMediaType_Release(vout);
        if (vin) IMFMediaType_Release(vin);
        IMFSinkWriter_Release(R.sw);
        R.sw = NULL;
        return false;
    }

    int64_t br64 = (int64_t)R.w * R.h * R.fps / 2;
    UINT32 bitrate = (UINT32)CLAMPI(br64, 8000000, 45000000);
    IMFMediaType_SetGUID(vout, &MF_MT_MAJOR_TYPE, &MFMediaType_Video);
    IMFMediaType_SetGUID(vout, &MF_MT_SUBTYPE, &MFVideoFormat_H264);
    IMFMediaType_SetUINT32(vout, &MF_MT_AVG_BITRATE, bitrate);
    IMFMediaType_SetUINT32(vout, &MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    IMFMediaType_SetUINT32(vout, &MF_MT_MAX_KEYFRAME_SPACING, (UINT32)R.fps);
    IMFMediaType_SetUINT32(vout, &MF_MT_MPEG2_PROFILE, 100); /* H.264 High Profile for crisp UI text */
    IMFMediaType_SetUINT64(vout, &MF_MT_FRAME_SIZE, ((UINT64)(UINT32)R.w << 32) | (UINT32)R.h);
    IMFMediaType_SetUINT64(vout, &MF_MT_FRAME_RATE, ((UINT64)(UINT32)R.fps << 32) | 1);
    IMFMediaType_SetUINT64(vout, &MF_MT_PIXEL_ASPECT_RATIO, ((UINT64)1 << 32) | 1);

    hr = IMFSinkWriter_AddStream(R.sw, vout, &R.vid_stream);
    if (FAILED(hr)) {
        /* Fallback without explicit High Profile if driver rejects */
        IMFMediaType_DeleteItem(vout, &MF_MT_MPEG2_PROFILE);
        hr = IMFSinkWriter_AddStream(R.sw, vout, &R.vid_stream);
    }
    IMFMediaType_Release(vout);
    if (FAILED(hr)) {
        IMFMediaType_Release(vin);
        IMFSinkWriter_Release(R.sw);
        R.sw = NULL;
        return false;
    }

    IMFMediaType_SetGUID(vin, &MF_MT_MAJOR_TYPE, &MFMediaType_Video);
    IMFMediaType_SetGUID(vin, &MF_MT_SUBTYPE, &MFVideoFormat_RGB32);
    IMFMediaType_SetUINT32(vin, &MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    IMFMediaType_SetUINT64(vin, &MF_MT_FRAME_SIZE, ((UINT64)(UINT32)R.w << 32) | (UINT32)R.h);
    IMFMediaType_SetUINT64(vin, &MF_MT_FRAME_RATE, ((UINT64)(UINT32)R.fps << 32) | 1);
    IMFMediaType_SetUINT64(vin, &MF_MT_PIXEL_ASPECT_RATIO, ((UINT64)1 << 32) | 1);
    IMFMediaType_SetUINT32(vin, &MF_MT_DEFAULT_STRIDE, (UINT32)(R.w * 4));
    hr = IMFSinkWriter_SetInputMediaType(R.sw, R.vid_stream, vin, NULL);
    IMFMediaType_Release(vin);
    if (FAILED(hr)) {
        IMFSinkWriter_Release(R.sw);
        R.sw = NULL;
        return false;
    }

    if (R.has_audio) {
        IMFMediaType *aout = NULL, *ain = NULL;
        if (SUCCEEDED(R.api.MFCreateMediaType(&aout)) && SUCCEEDED(R.api.MFCreateMediaType(&ain))) {
            IMFMediaType_SetGUID(aout, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
            IMFMediaType_SetGUID(aout, &MF_MT_SUBTYPE, &MFAudioFormat_AAC);
            IMFMediaType_SetUINT32(aout, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
            IMFMediaType_SetUINT32(aout, &MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000);
            IMFMediaType_SetUINT32(aout, &MF_MT_AUDIO_NUM_CHANNELS, 2);
            IMFMediaType_SetUINT32(aout, &MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 16000);

            IMFMediaType_SetGUID(ain, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
            IMFMediaType_SetGUID(ain, &MF_MT_SUBTYPE, &MFAudioFormat_PCM);
            IMFMediaType_SetUINT32(ain, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
            IMFMediaType_SetUINT32(ain, &MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000);
            IMFMediaType_SetUINT32(ain, &MF_MT_AUDIO_NUM_CHANNELS, 2);
            IMFMediaType_SetUINT32(ain, &MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
            IMFMediaType_SetUINT32(ain, &MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 48000 * 4);

            if (FAILED(IMFSinkWriter_AddStream(R.sw, aout, &R.aud_stream)) ||
                FAILED(IMFSinkWriter_SetInputMediaType(R.sw, R.aud_stream, ain, NULL)))
                R.has_audio = false;
            IMFMediaType_Release(aout);
            IMFMediaType_Release(ain);
        } else {
            if (aout) IMFMediaType_Release(aout);
            if (ain) IMFMediaType_Release(ain);
            R.has_audio = false;
        }
    }

    if (FAILED(IMFSinkWriter_BeginWriting(R.sw))) {
        IMFSinkWriter_Release(R.sw);
        R.sw = NULL;
        DeleteFileW(R.raw_mp4);
        return false;
    }
    return true;
}

static bool setup_sink_writer(void)
{
    if (try_setup_sink_writer(true))
        return true;
    return try_setup_sink_writer(false);
}

static int parse_int_arg(const WCHAR *s, int def)
{
    if (!s || !*s) return def;
    bool neg = *s == L'-';
    if (neg) s++;
    if (*s < L'0' || *s > L'9') return def;
    int v = 0;
    while (*s >= L'0' && *s <= L'9')
        v = v * 10 + (*s++ - L'0');
    return neg ? -v : v;
}

static int run_record(HINSTANCE inst, int argc, WCHAR **argv)
{
    if (argc < 8)
        return 1;
    int x = parse_int_arg(argv[2], 0);
    int y = parse_int_arg(argv[3], 0);
    int w = parse_int_arg(argv[4], 1280) & ~1;
    int h = parse_int_arg(argv[5], 720) & ~1;
    int fps = parse_int_arg(argv[6], 30);
    int flags = parse_int_arg(argv[7], 13);
    if (w < 64 || h < 64)
        return 1;
    if (fps < 15 || fps > 60)
        fps = 30;

    memset(&R, 0, sizeof R);
    R.inst = inst;
    SetRect(&R.rc, x, y, x + w, y + h);
    R.w = w;
    R.h = h;
    R.fps = fps;
    R.sys_audio = (flags & 1) != 0;
    R.mic = (flags & 2) != 0;
    R.auto_zoom = (flags & 4) != 0;
    R.want_keys = (flags & 8) != 0;

    if (!rec_api_init(&R.api)) {
        MessageBoxW(NULL, T(REC_NO_MF), L"sniplite", MB_OK | MB_ICONERROR);
        return 1;
    }
    R.api.CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(R.api.MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET))) {
        MessageBoxW(NULL, T(REC_NO_MF), L"sniplite", MB_OK | MB_ICONERROR);
        R.api.CoUninitialize();
        rec_api_free(&R.api);
        return 1;
    }
    if (R.api.timeBeginPeriod)
        R.api.timeBeginPeriod(1);

    WCHAR tmp[MAX_PATH];
    if (!GetTempPathW(MAX_PATH, tmp))
        lstrcpyW(tmp, L".\\");
    wsprintfW(R.dir, L"%ssniplite_rec_%lu_%lu", tmp, GetCurrentProcessId(), GetTickCount());
    if (!CreateDirectoryW(R.dir, NULL)) {
        R.api.MFShutdown();
        R.api.CoUninitialize();
        rec_api_free(&R.api);
        return 1;
    }
    wsprintfW(R.raw_mp4, L"%s\\raw.mp4", R.dir);
    wsprintfW(R.meta_bin, L"%s\\meta.bin", R.dir);

    InitializeCriticalSection(&R.sw_cs);
    InitializeCriticalSection(&R.meta_cs);

    AudioCtx ac = {0};
    if (R.sys_audio) wasapi_open(&ac.sys, true);
    if (R.mic) wasapi_open(&ac.mic, false);
    R.has_audio = ac.sys.active || ac.mic.active;

    if (!setup_sink_writer()) {
        if (R.sw) IMFSinkWriter_Release(R.sw);
        wasapi_close(&ac.sys);
        wasapi_close(&ac.mic);
        DeleteCriticalSection(&R.sw_cs);
        DeleteCriticalSection(&R.meta_cs);
        rec_cleanup_dir(R.dir);
        MessageBoxW(NULL, T(REC_NO_MF), L"sniplite", MB_OK | MB_ICONERROR);
        if (R.api.timeEndPeriod) R.api.timeEndPeriod(1);
        R.api.MFShutdown();
        R.api.CoUninitialize();
        rec_api_free(&R.api);
        return 1;
    }

    /* Setup Captist Floating Notch + Region Border Frame (excluded from capture!) */
    POINT mid = {(R.rc.left + R.rc.right) / 2, (R.rc.top + R.rc.bottom) / 2};
    R.s = dpi_scale_at(mid);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromRect(&R.rc, MONITOR_DEFAULTTONEAREST), &mi);

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = notch_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = REC_NOTCH_CLASS;
    RegisterClassW(&wc);

    int nw = rpx(230), nh = rpx(36);
    int nx = mi.rcMonitor.left + (mi.rcMonitor.right - mi.rcMonitor.left - nw) / 2;
    int ny = mi.rcMonitor.top + rpx(8);
    if (img_create(&R.notch_img, nw, nh)) {
        R.notch = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, REC_NOTCH_CLASS, L"sniplite",
                                  WS_POPUP, nx, ny, nw, nh, NULL, NULL, inst, NULL);
        if (R.notch) {
            SetWindowDisplayAffinity(R.notch, WDA_EXCLUDEFROMCAPTURE);
            int round = 2;
            DwmSetWindowAttribute(R.notch, DWMWA_WINDOW_CORNER_PREFERENCE, &round, sizeof round);
            ShowWindow(R.notch, SW_SHOWNOACTIVATE);
            SetTimer(R.notch, 1, 200, NULL);
        }
    }

    /* Show recording border ring when recording a sub-region */
    if (R.rc.left > mi.rcMonitor.left || R.rc.top > mi.rcMonitor.top ||
        R.rc.right < mi.rcMonitor.right || R.rc.bottom < mi.rcMonitor.bottom) {
        WNDCLASSW fc = {0};
        fc.lpfnWndProc = frame_proc;
        fc.hInstance = inst;
        fc.lpszClassName = REC_FRAME_CLASS;
        RegisterClassW(&fc);
        int t = MAXI(rpx(2), 2);
        R.frame = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT,
                                  REC_FRAME_CLASS, L"sniplite", WS_POPUP, R.rc.left - t, R.rc.top - t, w + 2 * t,
                                  h + 2 * t, NULL, NULL, inst, NULL);
        if (R.frame) {
            SetWindowDisplayAffinity(R.frame, WDA_EXCLUDEFROMCAPTURE);
            SetLayeredWindowAttributes(R.frame, 0, 220, LWA_ALPHA);
            HRGN ring = CreateRectRgn(0, 0, w + 2 * t, h + 2 * t);
            HRGN hole = CreateRectRgn(t, t, t + w, t + h);
            CombineRgn(ring, ring, hole, RGN_DIFF);
            DeleteObject(hole);
            SetWindowRgn(R.frame, ring, FALSE);
            ShowWindow(R.frame, SW_SHOWNOACTIVATE);
            if (R.notch)
                SetWindowPos(R.notch, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }

    QueryPerformanceFrequency(&R.qpc_freq);
    QueryPerformanceCounter(&R.qpc_start);

    R.ms_hook = SetWindowsHookExW(WH_MOUSE_LL, rec_ms_proc, inst, 0);
    R.kb_hook = SetWindowsHookExW(WH_KEYBOARD_LL, rec_kb_proc, inst, 0);
    R.vid_thread = CreateThread(NULL, 0, video_thread, NULL, 0, NULL);
    if (R.has_audio)
        R.aud_thread = CreateThread(NULL, 0, audio_thread, &ac, 0, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    uint32_t dur_ms = rec_elapsed_ms();
    InterlockedExchange(&R.stopping, 1);
    if (R.ms_hook) UnhookWindowsHookEx(R.ms_hook);
    if (R.kb_hook) UnhookWindowsHookEx(R.kb_hook);
    if (R.notch) {
        KillTimer(R.notch, 1);
        DestroyWindow(R.notch);
    }
    if (R.frame) DestroyWindow(R.frame);
    img_destroy(&R.notch_img);

    if (R.vid_thread) {
        WaitForSingleObject(R.vid_thread, 5000);
        CloseHandle(R.vid_thread);
    }
    if (R.aud_thread) {
        WaitForSingleObject(R.aud_thread, 5000);
        CloseHandle(R.aud_thread);
    }
    wasapi_close(&ac.sys);
    wasapi_close(&ac.mic);

    if (R.sw) {
        if (!R.discard)
            IMFSinkWriter_Finalize(R.sw);
        IMFSinkWriter_Release(R.sw);
        R.sw = NULL;
    }
    DeleteCriticalSection(&R.sw_cs);
    DeleteCriticalSection(&R.meta_cs);

    if (R.api.timeEndPeriod)
        R.api.timeEndPeriod(1);
    R.api.MFShutdown();
    R.api.CoUninitialize();
    rec_api_free(&R.api);

    bool ok = !R.discard && dur_ms >= 200 && write_meta_file(dur_ms);
    mem_free(R.cur);
    mem_free(R.clicks);
    mem_free(R.keys);
    R.cur = NULL;
    R.clicks = NULL;
    R.keys = NULL;

    if (!ok) {
        rec_cleanup_dir(R.dir);
        return 0;
    }
    /* Transition directly into Captist-style Preview & Export Editor */
    return rec_editor_run(inst, R.dir);
}

int record_helper(int argc, WCHAR **argv)
{
    if (argc > 1 && arg_eq(argv[1], L"--record-launcher"))
        return run_launcher(GetModuleHandleW(NULL));
    if (argc > 1 && arg_eq(argv[1], L"--record-editor") && argc > 2)
        return rec_editor_run(GetModuleHandleW(NULL), argv[2]);
    return run_record(GetModuleHandleW(NULL), argc, argv);
}
