# `lvly` Composite Widgets (`src/lvly/composite/`)

Higher-level, reusable UI components built purely out of core `lvly` widgets — designed for embedded displays ranging from **round touchscreen dials** to **low-power single-button e-Paper panels**.

All composite widgets follow the same core `lvly` rules:
- **Guarded by `#if LV_USE_*`:** Unused widgets compile away cleanly when their underlying LVGL primitives are disabled.
- **LVGL owns deletion:** Deleting the parent `lv_obj_t*` deletes all child objects automatically; C++ handles remain lightweight value members.
- **Explicit lifetime discipline:** Stateful composites (which store child handles or bind `[this]` callbacks) are non-copyable and non-movable so `this` remains stable for the lifetime of the screen.

---

## Widget Index

| Widget | Header | Lifetime | LVGL Requirements | Best For |
| :--- | :--- | :--- | :--- | :--- |
| [`EpdMenu`](#epdmenu) | [`epd_menu.h`](epd_menu.h) | Stateful (member) | `LV_USE_LABEL` | Single-button e-Paper & monochrome displays |
| [`PageMenu`](#pagemenu) | [`page_menu.h`](page_menu.h) | Stateful (member) | `LV_USE_BUTTON`, `LV_USE_LABEL` | Multi-page touch menus (replaces deprecated `lv_menu`) |
| [`ConfirmModal`](#confirmmodal) | [`confirm_modal.h`](confirm_modal.h) | Stateful (member) | `LV_USE_BUTTON`, `LV_USE_LABEL` | Full-screen dimmed Yes/No confirmation overlays |
| [`LabelSwitch`](#labelswitch) | [`label_switch.h`](label_switch.h) | Stateful (member) | `LV_USE_LABEL`, `LV_USE_SWITCH` | Tappable labeled toggle rows |
| [`Spinbox`](#spinbox) | [`spinbox.h`](spinbox.h) | Stateful (member) | `LV_USE_SPINBOX`, `LV_USE_BUTTON`, `LV_USE_LABEL` | Touch numeric input with `+/-` and `×10`/`÷10` digit shift |
| [`SliderButton`](#sliderbutton) | [`slider_button.h`](slider_button.h) | Stateless (copyable) | `LV_USE_SLIDER`, `LV_USE_LABEL` | Slide-to-unlock actions preventing accidental taps |
| [`ArcButton`](#arcbutton) | [`arc_button.h`](arc_button.h) | Stateful base | `LV_USE_LABEL` | Base class for radial sector buttons with polar hit testing |
| [`NeonArcButton`](#neonarcbutton) | [`neon_arc_button.h`](neon_arc_button.h) | Stateful (member) | `LV_USE_ARC`, `LV_USE_CANVAS`, `LV_USE_LABEL` | Round displays: glowing radial button baked to a shared `Canvas` |
| [`BevelArcButton`](#bevelarcbutton) | [`bevel_arc_button.h`](bevel_arc_button.h) | Stateful (member) | `LV_USE_ARC`, `LV_USE_LABEL` | Round displays: beveled/masked radial button with press animation |
| [`LedRing`](#ledring) | [`led_ring.h`](led_ring.h) | Stateless (`4 B`) | Core `lv_obj` only | Round displays: circular perimeter status ring |

---

## General & Navigation Widgets

### `EpdMenu`

High-contrast, zero-animation hierarchical menu designed for **single-button e-Paper UIs** (short press → `next()`, long press → `activate()`).

- **Automatic navigation row:** Row `0` is automatically `"Exit"` on the root level and `"Back"` inside any submenu (restoring the previous selection index when returning).
- **Minimal dirty regions for partial e-Paper updates:** Each row renders a hollow/filled radio circle next to a label. `select()` and `next()` update `bg_color` **only on the old and new circles** — leaving all labels, the inverted header bar, and the optional bottom hint bar completely un-invalidated so partial-window e-Paper drivers only refresh the narrow radio-circle gutter.
- **ROM-resident (`static constexpr`) item tables with dynamic labels:** The `ctx` pointer passed to `set_root()` acts as both the Exit callback context and the default context for any item whose own `item.ctx` is `nullptr`. Combined with `EpdMenuItem::tag` (`int32_t`), `on_item_activate(item, ctx)`, and `format_label(item, label, ctx)`, entire menu trees can live in flash (`.rodata`) with zero global RAM buffers. Call `refresh_labels()` after mutating state to re-run `format_label` on the current level without rebuilding widgets or losing selection; `current_label()` and `next()` return the live formatted label text.

```cpp
#include "lvly/composite/epd_menu.h"

void format_volume(const lvly::EpdMenuItem& item, lvly::Label& lbl, void* ctx) {
  auto* state = static_cast<AppState*>(ctx);
  if (item.tag == state->volume_pct) {
    lbl.text_fmt("%s*", item.label);
  } else {
    lbl.text_static(item.label);
  }
}

void on_set_volume(const lvly::EpdMenuItem& item, void* ctx) {
  auto* state = static_cast<AppState*>(ctx);
  state->volume_pct = static_cast<uint8_t>(item.tag);
  state->menu->refresh_labels();
}

static constexpr std::array<lvly::EpdMenuItem, 2> kVolumeItems = {{
    {.label = "50%",  .on_item_activate = &on_set_volume, .format_label = &format_volume, .tag = 50},
    {.label = "100%", .on_item_activate = &on_set_volume, .format_label = &format_volume, .tag = 100},
}};

static constexpr std::array<lvly::EpdMenuItem, 2> kRootItems = {{
    {.label = "Volume",    .submenu = kVolumeItems},
    {.label = "Power Off", .on_activate = &on_power_off},
}};

lvly::EpdMenu menu;
menu.emplace(scr, {
    .bg_color = 0xFFFFFF,
    .fg_color = 0x000000,
    .title_font = &lv_font_montserrat_20,
    .item_font = &lv_font_montserrat_20,
    .hint_font = &lv_font_montserrat_12,
    .header_height = 30,
    .row_height = 28,
    .circle_size = 13,
});
menu.set_root("Menu", kRootItems, &on_exit, &state);

const char* spoken = menu.next();          // Advance selection (returns formatted label)
auto result = menu.activate();             // Exited / NavigatedBack / EnteredSubmenu / Activated
```

---

### `PageMenu`

Multi-page touch navigation menu built from base LVGL containers and buttons (modern replacement for LVGL's deprecated `lv_menu`).

- Renders styled navigation cards on the root page (`root_page()`) and a high-contrast back pill + title header when viewing a sub-page.
- `add_page(title, icon, accent)` registers a sub-page card and returns its `lvly::Container` so you can populate controls directly.
- Programmatic navigation via `open_page(index)`, `go_home()`, `is_home()`, and `active_page()`.

```cpp
#include "lvly/composite/page_menu.h"

lvly::PageMenu menu;
menu.emplace(scr, {.card_bg = 0x1F2633, .accent = 0x4FC3F7});

lvly::Container audio_page = menu.add_page("Audio", LV_SYMBOL_VOLUME_MAX);
// Populate audio_page with sliders, LabelSwitch, etc.
```

---

### `ConfirmModal`

Full-screen dimmed modal overlay with a message label and confirm/cancel buttons.

- Both `on_confirm(...)` and `on_cancel(...)` automatically call `hide()` before invoking your callback (passing `nullptr` keeps the auto-hide behavior).
- Defaults to creating on the active screen (`config.parent = nullptr`) with `overlay_opacity = LV_OPA_90`.

```cpp
#include "lvly/composite/confirm_modal.h"

lvly::ConfirmModal modal;
modal.emplace({.parent = scr.get_lv_obj(), .message = "Factory reset?"})
    .on_confirm([this] { reset_settings(); })
    .show();
```

---

### `LabelSwitch`

Tappable labeled toggle row combining a `Label` and `Switch` with synchronized off/on text.

- `labels(off_text, on_text)` takes static/long-lived C strings and updates the label automatically on toggle.
- Exposes `state(bool, lv_anim_enable_t)`, `is_on()`, `on_change(cb)`, and routes `text_color()` / `text_font()` to the internal label.

```cpp
#include "lvly/composite/label_switch.h"

lvly::LabelSwitch mute_row;
mute_row.emplace(page)
    .labels("Sound: Off", "Sound: On")
    .state(true, LV_ANIM_OFF)
    .on_change([this] { set_sound(mute_row.is_on()); });
```

---

### `Spinbox`

Touch-friendly numeric stepper wrapping `lv_spinbox` with `<<`, `-`, `+`, and `>>` digit-shift/increment buttons.

- Automatically resizes digit count and disables out-of-range buttons via `range(min, max)`, `step(step_val)`, and `value(val)`.
- Routes `size(w, h, button_size)`, `hide_arrows(bool)`, `pad_text(...)`, `text_align(...)`, `text_color(...)`, and `text_font(...)` cleanly to the internal `lv_spinbox`.

```cpp
#include "lvly/composite/spinbox.h"

lvly::Spinbox timer_min;
timer_min.emplace(page)
    .range(1, 120)
    .step(1)
    .value(15)
    .text_font(&lv_font_montserrat_20);
```

---

### `SliderButton`

Stateless, copyable slide-to-unlock widget built on `lv_slider` to guard destructive or accidental actions.

- Fires `on_click(...)` via a custom LVGL unlocked event only when dragged all the way to the end; snaps back if released early.
- Supports both `.emplace(parent)` and fire-and-forget `SliderButton::create(parent)`, plus an optional dispatcher overload `on_click(dispatcher, action)`.

```cpp
#include "lvly/composite/slider_button.h"

lvly::SliderButton::create(page)
    .label("Slide to Reboot")
    .on_click([] { esp_restart(); });
```

---

## Round-Display Widgets

### `ArcButton`

Abstract base class for radial sector buttons on circular touchscreens.

- Installs a custom polar `LV_EVENT_HIT_TEST` callback (`ArcButton::hit_test_event_cb`) so touches only match pixels inside the `[start_angle, end_angle]` and `[inner_radius, outer_radius]` annulus — allowing multiple arc buttons to overlap bounding boxes cleanly.
- Uses C++26 deducing `this` so fluent setters (`label_static`, `label`, `label_font`, `label_color`, `color`, `angles`, `radii`, `pad_row`, `baseline_offset`, `on_click`) preserve derived types (`NeonArcButton`, `BevelArcButton`).

### `NeonArcButton`

Derived from `ArcButton`. Pre-renders soft multi-pass glowing neon arcs onto a shared `lvly::Canvas` (keeping frame rate high on MCUs without runtime blur overhead) and overlays a lightweight press flash on touch.

- Call `render_to_canvas(canvas, fill_black)` when building or whenever `color_changed()` is true.

### `BevelArcButton`

Derived from `ArcButton`. Draws a beveled radial arc button with optional sector masking (`ArcMask::NO_MASK`, `ArcMask::BOTTOM_SECTOR`, `ArcMask::TOP_ARC`) and a press click animation — no shared `Canvas` required.

### `LedRing`

Zero-overhead (`sizeof(LedRing) == sizeof(lv_obj_t*)`, copyable) circular perimeter indicator ring for round displays.

- `emplace(parent, 0)` / `create(parent, 0)` auto-sizes the diameter to `min(parent_w, parent_h) - 20` px (falling back to the display's smaller dimension minus 20 px).
- Update its glow/indicator color at any time with `.set_color(color)`.
