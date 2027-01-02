/* Offline dictionary engine (SLDICT v1 memory-mapped + TSV) and Plugin Store manager.
 *
 * Installed plugins live in the "dict" folder next to sniplite.exe (*.sldict, *.tsv).
 * Zero CRT: uses Win32 file mapping, util_inflate (RFC 1951), util_sha256, and http_fetch. */
#pragma once
#include "common.h"

#define DICT_DEFAULT_REPO L"https://raw.githubusercontent.com/acenguyen0210/snipping-ocr/main/dict-store/registry.json"

typedef struct {
    WCHAR id[64];
    WCHAR name[128];
    WCHAR src[16];
    WCHAR dst[16];
    WCHAR version[24];
    WCHAR file[96];
    WCHAR source[160];
    WCHAR license[64];
    WCHAR desc[320];
    WCHAR url[320];
    WCHAR sha256[68];
    uint32_t entries;
    uint32_t size_bytes;
    bool installed;
    bool enabled;
    bool local_only; /* present in dict\ but not listed in registry */
    bool has_update; /* registry version > installed version */
    bool is_tsv;
} DictPackInfo;

typedef struct {
    DictPackInfo *items;
    int count;
    bool from_local_store;
    WCHAR local_store_dir[MAX_PATH];
} DictStoreList;

typedef struct DictEngine DictEngine;

/* Folder "dict" next to sniplite.exe */
void dict_dir(WCHAR *out, int cap);
int dict_installed_count(void);

/* Disabled-ID list helper ("id1|id2") */
bool dict_is_disabled(const WCHAR *disabled_list, const WCHAR *id);
void dict_set_disabled(WCHAR *disabled_list, int cap, const WCHAR *id, bool disabled);

/* Engine lifecycle (used in --translate / --dict helper and --dict-cli) */
DictEngine *dict_open(const WCHAR *disabled_list);
void dict_close(DictEngine *eng);
void dict_reload(DictEngine *eng, const WCHAR *disabled_list);
int dict_pack_count(const DictEngine *eng);
const DictPackInfo *dict_pack_at(const DictEngine *eng, int i);

/* Exact + smart morphological lookup. pack_id = NULL or "" searches all enabled packs.
 * Writes formatted CR-LF UTF-16 text into `out`, optional matched pack name into `matched_pack`,
 * optional source language code into `matched_src` (for TTS). Returns true if found. */
bool dict_lookup(DictEngine *eng, const WCHAR *pack_id, const WCHAR *query, Str *out,
                 WCHAR *matched_pack, int pack_cap, WCHAR *matched_src, int src_cap);

/* Instant prefix autocomplete suggestions (sorted, deduplicated).
 * Calls cb(headword, ctx) up to max_items times. Returns number of suggestions emitted. */
int dict_suggest(DictEngine *eng, const WCHAR *pack_id, const WCHAR *prefix, int max_items,
                 void (*cb)(const WCHAR *word, void *ctx), void *ctx);

/* Plugin Store operations (used in Settings -> Dictionary tab, on worker threads) */
enum { DICT_GET_OK = 0, DICT_GET_NET, DICT_GET_CHECK, DICT_GET_WRITE, DICT_GET_CANCEL, DICT_GET_FORMAT };

/* Fetches registry.json (from repo_url or local dict-store fallback) and merges with installed packs. */
bool dict_store_fetch(const WCHAR *repo_url, const WCHAR *disabled_list, DictStoreList *out);
void dict_store_free(DictStoreList *list);

/* Download / install a plugin from the registry (verifying SHA-256 + SLDICT header). Blocking. */
int dict_store_install(const DictPackInfo *item, const WCHAR *local_store_dir, volatile LONG *cancel,
                       void (*progress)(int percent, void *ctx), void *ctx);

/* Import a local .sldict or .tsv file into dict\. Validates format before copying. */
int dict_import_file(const WCHAR *src_path);

/* Delete an installed plugin file from dict\. */
bool dict_remove_file(const WCHAR *file_name);

/* CLI helper: `sniplite.exe --dict-cli [--pack <id>] [--suggest] <word>` */
int dict_cli_run(int argc, WCHAR **argv);
