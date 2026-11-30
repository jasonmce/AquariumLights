#include "ThingSpeakReporter.h"
#define TS_ENABLE_SSL
#include <ThingSpeak.h>
#include <cmath>
#include <cstring>

int ThingSpeakReporter::relativeBrightness(const char* state) {
  if (!state) return -1;
  if (strcmp(state, "Night dim") == 0) return 0;
  if (strcmp(state, "Sunrise") == 0) return 4;
  if (strcmp(state, "Daylight") == 0) return 5;
  if (strcmp(state, "Sunset") == 0) return 4;
  if (strcmp(state, "Moonlight") == 0) return 3;
  if (strcmp(state, "Moonset") == 0) return 2;
  return -1; // Waiting for time and manual effects are not scheduled phases.
}

void ThingSpeakReporter::begin() {
  enabled_ = channel_ != 0 && writeKey_ && writeKey_[0];
  if (!enabled_) {
    Serial.println("ThingSpeak disabled: configure credentials.h");
    return;
  }
  // Encrypt traffic but accept any server certificate, as configured for this project.
  client_.setInsecure();
  client_.setTimeout(5000);
  ThingSpeak.begin(client_);
}

void ThingSpeakReporter::update(bool wifiReady, bool timeReady,
                               float temperatureF, const char* state) {
  const int brightness = relativeBrightness(state);
  if (!enabled_ || !wifiReady || !timeReady || !std::isfinite(temperatureF)
      || brightness < 0) return;
  const uint32_t now = millis();
  if (attempted_ && static_cast<uint32_t>(now - lastAttempt_) < interval_) return;
  ThingSpeak.setField(1, temperatureF);
  ThingSpeak.setField(2, brightness);
  const int result = ThingSpeak.writeFields(channel_, writeKey_);
  client_.stop();
  attempted_ = true;
  lastAttempt_ = millis();
  interval_ = result == 200 ? 300000 : 60000;
  Serial.print("ThingSpeak result: ");
  Serial.println(result);
}
