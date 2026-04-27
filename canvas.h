#pragma once

#include "base/psram_allocator.h"
#include "lvgl_wrapper.h"
#include "obj.h"

namespace ui {

class Canvas : public Obj<Canvas> {
 public:
  class Layer {
   public:
    Layer(Canvas* c): canvas(c) {lv_canvas_init_layer(canvas->lv_obj_, &lv_layer); }
    ~Layer() { lv_canvas_finish_layer(canvas->lv_obj_, &lv_layer); }

    void draw_arc(const lv_draw_arc_dsc_t& arc_dsc) { lv_draw_arc(&lv_layer, &arc_dsc); }
    void draw_line(const lv_draw_line_dsc_t& line_dsc) { lv_draw_line(&lv_layer, &line_dsc); }

    Canvas* canvas;
    lv_layer_t lv_layer;
  };

  explicit Canvas(lv_obj_t* parent);
  explicit Canvas(ObjBase* parent) : Canvas(parent->get_lv_obj()) {}

  lv_obj_t* parent() const { return lv_obj_get_parent(lv_obj_); }
  int32_t width() const { return width_; }
  int32_t height() const { return height_; }

  Canvas& color(uint32_t hex) {
    fill_color_ = lv_color_hex(hex);
    return *this;
  }
  void init(int32_t width, int32_t height);
  void clear();

  ~Canvas() override = default;

 private:
  std::vector<uint8_t, PSRAMAllocator<uint8_t>> canvas_buffer_;
  lv_color_t fill_color_ = lv_color_hex(0x000000);
  int32_t width_ = 0;
  int32_t height_ = 0;
};

}  // namespace ui