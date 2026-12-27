// g++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_tint.cpp -o /tmp/test_tint && /tmp/test_tint
// (from the plugin's folder). The colour a photo is multiplied by (components/room_tint/tint.h).
#include <cstdio>

#include "room_tint/tint.h"

using namespace esphome::room_tint;

static int failures = 0;
static void expect(bool ok, const char *what) {
  if (!ok) {
    printf("FAIL %s\n", what);
    ++failures;
  }
}
static Rgb at(float warmth, float strength) { return tint_of(kelvin_of(warmth), strength); }

int main() {
  // The scale's ends and its middle.
  expect(std::fabs(kelvin_of(0) - NEUTRAL_K) < 1, "0 is neutral");
  expect(std::fabs(kelvin_of(100) - WARMEST_K) < 1, "100 is the warmest");
  expect(std::fabs(kelvin_of(-100) - COOLEST_K) < 1, "-100 is the coolest");
  expect(std::fabs(kelvin_of(900) - WARMEST_K) < 1, "beyond the scale is its end");

  // No tint.
  expect(at(0, 100).none(), "a neutral light is no tint");
  expect(at(100, 0).none() && at(-100, 0).none(), "strength 0 is no tint");

  // 2500 K is about (255, 159, 70) in the usual black body tables: 0.35 and 0.06 of red once the gamma is off.
  const Light warm = black_body(2500), day = black_body(6500);
  const float g = (warm.g / day.g) / (warm.r / day.r), b = (warm.b / day.b) / (warm.r / day.r);
  expect(g > 0.30f && g < 0.42f, "2500 K: green against red");
  expect(b > 0.03f && b < 0.12f, "2500 K: blue against red");

  // Every step: the brightest channel whole, warm takes blue most, cool takes red most, and more is never less.
  for (int strength = 5; strength <= 100; strength += 5) {
    Rgb last_warm, last_cool;
    for (int warmth = 5; warmth <= 100; warmth += 5) {
      const Rgb w = at(warmth, strength), c = at(-warmth, strength);
      expect(w.r == 255 && w.g >= w.b, "warm: red whole, blue least");
      expect(c.b == 255 && c.g >= c.r, "cool: blue whole, red least");
      expect(w.b <= last_warm.b && w.g <= last_warm.g, "warmer takes more blue and green");
      expect(c.r <= last_cool.r && c.g <= last_cool.g, "cooler takes more red and green");
      expect(w.b >= 64 && c.r >= 64, "no channel goes out");
      last_warm = w;
      last_cool = c;
    }
  }

  // What the glass shows.
  expect(Rgb{255, 255, 255}.none() && Rgb{248, 252, 248}.none(), "near white is white in RGB565");
  expect(!Rgb{255, 255, 247}.none(), "a step of blue is a tint");

  for (const int w : {-100, -50, 40, 100}) {
    const Rgb c = at(w, 100), d = at(w, 60);
    printf("warmth %4d (%5.0f K): %3d %3d %3d at 100 %%, %3d %3d %3d at 60 %%\n", w, kelvin_of(w), c.r, c.g, c.b, d.r, d.g, d.b);
  }
  if (!failures) printf("ok\n");
  return failures != 0;
}
