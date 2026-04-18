#pragma once

#include <string>

#include "lvgl_wrapper.h"
#include "obj.h"

namespace ui {
class Button;

class Spinbox : public Obj<Spinbox> {
 public:
  explicit Spinbox(lv_obj_t* parent);
  explicit Spinbox(ObjBase* parent);
  ~Spinbox() override = default;

  // Route API calls to the internal spinbox_obj_
  int32_t get_value() const { return lv_spinbox_get_value(spinbox_obj_); }

  // Overridden to properly route height to the internal spinbox
  Spinbox& size(lv_coord_t width, lv_coord_t height = LV_SIZE_CONTENT, lv_coord_t button_size = 0);

  Spinbox& value(int32_t value) {
    lv_spinbox_set_value(spinbox_obj_, value);
    return *this;
  }
  Spinbox& digit_format(uint32_t digit_count, uint32_t decimal_places = 0) {
    digit_count_ = digit_count;
    lv_spinbox_set_digit_format(spinbox_obj_, digit_count, decimal_places);
    update_button_states();
    return *this;
  }
  Spinbox& step(uint32_t step) {
    lv_spinbox_set_step(spinbox_obj_, step);
    update_button_states();
    return *this;
  }
  Spinbox& range(int32_t min, int32_t max) {
    lv_spinbox_set_range(spinbox_obj_, min, max);
    return *this;
  }

  Spinbox& text_align(Align align = Align::Center, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_align(spinbox_obj_, to_lv_text_align(align), selector);
    return *this;
  }

  Spinbox& text_color(uint32_t hex, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_color(spinbox_obj_, lv_color_hex(hex), selector);
    return *this;
  }

  Spinbox& text_font(const lv_font_t* font, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_font(spinbox_obj_, font, selector);
    // Tell the container to recalculate layout in case the new font is taller
    lv_obj_send_event(lv_obj_, LV_EVENT_SIZE_CHANGED, NULL);
    return *this;
  }

 private:
  void layout_buttons(lv_coord_t height);
  void update_button_states();

  lv_obj_t* spinbox_obj_ = nullptr;  // The actual LVGL spinbox

  ui::Button* shift_left_btn_ = nullptr;
  ui::Button* decrement_btn_ = nullptr;
  ui::Button* increment_btn_ = nullptr;
  ui::Button* shift_right_btn_ = nullptr;

  uint32_t digit_count_ = 5;  // LVGL spinbox default is usually 5
  lv_coord_t custom_button_size_ = 0;
};

}  // namespace ui