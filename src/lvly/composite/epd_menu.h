#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "lvly/container.h"
#include "lvly/label.h"
#include "lvly/obj.h"

#if LV_USE_LABEL

namespace lvly {

struct EpdMenuItem {
  using ActionCb = void (*)(void* ctx);

  const char* label = "";
  ActionCb on_activate = nullptr;
  void* ctx = nullptr;
  std::span<const EpdMenuItem> submenu = {};
};

struct EpdMenuConfig {
  Color bg_color = 0xFFFFFF;
  Color fg_color = 0x000000;
  const lv_font_t* title_font = nullptr;  // nullptr -> LVGL default font
  const lv_font_t* item_font = nullptr;   // nullptr -> LVGL default font
  const lv_font_t* hint_font = nullptr;   // nullptr -> hide bottom hint bar
  const char* exit_label = "Exit";
  const char* back_label = "Back";
  const char* hint_text = "Tap: Next   Hold: Select";
  int32_t header_height = 30;
  int32_t row_height = 28;
  int32_t circle_size = 13;
  int32_t circle_border = 2;
  int32_t gap = 2;
};

enum class EpdMenuActionResult : uint8_t {
  None = 0,
  Exited,
  NavigatedBack,
  EnteredSubmenu,
  Activated,
};

// High-contrast Black & White hierarchical menu designed for single-button e-Paper UIs.
//
// Features:
//   - Row 0 is automatically "Exit" on the root menu and "Back" inside any submenu.
//   - Each row displays a circle indicator (filled = selected, hollow = unselected) next to a
//     large crisp label with zero animations, gradients, or scrollbars.
//   - Short press -> next() (wraps around); Long press -> activate() (enters submenu or runs
//     callback).
class EpdMenu : public Obj {
 public:
  using ActionCb = EpdMenuItem::ActionCb;

  EpdMenu() = default;
  EpdMenu(const EpdMenu&) = delete;
  EpdMenu& operator=(const EpdMenu&) = delete;
  EpdMenu(EpdMenu&&) = delete;
  EpdMenu& operator=(EpdMenu&&) = delete;

  EpdMenu& emplace(lv_obj_t* parent, EpdMenuConfig cfg = {});
  EpdMenu& emplace(const Obj& parent, EpdMenuConfig cfg = {}) {
    return emplace(parent.get_lv_obj(), cfg);
  }

  // Sets the root menu title, static/long-lived item span, and optional Exit callback.
  EpdMenu& set_root(const char* title, std::span<const EpdMenuItem> items,
                    ActionCb on_exit = nullptr, void* exit_ctx = nullptr);

  // Advances selection to the next row (wrapping back to row 0) and returns its label.
  const char* next();

  // Selects a specific row index (clamped modulo item_count()) and returns its label.
  const char* select(size_t index);

  // Activates the currently highlighted row (Exit, Back, enter submenu, or invoke callback).
  EpdMenuActionResult activate();

  // Pops back to the root menu without invoking the Exit callback.
  void reset_to_root();

  const char* current_label() const;
  const char* current_title() const;
  size_t selected_index() const { return selected_; }
  size_t item_count() const;
  size_t depth() const { return stack_.size(); }

 private:
  struct MenuLevel {
    const char* title = "";
    std::span<const EpdMenuItem> items = {};
    size_t return_index = 0;
  };

  void rebuild_level();
  void update_selection_visuals(size_t prev_selected);
  const char* label_at(size_t index) const;

  EpdMenuConfig cfg_{};
  Container header_;
  Label title_label_;
  Container list_;
  Container hint_bar_;
  Label hint_label_;

  std::vector<MenuLevel> stack_;
  std::vector<Object> circles_;
  size_t selected_ = 0;
  ActionCb on_exit_ = nullptr;
  void* exit_ctx_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_LABEL
