#pragma once

#include <cstdint>
#include <lvgl.h>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_ARC

namespace lvly {

class Arc : public Obj {
 public:
  Arc() = default;

  static Arc create(lv_obj_t* parent) {
    Arc arc;
    arc.emplace(parent);
    return arc;
  }
  static Arc create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Arc& emplace(lv_obj_t* parent);
  Arc& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Arc& angles(lv_value_precise_t start, lv_value_precise_t end) {
    lv_arc_set_angles(lv_obj(), start, end);
    return *this;
  }

  Arc& bg_angles(lv_value_precise_t start, lv_value_precise_t end) {
    lv_arc_set_bg_angles(lv_obj(), start, end);
    return *this;
  }

  Arc& rotation(int32_t deg) {
    lv_arc_set_rotation(lv_obj(), deg);
    return *this;
  }

  Arc& range(int32_t min, int32_t max) {
    lv_arc_set_range(lv_obj(), min, max);
    return *this;
  }

  Arc& value(int32_t val) {
    lv_arc_set_value(lv_obj(), val);
    return *this;
  }

  int32_t get_value() const { return lv_arc_get_value(lv_obj()); }
  int32_t min_value() const { return lv_arc_get_min_value(lv_obj()); }
  int32_t max_value() const { return lv_arc_get_max_value(lv_obj()); }
  lv_value_precise_t angle_start() const { return lv_arc_get_angle_start(lv_obj()); }
  lv_value_precise_t angle_end() const { return lv_arc_get_angle_end(lv_obj()); }

  Arc& mode(lv_arc_mode_t m) {
    lv_arc_set_mode(lv_obj(), m);
    return *this;
  }

  Arc& change_rate(uint32_t rate) {
    lv_arc_set_change_rate(lv_obj(), rate);
    return *this;
  }

  Arc& knob_offset(int32_t offset) {
    lv_arc_set_knob_offset(lv_obj(), offset);
    return *this;
  }

  Arc& arc_width(int32_t width, lv_style_selector_t selector = LV_PART_MAIN) {
    lv_obj_set_style_arc_width(lv_obj(), width, selector);
    return *this;
  }

  Arc& arc_color(Color color, lv_style_selector_t selector = LV_PART_MAIN) {
    lv_obj_set_style_arc_color(lv_obj(), color.value, selector);
    return *this;
  }

  Arc& arc_opa(Opa opa, lv_style_selector_t selector = LV_PART_MAIN) {
    lv_obj_set_style_arc_opa(lv_obj(), opa.value, selector);
    return *this;
  }

  Arc& arc_rounded(bool rounded, lv_style_selector_t selector = LV_PART_MAIN) {
    lv_obj_set_style_arc_rounded(lv_obj(), rounded, selector);
    return *this;
  }

  Arc& hide_knob() {
    lv_obj_remove_style(lv_obj(), nullptr, LV_PART_KNOB);
    return *this;
  }

  Arc& knob_color(Color color) {
    lv_obj_set_style_bg_color(lv_obj(), color.value, LV_PART_KNOB);
    return *this;
  }

  Arc& knob_pad(int32_t pad) {
    lv_obj_set_style_pad_all(lv_obj(), pad, LV_PART_KNOB);
    return *this;
  }

  template <NullableEventCallback F>
  Arc& on_value_changed(F&& cb) {
    remove_event(value_changed_dsc_);
    value_changed_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

  template <NullableEventCallback F>
  Arc& on_released(F&& cb) {
    remove_event(released_dsc_);
    released_dsc_ = on_event(LV_EVENT_RELEASED, std::forward<F>(cb));
    return *this;
  }

 private:
  lv_event_dsc_t* value_changed_dsc_ = nullptr;
  lv_event_dsc_t* released_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_ARC
