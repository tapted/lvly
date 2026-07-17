# UI Component Library Guidelines (LVGL C++ Wrappers)

This document captures the architectural patterns, "gotchas", and best practices for creating and maintaining the custom C++ wrappers around LVGL objects in this project.

This should be read by any human or AI agent attempting to write UI code using this library, create a new UI widget (e.g., sliders, custom panels), or modify existing ones.

## 1. Core Architecture: Base Methods and Styling

Almost all complex custom widgets inherit from the CRTP base class `Obj<T>` (e.g., `class Spinbox : public Obj<Spinbox>`).
This provides a fluid, chainable, declarative API for setting styling, layout, and event handlers on any widget.

Because of this inheritance, **every widget supports core styling out of the box:**

```
my_button->size(200, 60)
         ->pos(ui::Align::Center, 0, -20)
         ->bg_color(0x333333)
         ->radius(8)
         ->text_color(0xFFFFFF)
         ->hidden(false);
```

### The Root Container vs. Internal Widget

When you inherit from `Obj<T>`, the base class automatically creates a "Root Object" (`lv_obj_t* lv_obj_`).
**Crucial Concept:** For complex widgets, `lv_obj_` acts *only* as an invisible wrapper/container. The actual LVGL functional widget (e.g., the text area, the spinbox) is created as a **child** of `lv_obj_`.

### The Routing Rule (For Library Developers)

If a user calls `my_spinbox->text_color(0xFF0000)`, the base `Obj<T>` applies it to the root container. If the text actually lives in an internal child widget, you MUST override styling methods in your header file to explicitly route them to the internal functional widget.

```
// OVERRIDE: Route text styling to the internal spinbox_obj_
Spinbox& text_align(Align align = Align::Center, lv_style_selector_t selector = 0) {
  lv_obj_set_style_text_align(spinbox_obj_, to_lv_text_align(align), selector);
  return *this;
}
```

## 2. Layouts and Positioning

### Flexbox is Mandatory for Sub-elements

Never use absolute positioning (`lv_obj_set_pos`) for internal sub-elements (like increment/decrement buttons around a text field). Always turn the Root Container into a Flexbox.
Use `ui::Object` as your primary layout container.

```
// Example of building a horizontal flexbox container
auto container = new ui::Object(parent);
container->size(LV_PCT(100), LV_SIZE_CONTENT)
         ->flex_flow(LV_FLEX_FLOW_ROW)
         ->flex_align(LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER)
         ->pad_all(10);
```

### Method Chaining

All public configuration and styling methods return a reference to the class (`return *this;`). This enables the declarative UI syntax used throughout the application.

## 3. LVGL Internal State "Gotchas"

LVGL is highly protective of its internal state machines, especially on inputs (Text Areas, Spinboxes, Rollers).

If you are writing a class that dynamically alters LVGL constraints (e.g., dynamically changing the `digit_format` of a spinbox), be aware of **State Resetting**:

- **Issue:** When you reduce a spinbox's digit count, LVGL silently and permanently clamps its internal `range_max` to fit the new digit count. If you try to increase the value later, LVGL blocks it.
- **Solution:** Aggressive state restoration. If you change a fundamental property of a complex widget, explicitly re-apply bounds, steps, and cursors *immediately* afterwards.

## 4. Event Handlers and Memory Safety

When attaching C++ lambdas to LVGL events, ensure you capture `this` safely.

```
btn_->on_click([this] { 
  int32_t val = get_value();
  value(val + 10); 
});
```

Because the `ui::Button` and `ui::Spinbox` C++ objects mirror the lifespan of the underlying LVGL objects (via LVGL's garbage collection), capturing `[this]` is memory-safe as long as the C++ wrapper isn't manually deleted out from under the LVGL object.

## 5. Usage Examples

### Example 1: Basic Interactivity (Buttons and Labels)

```
auto label = new ui::Label(screen);
label->text("Ready")
     ->text_color(0x00FF00)
     ->pos(ui::Align::TopMid, 0, 20);

auto btn = new ui::Button(screen);
btn->label("Start Process")
   ->size(150, 50)
   ->pos(ui::Align::Center)
   ->on_click([label](lv_event_t* e) {
       label->text("Running...");
   });
```

### Example 2: Modals and Prompts

```
ui::ConfirmModalConfig config;
config.parent = lv_layer_top();
config.message = "Are you sure you want to delete this?";
config.confirm_text = "Delete";
config.cancel_text = "Cancel";

auto modal = new ui::ConfirmModal(config);
modal->on_confirm([](lv_event_t* e) {
       // Proceed with deletion
     })
     ->on_cancel([](lv_event_t* e) {
       // Cancel logic (Modal auto-hides itself)
     })
     ->show();
```

### Example 3: Populating a Table dynamically

```
auto table = new ui::Table(screen);
table->size(300, LV_SIZE_CONTENT)
     ->col_widths({150, 150})
     ->center_on_parent();

std::vector<int> sensor_data = {45, 60, 85, 100};

// Map integers directly to table cells using standard format strings
table->data(sensor_data, "Temp: {}°C");
```

## 6. API Reference

*This section is an auto-generated verbatim copy of the public interfaces from the library's header files. Use this as a cheat-sheet for available methods.*

### Base Types & Callbacks

```
// From obj.h
enum class Align {
  Default, TopLeft, TopMid, TopRight, BottomLeft, BottomMid, BottomRight, 
  LeftMid, RightMid, Center, OutTopLeft, OutTopMid, OutTopRight, 
  OutBottomLeft, OutBottomMid, OutBottomRight, OutLeftTop, OutLeftMid, 
  OutLeftBottom, OutRightTop, OutRightMid, OutRightBottom
};

class ObjBase {
 public:
  using EventToken = std::list<Callback>::iterator;
  static void hide(std::initializer_list<ObjBase*> objects);
  static void show(std::initializer_list<ObjBase*> objects);
  virtual ~ObjBase();
  lv_obj_t* get_lv_obj();
  EventToken on_event(lv_event_code_t filter, Callback::func_t callback);
  void remove_event(EventToken token);
  void delete_all_children();
  void remove_from_parent();
};

template <typename T>
class Obj : public ObjBase {
 public:
  using Size = std::pair<lv_coord_t, lv_coord_t>;
  using Position = std::tuple<Align, lv_coord_t, lv_coord_t>;

  T* operator->();
  const T* operator->() const;
  T& release();
  T& set_state(lv_state_t state, bool enabled = true);
  T& set_flag(lv_obj_flag_t flag, bool enabled = true);
  T& scrollable(bool scrollable = true);
  T& hidden(bool hidden = true);
  T& clickable(bool clickable = true);
  T& disable(bool disable = true);
  bool is_hidden() const;
  
  T& scrollbar_mode(lv_scrollbar_mode_t mode);
  T& size(lv_coord_t width, lv_coord_t height = LV_SIZE_CONTENT);
  T& pos(Align align, lv_coord_t x_offset = 0, lv_coord_t y_offset = 0);
  T& center_on_parent();
  T& move_foreground();
  T& radius(lv_coord_t radius = LV_RADIUS_CIRCLE, lv_style_selector_t selector = 0);
  T& bg_color(lv_color_t color, lv_style_selector_t selector = 0);
  T& bg_color(uint32_t hex, lv_style_selector_t selector = 0);
  T& bg_opa(int opa, lv_style_selector_t selector = 0);
  T& bg_opa(float opa, lv_style_selector_t selector = 0);
  T& text_color(lv_color_t color, lv_style_selector_t selector = 0);
  T& text_color(uint32_t hex, lv_style_selector_t selector = 0);
  T& text_font(const lv_font_t* font, lv_style_selector_t selector = 0);
  T& text_align(Align align = Align::Center, lv_style_selector_t selector = 0);
  T& border_width(int32_t width, lv_style_selector_t selector = 0);
  T& border_color(lv_color_t color, lv_style_selector_t selector = 0);
  T& border_color(uint32_t hex, lv_style_selector_t selector = 0);
  T& pad_all(lv_coord_t value, lv_style_selector_t selector = 0);
  T& pad_gap(lv_coord_t value, lv_style_selector_t selector = 0);
  T& pad_bottom(lv_coord_t value, lv_style_selector_t selector = 0);
  T& pad_top(lv_coord_t value, lv_style_selector_t selector = 0);
  T& pad_left(lv_coord_t value, lv_style_selector_t selector = 0);
  T& pad_right(lv_coord_t value, lv_style_selector_t selector = 0);
  T& margin_all(lv_coord_t value, lv_style_selector_t selector = 0);
  T& margin_top(lv_coord_t value, lv_style_selector_t selector = 0);
  T& margin_bottom(lv_coord_t value, lv_style_selector_t selector = 0);
  T& remove_style_all();
  T& container();
};

// From callback.h
class FlexCallback {
 public:
  std::function<void(lv_event_t*)> func;
  FlexCallback() = default;
  FlexCallback(std::nullptr_t);
  template <typename F> FlexCallback(F f); // Takes void or lv_event_t* lambdas safely
  operator bool() const;
  void operator()(lv_event_t* e) const;
};

class Callback {
 public:
  using func_t = FlexCallback;
  Callback(ObjBase* obj, func_t cb, lv_event_code_t filter = LV_EVENT_ALL);
  ~Callback();
  void invoke(lv_event_t* e);
};

// From delayed_event.h
class DelayedEvent {
 public:
  DelayedEvent() = default;
  ~DelayedEvent();
  static void run_once(uint32_t delay_ms, std::function<void()> callback);
  void set(uint32_t delay_ms, std::function<void()> callback);
  bool is_set() const;
  void restart();
  void clear();
  void invoke();
};
```

### Structural Widgets

```
// From object.h (Flexbox & Layout Container)
class Object : public Obj<Object> {
 public:
  Object(lv_obj_t* parent = nullptr);
  Object(ObjBase* parent);
  static Object* adopt(lv_obj_t* existing_obj);
  ~Object();
  Object& layout(lv_layout_t layout);
  Object& flex_flow(lv_flex_flow_t flow);
  Object& flex_align(lv_flex_align_t main, lv_flex_align_t cross, lv_flex_align_t track);
  Object& pad_row(lv_coord_t row_gap, lv_style_selector_t selector = 0);
  std::ranges::random_access_range auto get_children();
};
```

### UI Controls

```
// From button.h
class Button : public Obj<Button> {
 public:
  explicit Button(lv_obj_t* parent);
  explicit Button(ObjBase* parent);
  static Button& in(ObjBase* parent);
  ~Button() override;
  Button& label(const std::string& text);
  Button& on_click(Callback::func_t cb);
  template <class Dispatcher>
  Button& on_click(Dispatcher& dispatcher, std::function<void()> action);
  Button& callback(std::function<Callback::func_t()> get_cb);
};

// From slider_button.h (Swipe to unlock style)
class SliderButton : public Obj<SliderButton> {
 public:
  explicit SliderButton(lv_obj_t* parent);
  explicit SliderButton(ObjBase* parent);
  static SliderButton& in(ObjBase* parent);
  ~SliderButton() override;
  SliderButton& label(const std::string& text);
  SliderButton& on_click(Callback::func_t cb);
  template <class Dispatcher>
  SliderButton& on_click(Dispatcher& dispatcher, std::function<void()> action);
};

// From spinbox.h
class Spinbox : public Obj<Spinbox> {
 public:
  explicit Spinbox(lv_obj_t* parent);
  explicit Spinbox(ObjBase* parent);
  ~Spinbox() override = default;
  int32_t get_value() const;
  Spinbox& size(lv_coord_t width, lv_coord_t height = LV_SIZE_CONTENT, lv_coord_t button_size = 0);
  Spinbox& hide_arrows(bool hide = true);
  Spinbox& pad_text(lv_coord_t padding, lv_style_selector_t selector = 0);
  Spinbox& value(int32_t val);
  Spinbox& step(uint32_t step_val);
  Spinbox& range(int32_t min, int32_t max);
  Spinbox& text_align(Align align = Align::Center, lv_style_selector_t selector = 0);
  Spinbox& text_color(uint32_t hex, lv_style_selector_t selector = 0);
  Spinbox& text_font(const lv_font_t* font, lv_style_selector_t selector = 0);
};

// From roller.h
class Roller : public Obj<Roller> {
 public:
  explicit Roller(lv_obj_t* parent);
  explicit Roller(ObjBase* parent);
  ~Roller() override = default;
  Roller& options(const std::string& values, lv_roller_mode_t mode = LV_ROLLER_MODE_NORMAL);
  Roller& visible_row_count(uint32_t row_count);
  uint32_t get_selected() const;
  Roller& selected(uint32_t value, lv_anim_enable_t anim = LV_ANIM_OFF);
};

// From arc_button.h
class ArcButton : public Obj<ArcButton> {
 public:
  static void hit_test_event_cb(lv_event_t* e);
  ArcButton& label(const std::string& text);
  ArcButton& label_font(const lv_font_t* font);
  ArcButton& label_color(uint32_t hex);
  ArcButton& color(uint32_t hex, uint32_t bg_color_hex = 0x000000);
  ArcButton& angles(lv_value_precise_t start_angle, lv_value_precise_t end_angle);
  ArcButton& radii(int32_t start, int32_t end);
  ArcButton& pad_row(lv_coord_t row_gap);
  ArcButton& baseline_offset(int32_t offset);
  ArcButton& on_click(Callback::func_t cb);
};

// From bevel_arc_button.h
enum class ArcMask { NO_MASK = 0, BOTTOM_SECTOR = 1, TOP_ARC = 2 };
class BevelArcButton : public ArcButton {
 public:
  BevelArcButton(ObjBase* parent, ArcMask mask = ArcMask::NO_MASK);
};

// From neon_arc_button.h
class NeonArcButton : public ArcButton {
 public:
  NeonArcButton(lv_obj_t* parent);
  NeonArcButton(ObjBase* parent);
  void render_to_canvas(Canvas* canvas);  
  bool color_changed() const;
};
```

### Data Presentation & Indicators

```
// From label.h
class Label : public Obj<Label> {
 public:
  explicit Label(lv_obj_t* parent);
  explicit Label(ObjBase* parent);
  ~Label() override = default;
  Label& text(const std::string& text);
  Label& text_static(const char* text);
};

// From table.h
enum class TableWrapMode { Standard, ColumnReverseWrap };

class Table : public Obj<Table> {
 public:
  explicit Table(lv_obj_t* parent);
  explicit Table(ObjBase* parent);
  ~Table() override = default;
  Table& wrap_mode(TableWrapMode mode, uint16_t max_rows_per_col = 0);
  Table& col_width(uint16_t col_id, lv_coord_t width);
  Table& col_widths(std::initializer_list<lv_coord_t> widths);
  Table& cell_padding(lv_coord_t vertical, lv_coord_t horizontal);
  
  template <typename Range, typename Mapper>
  Table& data_mapped(const Range& items, Mapper mapper);
  
  template <typename Range, typename ItemType = typename Range::value_type>
  Table& data(const Range& items, std::format_string<ItemType> format_str);
  
  template <typename Range>
  Table& data(const Range& items);
};

// From led_ring.h
class LedRing : public Obj<LedRing> {
 public:
  LedRing(lv_obj_t* parent);
  LedRing(Object* parent);
  void set_color(uint32_t hex);
};
```

### Overlays & Drawing

```
// From confirm_modal.h
struct ConfirmModalConfig {
  lv_obj_t* parent = nullptr;
  std::string message = "";
  std::string confirm_text = "Yes";
  std::string cancel_text = "No";
  lv_opa_t overlay_opacity = LV_OPA_90;
};

class ConfirmModal : public Obj<ConfirmModal> {
 public:
  explicit ConfirmModal(const ConfirmModalConfig& config = {});
  ~ConfirmModal() override = default;
  ConfirmModal& message(const std::string& value);
  ConfirmModal& on_confirm(Callback::func_t cb);
  ConfirmModal& on_cancel(Callback::func_t cb);
  ConfirmModal& show();
  ConfirmModal& hide();
};

// From canvas.h
class Canvas : public Obj<Canvas> {
 public:
  enum ColorMode { NORMAL, TRANSPARENT, GRAYSCALE };
  static constexpr uint8_t VERY_DARK_CHARCOAL = 0x18;
  static constexpr uint8_t SLATE_GREY = 0x21;
  static constexpr uint8_t STEEL_GREY = 0x31;

  class Layer {
   public:
    Layer(Canvas* c);
    ~Layer();
    void draw_arc(const lv_draw_arc_dsc_t& arc_dsc);
    void draw_line(const lv_draw_line_dsc_t& line_dsc);
  };

  explicit Canvas(lv_obj_t* parent);
  explicit Canvas(ObjBase* parent);

  lv_obj_t* parent() const;
  int32_t width() const;
  int32_t height() const;

  Canvas& color(uint32_t hex);
  void init(int32_t width, int32_t height, ColorMode mode = NORMAL);
  void clear();
  void fast_clear(uint8_t rgb565rgb565orl8);
  void fast_draw_hairline_l8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t color);
  void fast_draw_line_l8(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness, uint8_t color);
  void fast_draw_hairline_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color);
  void fast_draw_line_16(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t thickness, uint16_t color);
};
```
