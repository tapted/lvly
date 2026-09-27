#include "confirm_modal.h"

#include <utility>

namespace ui {

ConfirmModal::ConfirmModal(const ConfirmModalConfig& config)
    : Obj(lv_obj_create(config.parent ? config.parent : lv_layer_top())) {
  size(LV_PCT(100), LV_PCT(100));
  bg_color(0x000000);
  lv_obj_set_style_bg_opa(lv_obj(), config.overlay_opacity, 0);
  lv_obj_set_style_border_width(lv_obj(), 0, 0);
  hidden(true);

  message_label_ = new Label(this);
  message_label_->text_str(config.message).text_color(0xFFFFFF).pos(Align::Center, 0, -40);
  lv_obj_set_style_text_align(message_label_->get_lv_obj(), LV_TEXT_ALIGN_CENTER, 0);

  confirm_btn_ = new Button(this);
  confirm_btn_->label_str(config.confirm_text)
      .on_click([this](lv_event_t* e) {
        on_confirm_cb_(e);
        hide();
      })
      .size(90, 50)
      .pos(Align::Center, -55, 30);

  cancel_btn_ = new Button(this);
  cancel_btn_->label_str(config.cancel_text)
      .on_click([this](lv_event_t* e) {
        on_cancel_cb_(e);
        hide();
      })
      .size(90, 50)
      .pos(Align::Center, 55, 30);
}

ConfirmModal& ConfirmModal::message(const std::string& value) {
  message_label_->text_str(value);
  return *this;
}

ConfirmModal& ConfirmModal::on_confirm(Callback::func_t cb) {
  on_confirm_cb_ = std::move(cb);
  return *this;
}

ConfirmModal& ConfirmModal::on_cancel(Callback::func_t cb) {
  on_cancel_cb_ = std::move(cb);
  return *this;
}

ConfirmModal& ConfirmModal::show() {
  return hidden(false);
}

ConfirmModal& ConfirmModal::hide() {
  return hidden(true);
}

}  // namespace ui
