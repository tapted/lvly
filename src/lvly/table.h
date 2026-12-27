#pragma once

#include <algorithm>
#include <array>
#include <iterator>
#include <lvgl.h>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "lvly/fmt.h"
#include "lvly/obj.h"

#if LV_USE_TABLE

namespace lvly {

enum class TableWrapMode : uint8_t { Standard, ColumnReverseWrap };

class Table : public Obj {
 public:
  Table() = default;
  Table(const Table&) = delete;
  Table& operator=(const Table&) = delete;
  Table(Table&&) = delete;
  Table& operator=(Table&&) = delete;

  Table& emplace(lv_obj_t* parent);
  Table& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Table& wrap_mode(TableWrapMode mode, uint16_t max_rows_per_col = 0) {
    mode_ = mode;
    max_rows_ = max_rows_per_col;
    return *this;
  }

  Table& row_count(uint32_t rows) {
    lv_table_set_row_count(lv_obj(), rows);
    return *this;
  }
  uint32_t get_row_count() const { return lv_table_get_row_count(lv_obj()); }

  Table& col_count(uint32_t cols) {
    lv_table_set_column_count(lv_obj(), cols);
    return *this;
  }
  uint32_t get_col_count() const { return lv_table_get_column_count(lv_obj()); }

  Table& col_width(uint16_t col_id, int32_t width) {
    if (col_id < MAX_CACHED_COLS) {
      col_widths_[col_id] = width;
      if (col_id >= col_width_count_) {
        col_width_count_ = static_cast<uint8_t>(col_id + 1);
      }
    }
    lv_table_set_column_width(lv_obj(), col_id, width);
    return *this;
  }

  Table& col_widths(std::initializer_list<int32_t> widths) {
    col_width_count_ = 0;
    uint16_t col = 0;
    for (auto width : widths) {
      if (col < MAX_CACHED_COLS) {
        col_widths_[col] = width;
        col_width_count_ = static_cast<uint8_t>(col + 1);
      }
      lv_table_set_column_width(lv_obj(), col++, width);
    }
    return *this;
  }

  Table& cell_value(uint32_t row, uint32_t col, const char* text) {
    lv_table_set_cell_value(lv_obj(), row, col, text);
    return *this;
  }
  const char* get_cell_value(uint32_t row, uint32_t col) const {
    return lv_table_get_cell_value(lv_obj(), row, col);
  }

  Table& set_cell_ctrl(uint32_t row, uint32_t col, lv_table_cell_ctrl_t ctrl) {
    lv_table_set_cell_ctrl(lv_obj(), row, col, ctrl);
    return *this;
  }
  Table& clear_cell_ctrl(uint32_t row, uint32_t col, lv_table_cell_ctrl_t ctrl) {
    lv_table_clear_cell_ctrl(lv_obj(), row, col, ctrl);
    return *this;
  }

  std::optional<std::pair<uint32_t, uint32_t>> selected_cell() const {
    uint32_t row = LV_TABLE_CELL_NONE;
    uint32_t col = LV_TABLE_CELL_NONE;
    lv_table_get_selected_cell(lv_obj(), &row, &col);
    if (row == LV_TABLE_CELL_NONE || col == LV_TABLE_CELL_NONE) {
      return std::nullopt;
    }
    return std::pair{row, col};
  }

  Table& cell_padding(int32_t vertical, int32_t horizontal) {
    return pad({.hor = horizontal, .ver = vertical}, LV_PART_ITEMS);
  }

  template <NullableEventCallback F>
  Table& on_value_changed(F&& cb) {
    remove_event(value_changed_dsc_);
    value_changed_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

  template <typename Range, typename Mapper>
  Table& data_mapped(const Range& items, Mapper mapper) {
    std::vector<std::string> strings;
    auto begin = std::begin(items), end = std::end(items);
    strings.reserve(static_cast<size_t>(std::distance(begin, end)));
    std::transform(begin, end, std::back_inserter(strings), mapper);
    return set_cell_strings(strings);
  }

  // Formats each item with a printf-style format string (e.g. "#%d", "$%.2f", "[%s]").
  template <typename Range>
  Table& data(const Range& items, const char* printf_fmt) {
    return data_mapped(
        items, [printf_fmt](const auto& item) { return fmt::format_value(printf_fmt, item); });
  }

  // Formats each item using lvly::fmt::to_string (zero-locale std::to_chars for integers).
  template <typename Range>
  Table& data(const Range& items) {
    return data_mapped(items, [](const auto& item) { return fmt::to_string(item); });
  }

 private:
  Table& set_cell_strings(const std::vector<std::string>& cells);

  static constexpr size_t MAX_CACHED_COLS = 4;

  TableWrapMode mode_ = TableWrapMode::Standard;
  uint8_t col_width_count_ = 0;
  uint16_t max_rows_ = 0;
  std::array<int32_t, MAX_CACHED_COLS> col_widths_{};
  lv_event_dsc_t* value_changed_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_TABLE
