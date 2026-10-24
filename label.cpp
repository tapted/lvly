#include "ui/label.h"

namespace ui {

Label::Label(lv_obj_t* parent) : Obj(lv_label_create(parent)) {
}

Label& Label::text_fmt(const char* format, ...) {
  va_list args;
  va_start(args, format);
  lv_label_set_text_vfmt(lv_obj(), format, args);
  va_end(args);
  return *this;
}

}  // namespace ui