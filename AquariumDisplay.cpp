#include "AquariumDisplay.h"
#include <math.h>
#include <string.h>

AquariumDisplay::AquariumDisplay(uint8_t sda, uint8_t scl, uint8_t address, bool fahrenheit)
  : display(128, 64, &Wire, -1), sda(sda), scl(scl), address(address), useFahrenheit(fahrenheit) {}

bool AquariumDisplay::connected() {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool AquariumDisplay::begin() {
  lastAttemptAt = millis();
  Wire.begin(sda, scl);
  // SSD1306::begin reports allocation failure, not a missing I2C device.
  available = connected() && display.begin(SSD1306_SWITCHCAPVCC, address, false, false);
  if (available) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
    display.display();
    firstFrame = true;
  }
  return available;
}

void AquariumDisplay::update(const AquariumStatus& status) {
  const uint32_t now = millis();
  if (!available) {
    if (static_cast<uint32_t>(now - lastAttemptAt) < 5000 || !begin()) return;
  }
  if (!firstFrame && static_cast<uint32_t>(now - lastFrameAt) < 500) return;
  if (!connected()) {
    available = false;
    lastAttemptAt = now;
    return;
  }
  firstFrame = false;
  lastFrameAt = now;
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(status.timeAvailable ? status.time : String("--:--:--"));
  display.setTextSize(1);
  display.setCursor(0, 24);
  if (status.temperatureAvailable && isfinite(status.temperatureC)) {
    const float value = useFahrenheit ? status.temperatureC * 1.8f + 32.0f : status.temperatureC;
    display.setTextSize(2);
    display.print(value, 1);
    display.print(useFahrenheit ? " F" : " C");
  } else {
    display.print(status.temperatureStatus);
  }
  // All scheduled state names fit at 2x; keep longer messages readable.
  display.setTextSize(strlen(status.lightingState) <= 10 ? 2 : 1);
  display.setCursor(0, 48);
  display.print(status.lightingState);
  display.display();
}
