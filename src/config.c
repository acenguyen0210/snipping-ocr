/* Settings file and hotkey names.
 * sniplite.ini lives next to the exe and is only written from the preferences window;
 * without it everything uses the defaults. */
#include "config.h"
#include "lang.h"

static const struct {
    const WCHAR *name;
    UINT vk;
} kKeys[] = {
    {L"PrtSc", VK_SNAPSHOT}, {L"PrintScreen", VK_SNAPSHOT}, {L"Print", VK_SNAPSHOT}, {L"Insert", VK_INSERT},
    {L"Ins", VK_INSERT},     {L"Delete", VK_DELETE},       {L"Del", VK_DELETE},     {L"Home", VK_HOME},
    {L"End", VK_END},        {L"PgUp", VK_PRIOR},          {L"PageUp", VK_PRIOR},   {L"PgDn", VK_NEXT},
    {L"PageDown", VK_NEXT},  {L"Pause", VK_PAUSE},         {L"ScrollLock", VK_SCROLL}, {L"Space", VK_SPACE},
    {L"Tab", VK_TAB},        {L"`", VK_OEM_3},             {L"Up", VK_UP},          {L"Down", VK_DOWN},
    {L"Left", VK_LEFT},      {L"Right", VK_RIGHT},
};

bool hotkey_parse(const WCHAR *s, UINT *mod, UINT *vk)
{
    *mod = *vk = 0;
    if (!*s || arg_eq(s, L"none") || arg_eq(s, L"off"))
        return true;
    WCHAR buf[64];
    lstrcpynW(buf, s, COUNTOF(buf));
    for (WCHAR *tok = buf, *next; tok; tok = next) {
        next = wcschr(tok, L'+');
        if (next)
            *next++ = 0;
        if (!*tok)
            return false;
        if (arg_eq(tok, L"ctrl") || arg_eq(tok, L"control"))
            *mod |= MOD_CONTROL;
        else if (arg_eq(tok, L"alt"))
            *mod |= MOD_ALT;
        else if (arg_eq(tok, L"shift"))
            *mod |= MOD_SHIFT;
        else if (arg_eq(tok, L"win"))
            *mod |= MOD_WIN;
        else if (*vk)
            return false; /* two keys */
        else if (!tok[1] && ((tok[0] >= L'a' && tok[0] <= L'z') || (tok[0] >= L'A' && tok[0] <= L'Z') ||
                             (tok[0] >= L'0' && tok[0] <= L'9')))
            *vk = (UINT)(tok[0] >= L'a' ? tok[0] - 32 : tok[0]);
        else if ((tok[0] == L'f' || tok[0] == L'F') && tok[1] >= L'1' && tok[1] <= L'9') {
            int n = 0;
            for (WCHAR *p = tok + 1; *p; p++) {
                if (*p < L'0' || *p > L'9')
                    return false;
                n = n * 10 + (*p - L'0');
            }
            if (n < 1 || n > 24)
                return false;
            *vk = VK_F1 + (UINT)n - 1;
        } else if ((tok[0] == L'n' || tok[0] == L'N') && !wcsncmp(tok + 1, L"um", 2) && tok[3] >= L'0' &&
                   tok[3] <= L'9' && !tok[4]) {
            *vk = VK_NUMPAD0 + (UINT)(tok[3] - L'0');
        } else {
            for (int i = 0; i < COUNTOF(kKeys) && !*vk; i++)
                if (arg_eq(tok, kKeys[i].name))
                    *vk = kKeys[i].vk;
            if (!*vk)
                return false;
        }
    }
    return *vk != 0;
}

void hotkey_format(UINT mod, UINT vk, WCHAR *out)
{
    out[0] = 0;
    if (!vk) {
        lstrcpyW(out, L"none");
        return;
    }
    if (mod & MOD_CONTROL) lstrcatW(out, L"Ctrl+");
    if (mod & MOD_ALT) lstrcatW(out, L"Alt+");
    if (mod & MOD_SHIFT) lstrcatW(out, L"Shift+");
    if (mod & MOD_WIN) lstrcatW(out, L"Win+");
    WCHAR k[16] = {0};
    if (vk >= VK_F1 && vk <= VK_F24)
        wsprintfW(k, L"F%u", vk - VK_F1 + 1);
    else if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        k[0] = (WCHAR)vk;
    else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        wsprintfW(k, L"Num%u", vk - VK_NUMPAD0);
    else
        for (int i = 0; i < COUNTOF(kKeys); i++)
            if (kKeys[i].vk == vk) {
                lstrcpyW(k, kKeys[i].name);
                break;
            }
    lstrcatW(out, k);
}

void config_defaults(Config *c)
{
    memset(c, 0, sizeof *c);
    hotkey_parse(L"F1", &c->mod[HK_CAPTURE], &c->vk[HK_CAPTURE]);
    hotkey_parse(L"Shift+F1", &c->mod[HK_QUICK], &c->vk[HK_QUICK]);
    hotkey_parse(L"F3", &c->mod[HK_PIN], &c->vk[HK_PIN]);
    hotkey_parse(L"Shift+F3", &c->mod[HK_TOGGLE], &c->vk[HK_TOGGLE]);
    hotkey_parse(L"F4", &c->mod[HK_OCR], &c->vk[HK_OCR]);
    hotkey_parse(L"Shift+F4", &c->mod[HK_OCRCOPY], &c->vk[HK_OCRCOPY]);
    hotkey_parse(L"Ctrl+Q", &c->mod[HK_TRANS_POPUP], &c->vk[HK_TRANS_POPUP]);
    hotkey_parse(L"Ctrl+Shift+Q", &c->mod[HK_TRANS_WIN], &c->vk[HK_TRANS_WIN]);
    hotkey_parse(L"F2", &c->mod[HK_RECORD], &c->vk[HK_RECORD]);
    hotkey_parse(L"Ctrl+Alt+D", &c->mod[HK_DICT], &c->vk[HK_DICT]);
    c->tray = true;
    c->pin_top = true;
    c->pin_text = true;
    c->auto_update = true;
    c->exit_ask = true;
    c->trans_service = TR_SVC_GOOGLE;
    lstrcpyW(c->trans_src, L"auto");
    lstrcpyW(c->trans_dst, L"vi");
    lstrcpyW(c->trans_alt, L"en");
    c->trans_double_ctrl = true;
    c->trans_mouse_mode = false;
    c->trans_instant = true;
    c->trans_popup_pin = false;
    c->dict_in_translate = true;
    c->rec_fps = 30;
    c->rec_sys_audio = true;
    c->rec_mic = false;
    c->rec_auto_zoom = true;
    c->rec_zoom_depth = 20;
    c->rec_ripple = true;
    c->rec_keys = true;
    c->rec_blur = true;
    c->rec_bg = 1;
    c->rec_aspect = 0;
    c->rec_padding = 8;
    c->rec_corner = 12;
    c->rec_shadow = true;
}

void config_path(WCHAR *out, int cap) { ini_path(out, cap); }

static const WCHAR *kHkKeys[HK_COUNT] = {NULL,
                                         L"hotkey",
                                         L"quick_hotkey",
                                         L"pin_hotkey",
                                         L"toggle_hotkey",
                                         L"ocr_hotkey",
                                         L"ocr_copy_hotkey",
                                         L"translate_hotkey",
                                         L"translate_win_hotkey",
                                         L"record_hotkey",
                                         L"dict_hotkey"};
static const WCHAR *kThemes[] = {L"auto", L"light", L"dark"}; /* by THEME_* */
static const WCHAR *kDetects[] = {L"controls", L"windows", L"elements"}; /* by DETECT_* */
static const WCHAR *kTransServices[TR_SVC_COUNT] = {L"google", L"mymemory", L"dict"};
/* the file names: two or more of y M d H m s in a row stand for that part of the time */
static const WCHAR *kNames[NAME_COUNT] = {L"sniplite_yyyy-MM-dd_HH-mm-ss",   L"sniplite_yyyyMMdd_HHmmss",
                                          L"Screenshot_yyyy-MM-dd_HH-mm-ss", L"Screenshot_yyyyMMdd_HHmmss",
                                          L"yyyy-MM-dd_HH-mm-ss",            L"yyyyMMdd_HHmmss",
                                          L"yyyyMMddHHmmss"};

int name_format(int name, const SYSTEMTIME *t, WCHAR *out)
{
    static const WCHAR letter[] = L"yMdHms";
    static const uint8_t part[] = {0, 1, 3, 4, 5, 6}; /* that WORD of a SYSTEMTIME */
    WCHAR *o = out;
    for (const WCHAR *p = kNames[name]; *p;) {
        const WCHAR *l = wcschr(letter, *p);
        int n = 1;
        while (p[n] == *p)
            n++;
        if (!l || n < 2) {
            *o++ = *p++;
            continue;
        }
        unsigned v = ((const WORD *)t)[part[l - letter]];
        for (int d = n; d--; v /= 10)
            o[d] = (WCHAR)(L'0' + v % 10);
        o += n, p += n;
    }
    *o = 0;
    return (int)(o - out);
}

/* The file's text and a 0 after it (mem_alloc gives zeros); NULL or empty when it cannot be read. */
static char *ini_text(const WCHAR *path)
{
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return NULL;
    DWORD size = GetFileSize(f, NULL), n = 0;
    char *text = size < 1 << 20 ? mem_alloc(size + 1) : NULL;
    if (text && !ReadFile(f, text, size, &n, NULL))
        text[0] = 0;
    CloseHandle(f);
    return text;
}

/* A value that may be any text (a folder's name). The file is UTF-8, which the profile
 * functions read as the ANSI code page: fine for the keys and values in ASCII, not for this. */
static void ini_utf8(const char *text, const char *key, WCHAR *out, int cap)
{
    out[0] = 0;
    int klen = lstrlenA(key);
    for (const char *p = text; p && *p;) {
        const char *end = p;
        while (*end && *end != '\n')
            end++;
        const char *next = *end ? end + 1 : end, *v = p + klen;
        while (end > p && (end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t'))
            end--;
        if (end - p > klen && CompareStringA(LOCALE_INVARIANT, NORM_IGNORECASE, p, klen, key, klen) == CSTR_EQUAL) {
            while (v < end && (*v == ' ' || *v == '\t'))
                v++;
            if (v < end && *v == '=') {
                for (v++; v < end && (*v == ' ' || *v == '\t'); v++) {
                }
                int w = MultiByteToWideChar(CP_UTF8, 0, v, (int)(end - v), out, cap - 1);
                out[w > 0 ? w : 0] = 0;
            }
        }
        p = next;
    }
}

/* which of the n words of k the setting key holds: the first when it is none of them */
static int ini_pick(const WCHAR *path, const WCHAR *key, const WCHAR *const *k, int n)
{
    WCHAR v[64];
    GetPrivateProfileStringW(L"sniplite", key, k[0], v, COUNTOF(v), path);
    for (int i = n - 1; i > 0; i--)
        if (arg_eq(v, k[i]))
            return i;
    return 0;
}

bool config_load(Config *c)
{
    config_defaults(c);
    WCHAR path[MAX_PATH];
    config_path(path, MAX_PATH);
    if (!path[0] || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES)
        return false;
    WCHAR v[64];
    for (int id = 1; id < HK_COUNT; id++) {
        UINT mod, vk;
        GetPrivateProfileStringW(L"sniplite", kHkKeys[id], L"\x1F", v, COUNTOF(v), path);
        if (v[0] != 0x1F && hotkey_parse(v, &mod, &vk)) { /* a bad value keeps the default */
            c->mod[id] = mod;
            c->vk[id] = vk;
        }
    }
    GetPrivateProfileStringW(L"sniplite", L"capture", L"dxgi", v, COUNTOF(v), path);
    c->gdi = arg_eq(v, L"gdi");
    c->tray = GetPrivateProfileIntW(L"sniplite", L"tray", 1, path) != 0;
    c->pin_top = GetPrivateProfileIntW(L"sniplite", L"pin_top", 1, path) != 0;
    c->pin_text = GetPrivateProfileIntW(L"sniplite", L"pin_text", 1, path) != 0;
    c->auto_update = GetPrivateProfileIntW(L"sniplite", L"auto_update", 1, path) != 0;
    c->exit_ask = GetPrivateProfileIntW(L"sniplite", L"exit_ask", 1, path) != 0;
    c->also_save = GetPrivateProfileIntW(L"sniplite", L"also_save", 0, path) != 0;
    c->block_fullscreen = GetPrivateProfileIntW(L"sniplite", L"block_fullscreen", 0, path) != 0;
    c->theme = ini_pick(path, L"theme", kThemes, COUNTOF(kThemes));
    c->detect = ini_pick(path, L"detect", kDetects, COUNTOF(kDetects));
    c->name = ini_pick(path, L"file_name", kNames, NAME_COUNT);
    /* Translator settings */
    c->trans_service = ini_pick(path, L"trans_service", kTransServices, TR_SVC_COUNT);
    GetPrivateProfileStringW(L"sniplite", L"trans_src", L"auto", c->trans_src, COUNTOF(c->trans_src), path);
    GetPrivateProfileStringW(L"sniplite", L"trans_dst", L"vi", c->trans_dst, COUNTOF(c->trans_dst), path);
    GetPrivateProfileStringW(L"sniplite", L"trans_alt", L"en", c->trans_alt, COUNTOF(c->trans_alt), path);
    if (!c->trans_src[0]) lstrcpyW(c->trans_src, L"auto");
    if (!c->trans_dst[0]) lstrcpyW(c->trans_dst, L"vi");
    if (!c->trans_alt[0]) lstrcpyW(c->trans_alt, L"en");
    c->trans_double_ctrl = GetPrivateProfileIntW(L"sniplite", L"trans_double_ctrl", 1, path) != 0;
    c->trans_mouse_mode = GetPrivateProfileIntW(L"sniplite", L"trans_mouse_mode", 0, path) != 0;
    c->trans_instant = GetPrivateProfileIntW(L"sniplite", L"trans_instant", 1, path) != 0;
    c->trans_popup_pin = GetPrivateProfileIntW(L"sniplite", L"trans_popup_pin", 0, path) != 0;
    c->dict_in_translate = GetPrivateProfileIntW(L"sniplite", L"dict_in_translate", 1, path) != 0;
    /* Recorder settings */
    int fps = (int)GetPrivateProfileIntW(L"sniplite", L"rec_fps", 30, path);
    c->rec_fps = fps >= 50 ? 60 : 30;
    c->rec_sys_audio = GetPrivateProfileIntW(L"sniplite", L"rec_sys_audio", 1, path) != 0;
    c->rec_mic = GetPrivateProfileIntW(L"sniplite", L"rec_mic", 0, path) != 0;
    c->rec_auto_zoom = GetPrivateProfileIntW(L"sniplite", L"rec_auto_zoom", 1, path) != 0;
    c->rec_zoom_depth = CLAMPI((int)GetPrivateProfileIntW(L"sniplite", L"rec_zoom_depth", 20, path), 15, 30);
    c->rec_ripple = GetPrivateProfileIntW(L"sniplite", L"rec_ripple", 1, path) != 0;
    c->rec_keys = GetPrivateProfileIntW(L"sniplite", L"rec_keys", 1, path) != 0;
    c->rec_blur = GetPrivateProfileIntW(L"sniplite", L"rec_blur", 1, path) != 0;
    c->rec_bg = CLAMPI((int)GetPrivateProfileIntW(L"sniplite", L"rec_bg", 1, path), 0, 6);
    c->rec_aspect = CLAMPI((int)GetPrivateProfileIntW(L"sniplite", L"rec_aspect", 0, path), 0, 3);
    c->rec_padding = CLAMPI((int)GetPrivateProfileIntW(L"sniplite", L"rec_padding", 8, path), 0, 16);
    c->rec_corner = CLAMPI((int)GetPrivateProfileIntW(L"sniplite", L"rec_corner", 12, path), 0, 24);
    c->rec_shadow = GetPrivateProfileIntW(L"sniplite", L"rec_shadow", 1, path) != 0;

    char *text = ini_text(path);
    ini_utf8(text, "save_dir", c->save_dir, COUNTOF(c->save_dir));
    if (!c->save_dir[0]) /* as 1.4 called it */
        ini_utf8(text, "quick_dir", c->save_dir, COUNTOF(c->save_dir));
    ini_utf8(text, "block_apps", c->block_apps, COUNTOF(c->block_apps));
    ini_utf8(text, "last_dir", c->last_dir, COUNTOF(c->last_dir));
    ini_utf8(text, "dict_disabled", c->dict_disabled, COUNTOF(c->dict_disabled));
    ini_utf8(text, "dict_repo_url", c->dict_repo_url, COUNTOF(c->dict_repo_url));
    mem_free(text);
    return true;
}

bool config_save(const Config *c)
{
    WCHAR path[MAX_PATH];
    config_path(path, MAX_PATH);
    if (!path[0])
        return false;
    Str s = {0};
    str_add(&s, T(INI_1));
    str_add(&s, T(INI_2));
    str_add(&s, T(INI_3));
    str_add(&s, L"[sniplite]\r\n");
    for (int id = 1; id < HK_COUNT; id++) {
        WCHAR k[40];
        hotkey_format(c->mod[id], c->vk[id], k);
        str_addf(&s, L"%s=%s\r\n", kHkKeys[id], k);
    }
    str_addf(&s, L"block_fullscreen=%d\r\nblock_apps=%s\r\n", c->block_fullscreen ? 1 : 0, c->block_apps);
    str_addf(&s, L"capture=%s\r\ntray=%d\r\nauto_update=%d\r\npin_top=%d\r\npin_text=%d\r\n", c->gdi ? L"gdi" : L"dxgi",
             c->tray ? 1 : 0, c->auto_update ? 1 : 0, c->pin_top ? 1 : 0, c->pin_text ? 1 : 0);
    str_addf(&s, L"exit_ask=%d\r\ntheme=%s\r\ndetect=%s\r\nalso_save=%d\r\nfile_name=%s\r\nsave_dir=", c->exit_ask ? 1 : 0,
             kThemes[c->theme], kDetects[c->detect], c->also_save ? 1 : 0, kNames[c->name]);
    str_add(&s, c->save_dir); /* by itself: str_addf stops at 1024 characters */
    str_add(&s, L"\r\nlast_dir=");
    str_add(&s, c->last_dir);
    str_add(&s, L"\r\n");
    str_addf(&s,
             L"trans_service=%s\r\ntrans_src=%s\r\ntrans_dst=%s\r\ntrans_alt=%s\r\n"
             L"trans_double_ctrl=%d\r\ntrans_mouse_mode=%d\r\ntrans_instant=%d\r\ntrans_popup_pin=%d\r\n"
             L"dict_in_translate=%d\r\n",
             kTransServices[CLAMPI(c->trans_service, 0, TR_SVC_COUNT - 1)], c->trans_src, c->trans_dst, c->trans_alt,
             c->trans_double_ctrl ? 1 : 0, c->trans_mouse_mode ? 1 : 0, c->trans_instant ? 1 : 0,
             c->trans_popup_pin ? 1 : 0, c->dict_in_translate ? 1 : 0);
    str_add(&s, L"dict_disabled=");
    str_add(&s, c->dict_disabled);
    str_add(&s, L"\r\ndict_repo_url=");
    str_add(&s, c->dict_repo_url);
    str_add(&s, L"\r\n");
    str_addf(&s,
             L"rec_fps=%d\r\nrec_sys_audio=%d\r\nrec_mic=%d\r\nrec_auto_zoom=%d\r\nrec_zoom_depth=%d\r\n"
             L"rec_ripple=%d\r\nrec_keys=%d\r\nrec_blur=%d\r\nrec_bg=%d\r\nrec_aspect=%d\r\n"
             L"rec_padding=%d\r\nrec_corner=%d\r\nrec_shadow=%d\r\n",
             c->rec_fps, c->rec_sys_audio ? 1 : 0, c->rec_mic ? 1 : 0, c->rec_auto_zoom ? 1 : 0, c->rec_zoom_depth,
             c->rec_ripple ? 1 : 0, c->rec_keys ? 1 : 0, c->rec_blur ? 1 : 0, c->rec_bg, c->rec_aspect,
             c->rec_padding, c->rec_corner, c->rec_shadow ? 1 : 0);
    str_addf(&s, L"lang=%s\r\n", lang_choice() == LG_AUTO ? L"auto" : lang_code(lang_choice()));
    /* UTF-8 without BOM: Notepad shows the comments, and the ASCII keys/values
     * read back fine through GetPrivateProfileString. */
    int n = WideCharToMultiByte(CP_UTF8, 0, s.p, s.n, NULL, 0, NULL, NULL);
    char *b = n > 0 ? mem_alloc((size_t)n) : NULL;
    bool ok = false;
    if (b) {
        WideCharToMultiByte(CP_UTF8, 0, s.p, s.n, b, n, NULL, NULL);
        HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        DWORD w = 0;
        if (f != INVALID_HANDLE_VALUE) {
            ok = WriteFile(f, b, (DWORD)n, &w, NULL) && w == (DWORD)n;
            CloseHandle(f);
        }
        mem_free(b);
    }
    str_free(&s);
    return ok;
}

void config_set_pin_top(bool on)
{
    Config c;
    config_load(&c); /* what the file says, not what a command line changed for this run */
    c.pin_top = on;
    config_save(&c);
}

void config_set_exit_ask(bool on)
{
    Config c;
    config_load(&c);
    c.exit_ask = on;
    config_save(&c);
}

void config_set_last_dir(const WCHAR *dir)
{
    Config c;
    config_load(&c);
    lstrcpynW(c.last_dir, dir, COUNTOF(c.last_dir));
    config_save(&c);
}

void config_set_mouse_mode(bool on)
{
    Config c;
    config_load(&c);
    c.trans_mouse_mode = on;
    config_save(&c);
}

void config_set_rec(const Config *rec)
{
    Config c;
    config_load(&c);
    c.rec_fps = rec->rec_fps;
    c.rec_sys_audio = rec->rec_sys_audio;
    c.rec_mic = rec->rec_mic;
    c.rec_auto_zoom = rec->rec_auto_zoom;
    c.rec_zoom_depth = rec->rec_zoom_depth;
    c.rec_ripple = rec->rec_ripple;
    c.rec_keys = rec->rec_keys;
    c.rec_blur = rec->rec_blur;
    c.rec_bg = rec->rec_bg;
    c.rec_aspect = rec->rec_aspect;
    c.rec_padding = rec->rec_padding;
    c.rec_corner = rec->rec_corner;
    c.rec_shadow = rec->rec_shadow;
    config_save(&c);
}
