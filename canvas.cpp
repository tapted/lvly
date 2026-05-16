#include "ui/canvas.h"

#include <cstring>

namespace ui {

Canvas::Canvas(lv_obj_t* parent) : Obj(lv_canvas_create(parent)) {
}

void Canvas::init(int32_t width, int32_t height, ColorMode mode) {
  width_ = width;
  height_ = height;
  mode_ = mode;
  if (mode_ == TRANSPARENT) {
    canvas_buffer_.resize(width * height * 3);  // 360 x 360 x 3 bytes (RGB565A8) = ~324KB
    lv_canvas_set_buffer(lv_obj_, canvas_buffer_.data(), width, height, LV_COLOR_FORMAT_RGB565A8);
  } else if (mode_ == GRAYSCALE) {
    canvas_buffer_.resize(width * height);  // 360 x 360 x 1 byte (L8) = ~129KB
    lv_canvas_set_buffer(lv_obj_, canvas_buffer_.data(), width, height, LV_COLOR_FORMAT_L8);
  } else {                                      // NORMAL
    canvas_buffer_.resize(width * height * 2);  // 360 x 360 x 2 bytes (RGB565) = ~253KB
    lv_canvas_set_buffer(lv_obj_, canvas_buffer_.data(), width, height, LV_COLOR_FORMAT_RGB565);
  }
}

void Canvas::clear() {
  if (mode_ == TRANSPARENT || lv_color_eq(fill_color_, lv_color_hex(0x000000))) {
    // Fill with zeroes (0x00 color, 0x00 opacity = completely transparent canvas)
    std::memset(canvas_buffer_.data(), 0, canvas_buffer_.size());
  } else {
    // Fill with the current fill color
    lv_canvas_fill_bg(lv_obj_, fill_color_, LV_OPA_COVER);
  }
}

void Canvas::fast_clear(uint8_t rgb565rgb565orl8) {
  std::memset(canvas_buffer_.data(), rgb565rgb565orl8, canvas_buffer_.size());
}

void Canvas::fast_draw_hairline_l8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t color) {
  uint8_t* buf = canvas_buffer_.data();
  int32_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  while (true) {
    // Only write if within bounds (assuming 360x360 screen)
    if (x0 >= 0 && x0 < width_ && y0 >= 0 && y0 < height_) {
      buf[y0 * width_ + x0] = color;
    }
    if (x0 == x1 && y0 == y1) break;
    e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void Canvas::fast_draw_line_l8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness,
                               uint8_t color) {
  uint8_t* buf = canvas_buffer_.data();
  int32_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  // Determine the major axis
  // If |dx| > |dy|, the line is more horizontal. We add thickness on the Y axis.
  // If |dy| > |dx|, the line is more vertical. We add thickness on the X axis.
  bool is_x_major = dx > -dy;

  // Calculate bounds to center the thickness around the main line
  int32_t t_start = -(thickness / 2);
  int32_t t_end = t_start + thickness;

  // Pre-calculate the "dimmed" edge color using a fast bit-shift
  // e.g., 0xFF (White) becomes 0x7F (Gray). 0x55 (Dim) becomes 0x2A (Dark)
  uint8_t edge_color = color >> 1;

  while (true) {
    // Stamp a perpendicular slice of pixels for the thickness
    for (int t = t_start; t < t_end; ++t) {
      int32_t px = x0 + (is_x_major ? 0 : t);
      int32_t py = y0 + (is_x_major ? t : 0);

      // Fast bounds checking before memory write
      if (px >= 0 && px < width_ && py >= 0 && py < height_) {
        // If this is the absolute edge of the line, use the dimmed color
        if (t == t_start || t == t_end - 1) {
          buf[(py * width_) + px] = edge_color;
        } else {
          buf[(py * width_) + px] = color;
        }
      }
    }

    if (x0 == x1 && y0 == y1) break;
    e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

}  // namespace ui