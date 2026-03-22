#include "ui/button.h"

namespace ui {

Button::Button(const Config& config) : on_click_cb(config.on_click) {
  lv_button = lv_button_create(config.parent);
  lv_obj_set_user_data(lv_button, this);

  if (config.size.has_value()) {
    const auto& [width, height] = config.size.value();
    lv_obj_set_size(lv_button, width, height);
  }

  const auto& [align, x_offset, y_offset] = config.pos;
  if (align != Align::Default) {
    lv_obj_align(lv_button, to_lv_align(align), x_offset, y_offset);
  }

  if (on_click_cb) {
    lv_obj_add_event_cb(lv_button, lvgl_event_cb, LV_EVENT_CLICKED, this);
  }

  lv_obj_add_event_cb(lv_button, delete_event_cb, LV_EVENT_DELETE, this);

  if (!config.text.empty()) {
    lv_label = lv_label_create(lv_button);
    lv_label_set_text(lv_label, config.text.c_str());
    lv_obj_center(lv_label);
  }

  if (config.hidden) {
    set_hidden(true);
  }
}

Button::~Button() {
  if (lv_button && on_click_cb) {
    lv_obj_remove_event_cb(lv_button, lvgl_event_cb);
  }
  if (lv_button) {
    lv_obj_remove_event_cb(lv_button, delete_event_cb);
  }
}

void Button::set_hidden(bool hidden) {
  if (hidden) {
    lv_obj_add_flag(lv_button, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(lv_button, LV_OBJ_FLAG_HIDDEN);
  }
}

lv_obj_t* Button::get_lv_obj() { return lv_button; }

void Button::lvgl_event_cb(lv_event_t* e) {
  Button* btn_instance = static_cast<Button*>(lv_event_get_user_data(e));
  if (btn_instance && btn_instance->on_click_cb) {
    btn_instance->on_click_cb(e);
  }
}

void Button::delete_event_cb(lv_event_t* e) {
  Button* btn_instance = static_cast<Button*>(lv_event_get_user_data(e));
  if (btn_instance) {
    delete btn_instance;
  }
}

lv_align_t Button::to_lv_align(Align align) {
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
      // Should not happen if checked properly before call
      return LV_ALIGN_CENTER;
  }
}

}  // namespace ui
