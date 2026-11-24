#ifndef BLYNK_HANDLER_H
#define BLYNK_HANDLER_H

#include "Sensors.h"

typedef void (*TimerCallback)();

void initBlynk();
void runBlynk();
void attachTimer(unsigned long intervalMs, TimerCallback callback);
void pushSensorDataToBlynk(const SensorData& data);
void updateBlynkDeviceState();
void updateBlynkAwningState();
void pushSettingsToBlynk();

#endif // BLYNK_HANDLER_H
