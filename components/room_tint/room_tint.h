#pragma once
#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/components/smart_display/plugin_api.h"
#ifdef USE_ROOM_TINT_MEASURE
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
};

}  // namespace esphome::room_tint
