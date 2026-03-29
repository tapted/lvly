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

  int32_t get_value() const { return lv_spinbox_get_value(lv_obj_); }

  Spinbox& size(lv_coord_t width, lv_coord_t height, lv_coord_t button_size = 0) {
    Obj<Spinbox>::size(width, height);
    layout_buttons(button_size > 0 ? button_size : static_cast<lv_coord_t>(height * 0.8));
    return *this;
  }

  Spinbox& value(int32_t value) {
    lv_spinbox_set_value(lv_obj_, value);
    return *this;
  }
  Spinbox& digit_format(uint32_t digit_count, uint32_t decimal_places = 0) {
    lv_spinbox_set_digit_format(lv_obj_, digit_count, decimal_places);
    return *this;
  }
  Spinbox& step(uint32_t step) {
    lv_spinbox_set_step(lv_obj_, step);
    return *this;
  }
  Spinbox& range(int32_t min, int32_t max) {
    lv_spinbox_set_range(lv_obj_, min, max);
    return *this;
  }

 private:
  void layout_buttons(lv_coord_t height);

  ui::Button* increment_btn_;
  ui::Button* decrement_btn_;
};

}  // namespace ui