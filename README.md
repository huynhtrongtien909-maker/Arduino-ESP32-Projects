# 🚀 Arduino & ESP32 Projects

Kho lưu trữ các dự án điện tử, tự động hóa, IoT và robot điều khiển DIY sử dụng **Arduino Nano** và **ESP32**. Mỗi dự án đi kèm mã nguồn, danh sách linh kiện và sơ đồ đấu nối.

---

## 📁 Cấu trúc thư mục

- [`Arduino/`](./Arduino) — Các dự án trên nền tảng Arduino Nano (robot, cảm biến, điều khiển Bluetooth/IR, nhà thông minh).
- [`ESP32/`](./ESP32) — Các dự án kết nối Wi-Fi/IoT và hiển thị giao diện trên ESP32-S3.

---

## 🛠️ Danh sách dự án nổi bật

### 1. Arduino Nano (`Arduino/`)
| Dự án | Linh kiện chính | Tính năng |
| :--- | :--- | :--- |
| Xe RC Bluetooth | Arduino Nano, L298N, HC-05,| Điều khiển qua app RoboLink |
| Khóa cửa thông minh đa lớp | MFRC-522 RFID, Keypad, SG90, HC-05, LCD, PIR | Mở khóa bằng mật khẩu/thẻ từ & báo về điện thoại |
| Quạt điều tốc hồng ngoại | HX1838 IR, L298N, quạt 12V | Điều khiển 3 tốc độ bằng remote IR |
| Quạt tự động theo nhiệt độ | DHT11, Relay, Buzzer | Tự bật quạt & cảnh báo khi vượt 35°C |
| Chuông cửa cảm ứng | TTP223, OLED SSD1306, SG90 | Chạm mở cửa tự động đóng sau 10 giây |

### 2. ESP32-S3 (`ESP32/`)
| Dự án | Linh kiện chính | Tính năng |
| :--- | :--- | :--- |
| Trạm thời tiết Wi-Fi (Giao Long) | ESP32-S3 N16R8, màn hình TFT cảm ứng SPI 2.8" | Giao diện vuốt tiếng Việt lấy dữ liệu thời tiết qua Wi-Fi |
|dự báo thời tiết 2.8inch wifi | Esp32, màn TFT 2.8inch | dự báo thời tiết

---

## ⚙️ Hướng dẫn sử dụng
1. Cài đặt **Arduino IDE** (và gói board **esp32 by Espressif Systems** nếu nạp cho ESP32-S3).
2. Tải hoặc clone kho dự án về máy:
   ```bash
  git clone [https://github.com/huynhtrongtien909-maker/Arduino-ESP32-Projects.git](https://github.com/huynhtrongtien909-maker/Arduino-ESP32-Projects.git)
   ```
3. Mở file `.ino` tương ứng, cài các thư viện cần thiết và chọn đúng loại board + cổng COM trước khi nạp code.

---

## ⭐ Ủng hộ & Liên hệ
Nếu kho dự án này hữu ích, hãy nhấn **Star (⭐)** ở góc trên bên phải để ủng hộ mình nhé!
