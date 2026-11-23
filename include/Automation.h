#ifndef AUTOMATION_H
#define AUTOMATION_H

#include "Sensors.h"

void initAutomation();

void setAutoMode(bool enable);
bool isAutoMode();

void processAutomation(const SensorData& data);

#endif // AUTOMATION_H
