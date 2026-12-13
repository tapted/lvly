#include "ui/screen.h"

namespace ui {

Screen& Screen::emplace() {
  Object::emplace(nullptr);
  return *this;
}

}  // namespace ui
