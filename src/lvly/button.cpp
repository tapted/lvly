#include "lvly/button.h"

#if LV_USE_BUTTON && LV_USE_LABEL

namespace lvly {

Button& Button::emplace(lv_obj_t* parent) {
  lv_label_ = nullptr;
  click_dsc_ = nullptr;
  set_lv_obj(lv_button_create(parent));
  press_lock(false);
  return *this;
}

}  // namespace lvly

#endif  // LV_USE_BUTTON && LV_USE_LABEL
