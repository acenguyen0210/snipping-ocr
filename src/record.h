/* Captist-style screen recorder and post-capture auto-zoom editor. */
#pragma once
#include "common.h"
#include "config.h"

#define WM_APP_REC_THEN (WM_APP + 10) /* overlay picked a region for recording */

#define REC_MAGIC 0x43455253u /* 'SREC' */
#define REC_META_VER 1

typedef struct {
    uint32_t t_ms;
    float nx, ny;    /* normalized 0..1 inside recorded rectangle */
    uint8_t visible; /* cursor inside/near recorded rectangle */
    uint8_t shape;   /* 0 arrow, 1 ibeam, 2 hand, 3 cross */
    uint8_t pad[2];
} RecCursorSample;

typedef struct {
    uint32_t t_ms;
    float nx, ny;
    uint8_t button; /* 1 left, 2 right, 3 middle */
    uint8_t pad[3];
} RecClickEvent;

typedef struct {
    uint32_t t_ms;
    WCHAR label[32];
} RecKeyEvent;

typedef struct {
    uint32_t magic;
    uint32_t version;
    int32_t rec_x, rec_y;
    int32_t rec_w, rec_h;
    int32_t fps;
    uint32_t duration_ms;
    uint8_t has_audio;
    uint8_t pad[3];
    uint32_t n_cur;
    uint32_t n_click;
    uint32_t n_key;
} RecMetaHeader;

typedef struct {
    uint32_t start_ms;
    uint32_t end_ms;
    float tx, ty;   /* focus center in normalized 0..1 source coords */
    float depth;    /* 1.5f .. 3.0f */
    bool auto_gen;
} RecZoomClip;

typedef struct {
    int bg;         /* 0 raw, 1..6 Captist mockup gradients/solids */
    int aspect;     /* 0 native, 1 16:9, 2 9:16, 3 1:1 */
    int padding;    /* 0..16 (%) */
    int corner;     /* 0..24 (px at 1080p scale) */
    bool shadow;
    bool auto_zoom;
    float zoom_depth; /* 1.5f .. 3.0f */
    bool ripple;
    bool keys;
    bool blur;
} RecStyle;

typedef struct {
    WCHAR dir[MAX_PATH];
    WCHAR raw_mp4[MAX_PATH];
    WCHAR meta_bin[MAX_PATH];
    RecMetaHeader hdr;
    RecCursorSample *cur;
    RecClickEvent *clicks;
    RecKeyEvent *keys;
    RecZoomClip *zooms;
    int n_zooms, cap_zooms;
    uint32_t trim_in_ms, trim_out_ms;
    RecStyle style;
} RecSession;

/* Overlay integration (called by ov_paint.S / ov_show.S) */
extern uint8_t rec_picking;
void record_follow(void);
void record_begin_from_overlay(void);

/* Daemon side (main.c) */
void record_init(HINSTANCE inst, HWND daemon);
void record_apply(const Config *cfg);
bool record_is_active(void);
void record_open_launcher(void);
void record_toggle_or_launch(void);
void record_begin_pick(void);
bool record_begin_rect(RECT rc, int fps, bool sys_audio, bool mic, bool auto_zoom, bool keys);
bool record_stop(void);
void record_shutdown(void);

/* Helper entry (`--record-launcher`, `--record`, `--record-editor`) */
int record_helper(int argc, WCHAR **argv);

/* Captist auto-zoom & editor (`src/rec_edit.c`) */
int rec_editor_run(HINSTANCE inst, const WCHAR *session_dir);

/* Shared Media Foundation loader (`src/record.c` -> `src/rec_edit.c`) */
typedef struct IMFAttributes IMFAttributes;
typedef struct IMFMediaType IMFMediaType;
typedef struct IMFMediaBuffer IMFMediaBuffer;
typedef struct IMFSample IMFSample;
typedef struct IMFSinkWriter IMFSinkWriter;
typedef struct IMFSourceReader IMFSourceReader;
typedef struct IMFByteStream IMFByteStream;

typedef struct {
    bool ok;
    HMODULE ole32, mfplat, mfrw, winmm;
    HRESULT(WINAPI *CoInitializeEx)(void *, DWORD);
    void(WINAPI *CoUninitialize)(void);
    HRESULT(WINAPI *CoCreateInstance)(const IID *, void *, DWORD, const IID *, void **);
    void(WINAPI *CoTaskMemFree)(void *);
    HRESULT(WINAPI *MFStartup)(ULONG, DWORD);
    HRESULT(WINAPI *MFShutdown)(void);
    HRESULT(WINAPI *MFCreateMediaType)(IMFMediaType **);
    HRESULT(WINAPI *MFCreateMemoryBuffer)(DWORD, IMFMediaBuffer **);
    HRESULT(WINAPI *MFCreateSample)(IMFSample **);
    HRESULT(WINAPI *MFCreateAttributes)(IMFAttributes **, UINT32);
    HRESULT(WINAPI *MFCreateSinkWriterFromURL)(LPCWSTR, IMFByteStream *, IMFAttributes *, IMFSinkWriter **);
    HRESULT(WINAPI *MFCreateSourceReaderFromURL)(LPCWSTR, IMFAttributes *, IMFSourceReader **);
    UINT(WINAPI *timeBeginPeriod)(UINT);
    UINT(WINAPI *timeEndPeriod)(UINT);
} RecApi;

bool rec_api_init(RecApi *a);
void rec_api_free(RecApi *a);
void rec_cleanup_dir(const WCHAR *dir);
