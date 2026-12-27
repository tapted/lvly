#pragma once

#include <cstdint>
#include <lvgl.h>

#include "lvly/obj.h"

#if LV_USE_IMAGE

namespace lvly {

class Image : public Obj {
 public:
  Image() = default;

  static Image create(lv_obj_t* parent) {
    Image img;
    img.emplace(parent);
    return img;
  }
  static Image create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Image& emplace(lv_obj_t* parent);
  Image& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Image& src(const void* source) {
    lv_image_set_src(lv_obj(), source);
    return *this;
  }
  const void* get_src() const { return lv_image_get_src(lv_obj()); }

  Image& scale(uint32_t zoom) {
    lv_image_set_scale(lv_obj(), zoom);
    return *this;
  }
  Image& scale_x(uint32_t zoom) {
    lv_image_set_scale_x(lv_obj(), zoom);
    return *this;
  }
  Image& scale_y(uint32_t zoom) {
    lv_image_set_scale_y(lv_obj(), zoom);
    return *this;
  }

  Image& rotation(int32_t angle) {
    lv_image_set_rotation(lv_obj(), angle);
    return *this;
  }

  Image& pivot(int32_t x, int32_t y) {
    lv_image_set_pivot(lv_obj(), x, y);
    return *this;
  }

  Image& offset(int32_t x, int32_t y) {
    lv_image_set_offset_x(lv_obj(), x);
    lv_image_set_offset_y(lv_obj(), y);
    return *this;
  }

  Image& inner_align(lv_image_align_t align) {
    lv_image_set_inner_align(lv_obj(), align);
    return *this;
  }

  Image& antialias(bool enabled) {
    lv_image_set_antialias(lv_obj(), enabled);
    return *this;
  }

  Image& image_opa(Opa opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_image_opa(lv_obj(), opa.value, selector);
    return *this;
  }

  Image& recolor(Color color, Opa opa = LV_OPA_COVER, lv_style_selector_t selector = 0) {
    lv_obj_set_style_image_recolor(lv_obj(), color.value, selector);
    lv_obj_set_style_image_recolor_opa(lv_obj(), opa.value, selector);
    return *this;
  }
};

static_assert(sizeof(Image) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_IMAGE
