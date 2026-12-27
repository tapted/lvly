#include "lvly/label.h"

#if LV_USE_LABEL

#include <cstdarg>

namespace lvly {

Label& Label::emplace(lv_obj_t* parent) {
  set_lv_obj(lv_label_create(parent));
  return *this;
}

Label& Label::text_fmt(const char* format, ...) {
  va_list args;
  va_start(args, format);
  lv_label_set_text_vfmt(lv_obj(), format, args);
  va_end(args);
  return *this;
}

}  // namespace lvly

#endif  // LV_USE_LABEL
