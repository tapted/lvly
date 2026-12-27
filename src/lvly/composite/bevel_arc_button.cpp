#include "lvly/composite/bevel_arc_button.h"

#if LV_USE_ARC && LV_USE_LABEL

namespace lvly {

BevelArcButton& BevelArcButton::emplace(lv_obj_t* parent, ArcMask mask) {
  mask_ = mask;
  init_arc(lv_arc_create(parent));
  if (mask_ == ArcMask::NO_MASK) {
    lv_obj_set_style_arc_opa(lv_obj(), LV_OPA_COVER, LV_PART_MAIN);
  }

  fg_arc_ = lv_arc_create(lv_obj());
  lv_obj_remove_style_all(fg_arc_);
  lv_obj_align(fg_arc_, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_clickable(fg_arc_, false);

  if (mask_ == ArcMask::NO_MASK) {
    lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_80, LV_PART_INDICATOR);
  } else {
    lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_COVER, LV_PART_INDICATOR);
  }

  build_ui();

  on_event(LV_EVENT_CLICKED, [this] { on_clicked(); });

  switch (mask_) {
    case ArcMask::BOTTOM_SECTOR:
      angles(20, 160).radii(50, 175);
      break;
    case ArcMask::TOP_ARC:
      angles(200, 340).radii(110, 170);
      break;
    default:
      break;
  }
  return *this;
}

void BevelArcButton::on_color(uint32_t hex, uint32_t bg_color_hex) {
  if (mask_ != ArcMask::NO_MASK) {
    lv_obj_set_style_bg_image_recolor(lv_obj(), lv_color_hex(hex), LV_PART_MAIN);
    lv_obj_set_style_bg_image_recolor_opa(lv_obj(), LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_color(fg_arc_, lv_color_hex(bg_color_hex), LV_PART_INDICATOR);
    return;
  }

  lv_color_t target_color = lv_color_hex(hex);
  lv_color_t dark_bevel = lv_color_mix(target_color, lv_color_hex(0x000000), 120);

  lv_obj_set_style_arc_color(lv_obj(), dark_bevel, LV_PART_MAIN);
  lv_obj_set_style_arc_color(fg_arc_, target_color, LV_PART_INDICATOR);
}

void BevelArcButton::on_angles(lv_value_precise_t start, lv_value_precise_t end) {
  lv_arc_set_bg_angles(lv_obj(), start - 1, end + 1);
  lv_arc_set_bg_angles(fg_arc_, start, end);
  lv_arc_set_angles(fg_arc_, start, end);
  lv_arc_set_range(fg_arc_, 0, 100);
  lv_arc_set_value(fg_arc_, mask_ == ArcMask::NO_MASK ? 100 : 0);
}

void BevelArcButton::on_radii(int32_t start, int32_t end) {
  if (mask_ != ArcMask::NO_MASK) {
    lv_obj_set_size(fg_arc_, end * 2, end * 2);
    lv_obj_set_style_arc_width(fg_arc_, (end - start) + 4, LV_PART_INDICATOR);
    return;
  }

  constexpr int32_t bevel_px = 4;

  lv_obj_set_size(fg_arc_, end * 2, end * 2);
  lv_obj_align(fg_arc_, LV_ALIGN_CENTER, 0, 0);

  lv_obj_set_style_arc_width(lv_obj(), (end - bevel_px - start) + (bevel_px * 2), LV_PART_MAIN);
  lv_obj_set_style_pad_all(fg_arc_, bevel_px, LV_PART_MAIN);
  lv_obj_set_style_arc_width(fg_arc_, end - bevel_px - start, LV_PART_INDICATOR);
}

void BevelArcButton::on_clicked() {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, fg_arc_);
  if (mask_ == ArcMask::NO_MASK) {
    lv_anim_set_values(&a, 100, 0);
  } else {
    lv_anim_set_values(&a, 0, 100);
  }

  lv_anim_set_duration(&a, 400);
  lv_anim_set_exec_cb(
      &a, [](void* var, int32_t v) { lv_arc_set_value(static_cast<lv_obj_t*>(var), v); });
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}

}  // namespace lvly

#endif  // LV_USE_ARC && LV_USE_LABEL
