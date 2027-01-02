/* Offline dictionary engine (SLDICT v1 + TSV) and Plugin Store manager.
 *
 * SLDICT v1 binary layout (Little-Endian, 64-byte header):
 *   magic[4] = "SLDC", version = 1, flags = bit0 deflate
 *   Sorted SlDictIndex[N] (16B each) -> UTF-8 NUL-terminated keys pool + SlDictBlock[B] (16B each)
 *   Each block holds ~32 KB of UTF-8 definitions compressed with raw RFC 1951 deflate.
 *   Opened via CreateFileMappingW / MapViewOfFile so idle memory is near zero and lookup is < 1 ms. */
#include "dict.h"
#include "config.h"
#include "update.h"

#define SLDC_MAGIC 0x43444C53u /* 'SLDC' little-endian */
#define SLDC_VER   1u
#define SLDC_FLAG_DEFLATE 1u

#pragma pack(push, 1)
typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t flags;
    uint32_t entry_count;
    uint32_t block_count;
    uint32_t meta_off;
    uint32_t meta_len;
    uint32_t index_off;
    uint32_t keys_off;
    uint32_t keys_len;
    uint32_t blocks_off;
    uint32_t data_off;
    uint64_t data_len;
    uint64_t reserved;
} SlDictHeader;

typedef struct {
    uint32_t key_off;
    uint32_t block_idx;
    uint32_t def_off;
    uint32_t def_len;
} SlDictIndex;

typedef struct {
    uint64_t comp_off;
    uint32_t comp_len;
    uint32_t raw_len;
} SlDictBlock;
#pragma pack(pop)

_Static_assert(sizeof(SlDictHeader) == 64, "SlDictHeader must be 64 bytes");
_Static_assert(sizeof(SlDictIndex) == 16, "SlDictIndex must be 16 bytes");
_Static_assert(sizeof(SlDictBlock) == 16, "SlDictBlock must be 16 bytes");

/* ---- Small zero-CRT UTF-8 / JSON helpers ----------------------------------------- */

static int utf8_to_wide(const char *u, int ulen, WCHAR *out, int cap)
{
    if (!u || ulen <= 0 || cap <= 0) {
        if (cap > 0) out[0] = 0;
        return 0;
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, u, ulen, out, cap - 1);
    if (n < 0) n = 0;
    out[n] = 0;
    return n;
}

static int wide_to_utf8(const WCHAR *w, int wlen, char *out, int cap)
{
    if (!w || cap <= 0) {
        if (cap > 0) out[0] = 0;
        return 0;
    }
    int n = WideCharToMultiByte(CP_UTF8, 0, w, wlen, out, cap - 1, NULL, NULL);
    if (n <= 0) {
        out[0] = 0;
        return 0;
    }
    if (wlen < 0) n--; /* exclude NUL */
    out[n] = 0;
    return n;
}

static void str_add_utf8_crlf(Str *out, const char *u, int len)
{
    if (len <= 0)
        return;
    int wn = MultiByteToWideChar(CP_UTF8, 0, u, len, NULL, 0);
    if (wn <= 0)
        return;
    WCHAR *w = mem_alloc((size_t)wn * sizeof(WCHAR));
    if (!w)
        return;
    MultiByteToWideChar(CP_UTF8, 0, u, len, w, wn);
    for (int i = 0; i < wn; i++) {
        if (w[i] == L'\n' && (i == 0 || w[i - 1] != L'\r'))
            str_add(out, L"\r\n");
        else
            str_addn(out, w + i, 1);
    }
    mem_free(w);
}

static const char *find_ch(const char *s, char ch, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (s[i] == ch)
            return s + i;
    return NULL;
}

static int cmp_u8(const char *a, const char *b)
{
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;
    while (*p && *p == *q)
        p++, q++;
    return (int)*p - (int)*q;
}

static bool starts_with_u8(const char *s, const char *prefix, int plen)
{
    return plen <= 0 || memcmp(s, prefix, (size_t)plen) == 0;
}

/* Minimal zero-CRT JSON scanner */
typedef struct {
    const char *p, *end;
} Djs;

static void djs_ws(Djs *j)
{
    while (j->p < j->end && (*j->p == ' ' || *j->p == '\t' || *j->p == '\r' || *j->p == '\n'))
        j->p++;
}

static int djs_hex(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool djs_str(Djs *j, WCHAR *out, int cap)
{
    djs_ws(j);
    if (j->p >= j->end || *j->p != '"')
        return false;
    j->p++;
    char *tmp = out ? mem_alloc(1024) : NULL;
    size_t tn = 0, tcap = tmp ? 1024 : 0;
    int wn = 0;
    if (out && cap > 0)
        out[0] = 0;

    while (j->p < j->end) {
        char c = *j->p++;
        if (c == '"') {
            if (out && cap > 0 && tn > 0) {
                int add = utf8_to_wide(tmp, (int)tn, out + wn, cap - wn);
                wn += add;
            }
            mem_free(tmp);
            return true;
        }
        if (c == '\\') {
            if (j->p >= j->end) break;
            char e = *j->p++;
            if (e == 'u' && j->end - j->p >= 4) {
                int h0 = djs_hex(j->p[0]), h1 = djs_hex(j->p[1]), h2 = djs_hex(j->p[2]), h3 = djs_hex(j->p[3]);
                if (h0 >= 0 && h1 >= 0 && h2 >= 0 && h3 >= 0) {
                    if (out && cap > 0 && tn > 0) {
                        wn += utf8_to_wide(tmp, (int)tn, out + wn, cap - wn);
                        tn = 0;
                    }
                    if (out && wn + 1 < cap) {
                        out[wn++] = (WCHAR)((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
                        out[wn] = 0;
                    }
                    j->p += 4;
                    continue;
                }
            }
            char rep = e == 'n' ? '\n' : e == 'r' ? '\r' : e == 't' ? '\t' : e;
            if (tmp && tn + 1 < tcap) tmp[tn++] = rep;
        } else if (tmp && tn + 1 < tcap) {
            tmp[tn++] = c;
        }
    }
    mem_free(tmp);
    return false;
}

static bool djs_u32(Djs *j, uint32_t *out)
{
    djs_ws(j);
    if (j->p >= j->end || *j->p < '0' || *j->p > '9')
        return false;
    uint64_t v = 0;
    while (j->p < j->end && *j->p >= '0' && *j->p <= '9') {
        v = v * 10 + (uint64_t)(*j->p++ - '0');
        if (v > 0xFFFFFFFFu) v = 0xFFFFFFFFu;
    }
    *out = (uint32_t)v;
    return true;
}

static bool djs_skip(Djs *j);

static bool djs_skip_arr(Djs *j)
{
    if (j->p >= j->end || *j->p != '[') return false;
    j->p++;
    djs_ws(j);
    if (j->p < j->end && *j->p == ']') { j->p++; return true; }
    while (j->p < j->end) {
        if (!djs_skip(j)) return false;
        djs_ws(j);
        if (j->p < j->end && *j->p == ',') { j->p++; continue; }
        if (j->p < j->end && *j->p == ']') { j->p++; return true; }
        return false;
    }
    return false;
}

static bool djs_skip_obj(Djs *j)
{
    if (j->p >= j->end || *j->p != '{') return false;
    j->p++;
    djs_ws(j);
    if (j->p < j->end && *j->p == '}') { j->p++; return true; }
    while (j->p < j->end) {
        if (!djs_str(j, NULL, 0)) return false;
        djs_ws(j);
        if (j->p >= j->end || *j->p != ':') return false;
        j->p++;
        if (!djs_skip(j)) return false;
        djs_ws(j);
        if (j->p < j->end && *j->p == ',') { j->p++; continue; }
        if (j->p < j->end && *j->p == '}') { j->p++; return true; }
        return false;
    }
    return false;
}

static bool djs_skip(Djs *j)
{
    djs_ws(j);
    if (j->p >= j->end) return false;
    if (*j->p == '"') return djs_str(j, NULL, 0);
    if (*j->p == '[') return djs_skip_arr(j);
    if (*j->p == '{') return djs_skip_obj(j);
    while (j->p < j->end && *j->p != ',' && *j->p != ']' && *j->p != '}' &&
           *j->p != ' ' && *j->p != '\t' && *j->p != '\r' && *j->p != '\n')
        j->p++;
    return true;
}

static bool parse_pack_json_obj(Djs *j, DictPackInfo *p)
{
    djs_ws(j);
    if (j->p >= j->end || *j->p != '{')
        return false;
    j->p++;
    djs_ws(j);
    if (j->p < j->end && *j->p == '}') {
        j->p++;
        return true;
    }
    while (j->p < j->end) {
        WCHAR key[48];
        if (!djs_str(j, key, COUNTOF(key)))
            return false;
        djs_ws(j);
        if (j->p >= j->end || *j->p != ':')
            return false;
        j->p++;
        djs_ws(j);
        if (arg_eq(key, L"id"))               djs_str(j, p->id, COUNTOF(p->id));
        else if (arg_eq(key, L"name"))        djs_str(j, p->name, COUNTOF(p->name));
        else if (arg_eq(key, L"src"))         djs_str(j, p->src, COUNTOF(p->src));
        else if (arg_eq(key, L"dst"))         djs_str(j, p->dst, COUNTOF(p->dst));
        else if (arg_eq(key, L"version"))     djs_str(j, p->version, COUNTOF(p->version));
        else if (arg_eq(key, L"file"))        djs_str(j, p->file, COUNTOF(p->file));
        else if (arg_eq(key, L"source"))      djs_str(j, p->source, COUNTOF(p->source));
        else if (arg_eq(key, L"license"))     djs_str(j, p->license, COUNTOF(p->license));
        else if (arg_eq(key, L"description")) djs_str(j, p->desc, COUNTOF(p->desc));
        else if (arg_eq(key, L"url"))         djs_str(j, p->url, COUNTOF(p->url));
        else if (arg_eq(key, L"sha256"))      djs_str(j, p->sha256, COUNTOF(p->sha256));
        else if (arg_eq(key, L"entries"))     djs_u32(j, &p->entries);
        else if (arg_eq(key, L"size_bytes"))  djs_u32(j, &p->size_bytes);
        else                                  djs_skip(j);
        djs_ws(j);
        if (j->p < j->end && *j->p == ',') { j->p++; continue; }
        if (j->p < j->end && *j->p == '}') { j->p++; return true; }
        return false;
    }
    return false;
}

/* ---- Folder & disabled list helpers ---------------------------------------------- */

void dict_dir(WCHAR *out, int cap)
{
    DWORD n = GetModuleFileNameW(NULL, out, (DWORD)cap);
    WCHAR *sl = n && n < (DWORD)cap ? wcsrchr(out, L'\\') : NULL;
    if (sl && (sl - out) + 6 < cap)
        lstrcpyW(sl + 1, L"dict");
    else if (cap > 0)
        out[0] = 0;
}

bool dict_is_disabled(const WCHAR *disabled_list, const WCHAR *id)
{
    if (!disabled_list || !*disabled_list || !id || !*id)
        return false;
    for (const WCHAR *s = disabled_list, *e; *s; s = *e ? e + 1 : e) {
        while (*s == L' ') s++;
        for (e = s; *e && *e != L'|'; e++) {}
        int len = (int)(e - s);
        while (len > 0 && s[len - 1] == L' ') len--;
        if (len > 0 && CompareStringOrdinal(s, len, id, -1, TRUE) == CSTR_EQUAL)
            return true;
    }
    return false;
}

void dict_set_disabled(WCHAR *disabled_list, int cap, const WCHAR *id, bool disabled)
{
    if (!disabled_list || cap <= 0 || !id || !*id)
        return;
    Str out = {0};
    bool found = false;
    for (const WCHAR *s = disabled_list, *e; *s; s = *e ? e + 1 : e) {
        while (*s == L' ') s++;
        for (e = s; *e && *e != L'|'; e++) {}
        int len = (int)(e - s);
        while (len > 0 && s[len - 1] == L' ') len--;
        if (len <= 0)
            continue;
        if (CompareStringOrdinal(s, len, id, -1, TRUE) == CSTR_EQUAL) {
            found = true;
            if (!disabled) continue; /* remove */
        }
        if (out.n) str_add(&out, L"|");
        str_addn(&out, s, len);
    }
    if (disabled && !found) {
        if (out.n) str_add(&out, L"|");
        str_add(&out, id);
    }
    lstrcpynW(disabled_list, out.p ? out.p : L"", cap);
    str_free(&out);
}

/* ---- SLDICT v1 header validation ------------------------------------------------- */

static bool sldict_validate(const uint8_t *base, uint64_t fsize, const SlDictHeader **out_hdr)
{
    if (fsize < sizeof(SlDictHeader))
        return false;
    const SlDictHeader *h = (const SlDictHeader *)base;
    if (h->magic != SLDC_MAGIC || h->version != SLDC_VER)
        return false;
    if ((uint64_t)h->meta_off + h->meta_len > fsize)
        return false;
    if ((uint64_t)h->index_off + (uint64_t)h->entry_count * sizeof(SlDictIndex) > fsize)
        return false;
    if ((uint64_t)h->keys_off + h->keys_len > fsize)
        return false;
    if (h->entry_count > 0 && (h->keys_len == 0 || base[h->keys_off + h->keys_len - 1] != 0))
        return false;
    if ((uint64_t)h->blocks_off + (uint64_t)h->block_count * sizeof(SlDictBlock) > fsize)
        return false;
    if ((uint64_t)h->data_off + h->data_len > fsize)
        return false;
    if (out_hdr)
        *out_hdr = h;
    return true;
}

/* ---- Open dictionary pack (SLDICT or TSV) ---------------------------------------- */

typedef struct {
    DictPackInfo info;
    /* Memory-mapped file */
    HANDLE file_h;
    HANDLE map_h;
    const uint8_t *view;
    uint64_t fsize;
    /* SLDICT pointers (if !info.is_tsv) */
    const SlDictHeader *hdr;
    const SlDictIndex *index;
    const char *keys;
    const SlDictBlock *blocks;
    const uint8_t *data;
    /* 1-block inflate cache */
    uint32_t cache_blk;
    uint8_t *cache_buf;
    uint32_t cache_len;
    bool cache_valid;
    /* TSV support (if info.is_tsv) */
    char *tsv_buf;
    size_t tsv_len;
} OpenPack;

struct DictEngine {
    OpenPack *packs;
    int count;
};

static void open_pack_close(OpenPack *p)
{
    mem_free(p->cache_buf);
    mem_free(p->tsv_buf);
    if (p->view) UnmapViewOfFile(p->view);
    if (p->map_h) CloseHandle(p->map_h);
    if (p->file_h && p->file_h != INVALID_HANDLE_VALUE) CloseHandle(p->file_h);
    memset(p, 0, sizeof *p);
}

static void derive_id_from_file(const WCHAR *filename, WCHAR *id, int cap)
{
    lstrcpynW(id, filename, cap);
    WCHAR *dot = wcsrchr(id, L'.');
    if (dot) *dot = 0;
}

static bool open_pack_sldict(const WCHAR *full_path, const WCHAR *file_name, OpenPack *p)
{
    memset(p, 0, sizeof *p);
    p->file_h = CreateFileW(full_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (p->file_h == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(p->file_h, &sz) || sz.QuadPart < (LONGLONG)sizeof(SlDictHeader) || sz.QuadPart > (512LL << 20)) {
        open_pack_close(p);
        return false;
    }
    p->fsize = (uint64_t)sz.QuadPart;
    p->map_h = CreateFileMappingW(p->file_h, NULL, PAGE_READONLY, 0, 0, NULL);
    p->view = p->map_h ? MapViewOfFile(p->map_h, FILE_MAP_READ, 0, 0, 0) : NULL;
    if (!p->view || !sldict_validate(p->view, p->fsize, &p->hdr)) {
        open_pack_close(p);
        return false;
    }
    p->index  = (const SlDictIndex *)(p->view + p->hdr->index_off);
    p->keys   = (const char *)(p->view + p->hdr->keys_off);
    p->blocks = (const SlDictBlock *)(p->view + p->hdr->blocks_off);
    p->data   = p->view + p->hdr->data_off;

    Djs j = {(const char *)(p->view + p->hdr->meta_off), (const char *)(p->view + p->hdr->meta_off + p->hdr->meta_len)};
    parse_pack_json_obj(&j, &p->info);
    if (!p->info.id[0]) derive_id_from_file(file_name, p->info.id, COUNTOF(p->info.id));
    if (!p->info.name[0]) lstrcpynW(p->info.name, p->info.id, COUNTOF(p->info.name));
    if (!p->info.entries) p->info.entries = p->hdr->entry_count;
    lstrcpynW(p->info.file, file_name, COUNTOF(p->info.file));
    p->info.size_bytes = (uint32_t)p->fsize;
    p->info.installed = true;
    p->info.enabled = true;
    return true;
}

static bool open_pack_tsv(const WCHAR *full_path, const WCHAR *file_name, OpenPack *p)
{
    memset(p, 0, sizeof *p);
    HANDLE f = CreateFileW(full_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(f, &sz) || sz.QuadPart <= 0 || sz.QuadPart > (16LL << 20)) {
        CloseHandle(f);
        return false;
    }
    size_t len = (size_t)sz.QuadPart;
    char *buf = mem_alloc(len + 1);
    DWORD got = 0;
    bool ok = buf && ReadFile(f, buf, (DWORD)len, &got, NULL) && got == (DWORD)len;
    CloseHandle(f);
    if (!ok) {
        mem_free(buf);
        return false;
    }
    buf[len] = 0;
    uint32_t lines = 0;
    for (size_t i = 0; i < len; ) {
        size_t e = i;
        while (e < len && buf[e] != '\n') e++;
        if (e > i && buf[i] != '#' && find_ch(buf + i, '\t', e - i))
            lines++;
        i = e < len ? e + 1 : len;
    }
    if (!lines) {
        mem_free(buf);
        return false;
    }
    p->tsv_buf = buf;
    p->tsv_len = len;
    derive_id_from_file(file_name, p->info.id, COUNTOF(p->info.id));
    wsprintfW(p->info.name, L"%s (TSV)", p->info.id);
    lstrcpyW(p->info.src, L"auto");
    lstrcpyW(p->info.dst, L"vi");
    lstrcpyW(p->info.version, L"local");
    lstrcpynW(p->info.file, file_name, COUNTOF(p->info.file));
    lstrcpyW(p->info.source, L"Local TSV");
    lstrcpyW(p->info.license, L"Custom");
    p->info.entries = lines;
    p->info.size_bytes = (uint32_t)len;
    p->info.installed = true;
    p->info.enabled = true;
    p->info.is_tsv = true;
    return true;
}

static bool has_ext_i(const WCHAR *name, const WCHAR *ext)
{
    int nl = lstrlenW(name), el = lstrlenW(ext);
    return nl > el && arg_eq(name + nl - el, ext);
}

static void engine_scan(DictEngine *eng, const WCHAR *disabled_list)
{
    WCHAR dir[MAX_PATH * 2], pat[MAX_PATH * 2], full[MAX_PATH * 2];
    dict_dir(dir, COUNTOF(dir));
    if (!dir[0])
        return;
    wsprintfW(pat, L"%s\\*.*", dir);
    WIN32_FIND_DATAW fd;
    HANDLE fh = FindFirstFileW(pat, &fd);
    if (fh == INVALID_HANDLE_VALUE)
        return;
    int cap = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;
        bool is_sl = has_ext_i(fd.cFileName, L".sldict");
        bool is_tsv = !is_sl && (has_ext_i(fd.cFileName, L".tsv") || has_ext_i(fd.cFileName, L".txt"));
        if (!is_sl && !is_tsv)
            continue;
        if (lstrlenW(dir) + lstrlenW(fd.cFileName) + 2 >= COUNTOF(full))
            continue;
        wsprintfW(full, L"%s\\%s", dir, fd.cFileName);
        OpenPack tmp;
        bool ok = is_sl ? open_pack_sldict(full, fd.cFileName, &tmp) : open_pack_tsv(full, fd.cFileName, &tmp);
        if (!ok)
            continue;
        tmp.info.enabled = !dict_is_disabled(disabled_list, tmp.info.id);
        if (eng->count >= cap) {
            int nc = cap ? cap * 2 : 8;
            OpenPack *np = mem_grow(eng->packs, (size_t)nc * sizeof(OpenPack));
            if (!np) {
                open_pack_close(&tmp);
                break;
            }
            eng->packs = np;
            cap = nc;
        }
        eng->packs[eng->count++] = tmp;
    } while (FindNextFileW(fh, &fd));
    FindClose(fh);
}

int dict_installed_count(void)
{
    WCHAR dir[MAX_PATH * 2], pat[MAX_PATH * 2];
    dict_dir(dir, COUNTOF(dir));
    if (!dir[0])
        return 0;
    wsprintfW(pat, L"%s\\*.*", dir);
    WIN32_FIND_DATAW fd;
    HANDLE fh = FindFirstFileW(pat, &fd);
    if (fh == INVALID_HANDLE_VALUE)
        return 0;
    int n = 0;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
            (has_ext_i(fd.cFileName, L".sldict") || has_ext_i(fd.cFileName, L".tsv") || has_ext_i(fd.cFileName, L".txt")))
            n++;
    } while (FindNextFileW(fh, &fd));
    FindClose(fh);
    return n;
}

DictEngine *dict_open(const WCHAR *disabled_list)
{
    DictEngine *eng = mem_alloc(sizeof *eng);
    if (eng)
        engine_scan(eng, disabled_list);
    return eng;
}

static void engine_clear(DictEngine *eng)
{
    for (int i = 0; i < eng->count; i++)
        open_pack_close(&eng->packs[i]);
    mem_free(eng->packs);
    eng->packs = NULL;
    eng->count = 0;
}

void dict_close(DictEngine *eng)
{
    if (!eng)
        return;
    engine_clear(eng);
    mem_free(eng);
}

void dict_reload(DictEngine *eng, const WCHAR *disabled_list)
{
    if (!eng)
        return;
    engine_clear(eng);
    engine_scan(eng, disabled_list);
}

int dict_pack_count(const DictEngine *eng) { return eng ? eng->count : 0; }
const DictPackInfo *dict_pack_at(const DictEngine *eng, int i)
{
    return eng && i >= 0 && i < eng->count ? &eng->packs[i].info : NULL;
}

/* ---- Lookup & Prefix Suggest inside one OpenPack --------------------------------- */

static bool pack_decode_block(OpenPack *p, uint32_t bidx)
{
    if (p->cache_valid && p->cache_blk == bidx)
        return true;
    if (bidx >= p->hdr->block_count)
        return false;
    const SlDictBlock *b = &p->blocks[bidx];
    if (b->comp_off + b->comp_len > p->hdr->data_len || b->raw_len == 0 || b->raw_len > (2u << 20))
        return false;
    uint8_t *buf = mem_alloc(b->raw_len + 1);
    if (!buf)
        return false;
    const uint8_t *src = p->data + b->comp_off;
    bool ok;
    if (p->hdr->flags & SLDC_FLAG_DEFLATE) {
        ok = util_inflate(src, b->comp_len, buf, b->raw_len);
    } else {
        ok = b->comp_len == b->raw_len;
        if (ok) memcpy(buf, src, b->raw_len);
    }
    if (!ok) {
        mem_free(buf);
        return false;
    }
    buf[b->raw_len] = 0;
    mem_free(p->cache_buf);
    p->cache_buf = buf;
    p->cache_len = b->raw_len;
    p->cache_blk = bidx;
    p->cache_valid = true;
    return true;
}

static bool pack_exact_sldict(OpenPack *p, const char *key_u8, Str *out)
{
    uint32_t lo = 0, hi = p->hdr->entry_count;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        uint32_t koff = p->index[mid].key_off;
        if (koff >= p->hdr->keys_len)
            return false;
        int c = cmp_u8(p->keys + koff, key_u8);
        if (c == 0) {
            const SlDictIndex *e = &p->index[mid];
            if (!pack_decode_block(p, e->block_idx))
                return false;
            if ((uint64_t)e->def_off + e->def_len > p->cache_len)
                return false;
            str_add_utf8_crlf(out, (const char *)(p->cache_buf + e->def_off), (int)e->def_len);
            return true;
        }
        if (c < 0) lo = mid + 1;
        else       hi = mid;
    }
    return false;
}

static void str_add_tsv_def(Str *out, const char *s, int len)
{
    /* Unescape literal \n sequences inside TSV definition fields */
    char *tmp = mem_alloc((size_t)len + 1);
    if (!tmp) return;
    int o = 0;
    for (int i = 0; i < len; i++) {
        if (s[i] == '\\' && i + 1 < len && s[i + 1] == 'n') {
            tmp[o++] = '\n';
            i++;
        } else {
            tmp[o++] = s[i];
        }
    }
    str_add_utf8_crlf(out, tmp, o);
    mem_free(tmp);
}

static bool pack_exact_tsv(OpenPack *p, const char *key_u8, Str *out)
{
    int klen = lstrlenA(key_u8);
    if (!klen) return false;
    bool found = false;
    for (size_t i = 0; i < p->tsv_len; ) {
        size_t e = i;
        while (e < p->tsv_len && p->tsv_buf[e] != '\n') e++;
        size_t le = e;
        if (le > i && p->tsv_buf[le - 1] == '\r') le--;
        if (le > i && p->tsv_buf[i] != '#') {
            const char *line = p->tsv_buf + i;
            const char *tab = find_ch(line, '\t', le - i);
            if (tab) {
                int wlen = (int)(tab - line);
                if (wlen == klen) {
                    /* Normalize ASCII case for comparison */
                    bool eq = true;
                    for (int c = 0; c < klen && eq; c++) {
                        unsigned char a = (unsigned char)line[c];
                        unsigned char b = (unsigned char)key_u8[c];
                        if (a >= 'A' && a <= 'Z') a += 32;
                        if (a != b) eq = false;
                    }
                    if (eq) {
                        if (found) str_add(out, L"\r\n\r\n");
                        str_add_utf8_crlf(out, line, wlen);
                        str_add(out, L"\r\n");
                        const char *rest = tab + 1;
                        int rlen = (int)((line + (le - i)) - rest);
                        const char *tab2 = find_ch(rest, '\t', (size_t)rlen);
                        if (tab2) {
                            int plen = (int)(tab2 - rest);
                            if (plen > 0) {
                                str_add_utf8_crlf(out, rest, plen);
                                str_add(out, L"\r\n");
                            }
                            str_add_tsv_def(out, tab2 + 1, (int)((rest + rlen) - (tab2 + 1)));
                        } else {
                            str_add_tsv_def(out, rest, rlen);
                        }
                        found = true;
                    }
                }
            }
        }
        i = e < p->tsv_len ? e + 1 : p->tsv_len;
    }
    return found;
}

static bool pack_exact(OpenPack *p, const char *key_u8, Str *out)
{
    return p->info.is_tsv ? pack_exact_tsv(p, key_u8, out) : pack_exact_sldict(p, key_u8, out);
}

/* ---- Query normalization & smart morphological fallback -------------------------- */

static bool is_trim_punct(WCHAR c)
{
    return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n' || c == L'.' || c == L',' || c == L';' ||
           c == L':' || c == L'!' || c == L'?' || c == L'(' || c == L')' || c == L'[' || c == L']' ||
           c == L'{' || c == L'}' || c == L'"' || c == L'\'' || c == L'`' || c == L'<' || c == L'>' ||
           c == 0x201C || c == 0x201D || c == 0x2018 || c == 0x2019 || c == 0x3001 || c == 0x3002 ||
           c == 0xFF0C || c == 0xFF0E || c == 0xFF1F || c == 0xFF01;
}

static int normalize_query_w(const WCHAR *in, WCHAR *out, int cap)
{
    if (!in || cap <= 1) {
        if (cap > 0) out[0] = 0;
        return 0;
    }
    int len = lstrlenW(in), a = 0, b = len;
    while (a < b && is_trim_punct(in[a])) a++;
    while (b > a && is_trim_punct(in[b - 1])) b--;
    int o = 0;
    bool prev_sp = false;
    for (int i = a; i < b && o + 1 < cap; i++) {
        WCHAR c = in[i];
        if (c == L' ' || c == L'\t' || c == L'\r' || c == L'\n') {
            if (!prev_sp && o > 0) {
                out[o++] = L' ';
                prev_sp = true;
            }
        } else {
            out[o++] = c;
            prev_sp = false;
        }
    }
    while (o > 0 && out[o - 1] == L' ') o--;
    out[o] = 0;
    if (o > 0)
        CharLowerBuffW(out, (DWORD)o);
    return o;
}

static bool is_cjk(WCHAR c) { return (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF); }
static bool is_hangul(WCHAR c) { return c >= 0xAC00 && c <= 0xD7AF; }

static bool lookup_exact_all(DictEngine *eng, const WCHAR *pack_id, const WCHAR *norm_w, Str *out,
                             WCHAR *matched_pack, int pack_cap, WCHAR *matched_src, int src_cap)
{
    char key_u8[512];
    if (!wide_to_utf8(norm_w, -1, key_u8, COUNTOF(key_u8)))
        return false;
    int hits = 0;
    bool single_pack = pack_id && *pack_id;
    for (int i = 0; i < eng->count; i++) {
        OpenPack *p = &eng->packs[i];
        if (single_pack) {
            if (!arg_eq(p->info.id, pack_id))
                continue;
        } else if (!p->info.enabled) {
            continue;
        }
        Str one = {0};
        if (pack_exact(p, key_u8, &one) && one.n > 0) {
            if (hits > 0)
                str_add(out, L"\r\n\r\n");
            if (!single_pack) {
                str_addf(out, L"\x2501\x2501 %s \x2501\x2501\r\n", p->info.name);
            }
            str_add(out, one.p);
            if (hits == 0) {
                if (matched_pack && pack_cap > 0) lstrcpynW(matched_pack, p->info.name, pack_cap);
                if (matched_src && src_cap > 0) lstrcpynW(matched_src, p->info.src, src_cap);
            }
            hits++;
        }
        str_free(&one);
    }
    return hits > 0;
}

static bool try_en_stem(DictEngine *eng, const WCHAR *pack_id, const WCHAR *w, Str *out,
                        WCHAR *mp, int mpc, WCHAR *ms, int msc)
{
    int n = lstrlenW(w);
    if (n < 3 || n > 64)
        return false;
    for (int i = 0; i < n; i++)
        if (!((w[i] >= L'a' && w[i] <= L'z') || w[i] == L'\'' || w[i] == L'-'))
            return false;
    WCHAR cand[80];
    /* Possessive 's */
    if (n > 2 && w[n - 2] == L'\'' && w[n - 1] == L's') {
        lstrcpynW(cand, w, n - 1);
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
    }
    /* -ies -> -y */
    if (n > 4 && !lstrcmpW(w + n - 3, L"ies")) {
        lstrcpynW(cand, w, n - 2);
        cand[n - 3] = L'y'; cand[n - 2] = 0;
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
    }
    /* -es, -s */
    if (n > 3 && !lstrcmpW(w + n - 2, L"es")) {
        lstrcpynW(cand, w, n - 1);
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
    }
    if (n > 2 && w[n - 1] == L's' && w[n - 2] != L's') {
        lstrcpynW(cand, w, n);
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
    }
    /* -ied -> -y, -ed, -d */
    if (n > 4 && !lstrcmpW(w + n - 3, L"ied")) {
        lstrcpynW(cand, w, n - 2);
        cand[n - 3] = L'y'; cand[n - 2] = 0;
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
    }
    if (n > 4 && !lstrcmpW(w + n - 2, L"ed")) {
        lstrcpynW(cand, w, n - 1); /* -ed */
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
        if (n > 5 && w[n - 3] == w[n - 4]) { /* stopped -> stop */
            lstrcpynW(cand, w, n - 2);
            if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
        }
        lstrcpynW(cand, w, n); /* liked -> like (-d) */
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
    }
    /* -ing */
    if (n > 5 && !lstrcmpW(w + n - 3, L"ing")) {
        lstrcpynW(cand, w, n - 2); /* playing -> play */
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
        lstrcpynW(cand, w, n - 2);
        cand[n - 3] = L'e'; cand[n - 2] = 0; /* making -> make */
        if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
        if (n > 6 && w[n - 4] == w[n - 5]) { /* running -> run */
            lstrcpynW(cand, w, n - 3);
            if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
        }
    }
    /* -er, -est, -ly */
    static const WCHAR *const kSuf[] = {L"est", L"er", L"ly"};
    for (int i = 0; i < COUNTOF(kSuf); i++) {
        int sl = lstrlenW(kSuf[i]);
        if (n > sl + 2 && !lstrcmpW(w + n - sl, kSuf[i])) {
            lstrcpynW(cand, w, n - sl + 1);
            if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
        }
    }
    return false;
}

static bool try_ko_stem(DictEngine *eng, const WCHAR *pack_id, const WCHAR *w, Str *out,
                        WCHAR *mp, int mpc, WCHAR *ms, int msc)
{
    int n = lstrlenW(w);
    if (n < 2 || n > 32 || !is_hangul(w[0]))
        return false;
    static const WCHAR *const kParticles[] = {
        L"에서는", L"에서도", L"에게는", L"입니다", L"합니다", L"했어요", L"이에요", L"예요",
        L"에서", L"에게", L"으로", L"부터", L"까지", L"처럼", L"보다", L"하고", L"해요",
        L"은", L"는", L"이", L"가", L"을", L"를", L"에", L"의", L"도", L"로", L"와", L"과", L"만"
    };
    WCHAR cand[48];
    for (int i = 0; i < COUNTOF(kParticles); i++) {
        int sl = lstrlenW(kParticles[i]);
        if (n > sl && !lstrcmpW(w + n - sl, kParticles[i])) {
            lstrcpynW(cand, w, n - sl + 1);
            if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
            /* Verb/adj stem + 다 or 하다 */
            int cl = lstrlenW(cand);
            if (cl + 2 < COUNTOF(cand)) {
                cand[cl] = 0xB2E4; cand[cl + 1] = 0; /* 다 */
                if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
                cand[cl] = 0xD558; cand[cl + 1] = 0xB2E4; cand[cl + 2] = 0; /* 하다 */
                if (lookup_exact_all(eng, pack_id, cand, out, mp, mpc, ms, msc)) return true;
            }
        }
    }
    return false;
}

static bool try_zh_breakdown(DictEngine *eng, const WCHAR *pack_id, const WCHAR *w, Str *out,
                             WCHAR *mp, int mpc, WCHAR *ms, int msc)
{
    int n = lstrlenW(w);
    if (n < 2 || n > 10)
        return false;
    for (int i = 0; i < n; i++)
        if (!is_cjk(w[i]))
            return false;
    /* Greedy longest-match segmentation across CJK characters */
    int pos = 0, parts = 0;
    while (pos < n) {
        bool matched = false;
        for (int len = MINI(4, n - pos); len >= 1; len--) {
            WCHAR sub[8];
            lstrcpynW(sub, w + pos, len + 1);
            Str one = {0};
            if (lookup_exact_all(eng, pack_id, sub, &one, parts == 0 ? mp : NULL, mpc, parts == 0 ? ms : NULL, msc)) {
                if (parts > 0) str_add(out, L"\r\n\r\n");
                str_add(out, one.p);
                str_free(&one);
                pos += len;
                parts++;
                matched = true;
                break;
            }
            str_free(&one);
        }
        if (!matched) pos++;
    }
    return parts > 0;
}

bool dict_lookup(DictEngine *eng, const WCHAR *pack_id, const WCHAR *query, Str *out,
                 WCHAR *matched_pack, int pack_cap, WCHAR *matched_src, int src_cap)
{
    if (matched_pack && pack_cap > 0) matched_pack[0] = 0;
    if (matched_src && src_cap > 0) matched_src[0] = 0;
    if (!eng || !eng->count || !query || !*query)
        return false;
    WCHAR norm[256];
    if (!normalize_query_w(query, norm, COUNTOF(norm)))
        return false;
    if (lookup_exact_all(eng, pack_id, norm, out, matched_pack, pack_cap, matched_src, src_cap))
        return true;
    if (try_en_stem(eng, pack_id, norm, out, matched_pack, pack_cap, matched_src, src_cap))
        return true;
    if (try_ko_stem(eng, pack_id, norm, out, matched_pack, pack_cap, matched_src, src_cap))
        return true;
    if (try_zh_breakdown(eng, pack_id, norm, out, matched_pack, pack_cap, matched_src, src_cap))
        return true;
    return false;
}

/* ---- Prefix Autocomplete Suggest ------------------------------------------------- */

int dict_suggest(DictEngine *eng, const WCHAR *pack_id, const WCHAR *prefix, int max_items,
                 void (*cb)(const WCHAR *word, void *ctx), void *ctx)
{
    if (!eng || !eng->count || !cb || max_items <= 0)
        return 0;
    WCHAR norm[128];
    int nlen = normalize_query_w(prefix ? prefix : L"", norm, COUNTOF(norm));
    char pre_u8[256];
    int plen = nlen ? wide_to_utf8(norm, -1, pre_u8, COUNTOF(pre_u8)) : 0;
    pre_u8[plen] = 0;

    bool single_pack = pack_id && *pack_id;
    int emitted = 0;
    WCHAR seen[64][96];
    int nseen = 0;
    int cap_seen = MINI(max_items, COUNTOF(seen));

    for (int i = 0; i < eng->count && emitted < max_items; i++) {
        OpenPack *p = &eng->packs[i];
        if (single_pack) {
            if (!arg_eq(p->info.id, pack_id)) continue;
        } else if (!p->info.enabled) {
            continue;
        }
        if (p->info.is_tsv) {
            for (size_t pos = 0; pos < p->tsv_len && emitted < max_items; ) {
                size_t e = pos;
                while (e < p->tsv_len && p->tsv_buf[e] != '\n') e++;
                if (e > pos && p->tsv_buf[pos] != '#') {
                    const char *tab = find_ch(p->tsv_buf + pos, '\t', e - pos);
                    if (tab && (int)(tab - (p->tsv_buf + pos)) >= plen) {
                        int wl = (int)(tab - (p->tsv_buf + pos));
                        WCHAR w[96];
                        utf8_to_wide(p->tsv_buf + pos, wl, w, COUNTOF(w));
                        WCHAR lw[96];
                        lstrcpynW(lw, w, COUNTOF(lw));
                        CharLowerBuffW(lw, (DWORD)lstrlenW(lw));
                        if (!nlen || !wcsncmp(lw, norm, (size_t)nlen)) {
                            bool dup = false;
                            for (int s = 0; s < nseen; s++)
                                if (arg_eq(seen[s], w)) { dup = true; break; }
                            if (!dup) {
                                if (nseen < cap_seen) lstrcpynW(seen[nseen++], w, 96);
                                cb(w, ctx);
                                emitted++;
                            }
                        }
                    }
                }
                pos = e < p->tsv_len ? e + 1 : p->tsv_len;
            }
            continue;
        }
        /* Binary search lower bound in sorted SlDictIndex */
        uint32_t lo = 0, hi = p->hdr->entry_count;
        if (plen > 0) {
            while (lo < hi) {
                uint32_t mid = lo + (hi - lo) / 2;
                uint32_t koff = p->index[mid].key_off;
                if (koff >= p->hdr->keys_len) { lo = hi; break; }
                if (cmp_u8(p->keys + koff, pre_u8) < 0) lo = mid + 1;
                else hi = mid;
            }
        }
        int per_pack = single_pack ? max_items : MAXI(12, max_items / MAXI(1, eng->count) + 8);
        int took = 0;
        for (uint32_t idx = lo; idx < p->hdr->entry_count && emitted < max_items && took < per_pack; idx++) {
            uint32_t koff = p->index[idx].key_off;
            if (koff >= p->hdr->keys_len) break;
            const char *k = p->keys + koff;
            if (plen > 0 && !starts_with_u8(k, pre_u8, plen))
                break;
            WCHAR w[96];
            utf8_to_wide(k, lstrlenA(k), w, COUNTOF(w));
            bool dup = false;
            for (int s = 0; s < nseen; s++)
                if (arg_eq(seen[s], w)) { dup = true; break; }
            if (!dup) {
                if (nseen < cap_seen) lstrcpynW(seen[nseen++], w, 96);
                cb(w, ctx);
                emitted++;
                took++;
            }
        }
    }
    return emitted;
}

/* ---- Plugin Store: URL parsing, Registry Fetch, Download + SHA-256, Import ------ */

static bool parse_https_url(const WCHAR *url, WCHAR *host, int hcap, WCHAR *path, int pcap)
{
    if (!url) return false;
    const WCHAR *p = url;
    if (!wcsncmp(p, L"https://", 8)) p += 8;
    else if (!wcsncmp(p, L"http://", 7)) p += 7;
    else return false;
    const WCHAR *sl = wcschr(p, L'/');
    if (!sl || sl == p) return false;
    int hl = (int)(sl - p);
    if (hl >= hcap || lstrlenW(sl) >= pcap) return false;
    lstrcpynW(host, p, hl + 1);
    lstrcpynW(path, sl, pcap);
    return true;
}

typedef struct {
    uint8_t *buf;
    size_t len, cap;
    size_t limit;
    volatile LONG *cancel;
    uint32_t expected;
    void (*progress)(int, void *);
    void *ctx;
    int last_pct;
} MemSink;

static bool mem_sink_cb(const void *data, DWORD n, void *ctx)
{
    MemSink *s = ctx;
    if (s->cancel && *s->cancel)
        return false;
    if (s->len + n > s->limit)
        return false;
    if (s->len + n + 1 > s->cap) {
        size_t nc = s->cap ? s->cap * 2 : 65536;
        while (nc < s->len + n + 1) nc *= 2;
        if (nc > s->limit + 1) nc = s->limit + 1;
        uint8_t *nb = mem_grow(s->buf, nc);
        if (!nb) return false;
        s->buf = nb;
        s->cap = nc;
    }
    memcpy(s->buf + s->len, data, n);
    s->len += n;
    s->buf[s->len] = 0;
    if (s->progress && s->expected > 0) {
        int pct = (int)((uint64_t)s->len * 100 / s->expected);
        if (pct > 100) pct = 100;
        if (pct != s->last_pct) {
            s->last_pct = pct;
            s->progress(pct, s->ctx);
        }
    }
    return true;
}

static uint8_t *read_whole_file(const WCHAR *path, size_t max_bytes, size_t *out_len)
{
    *out_len = 0;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return NULL;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(f, &sz) || sz.QuadPart <= 0 || (uint64_t)sz.QuadPart > max_bytes) {
        CloseHandle(f);
        return NULL;
    }
    uint8_t *buf = mem_alloc((size_t)sz.QuadPart + 1);
    DWORD got = 0;
    bool ok = buf && ReadFile(f, buf, (DWORD)sz.QuadPart, &got, NULL) && got == (DWORD)sz.QuadPart;
    CloseHandle(f);
    if (!ok) {
        mem_free(buf);
        return NULL;
    }
    buf[got] = 0;
    *out_len = got;
    return buf;
}

/* Look for local dict-store\registry.json next to exe or its parent (dev / offline bundle). */
static bool find_local_store(WCHAR *reg_path, int rcap, WCHAR *store_dir, int scap)
{
    WCHAR exe[MAX_PATH], base[MAX_PATH];
    if (!GetModuleFileNameW(NULL, exe, COUNTOF(exe)))
        return false;
    WCHAR *sl = wcsrchr(exe, L'\\');
    if (!sl) return false;
    *sl = 0;
    /* Check <exe_dir>\dict-store\registry.json then <exe_dir>\..\dict-store\registry.json */
    for (int up = 0; up < 2; up++) {
        lstrcpynW(base, exe, COUNTOF(base));
        if (up == 1) {
            WCHAR *p = wcsrchr(base, L'\\');
            if (!p) break;
            *p = 0;
        }
        wsprintfW(store_dir, L"%s\\dict-store", base);
        wsprintfW(reg_path, L"%s\\registry.json", store_dir);
        if (GetFileAttributesW(reg_path) != INVALID_FILE_ATTRIBUTES)
            return true;
    }
    reg_path[0] = store_dir[0] = 0;
    return false;
}

static bool parse_registry_json(const char *data, size_t len, DictStoreList *out)
{
    Djs j = {data, data + len};
    djs_ws(&j);
    if (j.p >= j.end || *j.p != '{')
        return false;
    j.p++;
    int cap = 0;
    while (j.p < j.end) {
        djs_ws(&j);
        if (*j.p == '}') { j.p++; break; }
        WCHAR key[48];
        if (!djs_str(&j, key, COUNTOF(key))) return false;
        djs_ws(&j);
        if (j.p >= j.end || *j.p != ':') return false;
        j.p++;
        djs_ws(&j);
        if (arg_eq(key, L"plugins") && j.p < j.end && *j.p == '[') {
            j.p++;
            djs_ws(&j);
            while (j.p < j.end && *j.p != ']') {
                DictPackInfo item;
                memset(&item, 0, sizeof item);
                if (!parse_pack_json_obj(&j, &item))
                    return false;
                if (item.id[0] && item.file[0]) {
                    if (out->count >= cap) {
                        int nc = cap ? cap * 2 : 8;
                        DictPackInfo *ni = mem_grow(out->items, (size_t)nc * sizeof(DictPackInfo));
                        if (!ni) return false;
                        out->items = ni;
                        cap = nc;
                    }
                    out->items[out->count++] = item;
                }
                djs_ws(&j);
                if (j.p < j.end && *j.p == ',') j.p++;
                djs_ws(&j);
            }
            if (j.p < j.end && *j.p == ']') j.p++;
        } else {
            if (!djs_skip(&j)) return false;
        }
        djs_ws(&j);
        if (j.p < j.end && *j.p == ',') j.p++;
    }
    return true;
}

bool dict_store_fetch(const WCHAR *repo_url, const WCHAR *disabled_list, DictStoreList *out)
{
    memset(out, 0, sizeof *out);
    const WCHAR *url = (repo_url && *repo_url) ? repo_url : DICT_DEFAULT_REPO;

    uint8_t *json_buf = NULL;
    size_t json_len = 0;

    WCHAR host[128], path[384];
    if (parse_https_url(url, host, COUNTOF(host), path, COUNTOF(path))) {
        MemSink sink = {0};
        sink.limit = 1u << 20;
        DWORD status = 0;
        if (http_fetch(host, path, NULL, &status, mem_sink_cb, &sink) && status == 200 && sink.len > 0) {
            json_buf = sink.buf;
            json_len = sink.len;
        } else {
            mem_free(sink.buf);
        }
    } else if (url[0] && GetFileAttributesW(url) != INVALID_FILE_ATTRIBUTES) {
        /* Custom local file path in dict_repo_url */
        json_buf = read_whole_file(url, 1u << 20, &json_len);
        if (json_buf) {
            out->from_local_store = true;
            lstrcpynW(out->local_store_dir, url, COUNTOF(out->local_store_dir));
            WCHAR *sl = wcsrchr(out->local_store_dir, L'\\');
            if (sl) *sl = 0;
        }
    }

    /* Graceful fallback to local dict-store/registry.json when offline or unpublished */
    if (!json_buf) {
        WCHAR local_reg[MAX_PATH], local_dir[MAX_PATH];
        if (find_local_store(local_reg, COUNTOF(local_reg), local_dir, COUNTOF(local_dir))) {
            json_buf = read_whole_file(local_reg, 1u << 20, &json_len);
            if (json_buf) {
                out->from_local_store = true;
                lstrcpynW(out->local_store_dir, local_dir, COUNTOF(out->local_store_dir));
            }
        }
    }

    bool fetched_ok = false;
    if (json_buf) {
        fetched_ok = parse_registry_json((const char *)json_buf, json_len, out);
        mem_free(json_buf);
    }

    /* Merge currently installed local packs from dict\ */
    DictEngine *eng = dict_open(disabled_list);
    if (eng) {
        for (int i = 0; i < eng->count; i++) {
            const DictPackInfo *loc = &eng->packs[i].info;
            int found = -1;
            for (int k = 0; k < out->count; k++) {
                if (arg_eq(out->items[k].id, loc->id) || arg_eq(out->items[k].file, loc->file)) {
                    found = k;
                    break;
                }
            }
            if (found >= 0) {
                DictPackInfo *r = &out->items[found];
                r->installed = true;
                r->enabled = loc->enabled;
                if (r->version[0] && loc->version[0] && version_cmp(r->version, loc->version) > 0)
                    r->has_update = true;
            } else {
                DictPackInfo *ni = mem_grow(out->items, (size_t)(out->count + 1) * sizeof(DictPackInfo));
                if (ni) {
                    out->items = ni;
                    out->items[out->count] = *loc;
                    out->items[out->count].local_only = true;
                    out->count++;
                }
            }
        }
        dict_close(eng);
    }
    return fetched_ok;
}

void dict_store_free(DictStoreList *list)
{
    if (!list) return;
    mem_free(list->items);
    memset(list, 0, sizeof *list);
}

static bool safe_filename(const WCHAR *name)
{
    if (!name || !*name || name[0] == L'.')
        return false;
    for (const WCHAR *p = name; *p; p++)
        if (*p == L'\\' || *p == L'/' || *p == L':' || *p == L'*' || *p == L'?' || *p == L'"' || *p == L'<' ||
            *p == L'>' || *p == L'|')
            return false;
    return true;
}

static bool sha256_matches_hex(const uint8_t sha[32], const WCHAR *hex)
{
    if (!hex || lstrlenW(hex) != 64)
        return false;
    for (int i = 0; i < 32; i++) {
        int hi = djs_hex((char)hex[i * 2]), lo = djs_hex((char)hex[i * 2 + 1]);
        if (hi < 0 || lo < 0 || sha[i] != (uint8_t)((hi << 4) | lo))
            return false;
    }
    return true;
}

static bool write_dict_atomic(const WCHAR *file_name, const uint8_t *data, size_t len)
{
    WCHAR dir[MAX_PATH * 2], path[MAX_PATH * 2], tmp[MAX_PATH * 2];
    dict_dir(dir, COUNTOF(dir));
    if (!dir[0] || (!CreateDirectoryW(dir, NULL) && GetLastError() != ERROR_ALREADY_EXISTS))
        return false;
    if (lstrlenW(dir) + lstrlenW(file_name) + 8 >= COUNTOF(path))
        return false;
    wsprintfW(path, L"%s\\%s", dir, file_name);
    wsprintfW(tmp, L"%s\\%s.part", dir, file_name);
    HANDLE f = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    bool ok = true;
    size_t off = 0;
    while (off < len && ok) {
        DWORD chunk = (DWORD)MINI((size_t)(1u << 20), len - off), wrote = 0;
        ok = WriteFile(f, data + off, chunk, &wrote, NULL) && wrote == chunk;
        off += chunk;
    }
    CloseHandle(f);
    if (!ok || !MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp);
        return false;
    }
    return true;
}

int dict_store_install(const DictPackInfo *item, const WCHAR *local_store_dir, volatile LONG *cancel,
                       void (*progress)(int percent, void *ctx), void *ctx)
{
    if (!item || !safe_filename(item->file))
        return DICT_GET_CHECK;

    uint8_t *buf = NULL;
    size_t len = 0;

    /* Try HTTPS download first unless local_store_dir has the pack right next to us */
    bool tried_local = false;
    if (local_store_dir && local_store_dir[0]) {
        WCHAR lp[MAX_PATH * 2];
        wsprintfW(lp, L"%s\\packs\\%s", local_store_dir, item->file);
        if (GetFileAttributesW(lp) != INVALID_FILE_ATTRIBUTES) {
            tried_local = true;
            if (progress) progress(25, ctx);
            buf = read_whole_file(lp, 128u << 20, &len);
            if (progress && buf) progress(90, ctx);
        }
    }

    if (!buf && !tried_local) {
        WCHAR host[128], path[384];
        if (!parse_https_url(item->url, host, COUNTOF(host), path, COUNTOF(path)))
            return DICT_GET_NET;
        MemSink sink = {0};
        sink.limit = 128u << 20;
        sink.cancel = cancel;
        sink.expected = item->size_bytes;
        sink.progress = progress;
        sink.ctx = ctx;
        sink.last_pct = -1;
        DWORD status = 0;
        bool ok = http_fetch(host, path, NULL, &status, mem_sink_cb, &sink) && status == 200 && sink.len > 0;
        if (cancel && *cancel) {
            mem_free(sink.buf);
            return DICT_GET_CANCEL;
        }
        if (!ok) {
            mem_free(sink.buf);
            return DICT_GET_NET;
        }
        buf = sink.buf;
        len = sink.len;
    }

    if (!buf || len == 0)
        return DICT_GET_NET;

    /* Verify size, SHA-256 digest, and SLDICT v1 header structure before touching disk */
    if (item->size_bytes > 0 && len != item->size_bytes) {
        mem_free(buf);
        return DICT_GET_CHECK;
    }
    if (item->sha256[0]) {
        uint8_t sha[32];
        util_sha256(buf, len, sha);
        if (!sha256_matches_hex(sha, item->sha256)) {
            mem_free(buf);
            return DICT_GET_CHECK;
        }
    }
    if (has_ext_i(item->file, L".sldict") && !sldict_validate(buf, len, NULL)) {
        mem_free(buf);
        return DICT_GET_CHECK;
    }
    if (progress) progress(100, ctx);

    bool wrote = write_dict_atomic(item->file, buf, len);
    mem_free(buf);
    return wrote ? DICT_GET_OK : DICT_GET_WRITE;
}

int dict_import_file(const WCHAR *src_path)
{
    if (!src_path || !*src_path)
        return DICT_GET_FORMAT;
    const WCHAR *name = wcsrchr(src_path, L'\\');
    name = name ? name + 1 : src_path;
    if (!safe_filename(name))
        return DICT_GET_FORMAT;
    bool is_sl = has_ext_i(name, L".sldict");
    bool is_tsv = !is_sl && (has_ext_i(name, L".tsv") || has_ext_i(name, L".txt"));
    if (!is_sl && !is_tsv)
        return DICT_GET_FORMAT;
    size_t len = 0;
    uint8_t *buf = read_whole_file(src_path, is_sl ? (128u << 20) : (16u << 20), &len);
    if (!buf)
        return DICT_GET_FORMAT;
    if (is_sl && !sldict_validate(buf, len, NULL)) {
        mem_free(buf);
        return DICT_GET_FORMAT;
    }
    if (is_tsv && !find_ch((const char *)buf, '\t', len)) {
        mem_free(buf);
        return DICT_GET_FORMAT;
    }
    bool ok = write_dict_atomic(name, buf, len);
    mem_free(buf);
    return ok ? DICT_GET_OK : DICT_GET_WRITE;
}

bool dict_remove_file(const WCHAR *file_name)
{
    if (!safe_filename(file_name))
        return false;
    WCHAR dir[MAX_PATH * 2], path[MAX_PATH * 2];
    dict_dir(dir, COUNTOF(dir));
    if (!dir[0] || lstrlenW(dir) + lstrlenW(file_name) + 2 >= COUNTOF(path))
        return false;
    wsprintfW(path, L"%s\\%s", dir, file_name);
    return DeleteFileW(path) || GetLastError() == ERROR_FILE_NOT_FOUND;
}

/* ---- CLI helper (`sniplite.exe --dict-cli`) -------------------------------------- */

static void cli_write_utf8(const WCHAR *w, int wlen)
{
    if (!w || wlen <= 0) return;
    int n = WideCharToMultiByte(CP_UTF8, 0, w, wlen, NULL, 0, NULL, NULL);
    char *u = n > 0 ? mem_alloc((size_t)n) : NULL;
    DWORD wrote = 0;
    if (u) {
        WideCharToMultiByte(CP_UTF8, 0, w, wlen, u, n, NULL, NULL);
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), u, (DWORD)n, &wrote, NULL);
        mem_free(u);
    }
}

static void cli_suggest_cb(const WCHAR *word, void *ctx)
{
    Str *out = ctx;
    str_add(out, word);
    str_add(out, L"\r\n");
}

int dict_cli_run(int argc, WCHAR **argv)
{
    Config cfg;
    config_load(&cfg);
    const WCHAR *pack_id = NULL;
    bool suggest = false;
    bool list_packs = false;
    Str query = {0};
    for (int i = 2; i < argc; i++) {
        if (arg_eq(argv[i], L"--pack") && i + 1 < argc) {
            pack_id = argv[++i];
        } else if (arg_eq(argv[i], L"--suggest")) {
            suggest = true;
        } else if (arg_eq(argv[i], L"--list")) {
            list_packs = true;
        } else {
            if (query.n) str_add(&query, L" ");
            str_add(&query, argv[i]);
        }
    }
    DictEngine *eng = dict_open(cfg.dict_disabled);
    if (!eng) {
        str_free(&query);
        return EXIT_FAIL;
    }
    Str out = {0};
    int rc = EXIT_OK;
    if (list_packs) {
        for (int i = 0; i < dict_pack_count(eng); i++) {
            const DictPackInfo *p = dict_pack_at(eng, i);
            str_addf(&out, L"%s\t%s\t%s->%s\t%lu\t%s\r\n", p->id, p->name, p->src, p->dst,
                     (unsigned long)p->entries, p->enabled ? L"on" : L"off");
        }
    } else if (!query.n) {
        rc = EXIT_USAGE;
    } else if (suggest) {
        dict_suggest(eng, pack_id, query.p, 30, cli_suggest_cb, &out);
    } else {
        if (!dict_lookup(eng, pack_id, query.p, &out, NULL, 0, NULL, 0))
            rc = EXIT_NOTHING;
        else
            str_add(&out, L"\r\n");
    }
    if (out.n)
        cli_write_utf8(out.p, out.n);
    str_free(&out);
    str_free(&query);
    dict_close(eng);
    return rc;
}
