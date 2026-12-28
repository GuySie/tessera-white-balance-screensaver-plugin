#include "room_tint.h"
#include "tint.h"

#ifdef USE_ROOM_TINT_MEASURE
#include <esp_heap_caps.h>
#include <esp_timer.h>
#endif
#ifdef USE_ROOM_TINT_CAMERA
#include <esp_video_isp_pipeline.h>
#ifdef USE_ROOM_TINT_SC202CS
#include <esp_ipa.h>
#endif
#endif
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::room_tint {

namespace ui = tessera::ui;

[[maybe_unused]] static const char *const TAG = "room_tint";

// A face that follows the room draws the photo anew at most this often: it takes the glass a good half second.
static constexpr uint32_t REDRAW_MS = 60000;

// A face of the screensaver's photos: the step's own photo under it (`backdrop: true`), and one block over the whole
// glass that LVGL multiplies the photo by. Black stays black and nothing gets lighter.
class TintSaver : public tessera::Saver {
 public:
  explicit TintSaver(RoomTint *plugin) : plugin_(plugin) {}
  ~TintSaver() override {
    if (follow_) plugin_->follow(false);
  }

  void show(const tessera::SaverContext &c) override {
    glass_ = c.parent;
    tint_ = ui::block(c.parent, theme::INK);
    lv_obj_set_pos(tint_, 0, 0);
    lv_obj_set_size(tint_, c.width, c.height);
    // Square corners: a block that fills its layer whole lets LVGL draw it in RGB565, without an alpha channel.
    lv_obj_set_style_radius(tint_, 0, 0);
    lv_obj_set_style_blend_mode(tint_, LV_BLEND_MODE_MULTIPLY, 0);
    warmth_ = c.options["warmth"] | 40.0f;
    strength_ = c.options["strength"] | 60.0f;
    follow_ = c.options["follow"] | false;
    if (follow_) plugin_->follow(true);
    paint_(wanted_());
  }

  void on_tick(uint32_t) override {
    if (follow_ && millis() - painted_ms_ >= REDRAW_MS) {
      const Rgb colour = wanted_();
      if (colour.differs(painted_)) paint_(colour);
    }
#ifdef USE_ROOM_TINT_MEASURE
    if (++ticks_ % 30 == 10 && !lv_obj_has_flag(tint_, LV_OBJ_FLAG_HIDDEN)) plugin_->measure(glass_, tint_);
#endif
  }

 private:
  // The person's own warmth, also while the room's light is not known.
  Rgb wanted_() const {
    const bool room = follow_ && plugin_->room().known();
    return tint_of(room ? match_of(plugin_->room().kelvin()) : kelvin_of(warmth_), strength_);
  }

  void paint_(const Rgb &colour) {
    painted_ = colour;
    painted_ms_ = millis();
    // The room's light is no role of the theme: the one colour here that is worked out.
    lv_obj_set_style_bg_color(tint_, lv_color_make(colour.r, colour.g, colour.b), 0);
    // No tint: no block, so the photo costs what it costs without the plugin.
    lv_obj_set_flag(tint_, LV_OBJ_FLAG_HIDDEN, colour.none());
  }

  RoomTint *plugin_;
  float warmth_ = 0, strength_ = 0;
  bool follow_ = false;
  Rgb painted_;
  uint32_t painted_ms_ = 0;
  [[maybe_unused]] uint32_t ticks_ = 0;
  lv_obj_t *glass_{}, *tint_{};
};

void RoomTint::setup() {
  add_saver("tint", tessera::SaverStep::PHOTOS, [this]() { return new TintSaver(this); });
#if defined(USE_ROOM_TINT_CAMERA) && defined(USE_ROOM_TINT_SC202CS)
  // Its table was measured with a wider white filter than Screen camera's own. Without that filter the camera sees
  // other values, and the plugin does what it did before the table.
  const esp_ipa_config_t *config = esp_ipa_pipeline_get_config("SC202CS");
  const bool wide = config != nullptr && config->awb != nullptr && config->awb->range.bg_min < 0.35f &&
                    config->awb->range.rg_max > 1.05f;
  if (wide) room_.set_camera(SC202CS_WIDE);
  ESP_LOGI(TAG, "Camera SC202CS: %s", wide ? "its own colour table" : "ordinary white filter, so not its own colour table");
#endif
}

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

#ifdef USE_ROOM_TINT_CAMERA
// One reading of the light is the mean of this long.
static constexpr uint32_t LIGHT_MS = 5000;
// No sample for this long: the camera rests.
static constexpr uint32_t STALE_MS = 10000;

// A few samples a second of what the image processor already counts for the camera's own white balance. They only come
// while something else runs the camera (Screen camera's light level and motion, its video, a picture): this never starts it.
void RoomTint::on_interval(uint32_t now_ms) {
#ifdef USE_ROOM_TINT_LIGHT
  constexpr bool logging = true;
#else
  constexpr bool logging = false;
#endif
  // Nobody asks for the light: the camera is not read.
  if (following_ == 0 && !logging) {
    if (asked_) esp_video_isp_pipeline_stop_dump_stats();
    asked_ = false;
    if (sensing_) rest_();
    return;
  }
  // Large for the loop's stack, and used by this one task only.
  static esp_video_isp_stats_t stats;
  // Waits for nothing: the queue holds the first frame since the last look, or none.
  const esp_err_t result = esp_video_isp_pipeline_dump_stats(&stats, 0);
  if (result == ESP_ERR_INVALID_STATE) {
    // No queue yet, or the camera started anew without it. Refused while the camera is not set up.
    asked_ = esp_video_isp_pipeline_start_dump_stats(1) == ESP_OK;
  } else if (result == ESP_OK && (stats.flags & ESP_VIDEO_ISP_STATS_FLAG_AWB)) {
    const auto &white = stats.awb.awb_result;
    light_.add(white.white_patch_num, white.sum_r, white.sum_g, white.sum_b);
    last_sample_ms_ = now_ms;
    if (!sensing_) {
      sensing_ = true;
      last_light_ms_ = now_ms;
      tessera::capturing(this, tessera::Capture::SENSING, true);
    }
  }
  if (!sensing_) return;
  if (now_ms - last_sample_ms_ >= STALE_MS) {
    rest_();
  } else if (light_.frames > 0 && now_ms - last_light_ms_ >= LIGHT_MS) {
    last_light_ms_ = now_ms;
    room_.add(light_, now_ms);
    publish_light_();
    light_ = {};
  }
}

// The camera is not read any more. The room keeps its last colour.
void RoomTint::rest_() {
  sensing_ = false;
  tessera::capturing(this, tessera::Capture::SENSING, false);
  light_ = {};
  publish_light_();  // unknown
}

void RoomTint::publish_light_() {
  ESP_LOGD(TAG, "Room light: red %.3f, blue %.3f, %.0f pixels; the room %.0f K", light_.red_ratio(), light_.blue_ratio(),
           light_.pixels(), room_.kelvin());
#ifdef USE_ROOM_TINT_LIGHT
  red_->publish_state(light_.red_ratio());
  blue_->publish_state(light_.blue_ratio());
  pixels_->publish_state(light_.pixels());
  temperature_->publish_state(room_.kelvin());
#endif
}
#endif

}  // namespace esphome::room_tint
