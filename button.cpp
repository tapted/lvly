#include "button.h"

namespace ui {

Button::Button(lv_obj_t* parent) : Obj(lv_button_create(parent)) {
  lv_label_ = lv_label_create(lv_obj_);
  lv_obj_add_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);
}
Button::Button(ObjBase* parent) : Button(parent->get_lv_obj()) {
}

Button::~Button() {
}

}  // namespace ui