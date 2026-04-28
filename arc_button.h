#pragma once

#include <string>

#include "ui/obj.h"

namespace ui {
class Label;
class Object;

enum class ArcMask {
  NO_MASK = 0,
  BOTTOM_SECTOR = 1,
  TOP_ARC = 2,
};

class ArcButton : public Obj<ArcButton> {
 public:
  static void hit_test_event_cb(lv_event_t* e);

  ArcButton& label(const std::string& text);
  ArcButton& label_font(const lv_font_t* font) { label_font_ = font; return *this; }
  ArcButton& label_color(uint32_t hex) { label_color_ = hex; return *this; }
  ArcButton& color(uint32_t hex, uint32_t bg_color_hex = 0x000000);
  /**
   * Sets the start and end angles of the arc button. Note that this is a bit more complicated than
   * just setting the angles on the lv_arc, because we also need to position the object correctly
   * so that the arc is centered where we want it. For example, if you want a bottom arc, you would
   * set the angles to something like 20 and 160, but you would also need to set the position of
   * the object to be centered at the bottom of where you want the arc to be, which requires some
   * math based on the radii of the arc.
   */
  ArcButton& angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle);
  ArcButton& radii(int32_t start, int32_t end);
  ArcButton& pad_row(lv_coord_t row_gap);
  ArcButton& baseline_offset(int32_t offset) {
    baseline_offset_ = offset;
    return *this;
  }

  ArcButton& on_click(Callback::func_t cb);

 protected:
  ArcButton(lv_obj_t* obj);
  void build_ui();

  virtual void on_color(uint32_t hex, uint32_t bg_color_hex) {}
  virtual void on_angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) {}
  virtual void on_radii(int32_t inner_radius, int32_t outer_radius) {}
  virtual void on_clicked() {}

  SingleEventToken click_event_token_{this};

  // State required for label centering
  lv_value_precise_t start_angle_ = 0;
  lv_value_precise_t end_angle_ = 0;
  int32_t inner_radius_ = 0;
  int32_t outer_radius_ = 0;

  // The overlay arc.
  ui::Object* label_container_ = nullptr;
  int32_t baseline_offset_ = 0;
  const lv_font_t* label_font_ = &lv_font_montserrat_20;
  uint32_t label_color_ = 0xFFFFFF;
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