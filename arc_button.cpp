#include "ui/arc_button.h"

#include <cmath>
#include <functional>
#include <ranges>
#include <string_view>

#include "esp_log.h"
#include "lvgl.h"

#include "ui/label.h"
#include "ui/object.h"

// LV_IMAGE_DECLARE(bottom_sector);
// LV_IMAGE_DECLARE(top_arc);

struct _lv_hit_test_info_t {
  const lv_point_t* point;
  bool res;
};

namespace ui {

// static
void ArcButton::hit_test_event_cb(lv_event_t* e) {
  const int32_t RADIUS_SLOP = 10; // Accept touches an extra 10px towards the screen rim.

  lv_hit_test_info_t* info = lv_event_get_hit_test_info(e);
  lv_obj_t* obj = static_cast<lv_obj_t*>(lv_event_get_target(e));
  ArcButton* btn = static_cast<ArcButton*>(lv_event_get_user_data(e));

  // 1. Find the absolute center of this specific button
  lv_area_t coords;
  lv_obj_get_coords(obj, &coords);
  lv_coord_t cx = coords.x1 + lv_obj_get_width(obj) / 2;
  lv_coord_t cy = coords.y1 + lv_obj_get_height(obj) / 2;

  // 2. Calculate distance from center (Radius)
  int32_t dx = info->point->x - cx;
  int32_t dy = info->point->y - cy;
  int32_t r = std::hypot(dx, dy);

  // 3. Strict Radius Check
  int32_t outer_r = btn->outer_radius_;
  int32_t inner_r = btn->inner_radius_;

  if (r < inner_r || r > (outer_r + RADIUS_SLOP)) {
    info->res = 0;  // Click missed the ring, ignore!
    return;
  }

  // 4. Calculate Angle (0 is 3 o'clock, clockwise)
  int32_t start_angle = btn->start_angle_;
  int32_t end_angle = btn->end_angle_;

  int32_t click_angle = (int32_t)(atan2(dy, dx) * 180.0 / M_PI);
  if (click_angle < 0) click_angle += 360;

  // 5. Strict Angle Check (Handling the 360-degree wrap-around)
  bool in_angle = false;
  if (start_angle <= end_angle) {
    in_angle = (click_angle >= start_angle && click_angle <= end_angle);
  } else {
    // Handles arcs that cross the 0-degree line (e.g., 300 to 60)
    in_angle = (click_angle >= start_angle || click_angle <= end_angle);
  }

  if (!in_angle) {
    info->res = 0;  // Click missed the sector slice, ignore!
  }
}

ArcButton::ArcButton(lv_obj_t* obj) : Obj(obj) {
  // 1. Configure the Base Object (This acts as the Bevel and the Hit-Box)
  lv_obj_remove_style_all(lv_obj_);
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_ADV_HITTEST);
  lv_obj_remove_flag(lv_obj_, LV_OBJ_FLAG_PRESS_LOCK);
  lv_obj_add_event_cb(lv_obj_, hit_test_event_cb, LV_EVENT_HIT_TEST, this);
}

void ArcButton::build_ui() {
  label_container_ = new ui::Object(lv_obj_);
  label_container_
      ->size(LV_SIZE_CONTENT, LV_SIZE_CONTENT)  // Hug the text tightly
      .pad_all(0)
      .bg_opa(0)  // Ensure the container has no background
      .border_width(0)
      .scrollable(false)
      .clickable(false)
      .flex_flow(LV_FLEX_FLOW_COLUMN)
      .flex_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
}

ArcButton& ArcButton::label(const std::string& text) {
  label_container_->delete_all_children();

  // --- THE MATH ---
  // Find the geometric center of the arc sector
  float mid_angle_deg = (start_angle_ + end_angle_) / 2.0f;
  float mid_angle_rad = mid_angle_deg * (M_PI / 180.0f);
  float mid_radius = (inner_radius_ + outer_radius_) / 2.0f;

  // LVGL mapping: 0 degrees is right (3 o'clock), 90 degrees is down (6 o'clock).
  // Standard trig handles this mapping flawlessly.
  int32_t offset_x = static_cast<int32_t>(std::cos(mid_angle_rad) * mid_radius);
  int32_t offset_y = static_cast<int32_t>(std::sin(mid_angle_rad) * mid_radius);

  label_container_->pos(ui::Align::Center, offset_x, offset_y + baseline_offset_);

  for (const auto& line : text | std::views::split('\n')) {
    ui::Label label(label_container_);
    label.text_font(label_font_).text_color(lv_color_hex(label_color_));
    label.text(std::string(line.begin(), line.end())).release();
  }
  return *this;
}

ArcButton& ArcButton::color(uint32_t hex, uint32_t bg_color_hex) {
  on_color(hex, bg_color_hex);
  return *this;
}

ArcButton& ArcButton::angles(lv_value_precise_t start, lv_value_precise_t end) {
  start_angle_ = (start % 360 + 360) % 360;
  end_angle_ = (end % 360 + 360) % 360;
  if (end_angle_ < start_angle_) end_angle_ += 360;
  on_angles(start_angle_, end_angle_);
  return *this;
}

ArcButton& ArcButton::radii(int32_t start, int32_t end) {
  inner_radius_ = start;
  outer_radius_ = end;

  // The base object matches the exact size of your PNG
  size(end * 2, end * 2);
  pos(ui::Align::Center, 0, 0);

  on_radii(start, end);
  return *this;
}

ArcButton& ArcButton::pad_row(lv_coord_t row_gap) {
  lv_obj_set_style_pad_row(label_container_->get_lv_obj(), row_gap, 0);
  return *this;
}

ArcButton& ArcButton::on_click(Callback::func_t cb) {  // 2. Handle the actual button click
  click_event_token_ = on_event(LV_EVENT_CLICKED, [this, cb](lv_event_t* e) {
    // Fire the user's game logic
    if (cb) cb(e);
    on_clicked();
  });
  return *this;
}

BevelArcButton::BevelArcButton(ObjBase* parent, ArcMask mask)
    : ArcButton(lv_arc_create(parent->get_lv_obj())), mask_(mask) {
  if (mask_ == ArcMask::NO_MASK) {
    lv_obj_set_style_arc_opa(lv_obj_, LV_OPA_COVER, LV_PART_MAIN);
  }

  // 2. Configure the Foreground Arc (This acts purely as a visual overlay or mask).
  fg_arc_ = lv_arc_create(lv_obj_);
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
      // lv_obj_set_style_bg_image_src(lv_obj_, &bottom_sector, LV_PART_MAIN);
      angles(20, 160).radii(50, 175);
      break;
    case ArcMask::TOP_ARC:
      // lv_obj_set_style_bg_image_src(lv_obj_, &top_arc, LV_PART_MAIN);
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
    lv_obj_set_style_bg_image_recolor(lv_obj_, lv_color_hex(hex), LV_PART_MAIN);
    lv_obj_set_style_bg_image_recolor_opa(lv_obj_, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_color(fg_arc_, lv_color_hex(bg_color_hex), LV_PART_INDICATOR);
    return;
  }

  lv_color_t target_color = lv_color_hex(hex);

  // Use LVGL's native color mixer to combine 120 parts Target Color with 135 parts Black.
  // This creates a perfectly matched, darkened 3D shade!
  lv_color_t dark_bevel = lv_color_mix(target_color, lv_color_hex(0x000000), 120);

  // Apply bevel color to the base track
  lv_obj_set_style_arc_color(lv_obj_, dark_bevel, LV_PART_MAIN);

  // Apply bright color + gradient to the foreground indicator
  lv_obj_set_style_arc_color(fg_arc_, target_color, LV_PART_INDICATOR);
}

void BevelArcButton::on_angles(lv_value_precise_t start, lv_value_precise_t end) {
  // --- THE TRICK ---
  // We extend the background (bevel) by 2 degrees so it "wraps" around
  // the ends of the foreground arc.
  lv_arc_set_bg_angles(lv_obj_, start - 1, end + 1);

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
  lv_obj_set_style_arc_width(lv_obj_, (end - bevel_px - start) + (bevel_px * 2), LV_PART_MAIN);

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

}  // namespace ui