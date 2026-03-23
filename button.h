#pragma once

#include <functional>
#include <string>

#include "obj.h"

namespace ui {

class Button : public Obj {
 public:
  using event_callback_t = std::function<void(lv_event_t*)>;

  struct Config {
    Obj::Config obj;
    std::string text;
    event_callback_t on_click;
  };

  explicit Button(const Config& config);
  ~Button() override;

 private:
  static void lvgl_event_cb(lv_event_t* e);

  lv_obj_t* lv_label_ = nullptr;
  event_callback_t on_click_cb_;
};

}  // namespace ui