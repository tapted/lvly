#pragma once

#include <lvgl.h>
#include <span>

#include "lvly/obj.h"

#if LV_USE_CHART

namespace lvly {

class ChartSeries {
 public:
  ChartSeries() = default;
  ChartSeries(lv_obj_t* chart, lv_chart_series_t* ser) : chart_(chart), ser_(ser) {}

  explicit operator bool() const { return chart_ != nullptr && ser_ != nullptr; }
  lv_chart_series_t* get() const { return ser_; }

  ChartSeries& set_next(int32_t value) {
    lv_chart_set_next_value(chart_, ser_, value);
    return *this;
  }
  ChartSeries& set_all(int32_t value) {
    lv_chart_set_all_values(chart_, ser_, value);
    return *this;
  }
  ChartSeries& set_value_by_id(uint32_t id, int32_t value) {
    lv_chart_set_series_value_by_id(chart_, ser_, id, value);
    return *this;
  }
  ChartSeries& set_values(std::span<const int32_t> values) {
    lv_chart_set_series_values(chart_, ser_, values.data(), values.size());
    return *this;
  }
  ChartSeries& color(Color c) {
    lv_chart_set_series_color(chart_, ser_, c.value);
    return *this;
  }
  ChartSeries& hidden(bool hide = true) {
    lv_chart_hide_series(chart_, ser_, hide);
    return *this;
  }

 private:
  lv_obj_t* chart_ = nullptr;
  lv_chart_series_t* ser_ = nullptr;
};

class Chart : public Obj {
 public:
  Chart() = default;

  static Chart create(lv_obj_t* parent) {
    Chart c;
    c.emplace(parent);
    return c;
  }
  static Chart create(const Obj& parent) { return create(parent.get_lv_obj()); }

  Chart& emplace(lv_obj_t* parent) {
    set_lv_obj(lv_chart_create(parent));
    return *this;
  }
  Chart& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  Chart& type(lv_chart_type_t t) {
    lv_chart_set_type(lv_obj(), t);
    return *this;
  }
  lv_chart_type_t get_type() const { return lv_chart_get_type(lv_obj()); }

  Chart& update_mode(lv_chart_update_mode_t mode) {
    lv_chart_set_update_mode(lv_obj(), mode);
    return *this;
  }

  Chart& point_count(uint32_t count) {
    lv_chart_set_point_count(lv_obj(), count);
    return *this;
  }
  uint32_t get_point_count() const { return lv_chart_get_point_count(lv_obj()); }

  Chart& range(lv_chart_axis_t axis, int32_t min, int32_t max) {
    lv_chart_set_axis_range(lv_obj(), axis, min, max);
    return *this;
  }

  Chart& div_line_count(uint32_t hdiv, uint32_t vdiv) {
    lv_chart_set_div_line_count(lv_obj(), hdiv, vdiv);
    return *this;
  }

  Chart& line_width(int32_t width, lv_style_selector_t selector = LV_PART_ITEMS) {
    lv_obj_set_style_line_width(lv_obj(), width, selector);
    return *this;
  }

  Chart& indicator_size(int32_t sz) {
    lv_obj_set_style_size(lv_obj(), sz, sz, LV_PART_INDICATOR);
    return *this;
  }

  ChartSeries add_series(Color color, lv_chart_axis_t axis = LV_CHART_AXIS_PRIMARY_Y) {
    return ChartSeries{lv_obj(), lv_chart_add_series(lv_obj(), color.value, axis)};
  }

  void refresh() { lv_chart_refresh(lv_obj()); }
};

static_assert(sizeof(Chart) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_CHART
