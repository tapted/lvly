#include "ui/image.h"

namespace ui {

Image& Image::emplace(lv_obj_t* parent) {
  set_lv_obj(lv_image_create(parent));
  return *this;
}

}  // namespace ui
