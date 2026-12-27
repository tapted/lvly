#pragma once

#include "lvly/object.h"

namespace lvly {

// Lightweight wrapper for a top-level LVGL screen (parent == nullptr).
class Screen : public Object {
 public:
  Screen() = default;

  static Screen create() {
    Screen s;
    s.emplace();
    return s;
  }

  static Screen active() {
    Screen s;
    s.set_lv_obj(lv_screen_active());
    return s;
  }

  static Screen wrap(lv_obj_t* existing_screen) {
    Screen s;
    s.set_lv_obj(existing_screen);
    return s;
  }

  Screen& emplace();

  Screen& load() {
    lv_screen_load(lv_obj());
    return *this;
  }

  Screen& load_anim(lv_screen_load_anim_t anim_type, uint32_t time_ms, uint32_t delay_ms = 0,
                    bool auto_del = false) {
    lv_screen_load_anim(lv_obj(), anim_type, time_ms, delay_ms, auto_del);
    return *this;
  }

  bool is_active() const { return lv_obj() && lv_screen_active() == lv_obj(); }

  template <EventCallback F>
  Screen& on_load_start(F&& cb) {
    on_event(LV_EVENT_SCREEN_LOAD_START, std::forward<F>(cb));
    return *this;
  }

  template <EventCallback F>
  Screen& on_loaded(F&& cb) {
    on_event(LV_EVENT_SCREEN_LOADED, std::forward<F>(cb));
    return *this;
  }

  template <EventCallback F>
  Screen& on_unload_start(F&& cb) {
    on_event(LV_EVENT_SCREEN_UNLOAD_START, std::forward<F>(cb));
    return *this;
  }

  template <EventCallback F>
  Screen& on_unloaded(F&& cb) {
    on_event(LV_EVENT_SCREEN_UNLOADED, std::forward<F>(cb));
    return *this;
  }
};

static_assert(sizeof(Screen) == sizeof(lv_obj_t*));

}  // namespace lvly
