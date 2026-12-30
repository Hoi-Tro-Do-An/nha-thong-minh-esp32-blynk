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

// Hướng di chuyển của mái che
enum AwningDirection {
  AWNING_CLOSING = -1,
  AWNING_STOPPED = 0,
  AWNING_OPENING = 1
};

// Callback khi % hoặc trạng thái mái che thay đổi (để đồng bộ ngay lên Blynk/Web)
typedef void (*AwningStateCallback)(int percent, AwningDirection dir);

// Điều khiển mái che (Driver cầu H L298N) - căn thời gian 0-100% & lưu Flash
void openAwning();
void closeAwning();
void stopAwning();
void setAwningPercent(int targetPercent);
int  getAwningPercent();
AwningDirection getAwningDirection();
bool isAwningOpen();
bool isAwningHoming();
bool isLimitCloseTriggered();
void setAwningStateCallback(AwningStateCallback cb);

// Điều khiển Buzzer
void setBuzzerManual(bool state);
void triggerAlarm(bool on);

#endif // ACTUATORS_H
