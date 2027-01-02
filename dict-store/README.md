# sniplite Dictionary Plugin Store (`dict-store`)

Kho plugin từ điển ngoại tuyến mở rộng cho **sniplite**, dùng định dạng nhị phân nén khối **SLDICT v1** (memory-mapped, tra cứu O(log N) < 1 ms, 0 MB RAM nền).

## Cấu trúc thư mục

```
dict-store/
├── registry.json        # Danh mục kho plugin (tên, cặp ngôn ngữ, số từ, kích thước, SHA-256, URL tải)
├── ATTRIBUTION.md       # Nguồn gốc dữ liệu và giấy phép bản quyền mở
├── packs/               # Các gói từ điển đã biên dịch (.sldict)
│   ├── en-vi.sldict     # Anh - Việt (FVDP + Wiktionary + OVDP)
│   ├── zh-vi.sldict     # Trung - Việt & Hán-Việt (CVDICT / CC-CEDICT)
│   └── ko-vi.sldict     # Hàn - Việt (Viện Quốc ngữ Quốc gia Hàn Quốc - NIKL KRDict)
└── tools/
    ├── build_dicts.py   # Tải dữ liệu nguồn & tái lập toàn bộ packs/ + registry.json
    └── sldict_tool.py   # Đóng gói tệp .tsv cá nhân -> .sldict, kiểm tra & tra cứu CLI
```

## Tự tạo gói plugin từ điển cá nhân

1. Chuẩn bị tệp UTF-8 `.tsv` dạng `từ<TAB>phiên âm<TAB>nghĩa` (hoặc `từ<TAB>nghĩa`, dùng `\n` cho xuống dòng).
2. Có thể nhập trực tiếp tệp `.tsv` trong **Cài đặt → Từ điển → Nhập file...**, hoặc đóng gói sang `.sldict` nén siêu gọn:

```bash
python dict-store/tools/sldict_tool.py pack-tsv mydict.tsv mydict.sldict \
  --id ja-vi --name "Nhật - Việt" --src ja --dst vi --license "CC BY-SA 4.0"
```

3. Để tự host kho plugin riêng, đặt `registry.json` + `packs/*.sldict` lên máy chủ HTTPS bất kỳ và chỉnh `dict_repo_url=` trong `sniplite.ini`.
