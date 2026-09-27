#include "ui/spinbox.h"

#include <cmath>

#include "ui/button.h"

namespace ui {

Spinbox::Spinbox(lv_obj_t* parent) : Obj(lv_obj_create(parent)) {
  // 1. Setup the C++ wrapper's root object as a Flexbox Container
  lv_obj_remove_style_all(lv_obj());         // Remove default panel styling/padding
  lv_obj_set_style_pad_all(lv_obj(), 8, 0);  // Padding to ensure the buttons don't clip sides.
  lv_obj_set_layout(lv_obj(), LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(lv_obj(), LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(lv_obj(), LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  // The container natively wraps its own height, and separates buttons slightly
  lv_obj_set_height(lv_obj(), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_column(lv_obj(), 4, 0);

  // 2. Create the children in visual left-to-right order
  shift_left_btn_ = new Button(lv_obj());
  decrement_btn_ = new Button(lv_obj());

  spinbox_obj_ = lv_spinbox_create(lv_obj());
  // The spinbox acts as a spring, consuming all available horizontal space
  lv_obj_set_flex_grow(spinbox_obj_, 1);

  increment_btn_ = new Button(lv_obj());
  shift_right_btn_ = new Button(lv_obj());

  // 3. Configure symbols
  lv_obj_set_style_bg_image_src(shift_left_btn_->get_lv_obj(), LV_SYMBOL_LEFT, 0);
  lv_obj_set_style_bg_image_src(decrement_btn_->get_lv_obj(), LV_SYMBOL_MINUS, 0);
  lv_obj_set_style_bg_image_src(increment_btn_->get_lv_obj(), LV_SYMBOL_PLUS, 0);
  lv_obj_set_style_bg_image_src(shift_right_btn_->get_lv_obj(), LV_SYMBOL_RIGHT, 0);

  decrement_btn_->on_click([this] {
    int32_t val = get_value() - lv_spinbox_get_step(spinbox_obj_);
    if (val < min_val_) val = min_val_;
    value(val);  // Safely triggers the pre-calc
  });

  increment_btn_->on_click([this] {
    int32_t val = get_value() + lv_spinbox_get_step(spinbox_obj_);
    if (val > max_val_) val = max_val_;
    value(val);  // Safely triggers the pre-calc
  });

  shift_left_btn_->on_click([this] {
    uint32_t current_step = lv_spinbox_get_step(spinbox_obj_);
    if (current_step < 100000000) {
      step(current_step * 10);  // Move cursor left
    }
  });

  shift_right_btn_->on_click([this] {
    uint32_t current_step = lv_spinbox_get_step(spinbox_obj_);
    if (current_step > 1) {
      step(current_step / 10);  // Move cursor right
    }
  });

  // Ensure initial range defaults are applied to LVGL
  lv_spinbox_set_range(spinbox_obj_, min_val_, max_val_);

  text_align(Align::RightMid);  // Right align by default (it's numbers).

  // Apply default button states
  value(0);  // Initialize formatting

  // 5. Auto-Layout Hook: Match buttons to the spinbox's native height
  on_event(LV_EVENT_SIZE_CHANGED, [this] {
    // Find the rendered height of the spinbox
    lv_coord_t h = lv_obj_get_height(spinbox_obj_);

    // Fallback if LVGL hasn't calculated the spinbox yet
    if (h <= 0) h = lv_obj_get_height(lv_obj());

    lv_coord_t target_btn_size = (custom_button_size_ > 0) ? custom_button_size_ : h;
    layout_buttons(target_btn_size);
  });
}

Spinbox& Spinbox::size(lv_coord_t width, lv_coord_t height, lv_coord_t button_size) {
  custom_button_size_ = button_size;

  // Set the wrapper container's size
  Obj<Spinbox, EventObjBase>::size(width, height);

  // Always let the spinbox dictate its own natural font-based height, otherwise it will be
  // off-center.
  lv_obj_set_height(spinbox_obj_, LV_SIZE_CONTENT);

  return *this;
}

Spinbox& Spinbox::hide_arrows(bool hide) {
  shift_left_btn_->hidden(hide);
  shift_right_btn_->hidden(hide);
  return *this;
}

void Spinbox::layout_buttons(lv_coord_t height) {
  // Flexbox handles the X/Y positioning automatically.
  // We just need to give the buttons a square size based on the height.
  shift_left_btn_->size(height, height);
  decrement_btn_->size(height, height);
  increment_btn_->size(height, height);
  shift_right_btn_->size(height, height);
}

// --- Dynamic Formatting Magic ---
void Spinbox::update_digit_format(int32_t target_val, uint32_t target_step) {
  // 1. How many digits does the physical number require? (e.g. 500 requires 3)
  int32_t abs_val = std::abs(target_val);
  uint32_t num_digits = 1;
  while (abs_val >= 10) {
    num_digits++;
    abs_val /= 10;
  }

  // 2. How many digits does the cursor require? (e.g. Editing thousands requires 4)
  uint32_t step_digits = 1;
  uint32_t temp_step = target_step;
  while (temp_step >= 10) {
    step_digits++;
    temp_step /= 10;
  }

  // 3. The true format is the larger of the two!
  digit_count_ = std::max(num_digits, step_digits);
  if (digit_count_ > 9) digit_count_ = 9;

  // 4. Update the format (LVGL expands the text box)
  lv_spinbox_set_digit_format(spinbox_obj_, digit_count_, 0);

  // CRITICAL FIX 1: LVGL permanently clamps the internal range_max down when
  // digit format is reduced. We MUST aggressively restore our custom bounds
  // every time we alter the format so it is allowed to grow again!
  lv_spinbox_set_range(spinbox_obj_, min_val_, max_val_);

  // CRITICAL FIX 2: Changing digit formats resets the cursor (step) back to 1
  // in many LVGL versions. We restore it here so the user's cursor doesn't jump.
  lv_spinbox_set_step(spinbox_obj_, target_step);
}

void Spinbox::sync_button_states() {
  int32_t current_step = lv_spinbox_get_step(spinbox_obj_);

  // If step is 1, we are at the right-most digit (ones place)
  if (current_step <= 1) {
    lv_obj_add_state(shift_right_btn_->get_lv_obj(), LV_STATE_DISABLED);
  } else {
    lv_obj_remove_state(shift_right_btn_->get_lv_obj(), LV_STATE_DISABLED);
  }

  if (digit_count_ >= 9 || (current_step * 10) > max_val_) {
    lv_obj_add_state(shift_left_btn_->get_lv_obj(), LV_STATE_DISABLED);
  } else {
    lv_obj_remove_state(shift_left_btn_->get_lv_obj(), LV_STATE_DISABLED);
  }
}

Spinbox::Spinbox(ObjBase* parent) : Spinbox(parent->get_lv_obj()) {
}

}  // namespace ui