# Hướng dẫn dùng bản Arduino IDE

Thư mục này chứa 2 sketch độc lập đã đóng gói chuẩn cấu trúc **Arduino IDE** (tên thư mục trùng tên file `.ino`):

1. **`nhathongminh/nhathongminh.ino`** — Bản chính đầy đủ gộp gọn trong **1 file duy nhất** (Blynk IoT + Tự động hóa + 4 Relay + Cổng + Buzzer + 6 cảm biến).
2. **`test_sensors/test_sensors.ino`** — Bản test phần cứng độc lập (đọc từng cảm biến, chẩn đoán dây lơ lửng, test 4 relay & động cơ qua Serial Monitor).

---

## Bước 1: Cài Board ESP32 trong Arduino IDE

1. Mở **Arduino IDE** → vào **File → Preferences** (hoặc `Ctrl + ,`).
2. Ở mục **Additional Boards Manager URLs**, thêm dòng sau:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Vào **Tools → Board → Boards Manager**, tìm **esp32** (của *Espressif Systems*) và nhấn **Install**.
4. Chọn board: **Tools → Board → esp32 → ESP32 Dev Module**.
5. Chọn cổng COM của ESP32 trong **Tools → Port**.

---

## Bước 2: Cài thư viện (Library Manager)

Vào **Sketch → Include Library → Manage Libraries...** (hoặc `Ctrl + Shift + I`) và cài các thư viện sau:

| Thư viện | Tác giả | Dùng cho |
| :--- | :--- | :--- |
| **Blynk** | Volodymyr Shymanskyy | Bản chính (`nhathongminh`) |
| **DallasTemperature** | Miles Burton | Cảm biến nhiệt độ nước DS18B20 |
| **OneWire** | Jim Studt / Paul Stoffregen | Bus OneWire cho DS18B20 |
| **DHT sensor library** | Adafruit | Cảm biến DHT22 / DHT11 |
| **Adafruit Unified Sensor** | Adafruit | Thư viện phụ thuộc của DHT |

---

## Bước 3: Cấu hình WiFi & Blynk (chỉ cần cho bản chính)

1. Mở file `arduino_ide/nhathongminh/nhathongminh.ino` bằng Arduino IDE.
2. Ở ngay đầu file (mục **1. CẤU HÌNH BLYNK IOT & WIFI**), sửa:
   - `WIFI_SSID` và `WIFI_PASS` theo mạng WiFi 2.4GHz của bạn.
   - `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN` (nếu muốn đổi sang thiết bị Blynk khác).
   - `DHT_TYPE`: để `DHT22` hoặc đổi sang `DHT11` nếu dùng DHT11.

---

## Bước 4: Nạp code & Theo dõi Serial

1. Nhấn **Verify (✓)** để kiểm tra biên dịch, sau đó nhấn **Upload (→)** để nạp vào ESP32.
2. Mở **Serial Monitor** (`Ctrl + Shift + M`), chọn baud rate **115200**.
