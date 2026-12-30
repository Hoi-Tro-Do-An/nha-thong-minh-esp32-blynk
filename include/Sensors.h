#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>

struct SensorData {
  // Nhiệt độ
  float waterTemp;            // °C - DS18B20 (nước)
  float airTemp;              // °C - DHT22 (không khí)
  float airHumidity;          // %RH - DHT22

  // Mưa (chân DO digital)
  int   rainValue;            // 0 (LOW) = có mưa, 1 (HIGH) = tạnh ráo
  bool  isRaining;            // true nếu có mưa

  // Đất
  int   soilRaw;              // 0 - 4095 (giá trị ADC thô)
  int   soilMoisturePercent;  // 0 - 100%

  // Mực nước bể (siêu âm)
  float waterDistanceCm;      // khoảng cách từ cảm biến tới mặt nước
  int   waterLevelPercent;    // 0 - 100%
  bool  isWaterLow;           // true nếu mực nước thấp

  // Cảm biến khói / khí gas (MQ-2 chân AO)
  int   smokeRaw;             // 0 - 4095 (giá trị ADC thô qua chia áp)
  bool  smokeDetected;        // true nếu smokeRaw >= SMOKE_THRESHOLD

  // Cảm biến ánh sáng (chân AO/DO trên D34)
  int   lightRaw;             // 0 - 4095 (giá trị ADC thô)
  int   lightPercent;         // 0 - 100% (100% = sáng mạnh, 0% = tối)
  bool  isDark;               // true nếu lightRaw >= LIGHT_DARK_THRESHOLD

  // PIR (phát hiện chuyển động)
  bool  motionDetected;       // true nếu OUT = HIGH (có chuyển động)
};

void initSensors();
SensorData readAllSensors();
const SensorData& getLatestSensorData();

#endif // SENSORS_H
