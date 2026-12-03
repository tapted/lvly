#include "ui/button.h"

namespace ui {

Button& Button::emplace(lv_obj_t* parent) {
  lv_label_ = nullptr;
  click_dsc_ = nullptr;
  set_lv_obj(lv_button_create(parent));
  lv_obj_remove_flag(lv_obj(), LV_OBJ_FLAG_PRESS_LOCK);
  return *this;
}

}  // namespace ui
