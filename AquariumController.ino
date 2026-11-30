#include <FastLED.h>

#include "TimeManager.h"
#include "AquariumTimeManager.h"
#include "AquariumLightController.h"
#include "LightTestHelpers.h"
#include "credentials.h"
#include "AquariumHardware.h"
#include "WaterTemperatureSensor.h"
#include "AquariumDisplay.h"
#include "ThingSpeakReporter.h"

// Existing Wi-Fi-only credentials remain valid until reporting is configured.
#ifndef AQUARIUM_THINGSPEAK_CHANNEL_ID
#define AQUARIUM_THINGSPEAK_CHANNEL_ID 0UL
#endif
#ifndef AQUARIUM_THINGSPEAK_WRITE_API_KEY
#define AQUARIUM_THINGSPEAK_WRITE_API_KEY ""
#endif

// =========================
// Wi-Fi / Time settings
// =========================
// const char* WIFI_SSID From credentials.h
// const char* WIFI_PASSWORD From credentials.h
const char* NTP_SERVER_1  = "pool.ntp.org";
const char* NTP_SERVER_2  = "time.nist.gov";
const char* TZ_INFO       = "EST5EDT,M3.2.0/2,M11.1.0/2";

// =========================
// LED settings
// =========================
#define LED_TYPE    WS2812
#define COLOR_ORDER GRB
#define NUM_LEDS    AquariumHardware::LED_COUNT

static const uint8_t DATA_PIN = AquariumHardware::LED_DATA_PIN;

CRGB leds[NUM_LEDS];

// =========================
// Managers
// =========================
AquariumTimeManager aquariumTimeManager(
  WIFI_SSID,
  WIFI_PASSWORD,
  NTP_SERVER_1,
  NTP_SERVER_2,
  TZ_INFO
);
TimeManager& timeManager = aquariumTimeManager;

AquariumLightController lightController(leds, NUM_LEDS);


WaterTemperatureSensor waterTemperature(AquariumHardware::TEMPERATURE_PIN);
AquariumDisplay aquariumDisplay(AquariumHardware::OLED_SDA_PIN,
                                AquariumHardware::OLED_SCL_PIN,
                                AquariumHardware::OLED_ADDRESS,
                                AquariumHardware::TEMPERATURE_FAHRENHEIT);
ThingSpeakReporter thingSpeakReporter(AQUARIUM_THINGSPEAK_CHANNEL_ID,
                                    AQUARIUM_THINGSPEAK_WRITE_API_KEY);
uint32_t lastStatusAt = 0;

void setup() {
  // Send black before initializing peripherals or waiting for the network.
  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  lightController.begin();
  Serial.begin(115200);

  aquariumDisplay.begin();
  aquariumDisplay.update({"", false, lightController.stateName(), false, 0, "Measuring..."});
  waterTemperature.begin();
  timeManager.begin();
  thingSpeakReporter.begin();
  lastStatusAt = millis() - 500;
}

void loop() {
  waterTemperature.update();
  const uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastStatusAt) >= 500) {
    lastStatusAt = now;
    timeManager.update();
    lightController.updateLights(timeManager);
    const bool timeAvailable = timeManager.isTimeAvailable();
    const String timeText = timeAvailable ? timeManager.getFormattedTime() : String("--:--:--");
    aquariumDisplay.update({timeText, timeAvailable, lightController.stateName(),
                           waterTemperature.hasReading(), waterTemperature.celsius(),
                           waterTemperature.statusText()});

    Serial.print("Time: ");
    Serial.print(timeText);
    Serial.print(" | Effect: ");
    Serial.print(lightController.stateName());
    Serial.print(" | Water: ");
    if (waterTemperature.hasReading()) {
      Serial.print(AquariumHardware::TEMPERATURE_FAHRENHEIT
                   ? waterTemperature.fahrenheit() : waterTemperature.celsius(), 1);
      Serial.print(AquariumHardware::TEMPERATURE_FAHRENHEIT ? " F" : " C");
    } else {
      Serial.print(waterTemperature.statusText());
    }
    Serial.print(" | OLED: ");
    Serial.println(aquariumDisplay.isAvailable() ? "ready" : "not detected");
    thingSpeakReporter.update(timeManager.isWiFiConnected(), timeAvailable,
                              waterTemperature.fahrenheit(), lightController.stateName());
  }
  delay(10); // Yield to ESP8266 Wi-Fi; no wait for temperature conversions.
}
