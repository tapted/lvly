#pragma once

#include <functional>
#include <lvgl.h>
#include <optional>
#include <string>

namespace ui {

enum class Align {
  TopMid,
  Center,
  LeftMid,
  BottomMid,
  Default,
};

class Button {
 public:
  // Using a std::function for the callback is more flexible and modern C++.
  // It can wrap lambdas (capturing or not), free functions, and member
  // functions.
  using event_callback_t = std::function<void(lv_event_t*)>;

  struct Config {
    lv_obj_t* parent;
    std::optional<lv_coord_t> width;
    std::optional<lv_coord_t> height;
    Align align = Align::Default;
    lv_coord_t x_offset = 0;
    lv_coord_t y_offset = 0;
    std::string text;
    event_callback_t on_click;
    bool hidden = false;
  };

  explicit Button(const Config& config);
  ~Button();

  void set_hidden(bool hidden);
  lv_obj_t* get_lv_obj();

 private:
  static void lvgl_event_cb(lv_event_t* e);
  static lv_align_t to_lv_align(Align align);

  lv_obj_t* lv_button;
  lv_obj_t* lv_label = nullptr;
  event_callback_t on_click_cb;
};

}  // namespace ui
