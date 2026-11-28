# Ghi chú phát hành (Release Notes)

## v1.7.0 (2026-11-28)

### Tính năng mới — Quay video màn hình (Screen Recorder & Video Editor)
- **Quay màn hình MP4 (H.264 + AAC)** không cần thư viện ngoài (sử dụng trực tiếp Windows Media Foundation & WASAPI):
  - Hỗ trợ chọn **vùng màn hình**, **toàn màn hình** hoặc **cửa sổ cụ thể**.
  - Tùy chọn tốc độ khung hình **30 / 60 fps**, ghi **âm thanh hệ thống** (WASAPI Loopback) và **micro** đồng bộ.
  - Phím tắt mặc định `F2` (có thể đổi trong Cài đặt), nút **Quay màn hình** (`Ctrl+R`) trên thanh công cụ overlay, menu khay hệ thống và lệnh CLI `sniplite record [--pick|--full|--rect|--fps|--stop]`.
- **Thanh điều khiển nổi khi quay (Notch & khung vùng quay)**:
  - Tự động ẩn khỏi video ghi hình (`WDA_EXCLUDEFROMCAPTURE`), hiển thị bộ đếm thời gian, nút **Tạm dừng / Tiếp tục**, **Dừng** và **Hủy**.
- **Trình chỉnh sửa & xuất MP4 tích hợp**:
  - **Auto-Zoom thông minh**: tự động zoom mượt vào vị trí bấm chuột và nối tiếp liền mạch giữa các thao tác liên tiếp (hỗ trợ Motion Blur, gợn sóng khi click, con trỏ vector sắc nét, hiển thị phím tắt bấm).
  - **Mockup nền & khung viền**: 7 màu/gradient nền, tùy chỉnh tỉ lệ (`Native`, `16:9`, `9:16`, `1:1`), đệm viền, bo góc và đổ bóng mềm.
  - **Timeline trực quan**: xem trước trực tiếp, so sánh bản gốc, kéo/thêm/xóa vùng zoom, cắt đầu/cuối (`Trim`) và xuất MP4 (`720p`, `1080p`, `Original`) hoặc lưu bản quay gốc.
- **Tab Cài đặt "Quay phim"**:
  - Bổ sung tab cài đặt riêng cho toàn bộ thông số quay video, âm thanh, Auto-Zoom và giao diện khung mặc định.

---

## v1.6.0 (2026-11-28)
- Giao diện Tiếng Việt mặc định hoàn chỉnh (hỗ trợ 9 ngôn ngữ).
- Tích hợp dịch nhanh kiểu QTranslate (`Ctrl+Q`, nhấn `Ctrl` 2 lần, Mouse Mode, cửa sổ dịch 2 khung, TTS).
- Nút sao chép ảnh chụp nhanh, OCR nhận diện chữ/bảng ngoại tuyến, Donate Cafe VietQR.
