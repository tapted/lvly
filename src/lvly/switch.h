#pragma once

#include <lvgl.h>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_SWITCH

namespace lvly {

class Switch : public Obj {
 public:
  Switch() = default;

  static Switch create(lv_obj_t* parent) {
    Switch sw;
    sw.emplace(parent);
    return sw;
  }
  static Switch create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Switch& emplace(lv_obj_t* parent) {
    value_changed_dsc_ = nullptr;
    set_lv_obj(lv_switch_create(parent));
    return *this;
  }
  Switch& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  bool is_on() const { return has_state(LV_STATE_CHECKED); }

  Switch& set_on(bool on) { return checked(on); }

  Switch& toggle() { return set_on(!is_on()); }

  Switch& orientation(lv_switch_orientation_t orient) {
    lv_switch_set_orientation(lv_obj(), orient);
    return *this;
  }
  lv_switch_orientation_t get_orientation() const { return lv_switch_get_orientation(lv_obj()); }

  template <NullableEventCallback F>
  Switch& on_value_changed(F&& cb) {
    remove_event(value_changed_dsc_);
    value_changed_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

 private:
  lv_event_dsc_t* value_changed_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_SWITCH
