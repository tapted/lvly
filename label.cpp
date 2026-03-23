#include "label.h"

namespace ui {

Label::Label(const Config& config) : Obj(lv_label_create(config.obj.parent)) {
  apply_base_config(config.obj);

  if (!config.text.empty()) {
    lv_label_set_text(lv_obj_, config.text.c_str());
  }
}

void Label::set_text(const std::string& text) {
  if (lv_obj_) {
    lv_label_set_text(lv_obj_, text.c_str());
  }
}

}  // namespace ui