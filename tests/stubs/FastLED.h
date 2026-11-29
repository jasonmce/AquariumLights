#pragma once
#include <cstddef>
#include <cstdint>
struct CRGB {
  uint8_t r, g, b;
  CRGB(uint8_t r=0, uint8_t g=0, uint8_t b=0):r(r),g(g),b(b) {}
  static const CRGB Black;
};
inline bool operator==(CRGB a, CRGB b) { return a.r==b.r && a.g==b.g && a.b==b.b; }
inline void fill_solid(CRGB* leds, uint16_t count, CRGB color) {
  for (uint16_t i=0; i<count; ++i) leds[i]=color;
}
struct FakeFastLED {
  uint8_t brightness=0;
  int frames=0;
  void setBrightness(uint8_t value) { brightness=value; }
  void show() { ++frames; }
};
extern FakeFastLED FastLED;
