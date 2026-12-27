#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#define LVLY_HAS_ESP_HEAP_CAPS 1
#else
#define LVLY_HAS_ESP_HEAP_CAPS 0
#endif

#include "lvly/obj.h"

#if LV_USE_CANVAS

namespace lvly {

class Canvas : public Obj {
 public:
  enum ColorMode : uint8_t {
    NORMAL,               // RGB565
    TRANSPARENT,          // RGB565A8 (RGB565 color + 8-bit alpha)
    GRAYSCALE,            // L8
    MATCH_DISPLAY_16_BIT  // Use the same color format as the display (e.g., RGB565_SWAPPED)
  };
  // rgb565 colors that can be memset.
  static constexpr uint8_t VERY_DARK_CHARCOAL = 0x18;
  static constexpr uint8_t SLATE_GREY = 0x21;
  static constexpr uint8_t STEEL_GREY = 0x31;

  class Layer {
   public:
    explicit Layer(Canvas* c) : canvas(c) { lv_canvas_init_layer(canvas->lv_obj(), &lv_layer); }
    explicit Layer(Canvas& c) : Layer(&c) {}
    ~Layer() { lv_canvas_finish_layer(canvas->lv_obj(), &lv_layer); }

    void draw_arc(const lv_draw_arc_dsc_t& arc_dsc) { lv_draw_arc(&lv_layer, &arc_dsc); }
    void draw_line(const lv_draw_line_dsc_t& line_dsc) { lv_draw_line(&lv_layer, &line_dsc); }
    void draw_rect(const lv_draw_rect_dsc_t& rect_dsc, const lv_area_t& coords) {
      lv_draw_rect(&lv_layer, &rect_dsc, &coords);
    }
    void draw_label(const lv_draw_label_dsc_t& label_dsc, const lv_area_t& coords) {
      lv_draw_label(&lv_layer, &label_dsc, &coords);
    }

    Canvas* canvas;
    lv_layer_t lv_layer;
  };

  Canvas() = default;
  Canvas(const Canvas&) = delete;
  Canvas& operator=(const Canvas&) = delete;
  Canvas(Canvas&&) = delete;
  Canvas& operator=(Canvas&&) = delete;

  Canvas& emplace(lv_obj_t* parent);
  Canvas& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  using Obj::height;
  using Obj::width;

  lv_obj_t* parent() const { return lv_obj_get_parent(lv_obj()); }
  int32_t width() const { return width_; }
  int32_t height() const { return height_; }

  Canvas& color(Color c) {
    fill_color_ = c.value;
    return *this;
  }

#if LVLY_HAS_ESP_HEAP_CAPS
  static constexpr uint32_t kDefaultAllocCaps = MALLOC_CAP_SPIRAM;
#else
  static constexpr uint32_t kDefaultAllocCaps = 0;
#endif
  void init(int32_t width, int32_t height, ColorMode mode = NORMAL,
            uint32_t caps = kDefaultAllocCaps);

  struct SavedPixel {
    uint32_t index;
    uint16_t color;
  };

  void fill_bg(Color c, Opa opa = LV_OPA_COVER) { lv_canvas_fill_bg(lv_obj(), c.value, opa.value); }
  void clear();
  void fast_clear(uint8_t rgb565rgb565orl8);
  void fast_fill_rect_16(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
  void fast_clear_circle_16(int32_t cx, int32_t cy, int32_t radius);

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

}  // namespace lvly

#endif  // LV_USE_CANVAS
