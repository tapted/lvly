#pragma once

#include <lvgl.h>

#include "lvly/obj.h"

#if LV_USE_BAR

namespace lvly {

class Bar : public Obj {
 public:
  Bar() = default;

  static Bar create(lv_obj_t* parent) {
    Bar b;
    b.emplace(parent);
    return b;
  }
  static Bar create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Bar& emplace(lv_obj_t* parent) {
    set_lv_obj(lv_bar_create(parent));
    return *this;
  }
  Bar& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Bar& range(int32_t min, int32_t max) {
    lv_bar_set_range(lv_obj(), min, max);
    return *this;
  }

  Bar& value(int32_t val, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_bar_set_value(lv_obj(), val, anim);
    return *this;
  }

  Bar& start_value(int32_t val, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_bar_set_start_value(lv_obj(), val, anim);
    return *this;
  }

  Bar& mode(lv_bar_mode_t m) {
    lv_bar_set_mode(lv_obj(), m);
    return *this;
  }

  Bar& orientation(lv_bar_orientation_t orient) {
    lv_bar_set_orientation(lv_obj(), orient);
    return *this;
  }

  int32_t get_value() const { return lv_bar_get_value(lv_obj()); }
  int32_t get_start_value() const { return lv_bar_get_start_value(lv_obj()); }
  int32_t min_value() const { return lv_bar_get_min_value(lv_obj()); }
  int32_t max_value() const { return lv_bar_get_max_value(lv_obj()); }
};

static_assert(sizeof(Bar) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_BAR
