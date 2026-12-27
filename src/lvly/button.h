#pragma once

#include <concepts>
#include <lvgl.h>
#include <string>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_BUTTON && LV_USE_LABEL

namespace lvly {

class Button : public Obj {
 public:
  Button() = default;

  static Button create(lv_obj_t* parent) {
    Button btn;
    btn.emplace(parent);
    return btn;
  }
  static Button create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Button& emplace(lv_obj_t* parent);
  Button& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Button& label_static(const char* static_text) {
    lv_obj_t* lbl = ensure_label();
    lv_obj_set_hidden(lbl, false);
    lv_label_set_text_static(lbl, static_text);
    lv_obj_center(lbl);
    return *this;
  }

  Button& label_str(const std::string& text) {
    lv_obj_t* lbl = ensure_label();
    lv_obj_set_hidden(lbl, false);
    lv_label_set_text(lbl, text.c_str());
    lv_obj_center(lbl);
    return *this;
  }

  lv_obj_t* label_obj() const { return lv_label_; }

  template <NullableEventCallback F>
  Button& on_click(F&& cb) {
    remove_event(click_dsc_);
    click_dsc_ = on_event(LV_EVENT_CLICKED, std::forward<F>(cb));
    return *this;
  }

  template <class Dispatcher, std::invocable F>
  Button& on_click(Dispatcher& dispatcher, F&& action) {
    return on_click([this, &dispatcher, action = std::forward<F>(action)]() mutable {
      dispatcher.dispatch(this, action);
    });
  }

 private:
  lv_obj_t* ensure_label() {
    if (!lv_label_) {
      lv_label_ = lv_label_create(lv_obj());
    }
    return lv_label_;
  }

  lv_obj_t* lv_label_ = nullptr;
  lv_event_dsc_t* click_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_BUTTON && LV_USE_LABEL
