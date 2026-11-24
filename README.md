# Hệ Thống Nhà Thông Minh ESP32 & Blynk IoT

Dự án nhà thông minh đa năng điều khiển và giám sát từ xa qua Blynk IoT Cloud sử dụng 1 vi điều khiển ESP32.

---

## 📌 Tính năng chính

- **Giám sát môi trường & cảnh báo:**
  - Cảm biến mưa (D33 - AO)
  - Cảm biến độ ẩm đất (D32 - AO)
  - Đo mực nước bể bằng cảm biến siêu âm HC-SR04 (Trig D26 / Echo D27)
  - Nhiệt độ nước DS18B20 (D25)
  - Nhiệt độ & độ ẩm không khí DHT22/DHT11 (D4)
  - Cảnh báo nồng độ cồn / khí gas MQ-3 (D35 - DO)
  - Cảm biến phát hiện chuyển động PIR (D34 - OUT)
- **Cơ cấu chấp hành & Tự động hóa:**
  - 4 Kênh Relay điều khiển: Đèn chiếu sáng (D5), Quạt thông gió (D18), Máy bơm tưới cây (D19), Máy sục khí tạo oxy (D21).
  - Điều khiển động cơ cổng (D15 mở cổng, D12 đóng cổng) tự ngắt hành trình sau 5 giây.
  - Còi Buzzer (D16) cảnh báo khi phát hiện cồn/gas hoặc cạn nước bể.
  - Tự động bật bơm tưới khi đất khô và tự ngắt khi đủ ẩm.
  - Tự động bật quạt thông gió khi phát hiện nồng độ cồn/khí gas.

---

## 🔌 Sơ đồ chân phần cứng (ESP32)

| Thiết bị / Cảm biến | Chân GPIO ESP32 | Ghi chú |
| :--- | :---: | :--- |
| **Cảm biến Mưa** | D33 | Chân AO (ADC1) |
| **HC-SR04 Trig** | D26 | OUTPUT kích xung siêu âm |
| **HC-SR04 Echo** | D27 | INPUT nhận xung phản hồi (lưu ý cầu chia áp 5V -> 3.3V) |
| **Độ ẩm đất** | D32 | Chân AO |
| **DS18B20 (Nhiệt độ nước)** | D25 | OneWire (kèm trở kéo 4.7k lên 3.3V) |
| **DHT22 / DHT11 (KK)** | D4 | Data pin |
| **MQ-3 (Khí gas/cồn)** | D35 | Chân DO (LOW = vượt ngưỡng) |
| **PIR (Chuyển động)** | D34 | Chân OUT (HIGH = có chuyển động) |
| **Relay 1 (Đèn)** | D5 | Kích mức THẤP (Active LOW) |
| **Relay 2 (Quạt)** | D18 | Kích mức THẤP (Active LOW) |
| **Relay 3 (Bơm)** | D19 | Kích mức THẤP (Active LOW) |
| **Relay 4 (Sục oxy)** | D21 | Kích mức THẤP (Active LOW) |
| **Động cơ mở cổng** | D15 | H-Bridge (Strapping pin) |
| **Động cơ đóng cổng** | D12 | H-Bridge (Strapping pin) |
| **Còi Buzzer** | D16 | Kích mức CAO (Active HIGH) |

---

## 📱 Bảng Virtual Pins (Blynk IoT)

| V-Pin | Chức năng | Kiểu dữ liệu | Mô tả |
| :---: | :--- | :---: | :--- |
| **V0** | Đèn chiếu sáng | Integer (0/1) | Bật/tắt Relay 1 |
| **V1** | Quạt thông gió | Integer (0/1) | Bật/tắt Relay 2 |
| **V2** | Bơm tưới cây | Integer (0/1) | Bật/tắt Relay 3 |
| **V3** | Máy sục khí oxy | Integer (0/1) | Bật/tắt Relay 4 |
| **V5** | Đóng / Mở cổng | Integer (0/1) | 1 = Mở, 0 = Đóng |
| **V6** | Chế độ Tự động | Integer (0/1) | Bật/tắt chế độ tự động hóa |
| **V8** | Còi báo động thủ công | Integer (0/1) | Bật còi Buzzer |
| **V10** | Trạng thái cồn / gas | String | "CO CON" / "Binh thuong" |
| **V11** | Nhiệt độ không khí | Double | Đơn vị: °C |
| **V12** | Trạng thái thời tiết | String | "Có Mưa" / "Tạnh ráo" |
| **V13** | Độ ẩm đất | Integer | Đơn vị: % |
| **V14** | Nhiệt độ nước | Double | Đơn vị: °C |
| **V15** | Cảnh báo mực nước bể | String | Trạng thái nước |
| **V16** | Khoảng cách mặt nước | Double | Đơn vị: cm |
| **V17** | Mực nước bể | Integer | Đơn vị: % |
| **V18** | Độ ẩm không khí | Double | Đơn vị: % |
| **V19** | Phát hiện chuyển động (PIR) | String | "Có chuyển động" / "Không có người" |

---

## 🛠 Hướng dẫn cài đặt & Nạp code

1. Cài đặt [PlatformIO IDE](https://platformio.org/) trên Visual Studio Code.
2. Mở file `include/Config.h`:
   - Cập nhật thông tin WiFi (`WIFI_SSID`, `WIFI_PASS`).
   - Cập nhật Blynk Template ID & Auth Token nếu có.
   - Chọn loại cảm biến DHT (`DHT22` hoặc `DHT11`).
3. Môi trường biên dịch trong `platformio.ini`:
   - `env:esp32dev`: Bản chương trình chính đầy đủ Blynk và tự động hóa.
   - `env:test_sensors`: Bản test độc lập từng cảm biến và relay qua Serial Monitor.
4. Chọn môi trường `esp32dev` và nhấn **Upload**.
