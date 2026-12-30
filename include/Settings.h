#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>

struct SystemSettings {
  int           rainThreshold;     // raw mưa < ngưỡng -> có mưa (100..4095)
  int           lightDarkThreshold;// raw ánh sáng >= ngưỡng -> trời tối, bật đèn (100..4095)
  int           soilDryThreshold;  // % độ ẩm đất < ngưỡng -> bật bơm (0..95)
  int           soilWetThreshold;  // % độ ẩm đất > ngưỡng -> tắt bơm (5..100)
  int           tankDepthCm;       // Chiều sâu bể nước từ cảm biến tới đáy (cm)
  int           waterLowPercent;   // % mực nước < ngưỡng -> cảnh báo cạn (5..95)
  float         airTempHigh;       // °C không khí > ngưỡng -> bật quạt
  float         airTempLow;        // °C không khí < ngưỡng -> tắt quạt
  float         waterTempHigh;     // °C nước > ngưỡng -> bật máy sục khí
  float         waterTempLow;      // °C nước < ngưỡng -> tắt máy sục khí
  unsigned long awningOpenMs;      // Thời gian mở hết mái che 0% -> 100% (ms)
  unsigned long awningCloseMs;     // Thời gian thu hết mái che 100% -> 0% (ms)
};

void initSettings();
const SystemSettings& getSettings();
void saveSettings(const SystemSettings& newSettings);
void resetSettingsToDefault();

String settingsToJson();
bool   applySettingsFromJson(const char* json);

#endif // SETTINGS_H
