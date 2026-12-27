#pragma once

#include <lvgl.h>
#include <span>

#include "lvly/obj.h"

#if LV_USE_LINE

namespace lvly {

class Line : public Obj {
 public:
  Line() = default;

  static Line create(lv_obj_t* parent) {
    Line l;
    l.emplace(parent);
    return l;
  }
  static Line create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Line& emplace(lv_obj_t* parent) {
    set_lv_obj(lv_line_create(parent));
    return *this;
  }
  Line& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  // Note: LVGL stores only the pointer, so the backing array must outlive the Line.
  Line& points(std::span<const lv_point_precise_t> pts) {
    lv_line_set_points(lv_obj(), pts.data(), static_cast<uint32_t>(pts.size()));
    return *this;
  }

  Line& y_invert(bool invert) {
    lv_line_set_y_invert(lv_obj(), invert);
    return *this;
  }
  bool get_y_invert() const { return lv_line_get_y_invert(lv_obj()); }

  Line& line_width(int32_t width, lv_style_selector_t selector = 0) {
    lv_obj_set_style_line_width(lv_obj(), width, selector);
    return *this;
  }
  Line& line_color(Color color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_line_color(lv_obj(), color.value, selector);
    return *this;
  }
  Line& line_opa(Opa opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_line_opa(lv_obj(), opa.value, selector);
    return *this;
  }
  Line& line_rounded(bool rounded = true, lv_style_selector_t selector = 0) {
    lv_obj_set_style_line_rounded(lv_obj(), rounded, selector);
    return *this;
  }
  Line& line_dash(int32_t dash_width, int32_t dash_gap, lv_style_selector_t selector = 0) {
    lv_obj_set_style_line_dash_width(lv_obj(), dash_width, selector);
    lv_obj_set_style_line_dash_gap(lv_obj(), dash_gap, selector);
    return *this;
  }
};

static_assert(sizeof(Line) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_LINE
