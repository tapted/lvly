#pragma once

#include <cstdint>

#include "lvgl_wrapper.h"
#include "ui/obj.h"

namespace ui {

class Image : public Obj<Image> {
 public:
  Image() = default;

  static Image create(lv_obj_t* parent) {
    Image img;
    img.emplace(parent);
    return img;
  }
  static Image create(const ObjBase& parent) { return create(parent.get_lv_obj()); }

  Image& emplace(lv_obj_t* parent);
  Image& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  Image& src(const void* source) {
    lv_image_set_src(lv_obj(), source);
    return *this;
  }

  Image& scale(uint32_t zoom) {
    lv_image_set_scale(lv_obj(), zoom);
    return *this;
  }

  Image& inner_align(lv_image_align_t align) {
    lv_image_set_inner_align(lv_obj(), align);
    return *this;
  }

  Image& image_opa(lv_opa_t opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_image_opa(lv_obj(), opa, selector);
    return *this;
  }
};

static_assert(sizeof(Image) == sizeof(lv_obj_t*));

}  // namespace ui
