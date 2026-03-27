#include "button.h"

namespace ui {

Button::Button(lv_obj_t* parent) : Obj(lv_button_create(parent)) {
}

Button::~Button() {
}

}  // namespace ui