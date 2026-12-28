# Room tint

Your screensaver photos with a warm or cool tint, so the screen looks less like a lamp and more like a print in the
room's own light. Set the tint yourself, or let the screen's camera follow the light in the room.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. Open the screen's **Settings** and the **Screensaver** card. Turn on **Show in standby** (the screen needs **Auto
   standby** on too).
3. Click the **Photos** step, choose a folder of Home Assistant's media, and choose **Room tint** under **Face**.
4. Set **Warmth**: above 0 for a room with warm lamps (100 is 2200 K), below 0 for cool daylight.
5. Set **Strength**: 0 % leaves the photo as it is, 100 % goes all the way to that light.

## Follow the room's light

On a screen with a camera the plugin can set the warmth by itself:

1. Add the plugin **Screen camera** and turn on its **Light level and motion**: Room tint never starts the camera itself.
2. In Room tint on the screen's **Plugins** tab, the part **Follow the room's light** must be on. It is when you add the
   plugin; after an update from an earlier version, turn it on yourself.
3. Under the **Photos** step's face, turn on **Follow the room's light**. **Strength** still says how far the tint goes.

What to expect:

- It is slow on purpose: a lamp you switch on takes up to five minutes to show. The photo is drawn anew at most once a
  minute, and only for a change you can see.
- By day there is no tint: from about 5000 K the light in the room looks white. Below that the tint comes in slowly, up
  to a full match under very warm lamps (2200 to 2300 K).
- Light warmer than about 2700 K is hard for the camera to tell apart, so very warm light counts as 2300 K.
- When the room is too dim to say anything, the last colour stays. Until the camera has seen the room, or without one,
  your own **Warmth** holds.
- A room with strong colours, or coloured lamps, can lead it astray.
- It was measured with the camera of the Guition JC8012P4A1 (an OV02C10). Another camera sees colours a little
  differently, so there it may come out too warm or too cool.
- This test version also knows the camera of the M5Stack Tab5 (an SC202CS), but only together with the
  [test version of Screen camera](https://github.com/GuySie/tessera-screen-camera-tab5-test).
- The camera is read only while such a photo shows. No picture leaves the screen for it, and Tessera shows its camera dot.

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

The part **Log the room's light** (off) is a test tool. It needs the plugin Screen camera with **Light level and
motion** on, and gives Home Assistant four sensors, every 5 seconds:

- **light red** and **light blue**: how much red and blue the camera's sensor sees against green, before white balance.
  A warm lamp gives more red and less blue than daylight.
- **light pixels**: how many pixels counted as white or grey. With few, the two others say little; with none they are
  unknown.
- **light temperature**: the colour temperature the plugin makes of it, averaged over minutes.

It works whatever is on the glass, but never starts the camera itself: while the camera rests the sensors are unknown.
No picture leaves the screen for it, and Tessera shows its camera dot while it reads.

## For makers

`components/room_tint/tint.h`, `room_light.h` and `room_colour.h` work out the colours and are free of LVGL and ESPHome:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_tint.cpp -o /tmp/test_tint && /tmp/test_tint
g++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_room_light.cpp -o /tmp/test_room_light && /tmp/test_room_light
g++ -std=c++17 -Wall -Wextra -Werror -I components tests/test_room_colour.cpp -o /tmp/test_room_colour && /tmp/test_room_colour
```
