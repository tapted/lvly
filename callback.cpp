#include "ui/callback.h"

#include "ui/obj.h"

namespace ui {

static void invoke_callback(lv_event_t* e) {
  Callback* instance = static_cast<Callback*>(lv_event_get_user_data(e));
  instance->invoke(e);
}

Callback::Callback(ObjBase* obj, func_t cb, lv_event_code_t filter)
    : obj_(obj), callback_(std::move(cb)) {
  event_descriptor_ = lv_obj_add_event_cb(obj->get_lv_obj(), invoke_callback, filter, this);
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

}  // namespace ui