#ifndef AQUARIUM_TIME_MANAGER_H
#define AQUARIUM_TIME_MANAGER_H

#include <Arduino.h>
#include <time.h>
#include "TimeManager.h"

#if defined(ARDUINO_ARCH_ESP8266)
#include <ESP8266WiFi.h>
#elif defined(ARDUINO_ARCH_ESP32)
#include <WiFi.h>
#else
#error "AquariumTimeManager currently supports ESP8266 or ESP32 targets only."
#endif

class AquariumTimeManager : public TimeManager {
public:
  AquariumTimeManager(
    const char* wifiSsid,
    const char* wifiPassword,
    const char* ntpServer1,
    const char* ntpServer2,
    const char* tzInfo
  );

  void begin() override;
  void update() override;

  bool isWiFiConnected() const override;
  bool isTimeAvailable() override;
  bool hasEverSyncedTime() const override;

  bool getLocalTimeInfo(struct tm& timeinfo);
  int getMinutesSinceMidnight() override;
  int getSecondsSinceMidnight() override;
  String getFormattedTime() override;
  void printStatus(Stream& out = Serial) override;

private:
  const char* _wifiSsid;
  const char* _wifiPassword;
  const char* _ntpServer1;
  const char* _ntpServer2;
  const char* _tzInfo;

  bool _wifiConnected;
  bool _timeSynced;
  bool _ntpConfigured;

  unsigned long _lastWiFiAttemptMs;
  unsigned long _lastNtpCheckMs;

  void beginWiFiConnect();
  void configureTimeIfNeeded();
  void checkTimeSync();
  bool readLocalTime(struct tm& timeinfo, unsigned long timeoutMs);
};

#endif
