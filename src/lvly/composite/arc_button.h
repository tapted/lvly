#pragma once

#include <string>
#include <utility>

#include "lvly/container.h"
#include "lvly/obj.h"

#if LV_USE_LABEL

namespace lvly {

class ArcButton : public Obj {
 public:
  ArcButton() = default;
  virtual ~ArcButton() = default;
  ArcButton(const ArcButton&) = delete;
  ArcButton& operator=(const ArcButton&) = delete;
  ArcButton(ArcButton&&) = delete;
  ArcButton& operator=(ArcButton&&) = delete;

  static void hit_test_event_cb(lv_event_t* e);

  template <typename Self>
  Self&& label_static(this Self&& self, const char* static_text) {
    self.set_label_static(static_text);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& label(this Self&& self, const std::string& text) {
    self.set_label(text);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& label_font(this Self&& self, const lv_font_t* font) {
    self.label_font_ = font;
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& label_color(this Self&& self, Color color) {
    self.label_color_ = color;
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& color(this Self&& self, uint32_t hex, uint32_t bg_color_hex = 0x000000) {
    static_cast<ArcButton&>(self).on_color(hex, bg_color_hex);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& angles(this Self&& self, lv_value_precise_t start_angle, lv_value_precise_t end_angle) {
    self.set_angles(start_angle, end_angle);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& radii(this Self&& self, int32_t start, int32_t end) {
    self.set_radii(start, end);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& pad_row(this Self&& self, int32_t row_gap) {
    self.label_container_.pad_row(row_gap);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& baseline_offset(this Self&& self, int32_t offset) {
    self.baseline_offset_ = static_cast<int16_t>(offset);
    return std::forward<Self>(self);
  }

  template <typename Self, NullableEventCallback F>
  Self&& on_click(this Self&& self, F&& cb) {
    self.remove_event(self.click_dsc_);
    self.click_dsc_ = self.on_event(LV_EVENT_CLICKED, std::forward<F>(cb));
    return std::forward<Self>(self);
  }

 protected:
  void init_arc(lv_obj_t* obj);
  void build_ui();
  void prepare_label_container();

  void set_label_static(const char* static_text);
  void set_label(const std::string& text);
  void set_angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle);
  void set_radii(int32_t start, int32_t end);

  virtual void on_color(uint32_t /*hex*/, uint32_t /*bg_color_hex*/) {}
  virtual void on_angles(lv_value_precise_t /*start_angle*/, lv_value_precise_t /*end_angle*/) {}
  virtual void on_radii(int32_t /*inner_radius*/, int32_t /*outer_radius*/) {}
  virtual void on_clicked() {}

  lv_event_dsc_t* click_dsc_ = nullptr;
  Container label_container_;
  const lv_font_t* label_font_ = nullptr;
  Color label_color_ = 0xFFFFFF;

  // State required for label centering (all values fit well within int16_t)
  int16_t start_angle_ = 0;
  int16_t end_angle_ = 0;
  int16_t inner_radius_ = 0;
  int16_t outer_radius_ = 0;
  int16_t baseline_offset_ = 0;
};

}  // namespace lvly

#endif  // LV_USE_LABEL
