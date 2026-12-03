#include "ui/canvas.h"

#include <cmath>
#include <cstring>
#include <esp_heap_caps.h>

namespace {

static void free_canvas_buffer(lv_event_t* e) {
  uint8_t* canvas_buffer = static_cast<uint8_t*>(lv_event_get_user_data(e));
  if (canvas_buffer) {
    heap_caps_free(canvas_buffer);
  }
}

// Helper: Dim 16-bit RGB565 color
inline uint16_t dim_color_16(uint16_t color) {
  // Mask: R=0xF800, G=0x07E0, B=0x001F
  // Shift: >> 1 on each channel
  return ((color & 0xF800) >> 1 & 0xF800) | ((color & 0x07E0) >> 1 & 0x07E0) |
         ((color & 0x001F) >> 1 & 0x001F);
}
}  // namespace

namespace ui {

Canvas& Canvas::emplace(lv_obj_t* parent) {
  canvas_buffer_ = nullptr;
  buffer_size_ = 0;
  set_lv_obj(lv_canvas_create(parent));
  return *this;
}

void Canvas::init(int32_t width, int32_t height, ColorMode mode, uint32_t caps) {
  if (canvas_buffer_) {
    lv_obj_remove_event_cb(lv_obj(), free_canvas_buffer);
    heap_caps_free(canvas_buffer_);
    canvas_buffer_ = nullptr;
  }
  width_ = width;
  height_ = height;
  mode_ = mode;
  lv_color_format_t color_format;
  if (mode_ == TRANSPARENT) {
    buffer_size_ = width * height * 3;  // RGB565A8 format uses 3 bytes per pixel
    color_format = LV_COLOR_FORMAT_RGB565A8;
  } else if (mode_ == GRAYSCALE) {
    buffer_size_ = width * height;  // 360 x 360 x 1 byte (L8) = ~129KB
    color_format = LV_COLOR_FORMAT_L8;
  } else if (mode_ == MATCH_DISPLAY_16_BIT) {
    buffer_size_ = width * height * 2;  // Assuming 2 bytes per pixel for the display format
    color_format = lv_display_get_color_format(lv_display_get_default());
  } else {                              // NORMAL
    buffer_size_ = width * height * 2;  // 360 x 360 x 2 bytes (RGB565) = ~253KB
    color_format = LV_COLOR_FORMAT_RGB565;
  }
  canvas_buffer_ = (uint8_t*)heap_caps_malloc(buffer_size_, caps);
  lv_canvas_set_buffer(lv_obj(), canvas_buffer_, width, height, color_format);
  lv_obj_add_event_cb(lv_obj(), free_canvas_buffer, LV_EVENT_DELETE, canvas_buffer_);
}

void Canvas::clear() {
  if (mode_ == TRANSPARENT || lv_color_eq(fill_color_, lv_color_hex(0x000000))) {
    // Fill with zeroes (0x00 color, 0x00 opacity = completely transparent canvas)
    std::memset(canvas_buffer_, 0, buffer_size_);
  } else {
    // Fill with the current fill color
    lv_canvas_fill_bg(lv_obj(), fill_color_, LV_OPA_COVER);
  }
}

void Canvas::fast_clear(uint8_t rgb565rgb565orl8) {
  std::memset(canvas_buffer_, rgb565rgb565orl8, buffer_size_);
}

void Canvas::fast_draw_hairline_l8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t color) {
  int32_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  while (true) {
    // Only write if within bounds (assuming 360x360 screen)
    if (x0 >= 0 && x0 < width_ && y0 >= 0 && y0 < height_) {
      canvas_buffer_[y0 * width_ + x0] = color;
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
          canvas_buffer_[(py * width_) + px] = edge_color;
        } else {
          canvas_buffer_[(py * width_) + px] = color;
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

void Canvas::fast_draw_hairline_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color) {
  int32_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  uint16_t* buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);

  while (true) {
    if (x0 >= 0 && x0 < width_ && y0 >= 0 && y0 < height_) {
      // Ensure buffer is uint16_t*
      buffer16[y0 * width_ + x0] = color;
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

void Canvas::fast_draw_line_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness,
                               uint16_t color) {
  int32_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  bool is_x_major = dx > -dy;
  int32_t t_start = -(thickness / 2);
  int32_t t_end = t_start + thickness;

  uint16_t edge_color = dim_color_16(color);
  uint16_t* buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);

  while (true) {
    for (int t = t_start; t < t_end; ++t) {
      int32_t px = x0 + (is_x_major ? 0 : t);
      int32_t py = y0 + (is_x_major ? t : 0);

      if (px >= 0 && px < width_ && py >= 0 && py < height_) {
        buffer16[(py * width_) + px] = (t == t_start || t == t_end - 1) ? edge_color : color;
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