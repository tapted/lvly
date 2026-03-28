#include "ui/object.h"

namespace ui {

Object::Object(lv_obj_t* parent) : Obj(lv_obj_create(parent)) {
}
Object::Object::Object(Object* parent) : Object(parent->get_lv_obj()) {
}
Object::~Object() = default;

}  // namespace ui