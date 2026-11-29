#ifndef LIGHT_TEST_HELPERS_H
#define LIGHT_TEST_HELPERS_H

#include <Arduino.h>

#include "TimeManager.h"
#include "TestTimeManager.h"
#include "AquariumLightController.h"


/**
Add your tests in the loop() function in AquariumController.ino like so:

void loop() {
  testSunrise(getTestTimeManager(), lightController);
  delay(1000);
  return;
  ...

 */

inline TestTimeManager& getTestTimeManagerInstance() {
  static TestTimeManager testTimeManager;
  testTimeManager.setIncrementSeconds(10);
  return testTimeManager;
}

inline TestTimeManager& getTestTimeManager() {
  return getTestTimeManagerInstance();
}



inline void testSunrise(TestTimeManager& timeManager, AquariumLightController& lightController) {
  int nowMin =
    timeManager.getMinutesSinceMidnight();
  // If it's pre-sunrise, set the time to sunrise.
  if (nowMin < AquariumLightController::SUNRISE_START_MIN) {
    timeManager.setCurrentTimeMins(AquariumLightController::SUNRISE_START_MIN);
    nowMin = AquariumLightController::SUNRISE_START_MIN;
  }

    Serial.print("time is " + timeManager.getFormattedTime());
  lightController.showSunrise(timeManager);
  timeManager.update();

  if (nowMin >= AquariumLightController::DAYLIGHT_START_MIN) {
    Serial.println("loop");
    timeManager.setCurrentTimeMins(0);
  }
}


inline void testSunset(TestTimeManager& timeManager, AquariumLightController& lightController) {
  int nowMin =
    timeManager.getMinutesSinceMidnight();
  // If it's pre-sunrise, set the time to sunrise.
  if (nowMin < AquariumLightController::SUNSET_START_MIN) {
    timeManager.setCurrentTimeMins(AquariumLightController::SUNSET_START_MIN);
    nowMin = AquariumLightController::SUNSET_START_MIN;
  }

    Serial.print("time is " + timeManager.getFormattedTime());
  lightController.showSunset(timeManager);
  timeManager.update();

  if (nowMin >= AquariumLightController::MOONLIGHT_START_MIN) {
    Serial.println("loop");
    timeManager.setCurrentTimeMins(AquariumLightController::SUNSET_START_MIN);
  }
}

#endif
