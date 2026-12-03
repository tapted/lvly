#include "ui/slider_button.h"

namespace ui {
namespace {
constexpr uint32_t KNOB_DEFAULT_COLOR = 0x0A84FF;  // iOS System Blue
constexpr uint32_t KNOB_ACTIVE_COLOR = 0xFF3B30;   // iOS System Red
constexpr int32_t UNLOCK_THRESHOLD = 95;           // Percentage required to trigger
constexpr lv_coord_t CORNER_RADIUS = 12;  // 12px for a rounded rectangle (instead of circle)
constexpr int32_t MIN_VALUE = 12;
}  // namespace

lv_event_code_t SliderButton::get_unlocked_event() {
  static uint32_t ev = lv_event_register_id();
  return static_cast<lv_event_code_t>(ev);
}

void SliderButton::on_value_changed_cb(lv_event_t* e) {
  lv_obj_t* slider = lv_event_get_target_obj(e);
  lv_obj_t* lbl = static_cast<lv_obj_t*>(lv_event_get_user_data(e));
  int32_t val = lv_slider_get_value(slider);

  lv_opa_t opa = 255 - (val * 255 / 100);
  lv_obj_set_style_text_opa(lbl, opa, 0);

  if (val >= UNLOCK_THRESHOLD) {
    lv_obj_set_style_bg_color(slider, lv_color_hex(KNOB_ACTIVE_COLOR), LV_PART_KNOB);
    lv_obj_set_style_shadow_width(slider, 20, LV_PART_KNOB);
    lv_obj_set_style_shadow_color(slider, lv_color_hex(KNOB_ACTIVE_COLOR), LV_PART_KNOB);
    lv_obj_set_style_shadow_opa(slider, LV_OPA_COVER, LV_PART_KNOB);
  } else {
    lv_obj_set_style_bg_color(slider, lv_color_hex(KNOB_DEFAULT_COLOR), LV_PART_KNOB);
    lv_obj_set_style_shadow_width(slider, 0, LV_PART_KNOB);
  }
}

void SliderButton::on_released_cb(lv_event_t* e) {
  lv_obj_t* slider = lv_event_get_target_obj(e);
  lv_obj_t* lbl = static_cast<lv_obj_t*>(lv_event_get_user_data(e));
  int32_t val = lv_slider_get_value(slider);

  if (val >= UNLOCK_THRESHOLD) {
    lv_obj_send_event(slider, get_unlocked_event(), nullptr);
  }

  lv_slider_set_value(slider, MIN_VALUE, LV_ANIM_ON);
  lv_obj_set_style_text_opa(lbl, 255, 0);
  lv_obj_set_style_bg_color(slider, lv_color_hex(KNOB_DEFAULT_COLOR), LV_PART_KNOB);
  lv_obj_set_style_shadow_width(slider, 0, LV_PART_KNOB);
}

SliderButton& SliderButton::emplace(lv_obj_t* parent) {
  click_dsc_ = nullptr;
  set_lv_obj(lv_slider_create(parent));

  lv_slider_set_range(lv_obj(), 0, 100);
  lv_slider_set_value(lv_obj(), MIN_VALUE, LV_ANIM_OFF);
  lv_obj_set_style_anim_duration(lv_obj(), 150, LV_PART_MAIN);

  lv_label_ = lv_label_create(lv_obj());
  lv_obj_add_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);

  // Track Styling (LV_PART_MAIN)
  lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(0x333333), LV_PART_MAIN);
  lv_obj_set_style_radius(lv_obj(), CORNER_RADIUS, LV_PART_MAIN);
  lv_obj_set_style_pad_all(lv_obj(), 6, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(lv_obj(), LV_OPA_TRANSP, LV_PART_INDICATOR);

  // Knob Styling (LV_PART_KNOB)
  lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(KNOB_DEFAULT_COLOR), LV_PART_KNOB);
  lv_obj_set_style_radius(lv_obj(), CORNER_RADIUS, LV_PART_KNOB);
  lv_obj_set_style_pad_all(lv_obj(), 0, LV_PART_KNOB);

  lv_obj_add_event_cb(lv_obj(), on_value_changed_cb, LV_EVENT_VALUE_CHANGED, lv_label_);
  lv_obj_add_event_cb(lv_obj(), on_released_cb, LV_EVENT_RELEASED, lv_label_);
  return *this;
}

SliderButton& SliderButton::label(const std::string& text) {
  lv_obj_remove_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(lv_label_, text.c_str());
  lv_obj_center(lv_label_);
  return *this;
}

}  // namespace ui
