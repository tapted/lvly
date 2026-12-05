#pragma once

#include <esp_heap_caps.h>
#include <span>

#include "ui/obj.h"

namespace ui {

class Canvas : public Obj<Canvas> {
 public:
  enum ColorMode : uint8_t {
    NORMAL,               // RGB565
    TRANSPARENT,          // RGB565A8 (RGB565 color + 8-bit alpha)
    GRAYSCALE,            // L8
    MATCH_DISPLAY_16_BIT  // Use the same color format as the display (e.g., RGB565_SWAPPED)
  };
  // rgb565 colors that can be memset.
  static constexpr uint8_t VERY_DARK_CHARCOAL = 0x18;  // A slightly blue-tinted slate charcoal.
  static constexpr uint8_t SLATE_GREY = 0x21;  // A muted, slightly greenish-slate dark gray.
  static constexpr uint8_t STEEL_GREY = 0x31;  // A solid, mid-dark steel gray profile.
  class Layer {
   public:
    Layer(Canvas* c) : canvas(c) { lv_canvas_init_layer(canvas->lv_obj(), &lv_layer); }
    ~Layer() { lv_canvas_finish_layer(canvas->lv_obj(), &lv_layer); }

    void draw_arc(const lv_draw_arc_dsc_t& arc_dsc) { lv_draw_arc(&lv_layer, &arc_dsc); }
    void draw_line(const lv_draw_line_dsc_t& line_dsc) { lv_draw_line(&lv_layer, &line_dsc); }

    Canvas* canvas;
    lv_layer_t lv_layer;
  };

  Canvas() = default;
  Canvas(const Canvas&) = delete;
  Canvas& operator=(const Canvas&) = delete;
  Canvas(Canvas&&) = delete;
  Canvas& operator=(Canvas&&) = delete;

  Canvas& emplace(lv_obj_t* parent);
  Canvas& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  lv_obj_t* parent() const { return lv_obj_get_parent(lv_obj()); }
  int32_t width() const { return width_; }
  int32_t height() const { return height_; }

  Canvas& color(uint32_t hex) {
    fill_color_ = lv_color_hex(hex);
    return *this;
  }
  void init(int32_t width, int32_t height, ColorMode mode = NORMAL,
            uint32_t caps = MALLOC_CAP_SPIRAM);
  struct SavedPixel {
    uint32_t index;
    uint16_t color;
  };

  void clear();
  void fast_clear(uint8_t rgb565rgb565orl8);
  void fast_fill_rect_16(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
  void fast_clear_circle_16(int32_t cx, int32_t cy, int32_t radius);
  void invalidate() { lv_obj_invalidate(lv_obj()); }

  // Fast, integer-only line drawing directly into an L8 canvas buffer
  void fast_draw_hairline_l8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t color);
  void fast_draw_line_l8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness,
                         uint8_t color);
  void fast_draw_hairline_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color);
  void fast_draw_line_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness,
                         uint16_t color);
  size_t fast_draw_line_16_saving(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness,
                                  uint16_t color, std::span<SavedPixel> saved);
  void restore_pixels_16(std::span<const SavedPixel> saved);

 private:
  size_t buffer_size_ = 0;
  uint8_t* canvas_buffer_ = nullptr;
  int32_t width_ = 0;
  int32_t height_ = 0;
  lv_color_t fill_color_ = lv_color_hex(0x000000);
  ColorMode mode_ = NORMAL;
};

}  // namespace ui
