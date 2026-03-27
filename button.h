#pragma once

#include <functional>
#include <string>

#include "lvgl_wrapper.h"
#include "obj.h"

namespace ui {

class Button : public Obj<Button> {
 public:
  explicit Button(lv_obj_t* parent);
  explicit Button(ObjBase* parent) : Button(parent->get_lv_obj()) {}

  ~Button() override;

  Button& label(const std::string& text) {
    lv_label_ = lv_label_create(lv_obj_);
    lv_label_set_text(lv_label_, text.c_str());
    lv_obj_center(lv_label_);
    return *this;
  }

  Button& on_click(Callback::func_t cb) {
    on_event(LV_EVENT_CLICKED, std::move(cb));
    return *this;
  }

 private:
  lv_obj_t* lv_label_ = nullptr;
};

}  // namespace ui