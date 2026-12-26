#include "ui/arc.h"

#if LV_USE_ARC

namespace ui {

Arc& Arc::emplace(lv_obj_t* parent) {
  value_changed_dsc_ = nullptr;
  released_dsc_ = nullptr;
  set_lv_obj(lv_arc_create(parent));
  return *this;
}

}  // namespace ui

#endif  // LV_USE_ARC
