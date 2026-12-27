// The colour of the room's light from the camera's sums (room_light.h).
#include "room_tint/room_light.h"
#include <cstdio>

using esphome::room_tint::RoomLight;
static int failed = 0;
#define CHECK(x) \
  do { \
    if (!(x)) { std::printf("line %d: %s\n", __LINE__, #x); failed++; } \
  } while (0)

int main() {
  RoomLight none;
  CHECK(std::isnan(none.red_ratio()) && std::isnan(none.blue_ratio()) && std::isnan(none.pixels()));

  // A frame without a white pixel: no colour, and a count of 0 that says why.
  none.add(0, 0, 0, 0);
  CHECK(std::isnan(none.red_ratio()) && none.pixels() == 0);

  RoomLight two;
  two.add(100, 8000, 10000, 5000);
  two.add(300, 24000, 30000, 15000);
  CHECK(std::fabs(two.red_ratio() - 0.8f) < 1e-6f && std::fabs(two.blue_ratio() - 0.5f) < 1e-6f);
  CHECK(two.pixels() == 200);

  // Sums past 32 bits.
  RoomLight big;
  for (int i = 0; i < 10; i++) big.add(2000000, 3000000000u, 4000000000u, 2000000000u);
  CHECK(std::fabs(big.red_ratio() - 0.75f) < 1e-6f && std::fabs(big.blue_ratio() - 0.5f) < 1e-6f);

  std::puts(failed ? "FAILED" : "ok");
  return failed != 0;
}
