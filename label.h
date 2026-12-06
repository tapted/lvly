#pragma once

#include <lvgl.h>
#include <string>

#include "ui/obj.h"

namespace ui {

class Label : public Obj<Label> {
 public:
  Label() = default;

  static Label create(lv_obj_t* parent) {
    Label lbl;
    lbl.emplace(parent);
    return lbl;
  }
  static Label create(const ObjBase& parent) { return create(parent.get_lv_obj()); }

  Label& emplace(lv_obj_t* parent);
  Label& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  Label& text_fmt(const char* format, ...) __attribute__((format(printf, 2, 3)));
  Label& text_str(const std::string& text) {
    lv_label_set_text(lv_obj(), text.c_str());
    return *this;
  }
  Label& text_static(const char* text) {
    lv_label_set_text_static(lv_obj(), text);
    return *this;
  }
  Label& long_mode(lv_label_long_mode_t mode) {
    lv_label_set_long_mode(lv_obj(), mode);
    return *this;
  }
};

static_assert(sizeof(Label) == sizeof(lv_obj_t*));

}  // namespace ui
