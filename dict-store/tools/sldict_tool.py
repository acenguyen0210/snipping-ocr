#!/usr/bin/env python3
"""SLDICT v1 binary dictionary packer, inspector, and lookup CLI for sniplite.

Binary layout (Little-Endian):
  Header (64 bytes):
    magic[4]       = b"SLDC"
    version        = 1
    flags          = 1 (bit0: raw RFC 1951 deflate blocks)
    entry_count    = N
    block_count    = B
    meta_off       = offset to metadata JSON (UTF-8)
    meta_len       = byte length of metadata JSON
    index_off      = offset to SlDictIndex[N] (16B each, sorted by UTF-8 key bytes)
    keys_off       = offset to UTF-8 NUL-terminated normalized keys pool
    keys_len       = byte length of keys pool
    blocks_off     = offset to SlDictBlock[B] (16B each)
    data_off       = offset to compressed blocks payload
    data_len       = uint64 byte length of compressed blocks payload
    reserved       = uint64 (0)
"""
from __future__ import annotations

import argparse
import bisect
import hashlib
import json
import struct
import sys
import zlib
from pathlib import Path

MAGIC = b"SLDC"
VERSION = 1
FLAG_DEFLATE = 1
HEADER_FMT = "<4sIIIIIIIIIIIQQ"
HEADER_SIZE = struct.calcsize(HEADER_FMT)
INDEX_FMT = "<IIII"
BLOCK_FMT = "<QII"
assert HEADER_SIZE == 64


def norm_key(word: str) -> str:
    return " ".join(word.strip().split()).lower()


def align8(n: int) -> int:
    return (n + 7) & ~7


def deflate_raw(data: bytes, level: int = 9) -> bytes:
    co = zlib.compressobj(level=level, method=zlib.DEFLATED, wbits=-15)
    return co.compress(data) + co.flush()


def inflate_raw(data: bytes) -> bytes:
    return zlib.decompress(data, -15)


def write_sldict(
    out_path: Path,
    meta: dict,
    records: list[tuple[list[str], str]],
    block_target: int = 32768,
) -> dict:
    """Pack records=[(keys_list, formatted_utf8_definition), ...] into an .sldict file.

    Multiple keys (e.g. Simplified + Traditional Chinese) in keys_list share one stored
    definition with zero text duplication.
    """
    # Deduplicate and normalize key -> record_id (if duplicate keys exist, merge definitions)
    key_to_rec: dict[bytes, int] = {}
    rec_texts: list[str] = []

    for keys, body in records:
        body = body.strip()
        if not body:
            continue
        clean_keys: list[bytes] = []
        for k in keys:
            nk = norm_key(k)
            if not nk or len(nk.encode("utf-8")) > 240:
                continue
            kb = nk.encode("utf-8")
            if kb not in clean_keys:
                clean_keys.append(kb)
        if not clean_keys:
            continue

        # Check if primary key already exists
        existing_id = None
        for kb in clean_keys:
            if kb in key_to_rec:
                existing_id = key_to_rec[kb]
                break

        if existing_id is not None:
            if body not in rec_texts[existing_id]:
                rec_texts[existing_id] = rec_texts[existing_id] + "\n\n" + body
            rid = existing_id
        else:
            rid = len(rec_texts)
            rec_texts.append(body)

        for kb in clean_keys:
            key_to_rec.setdefault(kb, rid)

    # Sort index entries by unsigned UTF-8 byte order (matches C strcmp on unsigned char / memcmp)
    sorted_keys = sorted(key_to_rec.keys())

    # Pack definitions in sorted-key order so nearby keys tend to share the same 32KB block
    rec_loc: dict[int, tuple[int, int, int]] = {}  # rid -> (block_idx, def_off, def_len)
    blocks_meta: list[tuple[int, int, int]] = []  # (comp_off, comp_len, raw_len)
    comp_chunks: list[bytes] = []
    comp_cursor = 0
    cur_raw = bytearray()

    def flush_block() -> None:
        nonlocal comp_cursor
        if not cur_raw:
            return
        raw_bytes = bytes(cur_raw)
        comp = deflate_raw(raw_bytes, level=9)
        blocks_meta.append((comp_cursor, len(comp), len(raw_bytes)))
        comp_chunks.append(comp)
        comp_cursor += len(comp)
        cur_raw.clear()

    keys_pool = bytearray()
    index_rows: list[tuple[int, int, int, int]] = []

    for kb in sorted_keys:
        rid = key_to_rec[kb]
        loc = rec_loc.get(rid)
        if loc is None:
            def_bytes = rec_texts[rid].encode("utf-8")
            # Cap extremely long single entry to 48 KB so block <= 64 KB
            if len(def_bytes) > 49152:
                def_bytes = def_bytes[:49152].decode("utf-8", errors="ignore").encode("utf-8")
            if cur_raw and len(cur_raw) + len(def_bytes) > block_target:
                flush_block()
            bidx = len(blocks_meta)
            doff = len(cur_raw)
            cur_raw.extend(def_bytes)
            loc = (bidx, doff, len(def_bytes))
            rec_loc[rid] = loc
            if len(cur_raw) >= block_target:
                flush_block()

        koff = len(keys_pool)
        keys_pool.extend(kb)
        keys_pool.append(0)
        index_rows.append((koff, loc[0], loc[1], loc[2]))

    flush_block()

    meta_out = dict(meta)
    meta_out["entries"] = len(rec_texts)
    meta_out["keys"] = len(index_rows)
    meta_bytes = json.dumps(meta_out, ensure_ascii=False, separators=(",", ":")).encode("utf-8")

    meta_off = HEADER_SIZE
    index_off = align8(meta_off + len(meta_bytes) + 1)
    index_bytes = bytearray(len(index_rows) * 16)
    for i, row in enumerate(index_rows):
        struct.pack_into(INDEX_FMT, index_bytes, i * 16, *row)

    keys_off = align8(index_off + len(index_bytes))
    blocks_off = align8(keys_off + len(keys_pool))
    blocks_bytes = bytearray(len(blocks_meta) * 16)
    for i, bm in enumerate(blocks_meta):
        struct.pack_into(BLOCK_FMT, blocks_bytes, i * 16, *bm)

    data_off = align8(blocks_off + len(blocks_bytes))
    data_len = comp_cursor

    header = struct.pack(
        HEADER_FMT,
        MAGIC,
        VERSION,
        FLAG_DEFLATE,
        len(index_rows),
        len(blocks_meta),
        meta_off,
        len(meta_bytes),
        index_off,
        keys_off,
        len(keys_pool),
        blocks_off,
        data_off,
        data_len,
        0,
    )

    out_path.parent.mkdir(parents=True, exist_ok=True)
    h = hashlib.sha256()
    with out_path.open("wb") as f:
        def wr(b: bytes | bytearray) -> None:
            f.write(b)
            h.update(b)

        def pad_to(target: int) -> None:
            cur = f.tell()
            if target > cur:
                wr(b"\x00" * (target - cur))

        wr(header)
        wr(meta_bytes)
        wr(b"\x00")
        pad_to(index_off)
        wr(index_bytes)
        pad_to(keys_off)
        wr(keys_pool)
        pad_to(blocks_off)
        wr(blocks_bytes)
        pad_to(data_off)
        for chunk in comp_chunks:
            wr(chunk)

    size_bytes = out_path.stat().st_size
    return {
        "file": out_path.name,
        "entries": len(rec_texts),
        "keys": len(index_rows),
        "blocks": len(blocks_meta),
        "size_bytes": size_bytes,
        "sha256": h.hexdigest(),
    }


class SlDictReader:
    def __init__(self, path: Path) -> None:
        self.data = path.read_bytes()
        fields = struct.unpack_from(HEADER_FMT, self.data, 0)
        (
            magic,
            version,
            self.flags,
            self.entry_count,
            self.block_count,
            meta_off,
            meta_len,
            self.index_off,
            self.keys_off,
            self.keys_len,
            self.blocks_off,
            self.data_off,
            self.data_len,
            _,
        ) = fields
        if magic != MAGIC or version != VERSION:
            raise ValueError(f"Invalid SLDICT file: {path}")
        self.meta = json.loads(self.data[meta_off : meta_off + meta_len].decode("utf-8"))

    def _key_at(self, i: int) -> bytes:
        koff = struct.unpack_from("<I", self.data, self.index_off + i * 16)[0]
        start = self.keys_off + koff
        end = self.data.index(0, start)
        return self.data[start:end]

    def lookup(self, word: str) -> str | None:
        target = norm_key(word).encode("utf-8")
        lo, hi = 0, self.entry_count - 1
        while lo <= hi:
            mid = (lo + hi) // 2
            k = self._key_at(mid)
            if k == target:
                _, bidx, doff, dlen = struct.unpack_from(INDEX_FMT, self.data, self.index_off + mid * 16)
                coff, clen, rlen = struct.unpack_from(BLOCK_FMT, self.data, self.blocks_off + bidx * 16)
                comp = self.data[self.data_off + coff : self.data_off + coff + clen]
                raw = inflate_raw(comp) if (self.flags & FLAG_DEFLATE) else comp
                assert len(raw) == rlen
                return raw[doff : doff + dlen].decode("utf-8")
            if k < target:
                lo = mid + 1
            else:
                hi = mid - 1
        return None


def main() -> int:
    ap = argparse.ArgumentParser(description="SLDICT v1 tool for sniplite")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_pack = sub.add_parser("pack-tsv", help="Pack TSV (word<TAB>def or word<TAB>phonetic<TAB>def) to .sldict")
    p_pack.add_argument("input", type=Path)
    p_pack.add_argument("output", type=Path)
    p_pack.add_argument("--id", required=True)
    p_pack.add_argument("--name", required=True)
    p_pack.add_argument("--src", required=True)
    p_pack.add_argument("--dst", default="vi")
    p_pack.add_argument("--version", default="1.0.0")
    p_pack.add_argument("--source", default="Custom")
    p_pack.add_argument("--license", default="Custom")

    p_info = sub.add_parser("info", help="Inspect an .sldict file")
    p_info.add_argument("file", type=Path)

    p_get = sub.add_parser("lookup", help="Look up a word in an .sldict file")
    p_get.add_argument("file", type=Path)
    p_get.add_argument("word")

    args = ap.parse_args()
    if args.cmd == "pack-tsv":
        recs: list[tuple[list[str], str]] = []
        with args.input.open("r", encoding="utf-8") as f:
            for line in f:
                line = line.rstrip("\r\n")
                if not line or line.startswith("#"):
                    continue
                parts = line.split("\t")
                if len(parts) < 2:
                    continue
                word = parts[0].strip()
                if len(parts) >= 3 and parts[1].strip():
                    body = f"{word}\n{parts[1].strip()}\n" + parts[2].replace("\\n", "\n")
                else:
                    body = f"{word}\n" + parts[1].replace("\\n", "\n")
                recs.append(([word], body))
        info = write_sldict(
            args.output,
            {
                "id": args.id,
                "name": args.name,
                "src": args.src,
                "dst": args.dst,
                "version": args.version,
                "source": args.source,
                "license": args.license,
            },
            recs,
        )
        print(json.dumps(info, ensure_ascii=False, indent=2))
        return 0
    if args.cmd == "info":
        r = SlDictReader(args.file)
        print(json.dumps({"meta": r.meta, "keys": r.entry_count, "blocks": r.block_count}, ensure_ascii=False, indent=2))
        return 0
    if args.cmd == "lookup":
        r = SlDictReader(args.file)
        res = r.lookup(args.word)
        if res is None:
            print("Not found", file=sys.stderr)
            return 1
        print(res)
        return 0
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
