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
  } else {  // NORMAL 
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

}  // namespace ui