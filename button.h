#pragma once

#include <functional>
#include <string>

#include "lvgl_wrapper.h"
#include "obj.h"

namespace ui {

class Button : public Obj<Button, EventObjBase> {
 public:
  explicit Button(lv_obj_t* parent);
  explicit Button(ObjBase* parent);

  static Button& in(ObjBase* parent) { return *new Button(parent); }

  ~Button() override;

  Button& label_static(const char* static_text) {
    lv_obj_remove_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_static(lv_label_, static_text);
    lv_obj_center(lv_label_);
    return *this;
  }

  Button& label_str(const std::string& text) {
    lv_obj_remove_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lv_label_, text.c_str());
    lv_obj_center(lv_label_);
    return *this;
  }

  Button& on_click(Callback::func_t cb) {
    click_event_token_ = on_event(LV_EVENT_CLICKED, std::move(cb));
    return *this;
  }

  template <class Dispatcher>
  Button& on_click(Dispatcher& dispatcher, std::function<void()> action) {
    click_event_token_ = on_event(
        LV_EVENT_CLICKED,
        [this, &dispatcher, action = std::move(action)] { dispatcher.dispatch(this, action); });
    return *this;
  }

  Button& callback(std::function<Callback::func_t()> get_cb) {
    return on_click([get_cb](lv_event_t* e) {
      auto cb = get_cb();
      if (cb) cb(e);
    });
  }

 private:
  lv_obj_t* lv_label_ = nullptr;
  SingleEventToken click_event_token_{this};
};

}  // namespace ui