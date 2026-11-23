#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>

void initActuators();
void updateActuators();

// Điều khiển Relay
void setLight(bool state);
void setFan(bool state);
void setPump(bool state);
void setOxy(bool state);

bool getLightState();
bool getFanState();
bool getPumpState();
bool getOxyState();

// Điều khiển mái che (Driver cầu H L298N)
void openAwning();
void closeAwning();
void stopAwning();
bool isAwningOpen();

// Điều khiển Buzzer
void setBuzzerManual(bool state);
void triggerAlarm(bool on);

#endif // ACTUATORS_H
