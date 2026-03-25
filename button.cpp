#include "button.h"

namespace ui {

Button::Button(lv_obj_t* parent) : Obj(lv_button_create(parent)) {
}

Button::~Button() {
  if (lv_obj_ && on_click_cb_) {
    lv_obj_remove_event_cb(lv_obj_, lvgl_event_cb);
  }
}

void Button::lvgl_event_cb(lv_event_t* e) {
  Button* btn_instance = static_cast<Button*>(lv_event_get_user_data(e));
  if (btn_instance && btn_instance->on_click_cb_) {
    btn_instance->on_click_cb_(e);
  }
}

}  // namespace ui