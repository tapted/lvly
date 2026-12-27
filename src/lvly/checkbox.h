#pragma once

#include <lvgl.h>
#include <string>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_CHECKBOX

namespace lvly {

class Checkbox : public Obj {
 public:
  Checkbox() = default;

  static Checkbox create(lv_obj_t* parent) {
    Checkbox cb;
    cb.emplace(parent);
    return cb;
  }
  static Checkbox create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Checkbox& emplace(lv_obj_t* parent) {
    value_changed_dsc_ = nullptr;
    set_lv_obj(lv_checkbox_create(parent));
    return *this;
  }
  Checkbox& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Checkbox& text_str(const char* text) {
    lv_checkbox_set_text(lv_obj(), text);
    return *this;
  }
  Checkbox& text_str(const std::string& text) {
    lv_checkbox_set_text(lv_obj(), text.c_str());
    return *this;
  }
  Checkbox& text_static(const char* text) {
    lv_checkbox_set_text_static(lv_obj(), text);
    return *this;
  }

  const char* get_text() const { return lv_checkbox_get_text(lv_obj()); }

  template <NullableEventCallback F>
  Checkbox& on_value_changed(F&& cb) {
    remove_event(value_changed_dsc_);
    value_changed_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

 private:
  lv_event_dsc_t* value_changed_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_CHECKBOX
