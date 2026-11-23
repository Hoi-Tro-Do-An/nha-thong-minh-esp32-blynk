#include "Automation.h"
#include "Actuators.h"
#include "Config.h"
#include "BlynkHandler.h"

static bool autoMode = true;
static bool alarmMode = false;

void initAutomation() {
  autoMode = true;
  alarmMode = false;
}

void setAutoMode(bool enable) {
  autoMode = enable;
  Serial.printf("[AUTO] Che do tu dong: %s\n", autoMode ? "BAT" : "TAT");
}

bool isAutoMode() {
  return autoMode;
}

void processAutomation(const SensorData& data) {
  bool alarmActive = false;

  // 1. CẢNH BÁO HƠI CỒN / KHÍ GAS (MQ-3 chân DO)
  if (data.alcoholDetected) {
    alarmActive = true;
    if (!getFanState()) {
      setFan(true);   // Tự động bật quạt hút
      updateBlynkDeviceState();
    }
    Serial.println("[CANH BAO] MQ-3 phat hien hoi con / khi gas!");
  }

  // 2. CẢNH BÁO CẠN NƯỚC BỂ (siêu âm)
  if (data.isWaterLow) {
    alarmActive = true;
    Serial.println("[CANH BAO] Muc nuoc be qua thap!");
  }

  triggerAlarm(alarmActive);

  // 3. TỰ ĐỘNG HÓA (nếu bật auto mode)
  if (autoMode) {
    // A. Bơm tưới cây theo độ ẩm đất
    if (data.soilMoisturePercent < SOIL_DRY_THRESHOLD && !getPumpState()) {
      Serial.println("[AUTO] Dat kho -> Bat bom tuoi cay!");
      setPump(true);
      updateBlynkDeviceState();
    } else if (data.soilMoisturePercent > SOIL_WET_THRESHOLD && getPumpState()) {
      Serial.println("[AUTO] Dat du am -> Tat bom tuoi cay!");
      setPump(false);
      updateBlynkDeviceState();
    }

    // B. Sục khí khi nước ấm (cá dễ stress khi nhiệt độ cao)
    if (data.waterTemp > 30.0f && !getOxyState()) {
      Serial.println("[AUTO] Nuoc am -> Bat may suc khi!");
      setOxy(true);
      updateBlynkDeviceState();
    }
  }
}
