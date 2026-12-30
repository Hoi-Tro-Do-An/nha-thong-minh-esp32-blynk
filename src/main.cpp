/**********************************************************************************
 * DỰ ÁN NHÀ THÔNG MINH ĐA NĂNG DÙNG 1 ESP32 & BLYNK IOT
 * Kiến trúc Modular:
 *  - Config.h:        Chân cắm, WiFi, Blynk credentials, Ngưỡng tham số
 *  - Sensors.h/.cpp:   Đọc cảm biến (Mưa, Đất, DS18B20, DHT22, MQ-3, Siêu âm, PIR)
 *  - Actuators.h/.cpp: Điều khiển 4 Relay, động cơ mái che (L298N), Buzzer
 *  - Automation.h/.cpp: Logic tự động hóa (tưới cây, cảnh báo gas, cạn nước)
 *  - BlynkHandler.h/.cpp: Đồng bộ & nhận lệnh từ Blynk IoT Cloud
 **********************************************************************************/

#include <Arduino.h>
#include "Config.h"
#include "Settings.h"
#include "Sensors.h"
#include "Actuators.h"
#include "Automation.h"
#include "BlynkHandler.h"

// Hàm chu kỳ: đọc cảm biến, xử lý tự động hóa, gửi dữ liệu lên Blynk
void onTimerTick() {
  // 1. Đọc dữ liệu từ tất cả cảm biến
  SensorData data = readAllSensors();

  // 2. Xử lý kịch bản tự động hóa và cảnh báo sự cố
  processAutomation(data);

  // 3. Đẩy thông số lên giao diện Blynk IoT
  pushSensorDataToBlynk(data);

  // 4. In debug ra Serial Monitor
  Serial.printf("[MONITOR] Mua: %s (DO=%d) | Mai che: %3d%% (CTHT:%d) | Dat: %2d%% (raw:%4d) | AS: %s (%3d%%, raw:%4d) | KK: %.1f*C %.1f%% | Muc nuoc: %d%% (%.1fcm) | Gas: %s (raw:%4d) | PIR: %s\n",
                data.isRaining ? "MUA" : "TANH",
                data.rainValue,
                getAwningPercent(),
                isLimitCloseTriggered() ? 1 : 0,
                data.soilMoisturePercent,
                data.soilRaw,
                data.isDark ? "TOI" : "SANG",
                data.lightPercent,
                data.lightRaw,
                data.airTemp,
                data.airHumidity,
                data.waterLevelPercent,
                data.waterDistanceCm,
                data.smokeDetected ? "CO" : "KHONG",
                data.smokeRaw,
                data.motionDetected ? "CO CHUYEN DONG" : "KHONG");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=======================================================");
  Serial.println("  KHOI DONG HE THONG NHA THONG MINH ESP32 (MODULAR)   ");
  Serial.println("=======================================================");

  // Khởi tạo các module phần cứng & logic (nạp Settings từ Flash đầu tiên)
  initSettings();
  initActuators();
  initSensors();
  initAutomation();

  // Chờ mái che homing về gốc (CTHT ĐÓNG D12) xong trước khi Blynk.begin() chặn loop
  while (isAwningHoming()) {
    updateActuators();
    delay(5);
  }

  // Khởi tạo kết nối mạng và Blynk Cloud
  initBlynk();

  // Đăng ký timer chu kỳ đọc cảm biến
  attachTimer(SENSOR_READ_INTERVAL, onTimerTick);

  Serial.println("[SYSTEM] He thong da san sang!");
}

void loop() {
  updateActuators();   // tự dừng động cơ mái che khi hết hành trình
  runBlynk();
}
