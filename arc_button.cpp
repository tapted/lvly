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
  // Dimensions
  size(LV_PCT(100), LV_PCT(100));

  // Strip all standard background styling
  lv_obj_remove_style_all(lv_obj_);

  // Configure the clickable foreground arc (The "Sector")
  lv_obj_set_style_arc_opa(lv_obj_, LV_OPA_80, LV_PART_INDICATOR);

  // Hide the background track and the knob
  lv_obj_set_style_arc_opa(lv_obj_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_opa(lv_obj_, LV_OPA_TRANSP, LV_PART_KNOB);

  // Enable hit testing specifically on the drawn arc
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_ADV_HITTEST);
}

ArcButton& ArcButton::label(const std::string& text) {
  delete_all_children();
  ui::Object container(lv_obj_);

  // --- THE MATH ---
  // Find the geometric center of the arc sector
  float mid_angle_deg = (start_angle_ + end_angle_) / 2.0f;
  float mid_angle_rad = mid_angle_deg * (M_PI / 180.0f);
  float mid_radius = (inner_radius_ + outer_radius_) / 2.0f;

  // LVGL mapping: 0 degrees is right (3 o'clock), 90 degrees is down (6 o'clock).
  // Standard trig handles this mapping flawlessly.
  int32_t offset_x = static_cast<int32_t>(std::cos(mid_angle_rad) * mid_radius);
  int32_t offset_y = static_cast<int32_t>(std::sin(mid_angle_rad) * mid_radius);

  container
      .size(LV_SIZE_CONTENT, LV_SIZE_CONTENT)      // Hug the text tightly
      .pos(ui::Align::Center, offset_x, offset_y)  // Pin to calculated orbit
      .pad_all(0)
      .bg_opa(0)  // Ensure the container has no background
      .border_width(0)
      .flex_flow(LV_FLEX_FLOW_COLUMN)
      .flex_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  for (const auto& line : text | std::views::split('\n')) {
    ui::Label label(&container);
    ESP_LOGI("ArcButton", "Adding label line: %s", std::string(line.begin(), line.end()).c_str());
    label.text(std::string(line.begin(), line.end())).text_color(0xFFFFFF).release();
  }

  // Detach from ArcButton so it doesn't get deleted when container goes out of scope.
  container.release();
  return *this;
}

ArcButton& ArcButton::color(uint32_t hex) {
  lv_obj_set_style_arc_color(lv_obj_, lv_color_hex(hex), LV_PART_INDICATOR);
  return *this;
}

ArcButton& ArcButton::angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) {
  start_angle_ = start_angle;
  end_angle_ = end_angle;

  lv_arc_set_bg_angles(lv_obj_, start_angle, end_angle);
  lv_arc_set_angles(lv_obj_, start_angle, end_angle);
  return *this;
}

ArcButton& ArcButton::radii(int32_t start, int32_t end) {
  inner_radius_ = start;
  outer_radius_ = end;

  // 1. The bounding box must be exactly double the outer radius
  size(end * 2, end * 2);

  // 2. Center it perfectly on the parent.
  // ADV_HITTEST ensures the invisible corners don't steal clicks.
  pos(ui::Align::Center, 0, 0);

  // 3. The thickness is simply the difference
  lv_obj_set_style_arc_width(lv_obj_, end - start, LV_PART_INDICATOR);
  // Set the invisible hit-box thickness to match!
  lv_obj_set_style_arc_width(lv_obj_, end - start, LV_PART_MAIN);

  return *this;
}

ArcButton& ArcButton::on_click(Callback::func_t cb) {
  click_event_token_ = on_event(LV_EVENT_CLICKED, std::move(cb));
  return *this;
}

}  // namespace ui