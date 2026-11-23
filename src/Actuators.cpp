#include "Actuators.h"
#include "Config.h"

static bool stateLight = false;
static bool stateFan   = false;
static bool statePump  = false;
static bool stateOxy   = false;
static bool buzzerManual = false;
static bool buzzerAlarm  = false;

// Trạng thái mái che (L298N)
static bool          awningOpen    = false;
static bool          awningRunning = false;
static unsigned long awningStart   = 0;

static void updateBuzzer() {
  digitalWrite(PIN_BUZZER, (buzzerManual || buzzerAlarm) ? HIGH : LOW);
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

  pinMode(PIN_AWNING_OPEN, OUTPUT);
  pinMode(PIN_AWNING_CLOSE, OUTPUT);
  digitalWrite(PIN_AWNING_OPEN, LOW);
  digitalWrite(PIN_AWNING_CLOSE, LOW);

  Serial.println("[ACTUATOR] Khoi tao relay + dong co mai che (L298N) xong.");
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

void openAwning() {
  digitalWrite(PIN_AWNING_CLOSE, LOW);
  digitalWrite(PIN_AWNING_OPEN, HIGH);
  awningOpen    = true;
  awningRunning = true;
  awningStart   = millis();
  Serial.println("[ACTUATOR] Mo mai che (Cuon ra)...");
}

void closeAwning() {
  digitalWrite(PIN_AWNING_OPEN, LOW);
  digitalWrite(PIN_AWNING_CLOSE, HIGH);
  awningOpen    = false;
  awningRunning = true;
  awningStart   = millis();
  Serial.println("[ACTUATOR] Thu mai che (Cuon vao)...");
}

void stopAwning() {
  digitalWrite(PIN_AWNING_OPEN, LOW);
  digitalWrite(PIN_AWNING_CLOSE, LOW);
  awningRunning = false;
  Serial.println("[ACTUATOR] Dung dong co mai che.");
}

bool isAwningOpen() { return awningOpen; }

// Gọi liên tục trong loop: tự dừng động cơ sau khi chạy hết hành trình
void updateActuators() {
  if (awningRunning && (millis() - awningStart >= AWNING_RUN_MS)) {
    stopAwning();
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
