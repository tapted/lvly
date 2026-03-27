#include "obj.h"

#include <iostream>

namespace ui {

static void invoke_callback(lv_event_t* e) {
  Callback* instance = static_cast<Callback*>(lv_event_get_user_data(e));
  instance->invoke(e);
}

Callback::Callback(ObjBase* obj, func_t cb, lv_event_code_t filter)
    : obj_(obj), callback_(std::move(cb)) {
  event_descriptor_ = lv_obj_add_event_cb(obj->get_lv_obj(), invoke_callback, filter, this);
}
Callback::Callback(Callback&& other) noexcept
    : obj_(other.obj_),
      callback_(std::move(other.callback_)),
      event_descriptor_(other.event_descriptor_) {
  other.obj_ = nullptr;
  other.event_descriptor_ = nullptr;
}
Callback::~Callback() {
  if (!obj_ || !event_descriptor_) {
    return;
  }
  auto lv_obj = obj_->get_lv_obj();
  // If the ref from the parent is removed, it's because the parent object is
  // being deleted, so no point removing the callback.
  if (lv_obj) {
    lv_obj_remove_event_dsc(lv_obj, event_descriptor_);
  }
}
void Callback::invoke(lv_event_t* e) {
  callback_(e);
}

ObjBase::ObjBase(lv_obj_t* obj) : lv_obj_(obj) {
  // Bind this C++ instance to the LVGL object
  lv_obj_set_user_data(lv_obj_, this);
  // Ensure the C++ wrapper is deleted when the LVGL object is deleted
  lv_obj_add_event_cb(lv_obj_, delete_event_cb, LV_EVENT_DELETE, this);
}

ObjBase::~ObjBase() {
  auto lv_obj = lv_obj_;
  lv_obj_ = nullptr;
  if (lv_obj) {
    lv_obj_remove_event_cb(lv_obj, delete_event_cb);
    lv_obj_delete(lv_obj);
  }
}

void ObjBase::set_hidden(bool hidden) {
  if (hidden) {
    lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(lv_obj_, LV_OBJ_FLAG_HIDDEN);
  }
}

void ObjBase::on_event_impl(lv_event_code_t filter, Callback::func_t callback) {
  event_callbacks_.emplace_back(this, std::move(callback), filter);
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