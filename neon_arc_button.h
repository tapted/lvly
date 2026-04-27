#pragma once

#include <string>

#include "lvgl.h"

#include "ui/arc_button.h"

namespace ui {

class NeonArcButton : public ArcButton {
 public:
  NeonArcButton(ObjBase* parent);

  // The master render function that paints this button onto the shared background
  void render_to_canvas(lv_obj_t* canvas, lv_coord_t canvas_width, lv_coord_t canvas_height);

 private:
  void on_color(uint32_t hex, uint32_t bg_color_hex) override;
  void on_angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) override;
  void on_radii(int32_t inner_radius, int32_t outer_radius) override;

  lv_obj_t* flash_overlay_ = nullptr;
  lv_color_t color_ = lv_color_hex(0xFFFFFF);
};

}  // namespace ui