#pragma once

#include <initializer_list>
#include <lvgl.h>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <utility>

#include "lvly/callback.h"
#include "lvly/types.h"

namespace lvly {

// Lightweight, non-owning 4-byte handle around an lv_obj_t*.
// LVGL's parent-child tree owns widget deletion; call destroy() explicitly to
// delete a widget (and its children) mid-screen.
// Uses C++23/26 deducing `this` so all derived widgets (including multi-level
// subclasses like Container : Object and NeonArcButton : ArcButton) return
// their exact derived type from every fluent setter.
class Obj {
 public:
  using Size = std::pair<int32_t, int32_t>;
  using Position = std::tuple<Align, int32_t, int32_t>;

  static void hide(std::initializer_list<Obj*> objects);
  static void show(std::initializer_list<Obj*> objects);

  Obj() = default;
  ~Obj() = default;

  // --- Escape hatch & handle lifecycle ---
  lv_obj_t* get_lv_obj() const { return lv_obj_; }
  explicit operator bool() const { return lv_obj_ != nullptr; }

  void delete_all_children() {
    if (lv_obj_) lv_obj_clean(lv_obj_);
  }

  void destroy() {
    if (lv_obj_) {
      lv_obj_delete(lv_obj_);
      lv_obj_ = nullptr;
    }
  }

  // Clear the handle without deleting (e.g. after parent.delete_all_children()).
  void detach() { lv_obj_ = nullptr; }

  // --- Events ---
  template <NullableEventCallback F>
  lv_event_dsc_t* on_event(lv_event_code_t filter, F&& callback) {
    return detail::add_event_cb(lv_obj_, filter, std::forward<F>(callback));
  }

  void remove_event(lv_event_dsc_t* dsc) { detail::remove_event_cb(lv_obj_, dsc); }

  lv_result_t send_event(lv_event_code_t code, void* param = nullptr) {
    return lv_obj_send_event(lv_obj_, code, param);
  }

  // --- Flags & States ---
  template <typename Self>
  Self&& set_state(this Self&& self, lv_state_t state, bool enabled = true) {
    if (enabled) {
      lv_obj_add_state(self.lv_obj_, state);
    } else {
      lv_obj_remove_state(self.lv_obj_, state);
    }
    return std::forward<Self>(self);
  }

  bool has_state(lv_state_t state) const { return lv_obj_has_state(lv_obj_, state); }

  template <typename Self>
  Self&& scrollable(this Self&& self, bool scrollable = true) {
    // If an object is scrollable, it should also be clickable for touch scrolling.
    lv_obj_set_clickable(self.lv_obj_, scrollable);
    lv_obj_set_scrollable(self.lv_obj_, scrollable);
    return std::forward<Self>(self);
  }
  bool is_scrollable() const { return lv_obj_is_scrollable(lv_obj_); }

  template <typename Self>
  Self&& hidden(this Self&& self, bool hidden = true) {
    lv_obj_set_hidden(self.lv_obj_, hidden);
    return std::forward<Self>(self);
  }
  bool is_hidden() const { return lv_obj_is_hidden(lv_obj_); }

  template <typename Self>
  Self&& clickable(this Self&& self, bool clickable = true) {
    lv_obj_set_clickable(self.lv_obj_, clickable);
    return std::forward<Self>(self);
  }
  bool is_clickable() const { return lv_obj_is_clickable(lv_obj_); }

  template <typename Self>
  Self&& disable(this Self&& self, bool disable = true) {
    lv_obj_set_disabled(self.lv_obj_, disable);
    return std::forward<Self>(self);
  }
  bool is_disabled() const { return lv_obj_is_disabled(lv_obj_); }

  template <typename Self>
  Self&& checked(this Self&& self, bool checked = true) {
    lv_obj_set_checked(self.lv_obj_, checked);
    return std::forward<Self>(self);
  }
  bool is_checked() const { return lv_obj_is_checked(lv_obj_); }

  template <typename Self>
  Self&& floating(this Self&& self, bool enabled = true) {
    lv_obj_set_floating(self.lv_obj_, enabled);
    return std::forward<Self>(self);
  }
  bool is_floating() const { return lv_obj_is_floating(lv_obj_); }

  template <typename Self>
  Self&& overflow_visible(this Self&& self, bool enabled = true) {
    lv_obj_set_overflow_visible(self.lv_obj_, enabled);
    return std::forward<Self>(self);
  }
  bool is_overflow_visible() const { return lv_obj_is_overflow_visible(lv_obj_); }

  template <typename Self>
  Self&& press_lock(this Self&& self, bool enabled = true) {
    lv_obj_set_press_lock(self.lv_obj_, enabled);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& adv_hittest(this Self&& self, bool enabled = true) {
    lv_obj_set_adv_hittest(self.lv_obj_, enabled);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& event_bubble(this Self&& self, bool enabled = true) {
    lv_obj_set_event_bubble(self.lv_obj_, enabled);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& ignore_layout(this Self&& self, bool enabled = true) {
    lv_obj_set_ignore_layout(self.lv_obj_, enabled);
    return std::forward<Self>(self);
  }

  // --- Sizing & Positioning (lv_obj_pos.h) ---
  template <typename Self>
  Self&& size(this Self&& self, int32_t w, int32_t h = Content) {
    lv_obj_set_size(self.lv_obj_, w, h);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& width(this Self&& self, int32_t w) {
    lv_obj_set_width(self.lv_obj_, w);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& height(this Self&& self, int32_t h) {
    lv_obj_set_height(self.lv_obj_, h);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& min_size(this Self&& self, int32_t w, int32_t h, lv_style_selector_t selector = 0) {
    if (w != UNSET) lv_obj_set_style_min_width(self.lv_obj_, w, selector);
    if (h != UNSET) lv_obj_set_style_min_height(self.lv_obj_, h, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& max_size(this Self&& self, int32_t w, int32_t h, lv_style_selector_t selector = 0) {
    if (w != UNSET) lv_obj_set_style_max_width(self.lv_obj_, w, selector);
    if (h != UNSET) lv_obj_set_style_max_height(self.lv_obj_, h, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& fill_parent(this Self&& self) {
    lv_obj_set_size(self.lv_obj_, Full, Full);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& pos(this Self&& self, int32_t x, int32_t y) {
    lv_obj_set_pos(self.lv_obj_, x, y);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& pos(this Self&& self, Align align, int32_t x_offset = 0, int32_t y_offset = 0) {
    lv_obj_align(self.lv_obj_, to_lv_align(align), x_offset, y_offset);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& align_to(this Self&& self, const Obj& base, Align align, int32_t x_offset = 0,
                  int32_t y_offset = 0) {
    lv_obj_align_to(self.lv_obj_, base.get_lv_obj(), to_lv_align(align), x_offset, y_offset);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& center(this Self&& self) {
    lv_obj_center(self.lv_obj_);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& ext_click_area(this Self&& self, int32_t px) {
    lv_obj_set_ext_click_area(self.lv_obj_, px);
    return std::forward<Self>(self);
  }

  void update_layout() const { lv_obj_update_layout(lv_obj_); }
  void invalidate() const { lv_obj_invalidate(lv_obj_); }

  int32_t get_x() const { return lv_obj_get_x(lv_obj_); }
  int32_t get_y() const { return lv_obj_get_y(lv_obj_); }
  int32_t get_width() const { return lv_obj_get_width(lv_obj_); }
  int32_t get_height() const { return lv_obj_get_height(lv_obj_); }
  int32_t get_content_width() const { return lv_obj_get_content_width(lv_obj_); }
  int32_t get_content_height() const { return lv_obj_get_content_height(lv_obj_); }
  lv_area_t get_coords() const {
    lv_area_t coords;
    lv_obj_get_coords(lv_obj_, &coords);
    return coords;
  }
  bool is_visible() const { return lv_obj_is_visible(lv_obj_); }

  // --- Layout & Flexbox (lv_flex.h) ---
  template <typename Self>
  Self&& layout(this Self&& self, uint32_t layout_id) {
    lv_obj_set_layout(self.lv_obj_, layout_id);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& flex(this Self&& self, FlexConfig cfg) {
    lv_obj_set_flex_flow(self.lv_obj_, static_cast<lv_flex_flow_t>(cfg.flow));
    lv_obj_set_flex_align(self.lv_obj_, static_cast<lv_flex_align_t>(cfg.main),
                          static_cast<lv_flex_align_t>(cfg.cross),
                          static_cast<lv_flex_align_t>(cfg.track));
    if (cfg.gap != UNSET) lv_obj_set_style_pad_gap(self.lv_obj_, cfg.gap, 0);
    if (cfg.row_gap != UNSET) lv_obj_set_style_pad_row(self.lv_obj_, cfg.row_gap, 0);
    if (cfg.col_gap != UNSET) lv_obj_set_style_pad_column(self.lv_obj_, cfg.col_gap, 0);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& flex_row(this Self&& self, FlexPreset cfg = {}) {
    uint32_t flow = LV_FLEX_FLOW_ROW;
    if (cfg.wrap) flow |= LV_FLEX_WRAP;
    if (cfg.reverse) flow |= LV_FLEX_REVERSE;
    return std::forward<Self>(self).flex({
        .flow = static_cast<FlexFlow>(flow),
        .main = cfg.main,
        .cross = cfg.cross,
        .track = cfg.track,
        .gap = cfg.gap,
        .row_gap = cfg.row_gap,
        .col_gap = cfg.col_gap,
    });
  }

  template <typename Self>
  Self&& flex_column(this Self&& self, FlexPreset cfg = {}) {
    uint32_t flow = LV_FLEX_FLOW_COLUMN;
    if (cfg.wrap) flow |= LV_FLEX_WRAP;
    if (cfg.reverse) flow |= LV_FLEX_REVERSE;
    return std::forward<Self>(self).flex({
        .flow = static_cast<FlexFlow>(flow),
        .main = cfg.main,
        .cross = cfg.cross,
        .track = cfg.track,
        .gap = cfg.gap,
        .row_gap = cfg.row_gap,
        .col_gap = cfg.col_gap,
    });
  }

  template <typename Self>
  Self&& flex_grow(this Self&& self, uint8_t grow) {
    lv_obj_set_flex_grow(self.lv_obj_, grow);
    return std::forward<Self>(self);
  }

  // --- Object Tree (lv_obj_tree.h) ---
  template <typename Self>
  Self&& move_foreground(this Self&& self) {
    lv_obj_move_foreground(self.lv_obj_);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& move_background(this Self&& self) {
    lv_obj_move_background(self.lv_obj_);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& move_to_index(this Self&& self, int32_t index) {
    lv_obj_move_to_index(self.lv_obj_, index);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& reparent(this Self&& self, lv_obj_t* new_parent) {
    lv_obj_set_parent(self.lv_obj_, new_parent);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& reparent(this Self&& self, const Obj& new_parent) {
    lv_obj_set_parent(self.lv_obj_, new_parent.get_lv_obj());
    return std::forward<Self>(self);
  }

  lv_obj_t* get_parent() const { return lv_obj_get_parent(lv_obj_); }
  uint32_t child_count() const { return lv_obj_get_child_count(lv_obj_); }

  std::ranges::random_access_range auto children() const {
    const lv_obj_t* obj = lv_obj_;
    uint32_t count = lv_obj_get_child_count(obj);
    return std::views::iota(0u, count) |
           std::views::transform([obj](uint32_t i) { return lv_obj_get_child(obj, i); });
  }

  // --- Scrolling (lv_obj_scroll.h) ---
  template <typename Self>
  Self&& scrollbar_mode(this Self&& self, lv_scrollbar_mode_t mode) {
    lv_obj_set_scrollbar_mode(self.lv_obj_, mode);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& scroll_dir(this Self&& self, lv_dir_t dir) {
    lv_obj_set_scroll_dir(self.lv_obj_, dir);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& scroll_snap_x(this Self&& self, lv_scroll_snap_t snap) {
    lv_obj_set_scroll_snap_x(self.lv_obj_, snap);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& scroll_snap_y(this Self&& self, lv_scroll_snap_t snap) {
    lv_obj_set_scroll_snap_y(self.lv_obj_, snap);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& scroll_to(this Self&& self, int32_t x, int32_t y, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_obj_scroll_to(self.lv_obj_, x, y, anim);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& scroll_to_view(this Self&& self, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_obj_scroll_to_view(self.lv_obj_, anim);
    return std::forward<Self>(self);
  }

  // --- Style Objects (lv_obj_style.h) ---
  template <typename Self>
  Self&& add_style(this Self&& self, const lv_style_t* style, lv_style_selector_t selector = 0) {
    lv_obj_add_style(self.lv_obj_, style, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& remove_style(this Self&& self, const lv_style_t* style = nullptr,
                      lv_style_selector_t selector =
                          static_cast<lv_style_selector_t>(LV_PART_ANY) |
                          static_cast<lv_style_selector_t>(LV_STATE_ANY)) {
    lv_obj_remove_style(self.lv_obj_, style, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& remove_style_all(this Self&& self) {
    lv_obj_remove_style_all(self.lv_obj_);
    return std::forward<Self>(self);
  }

  // --- Common Single-Property Style Setters ---
  template <typename Self>
  Self&& radius(this Self&& self, int32_t radius = LV_RADIUS_CIRCLE,
                lv_style_selector_t selector = 0) {
    lv_obj_set_style_radius(self.lv_obj_, radius, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& clip_corner(this Self&& self, bool clip = true, lv_style_selector_t selector = 0) {
    lv_obj_set_style_clip_corner(self.lv_obj_, clip, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& opa(this Self&& self, Opa opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_opa(self.lv_obj_, opa.value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& bg_color(this Self&& self, Color color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_color(self.lv_obj_, color.value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& bg_opa(this Self&& self, Opa opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_opa(self.lv_obj_, opa.value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& bg_grad(this Self&& self, Color grad_color, lv_grad_dir_t dir = LV_GRAD_DIR_VER,
                 lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_grad_color(self.lv_obj_, grad_color.value, selector);
    lv_obj_set_style_bg_grad_dir(self.lv_obj_, dir, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& bg_image(this Self&& self, const void* src, lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_image_src(self.lv_obj_, src, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& text_color(this Self&& self, Color color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_color(self.lv_obj_, color.value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& text_opa(this Self&& self, Opa opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_opa(self.lv_obj_, opa.value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& text_font(this Self&& self, const lv_font_t* font, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_font(self.lv_obj_, font, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& text_align(this Self&& self, Align align = Align::Center,
                    lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_align(self.lv_obj_, to_lv_text_align(align), selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& text_letter_space(this Self&& self, int32_t space, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_letter_space(self.lv_obj_, space, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& text_line_space(this Self&& self, int32_t space, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_line_space(self.lv_obj_, space, selector);
    return std::forward<Self>(self);
  }

  // --- Grouped Style Config Setters (Designated Initializers) ---
  template <typename Self>
  Self&& pad(this Self&& self, int32_t all, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_all(self.lv_obj_, all, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& pad(this Self&& self, Edges edges, lv_style_selector_t selector = 0) {
    if (edges.all != UNSET) lv_obj_set_style_pad_all(self.lv_obj_, edges.all, selector);
    if (edges.hor != UNSET) lv_obj_set_style_pad_hor(self.lv_obj_, edges.hor, selector);
    if (edges.ver != UNSET) lv_obj_set_style_pad_ver(self.lv_obj_, edges.ver, selector);
    if (edges.top != UNSET) lv_obj_set_style_pad_top(self.lv_obj_, edges.top, selector);
    if (edges.right != UNSET) lv_obj_set_style_pad_right(self.lv_obj_, edges.right, selector);
    if (edges.bottom != UNSET) lv_obj_set_style_pad_bottom(self.lv_obj_, edges.bottom, selector);
    if (edges.left != UNSET) lv_obj_set_style_pad_left(self.lv_obj_, edges.left, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& pad_gap(this Self&& self, int32_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_gap(self.lv_obj_, value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& pad_row(this Self&& self, int32_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_row(self.lv_obj_, value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& pad_column(this Self&& self, int32_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_column(self.lv_obj_, value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& margin(this Self&& self, int32_t all, lv_style_selector_t selector = 0) {
    lv_obj_set_style_margin_all(self.lv_obj_, all, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& margin(this Self&& self, Edges edges, lv_style_selector_t selector = 0) {
    if (edges.all != UNSET) lv_obj_set_style_margin_all(self.lv_obj_, edges.all, selector);
    if (edges.hor != UNSET) lv_obj_set_style_margin_hor(self.lv_obj_, edges.hor, selector);
    if (edges.ver != UNSET) lv_obj_set_style_margin_ver(self.lv_obj_, edges.ver, selector);
    if (edges.top != UNSET) lv_obj_set_style_margin_top(self.lv_obj_, edges.top, selector);
    if (edges.right != UNSET) lv_obj_set_style_margin_right(self.lv_obj_, edges.right, selector);
    if (edges.bottom != UNSET) lv_obj_set_style_margin_bottom(self.lv_obj_, edges.bottom, selector);
    if (edges.left != UNSET) lv_obj_set_style_margin_left(self.lv_obj_, edges.left, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& border(this Self&& self, BorderConfig cfg, lv_style_selector_t selector = 0) {
    if (cfg.width != UNSET) lv_obj_set_style_border_width(self.lv_obj_, cfg.width, selector);
    if (cfg.color) lv_obj_set_style_border_color(self.lv_obj_, cfg.color->value, selector);
    if (cfg.opa) lv_obj_set_style_border_opa(self.lv_obj_, cfg.opa->value, selector);
    if (cfg.side) lv_obj_set_style_border_side(self.lv_obj_, *cfg.side, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& border_color(this Self&& self, Color color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_border_color(self.lv_obj_, color.value, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& outline(this Self&& self, OutlineConfig cfg, lv_style_selector_t selector = 0) {
    if (cfg.width != UNSET) lv_obj_set_style_outline_width(self.lv_obj_, cfg.width, selector);
    if (cfg.color) lv_obj_set_style_outline_color(self.lv_obj_, cfg.color->value, selector);
    if (cfg.opa) lv_obj_set_style_outline_opa(self.lv_obj_, cfg.opa->value, selector);
    if (cfg.pad != UNSET) lv_obj_set_style_outline_pad(self.lv_obj_, cfg.pad, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& shadow(this Self&& self, ShadowConfig cfg, lv_style_selector_t selector = 0) {
    if (cfg.width != UNSET) lv_obj_set_style_shadow_width(self.lv_obj_, cfg.width, selector);
    if (cfg.color) lv_obj_set_style_shadow_color(self.lv_obj_, cfg.color->value, selector);
    if (cfg.opa) lv_obj_set_style_shadow_opa(self.lv_obj_, cfg.opa->value, selector);
    if (cfg.spread != UNSET) lv_obj_set_style_shadow_spread(self.lv_obj_, cfg.spread, selector);
    if (cfg.ofs_x != UNSET) lv_obj_set_style_shadow_offset_x(self.lv_obj_, cfg.ofs_x, selector);
    if (cfg.ofs_y != UNSET) lv_obj_set_style_shadow_offset_y(self.lv_obj_, cfg.ofs_y, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& transform(this Self&& self, TransformConfig cfg, lv_style_selector_t selector = 0) {
    if (cfg.rotation != UNSET)
      lv_obj_set_style_transform_rotation(self.lv_obj_, cfg.rotation, selector);
    if (cfg.scale != UNSET) lv_obj_set_style_transform_scale(self.lv_obj_, cfg.scale, selector);
    if (cfg.scale_x != UNSET)
      lv_obj_set_style_transform_scale_x(self.lv_obj_, cfg.scale_x, selector);
    if (cfg.scale_y != UNSET)
      lv_obj_set_style_transform_scale_y(self.lv_obj_, cfg.scale_y, selector);
    if (cfg.pivot_x != UNSET)
      lv_obj_set_style_transform_pivot_x(self.lv_obj_, cfg.pivot_x, selector);
    if (cfg.pivot_y != UNSET)
      lv_obj_set_style_transform_pivot_y(self.lv_obj_, cfg.pivot_y, selector);
    if (cfg.translate_x != UNSET)
      lv_obj_set_style_translate_x(self.lv_obj_, cfg.translate_x, selector);
    if (cfg.translate_y != UNSET)
      lv_obj_set_style_translate_y(self.lv_obj_, cfg.translate_y, selector);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& fade_in(this Self&& self, uint32_t time_ms, uint32_t delay_ms = 0) {
    lv_obj_fade_in(self.lv_obj_, time_ms, delay_ms);
    return std::forward<Self>(self);
  }

  template <typename Self>
  Self&& fade_out(this Self&& self, uint32_t time_ms, uint32_t delay_ms = 0) {
    lv_obj_fade_out(self.lv_obj_, time_ms, delay_ms);
    return std::forward<Self>(self);
  }

 protected:
  explicit Obj(lv_obj_t* obj) : lv_obj_(obj) {}

  void set_lv_obj(lv_obj_t* obj) { lv_obj_ = obj; }
  lv_obj_t* lv_obj() const { return lv_obj_; }

  static lv_align_t to_lv_align(Align align) { return static_cast<lv_align_t>(align); }
  static lv_text_align_t to_lv_text_align(Align align);

 private:
  lv_obj_t* lv_obj_ = nullptr;
};

static_assert(sizeof(Obj) == sizeof(lv_obj_t*),
              "Obj must remain a zero-overhead single-pointer handle");

namespace detail {
inline void set_hidden_one(Obj& obj, bool hidden) {
  if (auto* lv = obj.get_lv_obj()) {
    lv_obj_set_hidden(lv, hidden);
  }
}
inline void set_hidden_one(Obj* obj, bool hidden) {
  if (obj) set_hidden_one(*obj, hidden);
}
}  // namespace detail

template <typename... Ts>
inline void hide(Ts&&... objs) {
  (detail::set_hidden_one(objs, true), ...);
}

template <typename... Ts>
inline void show(Ts&&... objs) {
  (detail::set_hidden_one(objs, false), ...);
}

}  // namespace lvly
