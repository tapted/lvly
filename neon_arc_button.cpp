#include "ui/neon_arc_button.h"

#include <cmath>

#include "esp_log.h"

#include "ui/arc_button.h"

static const char* const TAG = "NeonArcButton";

constexpr float ANGLE_INSET = 1;  // Degrees to shrink from the edges for gaps
constexpr int RADIUS_SHRINK = 3;  // Pixels to shrink from the outer radius for a tighter core

static void hide_user_data_event_cb(lv_event_t* e) {
  lv_obj_t* overlay = (lv_obj_t*)lv_event_get_user_data(e);
  lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

static void show_user_data_event_cb(lv_event_t* e) {
  lv_obj_t* overlay = (lv_obj_t*)lv_event_get_user_data(e);
  lv_obj_remove_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

namespace ui {

NeonArcButton::NeonArcButton(ObjBase* parent) : ArcButton(lv_obj_create(parent->get_lv_obj())) {
  build_ui();

  // 3. The "Flash" Overlay Arc (Hidden by default)
  flash_overlay_ = lv_arc_create(lv_obj_);
  lv_obj_remove_style_all(flash_overlay_);
  lv_obj_remove_flag(flash_overlay_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(flash_overlay_, LV_OBJ_FLAG_HIDDEN);  // Invisible until clicked!
  lv_obj_align(flash_overlay_, LV_ALIGN_CENTER, 0, 0);

  lv_obj_set_style_arc_rounded(flash_overlay_, 0, LV_PART_MAIN);  // do I need this?

  // 4. Hook up the Flash Events
  lv_obj_add_event_cb(lv_obj_, show_user_data_event_cb, LV_EVENT_PRESSED, flash_overlay_);
  lv_obj_add_event_cb(lv_obj_, hide_user_data_event_cb, LV_EVENT_RELEASED, flash_overlay_);
  lv_obj_add_event_cb(lv_obj_, hide_user_data_event_cb, LV_EVENT_PRESS_LOST, flash_overlay_);
}

void NeonArcButton::on_color(uint32_t hex, uint32_t bg_color_hex) {
  color_ = lv_color_hex(hex);

  // Make the flash overlay a bright, semi-transparent white/accent highlight
  lv_obj_set_style_arc_color(flash_overlay_, lv_color_lighten(color_, LV_OPA_80), LV_PART_MAIN);
  lv_obj_set_style_arc_opa(flash_overlay_, LV_OPA_60, LV_PART_MAIN);
}

void NeonArcButton::on_angles(lv_value_precise_t start, lv_value_precise_t end) {
  // Sync the flash overlay to perfectly match the drawn shape
  lv_arc_set_bg_angles(flash_overlay_, start + ANGLE_INSET, end - ANGLE_INSET);
}

void NeonArcButton::on_radii(int32_t inner_r, int32_t outer_r) {
  // Sync size and positioning
  lv_obj_set_size(flash_overlay_, outer_r * 2 - RADIUS_SHRINK * 2, outer_r * 2 - RADIUS_SHRINK * 2);

  // Calculate arc stroke width based on inner/outer radii`
  lv_obj_set_style_arc_width(flash_overlay_, outer_r - inner_r - RADIUS_SHRINK, LV_PART_MAIN);
}

// -----------------------------------------------------------------
// The LVGL 9 Canvas Layer Drawing API
// -----------------------------------------------------------------
void NeonArcButton::render_to_canvas(lv_obj_t* canvas, lv_coord_t canvas_width,
                                     lv_coord_t canvas_height) {
  lv_coord_t cx = canvas_width / 2;
  lv_coord_t cy = canvas_height / 2;

  lv_layer_t layer;
  lv_canvas_init_layer(canvas, &layer);

  // --- TUNING CONSTANTS ---
  const int32_t STROKE_W = 2;           // Core thickness
  const int32_t GLOW_W = 8;             // Glow thickness
  const lv_opa_t GLOW_OPA = LV_OPA_60;  // Bumped up for a brighter glow

  // 1. Inset the angles to create gaps between adjacent buttons
  const float start_a = start_angle_ + ANGLE_INSET;
  const float end_a = end_angle_ - ANGLE_INSET;

  // Calculate radial line endpoints (LVGL 0 deg = 3 o'clock, +Y is Down)
  const float start_rad = start_a * M_PI / 180.0f;
  const float end_rad = end_a * M_PI / 180.0f;

  const float start_cos = std::cos(start_rad);
  const float start_sin = std::sin(start_rad);
  const float end_cos = std::cos(end_rad);
  const float end_sin = std::sin(end_rad);

  // Make the area inside the outline black.
  lv_draw_arc_dsc_t arc_dsc;
  lv_draw_arc_dsc_init(&arc_dsc);
  arc_dsc.color = lv_color_black();
  arc_dsc.radius = outer_radius_ - RADIUS_SHRINK - 3;
  arc_dsc.width = outer_radius_ - inner_radius_ - RADIUS_SHRINK - 3;
  arc_dsc.center.x = cx;
  arc_dsc.center.y = cy;
  arc_dsc.start_angle = start_a + 1;
  arc_dsc.end_angle = end_a - 1;
  lv_draw_arc(&layer, &arc_dsc);

  // Helper lambda to stroke the perimeter of the sector
  auto draw_perimeter = [&](lv_color_t c, int32_t w, lv_opa_t opa, lv_value_precise_t inner_r,
                            lv_value_precise_t outer_r) {
    lv_draw_arc_dsc_t arc_dsc;
    lv_draw_arc_dsc_init(&arc_dsc);
    arc_dsc.color = c;
    arc_dsc.width = w;
    arc_dsc.opa = opa;
    arc_dsc.center.x = cx;
    arc_dsc.center.y = cy;
    arc_dsc.start_angle = start_a;
    arc_dsc.end_angle = end_a;

    // Rounding the stroke ends makes the 4 lines look like a seamlessly bent glass tube
    // at the corners, rather than overlapping sharp squares!
    arc_dsc.rounded = 1;

    // 1. Draw Outer Arc
    arc_dsc.radius = outer_r;
    lv_draw_arc(&layer, &arc_dsc);

    // 2. Draw Inner Arc
    arc_dsc.radius = inner_r;
    lv_draw_arc(&layer, &arc_dsc);

    lv_draw_line_dsc_t line_dsc;
    lv_draw_line_dsc_init(&line_dsc);
    line_dsc.color = c;
    line_dsc.width = w;
    line_dsc.opa = opa;
    // line_dsc.round_start = 1;
    // line_dsc.round_end = 1;

    // 3. Draw Line 1 (Start angle)
    line_dsc.p1.x = std::round(cx + inner_r * start_cos);
    line_dsc.p1.y = std::round(cy + inner_r * start_sin);
    line_dsc.p2.x = std::round(cx + outer_r * start_cos);
    line_dsc.p2.y = std::round(cy + outer_r * start_sin);
    lv_draw_line(&layer, &line_dsc);

    // 4. Draw Line 2 (End angle)
    line_dsc.p1.x = std::round(cx + inner_r * end_cos);
    line_dsc.p1.y = std::round(cy + inner_r * end_sin);
    line_dsc.p2.x = std::round(cx + outer_r * end_cos);
    line_dsc.p2.y = std::round(cy + outer_r * end_sin);
    lv_draw_line(&layer, &line_dsc);
  };

  // 1. Draw the "Neon Glow" (Thick, semi-transparent)
  // Note: The slight alpha-blending overlap at the corners naturally
  // mimics the "hotspot" of a bent neon tube!
  draw_perimeter(color_, GLOW_W, LV_OPA_30, inner_radius_ + GLOW_W / 2, outer_radius_ + GLOW_W / 2);

  // 2. Draw the "Neon Core" (Thin, opaque, slightly lighter)
  draw_perimeter(lv_color_lighten(color_, LV_OPA_40), STROKE_W, LV_OPA_COVER, inner_radius_ + 2,
                 outer_radius_ - RADIUS_SHRINK);

  lv_canvas_finish_layer(canvas, &layer);
}

}  // namespace ui