#include "Sensors.h"
#include "Config.h"
#include "Settings.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

static OneWire oneWire(PIN_DS18B20);
static DallasTemperature ds18b20(&oneWire);
static DHT dht(PIN_DHT, DHT_TYPE);

static SensorData currentData;

// Đọc analog trung bình 8 mẫu để giảm nhiễu
static int readAnalogAvg(int pin) {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return (int)(sum / 8);
}

// Đọc HC-SR04 một lần, trả về -1 nếu không có echo
static float readDistanceOnce() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long duration = pulseIn(PIN_ECHO, HIGH, 30000UL);
  if (duration == 0) return -1.0f;

  return (duration * 0.0343f) / 2.0f;   // cm
}

// Trung vị 5 lần đo để loại nhiễu
static float readDistanceCm() {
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
  pinMode(PIN_SMOKE, INPUT);
  pinMode(PIN_LIGHT, INPUT);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_RAIN, INPUT);
  pinMode(PIN_SOIL, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  analogSetAttenuation(ADC_11db);
  analogSetPinAttenuation(PIN_SOIL, ADC_11db);
  analogSetPinAttenuation(PIN_LIGHT, ADC_11db);
  analogSetPinAttenuation(PIN_SMOKE, ADC_11db);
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

  const SystemSettings& cfg = getSettings();

  // 3. Cảm biến mưa (chân DO digital: LOW = có mưa, HIGH = tạnh ráo)
  currentData.rainValue = digitalRead(PIN_RAIN);
  currentData.isRaining = (currentData.rainValue == LOW);

  // 4. Độ ẩm đất (chân AO analog: mốc khô/ướt cấu hình trong Config.h)
  currentData.soilRaw = readAnalogAvg(PIN_SOIL);
  int percent = map(currentData.soilRaw, SOIL_RAW_DRY, SOIL_RAW_WET, 0, 100);
  currentData.soilMoisturePercent = constrain(percent, 0, 100);

  // 5. Mực nước bể (siêu âm)
  float dist = readDistanceCm();
  if (dist > 0) {
    currentData.waterDistanceCm = dist;
    // Cảm biến đặt trên miệng bể: nước càng đầy thì khoảng cách càng nhỏ
    int level = map((int)dist, cfg.tankDepthCm, 0, 0, 100);
    currentData.waterLevelPercent = constrain(level, 0, 100);
    currentData.isWaterLow = (currentData.waterLevelPercent < cfg.waterLowPercent);
  }

  // 6. Cảm biến khói / khí gas MQ-2 chân AO (qua chia áp)
  currentData.smokeRaw = readAnalogAvg(PIN_SMOKE);
  currentData.smokeDetected = (currentData.smokeRaw >= SMOKE_THRESHOLD);

  // 7. Cảm biến ánh sáng chân AO/DO (D34): càng tối raw càng cao (0..4095)
  currentData.lightRaw = readAnalogAvg(PIN_LIGHT);
  currentData.lightPercent = constrain(map(currentData.lightRaw, 4095, 0, 0, 100), 0, 100);
  currentData.isDark = (currentData.lightRaw >= cfg.lightDarkThreshold);

  // 8. PIR chuyển động: HIGH = có chuyển động
  currentData.motionDetected = (digitalRead(PIN_PIR) == HIGH);

  return currentData;
}

const SensorData& getLatestSensorData() {
  return currentData;
}
