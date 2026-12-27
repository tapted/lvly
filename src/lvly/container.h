#pragma once

#include "lvly/object.h"

namespace lvly {

// Unstyled, non-scrollable container that hugs its content by default.
// Ideal for layout wrappers, overlays, and flex rows/columns without LVGL's
// default theme background, border, padding, or scrolling.
class Container : public Object {
 public:
  Container() = default;

  static Container create(lv_obj_t* parent) {
    Container c;
    c.emplace(parent);
    return c;
  }
  static Container create(const Obj& parent) { return create(parent.get_lv_obj()); }

  static Container create(lv_obj_t* parent, FlexConfig cfg) {
    Container c;
    c.emplace(parent, cfg);
    return c;
  }
  static Container create(const Obj& parent, FlexConfig cfg) {
    return create(parent.get_lv_obj(), cfg);
  }

  static Container row(lv_obj_t* parent, FlexPreset cfg = {}) {
    Container c;
    c.emplace(parent).flex_row(cfg);
    return c;
  }
  static Container row(const Obj& parent, FlexPreset cfg = {}) {
    return row(parent.get_lv_obj(), cfg);
  }

  static Container column(lv_obj_t* parent, FlexPreset cfg = {}) {
    Container c;
    c.emplace(parent).flex_column(cfg);
    return c;
  }
  static Container column(const Obj& parent, FlexPreset cfg = {}) {
    return column(parent.get_lv_obj(), cfg);
  }

  Container& emplace(lv_obj_t* parent);
  Container& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Container& emplace(lv_obj_t* parent, FlexConfig cfg) { return emplace(parent).flex(cfg); }
  Container& emplace(const Obj& parent, FlexConfig cfg) {
    return emplace(parent.get_lv_obj(), cfg);
  }
};

static_assert(sizeof(Container) == sizeof(lv_obj_t*));

}  // namespace lvly
