#ifndef LIGHT_EFFECTS_H
#define LIGHT_EFFECTS_H

#include <FastLED.h>

// Effects render a frame; the controller sends that frame to the strip once.
struct EffectContext {
  CRGB* leds;
  uint16_t count;
  int32_t elapsedSeconds;
  int32_t durationSeconds;
};

class Effect {
public:
  virtual ~Effect() = default;
  virtual void apply(const EffectContext& context) const = 0;
};

class SolidColorEffect : public Effect {
public:
  SolidColorEffect(CRGB color, uint8_t brightness)
    : color(color), brightness(brightness) {}
  void apply(const EffectContext& context) const override;
private:
  CRGB color;
  uint8_t brightness;
};

// Smoothly blend two colors and brightness levels over the scheduled interval.
class TransitionEffect : public Effect {
public:
  TransitionEffect(CRGB startColor, CRGB endColor,
                   uint8_t startBrightness, uint8_t endBrightness)
    : startColor(startColor), endColor(endColor),
      startBrightness(startBrightness), endBrightness(endBrightness) {}
  void apply(const EffectContext& context) const override;
protected:
  virtual CRGB colorAt(float progress) const;
  static CRGB blend(CRGB start, CRGB end, float progress);
private:
  CRGB startColor;
  CRGB endColor;
  uint8_t startBrightness;
  uint8_t endBrightness;
};

// The gradient must outlive the effect (the aquarium uses static arrays).
class GradientTransitionEffect : public TransitionEffect {
public:
  template<size_t N>
  GradientTransitionEffect(const CRGB (&colors)[N], uint8_t startBrightness,
                           uint8_t endBrightness)
    : TransitionEffect(colors[0], colors[N - 1], startBrightness, endBrightness),
      colors(colors), count(N) { static_assert(N >= 2, "A gradient needs two stops"); }
protected:
  CRGB colorAt(float progress) const override;
private:
  const CRGB* colors;
  size_t count;
};

class NightDimEffect : public Effect {
public:
  NightDimEffect(CRGB color, uint8_t brightness)
    : color(color), brightness(brightness) {}
  void apply(const EffectContext& context) const override;
private:
  CRGB color;
  uint8_t brightness;
};

#endif
