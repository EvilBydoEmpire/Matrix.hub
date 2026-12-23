#pragma once

#include <stdint.h>

struct SourceColors;  // Rgb565.h

// The collection: resolution-independent renderers addressed by stable variant
// IDs. Retired IDs keep an empty row and draw nothing. Patternflow-derived
// renderers are CC-BY-SA-4.0; docs/THIRD_PARTY_NOTICES.md credits every
// adaptation.
constexpr uint8_t PATTERNFLOW_PATTERN_COUNT = 77;

// A control without a label stays at its default. Only patterns that need the
// fifth name it, and a stored record leaves it out for the others.
constexpr uint8_t PATTERNFLOW_CONTROLS = 5;
struct PatternflowMetadata {
  const char* name;
  const char* controlLabel[PATTERNFLOW_CONTROLS];
  uint8_t defaults[PATTERNFLOW_CONTROLS];
  uint32_t originalColors[4];
};

extern const PatternflowMetadata PATTERNFLOW_METADATA[PATTERNFLOW_PATTERN_COUNT];

// The most pixels a frame holds: the panel's own, or 64×64 where the build names no size.
#if defined(MATRIX_PROFILE_WS2812) && defined(WS2812_MATRIX_WIDTH) && defined(WS2812_MATRIX_HEIGHT)
constexpr int MAX_PIXELS = WS2812_MATRIX_WIDTH * WS2812_MATRIX_HEIGHT;
#else
constexpr int MAX_PIXELS = 64 * 64;
#endif

using PatternflowPixelWriter = void (*)(void* context, int16_t x, int16_t y,
                                        uint16_t color);

class PatternflowPack {
 public:
  void reset(uint8_t index);
  void render(uint8_t index, uint16_t width, uint16_t height, float deltaTime,
              const uint8_t controls[PATTERNFLOW_CONTROLS], const uint16_t palette[256],
              const SourceColors& sourceColors,
              PatternflowPixelWriter writer, void* context);
  // The Berlin clock as fractions of its day and its year, once NTP has set it.
  // Lamp patterns turn slightly more golden by day and in summer, and Night
  // Windows lives by the hour.
  void setLocalTime(float day, float year);

 private:
  // Clocks of the renderers in PatternflowPack.cpp itself, IDs 0–16.
  static constexpr uint8_t PACK_CLOCKS = 17;
  float time_[PACK_CLOCKS] = {};
  // Pendulum Waves' base and spread phases.
  float pendulumPhase_[2] = {};
  // Lamp warmth, −1..1, easing towards the clock's.
  float warmth_ = 0.0f, warmthTarget_ = 0.0f;
  // The time of day as a fraction, half past eight in the evening until the clock is set.
  float day_ = 20.5f / 24;
};
