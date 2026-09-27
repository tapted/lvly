#pragma once

#include <algorithm>
#include <format>
#include <iterator>
#include <string>
#include <vector>

#include "lvgl_wrapper.h"
#include "ui/obj.h"

namespace ui {

enum class TableWrapMode { Standard, ColumnReverseWrap };

class Table : public Obj<Table, EventObjBase> {
 public:
  explicit Table(lv_obj_t* parent);
  explicit Table(ObjBase* parent) : Table(parent->get_lv_obj()) {}
  ~Table() override = default;

  Table& wrap_mode(TableWrapMode mode, uint16_t max_rows_per_col = 0) {
    mode_ = mode;
    max_rows_ = max_rows_per_col;
    return *this;
  }

  Table& col_width(uint16_t col_id, lv_coord_t width) {
    // Expand our cache if they are targeting a column we don't know about yet
    if (col_id >= col_widths_.size()) {
      col_widths_.resize(col_id + 1, 0);
    }
    col_widths_[col_id] = width;

    lv_table_set_col_width(lv_obj(), col_id, width);
    return *this;
  }
  Table& col_widths(std::initializer_list<lv_coord_t> widths) {
    col_widths_ = widths;  // Copy the list into our member vector

    uint16_t col = 0;
    for (auto width : col_widths_) {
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

  // 2. The Format Wrapper: Forwards a std::format lambda to the engine
  template <typename Range, typename ItemType = typename Range::value_type>
  Table& data(const Range& items, std::format_string<ItemType> format_str) {
    return data_mapped(items,
                       [format_str](const auto& item) { return std::format(format_str, item); });
  }

  template <typename Range>
  Table& data(const Range& items) {
    return data(items, "{}");
  }

 private:
  Table& set_cell_strings(const std::vector<std::string>& cells);

  TableWrapMode mode_ = TableWrapMode::Standard;
  uint16_t max_rows_ = 0;
  std::vector<lv_coord_t> col_widths_;
};

}  // namespace ui