#pragma once

#include <concepts>
#include <lvgl.h>
#include <string>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_SLIDER && LV_USE_LABEL

namespace lvly {

class SliderButton : public Obj {
 public:
  SliderButton() = default;

  static SliderButton create(lv_obj_t* parent) {
    SliderButton btn;
    btn.emplace(parent);
    return btn;
  }
  static SliderButton create(const Obj& parent) { return create(parent.get_lv_obj()); }

  SliderButton& emplace(lv_obj_t* parent);
  SliderButton& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  SliderButton& label(const std::string& text);

  template <NullableEventCallback F>
  SliderButton& on_click(F&& cb) {
    remove_event(click_dsc_);
    click_dsc_ = on_event(get_unlocked_event(), std::forward<F>(cb));
    return *this;
  }

  template <class Dispatcher, std::invocable F>
  SliderButton& on_click(Dispatcher& dispatcher, F&& action) {
    return on_click([this, &dispatcher, action = std::forward<F>(action)]() mutable {
      dispatcher.dispatch(this, action);
    });
  }

 private:
  static lv_event_code_t get_unlocked_event();
  static void on_value_changed_cb(lv_event_t* e);
  static void on_released_cb(lv_event_t* e);

  lv_obj_t* lv_label_ = nullptr;
  lv_event_dsc_t* click_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_SLIDER && LV_USE_LABEL
