#pragma once
// The tint of a photo (free of LVGL and ESPHome; tests/test_tint.cpp checks it on a PC): the colour the photo is
// multiplied by to look as if the light of the room fell on it.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace esphome::room_tint {

struct Rgb {
  uint8_t r = 255, g = 255, b = 255;
  // The colour as an RGB565 glass shows it: two tints with the same value look the same, and all ones is no tint.
  uint16_t rgb565() const { return static_cast<uint16_t>((r >> 3) << 11 | (g >> 2) << 5 | b >> 3); }
  bool none() const { return rgb565() == UINT16_MAX; }
  // Far enough apart to see on the glass, and so to draw it anew for.
  bool differs(const Rgb &other) const {
    return std::abs(r - other.r) >= 6 || std::abs(g - other.g) >= 6 || std::abs(b - other.b) >= 6;
  }
};

struct Light {
  float r, g, b;
};

// The light that leaves a photo alone, and the ends of the warmth scale: a warm lamp and a blue sky.
constexpr float NEUTRAL_K = 6500.0f, WARMEST_K = 2200.0f, COOLEST_K = 10000.0f;

// The colour of a black body of this temperature in linear sRGB: the Planckian locus of Kim et al. (2002), good from
// 1667 K to 25000 K.
inline Light black_body(float kelvin) {
  const float t = 1000.0f / kelvin, t2 = t * t, t3 = t2 * t;
  const float x = kelvin <= 4000.0f ? -0.2661239f * t3 - 0.2343589f * t2 + 0.8776956f * t + 0.179910f
                                    : -3.0258469f * t3 + 2.1070379f * t2 + 0.2226347f * t + 0.240390f;
  const float x2 = x * x, x3 = x2 * x;
  const float y = kelvin <= 2222.0f   ? -1.1063814f * x3 - 1.34811020f * x2 + 2.18555832f * x - 0.20219683f
                  : kelvin <= 4000.0f ? -0.9549476f * x3 - 1.37418593f * x2 + 2.09137015f * x - 0.16748867f
                                      : 3.0817580f * x3 - 5.87338670f * x2 + 3.75112997f * x - 0.37001483f;
  const float X = x / y, Z = (1.0f - x - y) / y;
  return {3.2406f * X - 1.5372f - 0.4986f * Z, -0.9689f * X + 1.8758f + 0.0415f * Z,
          0.0557f * X - 0.2040f + 1.0570f * Z};
}

// Warmth from -100 (coolest) over 0 (neutral) to 100 (warmest), in even steps for the eye: mireds, a million over the
// temperature.
inline float kelvin_of(float warmth) {
  const float part = std::clamp(warmth, -100.0f, 100.0f) / 100.0f;
  const float neutral = 1e6f / NEUTRAL_K, end = 1e6f / (part < 0 ? COOLEST_K : WARMEST_K);
  return 1e6f / (neutral + (end - neutral) * std::fabs(part));
}

// Light in the room from here on is day: the eye takes it for white, so a photo needs no tint.
constexpr float DAY_K = 5000.0f;

// The light a photo is matched to in a room of `kelvin`: the room's own at the warm end, less and less of it towards day,
// and none from there on. Even steps for the eye, so dusk brings the tint slowly.
inline float match_of(float kelvin) {
  const float warmest = 1e6f / WARMEST_K, day = 1e6f / DAY_K, neutral = 1e6f / NEUTRAL_K;
  const float part = std::clamp((1e6f / kelvin - day) / (warmest - day), 0.0f, 1.0f);
  return 1e6f / (neutral + (warmest - neutral) * part);
}

// The tint for a light of `kelvin`, `strength` percent of the way there. The brightest channel stays whole, so the photo
// loses as little light as it can.
inline Rgb tint_of(float kelvin, float strength) {
  const Light light = black_body(std::clamp(kelvin, WARMEST_K, COOLEST_K)), neutral = black_body(NEUTRAL_K);
  const float r = light.r / neutral.r, g = light.g / neutral.g, b = light.b / neutral.b;
  const float most = std::max({r, g, b}), part = std::clamp(strength, 0.0f, 100.0f) / 100.0f;
  const auto channel = [&](float linear) {
    // LVGL multiplies the glass's own values, which carry a gamma of about 2.2: so does the tint.
    const float shown = std::pow(std::max(linear / most, 0.0f), 1.0f / 2.2f);
    return static_cast<uint8_t>(std::lround(255.0f * (1.0f + (shown - 1.0f) * part)));
  };
  return {channel(r), channel(g), channel(b)};
}

}  // namespace esphome::room_tint
