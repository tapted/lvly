# UI Component Library Guidelines (LVGL C++ Wrappers)

This document captures the architectural patterns, "gotchas", and best practices for creating and maintaining the custom C++ wrappers around LVGL objects in this project. 

This should be read by any human or AI agent attempting to create a new UI widget (e.g., sliders, dropdowns, custom panels) or modifying existing ones like `ui::Spinbox` or `ui::Button`.

## 1. The Core Architecture: Root Container vs. Internal Widget

Almost all complex custom widgets inherit from the CRTP base class `Obj<T>` (e.g., `class Spinbox : public Obj<Spinbox>`). 

When you do this, the base class automatically creates a "Root Object" (`lv_obj_t* lv_obj_`). 
**Crucial Concept:** For complex widgets, `lv_obj_` should act *only* as an invisible wrapper/container. The actual LVGL functional widget (e.g., the text area, the spinbox) is created as a **child** of `lv_obj_`.

```cpp
Spinbox::Spinbox(lv_obj_t* parent) : Obj(lv_obj_create(parent)) {
  // 1. Strip the root container of default styles
  lv_obj_remove_style_all(lv_obj_); 
  
  // 2. Create the ACTUAL widget as a child
  spinbox_obj_ = lv_spinbox_create(lv_obj_);
}
```

## 2. The Routing Rule (Overriding Base Methods)

Because your class inherits from `Obj<T>`, it inherits standard styling methods like `.size()`, `.text_align()`, and `.text_color()`. By default, these apply to the **Root Container** (`lv_obj_`). 

If a user calls `my_spinbox->text_color(0xFF0000)`, it will apply to the invisible container and do nothing to the text inside the internal `spinbox_obj_`.

**Rule:** You MUST override styling methods in your header file to explicitly route them to the internal functional widget.

```cpp
// In your header (e.g., spinbox.h)

// OVERRIDE: Route text styling to the internal spinbox_obj_
Spinbox& text_align(Align align = Align::Center, lv_style_selector_t selector = 0) {
  lv_obj_set_style_text_align(spinbox_obj_, to_lv_text_align(align), selector);
  return *this;
}

// OVERRIDE: Intercept sizing to manage both container and internal widget
Spinbox& size(lv_coord_t width, lv_coord_t height = LV_SIZE_CONTENT) {
  // Set the wrapper container's size using the base class
  Obj<Spinbox>::size(width, height);

  // Force the internal widget to natural font height to allow Flexbox 
  // to center it vertically.
  lv_obj_set_height(spinbox_obj_, LV_SIZE_CONTENT);
  return *this;
}
```

## 3. Flexbox is Mandatory for Sub-elements

Never use absolute positioning (`lv_obj_set_pos`) for internal sub-elements like increment/decrement buttons around a text field. Always turn the Root Container into a Flexbox.

```cpp
// Make the root container a flex row
lv_obj_set_layout(lv_obj_, LV_LAYOUT_FLEX);
lv_obj_set_flex_flow(lv_obj_, LV_FLEX_FLOW_ROW);
lv_obj_set_flex_align(lv_obj_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

// Make the internal widget act as a spring to fill remaining space
lv_obj_set_flex_grow(spinbox_obj_, 1);
```
This guarantees perfect vertical centering and dynamic resizing without manual math.

## 4. Method Chaining

All public configuration and styling methods must return a reference to the class (`return *this;`). This enables the declarative UI syntax used throughout the application:

```cpp
my_spinbox->size(200, 60)
          ->text_align(ui::Align::RightMid)
          ->text_color(0xFFD700)
          ->value(100);
```

## 5. LVGL Internal State "Gotchas"

LVGL is highly protective of its internal state machines, especially on inputs (Text Areas, Spinboxes, Rollers). 

If you are writing a class that dynamically alters LVGL constraints (e.g., dynamically changing the `digit_format` of a spinbox so it expands and shrinks without leading zeros), be aware of **State Resetting**:
* **Issue:** When you reduce a spinbox's digit count, LVGL silently and permanently clamps its internal `range_max` to fit the new digit count. If you try to increase the value later, LVGL blocks it.
* **Solution:** Aggressive state restoration. If you change a fundamental property of a complex widget, explicitly re-apply bounds, steps, and cursors *immediately* afterwards before returning control.

```cpp
// Example of aggressive state restoration from Spinbox:
lv_spinbox_set_digit_format(spinbox_obj_, digit_count_, 0);

// CRITICAL: Restore the range after formatting, or LVGL leaves it permanently clamped!
lv_spinbox_set_range(spinbox_obj_, min_val_, max_val_);
lv_spinbox_set_step(spinbox_obj_, target_step);
```

## 6. Event Handlers and the Context Pointer (`this`)

When attaching C++ lambdas to LVGL events (like button clicks), ensure you capture `this` safely. 

```cpp
btn_->on_click([this] { 
  // Safe to access class members here
  int32_t val = get_value();
  value(val + 10); 
});
```
Because the `ui::Button` and `ui::Spinbox` C++ objects mirror the lifespan of the underlying LVGL objects (via LVGL's garbage collection / parent-child deletion tree), capturing `[this]` is memory-safe as long as the C++ wrapper isn't manually deleted out from under the LVGL object.