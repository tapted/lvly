#include "ui/object.h"

namespace ui {

Object& Object::emplace(lv_obj_t* parent) {
  set_lv_obj(lv_obj_create(parent));
  return *this;
}

}  // namespace ui
