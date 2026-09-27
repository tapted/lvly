#include "ui/arc_button.h"

#include <cmath>
#include <ranges>

#include "ui/label.h"
#include "ui/object.h"

struct _lv_hit_test_info_t {
  const lv_point_t* point;
  bool res;
};

namespace ui {

// static
void ArcButton::hit_test_event_cb(lv_event_t* e) {
  const int32_t RADIUS_SLOP = 10;  // Accept touches an extra 10px towards the screen rim.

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

  // 5. Strict Angle Check (Normalize all angles to 0-359 range)
  bool in_angle = false;

  // Normalize start and end angles to the 0-359 space
  int32_t norm_start = start_angle % 360;
  int32_t norm_end = end_angle % 360;

  // Ensure normalized values are positive
  if (norm_start < 0) norm_start += 360;
  if (norm_end < 0) norm_end += 360;

  if (norm_start <= norm_end) {
    // Simple case: Arcs like 45 to 90
    in_angle = (click_angle >= norm_start && click_angle <= norm_end);
  } else {
    // Wrap-around case: Arcs like 340 to 20 (which covers the 360/0 line)
    in_angle = (click_angle >= norm_start || click_angle <= norm_end);
  }

  if (!in_angle) {
    info->res = false;  // LVGL hit test uses boolean/res logic
  }
}

ArcButton::ArcButton(lv_obj_t* obj) : Obj(obj) {
  // 1. Configure the Base Object (This acts as the Bevel and the Hit-Box)
  lv_obj_remove_style_all(lv_obj());
  lv_obj_add_flag(lv_obj(), LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(lv_obj(), LV_OBJ_FLAG_ADV_HITTEST);
  lv_obj_remove_flag(lv_obj(), LV_OBJ_FLAG_PRESS_LOCK);
  lv_obj_add_event_cb(lv_obj(), hit_test_event_cb, LV_EVENT_HIT_TEST, this);
}

void ArcButton::build_ui() {
  label_container_ = new ui::Object(lv_obj());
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

void ArcButton::prepare_label_container() {
  label_container_->delete_all_children();

  // --- THE MATH ---
  // Find the geometric center of the arc sector
  float mid_angle_deg = (start_angle_ + end_angle_) / 2.0f;
  float mid_angle_rad = mid_angle_deg * (M_PI / 180.0f);
  float mid_radius = (inner_radius_ + outer_radius_) / 2.0f;

  // LVGL mapping: 0 degrees is right (3 o'clock), 90 degrees is down (6 o'clock).
  // Standard trig handles this mapping flawlessly.
  int32_t offset_x = static_cast<int32_t>(std::cosf(mid_angle_rad) * mid_radius);
  int32_t offset_y = static_cast<int32_t>(std::sinf(mid_angle_rad) * mid_radius);

  label_container_->pos(ui::Align::Center, offset_x, offset_y + baseline_offset_);
}

ArcButton& ArcButton::label_static(const char* static_text) {
  prepare_label_container();
  ui::Label label(label_container_);
  label.text_font(label_font_).text_color(lv_color_hex(label_color_));
  label.text_static(static_text).release();
  return *this;
}

ArcButton& ArcButton::label(const std::string& text) {
  prepare_label_container();
  for (const auto& line : text | std::views::split('\n')) {
    ui::Label label(label_container_);
    label.text_font(label_font_).text_color(lv_color_hex(label_color_));
    label.text_str(std::string(line.begin(), line.end())).release();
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
    on_clicked();  // The callback might delete |this|.
    if (cb) cb(e);
  });
  return *this;
}

}  // namespace ui