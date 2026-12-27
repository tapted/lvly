# `lvly` — C++26 Value-Handle Wrapper Library for LVGL v9.6+

This document captures the architecture, lifetime rules, layout idioms, and API reference for the standalone C++26 wrapper library around LVGL v9 in `src/lvly/`.

`src/lvly/` has **zero application dependencies** (it includes `<lvgl.h>` directly and guards optional LVGL widgets with `#if LV_USE_*` and ESP-IDF PSRAM allocation with `#if __has_include(<esp_heap_caps.h>)`), and works both as an ESP-IDF component and as a standalone CMake static library (`lvly::lvly`).

---

## 1. Directory Organization

- **`src/lvly/`** — Core primitives + 1:1 LVGL widget wrappers:
  - Core: `types.h`, `callback.h`, `obj.{h,cpp}`, `delayed_event.{h,cpp}`
  - Containers & Screens: `object.{h,cpp}`, `container.{h,cpp}`, `screen.{h,cpp}`
  - 1:1 Widgets: `arc.{h,cpp}`, `bar.h`, `button.{h,cpp}`, `canvas.{h,cpp}`, `chart.h`, `checkbox.h`, `dropdown.h`, `image.{h,cpp}`, `label.{h,cpp}`, `led.h`, `line.h`, `qrcode.h`, `roller.{h,cpp}`, `slider.h`, `spinner.h`, `switch.h`, `table.{h,cpp}`
- **`src/lvly/composite/`** — Multi-widget / specialized composite components (all in `namespace lvly`):
  - General: `confirm_modal.{h,cpp}`, `label_switch.{h,cpp}`, `page_menu.{h,cpp}`, `slider_button.{h,cpp}`, `spinbox.{h,cpp}`
  - Round-display: `arc_button.{h,cpp}`, `neon_arc_button.{h,cpp}`, `bevel_arc_button.{h,cpp}`, `led_ring.{h,cpp}`

---

## 2. Core Architecture: Non-Owning Value Handles + Deducing `this`

All widgets inherit from `lvly::Obj` (no CRTP `Obj<T>` split):

- **4-byte non-owning handle:** `Obj` holds only `lv_obj_t* lv_obj_ = nullptr;` — no `virtual` destructor, no `new`, and no per-object `LV_EVENT_DELETE` hook.
- **Exact-type fluent chaining (C++26 deducing `this`):** Methods on `Obj` (and `ArcButton`) use explicit object parameters (`template <typename Self> Self&& ...(this Self&& self, ...)`), so chaining base methods on multi-level derived types like `Container : Object` or `NeonArcButton : ArcButton` preserves the exact derived type.
- **LVGL owns widget deletion:** Deleting a parent `lv_obj_t*` (or transitioning screens via `Screen::load_anim(..., auto_del = true)`) recursively deletes all child LVGL widgets. Destroying a C++ wrapper does **not** delete its underlying `lv_obj_t*`.
- **Explicit mid-screen teardown:** Call `.destroy()` to delete an LVGL object (and its children) and null the handle (`bool(widget) == false`), or `.detach()` to clear the C++ handle after a parent wiped its children.
- **Escape hatch:** `get_lv_obj()` returns the underlying `lv_obj_t*` for any LVGL API not wrapped directly.

### Stateless vs. Stateful Widgets

| Category | Widgets | Construction | Copying / Moving |
| :--- | :--- | :--- | :--- |
| **Stateless / handle** | `Object`, `Container`, `Screen`, `Label`, `Button`, `Arc`, `Image`, `Roller`, `Switch`, `Slider`, `Bar`, `Checkbox`, `Dropdown`, `Spinner`, `Line`, `Led`, `Chart`, `QrCode`, `LedRing`, `SliderButton` | Value member + `.emplace(parent)`, **or** fire-and-forget `lvly::Widget::create(parent)` | Copyable & movable (safe to capture by value in lambdas) |
| **Stateful / composite** | `Table`, `Canvas`, `Spinbox`, `LabelSwitch`, `ConfirmModal`, `PageMenu`, `ArcButton`, `NeonArcButton`, `BevelArcButton` | Value member + `.emplace(parent)` only | Non-copyable, non-movable (guarantees `this` pointer stability for LVGL callbacks) |

> **Why `::create(parent)` instead of a 1-arg constructor?**
> Stateless handles are copyable, so a 1-arg `Object(const Obj& parent)` constructor would collide with the copy constructor `Object(const Object&)` whenever the parent is also an `lvly::Object`. Using `.emplace(parent)` for members and `::create(parent)` for temporaries makes creation, wrapping (`Object::wrap(lv_obj)`), and handle copying unambiguous.

---

## 3. Modern C++26 Styling & Layout Idioms (`lvly/types.h`)

Instead of dozens of flat setters (`pad_left`, `border_width`, `flex_flow`, `flex_align`), `lvly::Obj` uses value types and designated-initializer config structs (zero overhead — every struct compiles down to the exact `lv_obj_set_style_*` calls for the fields you populate):

- **Value types:**
  - `lvly::Color` — implicitly accepts `uint32_t` hex (`0xFF8800`) or `lv_color_t`.
  - `lvly::Opa` — implicitly accepts `lv_opa_t` (`LV_OPA_70`), `int` (`0..255`), or `float`/`double` (`0.0f..1.0f`).
  - Size helpers: `lvly::Content` (`LV_SIZE_CONTENT`), `lvly::Full` (`LV_PCT(100)`), `lvly::pct(n)`, and `using namespace lvly::literals; 80_pct`.
- **Designated-initializer configs:**
  - `pad(int32_t all)` / `pad(Edges{.all, .hor, .ver, .top, .right, .bottom, .left})`
  - `margin(int32_t all)` / `margin(Edges{...})`
  - `flex(FlexConfig{.flow, .main, .cross, .track, .gap, .row_gap, .col_gap})`
  - `flex_row(FlexPreset{.main, .cross, .track, .gap, .row_gap, .col_gap, .wrap, .reverse})`
  - `flex_column(FlexPreset{...})`
  - `border(BorderConfig{.width, .color, .opa, .side})` + fast `border_color(Color)`
  - `outline(OutlineConfig{.width, .color, .opa, .pad})`
  - `shadow(ShadowConfig{.width, .color, .opa, .spread, .ofs_x, .ofs_y})`
  - `transform(TransformConfig{.rotation, .scale, .scale_x, .scale_y, .pivot_x, .pivot_y, .translate_x, .translate_y})`
- **Clean transparent layout wrapper (`lvly::Container`):**
  Inherits `lvly::Object`, calls `remove_style_all().scrollable(false)` and defaults to `size(lvly::Content, lvly::Content)`. Provides `Container::row(parent, preset)` and `Container::column(parent, preset)` shortcuts.

### Example

```cpp
#include "ui/button.h"
#include "ui/container.h"
#include "ui/label.h"
#include "ui/composite/spinbox.h"

// Header members:
lvly::Container root_;
lvly::Label title_;
lvly::Button start_btn_;
lvly::Spinbox amount_;

// Setup:
root_.emplace(parent_screen).fill_parent().flex_column({.gap = 8});

title_.emplace(root_)
    .text_static("Ready")
    .text_color(0x00FF00)
    .margin({.top = 12, .bottom = 4});

auto row = lvly::Container::row(root_, {.main = lvly::FlexAlign::SpaceEvenly, .gap = 10})
               .width(lvly::Full)
               .pad({.hor = 16, .ver = 6});

start_btn_.emplace(row)
    .label_static("Start")
    .size(140, 48)
    .bg_color(0x4682B4)
    .border({.width = 2, .color = 0xFFFFFF, .opa = 0.5f})
    .on_click([this] { start(); });

amount_.emplace(root_).size(300, 60, 40).range(0, 1000).step(10).value(50);
```

### Visibility Helpers

```cpp
lvly::hide(welcome_menu_, back_btn_);
lvly::show(action_container_);
```

---

## 4. Two-Tier Event Management

`Obj::on_event(filter, fn)` and single-slot helpers (`Button::on_click`, `Arc::on_value_changed`, `Switch::on_value_changed`, `Slider::on_value_changed`, `Checkbox::on_value_changed`, `Dropdown::on_value_changed`, `Roller::on_value_changed`, `Table::on_value_changed`, `SliderButton::on_click`, `ArcButton::on_click`, `LabelSwitch::on_change`) automatically choose the lowest-overhead storage at compile time:

1. **Zero-allocation fast path (`0` heap, `0` `std::function`, `0` `LV_EVENT_DELETE`):**
   - Captureless lambdas (`[] { ... }`) use a static C thunk with `user_data = nullptr`.
   - Trivially-copyable, trivially-destructible functors with `sizeof(F) <= sizeof(void*)` (including `[this] { ... }` on both 32-bit ESP32-S3 and 64-bit desktop) are packed directly into LVGL's `void* user_data` via `std::bit_cast`.
2. **LVGL-owned heap fallback:**
   - Larger captures (e.g., `[this, hex]`, `[this, dead_puck]`) or non-trivial types (`std::function`) allocate a typed `HeapCallbackNode<F>` and attach an `LV_EVENT_DELETE` cleanup callback on *that object only*.
   - Re-entrancy is guarded (`invoke_depth` + `pending_destroy`) so callbacks that delete their own widget or replace their own handler while executing are memory-safe.
3. **Single-slot replacement:**
   - Single-slot helpers store a 4-byte `lv_event_dsc_t*`. Calling `on_click(new_cb)` removes the previous descriptor and frees any fallback node immediately. Passing `nullptr` clears the handler.

---

## 5. Gotchas & Notes

- **Composite font defaults:** `ArcButton::label_font_` defaults to `nullptr` (LVGL's default theme font) so `ui/` has no dependency on app fonts. Pass `.label_font(...)` explicitly when you want a custom font.
- **`LedRing` sizing:** `LedRing::emplace(parent, diameter)` defaults to `diameter = 0`, which derives the ring size from `min(parent_w, parent_h) - 20` (falling back to the display's smaller resolution minus 20px).
- **Routing rule for composite widgets:** If a composite widget's text lives in an internal child (e.g., `Spinbox`, `LabelSwitch`), override `text_color()`, `text_font()`, etc. in the composite class to forward styling to the child.
- **Spinbox digit-format clamping:** Changing `lv_spinbox_set_digit_format` resets LVGL's internal range/step; `lvly::Spinbox::update_digit_format()` re-applies `min_val_`, `max_val_`, and `step` immediately afterwards.
- **Thread safety:** Always hold your display lock (e.g., `halpp::Display::Guard lock;` in `espuck`) before calling LVGL or `lvly::` APIs from non-LVGL threads.

---

## 6. Submodule Extraction Recipe

When ready to extract `src/lvly/` into its own repository (e.g., `deps/lvglpp/`):

1. Move `src/lvly/` → `<new-repo>/src/lvly/` (keep `src/lvly/obj_test.cpp` under `<new-repo>/tests/` or omit it from the library target).
2. Add a minimal `CMakeLists.txt` (`add_library(lvglpp STATIC ...)` with `target_include_directories(lvglpp PUBLIC src)` and `target_link_libraries(lvglpp PUBLIC lvgl)`), plus an optional `idf_component.yml` / `CMakeLists.txt` `idf_component_register(...)` branch for ESP-IDF.
3. Add the repo as a git submodule under `deps/` and point `main/CMakeLists.txt` and `sdlmain/CMakeLists.txt` at it — all `#include "ui/..."` and `#include "ui/composite/..."` paths remain unchanged.

---

## 8. Building & Testing

### ESP-IDF Component
Add `lvly` as a component (e.g. git submodule under `deps/lvly` with `EXTRA_COMPONENT_DIRS "deps"), then list `lvly` in `REQUIRES` in your component's `CMakeLists.txt`.

### Host / Desktop CMake
```cmake
add_subdirectory(deps/lvly lvly)
target_link_libraries(my_app PRIVATE lvly::lvly)
```

### Standalone Headless Unit Tests (No SDL2 Required)
```bash
cmake -G Ninja -S . -B build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build --target lvly_tests
ctest --test-dir build --output-on-failure

# Minimal-config #if LV_USE_* compile-guard check:
cmake -G Ninja -S . -B build_minimal -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DLV_BUILD_CONF_PATH=tests/lv_conf_minimal.h -DLVLY_MINIMAL_CONFIG_TEST=ON
cmake --build build_minimal --target lvly_minimal_config_test
ctest --test-dir build_minimal --output-on-failure
```
