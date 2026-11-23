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
    // A. Mái che tự động theo cảm biến mưa (L298N)
    if (data.isRaining && !isAwningOpen()) {
      Serial.println("[AUTO] Phat hien mua -> Mo mai che (Cuon ra)!");
      openAwning();
      updateBlynkDeviceState();
    } else if (!data.isRaining && isAwningOpen()) {
      Serial.println("[AUTO] Tanh rao -> Thu mai che (Cuon vao)!");
      closeAwning();
      updateBlynkDeviceState();
    }

    // B. Bơm tưới cây theo độ ẩm đất
    if (data.soilMoisturePercent < SOIL_DRY_THRESHOLD && !getPumpState()) {
      Serial.println("[AUTO] Dat kho -> Bat bom tuoi cay!");
      setPump(true);
      updateBlynkDeviceState();
    } else if (data.soilMoisturePercent > SOIL_WET_THRESHOLD && getPumpState()) {
      Serial.println("[AUTO] Dat du am -> Tat bom tuoi cay!");
      setPump(false);
      updateBlynkDeviceState();
    }

    // C. Quạt thông gió theo nhiệt độ không khí DHT22 (chỉ tắt khi không có cảnh báo cồn)
    if (!isnan(data.airTemp)) {
      if (data.airTemp > AIR_TEMP_HIGH && !getFanState()) {
        Serial.println("[AUTO] Nhiet do khong khi cao -> Bat quat!");
        setFan(true);
        updateBlynkDeviceState();
      } else if (!data.alcoholDetected && data.airTemp < AIR_TEMP_LOW && getFanState()) {
        Serial.println("[AUTO] Nhiet do khong khi mat -> Tat quat!");
        setFan(false);
        updateBlynkDeviceState();
      }
    }

    // D. Sục khí theo nhiệt độ nước DS18B20
    if (data.waterTemp > WATER_TEMP_HIGH && !getOxyState()) {
      Serial.println("[AUTO] Nuoc am -> Bat may suc khi!");
      setOxy(true);
      updateBlynkDeviceState();
    } else if (data.waterTemp > -100.0f && data.waterTemp < WATER_TEMP_LOW && getOxyState()) {
      Serial.println("[AUTO] Nuoc mat -> Tat may suc khi!");
      setOxy(false);
      updateBlynkDeviceState();
    }
  }
}
