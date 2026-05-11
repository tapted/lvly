#include "ui/object.h"

namespace ui {

Object::Object(lv_obj_t* parent) : Obj(lv_obj_create(parent)) {
}
Object::Object::Object(ObjBase* parent) : Object(parent->get_lv_obj()) {
}

Object::Object(lv_obj_t* existing_obj, AdoptTag) : Obj(existing_obj) {
}

Object* Object::adopt(lv_obj_t* existing_obj) {
  return new Object(existing_obj, AdoptTag{});
}

Object::~Object() = default;

}  // namespace ui