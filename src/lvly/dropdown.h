#pragma once

#include <lvgl.h>
#include <string>
#include <utility>

#include "lvly/obj.h"

#if LV_USE_DROPDOWN

namespace lvly {

class Dropdown : public Obj {
 public:
  Dropdown() = default;

  static Dropdown create(lv_obj_t* parent) {
    Dropdown dd;
    dd.emplace(parent);
    return dd;
  }
  static Dropdown create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Dropdown& emplace(lv_obj_t* parent) {
    value_changed_dsc_ = nullptr;
    set_lv_obj(lv_dropdown_create(parent));
    return *this;
  }
  Dropdown& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Dropdown& options(const char* opts) {
    lv_dropdown_set_options(lv_obj(), opts);
    return *this;
  }
  Dropdown& options_static(const char* opts) {
    lv_dropdown_set_options_static(lv_obj(), opts);
    return *this;
  }
  Dropdown& add_option(const char* option, uint32_t pos = LV_DROPDOWN_POS_LAST) {
    lv_dropdown_add_option(lv_obj(), option, pos);
    return *this;
  }
  Dropdown& clear_options() {
    lv_dropdown_clear_options(lv_obj());
    return *this;
  }

  Dropdown& selected(uint32_t index) {
    lv_dropdown_set_selected(lv_obj(), index);
    return *this;
  }
  uint32_t get_selected() const { return lv_dropdown_get_selected(lv_obj()); }
  uint32_t option_count() const { return lv_dropdown_get_option_count(lv_obj()); }

  std::string get_selected_str(size_t max_len = 64) const {
    std::string buf(max_len, '\0');
    lv_dropdown_get_selected_str(lv_obj(), buf.data(), static_cast<uint32_t>(buf.size()));
    buf.resize(std::char_traits<char>::length(buf.c_str()));
    return buf;
  }

  Dropdown& text(const char* txt) {
    lv_dropdown_set_text(lv_obj(), txt);
    return *this;
  }
  Dropdown& dir(lv_dir_t d) {
    lv_dropdown_set_dir(lv_obj(), d);
    return *this;
  }
  Dropdown& symbol(const void* sym) {
    lv_dropdown_set_symbol(lv_obj(), sym);
    return *this;
  }
  Dropdown& selected_highlight(bool enabled) {
    lv_dropdown_set_selected_highlight(lv_obj(), enabled);
    return *this;
  }

  Dropdown& open() {
    lv_dropdown_open(lv_obj());
    return *this;
  }
  Dropdown& close() {
    lv_dropdown_close(lv_obj());
    return *this;
  }
  bool is_open() const { return lv_dropdown_is_open(lv_obj()); }
  lv_obj_t* get_list() const { return lv_dropdown_get_list(lv_obj()); }

  template <NullableEventCallback F>
  Dropdown& on_value_changed(F&& cb) {
    remove_event(value_changed_dsc_);
    value_changed_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

 private:
  lv_event_dsc_t* value_changed_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_DROPDOWN
