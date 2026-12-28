// g++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_room_colour.cpp -o /tmp/test_room_colour && /tmp/test_room_colour
// The room's colour temperature (components/room_tint/room_colour.h) against what the screen measured under known lamps.
#include <cstdio>

#include "room_tint/room_colour.h"
#include "room_tint/tint.h"

using namespace esphome::room_tint;

static int failures = 0;
static void expect(bool ok, const char *what) {
  if (!ok) {
    printf("FAIL %s\n", what);
    ++failures;
  }
}
static RoomLight seen(float red, float blue, uint32_t pixels) {
  RoomLight light;
  light.add(pixels, static_cast<uint32_t>(red * 1e8f), 100000000u, static_cast<uint32_t>(blue * 1e8f));
  return light;
}

int main() {
  const struct {
    const char *view;
    float lamp, red, blue;
    uint32_t pixels;
  } measured[] = {
      {"wall", 2700, .8752f, .5562f, 36848},      {"wall", 3000, .8371f, .5570f, 164814},
      {"wall", 3500, .7410f, .5666f, 480636},     {"wall", 4500, .6297f, .6140f, 696814},
      {"wall", 5500, .5945f, .6741f, 288137},     {"wall", 6500, .5877f, .7197f, 49735},
      {"wardrobe", 2400, .8734f, .5598f, 2519},   {"wardrobe", 2700, .8459f, .5598f, 26603},
      {"wardrobe", 3000, .8017f, .5659f, 35043},  {"wardrobe", 3500, .7211f, .5718f, 317392},
      {"wardrobe", 4500, .6306f, .6168f, 369278}, {"wardrobe", 6500, .5958f, .7219f, 19590},
      {"floor", 2700, .8777f, .5623f, 9577},      {"floor", 4500, .6735f, .6045f, 426352},
      {"floor", 4500, .6406f, .5961f, 653172},
  };
  for (const auto &m : measured) {
    const float kelvin = kelvin_of(seen(m.red, m.blue, m.pixels));
    printf("%-9s %4.0f K reads %4.0f K\n", m.view, m.lamp, kelvin);
    expect(std::fabs(kelvin - m.lamp) <= 310, "within 310 K of the lamp");
  }

  // Very warm light leaves a few pixels, all red; a dim room a few of noise; the dark none.
  expect(kelvin_of(seen(.8894f, .5747f, 19)) == VERY_WARM_K, "2200 K is very warm");
  // A living room at night, lamps of 2150 to 2540 K: earlier and later that evening.
  expect(kelvin_of(seen(.8730f, .5690f, 647)) == VERY_WARM_K && kelvin_of(seen(.8610f, .5838f, 420)) == VERY_WARM_K &&
             kelvin_of(seen(.8601f, .5850f, 438)) == VERY_WARM_K,
         "a living room at night is very warm");
  expect(kelvin_of(seen(.7410f, .5666f, 500)) == 0, "a few pixels of 3500 K are not very warm");
  expect(kelvin_of(seen(.8526f, .6093f, 2)) == 0 && kelvin_of(seen(.8350f, .6249f, 1)) == 0, "a dim room says nothing");
  expect(kelvin_of(seen(.5800f, .9000f, 50)) == 0, "a few cool pixels are not very warm");
  expect(kelvin_of(RoomLight{}) == 0 && kelvin_of(seen(0, 0, 0)) == 0, "no pixels, no colour");
  expect(kelvin_of(seen(.9f, .53f, 5000)) == 2700 && kelvin_of(seen(.575f, .95f, 5000)) == 6500, "beyond the ends");

  // Warmer is never cooler along the whole scale.
  float last = 1e9f;
  for (float ratio = 0.7f; ratio < 1.8f; ratio += 0.005f) {
    const float kelvin = kelvin_of(seen(ratio * .6f, .6f, 9000));
    expect(kelvin <= last && kelvin >= 2700 && kelvin <= 6500, "one way only");
    last = kelvin;
  }

  // The Tab5's SC202CS with the wide filter: both runs at a white wall.
  const struct {
    float lamp, red, blue;
    uint32_t pixels;
  } tab5[] = {
      {2200, 1.0122f, .3594f, 224000}, {2700, .8972f, .3627f, 359000}, {3000, .8321f, .3786f, 370000},
      {3500, .7475f, .4088f, 399000},  {4500, .6420f, .4688f, 393000}, {5500, .5824f, .5206f, 321000},
      {6500, .5421f, .5616f, 321000},  {2200, 1.0122f, .3596f, 225549}, {2700, .8965f, .3631f, 362212},
      {3000, .8317f, .3790f, 372690},  {3500, .7468f, .4093f, 402860}, {4500, .6409f, .4694f, 397162},
      {5500, .5807f, .5212f, 331791},  {6500, .5415f, .5617f, 328032},
  };
  for (const auto &m : tab5) {
    const float kelvin = kelvin_of(seen(m.red, m.blue, m.pixels), SC202CS_WIDE);
    printf("Tab5      %4.0f K reads %4.0f K\n", m.lamp, kelvin);
    expect(std::fabs(kelvin - m.lamp) <= 60, "the Tab5 within 60 K of the lamp");
  }
  expect(kelvin_of(seen(1.0062f, .5123f, 1), SC202CS_WIDE) == 0 && kelvin_of(seen(1.05f, .35f, 1900), SC202CS_WIDE) == 0,
         "a dark room says nothing on the Tab5");
  RoomColour tab;
  tab.set_camera(SC202CS_WIDE);
  tab.add(seen(.8972f, .3627f, 359000), 1000);
  expect(std::fabs(tab.kelvin() - 2700) < 60, "the camera's own table over time");

  // Over time, a reading every five seconds.
  const RoomLight cool = seen(.5877f, .7197f, 49735), warm = seen(.8794f, .5562f, 36848), dim = seen(.85f, .61f, 2);
  RoomColour room;
  uint32_t now = 4294900000u;  // over the clock's end, too
  expect(!room.known() && std::isnan(room.kelvin()), "nothing yet");
  room.add(dim, now);
  expect(!room.known(), "still nothing in the dark");
  room.add(cool, now);
  expect(std::fabs(room.kelvin() - 6500) < 5, "the first reading counts at once");
  int shown = 0;
  Rgb glass = tint_of(room.kelvin(), 100);
  for (int s = 5; s <= 600; s += 5) {
    room.add(warm, now += 5000);
    if (s == 30) expect(room.kelvin() > 4500, "slow at first");
    if (s == 300) expect(room.kelvin() < 2900, "there in five minutes");
    if (s % 60 == 0) {
      const Rgb next = tint_of(room.kelvin(), 100);
      if (next.differs(glass)) {
        glass = next;
        shown++;
      }
    }
  }
  printf("a lamp from 6500 to 2700 K at 100 %%: %d redraws\n", shown);
  expect(shown >= 3 && shown <= 7, "a handful of redraws, then rest");
  const float before = room.kelvin();
  for (int i = 0; i < 100; i++) room.add(dim, now += 5000);
  expect(room.kelvin() == before, "a dim room keeps the last colour");
  room.add(cool, now += 200000);
  expect(std::fabs(room.kelvin() - 6500) < 5, "a new start after a long pause");
  room.add(warm, now += 300000);
  expect(room.kelvin() > 5000, "one reading after a short pause is not the whole change");

  // Daylight, then that living room: the tint of the day does not stay.
  RoomColour day;
  for (int i = 0; i < 100; i++) day.add(cool, now += 5000);
  for (int i = 0; i < 60; i++) day.add(seen(.8610f, .5838f, 420), now += 5000);
  expect(day.kelvin() < 2700, "warm five minutes after the daylight went");

  // A steady light, with the noise seen, does not redraw.
  RoomColour steady;
  Rgb still = tint_of(2850, 100);
  int moved = 0;
  for (int i = 0; i < 2000; i++) {
    steady.add(seen(.878f + (i % 7 - 3) * .0007f, .5706f + (i % 5 - 2) * .0006f, 9000), now += 5000);
    const Rgb next = tint_of(steady.kelvin(), 100);
    if (next.differs(still)) {
      still = next;
      moved++;
    }
  }
  expect(moved <= 1, "a steady light rests");
  if (!failures) printf("ok\n");
  return failures != 0;
}
