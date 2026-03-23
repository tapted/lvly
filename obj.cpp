#include "obj.h"

namespace ui {

Obj::Obj(lv_obj_t* obj) : lv_obj_(obj) {
  // Bind this C++ instance to the LVGL object
  lv_obj_set_user_data(lv_obj_, this);
  // Ensure the C++ wrapper is deleted when the LVGL object is deleted
  lv_obj_add_event_cb(lv_obj_, delete_event_cb, LV_EVENT_DELETE, this);
}

Obj::~Obj() {
  if (lv_obj_) {
    lv_obj_remove_event_cb(lv_obj_, delete_event_cb);
  }
}

void Obj::apply_base_config(const Config& config) {
  if (config.size.has_value()) {
    const auto& [width, height] = config.size.value();
    lv_obj_set_size(lv_obj_, width, height);
  }

  const auto& [align, x_offset, y_offset] = config.pos;
  if (align != Align::Default) {
    lv_obj_align(lv_obj_, to_lv_align(align), x_offset, y_offset);
  }

  if (config.hidden) {
    set_hidden(true);
  }
}

void Obj::set_hidden(bool hidden) {
  if (hidden) {
    lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(lv_obj_, LV_OBJ_FLAG_HIDDEN);
  }
}

lv_obj_t* Obj::get_lv_obj() const { return lv_obj_; }

lv_align_t Obj::to_lv_align(Align align) {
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

void Obj::delete_event_cb(lv_event_t* e) {
  Obj* obj_instance = static_cast<Obj*>(lv_event_get_user_data(e));
  if (obj_instance) {
    // Nullify the pointer so the destructor doesn't try to touch it
    obj_instance->lv_obj_ = nullptr;
    delete obj_instance;
  }
}

}  // namespace ui