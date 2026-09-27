#include "ui/led_ring.h"

#include "screen.h"

#include "ui/object.h"

namespace ui {

constexpr int INSET = 20;

LedRing::LedRing(Object* parent) : LedRing(parent->get_lv_obj()) {
}

LedRing::LedRing(lv_obj_t* parent) : Obj(lv_obj_create(parent)) {
  size(SCREEN_WIDTH - INSET, SCREEN_HEIGHT - INSET)  // Slightly inset
      .pos(ui::Align::Center, 0, 0)
      .radius(LV_RADIUS_CIRCLE)
      .bg_opa(0)
      .border_width(4)
      .clickable(false);

  lv_obj_set_style_transform_pivot_x(lv_obj(), (SCREEN_WIDTH - INSET) / 2, 0);
  lv_obj_set_style_transform_pivot_y(lv_obj(), (SCREEN_HEIGHT - INSET) / 2, 0);

  // Enable shadow on the main object part
  set_color(0x3D8BFF);  // Initial color, also sets shadow color and visibility
  lv_obj_set_style_shadow_opa(lv_obj(), LV_OPA_60, 0);

  // 2. The Pulse Animation (Breathing Effect) -- eats up too much CPU.
  // lv_anim_t a_pulse;
  // lv_anim_init(&a_pulse);
  // lv_anim_set_var(&a_pulse, lv_obj_);
  // lv_anim_set_duration(&a_pulse, 1600);  // 1.6s per breath
  // lv_anim_set_reverse_duration(&a_pulse, 1600);
  // lv_anim_set_values(&a_pulse, 10, 40);  // Modulate shadow width from 10px to 40px
  // lv_anim_set_repeat_count(&a_pulse, LV_ANIM_REPEAT_INFINITE);
  // lv_anim_set_exec_cb(&a_pulse, [](void* var, int32_t v) {
  //   lv_obj_set_style_shadow_width(static_cast<lv_obj_t*>(var), v, 0);
  //   lv_obj_set_style_shadow_spread(static_cast<lv_obj_t*>(var), v / 2,
  //                                  0);  // Spread scales with width
  // });
  // lv_anim_start(&a_pulse);

  // // 3. The Spin Animation (Optional, if you swap border for a partial arc)
  // // If you want the physical line to spin like the conic gradient,
  // // you can animate LV_STYLE_TRANSFORM_ANGLE from 0 to 3600 (LVGL uses 0.1 degree units).
  // lv_anim_t a_spin;
  // lv_anim_init(&a_spin);
  // lv_anim_set_var(&a_spin, lv_obj_);
  // lv_anim_set_duration(&a_spin, 3500);  // 3.5s per rotation
  // lv_anim_set_values(&a_spin, 0, 3600);
  // lv_anim_set_repeat_count(&a_spin, LV_ANIM_REPEAT_INFINITE);
  // lv_anim_set_exec_cb(&a_spin, [](void* var, int32_t v) {
  //   lv_obj_set_style_transform_rotation(static_cast<lv_obj_t*>(var), v, 0);
  // });
  // lv_anim_start(&a_spin);
}

void LedRing::set_color(uint32_t hex) {
  hidden(hex == 0x000000);  // Quick check to skip GPU work when "off"
  lv_obj_set_style_shadow_color(lv_obj(), lv_color_hex(0x3D8BFF), 0);
  border_color(hex);
}

}  // namespace ui