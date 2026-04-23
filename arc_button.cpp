#include "ui/arc_button.h"

#include <functional>

#include "ui/label.h"

namespace ui {

ArcButton::ArcButton(ObjBase* parent, int32_t start_angle, int32_t end_angle, int32_t thickness,
                     uint32_t color)
    : Obj(lv_arc_create(parent->get_lv_obj())) {
  // Dimensions
  lv_obj_set_size(lv_obj_, LV_PCT(100), LV_PCT(100));
  lv_obj_center(lv_obj_);

  // Strip all standard background styling
  lv_obj_remove_style_all(lv_obj_);

  // Configure the clickable foreground arc (The "Sector")
  lv_obj_set_style_arc_width(lv_obj_, thickness, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(lv_obj_, lv_color_hex(color), LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(lv_obj_, LV_OPA_80,
                           LV_PART_INDICATOR);  // Slight transparency like the HTML

  // Hide the background track and the knob
  lv_obj_set_style_arc_opa(lv_obj_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_opa(lv_obj_, LV_OPA_TRANSP, LV_PART_KNOB);

  // Set the angles
  lv_arc_set_bg_angles(lv_obj_, start_angle, end_angle);
  lv_arc_set_angles(lv_obj_, start_angle, end_angle);

  // Enable hit testing specifically on the drawn arc
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(lv_obj_, LV_OBJ_FLAG_ADV_HITTEST);
}

ArcButton& ArcButton::label(const std::string& text) {
  if (!label_) {
    label_ = new ui::Label(this);
    // Push the text to the bottom center, right over the thick arc
    label_->pos(ui::Align::BottomMid, 0, -30);
    label_->text_color(0xFFFFFF);  // Usually white on these colored buttons
  }
  label_->text(text);
  return *this;
}

}  // namespace ui