#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "lvly/button.h"
#include "lvly/container.h"
#include "lvly/label.h"
#include "lvly/obj.h"

#if LV_USE_BUTTON && LV_USE_LABEL

namespace lvly {

struct PageMenuConfig {
  Color card_bg = 0x1F2633;
  Color back_bg = 0x2C3548;
  Color accent = 0x4FC3F7;
  Color text_color = 0xFFFFFF;
  int32_t item_height = 44;
  int32_t gap = 8;
  uint32_t anim_ms = 140;
};

// Multi-page navigation menu built from base LVGL widgets (replaces deprecated lv_menu).
// Displays styled navigation cards on the root page and a high-contrast back pill + title
// header on sub-pages.
class PageMenu : public Obj {
 public:
  PageMenu() = default;
  PageMenu(const PageMenu&) = delete;
  PageMenu& operator=(const PageMenu&) = delete;
  PageMenu(PageMenu&&) = delete;
  PageMenu& operator=(PageMenu&&) = delete;

  PageMenu& emplace(lv_obj_t* parent, PageMenuConfig cfg = {});
  PageMenu& emplace(const Obj& parent, PageMenuConfig cfg = {}) {
    return emplace(parent.get_lv_obj(), cfg);
  }

  // Adds a sub-page and a corresponding navigation card on the root page.
  // Returns the sub-page Container so the caller can populate it with child widgets.
  // `title` and `icon` must point to static/long-lived strings (e.g. string literals).
  Container add_page(const char* title, const char* icon = nullptr,
                     std::optional<Color> accent = std::nullopt);

  PageMenu& open_page(size_t index);
  PageMenu& go_home();

  bool is_home() const { return !active_page_.has_value(); }
  std::optional<size_t> active_page() const { return active_page_; }
  size_t page_count() const { return pages_.size(); }
  Container root_page() const { return root_page_; }

 private:
  struct PageEntry {
    Container container;
    const char* title = "";
    Color accent = 0x4FC3F7;
  };

  PageMenuConfig cfg_{};
  Container header_;
  Button back_btn_;
  Label title_label_;
  Container content_;
  Container root_page_;
  std::vector<PageEntry> pages_;
  std::optional<size_t> active_page_;
};

}  // namespace lvly

#endif  // LV_USE_BUTTON && LV_USE_LABEL
