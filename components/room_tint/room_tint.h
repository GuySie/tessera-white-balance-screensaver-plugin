#pragma once
#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "room_colour.h"
#if defined(USE_ROOM_TINT_MEASURE) || defined(USE_ROOM_TINT_LIGHT)
#include "esphome/components/sensor/sensor.h"
#endif

namespace esphome::room_tint {

// The plugin: an ESPHome component and a tessera::Plugin. It registers its screensaver in setup().
class RoomTint : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

#ifdef USE_ROOM_TINT_MEASURE
  // The part "Measure redraw": how long a redraw of the whole glass took and the PSRAM it needed at its peak.
  void set_plain(sensor::Sensor *time, sensor::Sensor *psram) { plain_ = {time, psram}; }
  void set_tinted(sensor::Sensor *time, sensor::Sensor *psram) { tinted_ = {time, psram}; }
  void measure(lv_obj_t *glass, lv_obj_t *tint);

 protected:
  struct Cost {
    sensor::Sensor *time{}, *psram{};
  };
  static void redraw(lv_obj_t *glass, const Cost &cost, const char *what);
  Cost plain_, tinted_;
#endif

 public:
  // The room's light as the camera saw it over the last minutes; unknown without a camera.
  const RoomColour &room() const { return room_; }
  // A face that follows the room came onto the glass, or left it.
  void follow(bool on) { following_ += on ? 1 : -1; }

#ifdef USE_ROOM_TINT_CAMERA
  void on_interval(uint32_t now_ms) override;
#endif
#ifdef USE_ROOM_TINT_LIGHT
  // The part "Log the room's light": the colour of the light the camera sees, before white balance, and what the plugin
  // makes of it.
  void set_room_light(sensor::Sensor *red, sensor::Sensor *blue, sensor::Sensor *pixels, sensor::Sensor *temperature) {
    red_ = red;
    blue_ = blue;
    pixels_ = pixels;
    temperature_ = temperature;
  }
#endif

 protected:
  RoomColour room_;
  int following_{0};  // a new face may come before the last one is gone
#ifdef USE_ROOM_TINT_CAMERA
  void publish_light_();
  void rest_();
  RoomLight light_;
  bool asked_{false};    // the image processor hands out its statistics
  bool sensing_{false};  // the core's dot, as this plugin told it
  uint32_t last_sample_ms_{0}, last_light_ms_{0};
#endif
#ifdef USE_ROOM_TINT_LIGHT
  sensor::Sensor *red_{}, *blue_{}, *pixels_{}, *temperature_{};
#endif
};

}  // namespace esphome::room_tint
