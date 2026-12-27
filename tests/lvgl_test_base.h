#pragma once

#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <lvgl.h>

// Lightweight headless LVGL test fixture (no SDL2 or display server required).
class LvglTestBase : public ::testing::Test {
 public:
  static constexpr int32_t kScreenW = 360;
  static constexpr int32_t kScreenH = 360;

  static void SetUpTestSuite() {
    if (!lv_is_initialized()) {
      lv_init();
    }
    if (!lv_display_get_default()) {
      lv_display_t* disp = lv_display_create(kScreenW, kScreenH);
      lv_display_set_flush_cb(disp, [](lv_display_t* d, const lv_area_t*, uint8_t*) {
        lv_display_flush_ready(d);
      });
      static std::array<uint16_t, kScreenW * 20> draw_buf{};
      lv_display_set_buffers(disp, draw_buf.data(), nullptr, sizeof(draw_buf),
                             LV_DISPLAY_RENDER_MODE_PARTIAL);
    }
  }
};
