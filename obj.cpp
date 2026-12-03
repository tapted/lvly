#include "ui/obj.h"

namespace ui {

// static
void ObjBase::hide(std::initializer_list<ObjBase*> objects) {
  for (ObjBase* obj : objects) {
    if (obj && obj->lv_obj_) lv_obj_add_flag(obj->lv_obj_, LV_OBJ_FLAG_HIDDEN);
  }
}

// static
void ObjBase::show(std::initializer_list<ObjBase*> objects) {
  for (ObjBase* obj : objects) {
    if (obj && obj->lv_obj_) lv_obj_remove_flag(obj->lv_obj_, LV_OBJ_FLAG_HIDDEN);
  }
}

lv_text_align_t ObjBase::to_lv_text_align(Align align) {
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

}  // namespace ui
