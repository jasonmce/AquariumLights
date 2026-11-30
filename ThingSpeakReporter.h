#pragma once
#include <Arduino.h>
#include <WiFiClientSecureBearSSL.h>

// Owns reporting cadence and TLS transport independently of lighting and sensing.
class ThingSpeakReporter {
public:
  ThingSpeakReporter(unsigned long channel, const char* writeKey)
      : channel_(channel), writeKey_(writeKey) {}
  void begin();
  void update(bool wifiReady, bool timeReady, float temperatureF, const char* state);
  static int relativeBrightness(const char* state);
private:
  unsigned long channel_;
  const char* writeKey_;
  BearSSL::WiFiClientSecure client_;
  bool enabled_ = false;
  bool attempted_ = false;
  uint32_t lastAttempt_ = 0;
  uint32_t interval_ = 300000;
};
