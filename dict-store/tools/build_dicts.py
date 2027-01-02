#!/usr/bin/env python3
"""Reproducible builder for the sniplite Dictionary Plugin Store.

Downloads (or reads cached) trusted open-source dictionary datasets, normalizes
and formats them into memory-mapped compressed SLDICT v1 packs (.sldict),
computes SHA-256 digests, and writes dict-store/registry.json.

Sources:
  1. EN-VI: skypediacode/english-vietnamese-dictionary (CC BY-SA 4.0)
            (compiled from MinhQND Dictionary, Ho Ngoc Duc FVDP, Wiktionary, OVDP, ipa-dict)
  2. ZH-VI: ph0ngp/CVDICT (CC BY-SA 4.0, derived from CC-CEDICT)
            + ph0ngp/hanviet-pinyin-wordlist (MIT, Sino-Vietnamese readings)
  3. KO-VI: NIKL Korean Learners' Dictionary (KRDict, CC BY-SA 2.0 KR)
            via Lyroxide/yomitan-ko-dic release 2.0.0
"""
from __future__ import annotations

import argparse
import ast
import csv
import datetime
import json
import re
import sqlite3
import sys
import urllib.request
import zipfile
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sldict_tool import write_sldict  # noqa: E402

REPO_BASE_URL = "https://raw.githubusercontent.com/acenguyen0210/snipping-ocr/main/dict-store"

SOURCES = {
    "dictionary_en_vi.db": "https://raw.githubusercontent.com/skypediacode/english-vietnamese-dictionary/main/dictionary_en_vi.db",
    "CVDICT.u8": "https://raw.githubusercontent.com/ph0ngp/CVDICT/main/CVDICT.u8",
    "hanviet.csv": "https://raw.githubusercontent.com/ph0ngp/hanviet-pinyin-wordlist/main/hanviet.csv",
    "ko-vi-krdict-full.zip": "https://github.com/Lyroxide/yomitan-ko-dic/releases/download/2.0.0/KO-VI.KRDICT.261203.zip",
}

EN_POS_MAP = {
    "N": "Danh từ",
    "noun": "Danh từ",
    "V": "Động từ",
    "verb": "Động từ",
    "A": "Tính từ",
    "adj": "Tính từ",
    "D": "Trạng từ",
    "adv": "Trạng từ",
    "P": "Đại từ",
    "pron": "Đại từ",
    "E": "Giới từ",
    "C": "Liên từ",
    "O": "Thán từ",
    "M": "Số từ",
    "S": "Thành ngữ",
    "idiom": "Thành ngữ",
    "phrase": "Cụm từ",
    "Z": "Phụ tố",
    "prefix": "Tiền tố",
    "abbrev": "Viết tắt",
    "name": "Tên riêng",
    "X": "Khác",
}

PINYIN_TONES = {
    "a": "āáǎàa",
    "e": "ēéěèe",
    "i": "īíǐìi",
    "o": "ōóǒòo",
    "u": "ūúǔùu",
    "ü": "ǖǘǚǜü",
}

SUPERSCRIPTS = str.maketrans("0123456789", "⁰¹²³⁴⁵⁶⁷⁸⁹")


def ensure_file(raw_dir: Path, filename: str) -> Path:
    path = raw_dir / filename
    if path.exists() and path.stat().st_size > 1000:
        return path
    url = SOURCES[filename]
    raw_dir.mkdir(parents=True, exist_ok=True)
    print(f"[download] {filename} <- {url}")
    req = urllib.request.Request(url, headers={"User-Agent": "sniplite-dict-builder/1.0"})
    with urllib.request.urlopen(req, timeout=120) as resp, path.open("wb") as out:
        while chunk := resp.read(65536):
            out.write(chunk)
    return path


def pinyin_syllable_to_mark(syl: str) -> str:
    m = re.match(r"^([A-Za-züÜvV:]+)([1-5])$", syl)
    if not m:
        return syl.replace("u:", "ü").replace("U:", "Ü")
    base, tone_s = m.group(1), m.group(2)
    tone = int(tone_s) - 1
    base = base.replace("u:", "ü").replace("U:", "Ü").replace("v", "ü").replace("V", "Ü")
    if tone == 4:
        return base
    low = base.lower()
    idx = -1
    if "a" in low:
        idx = low.index("a")
    elif "e" in low:
        idx = low.index("e")
    elif "ou" in low:
        idx = low.index("o")
    else:
        for i in range(len(low) - 1, -1, -1):
            if low[i] in PINYIN_TONES:
                idx = i
                break
    if idx < 0:
        return base
    ch = low[idx]
    marked = PINYIN_TONES[ch][tone]
    if base[idx].isupper():
        marked = marked.upper()
    return base[:idx] + marked + base[idx + 1 :]


def format_pinyin(raw_py: str) -> str:
    return " ".join(pinyin_syllable_to_mark(tok) for tok in raw_py.strip().split())


def build_en_vi(raw_dir: Path, packs_dir: Path) -> dict:
    db_path = ensure_file(raw_dir, "dictionary_en_vi.db")
    print("[build] EN-VI from dictionary_en_vi.db ...")
    con = sqlite3.connect(str(db_path))

    # Load pronunciations per word_id
    ipas: dict[int, list[str]] = defaultdict(list)
    for wid, ipa, region in con.execute("SELECT word_id, ipa, region FROM pronunciations"):
        if not ipa:
            continue
        ipa = ipa.strip()
        if not ipa:
            continue
        if region:
            rl = region.lower()
            if "us" in rl or "american" in rl:
                tag = "US "
            elif "uk" in rl or "received" in rl or "british" in rl:
                tag = "UK "
            else:
                tag = ""
        else:
            tag = ""
        entry = f"{tag}{ipa}"
        if entry not in ipas[wid] and len(ipas[wid]) < 2:
            ipas[wid].append(entry)

    # Load definitions grouped by word_id
    defs_by_word: dict[int, dict[str, list[tuple[str, str]]]] = defaultdict(lambda: defaultdict(list))
    cur = con.execute(
        """
        SELECT wd.word_id, d.pos, d.definition, wd.example
        FROM word_definitions wd
        JOIN definitions d ON d.id = wd.definition_id
        ORDER BY wd.word_id, wd.id
        """
    )
    for wid, pos, definition, example in cur:
        if not definition:
            continue
        definition = definition.strip()
        if not definition:
            continue
        pos_vi = EN_POS_MAP.get(pos or "", "Khác")
        ex = (example or "").strip()
        defs_by_word[wid][pos_vi].append((definition, ex))

    records: list[tuple[list[str], str]] = []
    for wid, word in con.execute("SELECT id, word FROM words ORDER BY id"):
        if not word or wid not in defs_by_word:
            continue
        word = word.strip()
        if not word:
            continue
        lines = [word]
        if wid in ipas:
            lines.append(" · ".join(ipas[wid]))
        for pos_vi, items in defs_by_word[wid].items():
            lines.append(f"▸ {pos_vi}")
            seen_defs: set[str] = set()
            count = 0
            for dtext, ex in items:
                if dtext in seen_defs:
                    continue
                seen_defs.add(dtext)
                lines.append(f"  • {dtext}")
                # Keep up to 1 concise example per first 4 senses to stay compact & readable
                if ex and count < 4 and len(ex) <= 140:
                    lines.append(f"    VD: {ex}")
                count += 1
                if count >= 12:
                    break
        records.append(([word], "\n".join(lines)))

    con.close()
    meta = {
        "id": "en-vi",
        "name": "Anh - Việt (FVDP + Wiktionary)",
        "src": "en",
        "dst": "vi",
        "version": "1.0.0",
        "source": "Skypedia / MinhQND / Hồ Ngọc Đức FVDP / Wiktionary / OVDP",
        "license": "CC BY-SA 4.0",
        "description": "Từ điển Anh - Việt đầy đủ hơn 120.000 mục từ kèm phiên âm IPA (UK/US), từ loại, giải nghĩa tiếng Việt và câu ví dụ.",
    }
    stat = write_sldict(packs_dir / "en-vi.sldict", meta, records)
    print(f"  -> en-vi.sldict: {stat['entries']} entries, {stat['size_bytes'] / 1048576:.2f} MB")
    return {**meta, **stat}


def load_hanviet(csv_path: Path) -> tuple[dict[tuple[str, str], str], dict[str, str]]:
    exact: dict[tuple[str, str], str] = {}
    fallback: dict[str, str] = {}
    with csv_path.open("r", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            ch = (row.get("char") or "").strip()
            py = (row.get("pinyin") or "").strip().lower()
            hv_raw = (row.get("hanviet") or "").strip()
            if not ch or not hv_raw:
                continue
            try:
                vals = ast.literal_eval(hv_raw)
                hv = vals[0] if isinstance(vals, list) and vals else str(vals)
            except Exception:
                hv = hv_raw.strip("[]'\" ")
            if not hv:
                continue
            if py:
                exact.setdefault((ch, py), hv)
            fallback.setdefault(ch, hv)
    return exact, fallback


def build_zh_vi(raw_dir: Path, packs_dir: Path) -> dict:
    cv_path = ensure_file(raw_dir, "CVDICT.u8")
    hv_path = ensure_file(raw_dir, "hanviet.csv")
    print("[build] ZH-VI from CVDICT.u8 + hanviet.csv ...")

    hv_exact, hv_fallback = load_hanviet(hv_path)
    line_re = re.compile(r"^(\S+)\s+(\S+)\s+\[([^\]]+)\]\s+/(.+)/\s*$")

    # Group multiple readings of the same (simp, trad) pair
    grouped: dict[tuple[str, str], list[tuple[str, str, list[str]]]] = defaultdict(list)

    with cv_path.open("r", encoding="utf-8") as f:
        for raw in f:
            if not raw or raw.startswith("#"):
                continue
            m = line_re.match(raw.strip())
            if not m:
                continue
            trad, simp, py_raw, defs_raw = m.group(1), m.group(2), m.group(3), m.group(4)
            senses = [s.strip() for s in defs_raw.split("/") if s.strip()]
            if not senses:
                continue
            py_marks = format_pinyin(py_raw)
            py_toks = py_raw.strip().lower().split()

            # Compute Sino-Vietnamese (Hán-Việt) reading
            hv_parts: list[str] = []
            cjk_count = 0
            for i, ch in enumerate(trad):
                if "\u4e00" <= ch <= "\u9fff" or "\u3400" <= ch <= "\u4dbf":
                    cjk_count += 1
                    py_i = py_toks[i] if i < len(py_toks) else ""
                    hv = (
                        hv_exact.get((ch, py_i))
                        or hv_exact.get((simp[i] if i < len(simp) else ch, py_i))
                        or hv_fallback.get(ch)
                        or hv_fallback.get(simp[i] if i < len(simp) else ch)
                    )
                    if hv:
                        hv_parts.append(hv)
            hv_str = " ".join(hv_parts) if cjk_count > 0 and len(hv_parts) == cjk_count else ""
            grouped[(simp, trad)].append((py_marks, hv_str, senses))

    records: list[tuple[list[str], str]] = []
    for (simp, trad), readings in grouped.items():
        head = simp if simp == trad else f"{simp} (Phồn thể: {trad})"
        lines = [head]
        for idx, (py_marks, hv_str, senses) in enumerate(readings):
            if idx > 0:
                lines.append("")
            sub = f"/{py_marks}/"
            if hv_str:
                sub += f" · Hán-Việt: {hv_str.upper()}"
            lines.append(sub)
            for s in senses:
                lines.append(f"  • {s}")
        keys = [simp] if simp == trad else [simp, trad]
        records.append((keys, "\n".join(lines)))

    meta = {
        "id": "zh-vi",
        "name": "Trung - Việt & Hán-Việt (CVDICT)",
        "src": "zh-CN",
        "dst": "vi",
        "version": "1.0.0",
        "source": "CVDICT (CC-CEDICT) + Hanviet Pinyin Wordlist",
        "license": "CC BY-SA 4.0",
        "description": "Từ điển Trung - Việt hơn 122.000 mục từ hỗ trợ cả Giản thể và Phồn thể, kèm phiên âm Pinyin chuẩn dấu thanh và âm Hán-Việt.",
    }
    stat = write_sldict(packs_dir / "zh-vi.sldict", meta, records)
    print(f"  -> zh-vi.sldict: {stat['entries']} entries ({stat['keys']} keys), {stat['size_bytes'] / 1048576:.2f} MB")
    return {**meta, **stat}


def _extract_text(node) -> str:
    if node is None:
        return ""
    if isinstance(node, str):
        return node
    if isinstance(node, list):
        return "".join(_extract_text(x) for x in node)
    if isinstance(node, dict):
        return _extract_text(node.get("content"))
    return ""


def _clean_ws(s: str) -> str:
    return " ".join(s.replace("\u00a0", " ").split())


KO_REL_MAP = {
    "유의어": "Đồng nghĩa",
    "반의어": "Trái nghĩa",
    "비슷한말": "Gần nghĩa",
    "참고어": "Tham khảo",
    "높임말": "Kính ngữ",
    "낮춤말": "Cách nói hạ",
    "준말": "Viết gọn",
    "본말": "Từ gốc",
    "관련어": "Liên quan",
}


def _parse_krdict_entry(sc_content: dict, pos: str) -> str:
    origin = ""
    homonym = ""
    conj = ""
    senses: list[tuple[str, str, str]] = []  # (lemma_vi, def_vi, first_example)
    rels: list[str] = []

    children = sc_content.get("content", [])
    if not isinstance(children, list):
        children = [children]

    def parse_sense_node(node: dict) -> None:
        lemma = ""
        defn = ""
        example = ""
        items = node.get("content", [])
        if not isinstance(items, list):
            items = [items]
        for ch in items:
            if not isinstance(ch, dict):
                continue
            cls = (ch.get("data") or {}).get("class", "")
            if cls == "lemma":
                lemma = _clean_ws(_extract_text(ch))
            elif cls == "def":
                defn = _clean_ws(_extract_text(ch))
            elif cls == "rel":
                rt = _clean_ws(_extract_text(ch))
                for kr_k, vi_k in KO_REL_MAP.items():
                    if rt.startswith(kr_k + " "):
                        rt = vi_k + ": " + rt[len(kr_k) + 1 :]
                        break
                if rt and rt not in rels and len(rels) < 3:
                    rels.append(rt)
            elif cls == "examples" and not example:
                ex_nodes = ch.get("content", [])
                if not isinstance(ex_nodes, list):
                    ex_nodes = [ex_nodes]
                for en in ex_nodes:
                    if not isinstance(en, dict):
                        continue
                    ecls = (en.get("data") or {}).get("class", "")
                    if ecls == "ex-list":
                        lis = en.get("content", [])
                        if isinstance(lis, list) and lis:
                            first = _clean_ws(_extract_text(lis[0]))
                            if first and len(first) <= 130:
                                example = first
                                break
                    elif ecls == "ex-phrases" and not example:
                        ph = _clean_ws(_extract_text(en))
                        first = ph.split("·")[0].strip()
                        if first and len(first) <= 100:
                            example = first
        if lemma or defn:
            senses.append((lemma, defn, example))

    for child in children:
        if not isinstance(child, dict):
            continue
        cls = (child.get("data") or {}).get("class", "")
        if cls == "head":
            for h in (child.get("content") or []):
                if isinstance(h, dict):
                    hcls = (h.get("data") or {}).get("class", "")
                    if hcls == "origin":
                        origin = _clean_ws(_extract_text(h))
                    elif hcls == "homonym":
                        homonym = _clean_ws(_extract_text(h))
        elif cls == "conj":
            conj = _clean_ws(_extract_text(child))
        elif cls == "sense":
            parse_sense_node(child)
        elif cls == "senses":
            for li in (child.get("content") or []):
                if isinstance(li, dict):
                    parse_sense_node(li)

    if not senses:
        return ""

    out: list[str] = []
    hdr_parts = []
    if homonym:
        hdr_parts.append(f"[{homonym}]")
    if pos:
        hdr_parts.append(pos)
    if origin:
        hdr_parts.append(f"({origin})")
    if hdr_parts:
        out.append("▸ " + " ".join(hdr_parts))
    if conj:
        out.append(f"  {conj}")

    for i, (lemma, defn, ex) in enumerate(senses[:8], 1):
        if lemma and defn:
            out.append(f"  {i}. {lemma} — {defn}")
        elif lemma:
            out.append(f"  {i}. {lemma}")
        else:
            out.append(f"  {i}. {defn}")
        if ex and i <= 2:
            out.append(f"     VD: {ex}")
    if rels:
        out.append("  Liên quan: " + " · ".join(rels))
    return "\n".join(out)


def build_ko_vi(raw_dir: Path, packs_dir: Path) -> dict:
    zip_path = ensure_file(raw_dir, "ko-vi-krdict-full.zip")
    print("[build] KO-VI from NIKL KRDict (ko-vi-krdict-full.zip) ...")

    grouped: dict[str, list[str]] = defaultdict(list)
    with zipfile.ZipFile(zip_path) as z:
        bank_files = sorted(n for n in z.namelist() if n.startswith("term_bank_") and n.endswith(".json"))
        for bf in bank_files:
            items = json.loads(z.read(bf).decode("utf-8"))
            for item in items:
                term = _clean_ws(item[0])
                reading = _clean_ws(item[1])
                pos = _clean_ws(item[2])
                defs = item[5]
                # Skip Hanja-keyed alias duplicates (where reading holds the Hangul form)
                if reading:
                    continue
                if not term or not defs:
                    continue
                for d in defs:
                    if isinstance(d, dict) and d.get("type") == "structured-content":
                        formatted = _parse_krdict_entry(d.get("content", {}), pos)
                        if formatted and formatted not in grouped[term]:
                            grouped[term].append(formatted)

    records: list[tuple[list[str], str]] = []
    for term, sections in grouped.items():
        body = term + "\n" + "\n".join(sections[:6])
        records.append(([term], body))

    meta = {
        "id": "ko-vi",
        "name": "Hàn - Việt (Viện Quốc ngữ NIKL KRDict)",
        "src": "ko",
        "dst": "vi",
        "version": "1.0.0",
        "source": "National Institute of Korean Language (KRDict / 한국어기초사전)",
        "license": "CC BY-SA 2.0 KR",
        "description": "Từ điển Hàn - Việt chính thống từ Viện Quốc ngữ Quốc gia Hàn Quốc (NIKL KRDict) với hơn 50.000 mục từ, chữ Hán (Hanja), dạng chia từ, nghĩa tiếng Việt và ví dụ.",
    }
    stat = write_sldict(packs_dir / "ko-vi.sldict", meta, records)
    print(f"  -> ko-vi.sldict: {stat['entries']} entries, {stat['size_bytes'] / 1048576:.2f} MB")
    return {**meta, **stat}


def main() -> int:
    ap = argparse.ArgumentParser(description="Build sniplite dictionary plugin store packs & registry.json")
    ap.add_argument("--raw-dir", type=Path, default=Path(__file__).resolve().parent / ".cache")
    ap.add_argument("--store-dir", type=Path, default=Path(__file__).resolve().parents[1])
    ap.add_argument("--base-url", default=REPO_BASE_URL)
    args = ap.parse_args()

    packs_dir = args.store_dir / "packs"
    packs_dir.mkdir(parents=True, exist_ok=True)

    built = [
        build_en_vi(args.raw_dir, packs_dir),
        build_zh_vi(args.raw_dir, packs_dir),
        build_ko_vi(args.raw_dir, packs_dir),
    ]

    registry = {
        "schema_version": 1,
        "updated_at": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d"),
        "base_url": args.base_url.rstrip("/"),
        "plugins": [
            {
                "id": p["id"],
                "name": p["name"],
                "src": p["src"],
                "dst": p["dst"],
                "version": p["version"],
                "entries": p["entries"],
                "size_bytes": p["size_bytes"],
                "sha256": p["sha256"],
                "file": p["file"],
                "url": f"{args.base_url.rstrip('/')}/packs/{p['file']}",
                "source": p["source"],
                "license": p["license"],
                "description": p["description"],
            }
            for p in built
        ],
    }

    reg_path = args.store_dir / "registry.json"
    reg_path.write_text(json.dumps(registry, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"[done] Wrote {reg_path} with {len(built)} plugins.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
