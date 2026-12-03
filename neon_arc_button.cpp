#include "ui/neon_arc_button.h"

#include <cmath>

#include "ui/arc_button.h"
#include "ui/canvas.h"

static const char* const TAG = "NeonArcButton";

constexpr float LINEAR_INSET = 2.0f;  // Pixels to translate along circumference for parallel gaps
constexpr int RADIUS_SHRINK = 3;      // Pixels to shrink from the outer radius for a tighter core

static void hide_user_data_event_cb(lv_event_t* e) {
  (void)TAG;
  lv_obj_t* overlay = (lv_obj_t*)lv_event_get_user_data(e);
  lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

static void show_user_data_event_cb(lv_event_t* e) {
  lv_obj_t* overlay = (lv_obj_t*)lv_event_get_user_data(e);
  lv_obj_remove_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

namespace ui {

NeonArcButton& NeonArcButton::emplace(lv_obj_t* parent) {
  init_arc(lv_obj_create(parent));
  build_ui();

  // 3. The "Flash" Overlay Arc (Hidden by default)
  flash_overlay_ = lv_arc_create(lv_obj());
  lv_obj_remove_style_all(flash_overlay_);
  lv_obj_remove_flag(flash_overlay_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(flash_overlay_, LV_OBJ_FLAG_HIDDEN);  // Invisible until clicked!
  lv_obj_align(flash_overlay_, LV_ALIGN_CENTER, 0, 0);

  lv_obj_set_style_arc_rounded(flash_overlay_, 0, LV_PART_MAIN);  // do I need this?

  // 4. Hook up the Flash Events
  lv_obj_add_event_cb(lv_obj(), show_user_data_event_cb, LV_EVENT_PRESSED, flash_overlay_);
  lv_obj_add_event_cb(lv_obj(), hide_user_data_event_cb, LV_EVENT_RELEASED, flash_overlay_);
  lv_obj_add_event_cb(lv_obj(), hide_user_data_event_cb, LV_EVENT_PRESS_LOST, flash_overlay_);
  return *this;
}

void NeonArcButton::on_color(uint32_t hex, uint32_t /*bg_color_hex*/) {
  color_hex_ = hex;
  const lv_color_t color = lv_color_hex(hex);

  // Make the flash overlay a bright, semi-transparent white/accent highlight
  lv_obj_set_style_arc_color(flash_overlay_, lv_color_lighten(color, LV_OPA_80), LV_PART_MAIN);
  lv_obj_set_style_arc_opa(flash_overlay_, LV_OPA_60, LV_PART_MAIN);
}

void NeonArcButton::on_angles(lv_value_precise_t start, lv_value_precise_t end) {
  // Calculate the angular inset based on the INNER radius, not the middle.
  // Because the canvas draws parallel shifted lines, the angular inset is
  // LARGEST at the inner radius. By restricting the LVGL arc to this tightest
  // constraint, we guarantee it never pokes outside the bounds near the center.
  float inset_deg = 0;
  if (inner_radius_ > 0) {
    inset_deg = (std::asinf(LINEAR_INSET / (float)inner_radius_) * 180.0f / M_PI);
    // inset_deg += 1.0f; // Match the +1 fudge factor from your canvas render
  }

  lv_arc_set_bg_angles(flash_overlay_, start + inset_deg - 1, end - inset_deg + 1);
}

void NeonArcButton::on_radii(int32_t inner_r, int32_t outer_r) {
  // Sync size and positioning
  lv_obj_set_size(flash_overlay_, outer_r * 2 - RADIUS_SHRINK * 2, outer_r * 2 - RADIUS_SHRINK * 2);

  // Calculate arc stroke width based on inner/outer radii
  lv_obj_set_style_arc_width(flash_overlay_, outer_r - inner_r - RADIUS_SHRINK, LV_PART_MAIN);

  // Re-calculate angles! If the builder pattern called angles()
  // before radii(), inner_radius_ was 0 and the inset was never applied.
  on_angles(start_angle_, end_angle_);
}

// -----------------------------------------------------------------
// The LVGL 9 Canvas Layer Drawing API
// -----------------------------------------------------------------
void NeonArcButton::render_to_canvas(Canvas* canvas) {
  // Don't draw for invalid radii -- they can hit segfaults in lvgl drawing code.
  if (is_hidden() || inner_radius_ >= outer_radius_) {
    return;
  }
  last_render_color_hex_ = color_hex_;
  lv_coord_t cx = canvas->width() / 2;
  lv_coord_t cy = canvas->height() / 2;

  Canvas::Layer layer(canvas);

  // --- TUNING CONSTANTS ---
  constexpr int32_t STROKE_W = 2;           // Core thickness
  constexpr int32_t GLOW_W = 6;             // Glow thickness
  constexpr lv_opa_t GLOW_OPA = LV_OPA_30;  // Bumped up for a brighter glow

  // Calculate base radians
  const float rad_s = start_angle_ * M_PI / 180.0f;
  const float rad_e = end_angle_ * M_PI / 180.0f;

  // Calculate the Perpendicular Shift Vectors (Moving the lines INWARD)
  // Rotating the start vector 90deg CCW, and the end vector 90deg CW
  const float dx_s = -std::sinf(rad_s) * LINEAR_INSET;
  const float dy_s = std::cosf(rad_s) * LINEAR_INSET;

  const float dx_e = std::sinf(rad_e) * LINEAR_INSET;
  const float dy_e = -std::cosf(rad_e) * LINEAR_INSET;

  // Make the area inside the outline black.
  // We use the inner radius to calculate a safe angular inset so it doesn't poke out.
  float bg_inset_deg = 1;  // std::asinf(LINEAR_INSET / (inner_radius_)) * 180.0f / M_PI;

  lv_draw_arc_dsc_t arc_dsc;
  lv_draw_arc_dsc_init(&arc_dsc);
  arc_dsc.color = lv_color_black();
  arc_dsc.radius = outer_radius_ - RADIUS_SHRINK - 3;
  arc_dsc.width = outer_radius_ - inner_radius_ - RADIUS_SHRINK - 3;
  arc_dsc.center.x = cx;
  arc_dsc.center.y = cy;
  arc_dsc.start_angle = start_angle_ + bg_inset_deg;
  arc_dsc.end_angle = end_angle_ - bg_inset_deg;
  arc_dsc.opa = LV_OPA_COVER;

  layer.draw_arc(arc_dsc);

  // Helper lambda to stroke the perimeter of the sector
  auto draw_perimeter = [&](lv_color_t c, int32_t w, lv_opa_t opa, float r_in, float r_out) {
    lv_draw_arc_dsc_t perimeter_dsc;
    lv_draw_arc_dsc_init(&perimeter_dsc);
    perimeter_dsc.color = c;
    perimeter_dsc.width = w;
    perimeter_dsc.opa = opa;
    perimeter_dsc.center.x = cx;
    perimeter_dsc.center.y = cy;
    perimeter_dsc.rounded = 1;

    // 1. Draw Outer Arc (Dynamic Angle based on Radius)
    float a_s_out = start_angle_ + (std::asinf(LINEAR_INSET / r_out) * 180.0f / M_PI);
    float a_e_out = end_angle_ - (std::asinf(LINEAR_INSET / r_out) * 180.0f / M_PI);
    perimeter_dsc.radius = r_out;
    perimeter_dsc.start_angle = a_s_out + 1 /* fudge factor */;
    perimeter_dsc.end_angle = a_e_out;
    layer.draw_arc(perimeter_dsc);

    // 2. Draw Inner Arc (Dynamic Angle based on Radius)
    float a_s_in = start_angle_ + (std::asinf(LINEAR_INSET / r_in) * 180.0f / M_PI);
    float a_e_in = end_angle_ - (std::asinf(LINEAR_INSET / r_in) * 180.0f / M_PI);
    perimeter_dsc.radius = r_in;
    perimeter_dsc.start_angle = a_s_in + 1 /* fudge factor */;
    perimeter_dsc.end_angle = a_e_in;
    layer.draw_arc(perimeter_dsc);

    lv_draw_line_dsc_t line_dsc;
    lv_draw_line_dsc_init(&line_dsc);
    line_dsc.color = c;
    line_dsc.width = w;
    line_dsc.opa = opa;

    // By shifting the lines parallel, their total length from the center projection decreases.
    // We calculate the exact length of the line where it intersects the inner and outer circles.
    float len_in = std::sqrt((r_in * r_in) - (LINEAR_INSET * LINEAR_INSET)) - 2;
    float len_out = std::sqrt((r_out * r_out) - (LINEAR_INSET * LINEAR_INSET)) - 1;

    // 3. Draw Line 1 (Start angle, shifted parallel inward)
    line_dsc.p1.x = std::round(cx + (len_in * std::cosf(rad_s)) + dx_s);
    line_dsc.p1.y = std::round(cy + (len_in * std::sinf(rad_s)) + dy_s);
    line_dsc.p2.x = std::round(cx + (len_out * std::cosf(rad_s)) + dx_s);
    line_dsc.p2.y = std::round(cy + (len_out * std::sinf(rad_s)) + dy_s);
    layer.draw_line(line_dsc);

    // 4. Draw Line 2 (End angle, shifted parallel inward)
    line_dsc.p1.x = std::round(cx + (len_in * std::cosf(rad_e)) + dx_e);
    line_dsc.p1.y = std::round(cy + (len_in * std::sinf(rad_e)) + dy_e);
    line_dsc.p2.x = std::round(cx + (len_out * std::cosf(rad_e)) + dx_e);
    line_dsc.p2.y = std::round(cy + (len_out * std::sinf(rad_e)) + dy_e);
    layer.draw_line(line_dsc);
  };

  // 1. Draw the "Neon Glow"
  const lv_color_t color = lv_color_hex(color_hex_);
  draw_perimeter(color, GLOW_W, GLOW_OPA, inner_radius_ + float{GLOW_W} / 2 + 1,
                 outer_radius_ - float{GLOW_W} / 2 + 2);

  // 2. Draw the "Neon Core"
  draw_perimeter(lv_color_lighten(color, LV_OPA_40), STROKE_W, LV_OPA_COVER, inner_radius_ + 2.0f,
                 outer_radius_ - RADIUS_SHRINK);
}

}  // namespace ui