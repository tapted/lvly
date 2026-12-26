#include "ui/image.h"

#if LV_USE_IMAGE

namespace ui {

Image& Image::emplace(lv_obj_t* parent) {
  set_lv_obj(lv_image_create(parent));
  return *this;
}

}  // namespace ui

#endif  // LV_USE_IMAGE
