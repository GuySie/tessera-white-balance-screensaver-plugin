#pragma once
#include <cmath>
#include <cstdint>

namespace esphome::room_tint {

// The colour of the room's light as the camera's sensor sees it, before any white balance: the image processor's sums of
// red, green and blue over the pixels it counts as white or grey. Free of ESPHome, so tests/test_room_light.cpp runs it.
struct RoomLight {
  uint64_t counted{0}, red{0}, green{0}, blue{0};
  uint32_t frames{0};

  void add(uint32_t n, uint32_t r, uint32_t g, uint32_t b) {
    counted += n;
    red += r;
    green += g;
    blue += b;
    frames++;
  }
  // Red and blue against green: a warm lamp gives more red and less blue than daylight. NAN when no pixel counted.
  float red_ratio() const { return green == 0 ? NAN : static_cast<float>(static_cast<double>(red) / green); }
  float blue_ratio() const { return green == 0 ? NAN : static_cast<float>(static_cast<double>(blue) / green); }
  float pixels() const { return frames == 0 ? NAN : static_cast<float>(counted / frames); }
};

}  // namespace esphome::room_tint
