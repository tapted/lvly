#include "lvly/obj.h"

namespace lvly {

// static
void Obj::hide(std::initializer_list<Obj*> objects) {
  for (Obj* obj : objects) {
    if (obj && obj->lv_obj_) lv_obj_set_hidden(obj->lv_obj_, true);
  }
}

// static
void Obj::show(std::initializer_list<Obj*> objects) {
  for (Obj* obj : objects) {
    if (obj && obj->lv_obj_) lv_obj_set_hidden(obj->lv_obj_, false);
  }
}

lv_text_align_t Obj::to_lv_text_align(Align align) {
  switch (align) {
    case Align::TopLeft:
    case Align::LeftMid:
    case Align::BottomLeft:
      return LV_TEXT_ALIGN_LEFT;
    case Align::TopMid:
    case Align::Center:
    case Align::BottomMid:
      return LV_TEXT_ALIGN_CENTER;
    case Align::TopRight:
    case Align::RightMid:
    case Align::BottomRight:
      return LV_TEXT_ALIGN_RIGHT;
    default:
      return LV_TEXT_ALIGN_AUTO;
  }
}

}  // namespace lvly
