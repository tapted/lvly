#include "lvly/composite/epd_menu.h"

#if LV_USE_LABEL

namespace lvly {

EpdMenu& EpdMenu::emplace(lv_obj_t* parent, EpdMenuConfig cfg) {
  cfg_ = cfg;
  stack_.clear();
  circles_.clear();
  labels_.clear();
  selected_ = 0;
  on_exit_ = nullptr;
  default_ctx_ = nullptr;

  set_lv_obj(lv_obj_create(parent));
  remove_style_all()
      .scrollable(false)
      .fill_parent()
      .bg_color(cfg_.bg_color)
      .bg_opa(LV_OPA_COVER)
      .flex_column({.main = FlexAlign::SpaceBetween, .cross = FlexAlign::Start, .gap = 0});

  // High-contrast inverted header bar (black banner, white title text).
  header_.emplace(lv_obj())
      .size(Full, cfg_.header_height)
      .bg_color(cfg_.fg_color)
      .bg_opa(LV_OPA_COVER)
      .pad({.hor = 8, .ver = 2})
      .flex_row({.main = FlexAlign::Start, .cross = FlexAlign::Center, .gap = 4});

  title_label_.emplace(header_).text_static("").text_color(cfg_.bg_color);
  if (cfg_.title_font) {
    title_label_.text_font(cfg_.title_font);
  }

  // Menu item list (non-scrollable for clean e-Paper rendering).
  list_.emplace(lv_obj())
      .size(Full, Content)
      .flex_grow(1)
      .pad({.hor = 8, .ver = 6})
      .flex_column({.main = FlexAlign::Start, .cross = FlexAlign::Start, .gap = cfg_.gap});

  // Optional bottom hint bar.
  if (cfg_.hint_font && cfg_.hint_text && cfg_.hint_text[0] != '\0') {
    hint_bar_.emplace(lv_obj())
        .size(Full, 22)
        .bg_color(cfg_.bg_color)
        .bg_opa(LV_OPA_COVER)
        .border({.width = 2, .color = cfg_.fg_color, .side = LV_BORDER_SIDE_TOP})
        .pad({.hor = 6, .ver = 2})
        .flex_row({.main = FlexAlign::Center, .cross = FlexAlign::Center});

    hint_label_.emplace(hint_bar_)
        .text_static(cfg_.hint_text)
        .text_color(cfg_.fg_color)
        .text_font(cfg_.hint_font);
  }

  return *this;
}

EpdMenu& EpdMenu::set_root(const char* title, std::span<const EpdMenuItem> items, ActionCb on_exit,
                           void* ctx) {
  on_exit_ = on_exit;
  default_ctx_ = ctx;
  stack_.clear();
  stack_.push_back({.title = title ? title : "", .items = items, .return_index = 0});
  selected_ = 0;
  rebuild_level();
  return *this;
}

void EpdMenu::reset_to_root() {
  if (stack_.empty()) return;
  while (stack_.size() > 1) {
    stack_.pop_back();
  }
  selected_ = 0;
  rebuild_level();
}

size_t EpdMenu::item_count() const {
  if (stack_.empty()) return 0;
  return 1U + stack_.back().items.size();
}

const char* EpdMenu::label_at(size_t index) const {
  if (stack_.empty()) return "";
  if (index == 0) {
    return (stack_.size() == 1) ? cfg_.exit_label : cfg_.back_label;
  }
  const auto& items = stack_.back().items;
  const size_t idx = index - 1;
  return (idx < items.size() && items[idx].label) ? items[idx].label : "";
}

const char* EpdMenu::current_label() const {
  if (selected_ < labels_.size() && labels_[selected_]) {
    const char* txt = labels_[selected_].get_text();
    if (txt) return txt;
  }
  return label_at(selected_);
}

const char* EpdMenu::current_title() const {
  return stack_.empty() ? "" : stack_.back().title;
}

const char* EpdMenu::select(size_t index) {
  const size_t count = item_count();
  if (count == 0) return "";
  const size_t prev = selected_;
  selected_ = index % count;
  if (selected_ != prev) {
    update_selection_visuals(prev);
  }
  return current_label();
}

const char* EpdMenu::next() {
  const size_t count = item_count();
  if (count == 0) return "";
  const size_t prev = selected_;
  selected_ = (selected_ + 1U) % count;
  if (selected_ != prev) {
    update_selection_visuals(prev);
  }
  return current_label();
}

EpdMenuActionResult EpdMenu::activate() {
  if (stack_.empty()) return EpdMenuActionResult::None;

  if (selected_ == 0) {
    if (stack_.size() > 1) {
      const size_t prev_sel = stack_.back().return_index;
      stack_.pop_back();
      selected_ = prev_sel < item_count() ? prev_sel : 0;
      rebuild_level();
      return EpdMenuActionResult::NavigatedBack;
    }
    if (on_exit_) {
      on_exit_(default_ctx_);
    }
    return EpdMenuActionResult::Exited;
  }

  const auto& items = stack_.back().items;
  const size_t idx = selected_ - 1U;
  if (idx >= items.size()) return EpdMenuActionResult::None;

  const EpdMenuItem& item = items[idx];
  if (!item.submenu.empty()) {
    stack_.push_back({
        .title = item.label ? item.label : "",
        .items = item.submenu,
        .return_index = selected_,
    });
    selected_ = 0;
    rebuild_level();
    return EpdMenuActionResult::EnteredSubmenu;
  }

  void* cb_ctx = item.ctx ? item.ctx : default_ctx_;
  if (item.on_item_activate) {
    item.on_item_activate(item, cb_ctx);
    return EpdMenuActionResult::Activated;
  }
  if (item.on_activate) {
    item.on_activate(cb_ctx);
    return EpdMenuActionResult::Activated;
  }
  return EpdMenuActionResult::None;
}

void EpdMenu::apply_item_label(const EpdMenuItem& item, Label& lbl) const {
  if (item.format_label) {
    item.format_label(item, lbl, item.ctx ? item.ctx : default_ctx_);
  } else {
    lbl.text_static(item.label ? item.label : "");
  }
}

void EpdMenu::refresh_labels() {
  if (stack_.empty()) return;
  const auto& items = stack_.back().items;
  for (size_t i = 0; i < items.size(); ++i) {
    const size_t row_idx = i + 1U;
    if (row_idx < labels_.size() && labels_[row_idx]) {
      apply_item_label(items[i], labels_[row_idx]);
    }
  }
}

void EpdMenu::rebuild_level() {
  if (stack_.empty() || !list_) return;

  title_label_.text_static(stack_.back().title);
  lv_obj_clean(list_.get_lv_obj());
  circles_.clear();
  labels_.clear();

  const size_t count = item_count();
  circles_.reserve(count);
  labels_.reserve(count);

  const auto& items = stack_.back().items;
  for (size_t i = 0; i < count; ++i) {
    auto row =
        Container::row(list_, {.main = FlexAlign::Start, .cross = FlexAlign::Center, .gap = 8})
            .size(Full, cfg_.row_height)
            .pad({.hor = 2, .ver = 0});

    Object circle = Object::create(row)
                        .remove_style_all()
                        .scrollable(false)
                        .size(cfg_.circle_size, cfg_.circle_size)
                        .radius(LV_RADIUS_CIRCLE)
                        .border({.width = cfg_.circle_border, .color = cfg_.fg_color})
                        .bg_color((i == selected_) ? cfg_.fg_color : cfg_.bg_color)
                        .bg_opa(LV_OPA_COVER);
    circles_.push_back(circle);

    auto lbl = Label::create(row).text_color(cfg_.fg_color).flex_grow(1);
    if (cfg_.item_font) {
      lbl.text_font(cfg_.item_font);
    }
    if (i == 0) {
      lbl.text_static(label_at(0));
    } else {
      apply_item_label(items[i - 1U], lbl);
    }
    labels_.push_back(lbl);
  }
}

void EpdMenu::update_selection_visuals(size_t prev_selected) {
  if (prev_selected < circles_.size()) {
    circles_[prev_selected].bg_color(cfg_.bg_color);
  }
  if (selected_ < circles_.size()) {
    circles_[selected_].bg_color(cfg_.fg_color);
  }
}

}  // namespace lvly

#endif  // LV_USE_LABEL
