#include "lvly/composite/spinbox.h"

#if LV_USE_SPINBOX && LV_USE_BUTTON && LV_USE_LABEL

#include <algorithm>
#include <cmath>

namespace lvly {

Spinbox& Spinbox::emplace(lv_obj_t* parent) {
  set_lv_obj(lv_obj_create(parent));

  // 1. Setup the root object as a flexbox container
  remove_style_all().pad({.all = 8}).height(Content).flex_row({.gap = 4});

  // 2. Create the children in visual left-to-right order
  shift_left_btn_.emplace(lv_obj());
  decrement_btn_.emplace(lv_obj());

  spinbox_obj_ = lv_spinbox_create(lv_obj());
  // The spinbox acts as a spring, consuming all available horizontal space
  lv_obj_set_flex_grow(spinbox_obj_, 1);

  increment_btn_.emplace(lv_obj());
  shift_right_btn_.emplace(lv_obj());

  // 3. Configure symbols
  shift_left_btn_.bg_image(LV_SYMBOL_LEFT);
  decrement_btn_.bg_image(LV_SYMBOL_MINUS);
  increment_btn_.bg_image(LV_SYMBOL_PLUS);
  shift_right_btn_.bg_image(LV_SYMBOL_RIGHT);

  decrement_btn_.on_click([this] {
    int32_t val = get_value() - lv_spinbox_get_step(spinbox_obj_);
    if (val < min_val_) val = min_val_;
    value(val);
  });

  increment_btn_.on_click([this] {
    int32_t val = get_value() + lv_spinbox_get_step(spinbox_obj_);
    if (val > max_val_) val = max_val_;
    value(val);
  });

  shift_left_btn_.on_click([this] {
    uint32_t current_step = lv_spinbox_get_step(spinbox_obj_);
    if (current_step < 100000000) {
      step(current_step * 10);
    }
  });

  shift_right_btn_.on_click([this] {
    uint32_t current_step = lv_spinbox_get_step(spinbox_obj_);
    if (current_step > 1) {
      step(current_step / 10);
    }
  });

  // Ensure initial range defaults are applied to LVGL
  lv_spinbox_set_range(spinbox_obj_, min_val_, max_val_);

  text_align(Align::RightMid);  // Right align by default (it's numbers)

  // Apply default button states
  value(0);

  // 4. Auto-layout hook: match buttons to the spinbox's native height
  on_event(LV_EVENT_SIZE_CHANGED, [this] {
    int32_t h = lv_obj_get_height(spinbox_obj_);
    if (h <= 0) h = get_height();
    int32_t target_btn_size = (custom_button_size_ > 0) ? custom_button_size_ : h;
    layout_buttons(target_btn_size);
  });

  return *this;
}

Spinbox& Spinbox::size(int32_t width, int32_t height, int32_t button_size) {
  custom_button_size_ = button_size;
  Obj::size(width, height);
  lv_obj_set_height(spinbox_obj_, Content);
  return *this;
}

Spinbox& Spinbox::hide_arrows(bool hide) {
  shift_left_btn_.hidden(hide);
  shift_right_btn_.hidden(hide);
  return *this;
}

void Spinbox::layout_buttons(int32_t height) {
  shift_left_btn_.size(height, height);
  decrement_btn_.size(height, height);
  increment_btn_.size(height, height);
  shift_right_btn_.size(height, height);
}

void Spinbox::update_digit_format(int32_t target_val, uint32_t target_step) {
  int32_t abs_val = std::abs(target_val);
  uint32_t num_digits = 1;
  while (abs_val >= 10) {
    num_digits++;
    abs_val /= 10;
  }

  uint32_t step_digits = 1;
  uint32_t temp_step = target_step;
  while (temp_step >= 10) {
    step_digits++;
    temp_step /= 10;
  }

  digit_count_ = std::max(num_digits, step_digits);
  if (digit_count_ > 9) digit_count_ = 9;

  lv_spinbox_set_digit_format(spinbox_obj_, digit_count_, 0);
  lv_spinbox_set_range(spinbox_obj_, min_val_, max_val_);
  lv_spinbox_set_step(spinbox_obj_, target_step);
}

void Spinbox::sync_button_states() {
  int32_t current_step = lv_spinbox_get_step(spinbox_obj_);
  shift_right_btn_.disable(current_step <= 1);
  shift_left_btn_.disable(digit_count_ >= 9 || (current_step * 10) > max_val_);
}

}  // namespace lvly

#endif  // LV_USE_SPINBOX && LV_USE_BUTTON && LV_USE_LABEL
