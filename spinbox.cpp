#include "ui/spinbox.h"

#include "ui/button.h"

namespace ui {

Spinbox::Spinbox(lv_obj_t* parent) : Obj(lv_obj_create(parent)) {
  // 1. Setup the C++ wrapper's root object as a Flexbox Container
  lv_obj_remove_style_all(lv_obj_);  // Remove default panel styling/padding
  lv_obj_set_layout(lv_obj_, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(lv_obj_, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(lv_obj_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  // The container natively wraps its own height, and separates buttons slightly
  lv_obj_set_height(lv_obj_, LV_SIZE_CONTENT);
  lv_obj_set_style_pad_column(lv_obj_, 4, 0);

  // 2. Create the children in visual left-to-right order
  shift_left_btn_ = new Button(lv_obj_);
  decrement_btn_ = new Button(lv_obj_);

  spinbox_obj_ = lv_spinbox_create(lv_obj_);
  // The spinbox acts as a spring, consuming all available horizontal space
  lv_obj_set_flex_grow(spinbox_obj_, 1);

  increment_btn_ = new Button(lv_obj_);
  shift_right_btn_ = new Button(lv_obj_);

  // 3. Configure symbols
  lv_obj_set_style_bg_image_src(shift_left_btn_->get_lv_obj(), LV_SYMBOL_LEFT, 0);
  lv_obj_set_style_bg_image_src(decrement_btn_->get_lv_obj(), LV_SYMBOL_MINUS, 0);
  lv_obj_set_style_bg_image_src(increment_btn_->get_lv_obj(), LV_SYMBOL_PLUS, 0);
  lv_obj_set_style_bg_image_src(shift_right_btn_->get_lv_obj(), LV_SYMBOL_RIGHT, 0);

  // 4. Hook up click callbacks
  decrement_btn_->on_click([this] { lv_spinbox_decrement(spinbox_obj_); });
  increment_btn_->on_click([this] { lv_spinbox_increment(spinbox_obj_); });

  shift_left_btn_->on_click([this] {
    lv_spinbox_step_prev(spinbox_obj_);
    update_button_states();
  });

  shift_right_btn_->on_click([this] {
    lv_spinbox_step_next(spinbox_obj_);
    update_button_states();
  });

  text_align(Align::RightMid);  // Right align by default (it's numbers).

  // Apply default button states
  update_button_states();

  // 5. Auto-Layout Hook: Match buttons to the spinbox's native height
  on_event(LV_EVENT_SIZE_CHANGED, [this](lv_event_t* e) {
    // Find the rendered height of the spinbox
    lv_coord_t h = lv_obj_get_height(spinbox_obj_);

    // Fallback if LVGL hasn't calculated the spinbox yet
    if (h <= 0) h = lv_obj_get_height(lv_obj_);

    lv_coord_t target_btn_size = (custom_button_size_ > 0) ? custom_button_size_ : h;
    layout_buttons(target_btn_size);
  });
}

Spinbox& Spinbox::size(lv_coord_t width, lv_coord_t height, lv_coord_t button_size) {
  custom_button_size_ = button_size;

  // Set the wrapper container's size
  Obj<Spinbox>::size(width, height);

  // Always let the spinbox dictate its own natural font-based height, otherwise it will be
  // off-center.
  lv_obj_set_height(spinbox_obj_, LV_SIZE_CONTENT);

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

void Spinbox::update_button_states() {
  uint32_t current_step = lv_spinbox_get_step(spinbox_obj_);

  // If step is 1, we are at the right-most digit (ones place)
  if (current_step <= 1) {
    lv_obj_add_state(shift_right_btn_->get_lv_obj(), LV_STATE_DISABLED);
  } else {
    lv_obj_remove_state(shift_right_btn_->get_lv_obj(), LV_STATE_DISABLED);
  }

  // Calculate the max step using digit_count_ (e.g. 5 digits = max step of 10000)
  uint32_t max_step = 1;
  for (uint32_t i = 1; i < digit_count_; ++i) {
    max_step *= 10;
  }

  if (current_step >= max_step) {
    lv_obj_add_state(shift_left_btn_->get_lv_obj(), LV_STATE_DISABLED);
  } else {
    lv_obj_remove_state(shift_left_btn_->get_lv_obj(), LV_STATE_DISABLED);
  }
}

Spinbox::Spinbox(ObjBase* parent) : Spinbox(parent->get_lv_obj()) {
}

}  // namespace ui