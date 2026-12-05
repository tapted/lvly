#include "ui/neon_arc_button.h"

#include <cmath>

#include "ui/arc_button.h"
#include "ui/canvas.h"

static const char* const TAG = "NeonArcButton";

constexpr float LINEAR_INSET = 2.0f;  // Pixels to translate along circumference for parallel gaps
constexpr int RADIUS_SHRINK = 3;      // Pixels to shrink from the outer radius for a tighter core
constexpr float DEG2RAD = 3.14159265358979323846f / 180.0f;
constexpr float RAD2DEG = 180.0f / 3.14159265358979323846f;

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
    inset_deg = std::asinf(LINEAR_INSET / static_cast<float>(inner_radius_)) * RAD2DEG;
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
void NeonArcButton::render_to_canvas(Canvas* canvas, bool fill_black) {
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

  // Calculate base radians and hoist sin/cos once (single-precision FPU)
  const float rad_s = static_cast<float>(start_angle_) * DEG2RAD;
  const float rad_e = static_cast<float>(end_angle_) * DEG2RAD;
  const float cos_s = std::cosf(rad_s);
  const float sin_s = std::sinf(rad_s);
  const float cos_e = std::cosf(rad_e);
  const float sin_e = std::sinf(rad_e);

  // Calculate the Perpendicular Shift Vectors (Moving the lines INWARD)
  // Rotating the start vector 90deg CCW, and the end vector 90deg CW
  const float dx_s = -sin_s * LINEAR_INSET;
  const float dy_s = cos_s * LINEAR_INSET;

  const float dx_e = sin_e * LINEAR_INSET;
  const float dy_e = -cos_e * LINEAR_INSET;

  if (fill_black) {
    // Make the area inside the outline black.
    // We use the inner radius to calculate a safe angular inset so it doesn't poke out.
    float bg_inset_deg = 1;  // std::asinf(LINEAR_INSET / (inner_radius_)) * RAD2DEG;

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
  }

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
    const float inset_out = std::asinf(LINEAR_INSET / r_out) * RAD2DEG;
    perimeter_dsc.radius = r_out;
    perimeter_dsc.start_angle = start_angle_ + inset_out + 1 /* fudge factor */;
    perimeter_dsc.end_angle = end_angle_ - inset_out;
    layer.draw_arc(perimeter_dsc);

    // 2. Draw Inner Arc (Dynamic Angle based on Radius)
    const float inset_in = std::asinf(LINEAR_INSET / r_in) * RAD2DEG;
    perimeter_dsc.radius = r_in;
    perimeter_dsc.start_angle = start_angle_ + inset_in + 1 /* fudge factor */;
    perimeter_dsc.end_angle = end_angle_ - inset_in;
    layer.draw_arc(perimeter_dsc);

    lv_draw_line_dsc_t line_dsc;
    lv_draw_line_dsc_init(&line_dsc);
    line_dsc.color = c;
    line_dsc.width = w;
    line_dsc.opa = opa;

    // By shifting the lines parallel, their total length from the center projection decreases.
    // We calculate the exact length of the line where it intersects the inner and outer circles.
    const float len_in = std::sqrtf((r_in * r_in) - (LINEAR_INSET * LINEAR_INSET)) - 2.0f;
    const float len_out = std::sqrtf((r_out * r_out) - (LINEAR_INSET * LINEAR_INSET)) - 1.0f;

    // 3. Draw Line 1 (Start angle, shifted parallel inward)
    line_dsc.p1.x = std::roundf(cx + (len_in * cos_s) + dx_s);
    line_dsc.p1.y = std::roundf(cy + (len_in * sin_s) + dy_s);
    line_dsc.p2.x = std::roundf(cx + (len_out * cos_s) + dx_s);
    line_dsc.p2.y = std::roundf(cy + (len_out * sin_s) + dy_s);
    layer.draw_line(line_dsc);

    // 4. Draw Line 2 (End angle, shifted parallel inward)
    line_dsc.p1.x = std::roundf(cx + (len_in * cos_e) + dx_e);
    line_dsc.p1.y = std::roundf(cy + (len_in * sin_e) + dy_e);
    line_dsc.p2.x = std::roundf(cx + (len_out * cos_e) + dx_e);
    line_dsc.p2.y = std::roundf(cy + (len_out * sin_e) + dy_e);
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