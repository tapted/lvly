#include "ui/canvas.h"

namespace ui {

Canvas::Canvas(lv_obj_t* parent) : Obj(lv_canvas_create(parent)) {
}

void Canvas::init(int32_t width, int32_t height) {
  width_ = width;
  height_ = height;
  canvas_buffer_.resize(width * height * 2); // 360 x 360 x 2 bytes (RGB565) = ~253KB
  lv_canvas_set_buffer(lv_obj_, canvas_buffer_.data(), width, height, LV_COLOR_FORMAT_RGB565);
}

void Canvas::clear() {
  lv_canvas_fill_bg(lv_obj_, fill_color_, LV_OPA_COVER);
}

}  // namespace ui