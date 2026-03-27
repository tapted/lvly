#pragma once

#include <string>

#include "lvgl_wrapper.h"
#include "obj.h"

namespace ui {

class Label : public Obj<Label> {
 public:
  explicit Label(lv_obj_t* parent);
  explicit Label(ObjBase* parent) : Label(parent->get_lv_obj()) {}
  ~Label() override = default;

  Label& text(const std::string& text) {
    lv_label_set_text(lv_obj_, text.c_str());
    return *this;
  }
};

}  // namespace ui