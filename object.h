#pragma once

#include "obj.h"

namespace ui {

class Object : public Obj<Object> {
 public:
  Object(lv_obj_t* parent = nullptr);
  Object(Object* parent);
  static Object* adopt(lv_obj_t* existing_obj);
  ~Object();

 private:
  struct AdoptTag {};
  Object(lv_obj_t* existing_obj, AdoptTag);
};

}  // namespace ui