#pragma once

#include "ui/obj.h"
#include "ui/object.h"

namespace ui {

class LedRing : public Obj<LedRing, ObjBase> {
 public:
  void emplace(lv_obj_t* parent);
  void emplace(Object* parent) { return emplace(parent->get_lv_obj()); }

  void set_color(uint32_t hex);
};

}  // namespace ui