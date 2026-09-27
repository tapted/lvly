#include "button.h"

namespace ui {

Button::Button(lv_obj_t* parent) : Obj(lv_button_create(parent)) {
  lv_label_ = lv_label_create(lv_obj());
  lv_obj_add_flag(lv_label_, LV_OBJ_FLAG_HIDDEN);
  lv_obj_remove_flag(lv_obj(), LV_OBJ_FLAG_PRESS_LOCK);

  // Grey "metallic" button style - dunno if I like it.
#if 0
  // 1. Define the style statically so it only consumes RAM once,
  // no matter how many buttons you create.
  static lv_style_t btn_style;
  static bool style_initialized = false;

  if (!style_initialized) {
    lv_style_init(&btn_style);

    // Smooth rounded corners
    lv_style_set_radius(&btn_style, 8);

    // A nice dark metallic gradient
    lv_style_set_bg_color(&btn_style, lv_color_hex(0x444444));
    lv_style_set_bg_grad_color(&btn_style, lv_color_hex(0x222222));
    lv_style_set_bg_grad_dir(&btn_style, LV_GRAD_DIR_VER);

    // A subtle border to make it pop off the background
    lv_style_set_border_width(&btn_style, 1);
    lv_style_set_border_color(&btn_style, lv_color_hex(0x666666));

    // A soft drop shadow for depth
    lv_style_set_shadow_width(&btn_style, 15);
    lv_style_set_shadow_color(&btn_style, lv_color_hex(0x000000));
    lv_style_set_shadow_ofs_y(&btn_style, 5);
    lv_style_set_shadow_opa(&btn_style, LV_OPA_50);

    style_initialized = true;
  }

  // 2. Apply your custom style to the LVGL object,
  // overriding the default theme's main part.
  lv_obj_add_style(lv_obj_, &btn_style, LV_PART_MAIN);
#endif
}
Button::Button(ObjBase* parent) : Button(parent->get_lv_obj()) {
}

Button::~Button() {
}

}  // namespace ui