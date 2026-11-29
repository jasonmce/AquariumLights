#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

#include <Arduino.h>

class TimeManager {
public:
  virtual ~TimeManager() = default;

  virtual void begin() = 0;
  virtual void update() = 0;

  virtual bool isWiFiConnected() const = 0;
  virtual bool isTimeAvailable() = 0;
  virtual bool hasEverSyncedTime() const = 0;

  virtual int getMinutesSinceMidnight() = 0;
  virtual int getSecondsSinceMidnight() = 0;
  virtual String getFormattedTime() = 0;
  virtual void printStatus(Stream& out = Serial) = 0;
};

#endif
