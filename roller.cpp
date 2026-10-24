#include "ui/roller.h"

namespace ui {

Roller::Roller(lv_obj_t* parent) : Obj(lv_roller_create(parent)) {
}

Roller::Roller(ObjBase* parent) : Roller(parent->get_lv_obj()) {
}

}  // namespace ui