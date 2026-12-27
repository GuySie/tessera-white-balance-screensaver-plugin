#include "room_tint.h"
#include "tint.h"

#ifdef USE_ROOM_TINT_MEASURE
#include <esp_heap_caps.h>
#include <esp_timer.h>
#endif
#ifdef USE_ROOM_TINT_LIGHT
#include <esp_video_isp_pipeline.h>
#endif
#include "esphome/core/log.h"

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

[[maybe_unused]] static const char *const TAG = "room_tint";

#ifdef USE_ROOM_TINT_MEASURE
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

#ifdef USE_ROOM_TINT_LIGHT
// The light goes to Home Assistant this often, as the mean of the samples since the last time.
static constexpr uint32_t PUBLISH_MS = 5000;
// No sample for this long: the camera rests.
static constexpr uint32_t STALE_MS = 10000;

// A few samples a second of what the image processor already counts for the camera's own white balance. It only comes while
// something else runs the camera (Screen camera's light level and motion, its video, a picture): this never starts it.
void RoomTint::on_interval(uint32_t now_ms) {
  // Large for the loop's stack, and used by this one task only.
  static esp_video_isp_stats_t stats;
  // Waits for nothing: the queue holds the first frame since the last look, or none.
  const esp_err_t result = esp_video_isp_pipeline_dump_stats(&stats, 0);
  if (result == ESP_ERR_INVALID_STATE) {
    // No queue yet, or the camera started anew without it. Refused while the camera is not set up.
    esp_video_isp_pipeline_start_dump_stats(1);
  } else if (result == ESP_OK && (stats.flags & ESP_VIDEO_ISP_STATS_FLAG_AWB)) {
    const auto &white = stats.awb.awb_result;
    light_.add(white.white_patch_num, white.sum_r, white.sum_g, white.sum_b);
    last_sample_ms_ = now_ms;
    if (!sensing_) {
      sensing_ = true;
      last_publish_ms_ = now_ms;
      tessera::capturing(this, tessera::Capture::SENSING, true);
    }
  }
  if (!sensing_) return;
  if (now_ms - last_sample_ms_ >= STALE_MS) {
    sensing_ = false;
    tessera::capturing(this, tessera::Capture::SENSING, false);
    light_ = {};
    publish_light_();  // unknown
  } else if (light_.frames > 0 && now_ms - last_publish_ms_ >= PUBLISH_MS) {
    last_publish_ms_ = now_ms;
    publish_light_();
    light_ = {};
  }
}

void RoomTint::publish_light_() {
  ESP_LOGD(TAG, "Room light: red %.3f, blue %.3f, %.0f pixels", light_.red_ratio(), light_.blue_ratio(), light_.pixels());
  red_->publish_state(light_.red_ratio());
  blue_->publish_state(light_.blue_ratio());
  pixels_->publish_state(light_.pixels());
}
#endif

}  // namespace esphome::room_tint
