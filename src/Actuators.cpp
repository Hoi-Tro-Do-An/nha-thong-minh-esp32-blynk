#include "Actuators.h"
#include "Config.h"

static bool stateLight = false;
static bool stateFan   = false;
static bool statePump  = false;
static bool stateOxy   = false;
static bool buzzerManual = false;
static bool buzzerAlarm  = false;

// Trạng thái cổng
static bool     gateOpen       = false;
static bool     gateRunning    = false;
static unsigned long gateStart = 0;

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

  pinMode(PIN_GATE_OPEN, OUTPUT);
  pinMode(PIN_GATE_CLOSE, OUTPUT);
  digitalWrite(PIN_GATE_OPEN, LOW);
  digitalWrite(PIN_GATE_CLOSE, LOW);

  Serial.println("[ACTUATOR] Khoi tao relay + dong co cong xong.");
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

void openGate() {
  digitalWrite(PIN_GATE_CLOSE, LOW);
  digitalWrite(PIN_GATE_OPEN, HIGH);
  gateOpen      = true;
  gateRunning   = true;
  gateStart     = millis();
  Serial.println("[ACTUATOR] Mo cong...");
}

void closeGate() {
  digitalWrite(PIN_GATE_OPEN, LOW);
  digitalWrite(PIN_GATE_CLOSE, HIGH);
  gateOpen      = false;
  gateRunning   = true;
  gateStart     = millis();
  Serial.println("[ACTUATOR] Dong cong...");
}

void stopGate() {
  digitalWrite(PIN_GATE_OPEN, LOW);
  digitalWrite(PIN_GATE_CLOSE, LOW);
  gateRunning = false;
  Serial.println("[ACTUATOR] Dung dong co cong.");
}

bool isGateOpen() { return gateOpen; }

// Gọi liên tục trong loop: tự dừng động cơ sau khi chạy hết hành trình
void updateActuators() {
  if (gateRunning && (millis() - gateStart >= GATE_RUN_MS)) {
    stopGate();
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
