#include "lvly/canvas.h"

#if LV_USE_CANVAS

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#if defined(__GNUC__) && !defined(__clang__)
#define LVLY_CANVAS_HOT_OPTIMIZE [[gnu::optimize("O3")]]
#else
#define LVLY_CANVAS_HOT_OPTIMIZE
#endif

namespace {

static void free_canvas_mem(uint8_t* buf) {
#if LVLY_HAS_ESP_HEAP_CAPS
  heap_caps_free(buf);
#else
  std::free(buf);
#endif
}

static void free_canvas_buffer(lv_event_t* e) {
  uint8_t* canvas_buffer = static_cast<uint8_t*>(lv_event_get_user_data(e));
  if (canvas_buffer) {
    free_canvas_mem(canvas_buffer);
  }
}

// Helper: Dim 16-bit RGB565 color by halving each channel.
constexpr inline uint16_t dim_color_16(uint16_t color) {
  return static_cast<uint16_t>((color >> 1) & 0x7BEF);
}

// Runs single-major-axis Bresenham with pointer stepping and a fixed trip count so GCC can emit
// Xtensa zero-overhead hardware loops under -O3.
template <typename StampFn>
LVLY_CANVAS_HOT_OPTIMIZE inline void trace_line_unchecked_16(uint16_t* __restrict buffer16,
                                                           int32_t stride, int32_t x0, int32_t y0,
                                                           int32_t x1, int32_t y1,
                                                           StampFn&& stamp) {
  const int32_t adx = std::abs(x1 - x0);
  const int32_t ady = std::abs(y1 - y0);
  const int32_t sx = (x0 < x1) ? 1 : -1;
  const int32_t sy_stride = (y0 < y1) ? stride : -stride;

  uint16_t* p = buffer16 + y0 * stride + x0;
  stamp(p);

  if (adx > ady) {
    int32_t err = 2 * ady - adx;
    const int32_t d_straight = 2 * ady;
    const int32_t d_diag = 2 * (ady - adx);
    for (int32_t i = 0; i < adx; ++i) {
      p += sx;
      if (err >= 0) {
        p += sy_stride;
        err += d_diag;
      } else {
        err += d_straight;
      }
      stamp(p);
    }
  } else {
    int32_t err = 2 * adx - ady;
    const int32_t d_straight = 2 * adx;
    const int32_t d_diag = 2 * (adx - ady);
    for (int32_t i = 0; i < ady; ++i) {
      p += sy_stride;
      if (err >= 0) {
        p += sx;
        err += d_diag;
      } else {
        err += d_straight;
      }
      stamp(p);
    }
  }
}

}  // namespace

namespace lvly {

Canvas& Canvas::emplace(lv_obj_t* parent) {
  canvas_buffer_ = nullptr;
  buffer_size_ = 0;
  set_lv_obj(lv_canvas_create(parent));
  return *this;
}

#if LVLY_HAS_ESP_HEAP_CAPS
void Canvas::init(int32_t width, int32_t height, ColorMode mode, uint32_t caps) {
#else
void Canvas::init(int32_t width, int32_t height, ColorMode mode) {
#endif
  if (canvas_buffer_) {
    lv_obj_remove_event_cb(lv_obj(), free_canvas_buffer);
    free_canvas_mem(canvas_buffer_);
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
#if LVLY_HAS_ESP_HEAP_CAPS
  canvas_buffer_ = static_cast<uint8_t*>(heap_caps_malloc(buffer_size_, caps));
#else
  canvas_buffer_ = static_cast<uint8_t*>(std::malloc(buffer_size_));
#endif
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

LVLY_CANVAS_HOT_OPTIMIZE
void Canvas::fast_fill_rect_16(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
  const int32_t x0 = std::max<int32_t>(0, x);
  const int32_t y0 = std::max<int32_t>(0, y);
  const int32_t x1 = std::min<int32_t>(width_, x + w);
  const int32_t y1 = std::min<int32_t>(height_, y + h);
  if (x0 >= x1 || y0 >= y1) return;

  const int32_t stride = width_;
  const int32_t row_px = x1 - x0;
  uint16_t* __restrict buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);

  if ((color >> 8) == (color & 0xFF)) {
    const uint8_t byte_val = static_cast<uint8_t>(color & 0xFF);
    const size_t row_bytes = static_cast<size_t>(row_px) * sizeof(uint16_t);
    for (int32_t row = y0; row < y1; ++row) {
      std::memset(buffer16 + row * stride + x0, byte_val, row_bytes);
    }
    return;
  }

  for (int32_t row = y0; row < y1; ++row) {
    uint16_t* __restrict dst = buffer16 + row * stride + x0;
    for (int32_t i = 0; i < row_px; ++i) {
      dst[i] = color;
    }
  }
}

LVLY_CANVAS_HOT_OPTIMIZE
void Canvas::fast_clear_circle_16(int32_t cx, int32_t cy, int32_t radius) {
  if (radius < 0) return;
  const int32_t stride = width_;
  const int32_t height = height_;
  uint16_t* __restrict buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);

  int32_t x = radius;
  const int32_t r2 = radius * radius;
  for (int32_t dy = 0; dy <= radius; ++dy) {
    while (x > 0 && x * x + dy * dy > r2) {
      --x;
    }
    const int32_t x0 = std::max<int32_t>(0, cx - x);
    const int32_t x1 = std::min<int32_t>(stride - 1, cx + x);
    if (x0 > x1) continue;
    const size_t row_bytes = static_cast<size_t>(x1 - x0 + 1) * sizeof(uint16_t);

    const int32_t y_top = cy - dy;
    if (y_top >= 0 && y_top < height) {
      std::memset(buffer16 + y_top * stride + x0, 0, row_bytes);
    }
    if (dy > 0) {
      const int32_t y_bot = cy + dy;
      if (y_bot >= 0 && y_bot < height) {
        std::memset(buffer16 + y_bot * stride + x0, 0, row_bytes);
      }
    }
  }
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

LVLY_CANVAS_HOT_OPTIMIZE
void Canvas::fast_draw_hairline_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color) {
  const int32_t stride = width_;
  const int32_t height = height_;
  uint16_t* __restrict buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);

  if (std::min(x0, x1) >= 0 && std::max(x0, x1) < stride && std::min(y0, y1) >= 0 &&
      std::max(y0, y1) < height) {
    trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1,
                            [color](uint16_t* p) { *p = color; });
    return;
  }

  int32_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int32_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  while (true) {
    if (x0 >= 0 && x0 < stride && y0 >= 0 && y0 < height) {
      buffer16[y0 * stride + x0] = color;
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

LVLY_CANVAS_HOT_OPTIMIZE
void Canvas::fast_draw_line_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness,
                               uint16_t color) {
  if (thickness <= 0) return;

  const int32_t stride = width_;
  const int32_t height = height_;
  const int32_t adx = std::abs(x1 - x0);
  const int32_t ady = std::abs(y1 - y0);
  const bool is_x_major = adx > ady;
  const int32_t t_start = -(thickness / 2);
  const int32_t t_end = t_start + thickness;
  const uint16_t edge_color = dim_color_16(color);
  uint16_t* __restrict buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);

  const int32_t min_x = std::min(x0, x1);
  const int32_t max_x = std::max(x0, x1);
  const int32_t min_y = std::min(y0, y1);
  const int32_t max_y = std::max(y0, y1);
  const bool in_bounds =
      is_x_major
          ? (min_x >= 0 && max_x < stride && min_y + t_start >= 0 && max_y + t_end <= height)
          : (min_x + t_start >= 0 && max_x + t_end <= stride && min_y >= 0 && max_y < height);

  if (in_bounds) {
    if (is_x_major) {
      if (thickness == 2) {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1, [stride, edge_color](uint16_t* p) {
          p[-stride] = edge_color;
          p[0] = edge_color;
        });
      } else if (thickness == 3) {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1,
                                [stride, color, edge_color](uint16_t* p) {
                                  p[-stride] = edge_color;
                                  p[0] = color;
                                  p[stride] = edge_color;
                                });
      } else if (thickness == 4) {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1,
                                [stride, color, edge_color](uint16_t* p) {
                                  p[-2 * stride] = edge_color;
                                  p[-stride] = color;
                                  p[0] = color;
                                  p[stride] = edge_color;
                                });
      } else {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1,
                                [stride, t_start, t_end, color, edge_color](uint16_t* p) {
                                  p[t_start * stride] = edge_color;
                                  for (int32_t t = t_start + 1; t < t_end - 1; ++t) {
                                    p[t * stride] = color;
                                  }
                                  p[(t_end - 1) * stride] = edge_color;
                                });
      }
    } else {
      if (thickness == 2) {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1, [edge_color](uint16_t* p) {
          p[-1] = edge_color;
          p[0] = edge_color;
        });
      } else if (thickness == 3) {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1, [color, edge_color](uint16_t* p) {
          p[-1] = edge_color;
          p[0] = color;
          p[1] = edge_color;
        });
      } else if (thickness == 4) {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1,
                                [color, edge_color](uint16_t* p) {
                                  p[-2] = edge_color;
                                  p[-1] = color;
                                  p[0] = color;
                                  p[1] = edge_color;
                                });
      } else {
        trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1,
                                [t_start, t_end, color, edge_color](uint16_t* p) {
                                  p[t_start] = edge_color;
                                  for (int32_t t = t_start + 1; t < t_end - 1; ++t) {
                                    p[t] = color;
                                  }
                                  p[t_end - 1] = edge_color;
                                });
      }
    }
    return;
  }

  // Clipped fallback for lines touching or extending past canvas boundaries.
  int32_t dx = adx, sx = x0 < x1 ? 1 : -1;
  int32_t dy = -ady, sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  while (true) {
    for (int32_t t = t_start; t < t_end; ++t) {
      int32_t px = x0 + (is_x_major ? 0 : t);
      int32_t py = y0 + (is_x_major ? t : 0);

      if (px >= 0 && px < stride && py >= 0 && py < height) {
        buffer16[(py * stride) + px] = (t == t_start || t == t_end - 1) ? edge_color : color;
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

LVLY_CANVAS_HOT_OPTIMIZE
size_t Canvas::fast_draw_line_16_saving(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                                        int32_t thickness, uint16_t color,
                                        std::span<SavedPixel> saved) {
  if (thickness <= 0) return 0;

  const int32_t stride = width_;
  const int32_t height = height_;
  const int32_t adx = std::abs(x1 - x0);
  const int32_t ady = std::abs(y1 - y0);
  const bool is_x_major = adx > ady;
  const int32_t t_start = -(thickness / 2);
  const int32_t t_end = t_start + thickness;
  const uint16_t edge_color = dim_color_16(color);
  uint16_t* __restrict buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);

  size_t count = 0;
  auto write_px = [&](uint16_t* p, uint16_t c) {
    if (count < saved.size()) {
      saved[count++] = {static_cast<uint32_t>(p - buffer16), *p};
    }
    *p = c;
  };

  const int32_t min_x = std::min(x0, x1);
  const int32_t max_x = std::max(x0, x1);
  const int32_t min_y = std::min(y0, y1);
  const int32_t max_y = std::max(y0, y1);
  const bool in_bounds =
      is_x_major
          ? (min_x >= 0 && max_x < stride && min_y + t_start >= 0 && max_y + t_end <= height)
          : (min_x + t_start >= 0 && max_x + t_end <= stride && min_y >= 0 && max_y < height);

  if (in_bounds) {
    if (is_x_major) {
      trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1, [&](uint16_t* p) {
        write_px(p + t_start * stride, edge_color);
        for (int32_t t = t_start + 1; t < t_end - 1; ++t) {
          write_px(p + t * stride, color);
        }
        if (t_end - 1 > t_start) {
          write_px(p + (t_end - 1) * stride, edge_color);
        }
      });
    } else {
      trace_line_unchecked_16(buffer16, stride, x0, y0, x1, y1, [&](uint16_t* p) {
        write_px(p + t_start, edge_color);
        for (int32_t t = t_start + 1; t < t_end - 1; ++t) {
          write_px(p + t, color);
        }
        if (t_end - 1 > t_start) {
          write_px(p + (t_end - 1), edge_color);
        }
      });
    }
    return count;
  }

  int32_t dx = adx, sx = x0 < x1 ? 1 : -1;
  int32_t dy = -ady, sy = y0 < y1 ? 1 : -1;
  int32_t err = dx + dy, e2;

  while (true) {
    for (int32_t t = t_start; t < t_end; ++t) {
      int32_t px = x0 + (is_x_major ? 0 : t);
      int32_t py = y0 + (is_x_major ? t : 0);

      if (px >= 0 && px < stride && py >= 0 && py < height) {
        write_px(buffer16 + py * stride + px,
                 (t == t_start || t == t_end - 1) ? edge_color : color);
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
  return count;
}

LVLY_CANVAS_HOT_OPTIMIZE
void Canvas::restore_pixels_16(std::span<const SavedPixel> saved) {
  uint16_t* __restrict buffer16 = reinterpret_cast<uint16_t*>(canvas_buffer_);
  for (size_t i = saved.size(); i > 0; --i) {
    const SavedPixel& px = saved[i - 1];
    buffer16[px.index] = px.color;
  }
}

#undef LVLY_CANVAS_HOT_OPTIMIZE

}  // namespace lvly

#endif  // LV_USE_CANVAS