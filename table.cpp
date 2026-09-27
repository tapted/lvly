#include "ui/table.h"

namespace ui {

Table::Table(lv_obj_t* parent) : Obj(lv_table_create(parent)) {
  // Dark-mode styling inspired by the LVGL demo, but with a more modern color palette and tighter
  // spacing.
  lv_obj_set_style_bg_opa(lv_obj(), LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(lv_obj(), 0, LV_PART_MAIN);

  lv_obj_set_style_pad_top(lv_obj(), 10, LV_PART_ITEMS);
  lv_obj_set_style_pad_bottom(lv_obj(), 10, LV_PART_ITEMS);
  lv_obj_set_style_pad_left(lv_obj(), 5, LV_PART_ITEMS);
  lv_obj_set_style_pad_right(lv_obj(), 5, LV_PART_ITEMS);

  lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(0x333333), LV_PART_ITEMS);
  lv_obj_set_style_bg_opa(lv_obj(), LV_OPA_100, LV_PART_ITEMS);
  lv_obj_set_style_text_color(lv_obj(), lv_color_hex(0xFFFFFF), LV_PART_ITEMS);
  lv_obj_set_style_border_width(lv_obj(), 0, LV_PART_ITEMS);

  // Center the text inside the cells
  lv_obj_set_style_text_align(lv_obj(), LV_TEXT_ALIGN_CENTER, LV_PART_ITEMS);

  lv_obj_set_style_pad_row(lv_obj(), 4, LV_PART_MAIN);
  lv_obj_set_style_pad_column(lv_obj(), 4, LV_PART_MAIN);
  lv_obj_set_style_radius(lv_obj(), 4, LV_PART_ITEMS);

  // Start with 1 column, but don't hardcode the width here.
  lv_table_set_column_count(lv_obj(), 1);

  // Force the table to only be exactly as wide/tall as its contents
  // lv_obj_set_size(lv_obj(), LV_SIZE_CONTENT, LV_SIZE_CONTENT);
}

Table& Table::set_cell_strings(const std::vector<std::string>& cells) {
  const uint32_t total_items = static_cast<uint32_t>(cells.size());

  if (total_items == 0) {
    lv_table_set_row_count(lv_obj(), 0);
    return *this;
  }

  // Note: Even though it's called ColumnReverseWrap, we're now just
  // doing standard column-major wrapping to keep the empty cells at the bottom!
  if (mode_ == TableWrapMode::ColumnReverseWrap && max_rows_ > 0) {
    uint32_t cols = (total_items + max_rows_ - 1) / max_rows_;
    uint32_t actual_rows = (total_items + cols - 1) / cols;

    lv_table_set_column_count(lv_obj(), cols);
    lv_table_set_row_count(lv_obj(), actual_rows);

    // Enforce cached column widths
    if (!col_widths_.empty()) {
      for (uint32_t c = 0; c < cols; ++c) {
        lv_coord_t target_width = (c < col_widths_.size()) ? col_widths_[c] : col_widths_[0];
        if (target_width > 0) {
          lv_table_set_column_width(lv_obj(), c, target_width);
        }
      }
    }

    uint32_t i = 0;
    for (const auto& str : cells) {
      uint32_t col = i / actual_rows;
      // THE FIX: Standard top-down filling
      uint32_t row = i % actual_rows;

      lv_table_set_cell_value(lv_obj(), row, col, str.c_str());
      i++;
    }

    // Clear remaining cells at the bottom of the final column
    while (i % actual_rows != 0) {
      uint32_t col = i / actual_rows;
      uint32_t row = i % actual_rows;
      lv_table_set_cell_value(lv_obj(), row, col, "");
      i++;
    }
  }

  return *this;
}
}  // namespace ui