#ifndef AQUARIUM_LIGHT_CONTROLLER_H
#define AQUARIUM_LIGHT_CONTROLLER_H

#include <Arduino.h>
#include "TimeManager.h"
#include "TransitionController.h"

class AquariumLightController {
public:
  // Store schedule times as whole minutes to avoid truncating fractional hours.
  static constexpr int SUNRISE_START_MIN = 7 * 60 + 15;
  static constexpr int DAYLIGHT_START_MIN = 8 * 60;
  static constexpr int SUNSET_START_MIN = 21 * 60;
  static constexpr int MOONLIGHT_START_MIN = 21 * 60 + 45;
  static constexpr int MOONSET_START_MIN = 22 * 60 + 45;
  static constexpr int NIGHT_DIM_START_MIN = 23 * 60 + 30;
  static constexpr int DAYLIGHT_TRANSITION_MIN = 45;
  static constexpr uint8_t MAX_DAY_BRIGHTNESS = 140;
  static constexpr uint8_t MAX_MOON_BRIGHTNESS = 50;
  static constexpr uint8_t MIN_MOON_BRIGHTNESS = 20;
  static constexpr uint8_t SAFE_DIM_BRIGHTNESS = 30;

  AquariumLightController(CRGB* leds, uint16_t numLeds);
  void begin();
  void updateLights(TimeManager& timeManager);
  void update(int minutesSinceMidnight, bool timeAvailable);
  void printStatus(Stream& out = Serial);
  const char* stateName() const { return currentEffect; }

  // Manual previews use the same effect objects as the daily schedule.
  void showSunrise(TimeManager& timeManager);
  void showSunset(TimeManager& timeManager);
  void showDay();
  void showMoonlight();
  void showMoonset(int nowMin);
  void showNightDim();
  void showFallbackProblemMode();
  void showSolidColor(const CRGB& color, uint8_t brightness);
  void lightItUp() { showDay(); }

private:
  CRGB* lights;
  uint16_t numLeds;
  TransitionController transitions;
  const char* currentEffect = "Waiting for time";
  void renderAt(int32_t secondsSinceMidnight);
  void renderEffect(const Effect& effect, const char* name,
                    int32_t elapsed = 0, int32_t duration = 1);
};

#endif
