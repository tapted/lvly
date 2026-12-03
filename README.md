# UI Component Library Guidelines (LVGL C++ Wrappers)

This document captures the architectural patterns, lifetime rules, and API reference for the C++ wrappers around LVGL v9 objects in `src/ui/`.

## 1. Core Architecture: Non-Owning Value Handles

All widgets inherit from `ui::ObjBase` via the CRTP base `ui::Obj<T>` (e.g., `class Label : public Obj<Label>`):

- **4-byte non-owning handle:** `ObjBase` holds only `lv_obj_t* lv_obj_ = nullptr;` — no `virtual` destructor, no `new`, and no per-object `LV_EVENT_DELETE` hook.
- **LVGL owns widget deletion:** Deleting a parent `lv_obj_t*` (or transitioning screens via `lv_screen_load_anim(..., auto_del=true)`) recursively deletes all child LVGL widgets. Destroying a C++ wrapper does **not** delete its underlying `lv_obj_t*`.
- **Explicit mid-screen teardown:** When tearing down a sub-view mid-screen (e.g., `RegistrationUI` or `LobbyScreen::game_roller_`), call `.destroy()` explicitly — it deletes the LVGL object (and its children) and nulls the handle (`bool(widget) == false`).

### Stateless vs. Stateful Widgets

Widgets fall into two categories enforced at compile time:

| Category | Widgets | Construction | Copying / Moving |
| :--- | :--- | :--- | :--- |
| **Stateless handles** | `Object`, `Label`, `Button`, `Roller`, `LedRing`, `SliderButton` | Value member + `.emplace(parent)`, **or** fire-and-forget `ui::Widget::create(parent)` | Copyable & movable (safe to capture by value in lambdas) |
| **Stateful / composite** | `Spinbox`, `LabelSwitch`, `ConfirmModal`, `Canvas`, `Table`, `ArcButton`, `NeonArcButton`, `BevelArcButton` | Value member + `.emplace(parent)` only | Non-copyable, non-movable (guarantees `this` pointer stability for LVGL callbacks) |

> **Why `::create(parent)` instead of a 1-arg constructor?**
> Stateless handles are copyable, so a 1-arg `Object(const ObjBase& parent)` constructor would collide with the copy constructor `Object(const Object&)` whenever the parent is also an `ui::Object`. Using `.emplace(parent)` for members and `::create(parent)` for temporaries makes creation, wrapping (`Object::wrap(lv_obj)`), and handle copying 100% unambiguous.

### Example: Value Members & Fire-and-Forget Temporaries

```cpp
// In class header:
ui::Object container_;
ui::Label title_;
ui::Button start_btn_;
ui::Spinbox amount_;

// In constructor / build_ui():
container_.emplace(parent_screen).size(LV_PCT(100), LV_PCT(100)).container();

title_.emplace(container_)
    .text_static("Ready")
    .text_color(0x00FF00)
    .pos(ui::Align::TopMid, 0, 20);

// Fire-and-forget static label (no member variable, no heap allocation, no LV_EVENT_DELETE):
ui::Label::create(container_)
    .text_static("chips")
    .text_color(0xFFD700)
    .pos(ui::Align::TopMid, 0, 50);

start_btn_.emplace(container_)
    .label_static("Start")
    .size(150, 50)
    .pos(ui::Align::Center)
    .on_click([this] { start(); });

amount_.emplace(container_).size(300, 60, 40).range(0, 1000).step(10).value(50);
```

### Visibility Helpers

```cpp
ui::hide(welcome_menu_, back_btn_);
ui::show(action_container_);
```

## 2. Two-Tier Event Management

`ObjBase::on_event(filter, fn)` and single-slot helpers (`Button::on_click`, `SliderButton::on_click`, `ArcButton::on_click`, `LabelSwitch::on_change`) automatically choose the lowest-overhead storage at compile time:

1. **Zero-allocation fast path (`0` heap, `0` `std::function`, `0` `LV_EVENT_DELETE`):**
   - Captureless lambdas (`[] { ... }`) use a static C thunk with `user_data = nullptr`.
   - Trivially-copyable, trivially-destructible functors with `sizeof(F) <= sizeof(void*)` (including `[this] { ... }` on both 32-bit ESP32-S3 and 64-bit desktop) are packed directly into LVGL's `void* user_data` via `std::bit_cast`.
2. **LVGL-owned heap fallback:**
   - Larger captures (e.g., `[this, hex]`, `[this, dead_puck]`) or non-trivial types (`std::function`, `FlexCallback`) allocate a typed `HeapCallbackNode<F>` (no `std::function` indirection) and attach an `LV_EVENT_DELETE` cleanup callback on *that object only*.
   - Re-entrancy is guarded (`invoke_depth` + `pending_destroy`) so callbacks that delete their own widget or replace their own `on_click` handler while executing are memory-safe.
3. **Single-slot replacement:**
   - `Button`, `SliderButton`, `ArcButton`, and `LabelSwitch` store a single 4-byte `lv_event_dsc_t*`. Calling `on_click(new_cb)` removes the previous descriptor and frees any fallback node immediately. Passing `nullptr` clears the handler.

## 3. Layouts, Styling & LVGL Gotchas

- **Flexbox for internal layout:** Use `ui::Object` with `layout(LV_LAYOUT_FLEX)`, `flex_flow(...)`, and `flex_align(...)` rather than manual coordinates for internal sub-elements.
- **Routing rule for composite widgets:** If a composite widget's text lives in an internal child (e.g., `Spinbox`, `LabelSwitch`), override `text_color()`, `text_font()`, etc. in the composite class to forward styling to the child.
- **Spinbox digit-format clamping:** Changing `lv_spinbox_set_digit_format` resets LVGL's internal range/step; `ui::Spinbox::update_digit_format()` re-applies `min_val_`, `max_val_`, and `step` immediately afterwards.
- **Thread safety:** Always hold a `halpp::Display::Guard lock;` before calling LVGL or `ui::` APIs from non-LVGL threads.

## 4. API Quick Reference

- **`ObjBase` (`ui/obj.h`):** `get_lv_obj()`, `explicit operator bool()`, `delete_all_children()`, `destroy()`, `on_event(filter, fn)`, `remove_event(dsc)`, `ObjBase::hide/show({...})`, free `ui::hide(...)` / `ui::show(...)`.
- **`Obj<T>` (`ui/obj.h`):** `set_state`, `set_flag`, `scrollable`, `hidden`, `clickable`, `disable`, `is_hidden`, `scrollbar_mode`, `size`, `pos`, `center_on_parent`, `move_foreground`, `radius`, `bg_color`, `bg_opa`, `text_color`, `text_font`, `text_align`, `border_width`, `border_color`, `pad_*`, `margin_*`, `remove_style_all`, `container`.
- **Stateless handles:** `Object` (`create`, `emplace`, `adopt`, `wrap`, `layout`, `flex_flow`, `flex_align`, `pad_row`, `get_children`), `Label` (`text_static`, `text_str`, `text_fmt`), `Button` (`label_static`, `label_str`, `on_click`), `SliderButton` (`label`, `on_click`), `Roller` (`options`, `visible_row_count`, `selected`, `get_selected`, `set_selected`), `LedRing` (`set_color`).
- **Stateful / composite widgets:** `Table` (`wrap_mode`, `col_width`, `col_widths`, `cell_padding`, `data`, `data_mapped`), `Canvas` (`init`, `color`, `clear`, `fast_clear`, `fast_draw_*`, `Canvas::Layer`), `Spinbox` (`size`, `hide_arrows`, `pad_text`, `value`, `step`, `range`, `get_value`, `text_*`), `LabelSwitch` (`labels`, `state`, `is_on`, `on_change`, `text_*`), `ConfirmModal` (`emplace(config)`, `message`, `on_confirm`, `on_cancel`, `show`, `hide`), `ArcButton` / `NeonArcButton` / `BevelArcButton` (`angles`, `radii`, `color`, `label`, `label_static`, `label_font`, `label_color`, `pad_row`, `baseline_offset`, `on_click`, `render_to_canvas`).
- **Timers (`ui/delayed_event.h`):** `DelayedEvent` (`set`, `restart`, `clear`, `is_set`, `invoke`, `run_once`).
