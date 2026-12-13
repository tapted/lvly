#include "ui/button.h"

namespace ui {

Button& Button::emplace(lv_obj_t* parent) {
  lv_label_ = nullptr;
  click_dsc_ = nullptr;
  set_lv_obj(lv_button_create(parent));
  press_lock(false);
  return *this;
}

}  // namespace ui
