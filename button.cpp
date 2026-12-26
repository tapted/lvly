#include "ui/button.h"

#if LV_USE_BUTTON && LV_USE_LABEL

namespace ui {

Button& Button::emplace(lv_obj_t* parent) {
  lv_label_ = nullptr;
  click_dsc_ = nullptr;
  set_lv_obj(lv_button_create(parent));
  press_lock(false);
  return *this;
}

}  // namespace ui

#endif  // LV_USE_BUTTON && LV_USE_LABEL
