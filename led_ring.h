#pragma once

#include "ui/obj.h"

namespace ui {

class LedRing : public Obj<LedRing> {
 public:
  LedRing() = default;

  static LedRing create(lv_obj_t* parent) {
    LedRing ring;
    ring.emplace(parent);
    return ring;
  }
  static LedRing create(const ObjBase& parent) { return create(parent.get_lv_obj()); }

  LedRing& emplace(lv_obj_t* parent);
  LedRing& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  LedRing& set_color(uint32_t hex);
};

static_assert(sizeof(LedRing) == sizeof(lv_obj_t*));

}  // namespace ui
