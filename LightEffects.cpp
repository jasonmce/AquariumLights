#include "LightEffects.h"

namespace {
uint8_t interpolate(uint8_t start, uint8_t end, float progress) {
  return static_cast<uint8_t>(start + (static_cast<int>(end) - start) * progress + 0.5f);
}
}

void SolidColorEffect::apply(const EffectContext& context) const {
  fill_solid(context.leds, context.count, color);
  FastLED.setBrightness(brightness);
}

CRGB TransitionEffect::blend(CRGB start, CRGB end, float progress) {
  return CRGB(interpolate(start.r, end.r, progress),
              interpolate(start.g, end.g, progress),
              interpolate(start.b, end.b, progress));
}

CRGB TransitionEffect::colorAt(float progress) const {
  return blend(startColor, endColor, progress);
}

void TransitionEffect::apply(const EffectContext& context) const {
  float progress = context.durationSeconds > 0
    ? static_cast<float>(context.elapsedSeconds) / context.durationSeconds : 1.0f;
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;
  progress = progress * progress * (3.0f - 2.0f * progress);
  fill_solid(context.leds, context.count, colorAt(progress));
  FastLED.setBrightness(interpolate(startBrightness, endBrightness, progress));
}

CRGB GradientTransitionEffect::colorAt(float progress) const {
  if (progress >= 1.0f) return colors[count - 1];
  const float scaled = progress * (count - 1);
  const size_t segment = static_cast<size_t>(scaled);
  return blend(colors[segment], colors[segment + 1], scaled - segment);
}

void NightDimEffect::apply(const EffectContext& context) const {
  fill_solid(context.leds, context.count, CRGB::Black);
  // Preserve the three existing moonlit patches, clipping for shorter strips.
  for (uint16_t i = 0; i < context.count; ++i) {
    if (i < 10 || (i >= 78 && i < 99) || (i >= 170 && i < 180)) {
      context.leds[i] = color;
    }
  }
  FastLED.setBrightness(brightness);
}
