#pragma once
// The colour temperature of the room's light from what the camera's sensor sees (free of LVGL and ESPHome;
// tests/test_room_colour.cpp checks it against the measurements it was made from).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "room_light.h"

namespace esphome::room_tint {

struct Point {
  float ratio, kelvin;
};
// What one camera makes of known lamps: red over blue, from warm to cool.
struct Camera {
  const Point *measured;
  size_t points;
  // Its white filter loses very warm light, so what is left of it has to do (A_FEW_PIXELS below).
  bool loses_very_warm;
};

// Under Hue lamps, on the OV02C10 of a Guition JC8012P4A1 (2026-12-27): the mean of a white wall, a wardrobe with
// curtains, and indirect light near the floor. Each view on its own is within about 300 K of it.
constexpr Point OV02C10_POINTS[] = {{1.549f, 2700}, {1.460f, 3000}, {1.285f, 3500}, {1.059f, 4500}, {0.882f, 5500}, {0.821f, 6500}};
constexpr Camera OV02C10{OV02C10_POINTS, sizeof(OV02C10_POINTS) / sizeof(Point), true};

// The SC202CS of an M5Stack Tab5 (2026-12-28), with the white filter of the test version of Screen camera (0.9.100 and
// 0.9.101): the mean of two runs at one white wall, within 0.5 % of each other. With the ordinary filter it sees
// other values, and this does not hold.
constexpr Point SC202CS_POINTS[] = {{2.815f, 2200}, {2.471f, 2700}, {2.196f, 3000}, {1.826f, 3500},
                                    {1.367f, 4500}, {1.116f, 5500}, {0.965f, 6500}};
constexpr Camera SC202CS_WIDE{SC202CS_POINTS, sizeof(SC202CS_POINTS) / sizeof(Point), false};

// Fewer pixels than this say no colour. The camera's own white balance asks for as many.
constexpr float ENOUGH_PIXELS = 2000;
// On the OV02C10, light warmer than about 2400 K falls outside what the image processor counts as white, so few pixels are left. Those
// few still lean to red: 1.55 at 2200 K, and 1.47 to 1.53 in a living room with lamps of 2150 to 2540 K (250 to 850
// pixels). The noise of a dim room comes near that too (1.41 at most), but with a pixel or two: with so few, only a
// strong lean counts.
constexpr float A_FEW_PIXELS = 100;
constexpr float VERY_WARM_RATIO = 1.40f, VERY_WARM_RATIO_HARDLY_A_PIXEL = 1.48f;
// How warm exactly cannot be told: about the mean of that living room.
constexpr float VERY_WARM_K = 2300;

// The colour temperature, or 0 when this light says nothing about it.
inline float kelvin_of(const RoomLight &light, const Camera &camera = OV02C10) {
  if (light.green == 0 || light.blue == 0) return 0;
  const float ratio = light.red_ratio() / light.blue_ratio();
  if (light.pixels() < ENOUGH_PIXELS) {
    if (!camera.loses_very_warm) return 0;  // too dark: what is left is noise
    const float least = light.pixels() < A_FEW_PIXELS ? VERY_WARM_RATIO_HARDLY_A_PIXEL : VERY_WARM_RATIO;
    return ratio >= least ? VERY_WARM_K : 0;
  }
  const Point *measured = camera.measured;
  if (ratio >= measured[0].ratio) return measured[0].kelvin;
  for (size_t i = 1; i < camera.points; i++) {
    const Point &warm = measured[i - 1], &cool = measured[i];
    if (ratio < cool.ratio) continue;
    // Even steps for the eye: in mireds.
    const float part = (warm.ratio - ratio) / (warm.ratio - cool.ratio), from = 1e6f / warm.kelvin;
    return 1e6f / (from + (1e6f / cool.kelvin - from) * part);
  }
  return measured[camera.points - 1].kelvin;
}

// The room's colour over minutes: a lamp switched on is followed slowly, and light that says nothing changes nothing.
class RoomColour {
 public:
  void set_camera(const Camera &camera) { camera_ = &camera; }
  void add(const RoomLight &light, uint32_t now_ms) {
    const float kelvin = kelvin_of(light, *camera_);
    if (kelvin == 0) return;
    const float mireds = 1e6f / kelvin;
    const uint32_t passed = now_ms - last_ms_;
    last_ms_ = now_ms;
    if (mireds_ == 0 || passed > FORGET_MS) {
      mireds_ = mireds;  // the first in a long while: nothing to go on from
      return;
    }
    // After a pause one reading does not count for all of it.
    mireds_ += (mireds - mireds_) * (1.0f - std::exp(-static_cast<float>(std::min(passed, MOST_MS)) / SLOW_MS));
  }
  bool known() const { return mireds_ != 0; }
  float kelvin() const { return known() ? 1e6f / mireds_ : NAN; }

 private:
  static constexpr float SLOW_MS = 90000;  // two thirds of a change in a minute and a half, nearly all of it in five
  static constexpr uint32_t MOST_MS = 15000, FORGET_MS = 600000;
  const Camera *camera_{&OV02C10};
  float mireds_{0};
  uint32_t last_ms_{0};
};

}  // namespace esphome::room_tint
