#ifndef TEST_TIME_MANAGER_H
#define TEST_TIME_MANAGER_H

#include <Arduino.h>
#include "TimeManager.h"

class TestTimeManager : public TimeManager {
public:

  TestTimeManager() {}
  void begin() override {}
  void update() override { currentTimeSeconds = normalize(currentTimeSeconds + incrementSeconds); }

  bool isWiFiConnected() const override { return true; }
  bool isTimeAvailable() override { return true; }
  bool hasEverSyncedTime() const override { return true; }
  void setCurrentTimeMins(int mins) { currentTimeSeconds = normalize(mins * 60);}
  void setIncrementMins(int minutes) { incrementSeconds = minutes * 60;}
  void setIncrementSeconds(int seconds) { incrementSeconds = seconds;}

  int getMinutesSinceMidnight() override { return currentTimeSeconds / 60; }
  int getSecondsSinceMidnight() override { return currentTimeSeconds; }
  String getFormattedTime() override {
      char buffer[32];
      sprintf(buffer, "%02d:%02d:%02d", currentTimeSeconds / (60 * 60), currentTimeSeconds / 60 % 60, currentTimeSeconds % 60);
      return buffer;
  }
  void printStatus(Stream& out = Serial) override { out.println("TestTimeManager"); }

private:
  static constexpr int SECONDS_PER_DAY = 24 * 60 * 60;
  static int normalize(int seconds) { return (seconds % SECONDS_PER_DAY + SECONDS_PER_DAY) % SECONDS_PER_DAY; }
  int currentTimeSeconds = 0;
  int incrementSeconds = 600;
};

#endif
