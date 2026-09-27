#include "ui/slider_button.h"

namespace ui {
namespace {
// Define our styling constants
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

SliderButton::SliderButton(lv_obj_t* parent) : Obj(lv_slider_create(parent)) {
  lv_slider_set_range(lv_obj(), 0, 100);
  lv_slider_set_value(lv_obj(), MIN_VALUE, LV_ANIM_OFF);
  lv_obj_set_style_anim_duration(lv_obj(), 150, LV_PART_MAIN);

  lv_label_ = lv_label_create(lv_obj());
  lv_obj_add_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);

  // ==========================================
  // Track Styling (LV_PART_MAIN)
  // ==========================================
  lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(0x333333), LV_PART_MAIN);
  lv_obj_set_style_radius(lv_obj(), CORNER_RADIUS, LV_PART_MAIN);

  // FIX: This padding forces the knob's travel area to stay fully inside the track!
  lv_obj_set_style_pad_all(lv_obj(), 6, LV_PART_MAIN);

  // Hide the left-side fill indicator
  lv_obj_set_style_bg_opa(lv_obj(), LV_OPA_TRANSP, LV_PART_INDICATOR);

  // ==========================================
  // Knob Styling (LV_PART_KNOB)
  // ==========================================
  lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(KNOB_DEFAULT_COLOR), LV_PART_KNOB);
  lv_obj_set_style_radius(lv_obj(), CORNER_RADIUS, LV_PART_KNOB);

  // Remove any default padding from the knob so it fits precisely inside the track's padding
  lv_obj_set_style_pad_all(lv_obj(), 0, LV_PART_KNOB);

  // 1. Handle Dragging: Fading text and dynamic glow feedback
  on_event(LV_EVENT_VALUE_CHANGED, [this] {
    int32_t val = lv_slider_get_value(lv_obj());

    // Fade the text
    lv_opa_t opa = 255 - (val * 255 / 100);
    lv_obj_set_style_text_opa(lv_label_, opa, 0);

    // Visual indicator: Turn red and glow if they hit the threshold
    if (val >= UNLOCK_THRESHOLD) {
      lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(KNOB_ACTIVE_COLOR), LV_PART_KNOB);
      lv_obj_set_style_shadow_width(lv_obj(), 20, LV_PART_KNOB);
      lv_obj_set_style_shadow_color(lv_obj(), lv_color_hex(KNOB_ACTIVE_COLOR), LV_PART_KNOB);
      lv_obj_set_style_shadow_opa(lv_obj(), LV_OPA_COVER, LV_PART_KNOB);
    } else {
      // Revert to default blue if they drag backward out of the zone
      lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(KNOB_DEFAULT_COLOR), LV_PART_KNOB);
      lv_obj_set_style_shadow_width(lv_obj(), 0, LV_PART_KNOB);
    }
  });

  // 2. Handle Release
  on_event(LV_EVENT_RELEASED, [this] {
    int32_t val = lv_slider_get_value(lv_obj());

    if (val >= UNLOCK_THRESHOLD) {
      // Trigger the custom event for the user callback
      lv_obj_send_event(lv_obj(), get_unlocked_event(), nullptr);
    }

    // Reset everything back to the starting state
    lv_slider_set_value(lv_obj(), MIN_VALUE, LV_ANIM_ON);

    lv_obj_set_style_text_opa(lv_label_, 255, 0);
    lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(KNOB_DEFAULT_COLOR), LV_PART_KNOB);
    lv_obj_set_style_shadow_width(lv_obj(), 0, LV_PART_KNOB);
  });
}

SliderButton::SliderButton(ObjBase* parent) : SliderButton(parent->get_lv_obj()) {
}

SliderButton::~SliderButton() = default;

SliderButton& SliderButton::label(const std::string& text) {
  lv_obj_remove_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(lv_label_, text.c_str());
  lv_obj_center(lv_label_);
  return *this;
}

SliderButton& SliderButton::on_click(Callback::func_t cb) {
  click_event_token_ = on_event(get_unlocked_event(), std::move(cb));
  return *this;
}

}  // namespace ui