#include "label.h"

namespace ui {

Label::Label(lv_obj_t* parent) : Obj(lv_label_create(parent)) {
}

}  // namespace ui