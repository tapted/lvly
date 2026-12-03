#include "ui/roller.h"

namespace ui {

Roller& Roller::emplace(lv_obj_t* parent) {
  set_lv_obj(lv_roller_create(parent));
  return *this;
}

}  // namespace ui
