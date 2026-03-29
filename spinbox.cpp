#include "ui/spinbox.h"

#include "ui/button.h"

namespace ui {

Spinbox::Spinbox(lv_obj_t* parent) : Obj(lv_spinbox_create(parent)) {
  increment_btn_ = new Button(parent);
  increment_btn_->on_click([this] { lv_spinbox_increment(lv_obj_); });
  decrement_btn_ = new Button(parent);
  decrement_btn_->on_click([this] { lv_spinbox_decrement(lv_obj_); });
  lv_obj_set_style_bg_image_src(increment_btn_->get_lv_obj(), LV_SYMBOL_PLUS, 0);
  lv_obj_set_style_bg_image_src(decrement_btn_->get_lv_obj(), LV_SYMBOL_MINUS, 0);
  layout_buttons(lv_obj_get_height(lv_obj_));
}

void Spinbox::layout_buttons(lv_coord_t height) {
  increment_btn_->size(height, height);
  decrement_btn_->size(height, height);
  lv_obj_align_to(increment_btn_->get_lv_obj(), lv_obj_, LV_ALIGN_OUT_RIGHT_MID, 5, 0);
  lv_obj_align_to(decrement_btn_->get_lv_obj(), lv_obj_, LV_ALIGN_OUT_LEFT_MID, -5, 0);
}

Spinbox::Spinbox(ObjBase* parent) : Spinbox(parent->get_lv_obj()) {
}

}  // namespace ui