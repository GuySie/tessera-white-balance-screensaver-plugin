#include "room_tint.h"
#include "tint.h"

#ifdef USE_ROOM_TINT_MEASURE
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include "esphome/core/log.h"
#endif

namespace esphome::room_tint {

namespace ui = tessera::ui;

// A face of the screensaver's photos: the step's own photo under it (`backdrop: true`), and one block over the whole
// glass that LVGL multiplies the photo by. Black stays black and nothing gets lighter.
class TintSaver : public tessera::Saver {
 public:
  explicit TintSaver(RoomTint *plugin) : plugin_(plugin) {}

  void show(const tessera::SaverContext &c) override {
    glass_ = c.parent;
    tint_ = ui::block(c.parent, theme::INK);
    lv_obj_set_pos(tint_, 0, 0);
    lv_obj_set_size(tint_, c.width, c.height);
    // Square corners: a block that fills its layer whole lets LVGL draw it in RGB565, without an alpha channel.
    lv_obj_set_style_radius(tint_, 0, 0);
    lv_obj_set_style_blend_mode(tint_, LV_BLEND_MODE_MULTIPLY, 0);
    paint_(tint_of(kelvin_of(c.options["warmth"] | 40.0f), c.options["strength"] | 60.0f));
  }

#ifdef USE_ROOM_TINT_MEASURE
  void on_tick(uint32_t) override {
    if (++ticks_ % 30 == 10 && !lv_obj_has_flag(tint_, LV_OBJ_FLAG_HIDDEN)) plugin_->measure(glass_, tint_);
  }
#endif

 private:
  void paint_(const Rgb &colour) {
    // The room's light is no role of the theme: the one colour here that is worked out.
    lv_obj_set_style_bg_color(tint_, lv_color_make(colour.r, colour.g, colour.b), 0);
    // No tint: no block, so the photo costs what it costs without the plugin.
    lv_obj_set_flag(tint_, LV_OBJ_FLAG_HIDDEN, colour.none());
  }

  [[maybe_unused]] RoomTint *plugin_;
  [[maybe_unused]] uint32_t ticks_ = 0;
  lv_obj_t *glass_{}, *tint_{};
};

void RoomTint::setup() {
  add_saver("tint", tessera::SaverStep::PHOTOS, [this]() { return new TintSaver(this); });
}

#ifdef USE_ROOM_TINT_MEASURE
static const char *const TAG = "room_tint";

void RoomTint::redraw(lv_obj_t *glass, const Cost &cost, const char *what) {
  lv_obj_invalidate(glass);
  const size_t before = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  heap_caps_monitor_local_minimum_free_size_start();
  const int64_t start = esp_timer_get_time();
  lv_refr_now(lv_obj_get_display(glass));
  const float ms = (esp_timer_get_time() - start) / 1000.0f;
  const size_t least = heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM);
  heap_caps_monitor_local_minimum_free_size_stop();
  const float kb = before > least ? (before - least) / 1024.0f : 0.0f;
  ESP_LOGI(TAG, "Redraw %s: %.1f ms, %.1f KB of PSRAM at its peak", what, ms, kb);
  if (cost.time != nullptr) cost.time->publish_state(ms);
  if (cost.psram != nullptr) cost.psram->publish_state(kb);
}

void RoomTint::measure(lv_obj_t *glass, lv_obj_t *tint) {
  // What waits to be drawn goes first, so each of the two redraws is the whole glass once.
  lv_refr_now(lv_obj_get_display(glass));
  lv_obj_add_flag(tint, LV_OBJ_FLAG_HIDDEN);
  redraw(glass, plain_, "without tint");
  lv_obj_remove_flag(tint, LV_OBJ_FLAG_HIDDEN);
  redraw(glass, tinted_, "with tint");
}
#endif

}  // namespace esphome::room_tint
