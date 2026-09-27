#include "ui/bevel_arc_button.h"

// LV_IMAGE_DECLARE(bottom_sector);
// LV_IMAGE_DECLARE(top_arc);

namespace ui {

BevelArcButton::BevelArcButton(ObjBase* parent, ArcMask mask)
    : ArcButton(lv_arc_create(parent->get_lv_obj())), mask_(mask) {
  if (mask_ == ArcMask::NO_MASK) {
    lv_obj_set_style_arc_opa(lv_obj(), LV_OPA_COVER, LV_PART_MAIN);
  }

  // 2. Configure the Foreground Arc (This acts purely as a visual overlay or mask).
  fg_arc_ = lv_arc_create(lv_obj());
  lv_obj_remove_style_all(fg_arc_);
  lv_obj_align(fg_arc_, LV_ALIGN_CENTER, 0, 0);
  lv_obj_remove_flag(fg_arc_, LV_OBJ_FLAG_CLICKABLE);  // Pass touches to the base

  if (mask_ == ArcMask::NO_MASK) {
    // Make the background track invisible, keep the indicator solid
    lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_80, LV_PART_INDICATOR);
  } else {
    lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_COVER, LV_PART_INDICATOR);
  }

  build_ui();

  switch (mask_) {
      // Apply the grayscale mask as a background image
    case ArcMask::BOTTOM_SECTOR:
      // lv_obj_set_style_bg_image_src(lv_obj(), &bottom_sector, LV_PART_MAIN);
      angles(20, 160).radii(50, 175);
      break;
    case ArcMask::TOP_ARC:
      // lv_obj_set_style_bg_image_src(lv_obj(), &top_arc, LV_PART_MAIN);
      angles(200, 340).radii(110, 170);
      break;
    default:
      break;
  }
}

void BevelArcButton::on_color(uint32_t hex, uint32_t bg_color_hex) {
  if (mask_ != ArcMask::NO_MASK) {
    // Tint the grayscale image background!
    // No complex arc styling required.
    lv_obj_set_style_bg_image_recolor(lv_obj(), lv_color_hex(hex), LV_PART_MAIN);
    lv_obj_set_style_bg_image_recolor_opa(lv_obj(), LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_color(fg_arc_, lv_color_hex(bg_color_hex), LV_PART_INDICATOR);
    return;
  }

  lv_color_t target_color = lv_color_hex(hex);

  // Use LVGL's native color mixer to combine 120 parts Target Color with 135 parts Black.
  // This creates a perfectly matched, darkened 3D shade!
  lv_color_t dark_bevel = lv_color_mix(target_color, lv_color_hex(0x000000), 120);

  // Apply bevel color to the base track
  lv_obj_set_style_arc_color(lv_obj(), dark_bevel, LV_PART_MAIN);

  // Apply bright color + gradient to the foreground indicator
  lv_obj_set_style_arc_color(fg_arc_, target_color, LV_PART_INDICATOR);
}

void BevelArcButton::on_angles(lv_value_precise_t start, lv_value_precise_t end) {
  // --- THE TRICK ---
  // We extend the background (bevel) by 2 degrees so it "wraps" around
  // the ends of the foreground arc.
  lv_arc_set_bg_angles(lv_obj(), start - 1, end + 1);

  // The foreground stays exactly where the labels and logic expect it
  lv_arc_set_bg_angles(fg_arc_, start, end);
  lv_arc_set_angles(fg_arc_, start, end);

  // Setup the 0-100% scale for our smooth animation
  lv_arc_set_range(fg_arc_, 0, 100);
  if (mask_ == ArcMask::NO_MASK) {
    // Start with a full arc for the unmasked style
    lv_arc_set_value(fg_arc_, 100);
  } else {
    // Start with an empty arc for the masked style (acts as an eraser)
    lv_arc_set_value(fg_arc_, 0);
  }
}

void BevelArcButton::on_radii(int32_t start, int32_t end) {
  if (mask_ != ArcMask::NO_MASK) {
    // The Eraser arc must be slightly thicker than the image's visible ring
    // so it completely covers it without leaving aliased edge artifacts.
    lv_obj_set_size(fg_arc_, end * 2, end * 2);
    lv_obj_set_style_arc_width(fg_arc_, (end - start) + 4, LV_PART_INDICATOR);

    return;
  }

  int32_t bevel_px = 4;  // Upped to 4px for a more "tactile" look

  // 1. Unified Sizing
  lv_obj_set_size(fg_arc_, end * 2, end * 2);
  lv_obj_align(fg_arc_, LV_ALIGN_CENTER, 0, 0);

  // 2. Base Bevel (The "Well")
  // We draw the background track slightly thicker than the foreground
  lv_obj_set_style_arc_width(lv_obj(), (end - bevel_px - start) + (bevel_px * 2), LV_PART_MAIN);

  // 3. Foreground Arc (The "Button")
  // Push the foreground inward by the bevel amount
  lv_obj_set_style_pad_all(fg_arc_, bevel_px, LV_PART_MAIN);
  lv_obj_set_style_arc_width(fg_arc_, end - bevel_px - start, LV_PART_INDICATOR);
}

void BevelArcButton::on_clicked() {
  // Smoothly animate the FOREGROUND arc draining into the empty bevel well
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, fg_arc_);  // Target the child arc
  if (mask_ == ArcMask::NO_MASK) {
    // For the unmasked style, we animate the indicator value to create a "draining" effect.
    lv_anim_set_values(&a, 100, 0);
  } else {
    // 0 = Eraser hidden (button full), 100 = Eraser full (button hidden)
    lv_anim_set_values(&a, 0, 100);
  }

  lv_anim_set_duration(&a, 400);
  lv_anim_set_exec_cb(
      &a, [](void* var, int32_t v) { lv_arc_set_value(static_cast<lv_obj_t*>(var), v); });
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}

}