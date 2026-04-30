#pragma once

#include "ui/arc_button.h"

namespace ui {

enum class ArcMask {
  NO_MASK = 0,
  BOTTOM_SECTOR = 1,
  TOP_ARC = 2,
};

class BevelArcButton : public ArcButton {
 public:
  BevelArcButton(ObjBase* parent, ArcMask mask = ArcMask::NO_MASK);

 private:
  void on_color(uint32_t hex, uint32_t bg_color_hex) override;
  void on_angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) override;
  void on_radii(int32_t inner_radius, int32_t outer_radius) override;
  void on_clicked() override;

  const ArcMask mask_;

  lv_obj_t* fg_arc_ = nullptr;
};

}  // namespace ui