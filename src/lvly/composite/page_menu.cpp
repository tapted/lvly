#include "lvly/composite/page_menu.h"

#if LV_USE_BUTTON && LV_USE_LABEL

namespace lvly {

PageMenu& PageMenu::emplace(lv_obj_t* parent, PageMenuConfig cfg) {
  cfg_ = cfg;
  pages_.clear();
  active_page_.reset();

  set_lv_obj(lv_obj_create(parent));
  remove_style_all()
      .scrollable(false)
      .overflow_visible()
      .fill_parent()
      .flex_column({.main = FlexAlign::Start, .gap = cfg_.gap});

  // Sub-page header: high-contrast back pill + scrolling title (hidden on root page)
  header_.emplace(lv_obj())
      .size(Full, Content)
      .pad({.hor = 6, .ver = 4})
      .overflow_visible()
      .flex_row({.main = FlexAlign::Start, .gap = 10})
      .hidden(true);

  back_btn_.emplace(header_)
      .size(46, 32)
      .radius(16)
      .bg_color(cfg_.back_bg)
      .border({.width = 2, .color = cfg_.accent})
      .text_color(cfg_.text_color)
      .label_static(LV_SYMBOL_LEFT)
      .ext_click_area(8)
      .on_click([this] { go_home(); });

  title_label_.emplace(header_)
      .flex_grow(1)
      .text_static("")
      .text_color(cfg_.text_color)
      .long_mode(LV_LABEL_LONG_SCROLL_CIRCULAR)
      .clickable(false);

  // Scrollable content viewport holding root_page_ and all sub-pages
  content_.emplace(lv_obj())
      .size(Full, Content)
      .flex_grow(1)
      .scrollable(true)
      .scrollbar_mode(LV_SCROLLBAR_MODE_AUTO)
      .flex_column({.main = FlexAlign::Start, .gap = 0});

  root_page_.emplace(content_)
      .size(Full, Content)
      .pad(6)
      .overflow_visible()
      .flex_column({.main = FlexAlign::Start, .gap = cfg_.gap});

  return *this;
}

Container PageMenu::add_page(const char* title, const char* icon, std::optional<Color> accent) {
  const size_t page_idx = pages_.size();
  const Color page_accent = accent.value_or(cfg_.accent);
  const char* safe_title = title ? title : "";

  // 1. Sub-page container (hidden until opened)
  Container page = Container::column(content_, {.main = FlexAlign::Start, .gap = cfg_.gap})
                       .size(Full, Content)
                       .pad(6)
                       .overflow_visible()
                       .hidden(true);

  pages_.push_back({.container = page, .title = safe_title, .accent = page_accent});

  // 2. Navigation card on root_page_
  Button card = Button::create(root_page_);
  card.size(Full, cfg_.item_height)
      .radius(12)
      .bg_color(cfg_.card_bg)
      .bg_opa(LV_OPA_COVER)
      .border({.width = 2, .color = page_accent, .opa = 0.65f})
      .pad({.hor = 14, .ver = 6})
      .flex_row({.main = FlexAlign::Start, .gap = 10})
      .on_click([this, page_idx] { open_page(page_idx); });

  if (icon && icon[0] != '\0') {
    Label::create(card).text_static(icon).text_color(page_accent).clickable(false);
  }

  Label::create(card)
      .flex_grow(1)
      .text_static(safe_title)
      .text_color(cfg_.text_color)
      .long_mode(LV_LABEL_LONG_SCROLL_CIRCULAR)
      .clickable(false);

  Label::create(card)
      .text_static(LV_SYMBOL_RIGHT)
      .text_color(page_accent)
      .opa(0.85f)
      .clickable(false);

  return page;
}

PageMenu& PageMenu::open_page(size_t index) {
  if (index >= pages_.size()) return *this;

  root_page_.hidden(true);
  for (size_t i = 0; i < pages_.size(); ++i) {
    pages_[i].container.hidden(i != index);
  }

  active_page_ = index;
  const auto& entry = pages_[index];
  back_btn_.border_color(entry.accent);
  title_label_.text_static(entry.title);
  header_.hidden(false);
  content_.scroll_to(0, 0, LV_ANIM_OFF);

  if (cfg_.anim_ms > 0) {
    entry.container.fade_in(cfg_.anim_ms);
  }
  return *this;
}

PageMenu& PageMenu::go_home() {
  for (auto& page : pages_) {
    page.container.hidden(true);
  }
  active_page_.reset();
  header_.hidden(true);
  root_page_.hidden(false);
  content_.scroll_to(0, 0, LV_ANIM_OFF);

  if (cfg_.anim_ms > 0) {
    root_page_.fade_in(cfg_.anim_ms);
  }
  return *this;
}

}  // namespace lvly

#endif  // LV_USE_BUTTON && LV_USE_LABEL
