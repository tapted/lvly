#include "obj.h"

namespace ui {

ObjBase::ObjBase(lv_obj_t* obj) : lv_obj_(obj) {
  // Bind this C++ instance to the LVGL object
  lv_obj_set_user_data(lv_obj_, this);
  // Ensure the C++ wrapper is deleted when the LVGL object is deleted
  lv_obj_add_event_cb(lv_obj_, delete_event_cb, LV_EVENT_DELETE, this);
}

ObjBase::~ObjBase() {
  if (lv_obj_) {
    lv_obj_remove_event_cb(lv_obj_, delete_event_cb);
  }
}

void ObjBase::set_hidden(bool hidden) {
  if (hidden) {
    lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(lv_obj_, LV_OBJ_FLAG_HIDDEN);
  }
}

lv_obj_t* ObjBase::get_lv_obj() const {
  return lv_obj_;
}

lv_align_t ObjBase::to_lv_align(Align align) {
  switch (align) {
    case Align::TopMid:
      return LV_ALIGN_TOP_MID;
    case Align::Center:
      return LV_ALIGN_CENTER;
    case Align::LeftMid:
      return LV_ALIGN_LEFT_MID;
    case Align::BottomMid:
      return LV_ALIGN_BOTTOM_MID;
    default:
      return LV_ALIGN_CENTER;
  }
}

void ObjBase::delete_event_cb(lv_event_t* e) {
  ObjBase* obj_instance = static_cast<ObjBase*>(lv_event_get_user_data(e));
  if (obj_instance) {
    // Nullify the pointer so the destructor doesn't try to touch it
    obj_instance->lv_obj_ = nullptr;
    delete obj_instance;
  }
}

}  // namespace ui