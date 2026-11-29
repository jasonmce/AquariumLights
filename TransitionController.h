#ifndef TRANSITION_CONTROLLER_H
#define TRANSITION_CONTROLLER_H

#include "LightEffects.h"

struct ScheduledEffect {
  int startMinute;
  const Effect* effect;
  const char* name;
};

// Schedule entries must have distinct ascending start times in [0, 1440).
// The final entry continues across midnight until the first entry starts.
// The schedule and its effects must outlive this controller.
class TransitionController {
public:
  TransitionController(const ScheduledEffect* entries, size_t count)
    : entries(entries), count(count) {}
  const ScheduledEffect* activeAt(int32_t secondsSinceMidnight) const;
  bool apply(int32_t secondsSinceMidnight, CRGB* leds, uint16_t ledCount) const;
private:
  const ScheduledEffect* entries;
  size_t count;
  int activeIndex(int32_t secondsSinceMidnight) const;
};

#endif
