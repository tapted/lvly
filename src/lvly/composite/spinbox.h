#pragma once

#include "lvly/button.h"
#include "lvly/obj.h"

#if LV_USE_SPINBOX && LV_USE_BUTTON && LV_USE_LABEL

namespace lvly {

class Spinbox : public Obj {
 public:
  Spinbox() = default;
  Spinbox(const Spinbox&) = delete;
  Spinbox& operator=(const Spinbox&) = delete;
  Spinbox(Spinbox&&) = delete;
  Spinbox& operator=(Spinbox&&) = delete;

  Spinbox& emplace(lv_obj_t* parent);
  Spinbox& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  // Route API calls to the internal spinbox_obj_
  int32_t get_value() const { return lv_spinbox_get_value(spinbox_obj_); }

  // Overridden to properly route height to the internal spinbox
  Spinbox& size(int32_t width, int32_t height = Content, int32_t button_size = 0);

  Spinbox& hide_arrows(bool hide = true);
  Spinbox& pad_text(int32_t padding, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_all(spinbox_obj_, padding, selector);
    return *this;
  }

  Spinbox& value(int32_t val) {
    update_digit_format(val, lv_spinbox_get_step(spinbox_obj_));
    lv_spinbox_set_value(spinbox_obj_, val);
    sync_button_states();
    return *this;
  }

  Spinbox& step(uint32_t step_val) {
    update_digit_format(lv_spinbox_get_value(spinbox_obj_), step_val);
    lv_spinbox_set_step(spinbox_obj_, step_val);
    sync_button_states();
    return *this;
  }

  Spinbox& range(int32_t min, int32_t max) {
    min_val_ = min;
    max_val_ = max;
    lv_spinbox_set_range(spinbox_obj_, min, max);
    return *this;
  }

  Spinbox& text_align(Align align = Align::Center, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_align(spinbox_obj_, to_lv_text_align(align), selector);
    return *this;
  }

  Spinbox& text_color(Color color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_color(spinbox_obj_, color, selector);
    return *this;
  }

  Spinbox& text_font(const lv_font_t* font, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_font(spinbox_obj_, font, selector);
    // Tell the container to recalculate layout in case the new font is taller
    lv_obj_send_event(lv_obj(), LV_EVENT_SIZE_CHANGED, nullptr);
    return *this;
  }

 private:
  void layout_buttons(int32_t height);
  void update_digit_format(int32_t target_val, uint32_t target_step);
  void sync_button_states();

  lv_obj_t* spinbox_obj_ = nullptr;  // The actual LVGL spinbox

  Button shift_left_btn_;
  Button decrement_btn_;
  Button increment_btn_;
  Button shift_right_btn_;

  uint32_t digit_count_ = 1;
  int32_t custom_button_size_ = 0;

  int32_t min_val_ = 0;
  int32_t max_val_ = 99999999;
};

}  // namespace lvly

#endif  // LV_USE_SPINBOX && LV_USE_BUTTON && LV_USE_LABEL
