/* Post-capture video engine: auto-zoom click clustering, critically-damped
 * spring camera, mockup background & rounded-shadow compositor, motion blur, click
 * ripples, crisp vector cursor, keystroke captions, interactive editor & MP4 export. */
#pragma GCC optimize("O2")
#include "record.h"
#include "draw.h"
#include "image.h"
#include "lang.h"
#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <emmintrin.h>
#include <math.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <windowsx.h>

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

static inline float rec_sqrtf(float x) { return x <= 0.0f ? 0.0f : _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
static inline float rec_fabsf(float x) { return x < 0.0f ? -x : x; }
static inline float rec_clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ---- Camera simulation -------------------------------------------------------------- */

typedef struct {
    float cx, cy;
    float zoom;
    float vx, vy;
    float cur_x, cur_y;
    uint8_t cur_vis;
    uint8_t cur_shape;
} CamSample;

typedef struct {
    int bg, aspect, padding, corner, dst_w, dst_h;
    bool shadow;
    RECT card;
    uint32_t *px;
} BgCache;

/* ---- Editor state ------------------------------------------------------------------ */

#define ED_CLASS    L"sniplite.rec.editor"
#define ED_PREV_CLS L"sniplite.rec.preview"
#define ED_TL_CLS   L"sniplite.rec.timeline"
#define WM_APP_EXP_PROG (WM_APP + 50)
#define WM_APP_EXP_DONE (WM_APP + 51)

enum {
    ID_ED_PREV = 2001,
    ID_ED_TL,
    ID_ED_PLAY,
    ID_ED_SPEED,
    ID_ED_RAW,
    ID_ED_AUTOZOOM,
    ID_ED_DEPTH,
    ID_ED_BLUR,
    ID_ED_RIPPLE,
    ID_ED_KEYS,
    ID_ED_REBUILD,
    ID_ED_BG0 = 2020, /* .. ID_ED_BG0 + 6 */
    ID_ED_ASPECT = 2030,
    ID_ED_PAD,
    ID_ED_CORNER,
    ID_ED_SHADOW,
    ID_ED_ADDZOOM,
    ID_ED_DELZOOM,
    ID_ED_TRIM_IN,
    ID_ED_TRIM_OUT,
    ID_ED_TRIM_RST,
    ID_ED_QUALITY,
    ID_ED_EXPORT,
    ID_ED_SAVERAW,
    ID_ED_OPEN_DIR,
    ID_ED_OPEN_VID,
    ID_ED_PROG
};

static struct {
    HINSTANCE inst;
    RecApi api;
    RecSession sess;
    CamSample *cam;
    int n_cam;

    HWND hwnd, prev_wnd, tl_wnd;
    HWND btn_play, btn_speed, btn_raw;
    HWND chk_zoom, cb_depth, chk_blur, chk_ripple, chk_keys, btn_rebuild;
    HWND btn_bg[7], cb_aspect, cb_pad, cb_corner, chk_shadow;
    HWND btn_addz, btn_delz, btn_tin, btn_tout, btn_trst;
    HWND cb_qual, btn_export, btn_saveraw, btn_opendir, btn_openvid, prog;
    HWND lbl_time, lbl_status;
    float s;
    HFONT f_ui, f_bold, f_mono;
    HBRUSH br_bg, br_panel;

    /* Preview decoder */
    IMFSourceReader *sr;
    int src_w, src_h, src_stride;
    uint32_t *src_px;
    uint32_t src_ts_ms;
    bool src_valid;

    Img prev_img;
    BgCache prev_bg;

    bool playing;
    bool raw_cmp;
    int speed_idx; /* 0: 1x, 1: 1.5x, 2: 2x */
    uint32_t play_ms;
    DWORD last_tick;

    /* Timeline interaction */
    int sel_zoom;
    int tl_drag; /* 0 none, 1 scrub, 2 move zoom, 3 resize left, 4 resize right */
    int tl_drag_idx;
    uint32_t tl_drag_off;
    uint32_t tl_orig_s, tl_orig_e;

    /* Export worker */
    volatile LONG exporting;
    volatile LONG exp_cancel;
    bool exported;
    WCHAR out_mp4[MAX_PATH * 2];
    HANDLE exp_thread;
} E;

static int epx(float v) { return (int)lroundf(v * E.s); }

/* ---- Session loading & Auto-Zoom generation ---------------------------------------- */

static void sort_clicks(RecClickEvent *a, uint32_t n)
{
    for (uint32_t i = 1; i < n; i++) {
        RecClickEvent key = a[i];
        int j = (int)i - 1;
        while (j >= 0 && a[j].t_ms > key.t_ms) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

static void sort_zooms(RecZoomClip *a, int n)
{
    for (int i = 1; i < n; i++) {
        RecZoomClip key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j].start_ms > key.start_ms) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

static bool add_zoom_clip(RecSession *s, uint32_t start_ms, uint32_t end_ms, float tx, float ty, float depth, bool auto_gen)
{
    if (end_ms <= start_ms)
        return false;
    if (s->n_zooms >= s->cap_zooms) {
        int nc = s->cap_zooms ? s->cap_zooms * 2 : 32;
        RecZoomClip *p = mem_grow(s->zooms, (size_t)nc * sizeof *p);
        if (!p)
            return false;
        s->zooms = p;
        s->cap_zooms = nc;
    }
    RecZoomClip *z = &s->zooms[s->n_zooms++];
    z->start_ms = start_ms;
    z->end_ms = end_ms;
    z->tx = rec_clampf(tx, 0.0f, 1.0f);
    z->ty = rec_clampf(ty, 0.0f, 1.0f);
    z->depth = rec_clampf(depth, 1.25f, 3.0f);
    z->auto_gen = auto_gen;
    return true;
}

static void rec_build_auto_zooms(RecSession *s)
{
    s->n_zooms = 0;
    if (!s->hdr.n_click || !s->clicks)
        return;
    sort_clicks(s->clicks, s->hdr.n_click);

    uint32_t dur = s->hdr.duration_ms;
    float depth = s->style.zoom_depth;

    RecZoomClip cur = {0};
    bool has = false;
    uint32_t last_click_t = 0;

    for (uint32_t i = 0; i < s->hdr.n_click; i++) {
        RecClickEvent c = s->clicks[i];
        if (c.t_ms > dur)
            continue;
        uint32_t cs = c.t_ms > 300 ? c.t_ms - 300 : 0;
        uint32_t ce = c.t_ms + 1450;
        if (ce > dur) ce = dur;
        if (!has) {
            cur.start_ms = cs;
            cur.end_ms = ce;
            cur.tx = c.nx;
            cur.ty = c.ny;
            cur.depth = depth;
            cur.auto_gen = true;
            has = true;
            last_click_t = c.t_ms;
            continue;
        }
        uint32_t dt = c.t_ms - last_click_t;
        float dx = c.nx - cur.tx, dy = c.ny - cur.ty;
        float dist = rec_sqrtf(dx * dx + dy * dy);

        if (dt <= 2100 && dist < 0.28f) {
            /* Same cluster: extend & smoothly follow click target */
            if (ce > cur.end_ms) cur.end_ms = ce;
            cur.tx = cur.tx * 0.55f + c.nx * 0.45f;
            cur.ty = cur.ty * 0.55f + c.ny * 0.45f;
            last_click_t = c.t_ms;
        } else if (dt <= 2100) {
            /* Back-to-back hand-off: cut cleanly into next zoom without zooming out */
            uint32_t split = c.t_ms > 180 ? c.t_ms - 180 : c.t_ms;
            if (split < cur.start_ms + 350)
                split = MINI(dur, cur.start_ms + 350);
            cur.end_ms = split;
            add_zoom_clip(s, cur.start_ms, cur.end_ms, cur.tx, cur.ty, cur.depth, true);
            cur.start_ms = split;
            cur.end_ms = MAXI(ce, split + 600);
            if (cur.end_ms > dur) cur.end_ms = dur;
            cur.tx = c.nx;
            cur.ty = c.ny;
            cur.depth = depth;
            last_click_t = c.t_ms;
        } else {
            if (cur.end_ms < cur.start_ms + 600)
                cur.end_ms = MINI(dur, cur.start_ms + 600);
            add_zoom_clip(s, cur.start_ms, cur.end_ms, cur.tx, cur.ty, cur.depth, true);
            cur.start_ms = cs;
            cur.end_ms = ce;
            cur.tx = c.nx;
            cur.ty = c.ny;
            cur.depth = depth;
            last_click_t = c.t_ms;
        }
    }
    if (has) {
        if (cur.end_ms < cur.start_ms + 600)
            cur.end_ms = MINI(dur, cur.start_ms + 600);
        add_zoom_clip(s, cur.start_ms, cur.end_ms, cur.tx, cur.ty, cur.depth, true);
    }
    sort_zooms(s->zooms, s->n_zooms);
}

static void rec_simulate_camera(void)
{
    uint32_t dur = E.sess.hdr.duration_ms;
    int n = (int)(dur / 10) + 2;
    CamSample *cam = mem_alloc((size_t)n * sizeof *cam);
    if (!cam)
        return;
    mem_free(E.cam);
    E.cam = cam;
    E.n_cam = n;

    sort_zooms(E.sess.zooms, E.sess.n_zooms);

    /* Step 1: sample & smooth cursor trajectory */
    uint32_t ci = 0;
    uint32_t ncur = E.sess.hdr.n_cur;
    const RecCursorSample *cs = E.sess.cur;
    float sx = 0.5f, sy = 0.5f;
    bool s_init = false;
    for (int i = 0; i < n; i++) {
        uint32_t t = (uint32_t)i * 10;
        while (ci + 1 < ncur && cs[ci + 1].t_ms <= t)
            ci++;
        float rx = 0.5f, ry = 0.5f;
        uint8_t vis = 0, shp = 0;
        if (ncur > 0) {
            if (ci + 1 < ncur && cs[ci + 1].t_ms > cs[ci].t_ms && t >= cs[ci].t_ms) {
                float u = (float)(t - cs[ci].t_ms) / (float)(cs[ci + 1].t_ms - cs[ci].t_ms);
                u = rec_clampf(u, 0.0f, 1.0f);
                rx = cs[ci].nx + (cs[ci + 1].nx - cs[ci].nx) * u;
                ry = cs[ci].ny + (cs[ci + 1].ny - cs[ci].ny) * u;
            } else {
                rx = cs[ci].nx;
                ry = cs[ci].ny;
            }
            vis = cs[ci].visible;
            shp = cs[ci].shape;
        }
        if (!s_init && vis) {
            sx = rx;
            sy = ry;
            s_init = true;
        } else if (vis) {
            sx += (rx - sx) * 0.28f;
            sy += (ry - sy) * 0.28f;
        }
        cam[i].cur_x = sx;
        cam[i].cur_y = sy;
        cam[i].cur_vis = vis;
        cam[i].cur_shape = shp;
    }

    /* Step 2: critically damped spring camera */
    float zoom = 1.0f, vz = 0.0f;
    float cx = 0.5f, cy = 0.5f, vx = 0.0f, vy = 0.0f;
    const float dt = 0.01f;
    int zi = 0;

    for (int i = 0; i < n; i++) {
        uint32_t t = (uint32_t)i * 10;
        while (zi < E.sess.n_zooms && E.sess.zooms[zi].end_ms <= t)
            zi++;
        const RecZoomClip *zclip = NULL;
        if (E.sess.style.auto_zoom && zi < E.sess.n_zooms && E.sess.zooms[zi].start_ms <= t && t < E.sess.zooms[zi].end_ms)
            zclip = &E.sess.zooms[zi];

        float tz = zclip ? zclip->depth : 1.0f;
        float tx = 0.5f, ty = 0.5f;
        if (zclip && tz > 1.01f) {
            tx = zclip->tx;
            ty = zclip->ty;
            /* Cursor follow inside zoomed viewport with comfortable margin */
            if (cam[i].cur_vis) {
                float half = 0.5f / tz;
                float dx = cam[i].cur_x - tx, dy = cam[i].cur_y - ty;
                if (rec_fabsf(dx) > half * 0.45f)
                    tx += (dx - (dx > 0 ? half * 0.45f : -half * 0.45f)) * 0.7f;
                if (rec_fabsf(dy) > half * 0.45f)
                    ty += (dy - (dy > 0 ? half * 0.45f : -half * 0.45f)) * 0.7f;
            }
            float min_c = 0.5f / tz, max_c = 1.0f - min_c;
            tx = rec_clampf(tx, min_c, max_c);
            ty = rec_clampf(ty, min_c, max_c);
        }

        float az = 115.0f * (tz - zoom) - 21.4f * vz;
        vz += az * dt;
        zoom += vz * dt;
        if (zoom < 1.0f) { zoom = 1.0f; vz = 0.0f; }

        float ax = 140.0f * (tx - cx) - 23.6f * vx;
        float ay = 140.0f * (ty - cy) - 23.6f * vy;
        vx += ax * dt;
        vy += ay * dt;
        cx += vx * dt;
        cy += vy * dt;

        float min_c = 0.5f / zoom, max_c = 1.0f - min_c;
        cx = rec_clampf(cx, min_c, max_c);
        cy = rec_clampf(cy, min_c, max_c);

        cam[i].cx = cx;
        cam[i].cy = cy;
        cam[i].zoom = zoom;
        cam[i].vx = vx;
        cam[i].vy = vy;
    }
}

static CamSample cam_at(uint32_t t_ms)
{
    if (!E.cam || E.n_cam <= 0) {
        CamSample d = {0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0, 0};
        return d;
    }
    int idx = (int)(t_ms / 10);
    if (idx < 0) idx = 0;
    if (idx >= E.n_cam - 1) return E.cam[E.n_cam - 1];
    float u = (float)(t_ms % 10) * 0.1f;
    CamSample a = E.cam[idx], b = E.cam[idx + 1];
    a.cx += (b.cx - a.cx) * u;
    a.cy += (b.cy - a.cy) * u;
    a.zoom += (b.zoom - a.zoom) * u;
    a.vx += (b.vx - a.vx) * u;
    a.vy += (b.vy - a.vy) * u;
    a.cur_x += (b.cur_x - a.cur_x) * u;
    a.cur_y += (b.cur_y - a.cur_y) * u;
    return a;
}

/* ---- Mockup Background + Shadow Cache & Frame Compositor ------------------- */

static const struct {
    uint32_t c0, c1; /* 0xRRGGBB */
} kBgPresets[7] = {
    {0x000000, 0x000000}, /* 0: Raw */
    {0x0B4F6C, 0x1CA7EC}, /* 1: Ocean */
    {0xFF5E62, 0x7B2CBF}, /* 2: Sunset */
    {0x0F172A, 0x312E81}, /* 3: Midnight */
    {0xEAE0D5, 0xC6AC8F}, /* 4: Sand */
    {0x059669, 0x6EE7B7}, /* 5: Mint */
    {0x18181B, 0x27272A}, /* 6: Dark Slate */
};

static inline uint32_t lerp_rgb(uint32_t c0, uint32_t c1, int t256)
{
    int r0 = (c0 >> 16) & 255, g0 = (c0 >> 8) & 255, b0 = c0 & 255;
    int r1 = (c1 >> 16) & 255, g1 = (c1 >> 8) & 255, b1 = c1 & 255;
    int r = r0 + (((r1 - r0) * t256) >> 8);
    int g = g0 + (((g1 - g0) * t256) >> 8);
    int b = b0 + (((b1 - b0) * t256) >> 8);
    return (uint32_t)((r << 16) | (g << 8) | b);
}

static inline uint32_t blend_px(uint32_t bg, uint32_t fg, int alpha)
{
    int inv = 255 - alpha;
    int r = (((fg >> 16) & 255) * alpha + ((bg >> 16) & 255) * inv) >> 8;
    int g = (((fg >> 8) & 255) * alpha + ((bg >> 8) & 255) * inv) >> 8;
    int b = ((fg & 255) * alpha + (bg & 255) * inv) >> 8;
    return (uint32_t)((r << 16) | (g << 8) | b);
}

static RECT compute_card_rect(int dst_w, int dst_h, int src_w, int src_h, const RecStyle *st)
{
    if (st->bg == 0 && st->padding == 0 && st->aspect == 0)
        return (RECT){0, 0, dst_w, dst_h};
    int pad = MINI(dst_w, dst_h) * st->padding / 100;
    int aw = MAXI(16, dst_w - 2 * pad);
    int ah = MAXI(16, dst_h - 2 * pad);
    int cw = aw, ch = ah;
    if ((int64_t)aw * src_h > (int64_t)ah * src_w) {
        ch = ah;
        cw = (int)((int64_t)ah * src_w / MAXI(1, src_h));
    } else {
        cw = aw;
        ch = (int)((int64_t)aw * src_h / MAXI(1, src_w));
    }
    cw = MAXI(16, cw & ~1);
    ch = MAXI(16, ch & ~1);
    int cx = (dst_w - cw) / 2;
    int cy = (dst_h - ch) / 2;
    return (RECT){cx, cy, cx + cw, cy + ch};
}

static void compute_canvas_size(int max_w, int max_h, int src_w, int src_h, const RecStyle *st, bool align16, int *ow, int *oh)
{
    int tw = src_w, th = src_h;
    if (st->aspect == 1) { tw = 16; th = 9; }
    else if (st->aspect == 2) { tw = 9; th = 16; }
    else if (st->aspect == 3) { tw = 1; th = 1; }
    int w = max_w, h = max_h;
    if ((int64_t)max_w * th > (int64_t)max_h * tw) {
        h = max_h;
        w = (int)((int64_t)max_h * tw / MAXI(1, th));
    } else {
        w = max_w;
        h = (int)((int64_t)max_w * th / MAXI(1, tw));
    }
    w = align16 ? ((w + 8) & ~15) : (w & ~1);
    h = h & ~1;
    *ow = MAXI(64, w);
    *oh = MAXI(64, h);
}

static void bg_cache_ensure(BgCache *bc, int dst_w, int dst_h, int src_w, int src_h, const RecStyle *st)
{
    if (bc->px && bc->dst_w == dst_w && bc->dst_h == dst_h && bc->bg == st->bg &&
        bc->aspect == st->aspect && bc->padding == st->padding && bc->corner == st->corner && bc->shadow == st->shadow)
        return;
    mem_free(bc->px);
    bc->px = mem_alloc((size_t)dst_w * dst_h * 4);
    if (!bc->px)
        return;
    bc->dst_w = dst_w;
    bc->dst_h = dst_h;
    bc->bg = st->bg;
    bc->aspect = st->aspect;
    bc->padding = st->padding;
    bc->corner = st->corner;
    bc->shadow = st->shadow;
    bc->card = compute_card_rect(dst_w, dst_h, src_w, src_h, st);

    uint32_t c0 = kBgPresets[CLAMPI(st->bg, 0, 6)].c0;
    uint32_t c1 = kBgPresets[CLAMPI(st->bg, 0, 6)].c1;
    int denom = MAXI(1, dst_w + dst_h);

    for (int y = 0; y < dst_h; y++) {
        uint32_t *row = bc->px + (size_t)y * dst_w;
        if (st->bg == 0) {
            memset(row, 0, (size_t)dst_w * 4);
        } else {
            for (int x = 0; x < dst_w; x++) {
                int t = (x + y) * 256 / denom;
                row[x] = lerp_rgb(c0, c1, CLAMPI(t, 0, 255));
            }
        }
    }

    if (st->shadow && st->bg > 0 && st->padding > 0) {
        int cw = bc->card.right - bc->card.left;
        int ch = bc->card.bottom - bc->card.top;
        int rad = MINI(st->corner * MINI(cw, ch) / 720, MINI(cw, ch) / 4);
        int sr = MAXI(8, MINI(cw, ch) / 28);
        int sh_oy = MAXI(2, sr / 3);
        int x0 = MAXI(0, bc->card.left - sr), x1 = MINI(dst_w, bc->card.right + sr);
        int y0 = MAXI(0, bc->card.top + sh_oy - sr), y1 = MINI(dst_h, bc->card.bottom + sh_oy + sr);
        float hcw = (float)cw * 0.5f - (float)rad;
        float hch = (float)ch * 0.5f - (float)rad;
        float scx = (float)(bc->card.left + bc->card.right) * 0.5f;
        float scy = (float)(bc->card.top + bc->card.bottom) * 0.5f + (float)sh_oy;
        float inv_sr = 1.0f / (float)sr;

        for (int y = y0; y < y1; y++) {
            uint32_t *row = bc->px + (size_t)y * dst_w;
            float dy = rec_fabsf((float)y + 0.5f - scy) - hch;
            if (dy < 0.0f) dy = 0.0f;
            for (int x = x0; x < x1; x++) {
                float dx = rec_fabsf((float)x + 0.5f - scx) - hcw;
                if (dx < 0.0f) dx = 0.0f;
                float d = rec_sqrtf(dx * dx + dy * dy) - (float)rad;
                if (d > 0.0f && d < (float)sr) {
                    float u = 1.0f - d * inv_sr;
                    int a = (int)(110.0f * u * u);
                    if (a > 0)
                        row[x] = blend_px(row[x], 0x000000, a);
                } else if (d <= 0.0f) {
                    row[x] = blend_px(row[x], 0x000000, 110);
                }
            }
        }
    }
}

static const GUID kMFDisableThrottling = {0x08b845d8, 0x2b74, 0x4afe, {0x9d, 0x53, 0xbe, 0x16, 0xd2, 0xd5, 0xae, 0x4f}};
static const GUID kEncQualityVsSpeed = {0x98332df8, 0x03cd, 0x476b, {0x89, 0xfa, 0x3f, 0x9e, 0x44, 0x2d, 0xec, 0x9f}};
static const GUID kEncNumWorkerThreads = {0xb0c8bf60, 0x16f7, 0x4951, {0xa3, 0x0b, 0x1d, 0xb1, 0x60, 0x92, 0x93, 0xd6}};

/* ---- Lightweight Win32 Row-Stripe Worker Pool --------------------------------------- */

#define REC_MAX_WORKERS 8

typedef void (*RecWorkFn)(void *ctx, int y0, int y1);

typedef struct {
    int n;
    HANDLE th[REC_MAX_WORKERS - 1];
    HANDLE go_ev[REC_MAX_WORKERS - 1];
    HANDLE done_ev;
    volatile LONG pending;
    volatile LONG quit;
    RecWorkFn fn;
    void *ctx;
    int y_total;
} RecPool;

typedef struct {
    RecPool *pool;
    int tid;
} RecWorkerArg;

static DWORD WINAPI rec_pool_worker(void *arg)
{
    RecWorkerArg *wa = arg;
    RecPool *p = wa->pool;
    int tid = wa->tid;
    mem_free(wa);
    for (;;) {
        WaitForSingleObject(p->go_ev[tid - 1], INFINITE);
        if (p->quit)
            return 0;
        int y0 = (int)((int64_t)tid * p->y_total / p->n);
        int y1 = (int)((int64_t)(tid + 1) * p->y_total / p->n);
        if (y1 > y0)
            p->fn(p->ctx, y0, y1);
        if (InterlockedDecrement(&p->pending) == 0)
            SetEvent(p->done_ev);
    }
}

static void rec_pool_init(RecPool *p)
{
    memset(p, 0, sizeof *p);
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    int n = CLAMPI((int)si.dwNumberOfProcessors, 1, REC_MAX_WORKERS);
    p->n = 1;
    if (n <= 1)
        return;
    p->done_ev = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!p->done_ev)
        return;
    for (int i = 0; i < n - 1; i++) {
        p->go_ev[i] = CreateEventW(NULL, FALSE, FALSE, NULL);
        RecWorkerArg *wa = mem_alloc(sizeof *wa);
        if (!p->go_ev[i] || !wa) {
            mem_free(wa);
            break;
        }
        wa->pool = p;
        wa->tid = i + 1;
        p->th[i] = CreateThread(NULL, 0, rec_pool_worker, wa, 0, NULL);
        if (!p->th[i]) {
            mem_free(wa);
            CloseHandle(p->go_ev[i]);
            p->go_ev[i] = NULL;
            break;
        }
        p->n = i + 2;
    }
}

static void rec_pool_run(RecPool *p, RecWorkFn fn, void *ctx, int y_total)
{
    if (y_total <= 0)
        return;
    if (!p || p->n <= 1 || y_total < 32) {
        fn(ctx, 0, y_total);
        return;
    }
    p->fn = fn;
    p->ctx = ctx;
    p->y_total = y_total;
    InterlockedExchange(&p->pending, p->n - 1);
    for (int i = 0; i < p->n - 1; i++)
        SetEvent(p->go_ev[i]);
    int y1 = (int)((int64_t)y_total / p->n);
    if (y1 > 0)
        fn(ctx, 0, y1);
    WaitForSingleObject(p->done_ev, INFINITE);
}

static void rec_pool_free(RecPool *p)
{
    if (!p)
        return;
    if (p->n > 1) {
        InterlockedExchange(&p->quit, 1);
        for (int i = 0; i < p->n - 1; i++)
            if (p->go_ev[i])
                SetEvent(p->go_ev[i]);
        WaitForMultipleObjects((DWORD)(p->n - 1), p->th, TRUE, 3000);
        for (int i = 0; i < p->n - 1; i++) {
            if (p->th[i]) CloseHandle(p->th[i]);
            if (p->go_ev[i]) CloseHandle(p->go_ev[i]);
        }
    }
    if (p->done_ev)
        CloseHandle(p->done_ev);
    memset(p, 0, sizeof *p);
}

/* ---- SSE2 Resampling, 2x2 Box Mipmap & Frame Compositor ----------------------------- */

static inline __m128i sample_bilinear_vec(const uint32_t *r0, const uint32_t *r1, int sw, int fx16,
                                          __m128i v_wy, __m128i v_iwy, __m128i zero, __m128i v128)
{
    int x = fx16 >> 16;
    if (x < 0) x = 0; else if (x >= sw - 1) x = sw - 2;
    int wx = (fx16 >> 8) & 255;

    __m128i p0 = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(r0 + x)), zero);
    __m128i p1 = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(r1 + x)), zero);
    __m128i v = _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(p0, v_iwy), _mm_mullo_epi16(p1, v_wy)), v128), 8);

    __m128i v_wx = _mm_set1_epi16((short)wx);
    __m128i v_iwx = _mm_set1_epi16((short)(256 - wx));
    __m128i v_hi = _mm_srli_si128(v, 8);
    __m128i h = _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(v, v_iwx), _mm_mullo_epi16(v_hi, v_wx)), v128), 8);
    return _mm_packus_epi16(h, zero);
}

static inline __m128i sample_bilinear_xy(const uint32_t *src, int sw, int sh, int fx16, int fy16,
                                         __m128i zero, __m128i v128)
{
    int y = fy16 >> 16;
    if (y < 0) y = 0; else if (y >= sh - 1) y = sh - 2;
    int wy = (fy16 >> 8) & 255;
    const uint32_t *r0 = src + (size_t)y * sw;
    return sample_bilinear_vec(r0, r0 + sw, sw, fx16, _mm_set1_epi16((short)wy),
                               _mm_set1_epi16((short)(256 - wy)), zero, v128);
}

typedef struct {
    IMFSample *smp;
    uint32_t *full_px;
    uint32_t *half_px;
    int src_w, src_h, stride;
    uint32_t gen;
    uint32_t full_gen, half_gen;
    int full_x0, full_y0, full_x1, full_y1;
} SrcFrameCache;

static bool copy_mf_nv12_roi(IMFSample *smp, uint32_t *dst, int w, int h, int stride,
                             int x0, int y0, int x1, int y1, RecPool *pool);
static bool copy_mf_nv12_half(IMFSample *smp, uint32_t *dst, int w, int h, int stride, RecPool *pool);

static void draw_vector_cursor(const Surf *s, float mx, float my, float sc, uint8_t shape)
{
    if (shape == 1) {
        /* Crisp I-beam cursor */
        float h = 10.0f * sc, w = 4.0f * sc, lw = fmaxf(1.5f, 1.8f * sc);
        d_line(s, mx, my - h, mx, my + h, lw + 1.5f * sc, 0x111111, 220);
        d_line(s, mx - w, my - h, mx + w, my - h, lw + 1.5f * sc, 0x111111, 220);
        d_line(s, mx - w, my + h, mx + w, my + h, lw + 1.5f * sc, 0x111111, 220);
        d_line(s, mx, my - h, mx, my + h, lw, 0xFFFFFF, 255);
        d_line(s, mx - w, my - h, mx + w, my - h, lw, 0xFFFFFF, 255);
        d_line(s, mx - w, my + h, mx + w, my + h, lw, 0xFFFFFF, 255);
        return;
    }
    /* Crisp vector arrow cursor built from two convex parts (triangle head + quad stem) */
    float sz = 20.0f * sc;
    float sh_head[6] = {mx + 1.5f * sc, my + 2.0f * sc, mx + 1.5f * sc, my + sz * 0.94f, mx + sz * 0.72f, my + sz * 0.68f};
    float sh_stem[8] = {mx + sz * 0.20f, my + sz * 0.62f, mx + sz * 0.42f, my + sz * 1.07f, mx + sz * 0.58f, my + sz * 0.99f, mx + sz * 0.37f, my + sz * 0.56f};
    d_convex(s, sh_head, 3, 0x000000, 70);
    d_convex(s, sh_stem, 4, 0x000000, 70);

    float out_head[6] = {mx - 1.2f * sc, my - 1.8f * sc, mx - 1.2f * sc, my + sz * 0.98f, mx + sz * 0.77f, my + sz * 0.64f};
    float out_stem[8] = {mx + sz * 0.16f, my + sz * 0.58f, mx + sz * 0.42f, my + sz * 1.10f, mx + sz * 0.63f, my + sz * 1.00f, mx + sz * 0.38f, my + sz * 0.50f};
    d_convex(s, out_head, 3, 0xFFFFFF, 255);
    d_convex(s, out_stem, 4, 0xFFFFFF, 255);

    float in_head[6] = {mx + 0.4f * sc, my + 0.6f * sc, mx + 0.4f * sc, my + sz * 0.84f, mx + sz * 0.64f, my + sz * 0.59f};
    float in_stem[8] = {mx + sz * 0.21f, my + sz * 0.55f, mx + sz * 0.43f, my + sz * 1.00f, mx + sz * 0.54f, my + sz * 0.95f, mx + sz * 0.33f, my + sz * 0.50f};
    d_convex(s, in_head, 3, 0x111116, 255);
    d_convex(s, in_stem, 4, 0x111116, 255);
}

typedef struct {
    Img img;
    HFONT font;
    int fsz;
} KeyPillCache;

static void key_pill_cache_free(KeyPillCache *kc)
{
    img_destroy(&kc->img);
    if (kc->font)
        DeleteObject(kc->font);
    memset(kc, 0, sizeof *kc);
}

typedef struct {
    const uint32_t *src;
    const uint32_t *bg_px;
    uint32_t *dst_px;
    int src_w, src_h, dst_w, dst_h;
    RECT card;
    int start_x16, start_y16, step_x16, step_y16;
    int qx16, qy16, mb_dx, mb_dy;
    int rad;
    int mode; /* 0: bilinear, 1: supersample, 2: blur, 3: exact 1:1 copy */
} ComposeCtx;

static void compose_rows(void *arg, int y0, int y1)
{
    const ComposeCtx *c = arg;
    int dw = c->dst_w, sw = c->src_w, sh = c->src_h;
    RECT card = c->card;
    int cw = card.right - card.left, ch = card.bottom - card.top;
    int rad = c->rad;
    __m128i zero = _mm_setzero_si128();
    __m128i v128 = _mm_set1_epi16(128);

    for (int y = y0; y < y1; y++) {
        uint32_t *dst_row = c->dst_px + (size_t)y * dw;
        const uint32_t *bg_row = c->bg_px + (size_t)y * dw;
        if (y < card.top || y >= card.bottom) {
            memcpy(dst_row, bg_row, (size_t)dw * 4);
            continue;
        }
        if (card.left > 0)
            memcpy(dst_row, bg_row, (size_t)card.left * 4);
        if (card.right < dw)
            memcpy(dst_row + card.right, bg_row + card.right, (size_t)(dw - card.right) * 4);

        int py = y - card.top;
        int fy16 = c->start_y16 + py * c->step_y16;
        uint32_t *drow = dst_row + card.left;

        if (c->mode == 3) {
            int sy = fy16 >> 16;
            int sx = c->start_x16 >> 16;
            memcpy(drow, c->src + (size_t)sy * sw + sx, (size_t)cw * 4);
        } else if (c->mode == 0) {
            int sy = fy16 >> 16;
            if (sy < 0) sy = 0; else if (sy >= sh - 1) sy = sh - 2;
            int wy = (fy16 >> 8) & 255;
            __m128i v_wy = _mm_set1_epi16((short)wy);
            __m128i v_iwy = _mm_set1_epi16((short)(256 - wy));
            const uint32_t *r0 = c->src + (size_t)sy * sw;
            const uint32_t *r1 = r0 + sw;
            int fx16 = c->start_x16;
            int step = c->step_x16;
            for (int px = 0; px < cw; px++, fx16 += step)
                drow[px] = (uint32_t)_mm_cvtsi128_si32(sample_bilinear_vec(r0, r1, sw, fx16, v_wy, v_iwy, zero, v128));
        } else if (c->mode == 1) {
            int fya = fy16 - c->qy16, fyb = fy16 + c->qy16;
            int ya = fya >> 16, yb = fyb >> 16;
            if (ya < 0) ya = 0; else if (ya >= sh - 1) ya = sh - 2;
            if (yb < 0) yb = 0; else if (yb >= sh - 1) yb = sh - 2;
            int wya = (fya >> 8) & 255, wyb = (fyb >> 8) & 255;
            __m128i v_wya = _mm_set1_epi16((short)wya), v_iwya = _mm_set1_epi16((short)(256 - wya));
            __m128i v_wyb = _mm_set1_epi16((short)wyb), v_iwyb = _mm_set1_epi16((short)(256 - wyb));
            const uint32_t *ra0 = c->src + (size_t)ya * sw, *ra1 = ra0 + sw;
            const uint32_t *rb0 = c->src + (size_t)yb * sw, *rb1 = rb0 + sw;
            int fx16 = c->start_x16, step = c->step_x16, qx = c->qx16;
            for (int px = 0; px < cw; px++, fx16 += step) {
                __m128i c0 = sample_bilinear_vec(ra0, ra1, sw, fx16 - qx, v_wya, v_iwya, zero, v128);
                __m128i c1 = sample_bilinear_vec(ra0, ra1, sw, fx16 + qx, v_wya, v_iwya, zero, v128);
                __m128i c2 = sample_bilinear_vec(rb0, rb1, sw, fx16 - qx, v_wyb, v_iwyb, zero, v128);
                __m128i c3 = sample_bilinear_vec(rb0, rb1, sw, fx16 + qx, v_wyb, v_iwyb, zero, v128);
                __m128i avg = _mm_avg_epu8(_mm_avg_epu8(c0, c1), _mm_avg_epu8(c2, c3));
                drow[px] = (uint32_t)_mm_cvtsi128_si32(avg);
            }
        } else {
            int sy = fy16 >> 16;
            if (sy < 0) sy = 0; else if (sy >= sh - 1) sy = sh - 2;
            int wy = (fy16 >> 8) & 255;
            __m128i v_wy = _mm_set1_epi16((short)wy), v_iwy = _mm_set1_epi16((short)(256 - wy));
            const uint32_t *r0 = c->src + (size_t)sy * sw, *r1 = r0 + sw;
            int fx16 = c->start_x16, step = c->step_x16;
            int dx = c->mb_dx, dy = c->mb_dy;
            for (int px = 0; px < cw; px++, fx16 += step) {
                __m128i cc = sample_bilinear_vec(r0, r1, sw, fx16, v_wy, v_iwy, zero, v128);
                __m128i ca = sample_bilinear_xy(c->src, sw, sh, fx16 - dx, fy16 - dy, zero, v128);
                __m128i cb = sample_bilinear_xy(c->src, sw, sh, fx16 + dx, fy16 + dy, zero, v128);
                drow[px] = (uint32_t)_mm_cvtsi128_si32(_mm_avg_epu8(cc, _mm_avg_epu8(ca, cb)));
            }
        }

        if (rad > 0 && (py < rad || py >= ch - rad)) {
            const uint32_t *brow = bg_row + card.left;
            int dy_c = py < rad ? (rad - 1 - py) : (py - (ch - rad));
            int dy2 = dy_c * dy_c;
            for (int px = 0; px < rad; px++) {
                int dx_c = rad - 1 - px;
                float cov = (float)rad - rec_sqrtf((float)(dx_c * dx_c + dy2));
                if (cov <= 0.0f) drow[px] = brow[px];
                else if (cov < 1.0f) drow[px] = blend_px(brow[px], drow[px], (int)(cov * 255.0f));
            }
            for (int px = cw - rad; px < cw; px++) {
                int dx_c = px - (cw - rad);
                float cov = (float)rad - rec_sqrtf((float)(dx_c * dx_c + dy2));
                if (cov <= 0.0f) drow[px] = brow[px];
                else if (cov < 1.0f) drow[px] = blend_px(brow[px], drow[px], (int)(cov * 255.0f));
            }
        }
    }
}

static void rec_compose_frame_ex(const uint32_t *src, SrcFrameCache *fc,
                                 int src_w, int src_h, uint32_t *dst_px, int dst_w, int dst_h, HDC dst_dc,
                                 KeyPillCache *kc, BgCache *bc, RecPool *pool, uint32_t t_ms, bool raw_mode)
{
    RecStyle st = E.sess.style;
    if (raw_mode) {
        st.bg = 0;
        st.aspect = 0;
        st.padding = 0;
        st.corner = 0;
        st.shadow = false;
        st.auto_zoom = false;
        st.blur = false;
        st.ripple = false;
        st.keys = false;
    }

    bg_cache_ensure(bc, dst_w, dst_h, src_w, src_h, &st);
    if (!bc->px)
        return;

    RECT card = bc->card;
    int cw = card.right - card.left, ch = card.bottom - card.top;
    CamSample cam = raw_mode ? (CamSample){0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0, 0} : cam_at(t_ms);

    float half_w = 0.5f / cam.zoom, half_h = 0.5f / cam.zoom;
    float sx0 = (cam.cx - half_w) * (float)src_w;
    float sy0 = (cam.cy - half_h) * (float)src_h;
    float sw = (float)src_w / cam.zoom;
    float sh = (float)src_h / cam.zoom;

    int step_x16 = (int)(sw * 65536.0f / (float)cw);
    int step_y16 = (int)(sh * 65536.0f / (float)ch);
    int start_x16 = (int)((sx0 + (sw / (float)cw - 1.0f) * 0.5f) * 65536.0f);
    int start_y16 = (int)((sy0 + (sh / (float)ch - 1.0f) * 0.5f) * 65536.0f);

    int mb_dx = 0, mb_dy = 0;
    bool do_blur = st.blur && (rec_fabsf(cam.vx) + rec_fabsf(cam.vy)) > 0.12f;
    if (do_blur) {
        mb_dx = (int)(cam.vx * (float)src_w * 0.012f * 65536.0f);
        mb_dy = (int)(cam.vy * (float)src_h * 0.012f * 65536.0f);
    }

    const uint32_t *sample_src = src;
    int sample_w = src_w, sample_h = src_h;
    bool use_half = !do_blur && fc && fc->smp && fc->half_px && (src_w >= 4 && src_h >= 4) &&
                    ((src_w & 1) == 0 && (src_h & 1) == 0) && step_x16 >= 120000 && step_y16 >= 120000;
    if (use_half) {
        int mw = src_w >> 1, mh = src_h >> 1;
        if (fc->half_gen != fc->gen) {
            copy_mf_nv12_half(fc->smp, fc->half_px, src_w, src_h, fc->stride, pool);
            fc->half_gen = fc->gen;
        }
        sample_src = fc->half_px;
        sample_w = mw;
        sample_h = mh;
        start_x16 = (start_x16 - 32768) >> 1;
        start_y16 = (start_y16 - 32768) >> 1;
        step_x16 >>= 1;
        step_y16 >>= 1;
    }

    int mode = 0;
    if (do_blur) {
        mode = 2;
    } else if (step_x16 == 65536 && step_y16 == 65536 && (start_x16 & 65535) == 0 && (start_y16 & 65535) == 0 &&
               (start_x16 >> 16) >= 0 && (start_y16 >> 16) >= 0 &&
               (start_x16 >> 16) + cw <= sample_w && (start_y16 >> 16) + ch <= sample_h) {
        mode = 3;
    } else if (step_x16 > (use_half ? 105000 : 96000) || step_y16 > (use_half ? 105000 : 96000)) {
        mode = 1;
    }

    if (!use_half && fc && fc->smp && fc->full_px) {
        int pad_x16 = do_blur ? (mb_dx < 0 ? -mb_dx : mb_dx) : (mode == 1 ? (step_x16 >> 2) : 0);
        int pad_y16 = do_blur ? (mb_dy < 0 ? -mb_dy : mb_dy) : (mode == 1 ? (step_y16 >> 2) : 0);
        int rx0 = CLAMPI(((start_x16 - pad_x16) >> 16) - 2, 0, src_w) & ~1;
        int rx1 = CLAMPI((((start_x16 + (cw - 1) * step_x16 + pad_x16) >> 16) + 4) & ~1, rx0, src_w);
        int ry0 = CLAMPI(((start_y16 - pad_y16) >> 16) - 2, 0, src_h) & ~1;
        int ry1 = CLAMPI((((start_y16 + (ch - 1) * step_y16 + pad_y16) >> 16) + 4) & ~1, ry0, src_h);
        if (fc->full_gen != fc->gen || rx0 < fc->full_x0 || ry0 < fc->full_y0 || rx1 > fc->full_x1 || ry1 > fc->full_y1) {
            copy_mf_nv12_roi(fc->smp, fc->full_px, src_w, src_h, fc->stride, rx0, ry0, rx1, ry1, pool);
            fc->full_gen = fc->gen;
            fc->full_x0 = rx0;
            fc->full_y0 = ry0;
            fc->full_x1 = rx1;
            fc->full_y1 = ry1;
        }
        sample_src = fc->full_px;
    }

    ComposeCtx cc = {
        sample_src, bc->px, dst_px, sample_w, sample_h, dst_w, dst_h, card,
        start_x16, start_y16, step_x16, step_y16, step_x16 >> 2, step_y16 >> 2, mb_dx, mb_dy,
        st.bg > 0 ? MINI(st.corner * MINI(cw, ch) / 720, MINI(cw, ch) / 4) : 0, mode
    };
    rec_pool_run(pool, compose_rows, &cc, dst_h);

    if (raw_mode)
        return;

    Surf s = {dst_px, dst_w, 0, 0, card};
    float ui_sc = rec_clampf((float)MINI(cw, ch) / 720.0f, 0.55f, 2.2f);

    /* Click ripples */
    if (st.ripple && E.sess.clicks) {
        for (uint32_t i = 0; i < E.sess.hdr.n_click; i++) {
            const RecClickEvent *cl = &E.sess.clicks[i];
            if (cl->t_ms > t_ms)
                break;
            uint32_t age = t_ms - cl->t_ms;
            if (age <= 420) {
                float u = (float)age / 420.0f;
                float ux = (cl->nx - (cam.cx - half_w)) / (2.0f * half_w);
                float uy = (cl->ny - (cam.cy - half_h)) / (2.0f * half_h);
                if (ux >= -0.1f && ux <= 1.1f && uy >= -0.1f && uy <= 1.1f) {
                    float rx = (float)card.left + ux * (float)cw;
                    float ry = (float)card.top + uy * (float)ch;
                    float rad_r = (8.0f + 26.0f * u) * ui_sc;
                    int alpha = (int)(220.0f * (1.0f - u));
                    uint32_t col = cl->button == 2 ? 0xF59E0B : 0x38BDF8;
                    d_ellipse(&s, rx, ry, rad_r, rad_r, fmaxf(1.5f, 2.5f * ui_sc), col, alpha);
                }
            }
        }
    }

    /* Crisp vector cursor */
    if (cam.cur_vis) {
        float ux = (cam.cur_x - (cam.cx - half_w)) / (2.0f * half_w);
        float uy = (cam.cur_y - (cam.cy - half_h)) / (2.0f * half_h);
        if (ux >= -0.05f && ux <= 1.05f && uy >= -0.05f && uy <= 1.05f) {
            float mx = (float)card.left + ux * (float)cw;
            float my = (float)card.top + uy * (float)ch;
            draw_vector_cursor(&s, mx, my, ui_sc, cam.cur_shape);
        }
    }

    /* Keystroke shortcut caption pill */
    if (st.keys && E.sess.keys && E.sess.hdr.n_key > 0) {
        const RecKeyEvent *active_key = NULL;
        for (uint32_t i = 0; i < E.sess.hdr.n_key; i++) {
            if (E.sess.keys[i].t_ms > t_ms)
                break;
            if (t_ms - E.sess.keys[i].t_ms <= 1400)
                active_key = &E.sess.keys[i];
        }
        if (active_key) {
            int fsz = MAXI(12, (int)lroundf(18.0f * ui_sc));
            int len = lstrlenW(active_key->label);
            if (dst_dc) {
                HFONT kf = CreateFontW(-fsz, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
                HGDIOBJ of = SelectObject(dst_dc, kf);
                SIZE sz = {0};
                GetTextExtentPoint32W(dst_dc, active_key->label, len, &sz);
                int pad_x = (int)(14.0f * ui_sc), pad_y = (int)(7.0f * ui_sc);
                int pw = sz.cx + pad_x * 2, ph = sz.cy + pad_y * 2;
                int px = (dst_w - pw) / 2;
                int py = card.bottom - ph - (int)(20.0f * ui_sc);
                RECT pr = {px, py, px + pw, py + ph};
                s.clip = (RECT){0, 0, dst_w, dst_h};
                d_fill_alpha(&s, pr, 0x101016, 200);
                d_frame(&s, pr, 1, 0x4F4F60);
                GdiFlush();
                SetBkMode(dst_dc, TRANSPARENT);
                SetTextColor(dst_dc, RGB(248, 248, 252));
                DrawTextW(dst_dc, active_key->label, len, &pr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                SelectObject(dst_dc, of);
                DeleteObject(kf);
            } else if (kc) {
                if (!kc->font || kc->fsz != fsz) {
                    if (kc->font) DeleteObject(kc->font);
                    kc->font = CreateFontW(-fsz, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
                    kc->fsz = fsz;
                }
                if (!kc->img.dc)
                    img_create(&kc->img, 64, 64);
                if (kc->img.dc && kc->font) {
                    HGDIOBJ of = SelectObject(kc->img.dc, kc->font);
                    SIZE sz = {0};
                    GetTextExtentPoint32W(kc->img.dc, active_key->label, len, &sz);
                    SelectObject(kc->img.dc, of);
                    int pad_x = (int)(14.0f * ui_sc), pad_y = (int)(7.0f * ui_sc);
                    int pw = MINI(dst_w, sz.cx + pad_x * 2), ph = MINI(dst_h, sz.cy + pad_y * 2);
                    if (kc->img.w < pw || kc->img.h < ph) {
                        img_destroy(&kc->img);
                        img_create(&kc->img, MAXI(pw, 256), MAXI(ph, 64));
                    }
                    if (kc->img.px && pw > 0 && ph > 0) {
                        int px = CLAMPI((dst_w - pw) / 2, 0, dst_w - pw);
                        int py = CLAMPI(card.bottom - ph - (int)(20.0f * ui_sc), 0, dst_h - ph);
                        for (int y = 0; y < ph; y++)
                            memcpy(kc->img.px + (size_t)y * kc->img.w, dst_px + (size_t)(py + y) * dst_w + px, (size_t)pw * 4);
                        Surf ks = surf_img(&kc->img, 0, 0);
                        RECT pr = {0, 0, pw, ph};
                        d_fill_alpha(&ks, pr, 0x101016, 200);
                        d_frame(&ks, pr, 1, 0x4F4F60);
                        GdiFlush();
                        of = SelectObject(kc->img.dc, kc->font);
                        SetBkMode(kc->img.dc, TRANSPARENT);
                        SetTextColor(kc->img.dc, RGB(248, 248, 252));
                        DrawTextW(kc->img.dc, active_key->label, len, &pr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                        SelectObject(kc->img.dc, of);
                        GdiFlush();
                        for (int y = 0; y < ph; y++)
                            memcpy(dst_px + (size_t)(py + y) * dst_w + px, kc->img.px + (size_t)y * kc->img.w, (size_t)pw * 4);
                    }
                }
            }
        }
    }
}

static void rec_compose_frame(const uint32_t *src, int src_w, int src_h, Img *dst, BgCache *bc, uint32_t t_ms, bool raw_mode)
{
    rec_compose_frame_ex(src, NULL, src_w, src_h, dst->px, dst->w, dst->h, dst->dc, NULL, bc, NULL, t_ms, raw_mode);
}

/* ---- SourceReader Video Decoding (SSE2 + Multi-Threaded NV12 -> BGRA / Half / ROI) - */

static inline uint8_t rec_clip_u8(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

typedef struct {
    const uint8_t *yp, *uvp;
    int pitch, w, h;
    int x0, x1, ry_off;
    uint32_t *dst;
    bool bt709;
} Nv12Ctx;

static void nv12_to_bgra_rows(void *arg, int ry0, int ry1)
{
    const Nv12Ctx *c = arg;
    int w = c->w, h = c->h, pitch = c->pitch;
    int x0 = c->x0, x1 = c->x1, ry_off = c->ry_off;
    bool bt709 = c->bt709;

    __m128i zero = _mm_setzero_si128();
    __m128i v16 = _mm_set1_epi16(16);
    __m128i v128 = _mm_set1_epi16(128);
    __m128i vFF = _mm_set1_epi8((char)0xFF);
    __m128i mask_lo16 = _mm_set1_epi32(0x0000FFFF);
    __m128i mask_hi16 = _mm_set1_epi32((int)0xFFFF0000);
    __m128i c_y = _mm_set1_epi16(1192);
    __m128i c_rv = _mm_set1_epi16(bt709 ? 1836 : 1636);
    __m128i c_gu = _mm_set1_epi16(bt709 ? -216 : -400);
    __m128i c_gv = _mm_set1_epi16(bt709 ? -544 : -832);
    __m128i c_bu = _mm_set1_epi16(bt709 ? 2164 : 2064);

    for (int r = ry0; r < ry1; r++) {
        int ry = ry_off + r;
        int y0 = ry * 2;
        const uint8_t *yr0 = c->yp + (size_t)y0 * pitch;
        const uint8_t *yr1 = (y0 + 1 < h) ? (yr0 + pitch) : NULL;
        const uint8_t *uv = c->uvp + (size_t)ry * pitch;
        uint32_t *out0 = c->dst + (size_t)y0 * w;
        uint32_t *out1 = yr1 ? (out0 + w) : NULL;

        int x = x0;
        for (; x + 8 <= x1; x += 8) {
            __m128i uv16 = _mm_sub_epi16(_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(uv + x)), zero), v128);
            __m128i u32 = _mm_and_si128(uv16, mask_lo16);
            __m128i v32 = _mm_and_si128(uv16, mask_hi16);
            __m128i U6 = _mm_slli_epi16(_mm_or_si128(u32, _mm_slli_epi32(u32, 16)), 6);
            __m128i V6 = _mm_slli_epi16(_mm_or_si128(v32, _mm_srli_epi32(v32, 16)), 6);

            __m128i r_uv = _mm_mulhi_epi16(V6, c_rv);
            __m128i g_uv = _mm_add_epi16(_mm_mulhi_epi16(U6, c_gu), _mm_mulhi_epi16(V6, c_gv));
            __m128i b_uv = _mm_mulhi_epi16(U6, c_bu);

            __m128i y6_0 = _mm_slli_epi16(_mm_sub_epi16(_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(yr0 + x)), zero), v16), 6);
            __m128i C0 = _mm_mulhi_epi16(y6_0, c_y);
            __m128i R0 = _mm_packus_epi16(_mm_add_epi16(C0, r_uv), zero);
            __m128i G0 = _mm_packus_epi16(_mm_add_epi16(C0, g_uv), zero);
            __m128i B0 = _mm_packus_epi16(_mm_add_epi16(C0, b_uv), zero);
            __m128i bg0 = _mm_unpacklo_epi8(B0, G0);
            __m128i ra0 = _mm_unpacklo_epi8(R0, vFF);
            _mm_storeu_si128((__m128i *)(out0 + x), _mm_unpacklo_epi16(bg0, ra0));
            _mm_storeu_si128((__m128i *)(out0 + x + 4), _mm_unpackhi_epi16(bg0, ra0));

            if (yr1) {
                __m128i y6_1 = _mm_slli_epi16(_mm_sub_epi16(_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(yr1 + x)), zero), v16), 6);
                __m128i C1 = _mm_mulhi_epi16(y6_1, c_y);
                __m128i R1 = _mm_packus_epi16(_mm_add_epi16(C1, r_uv), zero);
                __m128i G1 = _mm_packus_epi16(_mm_add_epi16(C1, g_uv), zero);
                __m128i B1 = _mm_packus_epi16(_mm_add_epi16(C1, b_uv), zero);
                __m128i bg1 = _mm_unpacklo_epi8(B1, G1);
                __m128i ra1 = _mm_unpacklo_epi8(R1, vFF);
                _mm_storeu_si128((__m128i *)(out1 + x), _mm_unpacklo_epi16(bg1, ra1));
                _mm_storeu_si128((__m128i *)(out1 + x + 4), _mm_unpackhi_epi16(bg1, ra1));
            }
        }
        for (; x < x1; x += 2) {
            int U = (int)uv[x] - 128, V = (int)uv[x + 1] - 128;
            int r_uv = bt709 ? ((459 * V + 128) >> 8) : ((409 * V + 128) >> 8);
            int g_uv = bt709 ? ((-54 * U - 136 * V + 128) >> 8) : ((-100 * U - 208 * V + 128) >> 8);
            int b_uv = bt709 ? ((541 * U + 128) >> 8) : ((516 * U + 128) >> 8);
            int C0 = 298 * ((int)yr0[x] - 16);
            out0[x] = 0xFF000000u | ((uint32_t)rec_clip_u8((C0 >> 8) + r_uv) << 16) |
                      ((uint32_t)rec_clip_u8((C0 >> 8) + g_uv) << 8) | (uint32_t)rec_clip_u8((C0 >> 8) + b_uv);
            if (x + 1 < x1) {
                int C1 = 298 * ((int)yr0[x + 1] - 16);
                out0[x + 1] = 0xFF000000u | ((uint32_t)rec_clip_u8((C1 >> 8) + r_uv) << 16) |
                              ((uint32_t)rec_clip_u8((C1 >> 8) + g_uv) << 8) | (uint32_t)rec_clip_u8((C1 >> 8) + b_uv);
            }
            if (yr1) {
                int D0 = 298 * ((int)yr1[x] - 16);
                out1[x] = 0xFF000000u | ((uint32_t)rec_clip_u8((D0 >> 8) + r_uv) << 16) |
                          ((uint32_t)rec_clip_u8((D0 >> 8) + g_uv) << 8) | (uint32_t)rec_clip_u8((D0 >> 8) + b_uv);
                if (x + 1 < x1) {
                    int D1 = 298 * ((int)yr1[x + 1] - 16);
                    out1[x + 1] = 0xFF000000u | ((uint32_t)rec_clip_u8((D1 >> 8) + r_uv) << 16) |
                                  ((uint32_t)rec_clip_u8((D1 >> 8) + g_uv) << 8) | (uint32_t)rec_clip_u8((D1 >> 8) + b_uv);
                }
            }
        }
    }
}

/* Direct 2x2 box-averaged NV12 -> half-res BGRA (matches native 4:2:0 UV 1:1, 4x less DRAM traffic) */
static void nv12_to_bgra_half_rows(void *arg, int ry0, int ry1)
{
    const Nv12Ctx *c = arg;
    int mw = c->w >> 1, pitch = c->pitch;
    bool bt709 = c->bt709;

    __m128i zero = _mm_setzero_si128();
    __m128i v1 = _mm_set1_epi16(1);
    __m128i v16 = _mm_set1_epi16(16);
    __m128i v128 = _mm_set1_epi16(128);
    __m128i vFF = _mm_set1_epi8((char)0xFF);
    __m128i mask_lo8 = _mm_set1_epi16(0x00FF);
    __m128i c_y = _mm_set1_epi16(1192);
    __m128i c_rv = _mm_set1_epi16(bt709 ? 1836 : 1636);
    __m128i c_gu = _mm_set1_epi16(bt709 ? -216 : -400);
    __m128i c_gv = _mm_set1_epi16(bt709 ? -544 : -832);
    __m128i c_bu = _mm_set1_epi16(bt709 ? 2164 : 2064);

    for (int ry = ry0; ry < ry1; ry++) {
        const uint8_t *yr0 = c->yp + (size_t)(ry * 2) * pitch;
        const uint8_t *yr1 = yr0 + pitch;
        const uint8_t *uv = c->uvp + (size_t)ry * pitch;
        uint32_t *out = c->dst + (size_t)ry * mw;

        int x = 0;
        for (; x + 8 <= mw; x += 8) {
            int sx = x * 2;
            __m128i ya = _mm_avg_epu8(_mm_loadu_si128((const __m128i *)(yr0 + sx)),
                                      _mm_loadu_si128((const __m128i *)(yr1 + sx)));
            __m128i ye = _mm_and_si128(ya, mask_lo8);
            __m128i yo = _mm_srli_epi16(ya, 8);
            __m128i y16 = _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(ye, yo), v1), 1);
            __m128i C = _mm_mulhi_epi16(_mm_slli_epi16(_mm_sub_epi16(y16, v16), 6), c_y);

            __m128i uvb = _mm_loadu_si128((const __m128i *)(uv + sx));
            __m128i U6 = _mm_slli_epi16(_mm_sub_epi16(_mm_and_si128(uvb, mask_lo8), v128), 6);
            __m128i V6 = _mm_slli_epi16(_mm_sub_epi16(_mm_srli_epi16(uvb, 8), v128), 6);

            __m128i r_uv = _mm_mulhi_epi16(V6, c_rv);
            __m128i g_uv = _mm_add_epi16(_mm_mulhi_epi16(U6, c_gu), _mm_mulhi_epi16(V6, c_gv));
            __m128i b_uv = _mm_mulhi_epi16(U6, c_bu);

            __m128i R = _mm_packus_epi16(_mm_add_epi16(C, r_uv), zero);
            __m128i G = _mm_packus_epi16(_mm_add_epi16(C, g_uv), zero);
            __m128i B = _mm_packus_epi16(_mm_add_epi16(C, b_uv), zero);
            __m128i bg = _mm_unpacklo_epi8(B, G);
            __m128i ra = _mm_unpacklo_epi8(R, vFF);
            _mm_storeu_si128((__m128i *)(out + x), _mm_unpacklo_epi16(bg, ra));
            _mm_storeu_si128((__m128i *)(out + x + 4), _mm_unpackhi_epi16(bg, ra));
        }
        for (; x < mw; x++) {
            int sx = x * 2;
            int Y = ((int)yr0[sx] + (int)yr0[sx + 1] + (int)yr1[sx] + (int)yr1[sx + 1] + 2) >> 2;
            int U = (int)uv[sx] - 128, V = (int)uv[sx + 1] - 128;
            int r_uv = bt709 ? ((459 * V + 128) >> 8) : ((409 * V + 128) >> 8);
            int g_uv = bt709 ? ((-54 * U - 136 * V + 128) >> 8) : ((-100 * U - 208 * V + 128) >> 8);
            int b_uv = bt709 ? ((541 * U + 128) >> 8) : ((516 * U + 128) >> 8);
            int C = 298 * (Y - 16);
            out[x] = 0xFF000000u | ((uint32_t)rec_clip_u8((C >> 8) + r_uv) << 16) |
                     ((uint32_t)rec_clip_u8((C >> 8) + g_uv) << 8) | (uint32_t)rec_clip_u8((C >> 8) + b_uv);
        }
    }
}

static bool reader_open(IMFSourceReader **out, const WCHAR *mp4, bool with_audio, int src_w, int *out_stride)
{
    HRESULT hr = E.api.MFCreateSourceReaderFromURL(mp4, NULL, out);
    if (FAILED(hr) || !*out)
        return false;

    int stride = src_w;
    IMFMediaType *vt = NULL;
    if (SUCCEEDED(E.api.MFCreateMediaType(&vt)) && vt) {
        IMFMediaType_SetGUID(vt, &MF_MT_MAJOR_TYPE, &MFMediaType_Video);
        IMFMediaType_SetGUID(vt, &MF_MT_SUBTYPE, &MFVideoFormat_NV12);
        hr = IMFSourceReader_SetCurrentMediaType(*out, MF_SOURCE_READER_FIRST_VIDEO_STREAM, NULL, vt);
        IMFMediaType_Release(vt);
        if (FAILED(hr)) {
            IMFSourceReader_Release(*out);
            *out = NULL;
            return false;
        }
        IMFMediaType *cur = NULL;
        if (SUCCEEDED(IMFSourceReader_GetCurrentMediaType(*out, MF_SOURCE_READER_FIRST_VIDEO_STREAM, &cur)) && cur) {
            UINT32 st = 0;
            if (SUCCEEDED(IMFMediaType_GetUINT32(cur, &MF_MT_DEFAULT_STRIDE, &st)) && (int32_t)st != 0)
                stride = (int)(int32_t)st;
            IMFMediaType_Release(cur);
        }
    }
    if (out_stride)
        *out_stride = stride;
    if (with_audio) {
        IMFMediaType *at = NULL;
        if (SUCCEEDED(E.api.MFCreateMediaType(&at)) && at) {
            IMFMediaType_SetGUID(at, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
            IMFMediaType_SetGUID(at, &MF_MT_SUBTYPE, &MFAudioFormat_PCM);
            IMFMediaType_SetUINT32(at, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
            IMFMediaType_SetUINT32(at, &MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000);
            IMFMediaType_SetUINT32(at, &MF_MT_AUDIO_NUM_CHANNELS, 2);
            IMFSourceReader_SetCurrentMediaType(*out, MF_SOURCE_READER_FIRST_AUDIO_STREAM, NULL, at);
            IMFMediaType_Release(at);
        }
    } else {
        IMFSourceReader_SetStreamSelection(*out, MF_SOURCE_READER_FIRST_AUDIO_STREAM, FALSE);
    }
    return true;
}

static bool reader_open_audio_only(IMFSourceReader **out, const WCHAR *mp4)
{
    HRESULT hr = E.api.MFCreateSourceReaderFromURL(mp4, NULL, out);
    if (FAILED(hr) || !*out)
        return false;
    IMFSourceReader_SetStreamSelection(*out, MF_SOURCE_READER_ALL_STREAMS, FALSE);
    IMFSourceReader_SetStreamSelection(*out, MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);
    IMFMediaType *at = NULL;
    if (FAILED(E.api.MFCreateMediaType(&at)) || !at) {
        IMFSourceReader_Release(*out);
        *out = NULL;
        return false;
    }
    IMFMediaType_SetGUID(at, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
    IMFMediaType_SetGUID(at, &MF_MT_SUBTYPE, &MFAudioFormat_PCM);
    IMFMediaType_SetUINT32(at, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    IMFMediaType_SetUINT32(at, &MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000);
    IMFMediaType_SetUINT32(at, &MF_MT_AUDIO_NUM_CHANNELS, 2);
    hr = IMFSourceReader_SetCurrentMediaType(*out, MF_SOURCE_READER_FIRST_AUDIO_STREAM, NULL, at);
    IMFMediaType_Release(at);
    if (FAILED(hr)) {
        IMFSourceReader_Release(*out);
        *out = NULL;
        return false;
    }
    return true;
}

static bool run_mf_nv12_op(IMFSample *smp, int w, int h, int stride, RecWorkFn fn, Nv12Ctx *nc, int y_total, RecPool *pool)
{
    IMFMediaBuffer *buf = NULL;
    if (FAILED(IMFSample_GetBufferByIndex(smp, 0, &buf)) || !buf)
        return false;
    bool ok = false;
    IMF2DBuffer *b2 = NULL;
    if (SUCCEEDED(IMFMediaBuffer_QueryInterface(buf, &IID_IMF2DBuffer, (void **)&b2)) && b2) {
        BYTE *scan = NULL;
        LONG pitch = 0;
        if (SUCCEEDED(IMF2DBuffer_Lock2D(b2, &scan, &pitch)) && scan) {
            DWORD clen = 0;
            IMFMediaBuffer_GetCurrentLength(buf, &clen);
            if (pitch >= w) {
                int uv_rows = clen > 0 ? (int)(clen * 2ULL / (3ULL * (uint64_t)pitch)) : h;
                if (uv_rows < h) uv_rows = h;
                nc->yp = scan;
                nc->uvp = scan + (size_t)uv_rows * (size_t)pitch;
                nc->pitch = (int)pitch;
                rec_pool_run(pool, fn, nc, y_total);
                ok = true;
            }
            IMF2DBuffer_Unlock2D(b2);
        }
        IMF2DBuffer_Release(b2);
    }
    if (!ok) {
        BYTE *p = NULL;
        DWORD len = 0;
        if (SUCCEEDED(IMFMediaBuffer_Lock(buf, &p, NULL, &len)) && p) {
            int pad_w = (w + 15) & ~15, pad_h = (h + 15) & ~15;
            int pitch = (stride >= w) ? stride : w;
            int uv_rows = h;
            if (len == (DWORD)((size_t)pad_w * pad_h * 3 / 2)) {
                pitch = pad_w;
                uv_rows = pad_h;
            } else if (pitch > 0 && len >= (DWORD)((size_t)pitch * h * 3 / 2)) {
                int r = (int)(len * 2ULL / (3ULL * (uint64_t)pitch));
                if (r >= h) uv_rows = r;
            }
            if (len >= (DWORD)((size_t)pitch * h)) {
                nc->yp = p;
                nc->uvp = p + (size_t)uv_rows * pitch;
                nc->pitch = pitch;
                rec_pool_run(pool, fn, nc, y_total);
                ok = true;
            }
            IMFMediaBuffer_Unlock(buf);
        }
    }
    IMFMediaBuffer_Release(buf);
    return ok;
}

static bool copy_mf_nv12_roi(IMFSample *smp, uint32_t *dst, int w, int h, int stride,
                             int x0, int y0, int x1, int y1, RecPool *pool)
{
    int ry0 = y0 >> 1, ry1 = (y1 + 1) >> 1;
    if (x1 <= x0 || ry1 <= ry0)
        return true;
    Nv12Ctx nc = {NULL, NULL, 0, w, h, x0, x1, ry0, dst, (w >= 1280 || h >= 720)};
    return run_mf_nv12_op(smp, w, h, stride, nv12_to_bgra_rows, &nc, ry1 - ry0, pool);
}

static bool copy_mf_nv12_half(IMFSample *smp, uint32_t *dst, int w, int h, int stride, RecPool *pool)
{
    Nv12Ctx nc = {NULL, NULL, 0, w, h, 0, w, 0, dst, (w >= 1280 || h >= 720)};
    return run_mf_nv12_op(smp, w, h, stride, nv12_to_bgra_half_rows, &nc, h >> 1, pool);
}

static bool copy_mf_frame_ex(IMFSample *smp, uint32_t *dst, int w, int h, int stride, RecPool *pool)
{
    return copy_mf_nv12_roi(smp, dst, w, h, stride, 0, 0, w, h, pool);
}

static bool reader_seek_ms(IMFSourceReader *sr, uint32_t ms)
{
    PROPVARIANT pv;
    memset(&pv, 0, sizeof pv);
    pv.vt = VT_I8;
    pv.hVal.QuadPart = (LONGLONG)ms * 10000LL;
    return SUCCEEDED(IMFSourceReader_SetCurrentPosition(sr, &GUID_NULL, &pv));
}

static bool decode_frame_at(uint32_t target_ms)
{
    if (!E.sr || !E.src_px)
        return false;
    if (E.src_valid && E.src_ts_ms == target_ms)
        return true;
    if (!E.src_valid || target_ms < E.src_ts_ms || target_ms - E.src_ts_ms > 1500) {
        reader_seek_ms(E.sr, target_ms);
        E.src_valid = false;
    }

    IMFSample *keep = NULL;
    uint32_t keep_ms = 0;
    for (int guard = 0; guard < 240; guard++) {
        DWORD flags = 0;
        LONGLONG ts = 0;
        IMFSample *smp = NULL;
        HRESULT hr = IMFSourceReader_ReadSample(E.sr, MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, NULL, &flags, &ts, &smp);
        if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
            if (smp) IMFSample_Release(smp);
            break;
        }
        if (!smp)
            continue;
        if (keep)
            IMFSample_Release(keep);
        keep = smp;
        keep_ms = (uint32_t)(ts / 10000LL);
        if (keep_ms + 16 >= target_ms)
            break;
    }
    if (keep) {
        if (copy_mf_frame_ex(keep, E.src_px, E.src_w, E.src_h, E.src_stride, NULL)) {
            E.src_ts_ms = keep_ms;
            E.src_valid = true;
        }
        IMFSample_Release(keep);
    }
    return E.src_valid;
}

/* ---- MP4 Final Export Worker (Pipelined + Interleaved Audio + Multi-Threaded) ------ */

typedef struct {
    WCHAR out_path[MAX_PATH * 2];
    int qual; /* 0: 720p, 1: 1080p, 2: Original */
} ExportJob;

#define EXP_Q_CAP 6

typedef struct {
    IMFSample *smp;
    LONGLONG ts;
} ExpSlot;

typedef struct {
    IMFSinkWriter *sw;
    IMFSourceReader *asr;
    DWORD vstream, astream;
    bool has_aud;
    LONGLONG base_ts, end_ts;
    ExpSlot slots[EXP_Q_CAP];
    int head, tail;
    HANDLE free_sem, ready_sem;
    bool ok;
} ExpWriterCtx;

static void pump_audio_until(ExpWriterCtx *w, IMFSample **hold, LONGLONG *hold_ts, bool *aud_eof, LONGLONG limit_rel)
{
    if (!w->has_aud || !w->asr || *aud_eof)
        return;
    for (;;) {
        if (E.exp_cancel)
            return;
        if (!*hold) {
            DWORD fl = 0;
            LONGLONG ts = 0;
            IMFSample *as = NULL;
            if (FAILED(IMFSourceReader_ReadSample(w->asr, MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, NULL, &fl, &ts, &as)) ||
                (fl & MF_SOURCE_READERF_ENDOFSTREAM)) {
                if (as) IMFSample_Release(as);
                *aud_eof = true;
                return;
            }
            if (!as)
                continue;
            if (ts < w->base_ts) {
                IMFSample_Release(as);
                continue;
            }
            if (ts >= w->end_ts) {
                IMFSample_Release(as);
                *aud_eof = true;
                return;
            }
            *hold = as;
            *hold_ts = ts - w->base_ts;
        }
        if (limit_rel >= 0 && *hold_ts > limit_rel)
            return;
        IMFSample_SetSampleTime(*hold, *hold_ts);
        IMFSinkWriter_WriteSample(w->sw, w->astream, *hold);
        IMFSample_Release(*hold);
        *hold = NULL;
    }
}

static DWORD WINAPI export_writer_thread(void *arg)
{
    ExpWriterCtx *w = arg;
    E.api.CoInitializeEx(NULL, COINIT_MULTITHREADED);

    IMFSample *aud_hold = NULL;
    LONGLONG aud_hold_ts = 0;
    bool aud_eof = false;
    bool write_ok = true;

    for (;;) {
        WaitForSingleObject(w->ready_sem, INFINITE);
        ExpSlot sl = w->slots[w->tail];
        w->slots[w->tail].smp = NULL;
        w->tail = (w->tail + 1) % EXP_Q_CAP;
        ReleaseSemaphore(w->free_sem, 1, NULL);

        if (!sl.smp)
            break;
        if (!E.exp_cancel && write_ok) {
            pump_audio_until(w, &aud_hold, &aud_hold_ts, &aud_eof, sl.ts);
            if (FAILED(IMFSinkWriter_WriteSample(w->sw, w->vstream, sl.smp)))
                write_ok = false;
        }
        IMFSample_Release(sl.smp);
    }

    if (!E.exp_cancel && write_ok) {
        pump_audio_until(w, &aud_hold, &aud_hold_ts, &aud_eof, -1);
        PostMessageW(E.hwnd, WM_APP_EXP_PROG, 98, 0);
        write_ok = SUCCEEDED(IMFSinkWriter_Finalize(w->sw));
    } else {
        write_ok = false;
    }
    if (aud_hold)
        IMFSample_Release(aud_hold);
    w->ok = write_ok;
    E.api.CoUninitialize();
    return 0;
}

static DWORD WINAPI export_thread(void *arg)
{
    ExportJob *job = arg;
    E.api.CoInitializeEx(NULL, COINIT_MULTITHREADED);

    int src_w = E.sess.hdr.rec_w, src_h = E.sess.hdr.rec_h;
    int fps = E.sess.hdr.fps;
    int dst_w = 0, dst_h = 0;
    if (job->qual == 0)
        compute_canvas_size(1280, 720, src_w, src_h, &E.sess.style, true, &dst_w, &dst_h);
    else if (job->qual == 1)
        compute_canvas_size(1920, 1080, src_w, src_h, &E.sess.style, true, &dst_w, &dst_h);
    else {
        int mw = MAXI(1920, src_w + src_w * E.sess.style.padding / 40);
        int mh = MAXI(1080, src_h + src_h * E.sess.style.padding / 40);
        compute_canvas_size(MINI(3840, mw), MINI(2160, mh), src_w, src_h, &E.sess.style, true, &dst_w, &dst_h);
    }

    IMFSourceReader *sr = NULL, *asr = NULL;
    IMFSinkWriter *sw = NULL;
    int sr_stride = src_w;
    bool has_aud = E.sess.hdr.has_audio != 0;
    if (!reader_open(&sr, E.sess.raw_mp4, false, src_w, &sr_stride)) {
        PostMessageW(E.hwnd, WM_APP_EXP_DONE, 0, 0);
        mem_free(job);
        E.api.CoUninitialize();
        return 0;
    }
    if (has_aud && !reader_open_audio_only(&asr, E.sess.raw_mp4))
        has_aud = false;

    IMFAttributes *attr = NULL;
    E.api.MFCreateAttributes(&attr, 2);
    if (attr) {
        IMFAttributes_SetUINT32(attr, &MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
        IMFAttributes_SetUINT32(attr, &kMFDisableThrottling, TRUE);
    }
    HRESULT hr = E.api.MFCreateSinkWriterFromURL(job->out_path, NULL, attr, &sw);
    if (attr) IMFAttributes_Release(attr);
    if (FAILED(hr) || !sw) {
        attr = NULL;
        E.api.MFCreateAttributes(&attr, 1);
        if (attr) IMFAttributes_SetUINT32(attr, &kMFDisableThrottling, TRUE);
        hr = E.api.MFCreateSinkWriterFromURL(job->out_path, NULL, attr, &sw);
        if (attr) IMFAttributes_Release(attr);
    }
    if (FAILED(hr) || !sw)
        hr = E.api.MFCreateSinkWriterFromURL(job->out_path, NULL, NULL, &sw);
    if (FAILED(hr) || !sw) {
        if (asr) IMFSourceReader_Release(asr);
        IMFSourceReader_Release(sr);
        PostMessageW(E.hwnd, WM_APP_EXP_DONE, 0, 0);
        mem_free(job);
        E.api.CoUninitialize();
        return 0;
    }

    RecPool pool;
    rec_pool_init(&pool);

    DWORD vstream = 0, astream = 0;
    IMFMediaType *vout = NULL, *vin = NULL;
    E.api.MFCreateMediaType(&vout);
    E.api.MFCreateMediaType(&vin);
    int64_t br64 = (int64_t)dst_w * dst_h * fps / 2;
    UINT32 bitrate = (UINT32)CLAMPI(br64, 8000000, 48000000);
    IMFMediaType_SetGUID(vout, &MF_MT_MAJOR_TYPE, &MFMediaType_Video);
    IMFMediaType_SetGUID(vout, &MF_MT_SUBTYPE, &MFVideoFormat_H264);
    IMFMediaType_SetUINT32(vout, &MF_MT_AVG_BITRATE, bitrate);
    IMFMediaType_SetUINT32(vout, &MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    IMFMediaType_SetUINT32(vout, &MF_MT_MAX_KEYFRAME_SPACING, (UINT32)fps);
    IMFMediaType_SetUINT32(vout, &MF_MT_MPEG2_PROFILE, 100);
    IMFMediaType_SetUINT64(vout, &MF_MT_FRAME_SIZE, ((UINT64)(UINT32)dst_w << 32) | (UINT32)dst_h);
    IMFMediaType_SetUINT64(vout, &MF_MT_FRAME_RATE, ((UINT64)(UINT32)fps << 32) | 1);
    IMFMediaType_SetUINT64(vout, &MF_MT_PIXEL_ASPECT_RATIO, ((UINT64)1 << 32) | 1);
    hr = IMFSinkWriter_AddStream(sw, vout, &vstream);
    if (FAILED(hr)) {
        IMFMediaType_DeleteItem(vout, &MF_MT_MPEG2_PROFILE);
        hr = IMFSinkWriter_AddStream(sw, vout, &vstream);
    }
    IMFMediaType_Release(vout);

    IMFMediaType_SetGUID(vin, &MF_MT_MAJOR_TYPE, &MFMediaType_Video);
    IMFMediaType_SetGUID(vin, &MF_MT_SUBTYPE, &MFVideoFormat_RGB32);
    IMFMediaType_SetUINT32(vin, &MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    IMFMediaType_SetUINT64(vin, &MF_MT_FRAME_SIZE, ((UINT64)(UINT32)dst_w << 32) | (UINT32)dst_h);
    IMFMediaType_SetUINT64(vin, &MF_MT_FRAME_RATE, ((UINT64)(UINT32)fps << 32) | 1);
    IMFMediaType_SetUINT64(vin, &MF_MT_PIXEL_ASPECT_RATIO, ((UINT64)1 << 32) | 1);
    IMFMediaType_SetUINT32(vin, &MF_MT_DEFAULT_STRIDE, (UINT32)(dst_w * 4));
    if (SUCCEEDED(hr)) {
        IMFAttributes *enc = NULL;
        E.api.MFCreateAttributes(&enc, 2);
        if (enc) {
            IMFAttributes_SetUINT32(enc, &kEncQualityVsSpeed, 33);
            IMFAttributes_SetUINT32(enc, &kEncNumWorkerThreads, (UINT32)pool.n);
        }
        hr = IMFSinkWriter_SetInputMediaType(sw, vstream, vin, enc);
        if (FAILED(hr) && enc)
            hr = IMFSinkWriter_SetInputMediaType(sw, vstream, vin, NULL);
        if (enc) IMFAttributes_Release(enc);
    }
    IMFMediaType_Release(vin);

    if (SUCCEEDED(hr) && has_aud) {
        IMFMediaType *aout = NULL, *ain = NULL;
        E.api.MFCreateMediaType(&aout);
        E.api.MFCreateMediaType(&ain);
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
        if (FAILED(IMFSinkWriter_AddStream(sw, aout, &astream)) ||
            FAILED(IMFSinkWriter_SetInputMediaType(sw, astream, ain, NULL)))
            has_aud = false;
        IMFMediaType_Release(aout);
        IMFMediaType_Release(ain);
    }

    uint32_t *frame_src = mem_alloc((size_t)src_w * src_h * 4);
    uint32_t *frame_half = mem_alloc((size_t)(src_w >> 1) * (src_h >> 1) * 4);
    BgCache bg = {0};
    KeyPillCache kc = {0};
    bool ok = SUCCEEDED(hr) && frame_src && SUCCEEDED(IMFSinkWriter_BeginWriting(sw));

    uint32_t t0 = E.sess.trim_in_ms, t1 = E.sess.trim_out_ms;
    if (ok && t1 > t0) {
        if (t0 > 0) {
            reader_seek_ms(sr, t0);
            if (has_aud && asr)
                reader_seek_ms(asr, t0);
        }
        uint32_t total_ms = t1 - t0;
        LONGLONG frame_dur = 10000000LL / fps;
        int n_frames = MAXI(1, (int)((uint64_t)total_ms * (uint64_t)fps / 1000ULL));

        ExpWriterCtx wctx = {0};
        wctx.sw = sw;
        wctx.asr = has_aud ? asr : NULL;
        wctx.vstream = vstream;
        wctx.astream = astream;
        wctx.has_aud = has_aud;
        wctx.base_ts = (LONGLONG)t0 * 10000LL;
        wctx.end_ts = (LONGLONG)t1 * 10000LL;
        wctx.free_sem = CreateSemaphoreW(NULL, EXP_Q_CAP, EXP_Q_CAP, NULL);
        wctx.ready_sem = CreateSemaphoreW(NULL, 0, EXP_Q_CAP, NULL);
        HANDLE wth = (wctx.free_sem && wctx.ready_sem) ? CreateThread(NULL, 0, export_writer_thread, &wctx, 0, NULL) : NULL;

        if (wth) {
            SrcFrameCache fc = {0};
            fc.full_px = frame_src;
            fc.half_px = frame_half;
            fc.src_w = src_w;
            fc.src_h = src_h;
            fc.stride = sr_stride;

            uint32_t cur_src_ms = 0;
            uint32_t half_step_ms = (uint32_t)MAXI(4, 500 / fps);
            bool got_src = false, eof = false;
            int last_pct = -1;
            DWORD bytes = (DWORD)(dst_w * dst_h * 4);

            for (int f = 0; f < n_frames && !E.exp_cancel; f++) {
                uint32_t t_ms = t0 + (uint32_t)((uint64_t)f * 1000ULL / (uint64_t)fps);
                IMFSample *keep = NULL;
                uint32_t keep_ms = cur_src_ms;
                while (!eof && (!got_src || keep_ms + half_step_ms < t_ms)) {
                    DWORD fl = 0;
                    LONGLONG ts = 0;
                    IMFSample *s = NULL;
                    if (FAILED(IMFSourceReader_ReadSample(sr, MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, NULL, &fl, &ts, &s)) ||
                        (fl & MF_SOURCE_READERF_ENDOFSTREAM)) {
                        eof = true;
                        if (s) IMFSample_Release(s);
                        break;
                    }
                    if (s) {
                        if (keep) IMFSample_Release(keep);
                        keep = s;
                        keep_ms = (uint32_t)(ts / 10000LL);
                        got_src = true;
                    }
                }
                if (keep) {
                    if (fc.smp) IMFSample_Release(fc.smp);
                    fc.smp = keep;
                    cur_src_ms = keep_ms;
                    fc.gen++;
                }
                if (!fc.smp)
                    break;

                WaitForSingleObject(wctx.free_sem, INFINITE);
                if (E.exp_cancel) {
                    ReleaseSemaphore(wctx.free_sem, 1, NULL);
                    break;
                }

                IMFMediaBuffer *obuf = NULL;
                IMFSample *osmp = NULL;
                if (SUCCEEDED(E.api.MFCreateMemoryBuffer(bytes, &obuf)) && obuf) {
                    BYTE *op = NULL;
                    if (SUCCEEDED(IMFMediaBuffer_Lock(obuf, &op, NULL, NULL)) && op) {
                        rec_compose_frame_ex(frame_src, &fc, src_w, src_h,
                                             (uint32_t *)op, dst_w, dst_h, NULL, &kc, &bg, &pool, t_ms, false);
                        IMFMediaBuffer_Unlock(obuf);
                        IMFMediaBuffer_SetCurrentLength(obuf, bytes);
                        if (SUCCEEDED(E.api.MFCreateSample(&osmp)) && osmp) {
                            LONGLONG ots = (LONGLONG)f * frame_dur;
                            IMFSample_AddBuffer(osmp, obuf);
                            IMFSample_SetSampleTime(osmp, ots);
                            IMFSample_SetSampleDuration(osmp, frame_dur);
                            wctx.slots[wctx.head].smp = osmp;
                            wctx.slots[wctx.head].ts = ots;
                            wctx.head = (wctx.head + 1) % EXP_Q_CAP;
                            ReleaseSemaphore(wctx.ready_sem, 1, NULL);
                        } else {
                            ReleaseSemaphore(wctx.free_sem, 1, NULL);
                        }
                    } else {
                        ReleaseSemaphore(wctx.free_sem, 1, NULL);
                    }
                    IMFMediaBuffer_Release(obuf);
                } else {
                    ReleaseSemaphore(wctx.free_sem, 1, NULL);
                }

                int pct = f * 96 / n_frames;
                if (pct != last_pct) {
                    last_pct = pct;
                    PostMessageW(E.hwnd, WM_APP_EXP_PROG, (WPARAM)pct, 0);
                }
            }

            if (fc.smp)
                IMFSample_Release(fc.smp);
            WaitForSingleObject(wctx.free_sem, INFINITE);
            wctx.slots[wctx.head].smp = NULL;
            wctx.slots[wctx.head].ts = 0;
            wctx.head = (wctx.head + 1) % EXP_Q_CAP;
            ReleaseSemaphore(wctx.ready_sem, 1, NULL);
            WaitForSingleObject(wth, INFINITE);
            CloseHandle(wth);
            ok = wctx.ok;
        } else {
            ok = false;
        }
        if (wctx.free_sem) CloseHandle(wctx.free_sem);
        if (wctx.ready_sem) CloseHandle(wctx.ready_sem);
    } else {
        ok = false;
    }

    rec_pool_free(&pool);
    key_pill_cache_free(&kc);
    IMFSinkWriter_Release(sw);
    if (asr) IMFSourceReader_Release(asr);
    IMFSourceReader_Release(sr);
    mem_free(frame_half);
    mem_free(frame_src);
    mem_free(bg.px);
    if (!ok)
        DeleteFileW(job->out_path);
    PostMessageW(E.hwnd, WM_APP_EXP_DONE, ok ? 1 : 0, 0);
    mem_free(job);
    E.api.CoUninitialize();
    return 0;
}

/* ---- Editor UI Rendering & Timeline ------------------------------------------------ */

static void update_time_label(void)
{
    WCHAR t[48];
    uint32_t cur = E.play_ms / 1000, dur = E.sess.hdr.duration_ms / 1000;
    wsprintfW(t, L"%02u:%02u / %02u:%02u", cur / 60, cur % 60, dur / 60, dur % 60);
    SetWindowTextW(E.lbl_time, t);
}

static void render_preview(void)
{
    if (!E.prev_wnd)
        return;
    RECT rc;
    GetClientRect(E.prev_wnd, &rc);
    if (rc.right < 32 || rc.bottom < 32)
        return;
    int cw = 0, ch = 0;
    compute_canvas_size(rc.right - epx(16), rc.bottom - epx(16), E.src_w, E.src_h, &E.sess.style, false, &cw, &ch);
    if (E.prev_img.w != cw || E.prev_img.h != ch) {
        img_destroy(&E.prev_img);
        img_create(&E.prev_img, cw, ch);
    }
    if (E.prev_img.px && decode_frame_at(E.play_ms))
        rec_compose_frame(E.src_px, E.src_w, E.src_h, &E.prev_img, &E.prev_bg, E.play_ms, E.raw_cmp);
    InvalidateRect(E.prev_wnd, NULL, FALSE);
}

static LRESULT CALLBACK prev_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        HBRUSH bg = CreateSolidBrush(RGB(18, 18, 22));
        FillRect(dc, &rc, bg);
        DeleteObject(bg);
        if (E.prev_img.px) {
            int ox = (rc.right - E.prev_img.w) / 2;
            int oy = (rc.bottom - E.prev_img.h) / 2;
            BitBlt(dc, ox, oy, E.prev_img.w, E.prev_img.h, E.prev_img.dc, 0, 0, SRCCOPY);
        }
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static uint32_t tl_x_to_ms(int x, int w)
{
    int pad = epx(12);
    int usable = MAXI(1, w - 2 * pad);
    int rel = CLAMPI(x - pad, 0, usable);
    return (uint32_t)((uint64_t)rel * E.sess.hdr.duration_ms / (uint64_t)usable);
}

static int tl_ms_to_x(uint32_t ms, int w)
{
    int pad = epx(12);
    int usable = MAXI(1, w - 2 * pad);
    uint32_t dur = MAXI(1u, E.sess.hdr.duration_ms);
    return pad + (int)((uint64_t)ms * (uint64_t)usable / (uint64_t)dur);
}

static void tl_paint(HWND h)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT rc;
    GetClientRect(h, &rc);
    Img im;
    if (!img_create(&im, rc.right, rc.bottom)) {
        EndPaint(h, &ps);
        return;
    }
    Surf s = surf_img(&im, 0, 0);
    d_fill(&s, rc, 0x1E1E26);
    d_frame(&s, rc, 1, 0x343442);

    int pad = epx(12);
    int ruler_h = epx(22);
    int track_y = ruler_h + epx(8);
    int track_h = epx(32);

    /* Ruler ticks */
    RECT tr = {pad, ruler_h - 1, rc.right - pad, ruler_h};
    d_fill(&s, tr, 0x3E3E4E);
    uint32_t dur = MAXI(1u, E.sess.hdr.duration_ms);
    uint32_t step = dur > 60000 ? 10000 : dur > 15000 ? 5000 : 1000;
    for (uint32_t t = 0; t <= dur; t += step) {
        int tx = tl_ms_to_x(t, rc.right);
        d_fill(&s, (RECT){tx, ruler_h - epx(6), tx + 1, ruler_h}, 0x6B7280);
    }

    /* Trim track background & inactive dimming */
    RECT full_bar = {pad, track_y, rc.right - pad, track_y + track_h};
    d_fill(&s, full_bar, 0x282834);

    int tx0 = tl_ms_to_x(E.sess.trim_in_ms, rc.right);
    int tx1 = tl_ms_to_x(E.sess.trim_out_ms, rc.right);
    if (tx0 > pad)
        d_fill_alpha(&s, (RECT){pad, track_y, tx0, track_y + track_h}, 0x000000, 140);
    if (tx1 < rc.right - pad)
        d_fill_alpha(&s, (RECT){tx1, track_y, rc.right - pad, track_y + track_h}, 0x000000, 140);

    /* Click event markers */
    for (uint32_t i = 0; i < E.sess.hdr.n_click; i++) {
        int cx = tl_ms_to_x(E.sess.clicks[i].t_ms, rc.right);
        d_disc(&s, (float)cx, (float)(track_y + track_h + epx(9)), (float)epx(2.5f), 0x38BDF8, 220);
    }

    /* Zoom clips */
    for (int i = 0; i < E.sess.n_zooms; i++) {
        const RecZoomClip *z = &E.sess.zooms[i];
        int x0 = tl_ms_to_x(z->start_ms, rc.right);
        int x1 = MAXI(x0 + epx(6), tl_ms_to_x(z->end_ms, rc.right));
        RECT zr = {x0, track_y + epx(3), x1, track_y + track_h - epx(3)};
        bool sel = i == E.sel_zoom;
        d_fill(&s, zr, E.sess.style.auto_zoom ? (sel ? 0x9333EA : 0x7C3AED) : 0x4B5563);
        if (sel)
            d_frame(&s, zr, 2, 0xFFFFFF);
    }

    /* Trim handles */
    d_fill(&s, (RECT){tx0 - 2, track_y - 2, tx0 + 2, track_y + track_h + 2}, 0xF59E0B);
    d_fill(&s, (RECT){tx1 - 2, track_y - 2, tx1 + 2, track_y + track_h + 2}, 0xF59E0B);

    /* Playhead needle */
    int px = tl_ms_to_x(E.play_ms, rc.right);
    d_fill(&s, (RECT){px - 1, epx(4), px + 1, rc.bottom - epx(4)}, 0xFFFFFF);
    d_disc(&s, (float)px, (float)epx(7), (float)epx(4.5f), 0xEF4444, 255);

    /* Labels on zoom clips & ticks */
    GdiFlush();
    SetBkMode(im.dc, TRANSPARENT);
    HGDIOBJ of = SelectObject(im.dc, E.f_mono);
    SetTextColor(im.dc, RGB(156, 163, 175));
    for (uint32_t t = 0; t <= dur; t += step) {
        int tx = tl_ms_to_x(t, rc.right);
        WCHAR lb[16];
        wsprintfW(lb, L"%u:%02u", (unsigned)(t / 60000), (unsigned)((t / 1000) % 60));
        RECT lr = {tx + epx(3), epx(2), tx + epx(46), ruler_h - epx(2)};
        DrawTextW(im.dc, lb, -1, &lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    SetTextColor(im.dc, RGB(248, 248, 252));
    for (int i = 0; i < E.sess.n_zooms; i++) {
        const RecZoomClip *z = &E.sess.zooms[i];
        int x0 = tl_ms_to_x(z->start_ms, rc.right);
        int x1 = tl_ms_to_x(z->end_ms, rc.right);
        if (x1 - x0 >= epx(32)) {
            WCHAR zl[16];
            int d10 = (int)lroundf(z->depth * 10.0f);
            wsprintfW(zl, L"%d.%dx", d10 / 10, d10 % 10);
            RECT zr = {x0 + epx(4), track_y + epx(3), x1 - epx(4), track_y + track_h - epx(3)};
            DrawTextW(im.dc, zl, -1, &zr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
    }
    SelectObject(im.dc, of);

    BitBlt(dc, 0, 0, rc.right, rc.bottom, im.dc, 0, 0, SRCCOPY);
    img_destroy(&im);
    EndPaint(h, &ps);
}

static LRESULT CALLBACK tl_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        tl_paint(h);
        return 0;
    case WM_LBUTTONDOWN: {
        RECT rc;
        GetClientRect(h, &rc);
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        int track_y = epx(30), track_h = epx(32);
        SetCapture(h);
        SetFocus(E.hwnd);
        if (pt.y >= track_y && pt.y <= track_y + track_h) {
            for (int i = E.sess.n_zooms - 1; i >= 0; i--) {
                int x0 = tl_ms_to_x(E.sess.zooms[i].start_ms, rc.right);
                int x1 = MAXI(x0 + epx(6), tl_ms_to_x(E.sess.zooms[i].end_ms, rc.right));
                if (pt.x >= x0 - epx(4) && pt.x <= x1 + epx(4)) {
                    E.sel_zoom = i;
                    E.tl_drag_idx = i;
                    E.tl_orig_s = E.sess.zooms[i].start_ms;
                    E.tl_orig_e = E.sess.zooms[i].end_ms;
                    uint32_t click_ms = tl_x_to_ms(pt.x, rc.right);
                    E.tl_drag_off = click_ms > E.tl_orig_s ? click_ms - E.tl_orig_s : 0;
                    if (pt.x <= x0 + epx(5))
                        E.tl_drag = 3;
                    else if (pt.x >= x1 - epx(5))
                        E.tl_drag = 4;
                    else
                        E.tl_drag = 2;
                    E.play_ms = MINI(click_ms, E.sess.hdr.duration_ms);
                    update_time_label();
                    render_preview();
                    InvalidateRect(h, NULL, FALSE);
                    return 0;
                }
            }
        }
        E.sel_zoom = -1;
        E.tl_drag = 1;
        E.playing = false;
        SetWindowTextW(E.btn_play, L"\x25B6");
        E.play_ms = tl_x_to_ms(pt.x, rc.right);
        update_time_label();
        render_preview();
        InvalidateRect(h, NULL, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!E.tl_drag)
            return 0;
        RECT rc;
        GetClientRect(h, &rc);
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        uint32_t ms = tl_x_to_ms(pt.x, rc.right);
        if (E.tl_drag == 1) {
            E.play_ms = ms;
            update_time_label();
            render_preview();
            InvalidateRect(h, NULL, FALSE);
        } else if (E.tl_drag_idx >= 0 && E.tl_drag_idx < E.sess.n_zooms) {
            RecZoomClip *z = &E.sess.zooms[E.tl_drag_idx];
            uint32_t dur = E.sess.hdr.duration_ms;
            if (E.tl_drag == 2) {
                uint32_t len = E.tl_orig_e - E.tl_orig_s;
                uint32_t ns = ms > E.tl_drag_off ? ms - E.tl_drag_off : 0;
                if (ns + len > dur) ns = dur > len ? dur - len : 0;
                z->start_ms = ns;
                z->end_ms = ns + len;
            } else if (E.tl_drag == 3) {
                if (ms + 300 <= z->end_ms)
                    z->start_ms = ms;
            } else if (E.tl_drag == 4) {
                if (ms >= z->start_ms + 300)
                    z->end_ms = MINI(dur, ms);
            }
            rec_simulate_camera();
            render_preview();
            InvalidateRect(h, NULL, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (E.tl_drag) {
            E.tl_drag = 0;
            ReleaseCapture();
        }
        return 0;
    case WM_LBUTTONDBLCLK: {
        RECT rc;
        GetClientRect(h, &rc);
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)};
        uint32_t ms = tl_x_to_ms(pt.x, rc.right);
        uint32_t s0 = ms > 400 ? ms - 400 : 0;
        uint32_t s1 = MINI(E.sess.hdr.duration_ms, s0 + 1600);
        CamSample c = cam_at(ms);
        float tx = c.cur_vis ? c.cur_x : 0.5f;
        float ty = c.cur_vis ? c.cur_y : 0.5f;
        if (add_zoom_clip(&E.sess, s0, s1, tx, ty, E.sess.style.zoom_depth, false)) {
            E.sess.style.auto_zoom = true;
            SendMessageW(E.chk_zoom, BM_SETCHECK, BST_CHECKED, 0);
            rec_simulate_camera();
            render_preview();
            InvalidateRect(h, NULL, FALSE);
        }
        return 0;
    }
    }
    return DefWindowProcW(h, m, wp, lp);
}

static void save_editor_prefs(void)
{
    Config c;
    config_load(&c);
    c.rec_auto_zoom = E.sess.style.auto_zoom;
    c.rec_zoom_depth = (int)lroundf(E.sess.style.zoom_depth * 10.0f);
    c.rec_blur = E.sess.style.blur;
    c.rec_ripple = E.sess.style.ripple;
    c.rec_keys = E.sess.style.keys;
    c.rec_bg = E.sess.style.bg;
    c.rec_aspect = E.sess.style.aspect;
    c.rec_padding = E.sess.style.padding;
    c.rec_corner = E.sess.style.corner;
    c.rec_shadow = E.sess.style.shadow;
    config_set_rec(&c);
}

static bool pick_mp4_path(HWND owner, WCHAR *out, int cap, const WCHAR *prefix)
{
    HMODULE dlg = LoadLibraryExW(L"comdlg32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    typedef BOOL(WINAPI *PFN_GetSave)(LPOPENFILENAMEW);
    PFN_GetSave get_save = dlg ? (PFN_GetSave)(void *)GetProcAddress(dlg, "GetSaveFileNameW") : NULL;
    if (!get_save)
        return false;
    Config c;
    config_load(&c);
    WCHAR dir[MAX_PATH] = L"";
    if (c.last_dir[0] && GetFileAttributesW(c.last_dir) != INVALID_FILE_ATTRIBUTES)
        lstrcpynW(dir, c.last_dir, MAX_PATH);
    else if (c.save_dir[0] && GetFileAttributesW(c.save_dir) != INVALID_FILE_ATTRIBUTES)
        lstrcpynW(dir, c.save_dir, MAX_PATH);

    SYSTEMTIME st;
    GetLocalTime(&st);
    WCHAR fname[NAME_CAP + 8];
    lstrcpynW(fname, prefix, 16);
    name_format(c.name, &st, fname + lstrlenW(fname));
    lstrcatW(fname, L".mp4");
    lstrcpynW(out, fname, cap);

    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"MP4 Video (*.mp4)\0*.mp4\0";
    ofn.lpstrFile = out;
    ofn.nMaxFile = (DWORD)cap;
    ofn.lpstrInitialDir = dir[0] ? dir : NULL;
    ofn.lpstrDefExt = L"mp4";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return get_save(&ofn) != FALSE;
}

static void start_export(void)
{
    if (E.exporting) {
        InterlockedExchange(&E.exp_cancel, 1);
        return;
    }
    WCHAR path[MAX_PATH * 2];
    if (!pick_mp4_path(E.hwnd, path, COUNTOF(path), L""))
        return;
    ExportJob *job = mem_alloc(sizeof *job);
    if (!job)
        return;
    lstrcpynW(job->out_path, path, COUNTOF(job->out_path));
    lstrcpynW(E.out_mp4, path, COUNTOF(E.out_mp4));
    job->qual = (int)SendMessageW(E.cb_qual, CB_GETCURSEL, 0, 0);
    if (job->qual < 0) job->qual = 1;

    E.playing = false;
    SetWindowTextW(E.btn_play, L"\x25B6");
    InterlockedExchange(&E.exp_cancel, 0);
    InterlockedExchange(&E.exporting, 1);
    SetWindowTextW(E.btn_export, T(REC_ED_CANCEL));
    ShowWindow(E.prog, SW_SHOW);
    SendMessageW(E.prog, PBM_SETPOS, 0, 0);
    ShowWindow(E.btn_opendir, SW_HIDE);
    ShowWindow(E.btn_openvid, SW_HIDE);

    WCHAR stxt[64];
    wsprintfW(stxt, T(REC_ED_EXPORTING), 0);
    SetWindowTextW(E.lbl_status, stxt);

    E.exp_thread = CreateThread(NULL, 0, export_thread, job, 0, NULL);
    if (!E.exp_thread) {
        InterlockedExchange(&E.exporting, 0);
        mem_free(job);
    }
}

static void ed_layout(void)
{
    RECT rc;
    GetClientRect(E.hwnd, &rc);
    int w = rc.right, h = rc.bottom;
    int side_w = epx(268);
    int top_h = epx(44);
    int tl_h = epx(94);
    int pill_h = epx(34);

    /* Top bar right controls */
    int qx = side_w + epx(12);
    SetWindowPos(E.cb_qual, NULL, qx, epx(10), epx(110), epx(120), SWP_NOZORDER);
    SetWindowPos(E.btn_export, NULL, w - epx(136), epx(8), epx(124), epx(28), SWP_NOZORDER);
    SetWindowPos(E.btn_saveraw, NULL, w - epx(266), epx(8), epx(122), epx(28), SWP_NOZORDER);
    SetWindowPos(E.prog, NULL, qx + epx(120), epx(16), MAXI(60, w - qx - epx(400)), epx(12), SWP_NOZORDER);

    /* Preview & playback pill */
    int prev_w = MAXI(100, w - side_w - epx(16));
    int prev_h = MAXI(100, h - top_h - tl_h - pill_h - epx(16));
    SetWindowPos(E.prev_wnd, NULL, side_w + epx(8), top_h, prev_w, prev_h, SWP_NOZORDER);

    int py = top_h + prev_h + epx(4);
    int pcx = side_w + epx(8) + prev_w / 2;
    SetWindowPos(E.btn_play, NULL, pcx - epx(170), py + epx(3), epx(46), epx(26), SWP_NOZORDER);
    SetWindowPos(E.lbl_time, NULL, pcx - epx(116), py + epx(7), epx(110), epx(18), SWP_NOZORDER);
    SetWindowPos(E.btn_speed, NULL, pcx + epx(4), py + epx(3), epx(48), epx(26), SWP_NOZORDER);
    SetWindowPos(E.btn_raw, NULL, pcx + epx(60), py + epx(3), epx(110), epx(26), SWP_NOZORDER);

    /* Timeline */
    SetWindowPos(E.tl_wnd, NULL, side_w + epx(8), h - tl_h - epx(8), prev_w, tl_h, SWP_NOZORDER);

    /* Bottom-left status + open folder/video */
    SetWindowPos(E.lbl_status, NULL, epx(12), h - epx(64), side_w - epx(24), epx(20), SWP_NOZORDER);
    SetWindowPos(E.btn_opendir, NULL, epx(12), h - epx(38), (side_w - epx(30)) / 2, epx(26), SWP_NOZORDER);
    SetWindowPos(E.btn_openvid, NULL, epx(18) + (side_w - epx(30)) / 2, h - epx(38), (side_w - epx(30)) / 2, epx(26), SWP_NOZORDER);
}

static void sync_controls_to_style(void)
{
    E.sess.style.auto_zoom = SendMessageW(E.chk_zoom, BM_GETCHECK, 0, 0) == BST_CHECKED;
    int di = (int)SendMessageW(E.cb_depth, CB_GETCURSEL, 0, 0);
    E.sess.style.zoom_depth = di == 0 ? 1.5f : di == 1 ? 2.0f : di == 2 ? 2.5f : 3.0f;
    E.sess.style.blur = SendMessageW(E.chk_blur, BM_GETCHECK, 0, 0) == BST_CHECKED;
    E.sess.style.ripple = SendMessageW(E.chk_ripple, BM_GETCHECK, 0, 0) == BST_CHECKED;
    E.sess.style.keys = SendMessageW(E.chk_keys, BM_GETCHECK, 0, 0) == BST_CHECKED;
    E.sess.style.aspect = MAXI(0, (int)SendMessageW(E.cb_aspect, CB_GETCURSEL, 0, 0));
    int pi = (int)SendMessageW(E.cb_pad, CB_GETCURSEL, 0, 0);
    E.sess.style.padding = pi == 0 ? 0 : pi == 1 ? 6 : pi == 2 ? 10 : 14;
    int ci = (int)SendMessageW(E.cb_corner, CB_GETCURSEL, 0, 0);
    E.sess.style.corner = ci == 0 ? 0 : ci == 1 ? 8 : ci == 2 ? 14 : 22;
    E.sess.style.shadow = SendMessageW(E.chk_shadow, BM_GETCHECK, 0, 0) == BST_CHECKED;
    for (int i = 0; i < E.sess.n_zooms; i++)
        if (E.sess.zooms[i].auto_gen)
            E.sess.zooms[i].depth = E.sess.style.zoom_depth;
    save_editor_prefs();
    rec_simulate_camera();
    render_preview();
    InvalidateRect(E.tl_wnd, NULL, FALSE);
}

static LRESULT CALLBACK ed_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, RGB(230, 230, 238));
        SetBkColor(dc, RGB(24, 24, 30));
        return (LRESULT)E.br_bg;
    }
    case WM_SIZE:
        ed_layout();
        render_preview();
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        FillRect(dc, &rc, E.br_bg);
        RECT sep = {epx(268), 0, epx(269), rc.bottom};
        HBRUSH br = CreateSolidBrush(RGB(45, 45, 56));
        FillRect(dc, &sep, br);
        DeleteObject(br);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *di = (const DRAWITEMSTRUCT *)lp;
        if (di->CtlID >= ID_ED_BG0 && di->CtlID <= ID_ED_BG0 + 6) {
            int idx = di->CtlID - ID_ED_BG0;
            RECT r = di->rcItem;
            if (idx == 0) {
                HBRUSH br = CreateSolidBrush(RGB(16, 16, 20));
                FillRect(di->hDC, &r, br);
                DeleteObject(br);
            } else {
                HBRUSH br = CreateSolidBrush(RGB(kBgPresets[idx].c1 >> 16, (kBgPresets[idx].c1 >> 8) & 255, kBgPresets[idx].c1 & 255));
                FillRect(di->hDC, &r, br);
                DeleteObject(br);
            }
            HBRUSH fr = CreateSolidBrush(E.sess.style.bg == idx ? RGB(26, 140, 255) : RGB(75, 85, 99));
            FrameRect(di->hDC, &r, fr);
            if (E.sess.style.bg == idx) {
                RECT r2 = rect_inflate(r, -1);
                FrameRect(di->hDC, &r2, fr);
            }
            DeleteObject(fr);
            return TRUE;
        }
        if (di->CtlID == ID_ED_EXPORT) {
            bool down = (di->itemState & ODS_SELECTED) != 0;
            HBRUSH br = CreateSolidBrush(E.exporting ? RGB(180, 50, 50) : (down ? RGB(18, 110, 220) : RGB(26, 140, 255)));
            FillRect(di->hDC, &di->rcItem, br);
            DeleteObject(br);
            SetBkMode(di->hDC, TRANSPARENT);
            SetTextColor(di->hDC, RGB(255, 255, 255));
            HGDIOBJ of = SelectObject(di->hDC, E.f_bold);
            WCHAR t[64];
            GetWindowTextW(di->hwndItem, t, COUNTOF(t));
            RECT tr = di->rcItem;
            DrawTextW(di->hDC, t, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(di->hDC, of);
            return TRUE;
        }
        break;
    }
    case WM_TIMER:
        if (wp == 1 && E.playing) {
            DWORD now = GetTickCount();
            DWORD dt = now - E.last_tick;
            E.last_tick = now;
            if (dt > 100) dt = 33;
            if (E.speed_idx == 1) dt = dt * 3 / 2;
            else if (E.speed_idx == 2) dt *= 2;
            E.play_ms += dt;
            if (E.play_ms >= E.sess.trim_out_ms) {
                E.play_ms = E.sess.trim_in_ms;
                E.playing = false;
                SetWindowTextW(E.btn_play, L"\x25B6");
            }
            update_time_label();
            render_preview();
            InvalidateRect(E.tl_wnd, NULL, FALSE);
        }
        return 0;
    case WM_APP_EXP_PROG: {
        SendMessageW(E.prog, PBM_SETPOS, wp, 0);
        WCHAR stxt[64];
        wsprintfW(stxt, T(REC_ED_EXPORTING), (int)wp);
        SetWindowTextW(E.lbl_status, stxt);
        return 0;
    }
    case WM_APP_EXP_DONE:
        InterlockedExchange(&E.exporting, 0);
        if (E.exp_thread) {
            WaitForSingleObject(E.exp_thread, 2000);
            CloseHandle(E.exp_thread);
            E.exp_thread = NULL;
        }
        SetWindowTextW(E.btn_export, T(REC_ED_EXPORT_BTN));
        ShowWindow(E.prog, SW_HIDE);
        if (wp) {
            E.exported = true;
            WCHAR msg[MAX_PATH * 2 + 32];
            const WCHAR *fn = wcsrchr(E.out_mp4, L'\\');
            wsprintfW(msg, T(REC_ED_DONE), fn ? fn + 1 : E.out_mp4);
            SetWindowTextW(E.lbl_status, msg);
            ShowWindow(E.btn_opendir, SW_SHOW);
            ShowWindow(E.btn_openvid, SW_SHOW);
        } else {
            SetWindowTextW(E.lbl_status, L"");
        }
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id >= ID_ED_BG0 && id <= ID_ED_BG0 + 6 && code == BN_CLICKED) {
            E.sess.style.bg = id - ID_ED_BG0;
            for (int i = 0; i < 7; i++)
                InvalidateRect(E.btn_bg[i], NULL, FALSE);
            save_editor_prefs();
            render_preview();
            return 0;
        }
        if ((id == ID_ED_AUTOZOOM || id == ID_ED_BLUR || id == ID_ED_RIPPLE || id == ID_ED_KEYS || id == ID_ED_SHADOW) &&
            code == BN_CLICKED) {
            sync_controls_to_style();
            return 0;
        }
        if ((id == ID_ED_DEPTH || id == ID_ED_ASPECT || id == ID_ED_PAD || id == ID_ED_CORNER) && code == CBN_SELCHANGE) {
            sync_controls_to_style();
            return 0;
        }
        switch (id) {
        case ID_ED_PLAY:
            E.playing = !E.playing;
            if (E.playing && (E.play_ms < E.sess.trim_in_ms || E.play_ms >= E.sess.trim_out_ms))
                E.play_ms = E.sess.trim_in_ms;
            E.last_tick = GetTickCount();
            SetWindowTextW(E.btn_play, E.playing ? L"||" : L"\x25B6");
            return 0;
        case ID_ED_SPEED:
            E.speed_idx = (E.speed_idx + 1) % 3;
            SetWindowTextW(E.btn_speed, E.speed_idx == 0 ? L"1x" : E.speed_idx == 1 ? L"1.5x" : L"2x");
            return 0;
        case ID_ED_RAW:
            E.raw_cmp = !E.raw_cmp;
            render_preview();
            return 0;
        case ID_ED_REBUILD:
            rec_build_auto_zooms(&E.sess);
            E.sess.style.auto_zoom = true;
            SendMessageW(E.chk_zoom, BM_SETCHECK, BST_CHECKED, 0);
            rec_simulate_camera();
            render_preview();
            InvalidateRect(E.tl_wnd, NULL, FALSE);
            return 0;
        case ID_ED_ADDZOOM: {
            uint32_t s0 = E.play_ms > 300 ? E.play_ms - 300 : 0;
            uint32_t s1 = MINI(E.sess.hdr.duration_ms, s0 + 1600);
            CamSample c = cam_at(E.play_ms);
            if (add_zoom_clip(&E.sess, s0, s1, c.cur_vis ? c.cur_x : 0.5f, c.cur_vis ? c.cur_y : 0.5f,
                              E.sess.style.zoom_depth, false)) {
                E.sess.style.auto_zoom = true;
                SendMessageW(E.chk_zoom, BM_SETCHECK, BST_CHECKED, 0);
                rec_simulate_camera();
                render_preview();
                InvalidateRect(E.tl_wnd, NULL, FALSE);
            }
            return 0;
        }
        case ID_ED_DELZOOM:
            if (E.sel_zoom >= 0 && E.sel_zoom < E.sess.n_zooms) {
                memmove(&E.sess.zooms[E.sel_zoom], &E.sess.zooms[E.sel_zoom + 1],
                        (size_t)(E.sess.n_zooms - 1 - E.sel_zoom) * sizeof(RecZoomClip));
                E.sess.n_zooms--;
                E.sel_zoom = -1;
                rec_simulate_camera();
                render_preview();
                InvalidateRect(E.tl_wnd, NULL, FALSE);
            }
            return 0;
        case ID_ED_TRIM_IN:
            if (E.play_ms + 300 <= E.sess.trim_out_ms) {
                E.sess.trim_in_ms = E.play_ms;
                InvalidateRect(E.tl_wnd, NULL, FALSE);
            }
            return 0;
        case ID_ED_TRIM_OUT:
            if (E.play_ms >= E.sess.trim_in_ms + 300) {
                E.sess.trim_out_ms = E.play_ms;
                InvalidateRect(E.tl_wnd, NULL, FALSE);
            }
            return 0;
        case ID_ED_TRIM_RST:
            E.sess.trim_in_ms = 0;
            E.sess.trim_out_ms = E.sess.hdr.duration_ms;
            InvalidateRect(E.tl_wnd, NULL, FALSE);
            return 0;
        case ID_ED_SAVERAW: {
            WCHAR path[MAX_PATH * 2];
            if (pick_mp4_path(h, path, COUNTOF(path), L"raw_")) {
                if (CopyFileW(E.sess.raw_mp4, path, FALSE)) {
                    E.exported = true;
                    lstrcpynW(E.out_mp4, path, COUNTOF(E.out_mp4));
                    const WCHAR *fn = wcsrchr(path, L'\\');
                    WCHAR msg[MAX_PATH * 2 + 32];
                    wsprintfW(msg, T(REC_ED_DONE), fn ? fn + 1 : path);
                    SetWindowTextW(E.lbl_status, msg);
                    ShowWindow(E.btn_opendir, SW_SHOW);
                    ShowWindow(E.btn_openvid, SW_SHOW);
                }
            }
            return 0;
        }
        case ID_ED_EXPORT:
            start_export();
            return 0;
        case ID_ED_OPEN_DIR:
        case ID_ED_OPEN_VID: {
            HMODULE sh = LoadLibraryExW(L"shell32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
            typedef HINSTANCE(WINAPI *PFN_SE)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
            PFN_SE se = sh ? (PFN_SE)(void *)GetProcAddress(sh, "ShellExecuteW") : NULL;
            if (se && E.out_mp4[0]) {
                if (id == ID_ED_OPEN_VID)
                    se(h, L"open", E.out_mp4, NULL, NULL, SW_SHOWNORMAL);
                else {
                    WCHAR exp[MAX_PATH + 16], arg[MAX_PATH * 2 + 16];
                    UINT n = GetSystemWindowsDirectoryW(exp, MAX_PATH);
                    if (n && n < MAX_PATH) {
                        lstrcatW(exp, L"\\explorer.exe");
                        wsprintfW(arg, L"/select,\"%s\"", E.out_mp4);
                        se(h, NULL, exp, arg, NULL, SW_SHOWNORMAL);
                    }
                }
            }
            return 0;
        }
        }
        break;
    }
    case WM_KEYDOWN:
        if (wp == VK_SPACE) {
            SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_ED_PLAY, BN_CLICKED), 0);
            return 0;
        }
        if (wp == VK_DELETE && E.sel_zoom >= 0) {
            SendMessageW(h, WM_COMMAND, MAKEWPARAM(ID_ED_DELZOOM, BN_CLICKED), 0);
            return 0;
        }
        break;
    case WM_CLOSE:
        if (E.exporting) {
            InterlockedExchange(&E.exp_cancel, 1);
            return 0;
        }
        if (!E.exported) {
            if (MessageBoxW(h, T(REC_ED_CLOSE_ASK), T(REC_EDITOR_TITLE), MB_YESNO | MB_ICONQUESTION) != IDYES)
                return 0;
        }
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        KillTimer(h, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static HWND ed_ctl(const WCHAR *cls, const WCHAR *txt, DWORD st, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | st, epx((float)x), epx((float)y), epx((float)w),
                             epx((float)h), E.hwnd, (HMENU)(INT_PTR)id, E.inst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)E.f_ui, FALSE);
    return c;
}

static bool load_session_dir(const WCHAR *dir)
{
    memset(&E.sess, 0, sizeof E.sess);
    lstrcpynW(E.sess.dir, dir, COUNTOF(E.sess.dir));
    wsprintfW(E.sess.raw_mp4, L"%s\\raw.mp4", dir);
    wsprintfW(E.sess.meta_bin, L"%s\\meta.bin", dir);

    HANDLE f = CreateFileW(E.sess.meta_bin, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    DWORD rd = 0;
    bool ok = ReadFile(f, &E.sess.hdr, sizeof E.sess.hdr, &rd, NULL) && rd == sizeof E.sess.hdr &&
              E.sess.hdr.magic == REC_MAGIC && E.sess.hdr.rec_w >= 64 && E.sess.hdr.rec_h >= 64;
    if (ok && E.sess.hdr.n_cur) {
        size_t bytes = (size_t)E.sess.hdr.n_cur * sizeof(RecCursorSample);
        E.sess.cur = mem_alloc(bytes);
        ok = E.sess.cur && ReadFile(f, E.sess.cur, (DWORD)bytes, &rd, NULL) && rd == (DWORD)bytes;
    }
    if (ok && E.sess.hdr.n_click) {
        size_t bytes = (size_t)E.sess.hdr.n_click * sizeof(RecClickEvent);
        E.sess.clicks = mem_alloc(bytes);
        ok = E.sess.clicks && ReadFile(f, E.sess.clicks, (DWORD)bytes, &rd, NULL) && rd == (DWORD)bytes;
    }
    if (ok && E.sess.hdr.n_key) {
        size_t bytes = (size_t)E.sess.hdr.n_key * sizeof(RecKeyEvent);
        E.sess.keys = mem_alloc(bytes);
        ok = E.sess.keys && ReadFile(f, E.sess.keys, (DWORD)bytes, &rd, NULL) && rd == (DWORD)bytes;
    }
    CloseHandle(f);
    if (!ok)
        return false;

    Config cfg;
    config_load(&cfg);
    E.sess.style.bg = cfg.rec_bg;
    E.sess.style.aspect = cfg.rec_aspect;
    E.sess.style.padding = cfg.rec_padding;
    E.sess.style.corner = cfg.rec_corner;
    E.sess.style.shadow = cfg.rec_shadow;
    E.sess.style.auto_zoom = cfg.rec_auto_zoom;
    E.sess.style.zoom_depth = (float)CLAMPI(cfg.rec_zoom_depth, 15, 30) / 10.0f;
    E.sess.style.ripple = cfg.rec_ripple;
    E.sess.style.keys = cfg.rec_keys;
    E.sess.style.blur = cfg.rec_blur;
    E.sess.trim_in_ms = 0;
    E.sess.trim_out_ms = E.sess.hdr.duration_ms;

    rec_build_auto_zooms(&E.sess);
    return true;
}

int rec_editor_run(HINSTANCE inst, const WCHAR *session_dir)
{
    memset(&E, 0, sizeof E);
    E.inst = inst;
    E.sel_zoom = -1;
    if (!rec_api_init(&E.api))
        return 1;
    E.api.CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(E.api.MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET))) {
        E.api.CoUninitialize();
        rec_api_free(&E.api);
        return 1;
    }

    if (!load_session_dir(session_dir) || !reader_open(&E.sr, E.sess.raw_mp4, false, E.sess.hdr.rec_w, &E.src_stride)) {
        if (E.sr) IMFSourceReader_Release(E.sr);
        E.api.MFShutdown();
        E.api.CoUninitialize();
        rec_api_free(&E.api);
        return 1;
    }

    E.src_w = E.sess.hdr.rec_w;
    E.src_h = E.sess.hdr.rec_h;
    E.src_px = mem_alloc((size_t)E.src_w * E.src_h * 4);
    rec_simulate_camera();

    HMODULE cc = LoadLibraryExW(L"comctl32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    typedef BOOL(WINAPI *PFN_ICC)(const INITCOMMONCONTROLSEX *);
    PFN_ICC icc = cc ? (PFN_ICC)(void *)GetProcAddress(cc, "InitCommonControlsEx") : NULL;
    if (icc) {
        INITCOMMONCONTROLSEX ic = {sizeof ic, ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS};
        icc(&ic);
    }

    POINT pt;
    GetCursorPos(&pt);
    E.s = dpi_scale_at(pt);
    E.br_bg = CreateSolidBrush(RGB(24, 24, 30));
    E.f_ui = CreateFontW(-epx(12), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                         CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, T(FONT));
    E.f_bold = CreateFontW(-epx(12), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, T(FONT));
    E.f_mono = CreateFontW(-epx(11), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = ed_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, 0);
    wc.lpszClassName = ED_CLASS;
    RegisterClassW(&wc);

    WNDCLASSW pc = {0};
    pc.lpfnWndProc = prev_proc;
    pc.hInstance = inst;
    pc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    pc.lpszClassName = ED_PREV_CLS;
    RegisterClassW(&pc);

    WNDCLASSW tc = {0};
    tc.style = CS_DBLCLKS;
    tc.lpfnWndProc = tl_proc;
    tc.hInstance = inst;
    tc.hCursor = LoadCursorW(NULL, IDC_HAND);
    tc.lpszClassName = ED_TL_CLS;
    RegisterClassW(&tc);

    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
    int W = MINI(epx(1120), mi.rcWork.right - mi.rcWork.left - epx(40));
    int H = MINI(epx(720), mi.rcWork.bottom - mi.rcWork.top - epx(40));
    int X = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - W) / 2;
    int Y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - H) / 2;

    E.hwnd = CreateWindowExW(WS_EX_APPWINDOW, ED_CLASS, T(REC_EDITOR_TITLE), WS_OVERLAPPEDWINDOW, X, Y, W, H, NULL, NULL,
                             inst, NULL);
    BOOL dark = TRUE;
    DwmSetWindowAttribute(E.hwnd, 20, &dark, sizeof dark);

    /* Left sidebar controls */
    HWND h1 = ed_ctl(L"STATIC", T(REC_ED_ZOOM_GRP), 0, 12, 12, 244, 18, 0);
    SendMessageW(h1, WM_SETFONT, (WPARAM)E.f_bold, FALSE);
    E.chk_zoom = ed_ctl(L"BUTTON", T(REC_AUTO_ZOOM), BS_AUTOCHECKBOX | WS_TABSTOP, 16, 34, 240, 20, ID_ED_AUTOZOOM);
    ed_ctl(L"STATIC", T(REC_ED_DEPTH), 0, 16, 60, 108, 18, 0);
    E.cb_depth = ed_ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 130, 57, 124, 120, ID_ED_DEPTH);
    SendMessageW(E.cb_depth, CB_ADDSTRING, 0, (LPARAM)L"1.5x");
    SendMessageW(E.cb_depth, CB_ADDSTRING, 0, (LPARAM)L"2.0x");
    SendMessageW(E.cb_depth, CB_ADDSTRING, 0, (LPARAM)L"2.5x");
    SendMessageW(E.cb_depth, CB_ADDSTRING, 0, (LPARAM)L"3.0x");
    int di = E.sess.style.zoom_depth < 1.75f ? 0 : E.sess.style.zoom_depth < 2.25f ? 1 : E.sess.style.zoom_depth < 2.75f ? 2 : 3;
    SendMessageW(E.cb_depth, CB_SETCURSEL, (WPARAM)di, 0);

    E.chk_blur = ed_ctl(L"BUTTON", T(REC_ED_BLUR), BS_AUTOCHECKBOX | WS_TABSTOP, 16, 84, 240, 20, ID_ED_BLUR);
    E.chk_ripple = ed_ctl(L"BUTTON", T(REC_ED_RIPPLE), BS_AUTOCHECKBOX | WS_TABSTOP, 16, 106, 240, 20, ID_ED_RIPPLE);
    E.chk_keys = ed_ctl(L"BUTTON", T(REC_KEYS_OPT), BS_AUTOCHECKBOX | WS_TABSTOP, 16, 128, 240, 20, ID_ED_KEYS);
    E.btn_rebuild = ed_ctl(L"BUTTON", T(REC_ED_REBUILD), BS_PUSHBUTTON | WS_TABSTOP, 16, 152, 238, 24, ID_ED_REBUILD);

    SendMessageW(E.chk_zoom, BM_SETCHECK, E.sess.style.auto_zoom ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(E.chk_blur, BM_SETCHECK, E.sess.style.blur ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(E.chk_ripple, BM_SETCHECK, E.sess.style.ripple ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(E.chk_keys, BM_SETCHECK, E.sess.style.keys ? BST_CHECKED : BST_UNCHECKED, 0);

    HWND h2 = ed_ctl(L"STATIC", T(REC_ED_MOCKUP_GRP), 0, 12, 190, 244, 18, 0);
    SendMessageW(h2, WM_SETFONT, (WPARAM)E.f_bold, FALSE);
    ed_ctl(L"STATIC", T(REC_ED_BG), 0, 16, 212, 240, 16, 0);
    for (int i = 0; i < 7; i++)
        E.btn_bg[i] = ed_ctl(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, 16 + i * 34, 232, 28, 26, ID_ED_BG0 + i);

    ed_ctl(L"STATIC", T(REC_ED_ASPECT), 0, 16, 268, 108, 18, 0);
    E.cb_aspect = ed_ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 130, 265, 124, 120, ID_ED_ASPECT);
    SendMessageW(E.cb_aspect, CB_ADDSTRING, 0, (LPARAM)L"Native");
    SendMessageW(E.cb_aspect, CB_ADDSTRING, 0, (LPARAM)L"16:9");
    SendMessageW(E.cb_aspect, CB_ADDSTRING, 0, (LPARAM)L"9:16");
    SendMessageW(E.cb_aspect, CB_ADDSTRING, 0, (LPARAM)L"1:1");
    SendMessageW(E.cb_aspect, CB_SETCURSEL, (WPARAM)CLAMPI(E.sess.style.aspect, 0, 3), 0);

    ed_ctl(L"STATIC", T(REC_ED_PAD), 0, 16, 296, 108, 18, 0);
    E.cb_pad = ed_ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 130, 293, 124, 120, ID_ED_PAD);
    SendMessageW(E.cb_pad, CB_ADDSTRING, 0, (LPARAM)L"0%");
    SendMessageW(E.cb_pad, CB_ADDSTRING, 0, (LPARAM)L"6%");
    SendMessageW(E.cb_pad, CB_ADDSTRING, 0, (LPARAM)L"10%");
    SendMessageW(E.cb_pad, CB_ADDSTRING, 0, (LPARAM)L"14%");
    int pi = E.sess.style.padding == 0 ? 0 : E.sess.style.padding <= 7 ? 1 : E.sess.style.padding <= 11 ? 2 : 3;
    SendMessageW(E.cb_pad, CB_SETCURSEL, (WPARAM)pi, 0);

    ed_ctl(L"STATIC", T(REC_ED_CORNER), 0, 16, 324, 108, 18, 0);
    E.cb_corner = ed_ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 130, 321, 124, 120, ID_ED_CORNER);
    SendMessageW(E.cb_corner, CB_ADDSTRING, 0, (LPARAM)L"0 px");
    SendMessageW(E.cb_corner, CB_ADDSTRING, 0, (LPARAM)L"8 px");
    SendMessageW(E.cb_corner, CB_ADDSTRING, 0, (LPARAM)L"14 px");
    SendMessageW(E.cb_corner, CB_ADDSTRING, 0, (LPARAM)L"22 px");
    int ci = E.sess.style.corner == 0 ? 0 : E.sess.style.corner <= 10 ? 1 : E.sess.style.corner <= 16 ? 2 : 3;
    SendMessageW(E.cb_corner, CB_SETCURSEL, (WPARAM)ci, 0);

    E.chk_shadow = ed_ctl(L"BUTTON", T(REC_ED_SHADOW), BS_AUTOCHECKBOX | WS_TABSTOP, 16, 350, 240, 20, ID_ED_SHADOW);
    SendMessageW(E.chk_shadow, BM_SETCHECK, E.sess.style.shadow ? BST_CHECKED : BST_UNCHECKED, 0);

    HWND h3 = ed_ctl(L"STATIC", T(REC_ED_CLIPS_GRP), 0, 12, 384, 244, 18, 0);
    SendMessageW(h3, WM_SETFONT, (WPARAM)E.f_bold, FALSE);
    E.btn_addz = ed_ctl(L"BUTTON", T(REC_ED_ADD_ZOOM), BS_PUSHBUTTON | WS_TABSTOP, 16, 408, 116, 24, ID_ED_ADDZOOM);
    E.btn_delz = ed_ctl(L"BUTTON", T(REC_ED_DEL_ZOOM), BS_PUSHBUTTON | WS_TABSTOP, 138, 408, 116, 24, ID_ED_DELZOOM);
    E.btn_tin = ed_ctl(L"BUTTON", T(REC_ED_TRIM_IN), BS_PUSHBUTTON | WS_TABSTOP, 16, 438, 116, 24, ID_ED_TRIM_IN);
    E.btn_tout = ed_ctl(L"BUTTON", T(REC_ED_TRIM_OUT), BS_PUSHBUTTON | WS_TABSTOP, 138, 438, 116, 24, ID_ED_TRIM_OUT);
    E.btn_trst = ed_ctl(L"BUTTON", T(REC_ED_TRIM_RESET), BS_PUSHBUTTON | WS_TABSTOP, 16, 468, 238, 24, ID_ED_TRIM_RST);

    E.lbl_status = ed_ctl(L"STATIC", L"", SS_ENDELLIPSIS, 12, 560, 244, 20, 0);
    E.btn_opendir = CreateWindowExW(0, L"BUTTON", T(REC_ED_OPEN_FOLDER), WS_CHILD | BS_PUSHBUTTON | WS_TABSTOP,
                                    0, 0, 100, 24, E.hwnd, (HMENU)ID_ED_OPEN_DIR, inst, NULL);
    E.btn_openvid = CreateWindowExW(0, L"BUTTON", T(REC_ED_PLAY_MP4), WS_CHILD | BS_PUSHBUTTON | WS_TABSTOP,
                                    0, 0, 100, 24, E.hwnd, (HMENU)ID_ED_OPEN_VID, inst, NULL);
    SendMessageW(E.btn_opendir, WM_SETFONT, (WPARAM)E.f_ui, FALSE);
    SendMessageW(E.btn_openvid, WM_SETFONT, (WPARAM)E.f_ui, FALSE);

    /* Top bar + preview + playback + timeline */
    E.cb_qual = ed_ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 280, 10, 110, 120, ID_ED_QUALITY);
    SendMessageW(E.cb_qual, CB_ADDSTRING, 0, (LPARAM)L"720p");
    SendMessageW(E.cb_qual, CB_ADDSTRING, 0, (LPARAM)L"1080p");
    SendMessageW(E.cb_qual, CB_ADDSTRING, 0, (LPARAM)L"Original");
    SendMessageW(E.cb_qual, CB_SETCURSEL, 1, 0);

    E.prog = CreateWindowExW(0, PROGRESS_CLASSW, NULL, WS_CHILD, 0, 0, 100, 12, E.hwnd, (HMENU)ID_ED_PROG, inst, NULL);
    E.btn_saveraw = ed_ctl(L"BUTTON", T(REC_ED_SAVE_RAW), BS_PUSHBUTTON | WS_TABSTOP, 500, 8, 120, 28, ID_ED_SAVERAW);
    E.btn_export = ed_ctl(L"BUTTON", T(REC_ED_EXPORT_BTN), BS_OWNERDRAW | WS_TABSTOP, 630, 8, 124, 28, ID_ED_EXPORT);

    E.prev_wnd = CreateWindowExW(0, ED_PREV_CLS, L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, E.hwnd, (HMENU)ID_ED_PREV, inst, NULL);
    E.tl_wnd = CreateWindowExW(0, ED_TL_CLS, L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 90, E.hwnd, (HMENU)ID_ED_TL, inst, NULL);

    E.btn_play = ed_ctl(L"BUTTON", L"\x25B6", BS_PUSHBUTTON | WS_TABSTOP, 400, 500, 46, 26, ID_ED_PLAY);
    E.lbl_time = ed_ctl(L"STATIC", L"00:00 / 00:00", SS_CENTER, 450, 504, 110, 18, 0);
    SendMessageW(E.lbl_time, WM_SETFONT, (WPARAM)E.f_mono, FALSE);
    E.btn_speed = ed_ctl(L"BUTTON", L"1x", BS_PUSHBUTTON | WS_TABSTOP, 565, 500, 48, 26, ID_ED_SPEED);
    E.btn_raw = ed_ctl(L"BUTTON", T(REC_ED_RAW_CMP), BS_AUTOCHECKBOX | BS_PUSHLIKE | WS_TABSTOP, 620, 500, 110, 26, ID_ED_RAW);

    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (ux) {
        typedef HRESULT(WINAPI *PFN_SWT)(HWND, LPCWSTR, LPCWSTR);
        PFN_SWT swt = (PFN_SWT)(void *)GetProcAddress(ux, "SetWindowTheme");
        if (swt) {
            HWND cbs[] = {E.chk_zoom, E.chk_blur, E.chk_ripple, E.chk_keys, E.chk_shadow};
            for (int i = 0; i < COUNTOF(cbs); i++)
                swt(cbs[i], L"", L"");
        }
    }

    ed_layout();
    update_time_label();
    render_preview();
    ShowWindow(E.hwnd, SW_SHOW);
    SetForegroundWindow(E.hwnd);
    SetTimer(E.hwnd, 1, 33, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (E.exp_thread) {
        InterlockedExchange(&E.exp_cancel, 1);
        WaitForSingleObject(E.exp_thread, 4000);
        CloseHandle(E.exp_thread);
    }
    if (E.sr) IMFSourceReader_Release(E.sr);
    img_destroy(&E.prev_img);
    mem_free(E.prev_bg.px);
    mem_free(E.src_px);
    mem_free(E.cam);
    mem_free(E.sess.cur);
    mem_free(E.sess.clicks);
    mem_free(E.sess.keys);
    mem_free(E.sess.zooms);
    DeleteObject(E.f_ui);
    DeleteObject(E.f_bold);
    DeleteObject(E.f_mono);
    DeleteObject(E.br_bg);
    rec_cleanup_dir(E.sess.dir);
    E.api.MFShutdown();
    E.api.CoUninitialize();
    rec_api_free(&E.api);
    return 0;
}
