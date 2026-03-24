#pragma once

#include <functional>
#include <string>

#include "lvgl_wrapper.h"
#include "obj.h"

namespace ui {

class Button : public Obj<Button> {
 public:
  using event_callback_t = std::function<void(lv_event_t*)>;

  explicit Button(lv_obj_t* parent);
  ~Button() override;

  Button& label(const std::string& text) {
    lv_label_ = lv_label_create(lv_obj_);
    lv_label_set_text(lv_label_, text.c_str());
    lv_obj_center(lv_label_);
    return *this;
  }

  Button& on_click(event_callback_t cb) {
    on_click_cb_ = std::move(cb);
    lv_obj_add_event_cb(lv_obj_, lvgl_event_cb, LV_EVENT_CLICKED, this);
    return *this;
  }

 private:
  static void lvgl_event_cb(lv_event_t* e);

  lv_obj_t* lv_label_ = nullptr;
  event_callback_t on_click_cb_;
};

}  // namespace ui