<div align="center">

<img src="../pics/icon.png" width="96" alt="biểu tượng sniplite">

# sniplite

**Công cụ chụp ảnh màn hình, ghim, dịch nhanh kiểu QTranslate và quay màn hình chỉnh sửa video siêu nhẹ**

[![English](https://img.shields.io/badge/English-eaeef2?style=flat-square)](../README.md) [![Tiếng Việt](https://img.shields.io/badge/Ti%E1%BA%BFng%20Vi%E1%BB%87t-1677e5?style=flat-square)](README.vi.md) [![简体中文](https://img.shields.io/badge/%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-eaeef2?style=flat-square)](README.zh-CN.md) [![繁體中文](https://img.shields.io/badge/%E7%B9%81%E9%AB%94%E4%B8%AD%E6%96%87-eaeef2?style=flat-square)](README.zh-TW.md) [![日本語](https://img.shields.io/badge/%E6%97%A5%E6%9C%AC%E8%AA%9E-eaeef2?style=flat-square)](README.ja.md) [![한국어](https://img.shields.io/badge/%ED%95%9C%EA%B5%AD%EC%96%B4-eaeef2?style=flat-square)](README.ko.md) [![Français](https://img.shields.io/badge/Fran%C3%A7ais-eaeef2?style=flat-square)](README.fr.md) [![Deutsch](https://img.shields.io/badge/Deutsch-eaeef2?style=flat-square)](README.de.md) [![Español](https://img.shields.io/badge/Espa%C3%B1ol-eaeef2?style=flat-square)](README.es.md)

[![phiên bản](https://img.shields.io/github/v/tag/acenguyen0210/snipping-ocr?sort=date&label=phi%C3%AAn%20b%E1%BA%A3n&style=flat-square&color=1677e5)](https://github.com/acenguyen0210/snipping-ocr/releases) [![hệ điều hành](https://img.shields.io/badge/Windows-10%20%2F%2011-3b82f6?style=flat-square)](#t%E1%BA%A3i-xu%E1%BB%91ng) [![giấy phép](https://img.shields.io/badge/MIT-3b82f6?style=flat-square)](../LICENSE)

[**Tải xuống**](#t%E1%BA%A3i-xu%E1%BB%91ng) | [Tính năng chính](#t%C3%ADnh-n%C4%83ng-ch%C3%ADnh) | [Phím tắt](#ph%C3%ADm-t%E1%BA%AFt-m%E1%BA%B7c-%C4%91%E1%BB%8Bnh) | [Giao diện](#giao-di%E1%BB%87n--c%C3%A0i-%C4%91%E1%BA%B7t) | [Ủng hộ cà phê](#%E1%BB%A7ng-h%E1%BB%99-c%C3%A0-ph%C3%AA-donate)

<img src="../pics/demo-edit.png" alt="Chọn vùng và vẽ khung, mũi tên, chữ, đánh số trực tiếp trên ảnh chụp" width="66%">
<br>
<img src="../pics/demo-select.png" alt="Tự động nhận diện cửa sổ/điều khiển dưới con trỏ và kính lúp soi từng pixel" width="32.5%"> <img src="../pics/demo-pin.png" alt="Ghim ảnh chụp hoặc ghi chú nổi trên mọi cửa sổ; cuộn chuột để phóng to" width="32.5%">
<br>
<img src="../pics/demo-ocr.png" alt="Nhận diện chữ và bảng biểu giữ nguyên cột hoàn toàn ngoại tuyến" width="66%">
<br>
<img src="../pics/demo-long.png" alt="Cuộn trang để ghép ảnh dài tự động" width="66%">
<br>
<img src="../pics/demo-translate.png" alt="Dịch nhanh vùng chọn mọi nơi kiểu QTranslate (Popup từ điển & Cửa sổ dịch 2 khung)" width="66%">
<br>
<img src="../pics/demo-record.png" alt="Quay màn hình MP4 (H.264/AAC) với thanh điều khiển nổi và trình chỉnh sửa video Auto-Zoom" width="66%">

</div>

## Tải xuống

Tải bộ cài đặt hoặc bản chạy ngay (Portable) mới nhất tại trang [Releases](https://github.com/acenguyen0210/snipping-ocr/releases/latest):
- `sniplite_win_setup_amd64.exe` — Trình cài đặt chuẩn (hỗ trợ tự động kiểm tra & cập nhật).
- `sniplite_<phiên_bản>_portable_x64.exe` — Bản chạy ngay không cần cài đặt.
- `sniplite_<phiên_bản>_portable_with_OCR_x64.exe` — Bản chạy ngay tích hợp sẵn mô-đun OCR offline.

## Tính năng chính

- **Siêu nhanh**: nhấn `F1` và ảnh chụp sẵn sàng gần như tức thì nhờ nhân chụp ảnh & vẽ viết bằng hợp ngữ x86-64.
- **Siêu nhẹ**: ~520 KB, không cần cài runtime bên ngoài, giao diện mặc định hoàn toàn bằng **Tiếng Việt** (hỗ trợ 9 ngôn ngữ).
- **Dịch nhanh kiểu QTranslate**:
  - **Dịch vùng chọn tức thì (`Ctrl+Q` hoặc nhấn `Ctrl` 2 lần)**: bôi đen chữ ở bất kỳ ứng dụng nào (trình duyệt, Word, PDF, VS Code...) để mở hộp dịch nổi ngay tại con trỏ chuột (có phiên âm và từ điển theo từ loại), tự động giữ nguyên dữ liệu bộ nhớ tạm trước đó.
  - **Tự đảo ngôn ngữ thông minh**: nếu văn bản đã là Tiếng Việt, tự động dịch sang ngôn ngữ đích phụ (mặc định: Tiếng Anh).
  - **Thay thế trực tiếp (Replace)**: thay thế ngay văn bản đang bôi đen bằng bản dịch chỉ với 1 nút bấm (`Ctrl+R`).
  - **Chế độ dịch chuột (Mouse Mode)**: tùy chọn bật biểu tượng dịch nổi mỗi khi kéo chuột chọn chữ.
  - **Cửa sổ dịch 2 khung (`Ctrl+Shift+Q`)**: giao diện 2 khung kiểu QTranslate hỗ trợ tự động dịch khi ngừng gõ, đổi dịch vụ dịch (**Google Dịch** / **MyMemory** / **Từ điển ngoại tuyến**), nghe phát âm (TTS), sao chép và **Ghim bản dịch lên màn hình**.
  - **Kết hợp OCR + Dịch**: nhấn nút **Dịch** ngay trên bảng nhận diện chữ OCR hoặc chọn **Dịch văn bản (OCR)** từ menu chuột phải của ảnh đã ghim.
- **Từ điển ngoại tuyến & Kho plugin từ điển (`Ctrl+Alt+D`)**:
  - **Cửa sổ từ điển 2 cột**: tìm gợi ý tiền tố tức thì (< 1 ms, định dạng nhị phân nén khối `SLDICT v1` không tốn RAM nền), hỗ trợ tách đuôi động từ/danh từ tiếng Anh, tiểu từ tiếng Hàn và tách chữ Hán.
  - **Tích hợp sẵn vào hộp dịch nhanh**: tự động đính kèm phiên âm IPA / Pinyin / Hán-Việt / Hanja và nghĩa chuẩn vào hộp dịch (và tự động dự phòng khi mất mạng).
  - **Kho plugin từ điển (`Cài đặt → Từ điển`)**: tùy chọn tải, bật/tắt, gỡ bỏ hoặc nhập thêm tệp `.sldict` / `.tsv` với kiểm tra toàn vẹn SHA-256. Đi kèm kho 7 bộ từ điển (`dict-store/`): **Anh - Việt** (121K), **Trung - Việt & Hán-Việt** (118K Giản + Phồn thể), **Hàn - Việt NIKL KRDict** (49K), **Anh↔Việt Kỹ thuật** (253K / 72K) và **Anh↔Việt Kinh tế & Thương mại** (70K / 89K).
- **Ghim màn hình (Pin)**: ghim ảnh chụp, văn bản hoặc bản dịch nổi trên mọi cửa sổ; lăn chuột để phóng to/thu nhỏ, `Ctrl+Cuộn` chỉnh độ mờ.
- **Chụp cuộn trang dài (`Ctrl+L`)**: tự động ghép ảnh khi bạn cuộn trang.
- **Quay màn hình & chỉnh sửa video (`F2` / `Ctrl+R`)**: quay vùng chọn, cửa sổ hoặc toàn màn hình ra MP4 (H.264 + AAC hệ thống/micro) không cần thư viện ngoài; tự động zoom mượt vào điểm bấm chuột, gợn sóng click, hiển thị phím tắt, nền mockup bo góc, cắt timeline và xuất MP4.

## Phím tắt mặc định

| Phím tắt | Chức năng |
| --- | --- |
| **F1** | Chụp ảnh màn hình |
| **F2** | Quay màn hình / Dừng quay |
| **Shift+F1** | Chụp nhanh toàn màn hình hiện tại và lưu thành tệp |
| **F3** | Ghim ảnh hoặc chữ từ bộ nhớ tạm lên màn hình |
| **Shift+F3** | Ẩn / hiện tất cả ảnh đang ghim |
| **F4** | Chụp vùng màn hình và nhận diện chữ (OCR) |
| **Shift+F4** | Chụp vùng màn hình và sao chép chữ (OCR) |
| **Ctrl+Q** hoặc **Nhấn Ctrl 2 lần** | Dịch nhanh văn bản đang bôi đen (Popup kiểu QTranslate) |
| **Ctrl+Shift+Q** | Mở cửa sổ dịch 2 khung (tự động dịch văn bản đang chọn nếu có) |
| **Ctrl+Alt+D** | Mở cửa sổ từ điển ngoại tuyến 2 cột (tự tra từ đang chọn) |
| **Enter** | Sao chép ảnh chụp |
| **Ctrl+S** | Lưu ảnh chụp |
| **Ctrl+T** / **Chuột giữa** | Ghim ảnh chụp lên màn hình |
| **Ctrl+O** | Nhận diện chữ (OCR) vùng chọn |
| **Ctrl+L** | Chụp cuộn trang dài |
| **Ctrl+R** | Quay video màn hình vùng đang chọn |
| **Esc** | Hủy / Đóng cửa sổ |

## Giao diện & Cài đặt

<img src="../pics/ui/vi.png" alt="8 tab cài đặt, bảng phím tắt và trình cài đặt sniplite 1.7.0">

## Tự biên dịch

Cài đặt [w64devkit](https://github.com/skeeto/w64devkit) (hoặc MinGW-w64), thêm thư mục `bin` vào `PATH` rồi chạy `build.bat`. Các tệp thực thi sẽ nằm trong thư mục `build\`.

## Ủng hộ cà phê (Donate)

Nếu phần mềm hữu ích với công việc của bạn, bạn có thể mời tác giả một ly cà phê qua mã VietQR bên dưới:

<div align="center">
<img src="../pics/donate-qr.png" width="260" alt="VietQR Ủng hộ cà phê">
</div>

- **Chủ tài khoản**: `NGUYEN DUC THANG`
- **Ngân hàng**: `VietinBank - CN NAM SAI GON - HOI SO`
- **Số tài khoản**: `104882087982`

## Giấy phép

Phát hành theo giấy phép [MIT](../LICENSE) — Tạo bởi [acenguyen0210](https://github.com/acenguyen0210/snipping-ocr). Mô-đun OCR đi kèm tải từ [ocr-2](https://github.com/acenguyen0210/snipping-ocr/releases/tag/ocr-2).
