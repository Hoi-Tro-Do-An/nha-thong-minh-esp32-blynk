/**********************************************************************************
 * DỰ ÁN NHÀ THÔNG MINH ĐA NĂNG DÙNG 1 ESP32 & BLYNK IOT (BẢN ARDUINO IDE - 1 FILE)
 *
 * THƯ VIỆN CẦN CÀI TRONG ARDUINO IDE (Library Manager):
 *  1. Blynk (by Volodymyr Shymanskyy)
 *  2. DallasTemperature (by Miles Burton)
 *  3. OneWire (by Jim Studt / Paul Stoffregen)
 *  4. DHT sensor library (by Adafruit)
 *  5. Adafruit Unified Sensor (by Adafruit)
 *
 * BOARD: ESP32 Dev Module (esp32 by Espressif Systems)
 * SERIAL MONITOR: 115200 baud
 **********************************************************************************/

// ==========================================
// 1. CẤU HÌNH BLYNK IOT & WIFI
//    (Phải đặt trước #include <BlynkSimpleEsp32.h>)
// ==========================================
#define BLYNK_TEMPLATE_ID   "TMPL6Q4JxeNQu"
#define BLYNK_TEMPLATE_NAME "Nha thong minh"
#define BLYNK_AUTH_TOKEN    "mnM5QXUVcOnD5jTrAOwNQsBAfWchEWiJ"
#define BLYNK_PRINT         Serial

// Thông tin mạng WiFi (2.4GHz)
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASS           "YOUR_WIFI_PASSWORD"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

// ==========================================
// 2. SƠ ĐỒ CHÂN PHẦN CỨNG
// ==========================================
// Khối cảm biến (Đầu vào)
#define PIN_RAIN            33  // Cảm biến mưa - AO (ADC1, dùng chung WiFi OK)
#define PIN_TRIG            26  // HC-SR04 Trig (đo mực nước bể)
#define PIN_ECHO            27  // HC-SR04 Echo (nhớ chia áp 5V -> 3.3V)
#define PIN_SOIL            32  // Cảm biến độ ẩm đất - AO
#define PIN_DS18B20         25  // Nhiệt độ nước DS18B20 (OneWire, trở 4.7k)
#define PIN_DHT              4  // DHT22 nhiệt độ + độ ẩm không khí (trở 10k)
#define PIN_MQ3             35  // MQ-3 chân DO (digital 0/1) - hơi cồn
#define PIN_PIR             34  // Cảm biến chuyển động PIR (HC-SR501: HIGH = có chuyển động)

#define DHT_TYPE        DHT22   // Đổi thành DHT11 nếu dùng DHT11

// Khối cơ cấu chấp hành (Đầu ra) - 4 kênh relay
#define PIN_RELAY_LIGHT      5  // Relay 1 - Đèn chiếu sáng
#define PIN_RELAY_FAN       18  // Relay 2 - Quạt thông gió
#define PIN_RELAY_PUMP      19  // Relay 3 - Bơm tưới cây
#define PIN_RELAY_OXY       21  // Relay 4 - Máy sục khí

// Động cơ DC mở/đóng cổng
#define PIN_GATE_OPEN       15  // Động cơ quay mở cổng (strapping pin)
#define PIN_GATE_CLOSE      12  // Động cơ quay đóng cổng (strapping pin)
#define GATE_RUN_MS       5000UL // Thời gian chạy hết hành trình (chỉnh theo cổng thực)

#define PIN_BUZZER          16  // Buzzer cảnh báo

// Relay 5V Active LOW: LOW = BẬT, HIGH = TẮT
#define RELAY_ON            LOW
#define RELAY_OFF           HIGH

// ==========================================
// 3. NGƯỠNG CÀI ĐẶT THAM SỐ
// ==========================================
#define RAIN_THRESHOLD      2000  // raw mưa < ngưỡng -> có mưa

#define SOIL_DRY_THRESHOLD    35  // Độ ẩm đất dưới 35% -> bật tưới
#define SOIL_WET_THRESHOLD    70  // Độ ẩm đất trên 70%  -> tắt tưới

// Mực nước bể: khoảng cách từ cảm biến xuống đáy bể (cm)
#define TANK_DEPTH_CM        100
#define WATER_LOW_PERCENT     20  // Dưới 20% -> cảnh báo cạn

// Chu kỳ đọc cảm biến & gửi Blynk (ms) - 20 giây để tiết kiệm quota Blynk
#define SENSOR_READ_INTERVAL  20000L

// ==========================================
// 4. CẤU TRÚC DỮ LIỆU & BIẾN TOÀN CỤC
// ==========================================
struct SensorData {
  float waterTemp;            // °C - DS18B20 (nước)
  float airTemp;              // °C - DHT22 (không khí)
  float airHumidity;          // %RH - DHT22
  int   rainValue;            // 0 - 4095
  bool  isRaining;            // true nếu có mưa
  int   soilMoisturePercent;  // 0 - 100%
  float waterDistanceCm;      // khoảng cách từ cảm biến tới mặt nước
  int   waterLevelPercent;    // 0 - 100%
  bool  isWaterLow;           // true nếu mực nước thấp
  bool  alcoholDetected;      // true nếu DO = LOW (vượt ngưỡng)
  bool  motionDetected;       // true nếu OUT = HIGH (có chuyển động)
};

OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18b20(&oneWire);
DHT dht(PIN_DHT, DHT_TYPE);
BlynkTimer blynkTimer;

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = WIFI_SSID;
char pass[] = WIFI_PASS;

SensorData currentData = {};

// Trạng thái thiết bị chấp hành
bool stateLight   = false;
bool stateFan     = false;
bool statePump    = false;
bool stateOxy     = false;
bool buzzerManual = false;
bool buzzerAlarm  = false;

// Trạng thái cổng
bool          gateOpen    = false;
bool          gateRunning = false;
unsigned long gateStart   = 0;

// Chế độ tự động
bool autoMode = true;

// ==========================================
// 5. ĐIỀU KHIỂN CƠ CẤU CHẤP HÀNH (ACTUATORS)
// ==========================================
void updateBuzzer() {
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

void openGate() {
  digitalWrite(PIN_GATE_CLOSE, LOW);
  digitalWrite(PIN_GATE_OPEN, HIGH);
  gateOpen    = true;
  gateRunning = true;
  gateStart   = millis();
  Serial.println("[ACTUATOR] Mo cong...");
}

void closeGate() {
  digitalWrite(PIN_GATE_OPEN, LOW);
  digitalWrite(PIN_GATE_CLOSE, HIGH);
  gateOpen    = false;
  gateRunning = true;
  gateStart   = millis();
  Serial.println("[ACTUATOR] Dong cong...");
}

void stopGate() {
  digitalWrite(PIN_GATE_OPEN, LOW);
  digitalWrite(PIN_GATE_CLOSE, LOW);
  gateRunning = false;
  Serial.println("[ACTUATOR] Dung dong co cong.");
}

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

// ==========================================
// 6. ĐỌC CẢM BIẾN (SENSORS)
// ==========================================
int readAnalogAvg(int pin) {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return (int)(sum / 8);
}

float readDistanceOnce() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long duration = pulseIn(PIN_ECHO, HIGH, 30000UL);
  if (duration == 0) return -1.0f;

  return (duration * 0.0343f) / 2.0f;  // cm
}

float readDistanceCm() {
  float samples[5];
  int valid = 0;

  for (int i = 0; i < 5; i++) {
    float d = readDistanceOnce();
    if (d > 0) samples[valid++] = d;
    delay(30);
  }

  if (valid == 0) return -1.0f;

  for (int i = 0; i < valid - 1; i++) {
    for (int j = i + 1; j < valid; j++) {
      if (samples[j] < samples[i]) {
        float t = samples[i];
        samples[i] = samples[j];
        samples[j] = t;
      }
    }
  }
  return samples[valid / 2];
}

void initSensors() {
  pinMode(PIN_MQ3, INPUT);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_RAIN, INPUT);
  pinMode(PIN_SOIL, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  analogSetAttenuation(ADC_11db);
  analogReadResolution(12);

  ds18b20.begin();
  ds18b20.setResolution(11);
  dht.begin();
}

SensorData readAllSensors() {
  // 1. Nhiệt độ nước DS18B20
  ds18b20.requestTemperatures();
  float tWater = ds18b20.getTempCByIndex(0);
  if (tWater != DEVICE_DISCONNECTED_C) {
    currentData.waterTemp = tWater;
  }

  // 2. DHT22 - nhiệt độ & độ ẩm không khí
  float tAir = dht.readTemperature();
  float hAir = dht.readHumidity();
  if (!isnan(tAir)) currentData.airTemp = tAir;
  if (!isnan(hAir)) currentData.airHumidity = hAir;

  // 3. Cảm biến mưa
  currentData.rainValue = readAnalogAvg(PIN_RAIN);
  currentData.isRaining = (currentData.rainValue < RAIN_THRESHOLD);

  // 4. Độ ẩm đất (điện dung)
  int rawSoil = readAnalogAvg(PIN_SOIL);
  int percent = map(rawSoil, 3200, 1400, 0, 100);
  currentData.soilMoisturePercent = constrain(percent, 0, 100);

  // 5. Mực nước bể (siêu âm)
  float dist = readDistanceCm();
  if (dist > 0) {
    currentData.waterDistanceCm = dist;
    int level = map((int)dist, TANK_DEPTH_CM, 0, 0, 100);
    currentData.waterLevelPercent = constrain(level, 0, 100);
    currentData.isWaterLow = (currentData.waterLevelPercent < WATER_LOW_PERCENT);
  }

  // 6. MQ-3 chân DO: LOW = vượt ngưỡng
  currentData.alcoholDetected = (digitalRead(PIN_MQ3) == LOW);

  // 7. PIR chuyển động: HIGH = có chuyển động
  currentData.motionDetected = (digitalRead(PIN_PIR) == HIGH);

  return currentData;
}

// ==========================================
// 7. ĐỒNG BỘ BLYNK IOT
// ==========================================
void updateBlynkDeviceState() {
  Blynk.virtualWrite(V0, stateLight ? 1 : 0);
  Blynk.virtualWrite(V1, stateFan   ? 1 : 0);
  Blynk.virtualWrite(V2, statePump  ? 1 : 0);
  Blynk.virtualWrite(V3, stateOxy   ? 1 : 0);
  Blynk.virtualWrite(V5, gateOpen   ? 1 : 0);
}

void pushSensorDataToBlynk(const SensorData& data) {
  Blynk.virtualWrite(V10, data.alcoholDetected ? "CO CON" : "Binh thuong");
  Blynk.virtualWrite(V11, data.airTemp);
  Blynk.virtualWrite(V12, data.isRaining ? "Có Mưa" : "Tạnh ráo");
  Blynk.virtualWrite(V13, data.soilMoisturePercent);
  Blynk.virtualWrite(V14, data.waterTemp);
  Blynk.virtualWrite(V15, data.isWaterLow ? "CẢNH BÁO: Cạn nước!" : "Mực nước tốt");
  Blynk.virtualWrite(V16, data.waterDistanceCm);
  Blynk.virtualWrite(V17, data.waterLevelPercent);
  Blynk.virtualWrite(V18, data.airHumidity);
  Blynk.virtualWrite(V19, data.motionDetected ? "Có chuyển động" : "Không có người");
}

// ==========================================
// 8. LOGIC TỰ ĐỘNG HÓA (AUTOMATION)
// ==========================================
void setAutoMode(bool enable) {
  autoMode = enable;
  Serial.printf("[AUTO] Che do tu dong: %s\n", autoMode ? "BAT" : "TAT");
}

void processAutomation(const SensorData& data) {
  bool alarmActive = false;

  // 1. Cảnh báo hơi cồn / khí gas (MQ-3 chân DO)
  if (data.alcoholDetected) {
    alarmActive = true;
    if (!stateFan) {
      setFan(true);   // Tự động bật quạt hút
      updateBlynkDeviceState();
    }
    Serial.println("[CANH BAO] MQ-3 phat hien hoi con / khi gas!");
  }

  // 2. Cảnh báo cạn nước bể (siêu âm)
  if (data.isWaterLow) {
    alarmActive = true;
    Serial.println("[CANH BAO] Muc nuoc be qua thap!");
  }

  triggerAlarm(alarmActive);

  // 3. Tự động hóa (nếu bật auto mode)
  if (autoMode) {
    // A. Bơm tưới cây theo độ ẩm đất
    if (data.soilMoisturePercent < SOIL_DRY_THRESHOLD && !statePump) {
      Serial.println("[AUTO] Dat kho -> Bat bom tuoi cay!");
      setPump(true);
      updateBlynkDeviceState();
    } else if (data.soilMoisturePercent > SOIL_WET_THRESHOLD && statePump) {
      Serial.println("[AUTO] Dat du am -> Tat bom tuoi cay!");
      setPump(false);
      updateBlynkDeviceState();
    }

    // B. Sục khí khi nước ấm
    if (data.waterTemp > 30.0f && !stateOxy) {
      Serial.println("[AUTO] Nuoc am -> Bat may suc khi!");
      setOxy(true);
      updateBlynkDeviceState();
    }
  }
}

// ==========================================
// 9. XỬ LÝ LỆNH TỪ APP / WEB BLYNK
// ==========================================
BLYNK_WRITE(V0) { setLight(param.asInt() == 1); }
BLYNK_WRITE(V1) { setFan(param.asInt() == 1); }
BLYNK_WRITE(V2) { setPump(param.asInt() == 1); }
BLYNK_WRITE(V3) { setOxy(param.asInt() == 1); }

BLYNK_WRITE(V5) {
  if (param.asInt() == 1) openGate();
  else closeGate();
}

BLYNK_WRITE(V6) { setAutoMode(param.asInt() == 1); }
BLYNK_WRITE(V8) { setBuzzerManual(param.asInt() == 1); }

BLYNK_CONNECTED() {
  Serial.println("[BLYNK] Ket noi thanh cong! Dong bo trang thai...");
  Blynk.syncVirtual(V0, V1, V2, V3, V5, V6, V8);
}

// ==========================================
// 10. CHU KỲ ĐỌC CẢM BIẾN & SETUP / LOOP
// ==========================================
void onTimerTick() {
  SensorData data = readAllSensors();
  processAutomation(data);
  pushSensorDataToBlynk(data);

  Serial.printf("[MONITOR] Mua: %4d (%s) | Dat: %2d%% | Nuoc: %.1f*C | KK: %.1f*C %.1f%% | Muc nuoc: %d%% (%.1fcm) | Con: %s | PIR: %s\n",
                data.rainValue,
                data.isRaining ? "MUA" : "TANH",
                data.soilMoisturePercent,
                data.waterTemp,
                data.airTemp,
                data.airHumidity,
                data.waterLevelPercent,
                data.waterDistanceCm,
                data.alcoholDetected ? "CO" : "KHONG",
                data.motionDetected ? "CO CHUYEN DONG" : "KHONG");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=======================================================");
  Serial.println("  KHOI DONG HE THONG NHA THONG MINH ESP32 (ARDUINO IDE)");
  Serial.println("=======================================================");

  initActuators();
  initSensors();
  autoMode = true;

  Serial.println("[BLYNK] Dang ket noi toi Blynk Cloud...");
  Blynk.begin(auth, ssid, pass);

  blynkTimer.setInterval(SENSOR_READ_INTERVAL, onTimerTick);

  Serial.println("[SYSTEM] He thong da san sang!");
}

void loop() {
  updateActuators();
  Blynk.run();
  blynkTimer.run();
}
