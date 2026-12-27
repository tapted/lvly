#pragma once

#include "lvly/composite/arc_button.h"

#if LV_USE_ARC && LV_USE_LABEL

namespace lvly {

enum class ArcMask {
  NO_MASK = 0,
  BOTTOM_SECTOR = 1,
  TOP_ARC = 2,
};

class BevelArcButton : public ArcButton {
 public:
  BevelArcButton() = default;

  BevelArcButton& emplace(lv_obj_t* parent, ArcMask mask = ArcMask::NO_MASK);
  BevelArcButton& emplace(const Obj& parent, ArcMask mask = ArcMask::NO_MASK) {
    return emplace(parent.get_lv_obj(), mask);
  }

 private:
  void on_color(uint32_t hex, uint32_t bg_color_hex) override;
  void on_angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) override;
  void on_radii(int32_t inner_radius, int32_t outer_radius) override;
  void on_clicked() override;

  ArcMask mask_ = ArcMask::NO_MASK;
  lv_obj_t* fg_arc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_ARC && LV_USE_LABEL
