# `lvly`

**Modern C++26 zero-overhead value-handle wrappers for LVGL v9.6+.**

![C++26](https://img.shields.io/badge/C%2B%2B-26-blue?logo=cplusplus)
![LVGL](https://img.shields.io/badge/LVGL-v9.6%2B-orange)
![ESP-IDF](https://img.shields.io/badge/ESP--IDF-5.4%2B-E7352C?logo=espressif)
![Dependencies](https://img.shields.io/badge/dependencies-LVGL%20only-brightgreen)

`lvly` turns verbose, repetitive LVGL C boilerplate into concise, type-safe, fluent C++26 — **without paying for heap wrappers, vtables, `std::function`, or per-widget delete hooks**. Every core handle is literally the size of a single `lv_obj_t*` (`4 bytes` on 32-bit MCUs), every style/layout struct inlines down to the exact `lv_obj_set_style_*` calls you use, and `[this]` event lambdas pack directly into LVGL's `void* user_data` with **zero heap allocations**.

Designed for resource-constrained microcontrollers (like ESP32-S3) and host/desktop simulators alike, `lvly` works out of the box as both an **ESP-IDF component** and a **standalone CMake static library** (`lvly::lvly`), with a headless GoogleTest suite that runs in under a second with **no SDL2 required**.

---

## At a Glance: `lvly` vs. Raw LVGL C

Building a styled flex panel with a title, a rounded button with border/shadow and a member click handler, and a caption:

### With `lvly` (C++26)

```cpp
#include "lvly/button.h"
#include "lvly/container.h"
#include "lvly/label.h"

void MyScreen::build(lv_obj_t* parent) {
  using namespace lvly::literals;

  root_.emplace(parent).fill_parent().flex_column({.gap = 12}).pad({.hor = 20, .ver = 16});

  title_.emplace(root_)
      .text_static("Ready to Launch")
      .text_color(0x00E676);

  start_btn_.emplace(root_)
      .label_static("Start")
      .size(80_pct, 48)
      .bg_color(0x4682B4)
      .radius(12)
      .border({.width = 2, .color = 0xFFFFFF, .opa = 0.5f})
      .shadow({.width = 12, .color = 0x000000, .opa = 0.4f, .ofs_y = 4})
      .on_click([this] { start(); });

  // Fire-and-forget child: zero heap wrapper, owned by LVGL's parent tree
  lvly::Label::create(root_).text_static("Tap to begin").text_color(0x8A94A6);
}
```

### Equivalent Raw LVGL C

```c
static void on_start_clicked(lv_event_t* e) {
  auto* self = static_cast<MyScreen*>(lv_event_get_user_data(e));
  self->start();
}

void MyScreen::build(lv_obj_t* parent) {
  root_ = lv_obj_create(parent);
  lv_obj_remove_style_all(root_);
  lv_obj_set_scrollable(root_, false);
  lv_obj_set_clickable(root_, false);
  lv_obj_set_size(root_, LV_PCT(100), LV_PCT(100));
  lv_obj_set_flex_flow(root_, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(root_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(root_, 12, 0);
  lv_obj_set_style_pad_hor(root_, 20, 0);
  lv_obj_set_style_pad_ver(root_, 16, 0);

  title_ = lv_label_create(root_);
  lv_label_set_text_static(title_, "Ready to Launch");
  lv_obj_set_style_text_color(title_, lv_color_hex(0x00E676), 0);

  start_btn_ = lv_button_create(root_);
  lv_obj_set_size(start_btn_, LV_PCT(80), 48);
  lv_obj_set_style_bg_color(start_btn_, lv_color_hex(0x4682B4), 0);
  lv_obj_set_style_radius(start_btn_, 12, 0);
  lv_obj_set_style_border_width(start_btn_, 2, 0);
  lv_obj_set_style_border_color(start_btn_, lv_color_hex(0xFFFFFF), 0);
  lv_obj_set_style_border_opa(start_btn_, LV_OPA_50, 0);
  lv_obj_set_style_shadow_width(start_btn_, 12, 0);
  lv_obj_set_style_shadow_color(start_btn_, lv_color_hex(0x000000), 0);
  lv_obj_set_style_shadow_opa(start_btn_, LV_OPA_40, 0);
  lv_obj_set_style_shadow_offset_y(start_btn_, 4, 0);
  lv_obj_t* btn_lbl = lv_label_create(start_btn_);
  lv_label_set_text_static(btn_lbl, "Start");
  lv_obj_center(btn_lbl);
  lv_obj_add_event_cb(start_btn_, on_start_clicked, LV_EVENT_CLICKED, this);

  lv_obj_t* caption = lv_label_create(root_);
  lv_label_set_text_static(caption, "Tap to begin");
  lv_obj_set_style_text_color(caption, lv_color_hex(0x8A94A6), 0);
}
```

Both compile down to the **exact same LVGL calls** — `start_btn_.on_click([this] { start(); })` packs `this` straight into `user_data` with a static C trampoline, attaching zero extra delete hooks and allocating zero bytes on the heap.

---

## Key Features

- **4-Byte Non-Owning Handles:** `sizeof(lvly::Obj) == sizeof(lv_obj_t*)`. No `virtual` destructor, no `new`/`std::unique_ptr` wrapper objects, and no per-widget `LV_EVENT_DELETE` bookkeeping. LVGL's parent tree owns deletion.
- **C++26 Deducing `this` Fluent Chaining:** Every base method on `lvly::Obj` preserves the exact derived widget type — even across multi-level hierarchies (`Container : Object`, `NeonArcButton : ArcButton`) — without CRTP boilerplate.
- **Two-Tier Zero-Alloc Event Callbacks:** Captureless lambdas (`[]`) and pointer-sized trivially-copyable functors (`[this]`) pack directly into LVGL's `void* user_data` via `std::bit_cast`. Larger captures transparently fall back to an LVGL-owned, re-entrancy-safe heap node freed automatically on `LV_EVENT_DELETE` or handler replacement.
- **Designated-Initializer Style & Layout Configs:** Compact, readable `pad(...)`, `margin(...)`, `flex_row(...)`, `flex_column(...)`, `border(...)`, `outline(...)`, `shadow(...)`, and `transform(...)` structs with `lvly::Color`, `lvly::Opa`, `lvly::Content`, `lvly::Full`, and `80_pct` literals.
- **Modular & Strippable (`#if LV_USE_*`):** Every widget header and translation unit is guarded by its `LV_USE_*` config macro, so disabled LVGL widgets compile away completely.
- **Zero External Dependencies:** Depends only on LVGL v9.6+ (with optional `esp_heap_caps.h` PSRAM support automatically enabled under `ESP_PLATFORM`).
- **Escape Hatch Everywhere:** `widget.get_lv_obj()` returns the underlying `lv_obj_t*` whenever you want to call an unwrapped LVGL API directly.

---

## Widget Catalog

### Core (`src/lvly/`)
| Header | Class / Utility | Purpose |
| :--- | :--- | :--- |
| `lvly/obj.h` | `Obj`, `hide(...)`, `show(...)` | 4-byte base handle, styles, layout, flags, events, tree & `children()` range |
| `lvly/types.h` | `Color`, `Opa`, `Edges`, `FlexPreset`, `BorderConfig`, `ShadowConfig`, `TransformConfig`, `lvly::literals` | Zero-overhead value types and designated-initializer configs |
| `lvly/callback.h` | `EventCallback`, `NullableEventCallback` | Two-tier zero-alloc / re-entrancy-safe LVGL event callback packing |
| `lvly/object.h` | `Object` | Base `lv_obj` widget (`create`, `emplace`, `wrap`) |
| `lvly/container.h` | `Container` | Transparent, non-scrollable `Object` defaulting to `Content × Content`, plus `Container::row` / `Container::column` |
| `lvly/screen.h` | `Screen` | Top-level screen handle (`create`, `active`, `load`, `load_anim`) |
| `lvly/delayed_event.h` | `DelayedEvent` | RAII one-shot LVGL timer (`set`, `restart`, `clear`, `run_once`) |
| `lvly/fmt.h` | `lvly::fmt::to_string`, `format`, `format_to`, `format_value` | Zero-locale, zero-`<format>` formatting (`std::to_chars` + `vsnprintf`) |

### 1:1 LVGL Widgets (`src/lvly/`)
`Arc` · `Bar` · `Button` · `Canvas` (with `Canvas::Layer` RAII + fast 16-bit/L8 pixel primitives & save/restore) · `Chart` (`ChartSeries`) · `Checkbox` · `Dropdown` · `Image` · `Label` · `Led` · `Line` · `QrCode` · `Roller` (with `step()` wrap/clamp) · `Slider` · `Spinner` · `Switch` · `Table` (with `lvly::fmt` `data()` & column-wrap helpers)

### Composite Widgets (`src/lvly/composite/`)

See the **[Composite Widgets Guide](src/lvly/composite/README.md)** for full API details, LVGL config guards, and usage examples.

| Header | Class | Description |
| :--- | :--- | :--- |
| `epd_menu.h` | `EpdMenu` | High-contrast single-button hierarchical e-Paper menu with minimal 2-circle selection invalidation for partial updates |
| `confirm_modal.h` | `ConfirmModal` | Full-screen dimmed confirmation overlay with auto-hide confirm/cancel callbacks |
| `label_switch.h` | `LabelSwitch` | Tappable labeled toggle row with `on_change` |
| `page_menu.h` | `PageMenu` | Multi-page navigation menu with styled nav cards and high-contrast back pill (modern replacement for deprecated `lv_menu`) |
| `slider_button.h` | `SliderButton` | Slide-to-unlock button preventing accidental taps |
| `spinbox.h` | `Spinbox` | Numeric stepper with `+/-` and `×10`/`÷10` digit-shift buttons, range clamping, and auto-sizing |
| `arc_button.h` | `ArcButton` | Round-display radial sector button base with custom polar `LV_EVENT_HIT_TEST` |
| `neon_arc_button.h` | `NeonArcButton` | Glowing arc button rendered to a shared `Canvas` with press flash overlay |
| `bevel_arc_button.h` | `BevelArcButton` | Beveled/masked arc button with press animation |
| `led_ring.h` | `LedRing` | Circular perimeter indicator ring for round displays |

---

## Architecture & Lifetime Model

- **LVGL owns widget deletion:** Deleting a parent `lv_obj_t*` (or loading a new screen with `auto_del = true`) recursively deletes all children. Destroying a C++ wrapper does **not** delete its underlying `lv_obj_t*`.
- **Mid-screen teardown:** Call `.destroy()` to delete an LVGL object (and its children) and null the handle (`bool(w) == false`), or `.detach()` to clear a handle after its parent cleared its children.
- **Visibility helpers:** `lvly::hide(a, &b, c)` and `lvly::show(a, b)` accept any mix of `Obj&`, `Obj*`, `nullptr`, and detached handles.

### Stateless vs. Stateful Widgets

| Category | Widgets | Construction | Copy / Move |
| :--- | :--- | :--- | :--- |
| **Stateless handle** | `Object`, `Container`, `Screen`, `Label`, `Button`, `Arc`, `Image`, `Roller`, `Switch`, `Slider`, `Bar`, `Checkbox`, `Dropdown`, `Spinner`, `Line`, `Led`, `Chart`, `QrCode`, `LedRing`, `SliderButton` | Value member + `.emplace(parent)`, **or** fire-and-forget `lvly::Widget::create(parent)` | Copyable & movable (safe to capture by value in lambdas) |
| **Stateful / composite** | `Table`, `Canvas`, `Spinbox`, `LabelSwitch`, `ConfirmModal`, `PageMenu`, `EpdMenu`, `ArcButton`, `NeonArcButton`, `BevelArcButton` | Value member + `.emplace(parent)` | Non-copyable, non-movable (guarantees `this` stability for LVGL callbacks) |

> **Why `::create(parent)` instead of a 1-arg constructor?**
> Stateless handles are copyable, so a 1-arg `Object(const Obj& parent)` constructor would collide with the copy constructor `Object(const Object&)` whenever the parent is also an `lvly::Object`. Using `.emplace(parent)` for members, `::create(parent)` for fire-and-forget children, and `Object::wrap(lv_obj)` for existing pointers keeps every intent unambiguous.

---

## Two-Tier Event Management

`Obj::on_event(filter, fn)` and single-slot helpers (`Button::on_click`, `Switch::on_value_changed`, `Roller::on_value_changed`, etc.) pick the cheapest storage automatically at compile time:

1. **Zero-allocation fast path (`0` heap, `0` `std::function`, `0` `LV_EVENT_DELETE`):**
   - Captureless lambdas (`[] { ... }`) use a static C thunk with `user_data = nullptr`.
   - Trivially-copyable, trivially-destructible functors with `sizeof(F) <= sizeof(void*)` (such as `[this] { ... }`) are packed directly into LVGL's `void* user_data` via `std::bit_cast`.
2. **LVGL-owned heap fallback:**
   - Larger captures (e.g., `[this, id, color]`) or non-trivial functors allocate a typed `HeapCallbackNode<F>` and attach an `LV_EVENT_DELETE` hook on *that object only*.
   - Re-entrancy is guarded (`invoke_depth` + `pending_destroy`) so callbacks that replace their own handler or destroy their own widget while running are completely memory-safe.
3. **Single-slot replacement & clearing:**
   - Single-slot helpers store one `lv_event_dsc_t*`. Calling `on_click(new_cb)` removes the old descriptor and frees any heap node immediately; passing `nullptr` clears the handler.

---

## Quick Start

### 1. ESP-IDF Component

Add `lvly` as a git submodule (e.g. under `deps/lvly` with `set(EXTRA_COMPONENT_DIRS "deps")` in your root `CMakeLists.txt`), then add `lvly` to `REQUIRES` in your component's `CMakeLists.txt`:

```cmake
idf_component_register(
    SRCS "main.cpp"
    REQUIRES lvly
)
```

`idf_component.yml` automatically declares the `lvgl/lvgl` (`^9.6.0`) dependency. Ensure your project compiles with C++26 (`gnu++26`).

### 2. Host / Desktop CMake

`lvly` automatically reuses your existing `lvgl::lvgl` or `lvgl` target:

```cmake
set(LVLY_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/lvly lvly)

target_link_libraries(my_app PRIVATE lvly::lvly)
```

### 3. Standalone Headless Unit Tests (No SDL2 Required)

`lvly` ships with a self-contained headless LVGL v9.6 test harness (360×360 in-memory display + no-op flush callback) using GoogleTest + ASan/UBSan:

```bash
# Full unit test suite (22 test suites, runs in ~0.5s)
cmake -G Ninja -S . -B build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build --target lvly_tests
ctest --test-dir build --output-on-failure

# Minimal-config compile-guard test (all optional LV_USE_* widgets disabled)
cmake -G Ninja -S . -B build_minimal -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DLV_BUILD_CONF_PATH=tests/lv_conf_minimal.h -DLVLY_MINIMAL_CONFIG_TEST=ON
cmake --build build_minimal --target lvly_minimal_config_test
ctest --test-dir build_minimal --output-on-failure
```

---

## Notes & Tips

- **Thread safety:** LVGL is not thread-safe — always hold your display mutex before calling `lvly::` APIs from background or network threads.
- **Composite fonts:** Composites like `ArcButton` default to LVGL's active theme font (`nullptr`); pass `.label_font(&my_font)` when you want a custom font.
- **`LedRing` auto-sizing:** `LedRing::emplace(parent, 0)` derives its diameter from `min(parent_w, parent_h) - 20` (falling back to the display's smaller dimension minus 20 px).
- **Custom composites:** If a composite widget stores its label in an internal child (like `Spinbox` or `LabelSwitch`), override `text_color()`, `text_font()`, etc. to forward styling to that child.
