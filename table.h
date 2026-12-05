#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

#include "lvgl_wrapper.h"
#include "ui/obj.h"

namespace ui {

enum class TableWrapMode : uint8_t { Standard, ColumnReverseWrap };

class Table : public Obj<Table> {
 public:
  static constexpr size_t MAX_CACHED_COLS = 4;

  Table() = default;
  Table(const Table&) = delete;
  Table& operator=(const Table&) = delete;
  Table(Table&&) = delete;
  Table& operator=(Table&&) = delete;

  Table& emplace(lv_obj_t* parent);
  Table& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  Table& wrap_mode(TableWrapMode mode, uint16_t max_rows_per_col = 0) {
    mode_ = mode;
    max_rows_ = max_rows_per_col;
    return *this;
  }

  Table& col_width(uint16_t col_id, lv_coord_t width) {
    if (col_id < MAX_CACHED_COLS) {
      if (col_id >= col_width_count_) {
        for (size_t i = col_width_count_; i < col_id; ++i) col_widths_[i] = 0;
        col_width_count_ = static_cast<uint8_t>(col_id + 1);
      }
      col_widths_[col_id] = width;
    }

    lv_table_set_col_width(lv_obj(), col_id, width);
    return *this;
  }

  Table& col_widths(std::initializer_list<lv_coord_t> widths) {
    col_width_count_ = 0;
    uint16_t col = 0;
    for (auto width : widths) {
      if (col < MAX_CACHED_COLS) {
        col_widths_[col] = width;
        col_width_count_ = static_cast<uint8_t>(col + 1);
      }
      lv_table_set_col_width(lv_obj(), col++, width);
    }
    return *this;
  }

  Table& cell_padding(lv_coord_t vertical, lv_coord_t horizontal) {
    lv_obj_set_style_pad_top(lv_obj(), vertical, LV_PART_ITEMS);
    lv_obj_set_style_pad_bottom(lv_obj(), vertical, LV_PART_ITEMS);
    lv_obj_set_style_pad_left(lv_obj(), horizontal, LV_PART_ITEMS);
    lv_obj_set_style_pad_right(lv_obj(), horizontal, LV_PART_ITEMS);
    return *this;
  }

  // Accepts a lambda that dictates exactly how to stringify each item
  template <typename Range, typename Mapper>
  Table& data_mapped(const Range& items, Mapper mapper) {
    std::vector<std::string> strings;
    auto begin = std::begin(items), end = std::end(items);
    strings.reserve(static_cast<size_t>(std::distance(begin, end)));
    std::transform(begin, end, std::back_inserter(strings), mapper);
    return set_cell_strings(strings);
  }

 private:
  Table& set_cell_strings(const std::vector<std::string>& cells);

  std::array<lv_coord_t, MAX_CACHED_COLS> col_widths_{};
  uint16_t max_rows_ = 0;
  TableWrapMode mode_ = TableWrapMode::Standard;
  uint8_t col_width_count_ = 0;
};

}  // namespace ui
