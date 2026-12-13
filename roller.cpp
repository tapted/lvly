#include "ui/roller.h"

namespace ui {

Roller& Roller::emplace(lv_obj_t* parent) {
  value_changed_dsc_ = nullptr;
  set_lv_obj(lv_roller_create(parent));
  return *this;
}

}  // namespace ui
