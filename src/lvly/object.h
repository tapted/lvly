#pragma once

#include "lvly/obj.h"

namespace lvly {

class Object : public Obj {
 public:
  Object() = default;

  static Object create(lv_obj_t* parent = nullptr) {
    Object obj;
    obj.emplace(parent);
    return obj;
  }
  static Object create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Object& emplace(lv_obj_t* parent = nullptr);
  Object& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Object& adopt(lv_obj_t* existing_obj) {
    set_lv_obj(existing_obj);
    return *this;
  }

  static Object wrap(lv_obj_t* existing_obj) {
    Object obj;
    obj.set_lv_obj(existing_obj);
    return obj;
  }
};

static_assert(sizeof(Object) == sizeof(lv_obj_t*));

}  // namespace lvly
