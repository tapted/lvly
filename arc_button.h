#pragma once

#include <string>
#include <utility>

#include "ui/obj.h"
#include "ui/object.h"

namespace ui {

class ArcButton : public Obj<ArcButton> {
 public:
  ArcButton() = default;
  virtual ~ArcButton() = default;
  ArcButton(const ArcButton&) = delete;
  ArcButton& operator=(const ArcButton&) = delete;
  ArcButton(ArcButton&&) = delete;
  ArcButton& operator=(ArcButton&&) = delete;

  static void hit_test_event_cb(lv_event_t* e);

  ArcButton& label_static(const char* static_text);
  ArcButton& label(const std::string& text);
  ArcButton& label_font(const lv_font_t* font) {
    label_font_ = font;
    return *this;
  }
  ArcButton& label_color(uint32_t hex) {
    label_color_ = hex;
    return *this;
  }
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
    baseline_offset_ = static_cast<int16_t>(offset);
    return *this;
  }

  template <NullableEventCallback F>
  ArcButton& on_click(F&& cb) {
    remove_event(click_dsc_);
    click_dsc_ = on_event(LV_EVENT_CLICKED, std::forward<F>(cb));
    return *this;
  }

 protected:
  void init_arc(lv_obj_t* obj);
  void build_ui();
  void prepare_label_container();

  virtual void on_color(uint32_t hex, uint32_t bg_color_hex) {}
  virtual void on_angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle) {}
  virtual void on_radii(int32_t inner_radius, int32_t outer_radius) {}
  virtual void on_clicked() {}

  lv_event_dsc_t* click_dsc_ = nullptr;
  ui::Object label_container_;
  const lv_font_t* label_font_ = &ui_font_inter_20;
  uint32_t label_color_ = 0xFFFFFF;

  // State required for label centering (all values fit well within int16_t)
  int16_t start_angle_ = 0;
  int16_t end_angle_ = 0;
  int16_t inner_radius_ = 0;
  int16_t outer_radius_ = 0;
  int16_t baseline_offset_ = 0;
};

}  // namespace ui
