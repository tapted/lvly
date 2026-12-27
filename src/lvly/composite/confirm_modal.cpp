#include "lvly/composite/confirm_modal.h"

#if LV_USE_BUTTON && LV_USE_LABEL

namespace lvly {

ConfirmModal& ConfirmModal::emplace(const ConfirmModalConfig& config) {
  set_lv_obj(lv_obj_create(config.parent ? config.parent : lv_layer_top()));

  fill_parent()
      .bg_color(0x000000)
      .bg_opa(config.overlay_opacity)
      .border({.width = 0})
      .hidden(true);

  message_label_.emplace(lv_obj())
      .text_str(config.message ? config.message : "")
      .text_color(0xFFFFFF)
      .text_align(Align::Center)
      .pos(Align::Center, 0, -40);

  confirm_btn_.emplace(lv_obj())
      .label_str(config.confirm_text ? config.confirm_text : "Yes")
      .on_click([this] { hide(); })
      .size(90, 50)
      .pos(Align::Center, -55, 30);

  cancel_btn_.emplace(lv_obj())
      .label_str(config.cancel_text ? config.cancel_text : "No")
      .on_click([this] { hide(); })
      .size(90, 50)
      .pos(Align::Center, 55, 30);

  return *this;
}

ConfirmModal& ConfirmModal::message(const char* value) {
  message_label_.text_str(value ? value : "");
  return *this;
}

ConfirmModal& ConfirmModal::show() {
  return hidden(false);
}

ConfirmModal& ConfirmModal::hide() {
  return hidden(true);
}

}  // namespace lvly

#endif  // LV_USE_BUTTON && LV_USE_LABEL
