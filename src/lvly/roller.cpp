#include "lvly/roller.h"

#if LV_USE_ROLLER

#include <algorithm>

namespace lvly {

Roller& Roller::emplace(lv_obj_t* parent) {
  value_changed_dsc_ = nullptr;
  set_lv_obj(lv_roller_create(parent));
  return *this;
}

bool Roller::step(int32_t delta, bool wrap, lv_anim_enable_t anim) {
  const uint32_t count = option_count();
  if (count == 0 || delta == 0) return false;
  const int32_t cur = static_cast<int32_t>(get_selected());
  int32_t next = cur + delta;
  if (wrap) {
    const int32_t n = static_cast<int32_t>(count);
    next = ((next % n) + n) % n;
  } else {
    next = std::clamp<int32_t>(next, 0, static_cast<int32_t>(count) - 1);
  }
  if (next == cur) return false;
  set_selected(static_cast<uint32_t>(next), anim);
  return true;
}
}  // namespace lvly

#endif  // LV_USE_ROLLER
