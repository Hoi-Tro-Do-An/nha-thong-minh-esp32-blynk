#include "Config.h" // Định nghĩa BLYNK_TEMPLATE_ID và BLYNK_TEMPLATE_NAME trước khi include Blynk
#include "BlynkHandler.h"
#include "Settings.h"
#include "Actuators.h"
#include "Automation.h"

#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

static BlynkTimer blynkTimer;
static bool       syncRequested = false;

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = WIFI_SSID;
char pass[] = WIFI_PASS;

static void onAwningStateChanged(int percent, AwningDirection dir) {
  if (Blynk.connected()) {
    Blynk.virtualWrite(V7, percent);
    Blynk.virtualWrite(V5, (dir == AWNING_OPENING || percent > 0) ? 1 : 0);
  }
}

void initBlynk() {
  setAwningStateCallback(onAwningStateChanged);
  Serial.println("[BLYNK] Dang ket noi toi Blynk Cloud...");
  Blynk.begin(auth, ssid, pass);
}

void pushSettingsToBlynk() {
  if (!Blynk.connected()) return;
  Blynk.virtualWrite(V20, settingsToJson());
}

void updateBlynkAwningState() {
  if (!Blynk.connected()) return;
  Blynk.virtualWrite(V7, getAwningPercent());
  Blynk.virtualWrite(V5, isAwningOpen() ? 1 : 0);
  Blynk.virtualWrite(V4, 0);
}

void updateBlynkDeviceState() {
  if (!Blynk.connected()) return;
  Blynk.virtualWrite(V0, getLightState() ? 1 : 0);
  Blynk.virtualWrite(V1, getFanState() ? 1 : 0);
  Blynk.virtualWrite(V2, getPumpState() ? 1 : 0);
  Blynk.virtualWrite(V3, getOxyState() ? 1 : 0);
  Blynk.virtualWrite(V5, isAwningOpen() ? 1 : 0);
  Blynk.virtualWrite(V6, isAutoMode() ? 1 : 0);
  Blynk.virtualWrite(V7, getAwningPercent());
}

void pushSensorDataToBlynk(const SensorData& data) {
  // Gửi giá trị cảm biến lên Datastreams
  Blynk.virtualWrite(V10, data.smokeDetected ? "CO KHOI" : "Binh thuong");   // Cảm biến khói
  Blynk.virtualWrite(V11, data.airTemp);                                     // DHT22 nhiệt độ
  Blynk.virtualWrite(V12, data.isRaining ? "Có Mưa" : "Tạnh ráo");           // Mưa
  Blynk.virtualWrite(V13, data.soilMoisturePercent);                         // Độ ẩm đất
  Blynk.virtualWrite(V14, data.waterTemp);                                   // DS18B20
  Blynk.virtualWrite(V15, data.isWaterLow ? "CẢNH BÁO: Cạn nước!" : "Mực nước tốt");

  // Datastream bổ sung cho phần cứng mới
  Blynk.virtualWrite(V16, data.waterDistanceCm);                             // Siêu âm (cm)
  Blynk.virtualWrite(V17, data.waterLevelPercent);                           // Mực nước (%)
  Blynk.virtualWrite(V18, data.airHumidity);                                 // DHT22 độ ẩm
  Blynk.virtualWrite(V19, data.motionDetected ? "Có chuyển động" : "Không có người"); // PIR
  String lightStr = String(data.isDark ? "Trời tối" : "Trời sáng") + " (" + String(data.lightPercent) + "%)";
  Blynk.virtualWrite(V22, lightStr);                                         // Cảm biến ánh sáng (D34)

  // Đồng bộ kèm % mái che hiện tại
  Blynk.virtualWrite(V7, getAwningPercent());
}

void runBlynk() {
  Blynk.run();
  blynkTimer.run();

  // Xử lý lệnh hỏi trạng thái & thông số hiện tại từ Web (V21 = 1)
  if (syncRequested && Blynk.connected()) {
    syncRequested = false;
    Serial.println("[BLYNK] Nhan yeu cau dong bo (V21) -> Doc cam bien & gui toan bo trang thai...");
    SensorData data = readAllSensors();
    processAutomation(data);
    updateBlynkDeviceState();
    pushSettingsToBlynk();
    pushSensorDataToBlynk(data);
    Blynk.virtualWrite(V21, 0);
  }
}

void attachTimer(unsigned long intervalMs, TimerCallback callback) {
  blynkTimer.setInterval(intervalMs, callback);
}

// ==========================================
// CÁC HÀM XỬ LÝ LỆNH TỪ APP / WEB BLYNK
// ==========================================

// V0: Đèn chiếu sáng
BLYNK_WRITE(V0) {
  setLight(param.asInt() == 1);
}

// V1: Quạt thông gió
BLYNK_WRITE(V1) {
  setFan(param.asInt() == 1);
}

// V2: Bơm tưới cây
BLYNK_WRITE(V2) {
  setPump(param.asInt() == 1);
}

// V3: Máy sục khí
BLYNK_WRITE(V3) {
  setOxy(param.asInt() == 1);
}

// V4: Dừng động cơ mái che ngay tại chỗ
BLYNK_WRITE(V4) {
  if (param.asInt() == 1) {
    stopAwning();
    Blynk.virtualWrite(V4, 0);
  }
}

// V5: Mái che L298N (0 = Thu hết 0%, 1 = Mở hết 100%)
BLYNK_WRITE(V5) {
  if (param.asInt() == 1) {
    openAwning();
  } else {
    closeAwning();
  }
}

// V6: Bật/Tắt chế độ tự động hóa
BLYNK_WRITE(V6) {
  setAutoMode(param.asInt() == 1);
}

// V7: Đặt trực tiếp % độ mở mái che mục tiêu (0 - 100%)
BLYNK_WRITE(V7) {
  setAwningPercent(param.asInt());
}

// V8: Còi Buzzer thủ công
BLYNK_WRITE(V8) {
  setBuzzerManual(param.asInt() == 1);
}

// V20: Nhận chuỗi JSON cài đặt ngưỡng từ Web -> kiểm tra & lưu Flash
BLYNK_WRITE(V20) {
  const char* raw = param.asStr();
  if (applySettingsFromJson(raw)) {
    pushSettingsToBlynk();
    syncRequested = true; // Đọc lại cảm biến & áp dụng ngưỡng mới ngay lập tức
  } else {
    Serial.println("[SETTINGS] JSON khong hop le, giu nguyen cau hinh Flash.");
    pushSettingsToBlynk();
  }
}

// V21: Lệnh từ Web yêu cầu ESP32 gửi ngay toàn bộ trạng thái, cảm biến & cài đặt
BLYNK_WRITE(V21) {
  if (param.asInt() == 1) {
    syncRequested = true;
  }
}

// Khi ESP32 kết nối thành công:
// - Đồng bộ các relay & chế độ từ Blynk Cloud
// - KHÔNG sync V4/V5/V7/V20 để giữ nguyên % mái che & ngưỡng cài đặt trong Flash;
//   thay vào đó đẩy dữ liệu từ Flash lên Blynk/Web!
BLYNK_CONNECTED() {
  Serial.println("[BLYNK] Ket noi thanh cong! Dong bo trang thai...");
  Blynk.syncVirtual(V0, V1, V2, V3, V6, V8);
  updateBlynkAwningState();
  pushSettingsToBlynk();
  Blynk.virtualWrite(V21, 0);
}
