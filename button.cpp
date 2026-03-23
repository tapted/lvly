#include "button.h"

namespace ui {

Button::Button(const Config& config)
    : Obj(lv_button_create(config.obj.parent)), on_click_cb_(config.on_click) {
  // Let the base class handle size, position, and hidden state
  apply_base_config(config.obj);

  if (on_click_cb_) {
    lv_obj_add_event_cb(lv_obj_, lvgl_event_cb, LV_EVENT_CLICKED, this);
  }

  if (!config.text.empty()) {
    lv_label_ = lv_label_create(lv_obj_);
    lv_label_set_text(lv_label_, config.text.c_str());
    lv_obj_center(lv_label_);
  }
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