#include "Settings.h"
#include "Config.h"
#include <Preferences.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static Preferences    settingsPrefs;
static SystemSettings currentSettings;

static SystemSettings getDefaultSettings() {
  SystemSettings s;
  s.rainThreshold      = RAIN_THRESHOLD;
  s.lightDarkThreshold = LIGHT_DARK_THRESHOLD;
  s.soilDryThreshold   = SOIL_DRY_THRESHOLD;
  s.soilWetThreshold = SOIL_WET_THRESHOLD;
  s.tankDepthCm      = TANK_DEPTH_CM;
  s.waterLowPercent  = WATER_LOW_PERCENT;
  s.airTempHigh      = AIR_TEMP_HIGH;
  s.airTempLow       = AIR_TEMP_LOW;
  s.waterTempHigh    = WATER_TEMP_HIGH;
  s.waterTempLow     = WATER_TEMP_LOW;
  s.awningOpenMs     = AWNING_FULL_OPEN_MS;
  s.awningCloseMs    = AWNING_FULL_CLOSE_MS;
  return s;
}

static void validateAndClamp(SystemSettings& s) {
  s.rainThreshold      = constrain(s.rainThreshold, 100, 4095);
  s.lightDarkThreshold = constrain(s.lightDarkThreshold, 100, 4095);
  s.soilDryThreshold   = constrain(s.soilDryThreshold, 0, 95);
  s.soilWetThreshold = constrain(s.soilWetThreshold, 5, 100);
  if (s.soilDryThreshold >= s.soilWetThreshold) {
    s.soilWetThreshold = min(100, s.soilDryThreshold + 5);
  }

  s.tankDepthCm     = constrain(s.tankDepthCm, 10, 500);
  s.waterLowPercent = constrain(s.waterLowPercent, 5, 95);

  if (isnan(s.airTempLow))  s.airTempLow  = AIR_TEMP_LOW;
  if (isnan(s.airTempHigh)) s.airTempHigh = AIR_TEMP_HIGH;
  s.airTempLow  = constrain(s.airTempLow, 0.0f, 60.0f);
  s.airTempHigh = constrain(s.airTempHigh, 5.0f, 70.0f);
  if (s.airTempLow >= s.airTempHigh) {
    s.airTempHigh = s.airTempLow + 1.0f;
  }

  if (isnan(s.waterTempLow))  s.waterTempLow  = WATER_TEMP_LOW;
  if (isnan(s.waterTempHigh)) s.waterTempHigh = WATER_TEMP_HIGH;
  s.waterTempLow  = constrain(s.waterTempLow, 0.0f, 60.0f);
  s.waterTempHigh = constrain(s.waterTempHigh, 5.0f, 70.0f);
  if (s.waterTempLow >= s.waterTempHigh) {
    s.waterTempHigh = s.waterTempLow + 1.0f;
  }

  if (s.awningOpenMs  < 500UL)   s.awningOpenMs  = 500UL;
  if (s.awningOpenMs  > 60000UL) s.awningOpenMs  = 60000UL;
  if (s.awningCloseMs < 500UL)   s.awningCloseMs = 500UL;
  if (s.awningCloseMs > 60000UL) s.awningCloseMs = 60000UL;
}

static void writeToFlash(const SystemSettings& s) {
  settingsPrefs.putInt("rain", s.rainThreshold);
  settingsPrefs.putInt("lightDark", s.lightDarkThreshold);
  settingsPrefs.putInt("soilDry", s.soilDryThreshold);
  settingsPrefs.putInt("soilWet", s.soilWetThreshold);
  settingsPrefs.putInt("tankCm", s.tankDepthCm);
  settingsPrefs.putInt("waterLow", s.waterLowPercent);
  settingsPrefs.putFloat("airHi", s.airTempHigh);
  settingsPrefs.putFloat("airLo", s.airTempLow);
  settingsPrefs.putFloat("watHi", s.waterTempHigh);
  settingsPrefs.putFloat("watLo", s.waterTempLow);
  settingsPrefs.putULong("awnOpen", s.awningOpenMs);
  settingsPrefs.putULong("awnClose", s.awningCloseMs);
}

void initSettings() {
  settingsPrefs.begin("settings", false);
  SystemSettings def = getDefaultSettings();

  currentSettings.rainThreshold      = settingsPrefs.getInt("rain", def.rainThreshold);
  currentSettings.lightDarkThreshold = settingsPrefs.getInt("lightDark", def.lightDarkThreshold);
  currentSettings.soilDryThreshold   = settingsPrefs.getInt("soilDry", def.soilDryThreshold);
  currentSettings.soilWetThreshold = settingsPrefs.getInt("soilWet", def.soilWetThreshold);
  currentSettings.tankDepthCm      = settingsPrefs.getInt("tankCm", def.tankDepthCm);
  currentSettings.waterLowPercent  = settingsPrefs.getInt("waterLow", def.waterLowPercent);
  currentSettings.airTempHigh      = settingsPrefs.getFloat("airHi", def.airTempHigh);
  currentSettings.airTempLow       = settingsPrefs.getFloat("airLo", def.airTempLow);
  currentSettings.waterTempHigh    = settingsPrefs.getFloat("watHi", def.waterTempHigh);
  currentSettings.waterTempLow     = settingsPrefs.getFloat("watLo", def.waterTempLow);
  currentSettings.awningOpenMs     = settingsPrefs.getULong("awnOpen", def.awningOpenMs);
  currentSettings.awningCloseMs    = settingsPrefs.getULong("awnClose", def.awningCloseMs);

  validateAndClamp(currentSettings);
  Serial.printf("[SETTINGS] Da nap tu Flash: %s\n", settingsToJson().c_str());
}

const SystemSettings& getSettings() {
  return currentSettings;
}

void saveSettings(const SystemSettings& newSettings) {
  currentSettings = newSettings;
  validateAndClamp(currentSettings);
  writeToFlash(currentSettings);
  Serial.printf("[SETTINGS] Da luu vao Flash: %s\n", settingsToJson().c_str());
}

void resetSettingsToDefault() {
  saveSettings(getDefaultSettings());
}

String settingsToJson() {
  char buf[260];
  snprintf(buf, sizeof(buf),
           "{\"rain\":%d,\"lightDark\":%d,\"soilDry\":%d,\"soilWet\":%d,\"tankCm\":%d,\"waterLow\":%d,"
           "\"airHi\":%.1f,\"airLo\":%.1f,\"watHi\":%.1f,\"watLo\":%.1f,"
           "\"awnOpen\":%lu,\"awnClose\":%lu}",
           currentSettings.rainThreshold,
           currentSettings.lightDarkThreshold,
           currentSettings.soilDryThreshold,
           currentSettings.soilWetThreshold,
           currentSettings.tankDepthCm,
           currentSettings.waterLowPercent,
           currentSettings.airTempHigh,
           currentSettings.airTempLow,
           currentSettings.waterTempHigh,
           currentSettings.waterTempLow,
           currentSettings.awningOpenMs,
           currentSettings.awningCloseMs);
  return String(buf);
}

// Bộ phân tích JSON gọn nhẹ (không cần thư viện ngoài) cho các trường số
static bool extractNumber(const char* json, const char* key, double& outVal) {
  char pattern[32];
  snprintf(pattern, sizeof(pattern), "\"%s\"", key);
  const char* pos = strstr(json, pattern);
  if (!pos) return false;
  pos = strchr(pos + strlen(pattern), ':');
  if (!pos) return false;
  pos++;
  while (*pos == ' ' || *pos == '\t') pos++;
  char* endPtr = nullptr;
  double val = strtod(pos, &endPtr);
  if (endPtr == pos) return false;
  outVal = val;
  return true;
}

bool applySettingsFromJson(const char* json) {
  if (!json || json[0] == '\0') return false;

  SystemSettings s = currentSettings;
  double val = 0;
  int matched = 0;

  if (extractNumber(json, "rain", val))      { s.rainThreshold      = (int)lround(val); matched++; }
  if (extractNumber(json, "lightDark", val)) { s.lightDarkThreshold = (int)lround(val); matched++; }
  if (extractNumber(json, "soilDry", val))   { s.soilDryThreshold   = (int)lround(val); matched++; }
  if (extractNumber(json, "soilWet", val))  { s.soilWetThreshold = (int)lround(val); matched++; }
  if (extractNumber(json, "tankCm", val))   { s.tankDepthCm      = (int)lround(val); matched++; }
  if (extractNumber(json, "waterLow", val)) { s.waterLowPercent  = (int)lround(val); matched++; }
  if (extractNumber(json, "airHi", val))    { s.airTempHigh      = (float)val;       matched++; }
  if (extractNumber(json, "airLo", val))    { s.airTempLow       = (float)val;       matched++; }
  if (extractNumber(json, "watHi", val))    { s.waterTempHigh    = (float)val;       matched++; }
  if (extractNumber(json, "watLo", val))    { s.waterTempLow     = (float)val;       matched++; }
  if (extractNumber(json, "awnOpen", val))  { s.awningOpenMs     = (unsigned long)val; matched++; }
  if (extractNumber(json, "awnClose", val)) { s.awningCloseMs    = (unsigned long)val; matched++; }

  if (matched == 0) return false;

  saveSettings(s);
  return true;
}
