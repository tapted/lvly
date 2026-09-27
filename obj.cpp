#include "obj.h"

namespace ui {

// static
void ObjBase::hide(std::initializer_list<ObjBase*> objects) {
  for (ObjBase* obj : objects) {
    if (obj) lv_obj_add_flag(obj->lv_obj_, LV_OBJ_FLAG_HIDDEN);
  }
}

// static
void ObjBase::show(std::initializer_list<ObjBase*> objects) {
  for (ObjBase* obj : objects) {
    if (obj) lv_obj_remove_flag(obj->lv_obj_, LV_OBJ_FLAG_HIDDEN);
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

void ObjBase::set_lv_obj(lv_obj_t* obj) {
  if (!obj) {
    lv_obj_set_user_data(lv_obj_, nullptr);
    lv_obj_ = nullptr;
  } else {
    lv_obj_ = obj;
    lv_obj_set_user_data(lv_obj_, this);
  }
}

ObjBase::~ObjBase() {
  auto lv_obj = lv_obj_;
  lv_obj_ = nullptr;
  if (lv_obj) {
    lv_obj_delete(lv_obj);
  }
}

HeapObjBase::HeapObjBase(lv_obj_t* obj) {
  set_lv_obj(obj);
  // Ensure the C++ wrapper is deleted when the LVGL object is deleted
  lv_obj_add_event_cb(lv_obj(), delete_event_cb, LV_EVENT_DELETE, this);
}

HeapObjBase::~HeapObjBase() {
  if (lv_obj()) {
    lv_obj_remove_event_cb(lv_obj(), delete_event_cb);
  }
}

void HeapObjBase::release_lvgl_ptr() {
  if (lv_obj()) {
    lv_obj_remove_event_cb(lv_obj(), delete_event_cb);
    set_lv_obj(nullptr);
  }
}

void HeapObjBase::delete_event_cb(lv_event_t* e) {
  HeapObjBase* obj_instance = static_cast<HeapObjBase*>(lv_event_get_user_data(e));
  if (obj_instance) {
    // Nullify the pointer so the destructor doesn't try to touch it
    obj_instance->set_lv_obj(nullptr);
    delete obj_instance;
  }
}

EventObjBase::~EventObjBase() {
  for (Callback* cb = event_callbacks_; cb != nullptr;) {
    Callback* next = cb->next;
    delete cb;
    cb = next;
  }
  event_callbacks_ = nullptr;  // Clear callbacks to remove any LVGL event bindings
}

EventObjBase::EventToken EventObjBase::on_event(lv_event_code_t filter, Callback::func_t callback) {
  Callback* new_cb = new Callback(this, std::move(callback), filter);
  new_cb->next = event_callbacks_;
  event_callbacks_ = new_cb;
  return event_callbacks_;
}

static Callback* remove(Callback* list, Callback* token) {
  if (list == nullptr) return nullptr;
  if (list == token) {
    Callback* next = list->next;
    delete list;
    return next;
  }
  list->next = remove(list->next, token);
  return list;
}

void EventObjBase::remove_event(EventToken token) {
  // Deleting the Callback will automatically remove the LVGL event callback
  event_callbacks_ = remove(event_callbacks_, token);
}

void EventObjBase::release_lvgl_ptr() {
  for (Callback* cb = event_callbacks_; cb != nullptr;) {
    Callback* next = cb->next;
    delete cb;
    cb = next;
  }
  event_callbacks_ = nullptr;
  HeapObjBase::release_lvgl_ptr();
}

}  // namespace ui