#include "ui/arc_button.h"

#include <cmath>
#include <functional>
#include <ranges>
#include <string_view>

#include "esp_log.h"

#include "ui/label.h"
#include "ui/object.h"

namespace ui {

ArcButton::ArcButton(ObjBase* parent) : Obj(lv_arc_create(parent->get_lv_obj())) {
  // 1. Configure the Base Object (This acts as the Bevel and the Hit-Box)
  lv_obj_remove_style_all(lv_obj_);
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_ADV_HITTEST);
  lv_obj_set_style_arc_opa(lv_obj_, LV_OPA_COVER, LV_PART_MAIN);

  // 2. Configure the Foreground Arc (This acts purely as a visual overlay)
  fg_arc_ = lv_arc_create(lv_obj_);
  lv_obj_remove_style_all(fg_arc_);
  lv_obj_align(fg_arc_, LV_ALIGN_CENTER, 0, 0);

  // Strip hit-testing from the foreground so touches pass directly to the parent base!
  lv_obj_remove_flag(fg_arc_, LV_OBJ_FLAG_CLICKABLE);

  // Make the background track invisible, keep the indicator solid
  lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(fg_arc_, LV_OPA_80, LV_PART_INDICATOR);

  label_container_ = new ui::Object(lv_obj_);
  label_container_->size(LV_SIZE_CONTENT, LV_SIZE_CONTENT)      // Hug the text tightly
      .pad_all(0)
      .bg_opa(0)  // Ensure the container has no background
      .border_width(0)
      .scrollable(false)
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

  label_container_->pos(ui::Align::Center, offset_x, offset_y);

  for (const auto& line : text | std::views::split('\n')) {
    ui::Label label(label_container_);
    label.text(std::string(line.begin(), line.end())).text_color(0xFFFFFF).release();
  }
  return *this;
}

ArcButton& ArcButton::color(uint32_t hex) {
  lv_color_t target_color = lv_color_hex(hex);

  // Use LVGL's native color mixer to combine 120 parts Target Color with 135 parts Black.
  // This creates a perfectly matched, darkened 3D shade!
  lv_color_t dark_bevel = lv_color_mix(target_color, lv_color_hex(0x000000), 120);

  // Apply bevel color to the base track
  lv_obj_set_style_arc_color(lv_obj_, dark_bevel, LV_PART_MAIN);

  // Apply bright color to the foreground indicator
  lv_obj_set_style_arc_color(fg_arc_, target_color, LV_PART_INDICATOR);

  return *this;
}

ArcButton& ArcButton::angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) {
  start_angle_ = start_angle;
  end_angle_ = end_angle;

  // Base Object (Bevel): Extend by 1 degree on both ends to show the radial caps!
  lv_arc_set_bg_angles(lv_obj_, start_angle - 1, end_angle + 1);

  // Foreground Object: Exact angles
  lv_arc_set_bg_angles(fg_arc_, start_angle, end_angle);
  lv_arc_set_angles(fg_arc_, start_angle, end_angle);

  // Setup the 0-100% scale for our smooth animation
  lv_arc_set_range(fg_arc_, 0, 100);
  lv_arc_set_value(fg_arc_, 100);

  return *this;
}

ArcButton& ArcButton::radii(int32_t start, int32_t end) {
  inner_radius_ = start;
  outer_radius_ = end;

  constexpr int32_t bevel_px = 2;

  // 1. Base Object (Bevel)
  size(end * 2, end * 2);
  pos(ui::Align::Center, 0, 0);
  // Bevel thickness = standard thickness + outer bevel + inner bevel
  lv_obj_set_style_arc_width(lv_obj_, (end - start) + (bevel_px * 2), LV_PART_MAIN);

  // 2. Foreground Object
  // Shrink the bounding box by the bevel amount so the outer edge sits inside the bevel
  lv_obj_set_size(fg_arc_, (end - bevel_px) * 2, (end - bevel_px) * 2);
  lv_obj_set_style_arc_width(fg_arc_, end - start - 1 /* -1 fudge factor */, LV_PART_INDICATOR);

  return *this;
}

ArcButton& ArcButton::on_click(Callback::func_t cb) {  // 2. Handle the actual button click
  click_event_token_ = on_event(LV_EVENT_CLICKED, [this, cb](lv_event_t* e) {
    // Fire the user's game logic
    if (cb) cb(e);

    // Smoothly animate the FOREGROUND arc draining into the empty bevel well
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, fg_arc_);  // Target the child arc
    lv_anim_set_values(&a, 100, 0);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_exec_cb(
        &a, [](void* var, int32_t v) { lv_arc_set_value(static_cast<lv_obj_t*>(var), v); });
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
  });
  return *this;
}

}  // namespace ui