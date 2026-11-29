#ifndef AQUARIUM_DISPLAY_H
#define AQUARIUM_DISPLAY_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>

// A presentation snapshot keeps the display independent of sensor and lighting
// implementations. The application assembles it once per screen refresh.
struct AquariumStatus {
  String time;
  bool timeAvailable;
  const char* lightingState;
  bool temperatureAvailable;
  float temperatureC;
  const char* temperatureStatus;
};

class AquariumDisplay {
public:
  AquariumDisplay(uint8_t sda, uint8_t scl, uint8_t address, bool fahrenheit = true);
  bool begin();
  void update(const AquariumStatus& status);
  bool isAvailable() const { return available; }
private:
  Adafruit_SSD1306 display;
  uint8_t sda, scl, address;
  bool useFahrenheit;
  bool available = false;
  bool firstFrame = true;
  uint32_t lastAttemptAt = 0;
  uint32_t lastFrameAt = 0;
  bool connected();
};
#endif
