# Changelog

## 0.4.100
- **Test version** for the M5Stack Tab5, with the test version of Screen camera (0.9.101). **Follow the room's light**
  uses colours measured with the Tab5's own camera there, down to 2200 K, and a dark room keeps the last colour instead
  of counting as very warm. Other screens work as in 0.4.0.

## 0.4.0
- **Follow the room's light** leaves photos untinted by day (light of about 5000 K and up). Below that the tint comes in
  slowly, and very warm lamps get a fuller match than before.
- **Warmth** goes further: 100 is now 2200 K instead of 2500 K. The same number above 0 is a little warmer than it was.

## 0.3.1
- Fixed: under very warm lamps, **Follow the room's light** could take the light for unreadable and keep an older colour,
  such as that of daylight.

## 0.3.0
- New: **Follow the room's light**. The screen's camera sets the warmth of the tint, slowly; you still set the strength.
  Off until you turn it on. It needs the plugin Screen camera.
- "Log the room's light" also gives the colour temperature the plugin works out.

## 0.2.0
- New test tool "Log the room's light" (off): sensors for the colour of the light the screen's camera sees. The tint does
  not use it yet.

## 0.1.0
- First version: your screensaver photos with a warm or cool tint you set yourself. It does not follow the room yet.
