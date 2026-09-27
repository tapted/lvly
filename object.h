#pragma once

#include <ranges>

#include "obj.h"

namespace ui {

class Object : public Obj<Object, EventObjBase /* TODO: make this a param*/> {
 public:
  Object(lv_obj_t* parent = nullptr);
  Object(ObjBase* parent);
  static Object* adopt(lv_obj_t* existing_obj);
  ~Object();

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

  std::ranges::random_access_range auto get_children() {
    const lv_obj_t* obj = lv_obj();
    uint32_t count = lv_obj_get_child_count(obj);

    return std::views::iota(0u, count) |
           std::views::transform([obj](uint32_t i) { return lv_obj_get_child(obj, i); });
  }

 private:
  struct AdoptTag {};
  Object(lv_obj_t* existing_obj, AdoptTag);
};

}  // namespace ui