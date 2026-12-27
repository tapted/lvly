#pragma once

#include "lvly/composite/arc_button.h"

#if LV_USE_ARC && LV_USE_CANVAS && LV_USE_LABEL

namespace lvly {
class Canvas;

class NeonArcButton : public ArcButton {
 public:
  NeonArcButton() = default;

  NeonArcButton& emplace(lv_obj_t* parent);
  NeonArcButton& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  // The master render function that paints this button onto the shared background.
  // Pass fill_black = false when the target region is already cleared to black.
  void render_to_canvas(Canvas* canvas, bool fill_black = true);
  void render_to_canvas(Canvas& canvas, bool fill_black = true) {
    render_to_canvas(&canvas, fill_black);
  }
  bool color_changed() const { return last_render_color_hex_ != color_hex_; }

 private:
  void on_color(uint32_t hex, uint32_t bg_color_hex) override;
  void on_angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) override;
  void on_radii(int32_t inner_radius, int32_t outer_radius) override;

  lv_obj_t* flash_overlay_ = nullptr;
  uint32_t color_hex_ = 0xFFFFFF;
  uint32_t last_render_color_hex_ = 0;
};

}  // namespace lvly

#endif  // LV_USE_ARC && LV_USE_CANVAS && LV_USE_LABEL
