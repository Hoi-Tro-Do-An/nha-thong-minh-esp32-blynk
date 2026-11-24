#include "Actuators.h"
#include "Config.h"
#include "Settings.h"
#include <Preferences.h>
#include <math.h>

static bool stateLight   = false;
static bool stateFan     = false;
static bool statePump    = false;
static bool stateOxy     = false;
static bool buzzerManual = false;
static bool buzzerAlarm  = false;

// Trạng thái mái che (L298N) - tính % theo thời gian và lưu Flash (NVS)
static Preferences          awningPrefs;
static float                awningPosition      = 0.0f;  // 0.0% (đóng hết) -> 100.0% (mở hết)
static float                awningTarget        = 0.0f;  // Mục tiêu % đang chạy tới
static AwningDirection      awningDir           = AWNING_STOPPED;
static unsigned long        awningLastTickMs    = 0;
static unsigned long        lastFlashSaveMs     = 0;
static unsigned long        lastReportMs        = 0;
static float                lastSavedPosition   = -1.0f;
static int                  lastReportedPercent = -1;
static AwningStateCallback  awningCallback      = nullptr;

static void updateBuzzer() {
  digitalWrite(PIN_BUZZER, (buzzerManual || buzzerAlarm) ? HIGH : LOW);
}

static void saveAwningPositionToFlash(bool force) {
  if (!force && fabsf(awningPosition - lastSavedPosition) < 1.0f) {
    return;
  }
  awningPrefs.putFloat("awning_pct", awningPosition);
  lastSavedPosition = awningPosition;
  lastFlashSaveMs   = millis();
}

static void notifyAwningCallback(bool force) {
  int pct = getAwningPercent();
  if (awningCallback && (force || pct != lastReportedPercent)) {
    lastReportedPercent = pct;
    awningCallback(pct, awningDir);
  }
}

// Cập nhật vị trí % dựa trên thời gian đã trôi qua kể từ lần tính gần nhất
static void updateAwningPositionNow() {
  if (awningDir == AWNING_STOPPED) {
    return;
  }
  unsigned long now = millis();
  unsigned long dt  = now - awningLastTickMs;
  awningLastTickMs  = now;

  if (dt == 0) {
    return;
  }

  const SystemSettings& cfg = getSettings();
  if (awningDir == AWNING_OPENING) {
    float step = (cfg.awningOpenMs > 0)
                   ? ((float)dt * 100.0f / (float)cfg.awningOpenMs)
                   : 100.0f;
    awningPosition += step;
    if (awningPosition > 100.0f) {
      awningPosition = 100.0f;
    }
  } else if (awningDir == AWNING_CLOSING) {
    float step = (cfg.awningCloseMs > 0)
                   ? ((float)dt * 100.0f / (float)cfg.awningCloseMs)
                   : 100.0f;
    awningPosition -= step;
    if (awningPosition < 0.0f) {
      awningPosition = 0.0f;
    }
  }
}

void initActuators() {
  pinMode(PIN_RELAY_LIGHT, OUTPUT);
  pinMode(PIN_RELAY_FAN, OUTPUT);
  pinMode(PIN_RELAY_PUMP, OUTPUT);
  pinMode(PIN_RELAY_OXY, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  digitalWrite(PIN_RELAY_LIGHT, RELAY_OFF);
  digitalWrite(PIN_RELAY_FAN, RELAY_OFF);
  digitalWrite(PIN_RELAY_PUMP, RELAY_OFF);
  digitalWrite(PIN_RELAY_OXY, RELAY_OFF);
  digitalWrite(PIN_BUZZER, LOW);

  // Đảm bảo động cơ mái che dừng hoàn toàn khi khởi động / có điện lại
  pinMode(PIN_AWNING_OPEN, OUTPUT);
  pinMode(PIN_AWNING_CLOSE, OUTPUT);
  digitalWrite(PIN_AWNING_OPEN, LOW);
  digitalWrite(PIN_AWNING_CLOSE, LOW);

  // Đọc lại % mái che đã lưu trong Flash (NVS) và giữ nguyên vị trí
  awningPrefs.begin("smarthome", false);
  float saved = awningPrefs.getFloat("awning_pct", 0.0f);
  if (isnan(saved) || saved < 0.0f) {
    saved = 0.0f;
  } else if (saved > 100.0f) {
    saved = 100.0f;
  }
  awningPosition    = saved;
  awningTarget      = saved;
  lastSavedPosition = saved;
  awningDir         = AWNING_STOPPED;

  Serial.printf("[ACTUATOR] Khoi tao relay + mai che (L298N) xong. Vi tri tu Flash: %d%% (Giu nguyen)\n",
                getAwningPercent());
}

void setLight(bool state) {
  stateLight = state;
  digitalWrite(PIN_RELAY_LIGHT, stateLight ? RELAY_ON : RELAY_OFF);
}

void setFan(bool state) {
  stateFan = state;
  digitalWrite(PIN_RELAY_FAN, stateFan ? RELAY_ON : RELAY_OFF);
}

void setPump(bool state) {
  statePump = state;
  digitalWrite(PIN_RELAY_PUMP, statePump ? RELAY_ON : RELAY_OFF);
}

void setOxy(bool state) {
  stateOxy = state;
  digitalWrite(PIN_RELAY_OXY, stateOxy ? RELAY_ON : RELAY_OFF);
}

bool getLightState() { return stateLight; }
bool getFanState()   { return stateFan; }
bool getPumpState()  { return statePump; }
bool getOxyState()   { return stateOxy; }

void setAwningPercent(int targetPercent) {
  // Cập nhật chính xác vị trí hiện tại trước khi đổi lệnh
  updateAwningPositionNow();

  if (targetPercent < 0)   targetPercent = 0;
  if (targetPercent > 100) targetPercent = 100;

  float target = (float)targetPercent;

  // Nếu đã ở đúng vị trí mục tiêu -> dừng luôn
  if (fabsf(target - awningPosition) < 0.5f) {
    awningPosition = target;
    stopAwning();
    return;
  }

  AwningDirection newDir = (target > awningPosition) ? AWNING_OPENING : AWNING_CLOSING;

  // Bảo vệ cầu H L298N nếu đảo chiều đột ngột khi đang chạy
  if (awningDir != AWNING_STOPPED && awningDir != newDir) {
    digitalWrite(PIN_AWNING_OPEN, LOW);
    digitalWrite(PIN_AWNING_CLOSE, LOW);
    delay(50);
  }

  awningTarget     = target;
  awningDir        = newDir;
  awningLastTickMs = millis();
  lastFlashSaveMs  = awningLastTickMs;
  lastReportMs     = awningLastTickMs;

  if (newDir == AWNING_OPENING) {
    digitalWrite(PIN_AWNING_CLOSE, LOW);
    digitalWrite(PIN_AWNING_OPEN, HIGH);
    Serial.printf("[ACTUATOR] Mo mai che: %d%% -> %d%%\n", getAwningPercent(), targetPercent);
  } else {
    digitalWrite(PIN_AWNING_OPEN, LOW);
    digitalWrite(PIN_AWNING_CLOSE, HIGH);
    Serial.printf("[ACTUATOR] Thu mai che: %d%% -> %d%%\n", getAwningPercent(), targetPercent);
  }

  notifyAwningCallback(true);
}

void openAwning() {
  setAwningPercent(100);
}

void closeAwning() {
  setAwningPercent(0);
}

void stopAwning() {
  updateAwningPositionNow();
  digitalWrite(PIN_AWNING_OPEN, LOW);
  digitalWrite(PIN_AWNING_CLOSE, LOW);
  awningDir    = AWNING_STOPPED;
  awningTarget = awningPosition;
  saveAwningPositionToFlash(true);
  Serial.printf("[ACTUATOR] Dung dong co mai che tai %d%% (Da luu Flash).\n", getAwningPercent());
  notifyAwningCallback(true);
}

int getAwningPercent() {
  int pct = (int)lroundf(awningPosition);
  if (pct < 0)   return 0;
  if (pct > 100) return 100;
  return pct;
}

AwningDirection getAwningDirection() {
  return awningDir;
}

bool isAwningOpen() {
  return getAwningPercent() > 0;
}

void setAwningStateCallback(AwningStateCallback cb) {
  awningCallback = cb;
}

// Gọi liên tục trong loop: cập nhật % theo thời gian, lưu Flash định kỳ, tự dừng khi tới đích
void updateActuators() {
  if (awningDir == AWNING_STOPPED) {
    return;
  }

  updateAwningPositionNow();

  bool reached = false;
  if (awningDir == AWNING_OPENING && awningPosition >= awningTarget) {
    awningPosition = awningTarget;
    reached = true;
  } else if (awningDir == AWNING_CLOSING && awningPosition <= awningTarget) {
    awningPosition = awningTarget;
    reached = true;
  }

  if (reached) {
    digitalWrite(PIN_AWNING_OPEN, LOW);
    digitalWrite(PIN_AWNING_CLOSE, LOW);
    awningDir = AWNING_STOPPED;
    saveAwningPositionToFlash(true);
    Serial.printf("[ACTUATOR] Mai che da den muc tieu: %d%% (Da luu Flash).\n", getAwningPercent());
    notifyAwningCallback(true);
    return;
  }

  unsigned long now = millis();
  // Lưu Flash định kỳ khi đang chạy để nếu mất điện đột ngột vẫn nhớ gần đúng %
  if (now - lastFlashSaveMs >= AWNING_FLASH_SAVE_MS) {
    saveAwningPositionToFlash(false);
  }
  // Cập nhật % lên Blynk/Web định kỳ khi đang chạy
  if (now - lastReportMs >= AWNING_REPORT_MS) {
    lastReportMs = now;
    notifyAwningCallback(false);
  }
}

void setBuzzerManual(bool state) {
  buzzerManual = state;
  updateBuzzer();
}

void triggerAlarm(bool on) {
  buzzerAlarm = on;
  updateBuzzer();
}
