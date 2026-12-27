#pragma once

#include <climits>
#include <cstdint>
#include <lvgl.h>
#include <optional>

namespace lvly {

inline constexpr int32_t UNSET = INT32_MIN;
inline constexpr int32_t Content = LV_SIZE_CONTENT;
inline constexpr int32_t Full = LV_PCT(100);

constexpr int32_t pct(int32_t value) {
  return LV_PCT(value);
}

namespace literals {
constexpr int32_t operator""_pct(unsigned long long value) {
  return LV_PCT(static_cast<int32_t>(value));
}
}  // namespace literals

struct Color {
  lv_color_t value;

  constexpr Color(lv_color_t c) : value(c) {}
  Color(uint32_t hex) : value(lv_color_hex(hex)) {}

  constexpr operator lv_color_t() const { return value; }
};

struct Opa {
  lv_opa_t value;

  constexpr Opa(lv_opa_t o) : value(o) {}
  constexpr Opa(int o) : value(static_cast<lv_opa_t>(o)) {}
  constexpr Opa(float f) : value(static_cast<lv_opa_t>(f * 255.0f)) {}
  constexpr Opa(double d) : value(static_cast<lv_opa_t>(d * 255.0)) {}

  constexpr operator lv_opa_t() const { return value; }
};

enum class Align {
  Default = LV_ALIGN_DEFAULT,
  TopLeft = LV_ALIGN_TOP_LEFT,
  TopMid = LV_ALIGN_TOP_MID,
  TopRight = LV_ALIGN_TOP_RIGHT,
  BottomLeft = LV_ALIGN_BOTTOM_LEFT,
  BottomMid = LV_ALIGN_BOTTOM_MID,
  BottomRight = LV_ALIGN_BOTTOM_RIGHT,
  LeftMid = LV_ALIGN_LEFT_MID,
  RightMid = LV_ALIGN_RIGHT_MID,
  Center = LV_ALIGN_CENTER,

  OutTopLeft = LV_ALIGN_OUT_TOP_LEFT,
  OutTopMid = LV_ALIGN_OUT_TOP_MID,
  OutTopRight = LV_ALIGN_OUT_TOP_RIGHT,
  OutBottomLeft = LV_ALIGN_OUT_BOTTOM_LEFT,
  OutBottomMid = LV_ALIGN_OUT_BOTTOM_MID,
  OutBottomRight = LV_ALIGN_OUT_BOTTOM_RIGHT,
  OutLeftTop = LV_ALIGN_OUT_LEFT_TOP,
  OutLeftMid = LV_ALIGN_OUT_LEFT_MID,
  OutLeftBottom = LV_ALIGN_OUT_LEFT_BOTTOM,
  OutRightTop = LV_ALIGN_OUT_RIGHT_TOP,
  OutRightMid = LV_ALIGN_OUT_RIGHT_MID,
  OutRightBottom = LV_ALIGN_OUT_RIGHT_BOTTOM,
};

enum class FlexFlow {
  Row = LV_FLEX_FLOW_ROW,
  Column = LV_FLEX_FLOW_COLUMN,
  RowWrap = LV_FLEX_FLOW_ROW_WRAP,
  RowReverse = LV_FLEX_FLOW_ROW_REVERSE,
  RowWrapReverse = LV_FLEX_FLOW_ROW_WRAP_REVERSE,
  ColumnWrap = LV_FLEX_FLOW_COLUMN_WRAP,
  ColumnReverse = LV_FLEX_FLOW_COLUMN_REVERSE,
  ColumnWrapReverse = LV_FLEX_FLOW_COLUMN_WRAP_REVERSE,
};

enum class FlexAlign {
  Start = LV_FLEX_ALIGN_START,
  End = LV_FLEX_ALIGN_END,
  Center = LV_FLEX_ALIGN_CENTER,
  SpaceEvenly = LV_FLEX_ALIGN_SPACE_EVENLY,
  SpaceAround = LV_FLEX_ALIGN_SPACE_AROUND,
  SpaceBetween = LV_FLEX_ALIGN_SPACE_BETWEEN,
};

struct Edges {
  int32_t all = UNSET;
  int32_t hor = UNSET;
  int32_t ver = UNSET;
  int32_t top = UNSET;
  int32_t right = UNSET;
  int32_t bottom = UNSET;
  int32_t left = UNSET;
};

struct FlexConfig {
  FlexFlow flow = FlexFlow::Row;
  FlexAlign main = FlexAlign::Start;
  FlexAlign cross = FlexAlign::Start;
  FlexAlign track = FlexAlign::Start;
  int32_t gap = UNSET;
  int32_t row_gap = UNSET;
  int32_t col_gap = UNSET;
};

struct FlexPreset {
  FlexAlign main = FlexAlign::Center;
  FlexAlign cross = FlexAlign::Center;
  FlexAlign track = FlexAlign::Center;
  int32_t gap = UNSET;
  int32_t row_gap = UNSET;
  int32_t col_gap = UNSET;
  bool wrap = false;
  bool reverse = false;
};

struct BorderConfig {
  int32_t width = UNSET;
  std::optional<Color> color = std::nullopt;
  std::optional<Opa> opa = std::nullopt;
  std::optional<lv_border_side_t> side = std::nullopt;
};

struct OutlineConfig {
  int32_t width = UNSET;
  std::optional<Color> color = std::nullopt;
  std::optional<Opa> opa = std::nullopt;
  int32_t pad = UNSET;
};

struct ShadowConfig {
  int32_t width = UNSET;
  std::optional<Color> color = std::nullopt;
  std::optional<Opa> opa = std::nullopt;
  int32_t spread = UNSET;
  int32_t ofs_x = UNSET;
  int32_t ofs_y = UNSET;
};

struct TransformConfig {
  int32_t rotation = UNSET;  // 0.1 degree units (LVGL convention)
  int32_t scale = UNSET;     // 256 = 1.0x (sets both x and y)
  int32_t scale_x = UNSET;
  int32_t scale_y = UNSET;
  int32_t pivot_x = UNSET;
  int32_t pivot_y = UNSET;
  int32_t translate_x = UNSET;
  int32_t translate_y = UNSET;
};

}  // namespace lvly
