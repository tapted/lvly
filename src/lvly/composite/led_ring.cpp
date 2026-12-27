#include "lvly/composite/led_ring.h"

#include <algorithm>

namespace lvly {
namespace {
constexpr int32_t DEFAULT_INSET = 20;
constexpr int32_t FALLBACK_DIAMETER = 340;
}  // namespace

LedRing& LedRing::emplace(lv_obj_t* parent, int32_t diameter) {
  if (diameter <= 0) {
    int32_t pw = lv_obj_get_width(parent);
    int32_t ph = lv_obj_get_height(parent);
    int32_t base = (pw > 0 && ph > 0) ? std::min(pw, ph) : 0;
    if (base <= 0) {
      if (lv_display_t* disp = lv_obj_get_display(parent)) {
        base = std::min(lv_display_get_horizontal_resolution(disp),
                        lv_display_get_vertical_resolution(disp));
      }
    }
    diameter = (base > DEFAULT_INSET) ? (base - DEFAULT_INSET) : FALLBACK_DIAMETER;
  }

  set_lv_obj(lv_obj_create(parent));
  size(diameter, diameter)
      .pos(Align::Center, 0, 0)
      .radius(LV_RADIUS_CIRCLE)
      .bg_opa(0)
      .border({.width = 4})
      .clickable(false)
      .transform({.pivot_x = diameter / 2, .pivot_y = diameter / 2})
      .shadow({.color = 0x3D8BFF, .opa = LV_OPA_60});

  set_color(0x3D8BFF);
  return *this;
}

LedRing& LedRing::set_color(Color color) {
  lv_color_t c = color.value;
  bool is_black = (c.red == 0 && c.green == 0 && c.blue == 0);
  hidden(is_black);
  shadow({.color = 0x3D8BFF});
  border_color(color);
  return *this;
}

}  // namespace lvly
