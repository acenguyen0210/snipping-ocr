/* Small helpers shared by every module (and by the console client). */
#include "common.h"
#include <stdarg.h>

void *mem_alloc(size_t n)
{
    return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, n ? n : 1);
}

void *mem_grow(void *p, size_t n)
{
    if (!p)
        return mem_alloc(n);
    return HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, p, n ? n : 1);
}

void mem_free(void *p)
{
    if (p)
        HeapFree(GetProcessHeap(), 0, p);
}

WCHAR *wcs_dup(const WCHAR *s, int n)
{
    if (n < 0)
        n = (int)wcslen(s);
    WCHAR *d = mem_alloc(((size_t)n + 1) * sizeof(WCHAR));
    if (d)
        memcpy(d, s, (size_t)n * sizeof(WCHAR));
    return d;
}

double now_ms(void)
{
    static LARGE_INTEGER freq;
    LARGE_INTEGER c;
    if (!freq.QuadPart)
        QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)freq.QuadPart;
}

RECT rect_isect(RECT a, RECT b)
{
    RECT r = {MAXI(a.left, b.left), MAXI(a.top, b.top), MINI(a.right, b.right), MINI(a.bottom, b.bottom)};
    if (rect_empty(&r))
        r.left = r.top = r.right = r.bottom = 0;
    return r;
}

RECT rect_union(RECT a, RECT b)
{
    if (rect_empty(&a))
        return b;
    if (rect_empty(&b))
        return a;
    RECT r = {MINI(a.left, b.left), MINI(a.top, b.top), MAXI(a.right, b.right), MAXI(a.bottom, b.bottom)};
    return r;
}

RECT rect_inflate(RECT r, int d)
{
    if (rect_empty(&r))
        return r;
    RECT o = {r.left - d, r.top - d, r.right + d, r.bottom + d};
    return o;
}

RECT rect_corners(POINT a, POINT b)
{
    RECT r = {MINI(a.x, b.x), MINI(a.y, b.y), MAXI(a.x, b.x) + 1, MAXI(a.y, b.y) + 1};
    return r;
}

/* ---- Str ---------------------------------------------------------------- */

static bool str_reserve(Str *s, int extra)
{
    if (s->n + extra + 1 <= s->cap)
        return true;
    int cap = MAXI(64, s->cap * 2);
    while (cap < s->n + extra + 1)
        cap *= 2;
    WCHAR *p = mem_grow(s->p, (size_t)cap * sizeof(WCHAR));
    if (!p)
        return false;
    s->p = p;
    s->cap = cap;
    return true;
}

void str_addn(Str *s, const WCHAR *t, int n)
{
    if (n <= 0 || !str_reserve(s, n))
        return;
    memcpy(s->p + s->n, t, (size_t)n * sizeof(WCHAR));
    s->n += n;
    s->p[s->n] = 0;
}

void str_add(Str *s, const WCHAR *t)
{
    str_addn(s, t, (int)wcslen(t));
}

void str_addf(Str *s, const WCHAR *fmt, ...)
{
    WCHAR buf[1025];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfW(buf, fmt, ap);
    va_end(ap);
    if (n > 0)
        str_addn(s, buf, n);
}

void str_add_ms(Str *s, double ms)
{
    int t = (int)(ms * 10.0 + 0.5);
    if (t < 0)
        t = 0;
    str_addf(s, L"%d.%d", t / 10, t % 10);
}

void str_add_json(Str *s, const WCHAR *t)
{
    str_add(s, L"\"");
    for (; *t; t++) {
        WCHAR c = *t;
        if (c == L'"' || c == L'\\') {
            WCHAR e[3] = {L'\\', c, 0};
            str_add(s, e);
        } else if (c == L'\n') {
            str_add(s, L"\\n");
        } else if (c == L'\r') {
            str_add(s, L"\\r");
        } else if (c == L'\t') {
            str_add(s, L"\\t");
        } else if (c < 0x20 || c > 0x7E) {
            str_addf(s, L"\\u%04x", (unsigned)c);
        } else {
            str_addn(s, &c, 1);
        }
    }
    str_add(s, L"\"");
}

void str_add_quoted(Str *s, const WCHAR *a)
{
    str_add(s, L"\"");
    int bs = 0;
    for (const WCHAR *p = a; *p; p++) {
        if (*p == L'\\') {
            bs++;
            continue;
        }
        for (int i = 0; i < (*p == L'"' ? bs * 2 + 1 : bs); i++)
            str_add(s, L"\\");
        bs = 0;
        str_addn(s, p, 1);
    }
    for (int i = 0; i < bs * 2; i++) /* backslashes before the closing quote must be doubled */
        str_add(s, L"\\");
    str_add(s, L"\"");
}

/* A child that inherits the n handles h and no other: an inheritable handle that another thread has open
 * meanwhile, for a child of its own, would otherwise stay open as long as this one lives. */
bool spawn_inheriting(const WCHAR *exe, WCHAR *cmd, const STARTUPINFOW *si, const HANDLE *h, int n,
                      PROCESS_INFORMATION *pi)
{
    SIZE_T list[16], size = sizeof list; /* room for a list of one attribute */
    STARTUPINFOEXW x = {*si, (LPPROC_THREAD_ATTRIBUTE_LIST)list};
    x.StartupInfo.cb = sizeof x;
    if (!InitializeProcThreadAttributeList(x.lpAttributeList, 1, 0, &size))
        return false;
    bool ok = UpdateProcThreadAttribute(x.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, (void *)h,
                                        n * sizeof *h, NULL, NULL) &&
              CreateProcessW(exe, cmd, NULL, NULL, TRUE, EXTENDED_STARTUPINFO_PRESENT, NULL, NULL, &x.StartupInfo, pi);
    DeleteProcThreadAttributeList(x.lpAttributeList);
    return ok;
}

void str_free(Str *s)
{
    mem_free(s->p);
    s->p = NULL;
    s->n = s->cap = 0;
}

/* ---- command line ----------------------------------------------------- */

WCHAR **cmdline_split(const WCHAR *cmd, int *argc)
{
    size_t len = wcslen(cmd);
    int maxargs = (int)len / 2 + 2;
    WCHAR **argv = mem_alloc((size_t)maxargs * sizeof(WCHAR *) + (len + (size_t)maxargs) * sizeof(WCHAR));
    if (!argv) {
        *argc = 0;
        return NULL;
    }
    WCHAR *out = (WCHAR *)(argv + maxargs);
    const WCHAR *p = cmd;
    int n = 0;

    /* argv[0]: quotes delimit, backslashes are literal */
    while (*p == L' ' || *p == L'\t')
        p++;
    if (*p) {
        argv[n++] = out;
        if (*p == L'"') {
            for (p++; *p && *p != L'"'; p++)
                *out++ = *p;
            if (*p)
                p++;
        } else {
            while (*p && *p != L' ' && *p != L'\t')
                *out++ = *p++;
        }
        *out++ = 0;
    }

    for (;;) {
        while (*p == L' ' || *p == L'\t')
            p++;
        if (!*p)
            break;
        argv[n++] = out;
        bool quoted = false;
        while (*p) {
            if (!quoted && (*p == L' ' || *p == L'\t'))
                break;
            if (*p == L'\\') {
                int bs = 0;
                while (*p == L'\\') {
                    bs++;
                    p++;
                }
                if (*p == L'"') {
                    for (int i = 0; i < bs / 2; i++)
                        *out++ = L'\\';
                    if (bs & 1) {
                        *out++ = L'"';
                        p++;
                    }
                } else {
                    for (int i = 0; i < bs; i++)
                        *out++ = L'\\';
                }
            } else if (*p == L'"') {
                if (quoted && p[1] == L'"') {
                    *out++ = L'"';
                    p += 2;
                } else {
                    quoted = !quoted;
                    p++;
                }
            } else {
                *out++ = *p++;
            }
        }
        *out++ = 0;
    }
    *argc = n;
    return argv;
}

bool arg_eq(const WCHAR *a, const WCHAR *b)
{
    return CompareStringOrdinal(a, -1, b, -1, TRUE) == CSTR_EQUAL;
}

/* ---- DPI ----------------------------------------------------------------- */

typedef HRESULT(WINAPI *PFN_GetDpiForMonitor)(HMONITOR, int, UINT *, UINT *);

float dpi_scale_of(HMONITOR mon)
{
    static PFN_GetDpiForMonitor get_dpi;
    static bool tried;
    if (!tried) {
        tried = true;
        HMODULE h = LoadLibraryW(L"shcore.dll");
        if (h)
            get_dpi = (PFN_GetDpiForMonitor)(void *)GetProcAddress(h, "GetDpiForMonitor");
    }
    UINT x = 0, y = 0;
    if (!get_dpi || !mon || FAILED(get_dpi(mon, 0 /* MDT_EFFECTIVE_DPI */, &x, &y)) || !x)
        x = GetDpiForSystem();
    return (float)x / 96.0f;
}

float dpi_scale_at(POINT pt)
{
    return dpi_scale_of(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST));
}

/* ---- Img ----------------------------------------------------------------- */

bool img_create(Img *im, int w, int h)
{
    memset(im, 0, sizeof *im);
    if (w <= 0 || h <= 0 || (int64_t)w * h > ((int64_t)1 << 28))
        return false;
    BITMAPINFO bi = {0};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h; /* top-down */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    im->bmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!im->bmp)
        return false;
    im->dc = CreateCompatibleDC(NULL);
    if (!im->dc) {
        DeleteObject(im->bmp);
        im->bmp = NULL;
        return false;
    }
    im->old = SelectObject(im->dc, im->bmp);
    im->px = bits;
    im->w = w;
    im->h = h;
    return true;
}

void img_destroy(Img *im)
{
    if (im->dc) {
        SelectObject(im->dc, im->old);
        DeleteDC(im->dc);
    }
    if (im->bmp)
        DeleteObject(im->bmp);
    memset(im, 0, sizeof *im);
}

/* ---- SHA-256 (shared by ocr_get.c and dict.c) ---------------------------- */

static const uint32_t kSha256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

static inline uint32_t sha_ror(uint32_t v, int n) { return v >> n | v << (32 - n); }

static void sha_block(uint32_t h[8], const uint8_t *p)
{
    uint32_t w[64], s[8];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 64; i++)
        w[i] = w[i - 16] + (sha_ror(w[i - 15], 7) ^ sha_ror(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] +
               (sha_ror(w[i - 2], 17) ^ sha_ror(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(s, h, sizeof s);
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = s[7] + (sha_ror(s[4], 6) ^ sha_ror(s[4], 11) ^ sha_ror(s[4], 25)) +
                      ((s[4] & s[5]) ^ (~s[4] & s[6])) + kSha256[i] + w[i];
        uint32_t t2 = (sha_ror(s[0], 2) ^ sha_ror(s[0], 13) ^ sha_ror(s[0], 22)) +
                      ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        memmove(s + 1, s, 7 * sizeof s[0]);
        s[4] += t1;
        s[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++)
        h[i] += s[i];
}

void util_sha256(const uint8_t *p, size_t n, uint8_t out[32])
{
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t tail[128] = {0};
    size_t whole = n & ~(size_t)63, rest = n - whole, pad = rest < 56 ? 64 : 128;
    for (size_t i = 0; i < whole; i += 64)
        sha_block(h, p + i);
    memcpy(tail, p + whole, rest);
    tail[rest] = 0x80;
    for (int i = 0; i < 8; i++)
        tail[pad - 1 - i] = (uint8_t)((uint64_t)n * 8 >> (i * 8));
    for (size_t i = 0; i < pad; i += 64)
        sha_block(h, tail + i);
    for (int i = 0; i < 32; i++)
        out[i] = (uint8_t)(h[i / 4] >> (24 - i % 4 * 8));
}

/* ---- RFC 1951 raw inflate (shared by ocr_get.c and dict.c) --------------- */

typedef struct {
    const uint8_t *in;
    size_t inlen, inpos;
    uint64_t bits;
    int nbits;
    uint8_t *out;
    size_t outlen, outpos;
} Inf;

#define INF_FAST 10

typedef struct {
    uint16_t count[16], symbol[288];
    uint16_t fast[1 << INF_FAST];
} Huff;

static uint32_t inf_take(Inf *s, int n)
{
    while (s->nbits < n && s->inpos < s->inlen) {
        s->bits |= (uint64_t)s->in[s->inpos++] << s->nbits;
        s->nbits += 8;
    }
    uint32_t v = (uint32_t)s->bits & ((1u << n) - 1);
    s->bits >>= n;
    s->nbits -= n;
    return v;
}

static void huff_build(Huff *h, const uint8_t *len, int n)
{
    uint16_t offs[16];
    memset(h->count, 0, sizeof h->count);
    for (int i = 0; i < n; i++)
        h->count[len[i]]++;
    h->count[0] = 0;
    offs[1] = 0;
    for (int l = 1; l < 15; l++)
        offs[l + 1] = (uint16_t)(offs[l] + h->count[l]);
    for (int i = 0; i < n; i++)
        if (len[i])
            h->symbol[offs[len[i]]++] = (uint16_t)i;
    uint16_t next[16];
    unsigned code = 0;
    for (int l = 1; l <= 15; l++) {
        code = (code + h->count[l - 1]) << 1;
        next[l] = (uint16_t)code;
    }
    memset(h->fast, 0, sizeof h->fast);
    for (int i = 0; i < n; i++) {
        int l = len[i];
        if (!l)
            continue;
        unsigned c = next[l]++, r = 0;
        if (l > INF_FAST)
            continue;
        for (int b = 0; b < l; b++)
            r |= (c >> b & 1) << (l - 1 - b);
        for (unsigned j = r; j < 1u << INF_FAST; j += 1u << l)
            h->fast[j] = (uint16_t)(i << 4 | l);
    }
}

static int huff_read(Inf *s, const Huff *h)
{
    while (s->nbits < 15 && s->inpos < s->inlen) {
        s->bits |= (uint64_t)s->in[s->inpos++] << s->nbits;
        s->nbits += 8;
    }
    unsigned e = h->fast[s->bits & ((1u << INF_FAST) - 1)];
    if (e) {
        s->bits >>= e & 15;
        s->nbits -= (int)(e & 15);
        return (int)(e >> 4);
    }
    int code = 0, first = 0, index = 0;
    for (int len = 1; len <= 15; len++) {
        code |= (int)inf_take(s, 1);
        int count = h->count[len];
        if (code - count < first)
            return h->symbol[index + (code - first)];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    return -1;
}

static bool inflate_codes(Inf *s, const Huff *lit, const Huff *dist)
{
    static const uint16_t lbase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const uint8_t lext[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const uint16_t dbase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const uint8_t dext[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
    for (;;) {
        int sym = huff_read(s, lit);
        if (sym < 0 || s->nbits < 0)
            return false;
        if (sym < 256) {
            if (s->outpos >= s->outlen)
                return false;
            s->out[s->outpos++] = (uint8_t)sym;
        } else if (sym == 256) {
            return true;
        } else {
            if ((sym -= 257) >= 29)
                return false;
            size_t len = lbase[sym] + inf_take(s, lext[sym]);
            int d = huff_read(s, dist);
            if (d < 0 || d >= 30)
                return false;
            size_t back = dbase[d] + inf_take(s, dext[d]);
            if (back > s->outpos || len > s->outlen - s->outpos)
                return false;
            uint8_t *to = s->out + s->outpos;
            for (size_t i = 0; i < len; i++)
                to[i] = to[i - back];
            s->outpos += len;
        }
    }
}

bool util_inflate(const uint8_t *in, size_t inlen, uint8_t *out, size_t outlen)
{
    static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    Inf s = {in, inlen, 0, 0, 0, out, outlen, 0};
    Huff *lit = mem_alloc(2 * sizeof(Huff)), *dist = lit + 1;
    bool ok = lit != NULL;
    for (uint32_t last = 0; ok && !last;) {
        last = inf_take(&s, 1);
        uint32_t type = inf_take(&s, 2);
        uint8_t len[320];
        if (type == 0) {
            if (s.nbits > 0)
                s.inpos -= (size_t)(s.nbits / 8);
            s.bits = 0, s.nbits = 0;
            if (s.inpos + 4 > s.inlen)
                ok = false;
            else {
                size_t n = s.in[s.inpos] | (size_t)s.in[s.inpos + 1] << 8;
                s.inpos += 4;
                ok = n <= s.inlen - s.inpos && n <= s.outlen - s.outpos;
                if (ok) {
                    memcpy(s.out + s.outpos, s.in + s.inpos, n);
                    s.inpos += n, s.outpos += n;
                }
            }
        } else if (type == 1) {
            int i = 0;
            for (; i < 144; i++) len[i] = 8;
            for (; i < 256; i++) len[i] = 9;
            for (; i < 280; i++) len[i] = 7;
            for (; i < 288; i++) len[i] = 8;
            huff_build(lit, len, 288);
            memset(len, 5, 30);
            huff_build(dist, len, 30);
            ok = inflate_codes(&s, lit, dist);
        } else if (type == 2) {
            int nlen = (int)inf_take(&s, 5) + 257, ndist = (int)inf_take(&s, 5) + 1,
                ncode = (int)inf_take(&s, 4) + 4, i = 0;
            memset(len, 0, sizeof len);
            for (; i < ncode; i++)
                len[order[i]] = (uint8_t)inf_take(&s, 3);
            huff_build(lit, len, 19);
            for (i = 0; ok && i < nlen + ndist;) {
                int sym = huff_read(&s, lit), rep = 1, v = sym;
                if (sym < 0 || s.nbits < 0)
                    ok = false;
                else if (sym == 16) {
                    ok = i > 0;
                    v = ok ? len[i - 1] : 0;
                    rep = 3 + (int)inf_take(&s, 2);
                } else if (sym == 17) {
                    v = 0, rep = 3 + (int)inf_take(&s, 3);
                } else if (sym == 18) {
                    v = 0, rep = 11 + (int)inf_take(&s, 7);
                }
                if (i + rep > nlen + ndist)
                    ok = false;
                for (; ok && rep > 0; rep--)
                    len[i++] = (uint8_t)v;
            }
            if (ok) {
                uint8_t dl[32];
                memcpy(dl, len + nlen, (size_t)ndist);
                huff_build(lit, len, nlen);
                huff_build(dist, dl, ndist);
                ok = inflate_codes(&s, lit, dist);
            }
        } else {
            ok = false;
        }
    }
    mem_free(lit);
    return ok && s.outpos == outlen;
}
