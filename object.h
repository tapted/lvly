#pragma once

#include <ranges>

#include "ui/obj.h"

namespace ui {

class Object : public Obj<Object> {
 public:
  Object() = default;

  static Object create(lv_obj_t* parent = nullptr) {
    Object obj;
    obj.emplace(parent);
    return obj;
  }
  static Object create(const ObjBase& parent) { return create(parent.get_lv_obj()); }

  Object& emplace(lv_obj_t* parent = nullptr);
  Object& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  Object& adopt(lv_obj_t* existing_obj) {
    set_lv_obj(existing_obj);
    return *this;
  }

  static Object wrap(lv_obj_t* existing_obj) {
    Object obj;
    obj.set_lv_obj(existing_obj);
    return obj;
  }

  Object& layout(lv_layout_t layout) {
    lv_obj_set_layout(lv_obj(), layout);
    return *this;
  }
  Object& flex_flow(lv_flex_flow_t flow) {
    lv_obj_set_flex_flow(lv_obj(), flow);
    return *this;
  }
  Object& flex_align(lv_flex_align_t main_place, lv_flex_align_t cross_place,
                     lv_flex_align_t track_place) {
    lv_obj_set_flex_align(lv_obj(), main_place, cross_place, track_place);
    return *this;
  }
  Object& pad_row(lv_coord_t row_gap, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_row(lv_obj(), row_gap, selector);
    return *this;
  }

  std::ranges::random_access_range auto get_children() const {
    const lv_obj_t* obj = lv_obj();
    uint32_t count = lv_obj_get_child_count(obj);

    return std::views::iota(0u, count) |
           std::views::transform([obj](uint32_t i) { return lv_obj_get_child(obj, i); });
  }
};

static_assert(sizeof(Object) == sizeof(lv_obj_t*));

}  // namespace ui
