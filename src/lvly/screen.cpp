#include "lvly/screen.h"

namespace lvly {

Screen& Screen::emplace() {
  Object::emplace(nullptr);
  return *this;
}

}  // namespace lvly
