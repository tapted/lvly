#pragma once

#include <lvgl.h>
#include <string>

#include "ui/obj.h"

namespace ui {

class Label : public Obj<Label> {
 public:
  explicit Label(lv_obj_t* parent);
  explicit Label(ObjBase* parent) : Label(parent->get_lv_obj()) {}
  ~Label() override = default;

  Label& text_fmt(const char* format, ...) __attribute__((format(printf, 2, 3)));
  Label& text_str(const std::string& text) {
    lv_label_set_text(lv_obj(), text.c_str());
    return *this;
  }
  Label& text_static(const char* text) {
    lv_label_set_text_static(lv_obj(), text);
    return *this;
  }
};

}  // namespace ui