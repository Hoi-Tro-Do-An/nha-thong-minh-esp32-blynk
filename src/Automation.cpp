#include "Automation.h"
#include "Actuators.h"
#include "Config.h"
#include "Settings.h"
#include "BlynkHandler.h"

static bool autoMode = true;
static bool alarmMode = false;
static bool hasRainBaseline = false;
static bool lastRaining = false;

void initAutomation() {
  autoMode = true;
  alarmMode = false;
  hasRainBaseline = false;
  lastRaining = false;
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

  // 1. CẢNH BÁO KHÓI / KHÍ GAS (chân DO): bật còi & tắt đèn (không điều khiển quạt)
  if (data.smokeDetected) {
    alarmActive = true;
    if (getLightState()) {
      setLight(false);  // Tự động tắt đèn khi phát hiện khói / khí gas
      updateBlynkDeviceState();
    }
    Serial.println("[CANH BAO] Phat hien khoi / khi gas -> Bat coi, tat den!");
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
    // Lần đọc đầu tiên sau khởi động chỉ lấy mốc mưa hiện tại, KHÔNG tự chạy động cơ
    // để giữ nguyên % mái che đã lưu trong Flash nếu vừa mất điện.
    if (!hasRainBaseline) {
      hasRainBaseline = true;
      lastRaining = data.isRaining;
    } else if (data.isRaining != lastRaining) {
      lastRaining = data.isRaining;
      if (data.isRaining && getAwningPercent() < 100) {
        Serial.println("[AUTO] Phat hien mua -> Mo mai che 100%!");
        openAwning();
        updateBlynkDeviceState();
      } else if (!data.isRaining && getAwningPercent() > 0) {
        Serial.println("[AUTO] Tanh rao -> Thu mai che 0%!");
        closeAwning();
        updateBlynkDeviceState();
      }
    }

    const SystemSettings& cfg = getSettings();

    // B. Bơm tưới cây theo độ ẩm đất
    if (data.soilMoisturePercent < cfg.soilDryThreshold && !getPumpState()) {
      Serial.println("[AUTO] Dat kho -> Bat bom tuoi cay!");
      setPump(true);
      updateBlynkDeviceState();
    } else if (data.soilMoisturePercent > cfg.soilWetThreshold && getPumpState()) {
      Serial.println("[AUTO] Dat du am -> Tat bom tuoi cay!");
      setPump(false);
      updateBlynkDeviceState();
    }

    // C. Quạt thông gió theo nhiệt độ không khí DHT22
    if (!isnan(data.airTemp)) {
      if (data.airTemp > cfg.airTempHigh && !getFanState()) {
        Serial.println("[AUTO] Nhiet do khong khi cao -> Bat quat!");
        setFan(true);
        updateBlynkDeviceState();
      } else if (data.airTemp < cfg.airTempLow && getFanState()) {
        Serial.println("[AUTO] Nhiet do khong khi mat -> Tat quat!");
        setFan(false);
        updateBlynkDeviceState();
      }
    }

    // D. Sục khí theo nhiệt độ nước DS18B20
    if (data.waterTemp > cfg.waterTempHigh && !getOxyState()) {
      Serial.println("[AUTO] Nuoc am -> Bat may suc khi!");
      setOxy(true);
      updateBlynkDeviceState();
    } else if (data.waterTemp > -100.0f && data.waterTemp < cfg.waterTempLow && getOxyState()) {
      Serial.println("[AUTO] Nuoc mat -> Tat may suc khi!");
      setOxy(false);
      updateBlynkDeviceState();
    }

    // E. Đèn chiếu sáng tự động theo cảm biến ánh sáng (chỉ bật khi không có cảnh báo khói/gas)
    if (!data.smokeDetected) {
      if (data.isDark && !getLightState()) {
        Serial.println("[AUTO] Troi toi -> Bat den chieu sang!");
        setLight(true);
        updateBlynkDeviceState();
      } else if (!data.isDark && getLightState()) {
        Serial.println("[AUTO] Troi sang -> Tat den chieu sang!");
        setLight(false);
        updateBlynkDeviceState();
      }
    }
  }
}
