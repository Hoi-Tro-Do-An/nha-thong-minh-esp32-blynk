#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>

struct SensorData {
  // Nhiệt độ
  float waterTemp;            // °C - DS18B20 (nước)
  float airTemp;              // °C - DHT22 (không khí)
  float airHumidity;          // %RH - DHT22

  // Mưa
  int   rainValue;            // 0 - 4095
  bool  isRaining;            // true nếu có mưa

  // Đất
  int   soilRaw;              // 0 - 4095 (giá trị ADC thô)
  int   soilMoisturePercent;  // 0 - 100%

  // Mực nước bể (siêu âm)
  float waterDistanceCm;      // khoảng cách từ cảm biến tới mặt nước
  int   waterLevelPercent;    // 0 - 100%
  bool  isWaterLow;           // true nếu mực nước thấp

  // MQ-3 (hơi cồn)
  bool  alcoholDetected;      // true nếu DO = LOW (vượt ngưỡng)

  // PIR (phát hiện chuyển động)
  bool  motionDetected;       // true nếu OUT = HIGH (có chuyển động)
};

void initSensors();
SensorData readAllSensors();
const SensorData& getLatestSensorData();

#endif // SENSORS_H
