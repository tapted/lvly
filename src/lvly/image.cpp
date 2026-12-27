#include "lvly/image.h"

#if LV_USE_IMAGE

namespace lvly {

Image& Image::emplace(lv_obj_t* parent) {
  set_lv_obj(lv_image_create(parent));
  return *this;
}

}  // namespace lvly

#endif  // LV_USE_IMAGE
