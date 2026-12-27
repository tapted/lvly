#pragma once

#include <lvgl.h>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_SLIDER

namespace lvly {

class Slider : public Obj {
 public:
  Slider() = default;

  static Slider create(lv_obj_t* parent) {
    Slider s;
    s.emplace(parent);
    return s;
  }
  static Slider create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Slider& emplace(lv_obj_t* parent) {
    value_changed_dsc_ = nullptr;
    released_dsc_ = nullptr;
    set_lv_obj(lv_slider_create(parent));
    return *this;
  }
  Slider& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Slider& range(int32_t min, int32_t max) {
    lv_slider_set_range(lv_obj(), min, max);
    return *this;
  }

  Slider& value(int32_t val, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_slider_set_value(lv_obj(), val, anim);
    return *this;
  }

  Slider& start_value(int32_t val, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_slider_set_start_value(lv_obj(), val, anim);
    return *this;
  }

  Slider& mode(lv_slider_mode_t m) {
    lv_slider_set_mode(lv_obj(), m);
    return *this;
  }

  Slider& orientation(lv_slider_orientation_t orient) {
    lv_slider_set_orientation(lv_obj(), orient);
    return *this;
  }

  int32_t get_value() const { return lv_slider_get_value(lv_obj()); }
  int32_t get_left_value() const { return lv_slider_get_left_value(lv_obj()); }
  int32_t min_value() const { return lv_slider_get_min_value(lv_obj()); }
  int32_t max_value() const { return lv_slider_get_max_value(lv_obj()); }
  bool is_dragged() const { return lv_slider_is_dragged(lv_obj()); }

  template <NullableEventCallback F>
  Slider& on_value_changed(F&& cb) {
    remove_event(value_changed_dsc_);
    value_changed_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

  template <NullableEventCallback F>
  Slider& on_released(F&& cb) {
    remove_event(released_dsc_);
    released_dsc_ = on_event(LV_EVENT_RELEASED, std::forward<F>(cb));
    return *this;
  }

 private:
  lv_event_dsc_t* value_changed_dsc_ = nullptr;
  lv_event_dsc_t* released_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_SLIDER
