/* Settings (sniplite.ini next to the exe) and hotkey text <-> key codes. */
#pragma once
#include "common.h"

/* HK_OCR and HK_OCRCOPY are taken from the system only while the text recognition module is there.
 * HK_TRANS_POPUP and HK_TRANS_WIN are for the QTranslate-style translator. */
enum {
    HK_CAPTURE = 1,
    HK_QUICK,
    HK_PIN,
    HK_TOGGLE,
    HK_OCR,
    HK_OCRCOPY,
    HK_TRANS_POPUP,
    HK_TRANS_WIN,
    HK_RECORD,
    HK_DICT,
    HK_COUNT
};
enum { THEME_AUTO, THEME_LIGHT, THEME_DARK }; /* the capture's bars: as Windows is set, or always one */
enum { NAME_COUNT = 7, NAME_CAP = 32 };       /* the file names to choose from; room for the longest, with its 0 */
enum { TR_SVC_GOOGLE = 0, TR_SVC_MYMEMORY, TR_SVC_DICT, TR_SVC_COUNT };

typedef struct {
    UINT mod[HK_COUNT], vk[HK_COUNT]; /* index HK_*; vk 0 = no hotkey */
    bool gdi;                         /* GDI capture instead of DXGI */
    bool tray;                        /* show the notification-area icon */
    bool pin_top;                     /* every pin stays above other windows */
    bool pin_text;                    /* a clipboard that holds text and no picture can be pinned too */
    bool auto_update;                 /* look for a newer release after start-up, then daily */
    bool exit_ask;                    /* ask before a capture with a selection is left (Esc, the close button) */
    bool also_save;                   /* a capture that is copied or pinned goes into a file as well */
    bool block_fullscreen;            /* no hotkeys while the window in front fills its screen */
    int theme;                        /* THEME_* */
    int detect;                       /* DETECT_* (ov_layout.inc) */
    int name;                         /* which of the NAME_COUNT file names (name_format) */
    WCHAR save_dir[MAX_PATH];         /* default save location; empty: the desktop */
    WCHAR last_dir[MAX_PATH];         /* the folder of the file last saved through the save dialog */
    WCHAR block_apps[256];            /* no hotkeys while a program of these is in front: file names, | between them */
    /* QTranslate-style translator settings */
    int trans_service;                /* TR_SVC_* */
    WCHAR trans_src[16];              /* "auto", "en", "vi", "zh-CN", ... */
    WCHAR trans_dst[16];              /* primary target language, default "vi" */
    WCHAR trans_alt[16];              /* secondary target when detected == dst, default "en" */
    bool trans_double_ctrl;           /* double-tap Ctrl to translate selection */
    bool trans_mouse_mode;            /* show floating translate icon after mouse selection */
    bool trans_instant;               /* auto-translate while typing in translator window */
    bool trans_popup_pin;             /* keep popup open until Esc / close button */
    /* Offline dictionary & plugin store settings */
    bool dict_in_translate;           /* auto-include offline dictionary lookup inside translate popup/window */
    WCHAR dict_disabled[256];         /* disabled dictionary plugin IDs separated by | */
    WCHAR dict_repo_url[256];         /* custom plugin registry.json URL; empty = default GitHub repo */
    /* Screen recorder settings */
    int rec_fps;                      /* 30 or 60 */
    bool rec_sys_audio;               /* WASAPI loopback system audio */
    bool rec_mic;                     /* WASAPI default microphone */
    bool rec_auto_zoom;               /* cluster clicks into auto-zoom clips */
    int rec_zoom_depth;               /* 15..30 (1.5x .. 3.0x) */
    bool rec_ripple;                  /* expanding ring on click */
    bool rec_keys;                    /* shortcut keystroke captions */
    bool rec_blur;                    /* directional motion blur while camera pans */
    int rec_bg;                       /* 0 raw, 1..6 mockup backgrounds */
    int rec_aspect;                   /* 0 native, 1 16:9, 2 9:16, 3 1:1 */
    int rec_padding;                  /* 0..16 (%) */
    int rec_corner;                   /* 0..24 (px) */
    bool rec_shadow;                  /* soft drop shadow behind recording */
} Config;

void config_defaults(Config *c);
bool config_load(Config *c);                 /* defaults + sniplite.ini if present */
bool config_save(const Config *c);
void config_set_pin_top(bool on);            /* that one setting, changed from a pin's menu: into the file */
void config_set_exit_ask(bool on);           /* and that one, from the question itself */
void config_set_last_dir(const WCHAR *dir);  /* and the save dialog's folder, after it closed */
void config_set_mouse_mode(bool on);         /* toggled from the tray menu */
void config_set_rec(const Config *rec);      /* save recorder/editor style fields back to sniplite.ini */
void config_path(WCHAR *out, int cap);
/* The name of a file made at that time, without its ending. out: NAME_CAP characters; returns its length. */
int name_format(int name, const SYSTEMTIME *t, WCHAR *out);

bool hotkey_parse(const WCHAR *s, UINT *mod, UINT *vk); /* "Ctrl+Alt+A", "F1", "none" */
void hotkey_format(UINT mod, UINT vk, WCHAR *out);      /* out: >= 40 chars; "none" if vk == 0 */
