#pragma once

#include <functional>
#include <string>

#include "lvgl_wrapper.h"
#include "obj.h"

namespace ui {

class Button : public Obj<Button> {
 public:
  explicit Button(lv_obj_t* parent);
  explicit Button(ObjBase* parent);

  static Button& in(ObjBase* parent) { return *new Button(parent); }

  ~Button() override;

  Button& label(const std::string& text) {
    lv_obj_remove_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lv_label_, text.c_str());
    lv_obj_center(lv_label_);
    return *this;
  }

  Button& on_click(Callback::func_t cb) {
    click_event_token_ = on_event(LV_EVENT_CLICKED, std::move(cb));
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