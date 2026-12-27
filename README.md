# Room tint

Your screensaver photos with a warm or cool tint, so the screen looks less like a lamp and more like a print in the
room's own light. You set the tint yourself; following the room with the screen's camera is planned, and not in this
version.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. Open the screen's **Settings** and the **Screensaver** card. Turn on **Show in standby** (the screen needs **Auto
   standby** on too).
3. Click the **Photos** step, choose a folder of Home Assistant's media, and choose **Room tint** under **Face**.
4. Set **Warmth**: above 0 for a room with warm lamps, below 0 for cool daylight.
5. Set **Strength**: 0 % leaves the photo as it is, 100 % goes all the way to that light.

## Good to know

- A tint only takes light away, so a photo gets a little darker. Black stays black.
- It shows on screens that show pictures, as the photos step does.
- The brightness in standby is Tessera's own setting; the plugin cannot change it.

## Measure what it costs

The part **Measure redraw** (off) is a test tool. While the tint is on the glass, it draws the whole glass twice every 30
seconds, without the tint and with it, and gives Home Assistant four sensors: how long each redraw took, and how much
PSRAM each needed at its peak. The photo flashes untinted for a moment each time. Turn the part off again afterwards.

It needs an ESP32. With Warmth or Strength at 0 there is no tint, so nothing is measured.

## Log the room's light

The part **Log the room's light** (off) is a test tool for a later version that follows the room. It needs the plugin
Screen camera with **Light level and motion** on, and gives Home Assistant three sensors, every 5 seconds:

- **light red** and **light blue**: how much red and blue the camera's sensor sees against green, before white balance.
  A warm lamp gives more red and less blue than daylight.
- **light pixels**: how many pixels counted as white or grey. With few, the two others say little; with none they are
  unknown.

It works whatever is on the glass, but never starts the camera itself: while the camera rests the sensors are unknown.
No picture leaves the screen for it, and Tessera shows its camera dot while it reads.

## For makers

`components/room_tint/tint.h` and `room_light.h` work out the colours and are free of LVGL and ESPHome:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_tint.cpp -o /tmp/test_tint && /tmp/test_tint
g++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_room_light.cpp -o /tmp/test_room_light && /tmp/test_room_light
```
