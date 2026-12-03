#pragma once

#include <functional>
#include <lvgl.h>
#include <string>
#include <utility>

#include "ui/obj.h"

namespace ui {

class SliderButton : public Obj<SliderButton> {
 public:
  SliderButton() = default;

  static SliderButton create(lv_obj_t* parent) {
    SliderButton btn;
    btn.emplace(parent);
    return btn;
  }
  static SliderButton create(const ObjBase& parent) { return create(parent.get_lv_obj()); }

  SliderButton& emplace(lv_obj_t* parent);
  SliderButton& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  SliderButton& label(const std::string& text);

  template <NullableEventCallback F>
  SliderButton& on_click(F&& cb) {
    remove_event(click_dsc_);
    click_dsc_ = on_event(get_unlocked_event(), std::forward<F>(cb));
    return *this;
  }

  template <class Dispatcher>
  SliderButton& on_click(Dispatcher& dispatcher, std::function<void()> action) {
    return on_click(
        [this, &dispatcher, action = std::move(action)] { dispatcher.dispatch(this, action); });
  }

 private:
  static lv_event_code_t get_unlocked_event();
  static void on_value_changed_cb(lv_event_t* e);
  static void on_released_cb(lv_event_t* e);

  lv_obj_t* lv_label_ = nullptr;
  lv_event_dsc_t* click_dsc_ = nullptr;
};

}  // namespace ui
