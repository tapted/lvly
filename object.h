#pragma once

#include "obj.h"

namespace ui {

class Object : public Obj<Object> {
 public:
  Object(lv_obj_t* parent = nullptr);
  Object(Object* parent);
  ~Object();
};

}  // namespace ui