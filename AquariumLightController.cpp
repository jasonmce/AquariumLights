#include "AquariumLightController.h"

namespace {
using Controller = AquariumLightController;
const CRGB SUNRISE_GRADIENT[] = {
  CRGB(40, 10, 2), CRGB(120, 45, 10), CRGB(190, 110, 35), CRGB(60, 110, 200)
};
const CRGB SUNSET_GRADIENT[] = {
  CRGB(60, 110, 200), CRGB(190, 110, 35), CRGB(120, 45, 10), CRGB(40, 10, 2)
};
const CRGB MOON_COLOR(0, 0, 60);
const NightDimEffect nightDim(MOON_COLOR, Controller::MIN_MOON_BRIGHTNESS);
const GradientTransitionEffect sunrise(SUNRISE_GRADIENT, 5, Controller::MAX_DAY_BRIGHTNESS);
const SolidColorEffect daylight(CRGB(60, 110, 200), Controller::MAX_DAY_BRIGHTNESS);
const GradientTransitionEffect sunset(SUNSET_GRADIENT, Controller::MAX_DAY_BRIGHTNESS,
                                      Controller::MAX_MOON_BRIGHTNESS);
const SolidColorEffect moonlight(MOON_COLOR, Controller::MAX_MOON_BRIGHTNESS);
const TransitionEffect moonset(MOON_COLOR, MOON_COLOR, Controller::MAX_MOON_BRIGHTNESS,
                               Controller::MIN_MOON_BRIGHTNESS);
const SolidColorEffect waiting(CRGB::Black, 0);

// One table is the source of truth for selecting effects and their durations.
// Night dim wraps across midnight, so it does not need a duplicate 00:00 entry.
const ScheduledEffect schedule[] = {
  {Controller::SUNRISE_START_MIN, &sunrise, "Sunrise"},
  {Controller::DAYLIGHT_START_MIN, &daylight, "Daylight"},
  {Controller::SUNSET_START_MIN, &sunset, "Sunset"},
  {Controller::MOONLIGHT_START_MIN, &moonlight, "Moonlight"},
  {Controller::MOONSET_START_MIN, &moonset, "Moonset"},
  {Controller::NIGHT_DIM_START_MIN, &nightDim, "Night dim"}
};
}

AquariumLightController::AquariumLightController(CRGB* leds, uint16_t numLeds)
  : lights(leds), numLeds(numLeds), transitions(schedule, sizeof(schedule) / sizeof(schedule[0])) {}

void AquariumLightController::begin() {
  renderEffect(waiting, "Waiting for time");
}

void AquariumLightController::renderEffect(const Effect& effect, const char* name,
                                          int32_t elapsed, int32_t duration) {
  effect.apply({lights, numLeds, elapsed, duration});
  currentEffect = name;
  FastLED.show();
}

void AquariumLightController::renderAt(int32_t secondsSinceMidnight) {
  if (!transitions.apply(secondsSinceMidnight, lights, numLeds)) {
    showFallbackProblemMode();
    return;
  }
  currentEffect = transitions.activeAt(secondsSinceMidnight)->name;
  FastLED.show();
}

void AquariumLightController::updateLights(TimeManager& timeManager) {
  // Read once: selection and progress must use the same clock sample.
  renderAt(timeManager.isTimeAvailable() ? timeManager.getSecondsSinceMidnight() : -1);
}

void AquariumLightController::update(int minutesSinceMidnight, bool timeAvailable) {
  renderAt(timeAvailable && minutesSinceMidnight >= 0 && minutesSinceMidnight < 1440
           ? minutesSinceMidnight * 60L : -1);
}

void AquariumLightController::showSunrise(TimeManager& timeManager) {
  const int32_t now = timeManager.isTimeAvailable() ? timeManager.getSecondsSinceMidnight() : -1;
  if (now < 0) { showFallbackProblemMode(); return; }
  renderEffect(sunrise, "Sunrise", now - SUNRISE_START_MIN * 60L, DAYLIGHT_TRANSITION_MIN * 60L);
}

void AquariumLightController::showSunset(TimeManager& timeManager) {
  const int32_t now = timeManager.isTimeAvailable() ? timeManager.getSecondsSinceMidnight() : -1;
  if (now < 0) { showFallbackProblemMode(); return; }
  renderEffect(sunset, "Sunset", now - SUNSET_START_MIN * 60L, DAYLIGHT_TRANSITION_MIN * 60L);
}

void AquariumLightController::showDay() { renderEffect(daylight, "Daylight"); }
void AquariumLightController::showMoonlight() { renderEffect(moonlight, "Moonlight"); }
void AquariumLightController::showMoonset(int nowMin) {
  if (nowMin < 0 || nowMin >= 1440) { showFallbackProblemMode(); return; }
  renderEffect(moonset, "Moonset", (nowMin - MOONSET_START_MIN) * 60L, DAYLIGHT_TRANSITION_MIN * 60L);
}
void AquariumLightController::showNightDim() { renderEffect(nightDim, "Night dim"); }
void AquariumLightController::showFallbackProblemMode() { renderEffect(waiting, "Waiting for time"); }
void AquariumLightController::showSolidColor(const CRGB& color, uint8_t brightness) {
  const SolidColorEffect solid(color, brightness);
  renderEffect(solid, "Manual color");
}
void AquariumLightController::printStatus(Stream& out) { out.println(currentEffect); }
