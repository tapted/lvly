#pragma once

#include <lvgl.h>

#include "lvly/obj.h"

#if LV_USE_SPINNER

namespace lvly {

class Spinner : public Obj {
 public:
  Spinner() = default;

  static Spinner create(lv_obj_t* parent) {
    Spinner sp;
    sp.emplace(parent);
    return sp;
  }
  static Spinner create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Spinner& emplace(lv_obj_t* parent) {
    set_lv_obj(lv_spinner_create(parent));
    return *this;
  }
  Spinner& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Spinner& anim_params(uint32_t duration_ms, uint32_t sweep_deg) {
    lv_spinner_set_anim_params(lv_obj(), duration_ms, sweep_deg);
    return *this;
  }
  Spinner& anim_duration(uint32_t duration_ms) {
    lv_spinner_set_anim_duration(lv_obj(), duration_ms);
    return *this;
  }
  Spinner& arc_sweep(uint32_t sweep_deg) {
    lv_spinner_set_arc_sweep(lv_obj(), sweep_deg);
    return *this;
  }

  uint32_t get_anim_duration() const { return lv_spinner_get_anim_duration(lv_obj()); }
  uint32_t get_arc_sweep() const { return lv_spinner_get_arc_sweep(lv_obj()); }
};

static_assert(sizeof(Spinner) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_SPINNER
