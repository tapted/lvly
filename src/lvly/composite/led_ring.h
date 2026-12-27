#pragma once

#include "lvly/obj.h"

namespace lvly {

class LedRing : public Obj {
 public:
  LedRing() = default;

  static LedRing create(lv_obj_t* parent, int32_t diameter = 0) {
    LedRing ring;
    ring.emplace(parent, diameter);
    return ring;
  }
  static LedRing create(const Obj& parent, int32_t diameter = 0) {
    return create(parent.get_lv_obj(), diameter);
  }

  // If diameter <= 0, defaults to parent's (or display's) smaller dimension minus 20px inset.
  LedRing& emplace(lv_obj_t* parent, int32_t diameter = 0);
  LedRing& emplace(const Obj& parent, int32_t diameter = 0) {
    return emplace(parent.get_lv_obj(), diameter);
  }

  LedRing& set_color(Color color);
};

static_assert(sizeof(LedRing) == sizeof(lv_obj_t*));

}  // namespace lvly
