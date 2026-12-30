#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. CẤU HÌNH BLYNK IOT CREDENTIALS
// ==========================================
#define BLYNK_TEMPLATE_ID   "TMPL6Q4JxeNQu"
#define BLYNK_TEMPLATE_NAME "Nha thong minh"
#define BLYNK_AUTH_TOKEN    "mnM5QXUVcOnD5jTrAOwNQsBAfWchEWiJ"

// Thông tin mạng WiFi
#define WIFI_SSID           "nhathongminh"
#define WIFI_PASS           "12345678"

// ==========================================
// 2. SƠ ĐỒ CHÂN PHẦN CỨNG
// ==========================================
// Khối cảm biến (Đầu vào)
#define PIN_RAIN            21  // Cảm biến mưa - DO (digital: LOW = có mưa, HIGH = tạnh ráo)
#define PIN_PIR             22  // Cảm biến chuyển động PIR HC-SR501 - OUT (HIGH = có chuyển động)
#define PIN_TRIG            19  // HC-SR04 Trig (đo mực nước bể)
#define PIN_ECHO            18  // HC-SR04 Echo (qua chia áp 5V -> 3.3V)
#define PIN_SOIL            32  // Cảm biến độ ẩm đất - DO (digital: LOW = ẩm, HIGH = khô)
#define PIN_LIGHT           34  // Cảm biến ánh sáng - AO (ADC1)
#define PIN_SMOKE           35  // Cảm biến khí gas MQ-2 - AO (qua chia áp, ADC1)
#define PIN_DHT             13  // DHT22 nhiệt độ + độ ẩm không khí
#define PIN_DS18B20          5  // Nhiệt độ nước DS18B20 (OneWire, trở 4.7k lên 3.3V)

#define DHT_TYPE        DHT22   // Cảm biến DHT22

// Công tắc hành trình mái che (1 CTHT gốc ĐÓNG 0%, INPUT_PULLUP: chạm = LOW)
#define PIN_LIMIT_CLOSE     12  // Hành trình gốc ĐÓNG (0%) - chân NO -> D12, chân C -> GND
#define LIMIT_ACTIVE_STATE  LOW // LOW nếu nối GND khi chạm (thường hở NO). Đổi HIGH nếu active HIGH.

// Khối cơ cấu chấp hành (Đầu ra) - 4 kênh relay (đã đảo thứ tự chân)
#define PIN_RELAY_LIGHT     14  // Relay 1 - Đèn chiếu sáng
#define PIN_RELAY_FAN       27  // Relay 2 - Quạt thông gió
#define PIN_RELAY_PUMP      26  // Relay 3 - Bơm tưới cây
#define PIN_RELAY_OXY       25  // Relay 4 - Máy sục khí

// Driver cầu H L298N điều khiển mái che
#define PIN_AWNING_OPEN     33  // Mở mái che (Cuộn ra)
#define PIN_AWNING_CLOSE     4  // Thu mái che (Cuộn vào)

// Thời gian chạy hết hành trình mái che 0% <-> 100% (ms) - đổi const này theo thực tế
const unsigned long AWNING_FULL_OPEN_MS      = 5000UL;  // Mở hết 0% -> 100% (VD: 5000ms = 5s -> 1s = 20%)
const unsigned long AWNING_FULL_CLOSE_MS     = 5000UL;  // Thu hết 100% -> 0% (chỉnh riêng nếu tốc độ đóng khác mở)
const unsigned long AWNING_HOMING_TIMEOUT_MS = 10000UL; // Timeout an toàn khi về gốc lúc cấp nguồn (ms)
const unsigned long AWNING_FLASH_SAVE_MS     = 500UL;   // Lưu % vào Flash mỗi 0.5s khi đang chạy (phòng mất điện)
const unsigned long AWNING_REPORT_MS         = 1000UL;  // Cập nhật % lên Blynk/Web mỗi 1s khi đang chạy

#define PIN_BUZZER          23  // Còi 5V qua transistor (Active HIGH)

// Relay 5V Active LOW: LOW = BẬT, HIGH = TẮT
#define RELAY_ON            LOW
#define RELAY_OFF           HIGH

// ==========================================
// 3. NGƯỠNG CÀI ĐẶT THAM SỐ
// ==========================================
#define RAIN_THRESHOLD       2000  // raw mưa < ngưỡng -> có mưa
#define SMOKE_THRESHOLD      2000  // raw MQ-2 (AO) >= ngưỡng -> phát hiện khói / khí gas
#define LIGHT_DARK_THRESHOLD 2500  // raw ánh sáng (D34) >= ngưỡng -> trời tối (bật đèn Auto)

#define SOIL_RAW_DRY        4095  // Giá trị raw ADC khi đất khô hoàn toàn (0%)
#define SOIL_RAW_WET        1200  // Giá trị raw ADC khi đất ướt bão hòa (100%)
#define SOIL_DRY_THRESHOLD    35  // Độ ẩm đất dưới 35% -> bật tưới
#define SOIL_WET_THRESHOLD    70  // Độ ẩm đất trên 70%  -> tắt tưới

// Mực nước bể: khoảng cách từ cảm biến xuống đáy bể (cm)
#define TANK_DEPTH_CM        100
#define WATER_LOW_PERCENT     20  // Dưới 20% -> cảnh báo cạn

// Ngưỡng nhiệt độ tự động bật/tắt quạt & máy sục khí
#define AIR_TEMP_HIGH       32.0f // > 32°C -> bật quạt
#define AIR_TEMP_LOW        29.0f // < 29°C -> tắt quạt
#define WATER_TEMP_HIGH     30.0f // > 30°C -> bật máy sục khí
#define WATER_TEMP_LOW      28.0f // < 28°C -> tắt máy sục khí

// Chu kỳ đọc cảm biến & gửi Blynk (ms) - 20 giây để tiết kiệm quota Blynk
#define SENSOR_READ_INTERVAL  5000L

#endif // CONFIG_H
