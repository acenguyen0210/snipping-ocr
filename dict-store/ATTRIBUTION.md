# Ghi công nguồn dữ liệu & Giấy phép Kho Từ điển sniplite

Tất cả các gói từ điển trong kho `dict-store/packs/` đều được xây dựng hoàn toàn từ các nguồn dữ liệu mở uy tín, có kiểm chứng mã băm SHA-256 và có thể tái lập 100% qua [build_dicts.py](tools/build_dicts.py).

## 1. Từ điển Anh - Việt (`en-vi.sldict`)
- **Nguồn chính**: [skypediacode/english-vietnamese-dictionary](https://github.com/skypediacode/english-vietnamese-dictionary) (tổng hợp và kiểm định từ MinhQND Dictionary, Dự án Từ điển Tiếng Việt Miễn phí của GS. Hồ Ngọc Đức — FVDP, Wiktionary, WikDict/ipa-dict và OVDP).
- **Giấy phép**: [Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)](https://creativecommons.org/licenses/by-sa/4.0/).
- **Thay đổi đã thực hiện**: Chuẩn hóa phân nhóm từ loại tiếng Việt, giữ phiên âm IPA (UK/US) và câu ví dụ tiêu biểu, đóng gói sang định dạng nhị phân nén khối `SLDICT v1`.

## 2. Từ điển Trung - Việt & Hán-Việt (`zh-vi.sldict`)
- **Nguồn chính**:
  - [ph0ngp/CVDICT](https://github.com/ph0ngp/CVDICT) — bộ từ điển Trung - Việt chuyển dịch từ [CC-CEDICT](https://www.mdbg.net/chinese/dictionary?page=cc-cedict) (giấy phép **CC BY-SA 4.0**).
  - [ph0ngp/hanviet-pinyin-wordlist](https://github.com/ph0ngp/hanviet-pinyin-wordlist) — bảng ánh xạ chữ Hán + Pinyin sang âm Hán-Việt (giấy phép **MIT**).
- **Giấy phép gói biên dịch**: **CC BY-SA 4.0**.
- **Thay đổi đã thực hiện**: Chuyển đổi Pinyin đánh số sang Pinyin có dấu thanh điệu, tự động tra ghép âm Hán-Việt chuẩn theo từng âm đọc Pinyin, đánh chỉ mục đồng thời cả chữ Giản thể và Phồn thể, đóng gói sang `SLDICT v1`.

## 3. Từ điển Hàn - Việt (`ko-vi.sldict`)
- **Nguồn chính**: **Từ điển cơ bản tiếng Hàn — 한국어기초사전 (KRDict)** phiên bản tiếng Việt do **Viện Quốc ngữ Quốc gia Hàn Quốc (National Institute of Korean Language — NIKL)** xuất bản tại [krdict.korean.go.kr](https://krdict.korean.go.kr/vie/mainAction), trích xuất từ bản phát hành mở [Lyroxide/yomitan-ko-dic](https://github.com/Lyroxide/yomitan-ko-dic).
- **Giấy phép**: [Creative Commons Attribution-ShareAlike 2.0 Korea (CC BY-SA 2.0 KR)](https://creativecommons.org/licenses/by-sa/2.0/kr/).
- **Thay đổi đã thực hiện**: Gộp các mục đồng âm theo từ khóa Hangul, giữ nguyên chữ Hán (Hanja), dạng biến thể chia từ, nghĩa tiếng Việt chính thức và ví dụ chọn lọc, đóng gói sang `SLDICT v1`.

## 4. Bộ 4 Từ điển Chuyên ngành Kỹ thuật & Kinh tế Prodict (`en-vi-tech`, `vi-en-tech`, `en-vi-biz`, `vi-en-biz`)
- **Nguồn chính**: Bộ lưu trữ cộng đồng StarDict [catusf/tudien](https://github.com/catusf/tudien/releases/tag/v4.4) (`Prodict_EV_Tech`, `Prodict_VE_Tech`, `Prodict_EV_business`, `Prodict_VE_business`).
- **Phạm vi**: Kỹ thuật chuyên ngành (điện - điện tử, cơ khí, xây dựng, tự động hóa, CNTT, vật liệu, năng lượng) và Kinh tế - Thương mại - Hợp đồng (Anh ↔ Việt).
- **Thay đổi đã thực hiện**: Làm sạch mã đánh dấu Prodict, chuẩn hóa tiêu đề lĩnh vực, tách các cụm từ chuyên ngành ghép dính theo bảng mục từ và đóng gói sang `SLDICT v1`.
