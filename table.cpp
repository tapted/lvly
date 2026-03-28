#include "ui/table.h"

namespace ui {

Table::Table(lv_obj_t* parent) : Obj(lv_table_create(parent)) {
  // Dark-mode styling inspired by the LVGL demo, but with a more modern color palette and tighter
  // spacing.
  lv_obj_set_style_bg_opa(lv_obj_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(lv_obj_, 0, LV_PART_MAIN);

  lv_obj_set_style_pad_all(lv_obj_, 5, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(lv_obj_, lv_color_hex(0x333333), LV_PART_ITEMS);
  lv_obj_set_style_bg_opa(lv_obj_, LV_OPA_100, LV_PART_ITEMS);
  lv_obj_set_style_text_color(lv_obj_, lv_color_hex(0xFFFFFF), LV_PART_ITEMS);
  lv_obj_set_style_border_width(lv_obj_, 0, LV_PART_ITEMS);

  // Center the text inside the cells
  lv_obj_set_style_text_align(lv_obj_, LV_TEXT_ALIGN_CENTER, LV_PART_ITEMS);

  lv_obj_set_style_pad_row(lv_obj_, 2, LV_PART_MAIN);
  lv_obj_set_style_pad_column(lv_obj_, 2, LV_PART_MAIN);
  lv_obj_set_style_radius(lv_obj_, 4, LV_PART_ITEMS);

  // Start with 1 column, but don't hardcode the width here.
  lv_table_set_col_cnt(lv_obj_, 1);

  // Force the table to only be exactly as wide/tall as its contents
  // lv_obj_set_size(lv_obj_, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
}

Table& Table::set_cell_strings(const std::vector<std::string>& cells) {
  uint16_t total_items = cells.size();

  if (total_items == 0) {
    lv_table_set_row_cnt(lv_obj_, 0);
    return *this;
  }

  // Note: Even though it's called ColumnReverseWrap, we're now just
  // doing standard column-major wrapping to keep the empty cells at the bottom!
  if (mode_ == TableWrapMode::ColumnReverseWrap && max_rows_ > 0) {
    uint16_t cols = (total_items + max_rows_ - 1) / max_rows_;
    uint16_t actual_rows = (total_items + cols - 1) / cols;

    lv_table_set_col_cnt(lv_obj_, cols);
    lv_table_set_row_cnt(lv_obj_, actual_rows);

    // Enforce cached column widths
    if (!col_widths_.empty()) {
      for (size_t c = 0; c < cols; ++c) {
        lv_coord_t target_width = (c < col_widths_.size()) ? col_widths_[c] : col_widths_[0];
        if (target_width > 0) {
          lv_table_set_col_width(lv_obj_, c, target_width);
        }
      }
    }

    uint16_t i = 0;
    for (const auto& str : cells) {
      uint16_t col = i / actual_rows;
      // THE FIX: Standard top-down filling
      uint16_t row = i % actual_rows;

      lv_table_set_cell_value(lv_obj_, row, col, str.c_str());
      i++;
    }

    // Clear remaining cells at the bottom of the final column
    while (i % actual_rows != 0) {
      uint16_t col = i / actual_rows;
      uint16_t row = i % actual_rows;
      lv_table_set_cell_value(lv_obj_, row, col, "");
      i++;
    }
  }

  return *this;
}
}  // namespace ui