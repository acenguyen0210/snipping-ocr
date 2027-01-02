/* QTranslate-style instant translation module.
 *
 * Daemon side: lightweight hooks (Double-Ctrl, optional Mouse Mode floating icon),
 * safe selection grab (with clipboard backup/restore), and pipe dispatch to the
 * helper process (`sniplite.exe --translate`).
 *
 * Helper side: WinHTTP multi-provider translation (Google Translate with phonetic
 * transcription + dictionary meanings, MyMemory), Google TTS playback via winmm,
 * floating Popup window (Copy / Replace / Listen / Pin / Swap / Expand), and
 * QTranslate-style 2-pane main Translator window. */
#pragma once
#include "common.h"
#include "config.h"

#define WM_APP_TRANS_TRIGGER (WM_APP + 8) /* wParam = TR_MODE_* */
#define WM_APP_TRANS_MOUSE   (WM_APP + 9) /* wParam = 1 show / 0 hide, lParam = packed POINT */

enum {
    TR_MODE_POPUP = 0,
    TR_MODE_WINDOW = 1,
    TR_MODE_DICT = 2,
};

typedef struct {
    const WCHAR *code; /* API language code, e.g. L"vi", L"en", L"zh-CN" */
    int name_s;        /* S_TR_LANG_* in lang_text.h */
} TransLang;

int trans_lang_count(void);
const TransLang *trans_lang_at(int i);
int trans_lang_find(const WCHAR *code); /* index in 0..count-1, or -1 */

/* Daemon side (main.c) */
void trans_init(HINSTANCE inst, HWND daemon);
void trans_apply(const Config *cfg);
void trans_set_aside(bool aside);
void trans_shutdown(void);
void trans_trigger(int mode);
void trans_text(int mode, const WCHAR *text, POINT at, HWND target_wnd);
void trans_mouse_event(WPARAM wp, LPARAM lp);
void trans_dict_release(void);

/* Helper side (`sniplite.exe --translate` and `sniplite.exe --translate-cli`) */
int trans_helper(int argc, WCHAR **argv);
