#include "ui/composite/arc_button.h"

#include <cmath>
#include <numbers>
#include <ranges>

#include "ui/label.h"

struct _lv_hit_test_info_t {
  const lv_point_t* point;
  bool res;
};

namespace ui {
namespace {
constexpr float DEG2RAD = std::numbers::pi_v<float> / 180.0f;
constexpr float RAD2DEG = 180.0f / std::numbers::pi_v<float>;
}  // namespace

// static
void ArcButton::hit_test_event_cb(lv_event_t* e) {
  constexpr int32_t RADIUS_SLOP = 10;  // Accept touches an extra 10px towards the screen rim.

  lv_hit_test_info_t* info = lv_event_get_hit_test_info(e);
  lv_obj_t* obj = static_cast<lv_obj_t*>(lv_event_get_target(e));
  ArcButton* btn = static_cast<ArcButton*>(lv_event_get_user_data(e));

  lv_area_t coords;
  lv_obj_get_coords(obj, &coords);
  int32_t cx = coords.x1 + lv_obj_get_width(obj) / 2;
  int32_t cy = coords.y1 + lv_obj_get_height(obj) / 2;

  int32_t dx = info->point->x - cx;
  int32_t dy = info->point->y - cy;
  int32_t r = static_cast<int32_t>(std::hypot(dx, dy));

  int32_t outer_r = btn->outer_radius_;
  int32_t inner_r = btn->inner_radius_;

  if (r < inner_r || r > (outer_r + RADIUS_SLOP)) {
    info->res = false;
    return;
  }

  int32_t start_angle = btn->start_angle_;
  int32_t end_angle = btn->end_angle_;

  int32_t click_angle = static_cast<int32_t>(std::atan2(static_cast<float>(dy), static_cast<float>(dx)) * RAD2DEG);
  if (click_angle < 0) click_angle += 360;

  bool in_angle = false;
  int32_t norm_start = start_angle % 360;
  int32_t norm_end = end_angle % 360;
  if (norm_start < 0) norm_start += 360;
  if (norm_end < 0) norm_end += 360;

  if (norm_start <= norm_end) {
    in_angle = (click_angle >= norm_start && click_angle <= norm_end);
  } else {
    in_angle = (click_angle >= norm_start || click_angle <= norm_end);
  }

  if (!in_angle) {
    info->res = false;
  }
}

void ArcButton::init_arc(lv_obj_t* obj) {
  click_dsc_ = nullptr;
  set_lv_obj(obj);
  remove_style_all()
      .clickable(true)
      .set_flag(LV_OBJ_FLAG_ADV_HITTEST, true)
      .set_flag(LV_OBJ_FLAG_PRESS_LOCK, false);
  lv_obj_add_event_cb(lv_obj(), hit_test_event_cb, LV_EVENT_HIT_TEST, this);
}

void ArcButton::build_ui() {
  label_container_.emplace(lv_obj())
      .clickable(false)
      .flex_column();
}

void ArcButton::prepare_label_container() {
  label_container_.delete_all_children();

  float mid_angle_deg = (start_angle_ + end_angle_) / 2.0f;
  float mid_angle_rad = mid_angle_deg * DEG2RAD;
  float mid_radius = (inner_radius_ + outer_radius_) / 2.0f;

  int32_t offset_x = static_cast<int32_t>(std::cosf(mid_angle_rad) * mid_radius);
  int32_t offset_y = static_cast<int32_t>(std::sinf(mid_angle_rad) * mid_radius);

  label_container_.pos(Align::Center, offset_x, offset_y + baseline_offset_);
}

void ArcButton::set_label_static(const char* static_text) {
  prepare_label_container();
  auto lbl = Label::create(label_container_).text_color(label_color_).text_static(static_text);
  if (label_font_) lbl.text_font(label_font_);
}

void ArcButton::set_label(const std::string& text) {
  prepare_label_container();
  for (const auto& line : text | std::views::split('\n')) {
    auto lbl = Label::create(label_container_)
                   .text_color(label_color_)
                   .text_str(std::string(line.begin(), line.end()));
    if (label_font_) lbl.text_font(label_font_);
  }
}

void ArcButton::set_angles(lv_value_precise_t start, lv_value_precise_t end) {
  start_angle_ = static_cast<int16_t>((static_cast<int32_t>(start) % 360 + 360) % 360);
  end_angle_ = static_cast<int16_t>((static_cast<int32_t>(end) % 360 + 360) % 360);
  if (end_angle_ < start_angle_) end_angle_ += 360;
  on_angles(start_angle_, end_angle_);
}

void ArcButton::set_radii(int32_t start, int32_t end) {
  inner_radius_ = static_cast<int16_t>(start);
  outer_radius_ = static_cast<int16_t>(end);

  size(end * 2, end * 2);
  pos(Align::Center, 0, 0);

  on_radii(start, end);
}

}  // namespace ui
