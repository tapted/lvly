#pragma once

#include <lvgl.h>
#include <string>

#include "lvly/obj.h"

#if LV_USE_LABEL

namespace lvly {

class Label : public Obj {
 public:
  Label() = default;

  static Label create(lv_obj_t* parent) {
    Label lbl;
    lbl.emplace(parent);
    return lbl;
  }
  static Label create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Label& emplace(lv_obj_t* parent);
  Label& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Label& text_fmt(const char* format, ...) __attribute__((format(printf, 2, 3)));

  Label& text_str(const char* text) {
    lv_label_set_text(lv_obj(), text);
    return *this;
  }
  Label& text_str(const std::string& text) {
    lv_label_set_text(lv_obj(), text.c_str());
    return *this;
  }
  Label& text_static(const char* text) {
    lv_label_set_text_static(lv_obj(), text);
    return *this;
  }

  const char* get_text() const { return lv_label_get_text(lv_obj()); }

  Label& long_mode(lv_label_long_mode_t mode) {
    lv_label_set_long_mode(lv_obj(), mode);
    return *this;
  }
  lv_label_long_mode_t get_long_mode() const { return lv_label_get_long_mode(lv_obj()); }

  Label& recolor(bool enabled) {
    lv_label_set_recolor(lv_obj(), enabled);
    return *this;
  }
  bool get_recolor() const { return lv_label_get_recolor(lv_obj()); }

  Label& selection(uint32_t start, uint32_t end) {
    lv_label_set_text_selection_start(lv_obj(), start);
    lv_label_set_text_selection_end(lv_obj(), end);
    return *this;
  }
  Label& clear_selection() {
    return selection(LV_LABEL_TEXT_SELECTION_OFF, LV_LABEL_TEXT_SELECTION_OFF);
  }
  uint32_t selection_start() const { return lv_label_get_text_selection_start(lv_obj()); }
  uint32_t selection_end() const { return lv_label_get_text_selection_end(lv_obj()); }

  Label& ins_text(uint32_t pos, const char* text) {
    lv_label_ins_text(lv_obj(), pos, text);
    return *this;
  }
  Label& cut_text(uint32_t pos, uint32_t count) {
    lv_label_cut_text(lv_obj(), pos, count);
    return *this;
  }

  lv_point_t letter_pos(uint32_t char_id) const {
    lv_point_t pt{};
    lv_label_get_letter_pos(lv_obj(), char_id, &pt);
    return pt;
  }
};

static_assert(sizeof(Label) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_LABEL
