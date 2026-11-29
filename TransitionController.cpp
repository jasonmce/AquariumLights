#include "TransitionController.h"

namespace { constexpr int32_t SECONDS_PER_DAY = 24L * 60 * 60; }

int TransitionController::activeIndex(int32_t secondsSinceMidnight) const {
  if (!entries || !count || secondsSinceMidnight < 0 || secondsSinceMidnight >= SECONDS_PER_DAY) return -1;
  int active = static_cast<int>(count) - 1;
  for (size_t i = 0; i < count; ++i) {
    if (!entries[i].effect || entries[i].startMinute < 0 || entries[i].startMinute >= 1440 ||
        (i && entries[i].startMinute <= entries[i - 1].startMinute)) return -1;
    if (secondsSinceMidnight >= entries[i].startMinute * 60L) active = i;
  }
  return active;
}

const ScheduledEffect* TransitionController::activeAt(int32_t secondsSinceMidnight) const {
  int index = activeIndex(secondsSinceMidnight);
  return index < 0 ? nullptr : &entries[index];
}

bool TransitionController::apply(int32_t secondsSinceMidnight, CRGB* leds, uint16_t ledCount) const {
  const int index = activeIndex(secondsSinceMidnight);
  if (index < 0 || !leds || !ledCount) return false;
  const int32_t start = entries[index].startMinute * 60L;
  const int32_t next = entries[(index + 1) % count].startMinute * 60L;
  int32_t duration = next - start;
  if (duration <= 0) duration += SECONDS_PER_DAY;
  int32_t elapsed = secondsSinceMidnight - start;
  if (elapsed < 0) elapsed += SECONDS_PER_DAY;
  entries[index].effect->apply({leds, ledCount, elapsed, duration});
  return true;
}
