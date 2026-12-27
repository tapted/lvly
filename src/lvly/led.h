#pragma once

#include <lvgl.h>

#include "lvly/obj.h"

#if LV_USE_LED

namespace lvly {

class Led : public Obj {
 public:
  Led() = default;

  static Led create(lv_obj_t* parent) {
    Led led;
    led.emplace(parent);
    return led;
  }
  static Led create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Led& emplace(lv_obj_t* parent) {
    set_lv_obj(lv_led_create(parent));
    return *this;
  }
  Led& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Led& color(Color c) {
    lv_led_set_color(lv_obj(), c.value);
    return *this;
  }
  Led& brightness(uint8_t bright) {
    lv_led_set_brightness(lv_obj(), bright);
    return *this;
  }
  uint8_t get_brightness() const { return lv_led_get_brightness(lv_obj()); }

  Led& on() {
    lv_led_on(lv_obj());
    return *this;
  }
  Led& off() {
    lv_led_off(lv_obj());
    return *this;
  }
  Led& toggle() {
    lv_led_toggle(lv_obj());
    return *this;
  }
};

static_assert(sizeof(Led) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_LED
