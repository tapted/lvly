#pragma once

#include "ui/obj.h"

namespace ui {

class Object;

class LedRing : public Obj<LedRing> {
 public:
  LedRing(lv_obj_t* parent);
  LedRing(Object* parent);

  void set_color(uint32_t hex);
};

}  // namespace ui