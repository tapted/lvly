#include "lvly/container.h"

namespace lvly {

Container& Container::emplace(lv_obj_t* parent) {
  Object::emplace(parent);
  remove_style_all().scrollable(false).size(Content, Content);
  return *this;
}

}  // namespace lvly
