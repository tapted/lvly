#pragma once

#include <cstdint>
#include <lvgl.h>
#include <string>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_ROLLER

namespace lvly {

class Roller : public Obj {
 public:
  Roller() = default;

  static Roller create(lv_obj_t* parent) {
    Roller roller;
    roller.emplace(parent);
    return roller;
  }
  static Roller create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Roller& emplace(lv_obj_t* parent);
  Roller& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Roller& options(const char* values, lv_roller_mode_t mode = LV_ROLLER_MODE_NORMAL) {
    lv_roller_set_options(lv_obj(), values, mode);
    return *this;
  }

  Roller& visible_row_count(uint32_t row_count) {
    lv_roller_set_visible_row_count(lv_obj(), row_count);
    return *this;
  }

  uint32_t get_selected() const { return lv_roller_get_selected(lv_obj()); }
  uint32_t option_count() const { return lv_roller_get_option_count(lv_obj()); }

  std::string get_selected_str(size_t max_len = 64) const {
    std::string buf(max_len, '\0');
    lv_roller_get_selected_str(lv_obj(), buf.data(), static_cast<uint32_t>(buf.size()));
    buf.resize(std::char_traits<char>::length(buf.c_str()));
    return buf;
  }

  void set_selected(uint32_t value, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_roller_set_selected(lv_obj(), value, anim);
  }

  Roller& selected(uint32_t value, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_roller_set_selected(lv_obj(), value, anim);
    return *this;
  }

  // Advances the selection by `delta` (+N = next, -N = previous), wrapping when `wrap` is true
  // or clamping to [0, option_count() - 1] when false. Returns true if the index changed.
  bool step(int32_t delta, bool wrap = true, lv_anim_enable_t anim = LV_ANIM_ON);

  template <NullableEventCallback F>
  Roller& on_value_changed(F&& cb) {
    remove_event(value_changed_dsc_);
    value_changed_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

 private:
  lv_event_dsc_t* value_changed_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_ROLLER
