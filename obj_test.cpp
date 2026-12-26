#include "ui/obj.h"

#include <array>
#include <cstring>
#include <gtest/gtest.h>
#include <lvgl_private.h>
#ifdef main
#undef main  // SDL2 defines main -> SDL_main when LV_USE_SDL=1
#endif
#include <memory>
#include <type_traits>
#include <vector>

#include "support/puck_test_base.h"
#include "ui/arc.h"
#include "ui/bar.h"
#include "ui/button.h"
#include "ui/canvas.h"
#include "ui/chart.h"
#include "ui/checkbox.h"
#include "ui/composite/bevel_arc_button.h"
#include "ui/composite/confirm_modal.h"
#include "ui/composite/label_switch.h"
#include "ui/composite/led_ring.h"
#include "ui/composite/neon_arc_button.h"
#include "ui/composite/page_menu.h"
#include "ui/composite/slider_button.h"
#include "ui/composite/spinbox.h"
#include "ui/container.h"
#include "ui/delayed_event.h"
#include "ui/dropdown.h"
#include "ui/image.h"
#include "ui/label.h"
#include "ui/led.h"
#include "ui/line.h"
#include "ui/object.h"
#include "ui/qrcode.h"
#include "ui/roller.h"
#include "ui/screen.h"
#include "ui/slider.h"
#include "ui/spinner.h"
#include "ui/switch.h"
#include "ui/table.h"

namespace {

static_assert(sizeof(ui::Obj) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Object) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Container) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Screen) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Image) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Label) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::LedRing) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Bar) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Spinner) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Line) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Led) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Chart) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::QrCode) == sizeof(lv_obj_t*));

static_assert(!std::is_copy_constructible_v<ui::Spinbox>);
static_assert(!std::is_move_constructible_v<ui::Spinbox>);
static_assert(!std::is_copy_constructible_v<ui::LabelSwitch>);
static_assert(!std::is_move_constructible_v<ui::LabelSwitch>);
static_assert(!std::is_copy_constructible_v<ui::ConfirmModal>);
static_assert(!std::is_move_constructible_v<ui::ConfirmModal>);
static_assert(!std::is_copy_constructible_v<ui::NeonArcButton>);
static_assert(!std::is_move_constructible_v<ui::NeonArcButton>);
static_assert(!std::is_copy_constructible_v<ui::BevelArcButton>);
static_assert(!std::is_move_constructible_v<ui::BevelArcButton>);
static_assert(!std::is_copy_constructible_v<ui::PageMenu>);
static_assert(!std::is_move_constructible_v<ui::PageMenu>);

struct DestroyTracker {
  int* destroyed_count;
  explicit DestroyTracker(int* counter) : destroyed_count(counter) {}
  DestroyTracker(const DestroyTracker& other) : destroyed_count(other.destroyed_count) {}
  DestroyTracker(DestroyTracker&& other) noexcept : destroyed_count(other.destroyed_count) {
    other.destroyed_count = nullptr;
  }
  ~DestroyTracker() {
    if (destroyed_count) ++(*destroyed_count);
  }
};

struct MockDispatcher {
  int dispatch_count = 0;
  ui::Obj* last_sender = nullptr;

  template <std::invocable F>
  void dispatch(ui::Obj* sender, F&& action) {
    ++dispatch_count;
    last_sender = sender;
    action();
  }
};

class UiObjTest : public PuckTestBase {
 protected:
  ui::Object stage_;

  void SetUp() override { stage_.emplace(lv_screen_active()); }
  void TearDown() override { stage_.destroy(); }
};

TEST_F(UiObjTest, PlainWidgetsAttachZeroLvglEventCallbacks) {
  ui::Object container = ui::Object::create(stage_);
  ui::Label label = ui::Label::create(container);
  label.text_static("Hello");

  EXPECT_EQ(lv_obj_get_event_count(container.get_lv_obj()), 0u);
  EXPECT_EQ(lv_obj_get_event_count(label.get_lv_obj()), 0u);
}

TEST_F(UiObjTest, NonOwningHandleDoesNotDeleteLvglObject) {
  lv_obj_t* raw = nullptr;
  {
    ui::Label temp = ui::Label::create(stage_);
    temp.text_static("Survives");
    raw = temp.get_lv_obj();
  }
  EXPECT_EQ(lv_obj_get_child_count(stage_.get_lv_obj()), 1u);
  EXPECT_EQ(lv_obj_get_child(stage_.get_lv_obj(), 0), raw);
}

TEST_F(UiObjTest, DestroyDeletesOnceAndNullsHandle) {
  ui::Object child = ui::Object::create(stage_);
  EXPECT_TRUE(static_cast<bool>(child));
  EXPECT_EQ(lv_obj_get_child_count(stage_.get_lv_obj()), 1u);

  child.destroy();
  EXPECT_FALSE(static_cast<bool>(child));
  EXPECT_EQ(child.get_lv_obj(), nullptr);
  EXPECT_EQ(lv_obj_get_child_count(stage_.get_lv_obj()), 0u);

  // Double destroy is a safe no-op
  child.destroy();
}

TEST_F(UiObjTest, ParentDeletedBeforeChildHandleDoesNotCrash) {
  ui::Object parent = ui::Object::create(stage_);
  ui::Label child = ui::Label::create(parent);
  parent.destroy();
  (void)child;
}

TEST_F(UiObjTest, StatelessAndSinglePointerCallbacksUseZeroDeleteHooks) {
  static int stateless_hits = 0;
  stateless_hits = 0;

  ui::Button btn1 = ui::Button::create(stage_);
  btn1.on_click([] { ++stateless_hits; });
  EXPECT_EQ(lv_obj_get_event_count(btn1.get_lv_obj()), 1u);

  lv_obj_send_event(btn1.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(stateless_hits, 1);

  int single_ptr_hits = 0;
  int* hits_ptr = &single_ptr_hits;
  ui::Button btn2 = ui::Button::create(stage_);
  btn2.on_click([hits_ptr](lv_event_t*) { ++(*hits_ptr); });
  EXPECT_EQ(lv_obj_get_event_count(btn2.get_lv_obj()), 1u);

  lv_obj_send_event(btn2.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(single_ptr_hits, 1);
}

TEST_F(UiObjTest, HeapFallbackFreesOnDeleteAndOnReplacement) {
  int destroyed = 0;
  int hits = 0;
  ui::Button btn = ui::Button::create(stage_);

  btn.on_click([tracker = DestroyTracker(&destroyed), &hits, a = 1, b = 2, c = 3] {
    hits += a + b + c;
    (void)tracker;
  });
  EXPECT_EQ(lv_obj_get_event_count(btn.get_lv_obj()), 2u);

  lv_obj_send_event(btn.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(hits, 6);
  EXPECT_EQ(destroyed, 0);

  btn.on_click([&hits] { hits += 10; });
  EXPECT_EQ(destroyed, 1);
  EXPECT_EQ(lv_obj_get_event_count(btn.get_lv_obj()), 1u);

  lv_obj_send_event(btn.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(hits, 16);

  btn.on_click([tracker = DestroyTracker(&destroyed), &hits, pad1 = 100, pad2 = 200] {
    hits += pad1 + pad2;
    (void)tracker;
  });
  EXPECT_EQ(destroyed, 1);
  btn.destroy();
  EXPECT_EQ(destroyed, 2);
}

TEST_F(UiObjTest, ReentrantSelfReplacementAndSelfDeletionAreSafe) {
  int destroyed = 0;
  int call_count = 0;
  ui::Button btn = ui::Button::create(stage_);

  btn.on_click([&btn, &call_count, tracker = DestroyTracker(&destroyed), pad = 42] {
    ++call_count;
    btn.on_click([&call_count] { call_count += 100; });
    if (pad == 42) ++call_count;
    (void)tracker;
  });

  lv_obj_send_event(btn.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(call_count, 2);
  EXPECT_EQ(destroyed, 1);

  lv_obj_send_event(btn.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(call_count, 102);

  btn.on_click([&btn, &call_count, tracker = DestroyTracker(&destroyed), pad = 7] {
    btn.destroy();
    if (pad == 7) ++call_count;
    (void)tracker;
  });

  lv_obj_send_event(btn.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(call_count, 103);
  EXPECT_EQ(destroyed, 2);
}

TEST_F(UiObjTest, DeducingThisPreservesExactDerivedType) {
  ui::Container c = ui::Container::create(stage_);
  decltype(auto) c_ref = c.size(100, 50).pad({.hor = 8, .ver = 4}).flex_row({.gap = 6});
  static_assert(std::is_same_v<decltype(c_ref), ui::Container&>);

  ui::Label lbl = ui::Label::create(c);
  decltype(auto) lbl_ref = lbl.bg_color(0x112233).center().text_static("Exact");
  static_assert(std::is_same_v<decltype(lbl_ref), ui::Label&>);

  ui::NeonArcButton arc_btn;
  decltype(auto) arc_ref = arc_btn.emplace(stage_).angles(0, 90).radii(40, 80).color(0xFF0000);
  static_assert(std::is_same_v<decltype(arc_ref), ui::NeonArcButton&>);
  EXPECT_TRUE(arc_ref.color_changed());
}

TEST_F(UiObjTest, DesignatedInitializerStylesAndLayout) {
  using namespace ui::literals;
  auto box = ui::Object::create(stage_)
                 .size(50_pct, ui::Content)
                 .min_size(40, 20)
                 .max_size(300, 200)
                 .pad({.hor = 12, .ver = 6})
                 .margin({.top = 4, .bottom = 8})
                 .border({.width = 2, .color = 0xFF0000, .opa = 0.5f})
                 .outline({.width = 1, .color = 0x00FF00, .pad = 2})
                 .shadow({.width = 10, .color = 0x0000FF, .opa = LV_OPA_50, .spread = 2})
                 .transform({.rotation = 450, .scale = 256, .pivot_x = 10, .pivot_y = 10})
                 .flex_column({.main = ui::FlexAlign::SpaceBetween, .gap = 8});

  EXPECT_EQ(lv_obj_get_style_pad_left(box.get_lv_obj(), LV_PART_MAIN), 12);
  EXPECT_EQ(lv_obj_get_style_pad_top(box.get_lv_obj(), LV_PART_MAIN), 6);
  EXPECT_EQ(lv_obj_get_style_margin_top(box.get_lv_obj(), LV_PART_MAIN), 4);
  EXPECT_EQ(lv_obj_get_style_margin_bottom(box.get_lv_obj(), LV_PART_MAIN), 8);
  EXPECT_EQ(lv_obj_get_style_border_width(box.get_lv_obj(), LV_PART_MAIN), 2);
  EXPECT_EQ(lv_obj_get_style_outline_width(box.get_lv_obj(), LV_PART_MAIN), 1);
  EXPECT_EQ(lv_obj_get_style_shadow_width(box.get_lv_obj(), LV_PART_MAIN), 10);
  EXPECT_EQ(lv_obj_get_style_transform_rotation(box.get_lv_obj(), LV_PART_MAIN), 450);
  EXPECT_EQ(lv_obj_get_style_flex_flow(box.get_lv_obj(), LV_PART_MAIN), LV_FLEX_FLOW_COLUMN);
}

TEST_F(UiObjTest, ContainerAndScreenWidgets) {
  auto row = ui::Container::row(stage_, {.main = ui::FlexAlign::SpaceEvenly, .gap = 10});
  EXPECT_FALSE(row.is_scrollable());
  EXPECT_EQ(lv_obj_get_style_flex_flow(row.get_lv_obj(), LV_PART_MAIN), LV_FLEX_FLOW_ROW);
  EXPECT_EQ(lv_obj_get_style_pad_column(row.get_lv_obj(), LV_PART_MAIN), 10);

  auto col = ui::Container::column(stage_, {.gap = 5});
  EXPECT_EQ(lv_obj_get_style_flex_flow(col.get_lv_obj(), LV_PART_MAIN), LV_FLEX_FLOW_COLUMN);
  EXPECT_EQ(lv_obj_get_style_pad_row(col.get_lv_obj(), LV_PART_MAIN), 5);

  ui::Screen active = ui::Screen::active();
  EXPECT_TRUE(active.is_active());

  ui::Screen detached = ui::Screen::create();
  EXPECT_FALSE(detached.is_active());
  detached.destroy();
}

TEST_F(UiObjTest, New1To1Widgets) {
  // Switch
  ui::Switch sw;
  int sw_changes = 0;
  sw.emplace(stage_).on_value_changed([&sw_changes] { ++sw_changes; });
  EXPECT_FALSE(sw.is_on());
  sw.set_on(true);
  EXPECT_TRUE(sw.is_on());
  lv_obj_send_event(sw.get_lv_obj(), LV_EVENT_VALUE_CHANGED, nullptr);
  EXPECT_EQ(sw_changes, 1);

  // Slider
  ui::Slider slider;
  slider.emplace(stage_).range(0, 200).value(75, LV_ANIM_OFF);
  EXPECT_EQ(slider.get_value(), 75);
  EXPECT_EQ(slider.min_value(), 0);
  EXPECT_EQ(slider.max_value(), 200);

  // Bar
  auto bar = ui::Bar::create(stage_).range(0, 100).value(40, LV_ANIM_OFF);
  EXPECT_EQ(bar.get_value(), 40);

  // Checkbox
  ui::Checkbox cb;
  cb.emplace(stage_).text_str("Enable").checked(true);
  EXPECT_STREQ(cb.get_text(), "Enable");
  EXPECT_TRUE(cb.is_checked());

  // Dropdown
  ui::Dropdown dd;
  dd.emplace(stage_).options("Alpha\nBeta\nGamma").selected(1);
  EXPECT_EQ(dd.get_selected(), 1u);
  EXPECT_EQ(dd.option_count(), 3u);
  EXPECT_EQ(dd.get_selected_str(), "Beta");

  // Spinner
  auto spinner = ui::Spinner::create(stage_).anim_params(800, 180).size(40, 40);
  EXPECT_TRUE(static_cast<bool>(spinner));

  // Line
  static constexpr std::array<lv_point_precise_t, 2> pts = {{{0, 0}, {50, 50}}};
  auto line = ui::Line::create(stage_).points(pts).line_width(3).line_color(0xFFFFFF).line_rounded();
  EXPECT_TRUE(static_cast<bool>(line));

  // Led
  auto led = ui::Led::create(stage_).color(0x00FF00).brightness(128);
  EXPECT_EQ(led.get_brightness(), 128);
  led.off();
  EXPECT_EQ(led.get_brightness(), LV_LED_BRIGHT_MIN);
  led.on();
  EXPECT_EQ(led.get_brightness(), LV_LED_BRIGHT_MAX);

  // Chart
  auto chart = ui::Chart::create(stage_)
                   .type(LV_CHART_TYPE_LINE)
                   .point_count(10)
                   .range(LV_CHART_AXIS_PRIMARY_Y, 0, 100);
  EXPECT_EQ(chart.get_point_count(), 10u);
  ui::ChartSeries ser = chart.add_series(0x00FFFF);
  ser.set_all(50).set_next(80);
  EXPECT_TRUE(static_cast<bool>(ser));

  // QrCode
  auto qr = ui::QrCode::create(stage_).qr_size(120).dark_color(0x000000).light_color(0xFFFFFF);
  EXPECT_EQ(qr.update("WIFI:S:Test;;"), LV_RESULT_OK);
}

TEST_F(UiObjTest, ExpandedExistingWidgets) {
  // Label
  auto lbl = ui::Label::create(stage_).text_str("Hi").long_mode(LV_LABEL_LONG_CLIP);
  EXPECT_STREQ(lbl.get_text(), "Hi");
  EXPECT_EQ(lbl.get_long_mode(), LV_LABEL_LONG_CLIP);

  // Roller
  auto roller = ui::Roller::create(stage_).options("One\nTwo\nThree").selected(2, LV_ANIM_OFF);
  EXPECT_EQ(roller.get_selected(), 2u);
  EXPECT_EQ(roller.option_count(), 3u);
  EXPECT_EQ(roller.get_selected_str(), "Three");

  // Table
  ui::Table table;
  table.emplace(stage_).row_count(2).col_count(2).cell_value(0, 1, "Cell");
  EXPECT_EQ(table.get_row_count(), 2u);
  EXPECT_EQ(table.get_col_count(), 2u);
  EXPECT_STREQ(table.get_cell_value(0, 1), "Cell");
}

TEST_F(UiObjTest, CompositeWidgetsLifecycle) {
  ui::Spinbox spinbox;
  spinbox.emplace(stage_).range(0, 100).step(5).value(20);
  EXPECT_EQ(spinbox.get_value(), 20);

  ui::LabelSwitch sw;
  int changes = 0;
  sw.emplace(stage_).labels("Off", "On").on_change([&changes] { ++changes; });
  EXPECT_FALSE(sw.is_on());
  lv_obj_send_event(sw.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_TRUE(sw.is_on());
  EXPECT_EQ(changes, 1);

  ui::ConfirmModal modal;
  int confirmed = 0;
  ui::ConfirmModalConfig cfg;
  cfg.parent = stage_.get_lv_obj();
  cfg.message = "Proceed?";
  modal.emplace(cfg).on_confirm([&confirmed] { ++confirmed; }).show();
  EXPECT_FALSE(modal.is_hidden());
  modal.hide();
  EXPECT_TRUE(modal.is_hidden());

  ui::SliderButton slider;
  slider.emplace(stage_).label("Slide");
  EXPECT_TRUE(static_cast<bool>(slider));

  // LedRing with explicit diameter and auto-derived diameter
  ui::LedRing ring = ui::LedRing::create(stage_, 200);
  EXPECT_EQ(lv_obj_get_style_width(ring.get_lv_obj(), LV_PART_MAIN), 200);
  ring.set_color(0x000000);
  EXPECT_TRUE(ring.is_hidden());
  ring.set_color(0x00FF00);
  EXPECT_FALSE(ring.is_hidden());

  // PageMenu navigation
  ui::PageMenu menu;
  menu.emplace(stage_, {.anim_ms = 0});
  auto p0 = menu.add_page("Audio", LV_SYMBOL_AUDIO, 0x00E676);
  auto p1 = menu.add_page("Settings", LV_SYMBOL_SETTINGS, 0x4FC3F7);
  ui::Button::create(p0).label_static("Tone");
  ui::Button::create(p1).label_static("Reset");
  EXPECT_EQ(menu.page_count(), 2u);
  EXPECT_TRUE(menu.is_home());
  EXPECT_TRUE(p0.is_hidden());
  EXPECT_TRUE(p1.is_hidden());

  menu.open_page(1);
  EXPECT_FALSE(menu.is_home());
  EXPECT_EQ(menu.active_page(), 1u);
  EXPECT_TRUE(p0.is_hidden());
  EXPECT_FALSE(p1.is_hidden());

  menu.go_home();
  EXPECT_TRUE(menu.is_home());
  EXPECT_TRUE(p1.is_hidden());
}

TEST_F(UiObjTest, ObjTreeFlagsAndVisibility) {
  auto parent_a = ui::Container::create(stage_);
  auto parent_b = ui::Container::create(stage_);
  auto c1 = ui::Object::create(parent_a);
  auto c2 = ui::Object::create(parent_a);
  auto c3 = ui::Object::create(parent_a);

  // children() range iteration
  std::vector<lv_obj_t*> seen;
  for (lv_obj_t* child : parent_a.children()) {
    seen.push_back(child);
  }
  ASSERT_EQ(seen.size(), 3u);
  EXPECT_EQ(seen[0], c1.get_lv_obj());
  EXPECT_EQ(seen[1], c2.get_lv_obj());
  EXPECT_EQ(seen[2], c3.get_lv_obj());

  // Z-order manipulation
  c1.move_foreground();
  EXPECT_EQ(lv_obj_get_child(parent_a.get_lv_obj(), 2), c1.get_lv_obj());
  c1.move_background();
  EXPECT_EQ(lv_obj_get_child(parent_a.get_lv_obj(), 0), c1.get_lv_obj());
  c3.move_to_index(1);
  EXPECT_EQ(lv_obj_get_child(parent_a.get_lv_obj(), 1), c3.get_lv_obj());

  // reparent
  c2.reparent(parent_b);
  EXPECT_EQ(parent_a.child_count(), 2u);
  EXPECT_EQ(parent_b.child_count(), 1u);
  EXPECT_EQ(lv_obj_get_child(parent_b.get_lv_obj(), 0), c2.get_lv_obj());

  // ui::hide / ui::show with mixed Obj&, Obj*, nullptr, and detached Obj
  ui::Object detached;
  ui::Object* null_ptr = nullptr;
  ui::hide(c1, &c2, null_ptr, detached);
  EXPECT_TRUE(c1.is_hidden());
  EXPECT_TRUE(c2.is_hidden());
  EXPECT_FALSE(c3.is_hidden());

  ui::show(c1, &c2, null_ptr, detached);
  EXPECT_FALSE(c1.is_hidden());
  EXPECT_FALSE(c2.is_hidden());

  // LVGL 9.6 dedicated flag setters & getters
  c1.clickable(false).scrollable(false).disable(true).checked(true).floating(true).overflow_visible(
      true);
  EXPECT_FALSE(c1.is_clickable());
  EXPECT_FALSE(c1.is_scrollable());
  EXPECT_TRUE(c1.is_disabled());
  EXPECT_TRUE(c1.is_checked());
  EXPECT_TRUE(c1.is_floating());
  EXPECT_TRUE(c1.is_overflow_visible());

  c1.clickable(true).scrollable(true).disable(false).checked(false).floating(false).overflow_visible(
      false);
  EXPECT_TRUE(c1.is_clickable());
  EXPECT_TRUE(c1.is_scrollable());
  EXPECT_FALSE(c1.is_disabled());
  EXPECT_FALSE(c1.is_checked());
  EXPECT_FALSE(c1.is_floating());
  EXPECT_FALSE(c1.is_overflow_visible());
}

TEST_F(UiObjTest, ButtonAndSliderButtonDispatcher) {
  MockDispatcher dispatcher;
  int button_actions = 0;
  ui::Button btn;
  btn.emplace(stage_).label_static("Go").on_click(dispatcher, [&button_actions] {
    ++button_actions;
  });

  lv_obj_send_event(btn.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(dispatcher.dispatch_count, 1);
  EXPECT_EQ(dispatcher.last_sender, &btn);
  EXPECT_EQ(button_actions, 1);

  int slider_actions = 0;
  ui::SliderButton slider;
  slider.emplace(stage_).label("Unlock").on_click(dispatcher, [&slider_actions] {
    ++slider_actions;
  });

  // Below threshold (<95): release does not trigger unlock
  lv_slider_set_value(slider.get_lv_obj(), 50, LV_ANIM_OFF);
  lv_obj_send_event(slider.get_lv_obj(), LV_EVENT_RELEASED, nullptr);
  EXPECT_EQ(slider_actions, 0);
  EXPECT_EQ(dispatcher.dispatch_count, 1);

  // At/above threshold (>=95): release triggers unlock through dispatcher
  lv_slider_set_value(slider.get_lv_obj(), 96, LV_ANIM_OFF);
  lv_obj_send_event(slider.get_lv_obj(), LV_EVENT_RELEASED, nullptr);
  EXPECT_EQ(slider_actions, 1);
  EXPECT_EQ(dispatcher.dispatch_count, 2);
  EXPECT_EQ(dispatcher.last_sender, &slider);
}

TEST_F(UiObjTest, RollerStepAndCallbacks) {
  auto roller = ui::Roller::create(stage_).options("A\nB\nC\nD").selected(0, LV_ANIM_OFF);

  // Zero delta is a no-op
  EXPECT_FALSE(roller.step(0, true, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 0u);

  // Wrap-around forward & backward
  EXPECT_TRUE(roller.step(-1, true, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 3u);
  EXPECT_TRUE(roller.step(1, true, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 0u);
  EXPECT_TRUE(roller.step(5, true, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 1u);
  EXPECT_TRUE(roller.step(-6, true, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 3u);

  // Clamped (wrap = false)
  EXPECT_FALSE(roller.step(1, false, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 3u);
  EXPECT_TRUE(roller.step(-10, false, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 0u);
  EXPECT_FALSE(roller.step(-1, false, LV_ANIM_OFF));
  EXPECT_EQ(roller.get_selected(), 0u);

  // Callback attachment, replacement, and clearing
  int changes = 0;
  roller.on_value_changed([&changes] { ++changes; });
  lv_obj_send_event(roller.get_lv_obj(), LV_EVENT_VALUE_CHANGED, nullptr);
  EXPECT_EQ(changes, 1);

  roller.on_value_changed([&changes] { changes += 10; });
  lv_obj_send_event(roller.get_lv_obj(), LV_EVENT_VALUE_CHANGED, nullptr);
  EXPECT_EQ(changes, 11);

  roller.on_value_changed(nullptr);
  lv_obj_send_event(roller.get_lv_obj(), LV_EVENT_VALUE_CHANGED, nullptr);
  EXPECT_EQ(changes, 11);
}

TEST_F(UiObjTest, TableWrapFormattingAndSelection) {
  ui::Table table;
  table.emplace(stage_)
      .wrap_mode(ui::TableWrapMode::ColumnReverseWrap, 3)
      .col_widths({40, 50, 60, 70, 80});  // > MAX_CACHED_COLS must stay safe

  // 5 items with max_rows=3 -> 2 columns x 3 rows, column-major fill + trailing empty cell
  std::vector<int> nums = {1, 2, 3, 4, 5};
  table.data(nums);
  EXPECT_EQ(table.get_col_count(), 2u);
  EXPECT_EQ(table.get_row_count(), 3u);
  EXPECT_STREQ(table.get_cell_value(0, 0), "1");
  EXPECT_STREQ(table.get_cell_value(1, 0), "2");
  EXPECT_STREQ(table.get_cell_value(2, 0), "3");
  EXPECT_STREQ(table.get_cell_value(0, 1), "4");
  EXPECT_STREQ(table.get_cell_value(1, 1), "5");
  EXPECT_STREQ(table.get_cell_value(2, 1), "");

  // Custom format string
  table.data(nums, "#{}");
  EXPECT_STREQ(table.get_cell_value(0, 0), "#1");
  EXPECT_STREQ(table.get_cell_value(1, 1), "#5");

  // Custom mapper
  table.data_mapped(nums, [](int v) { return std::format("v{}", v * 10); });
  EXPECT_STREQ(table.get_cell_value(2, 0), "v30");

  // Cell control flags & selection
  table.set_cell_ctrl(0, 0, LV_TABLE_CELL_CTRL_MERGE_RIGHT);
  EXPECT_TRUE(lv_table_has_cell_ctrl(table.get_lv_obj(), 0, 0, LV_TABLE_CELL_CTRL_MERGE_RIGHT));
  table.clear_cell_ctrl(0, 0, LV_TABLE_CELL_CTRL_MERGE_RIGHT);
  EXPECT_FALSE(lv_table_has_cell_ctrl(table.get_lv_obj(), 0, 0, LV_TABLE_CELL_CTRL_MERGE_RIGHT));
  EXPECT_FALSE(table.selected_cell().has_value());

  int changes = 0;
  table.on_value_changed([&changes] { ++changes; });
  lv_obj_send_event(table.get_lv_obj(), LV_EVENT_VALUE_CHANGED, nullptr);
  EXPECT_EQ(changes, 1);

  // Empty data clears row count
  std::vector<int> empty;
  table.data(empty);
  EXPECT_EQ(table.get_row_count(), 0u);
}

TEST_F(UiObjTest, CanvasDrawingModesAndPixelSaveRestore) {
  ui::Canvas canvas;
  canvas.emplace(stage_);

  // Init & re-init across all modes (ASan verifies no leaks on re-init)
  canvas.init(32, 32, ui::Canvas::TRANSPARENT);
  EXPECT_EQ(canvas.width(), 32);
  EXPECT_EQ(canvas.height(), 32);
  canvas.init(32, 32, ui::Canvas::MATCH_DISPLAY_16_BIT);
  canvas.init(40, 40, ui::Canvas::NORMAL);
  EXPECT_EQ(canvas.width(), 40);
  EXPECT_EQ(canvas.height(), 40);

  auto* draw_buf = lv_canvas_get_draw_buf(canvas.get_lv_obj());
  ASSERT_NE(draw_buf, nullptr);
  auto* px16 = reinterpret_cast<uint16_t*>(draw_buf->data);

  // fast_clear + fast_fill_rect_16
  canvas.fast_clear(0x00);
  EXPECT_EQ(px16[0], 0x0000);

  constexpr uint16_t kBlue = 0x001F;
  constexpr uint16_t kRed = 0xF800;
  canvas.fast_fill_rect_16(10, 10, 20, 20, kBlue);
  EXPECT_EQ(px16[9 * 40 + 9], 0x0000);
  EXPECT_EQ(px16[10 * 40 + 10], kBlue);
  EXPECT_EQ(px16[29 * 40 + 29], kBlue);
  EXPECT_EQ(px16[30 * 40 + 30], 0x0000);

  // Snapshot before saving-line draw, then draw + restore and verify exact byte-for-byte match
  std::vector<uint16_t> before(px16, px16 + (40 * 40));
  std::array<ui::Canvas::SavedPixel, 512> saved{};
  const size_t n_saved = canvas.fast_draw_line_16_saving(5, 12, 35, 28, 3, kRed, saved);
  EXPECT_GT(n_saved, 0u);
  EXPECT_NE(std::memcmp(before.data(), px16, before.size() * sizeof(uint16_t)), 0);

  canvas.restore_pixels_16(std::span<const ui::Canvas::SavedPixel>(saved.data(), n_saved));
  EXPECT_EQ(std::memcmp(before.data(), px16, before.size() * sizeof(uint16_t)), 0);

  // fast_clear_circle_16 clears center but preserves far corner of the filled rect
  canvas.fast_clear_circle_16(20, 20, 4);
  EXPECT_EQ(px16[20 * 40 + 20], 0x0000);
  EXPECT_EQ(px16[10 * 40 + 10], kBlue);

  // Hairline & thick lines (horizontal, vertical, diagonal, and out-of-bounds clipped)
  canvas.fast_draw_hairline_16(0, 0, 39, 10, kRed);
  canvas.fast_draw_hairline_16(5, -10, 5, 60, kRed);
  canvas.fast_draw_line_16(-5, -5, 45, 45, 3, kRed);
  EXPECT_EQ(px16[0 * 40 + 0], kRed);
  EXPECT_EQ(px16[20 * 40 + 5], kRed);

  // Canvas::Layer RAII drawing
  {
    ui::Canvas::Layer layer(canvas);
    lv_draw_rect_dsc_t rect_dsc;
    lv_draw_rect_dsc_init(&rect_dsc);
    rect_dsc.bg_color = lv_color_hex(0x00FF00);
    lv_area_t area{2, 2, 6, 6};
    layer.draw_rect(rect_dsc, area);
  }

  // L8 grayscale canvas
  ui::Canvas gray;
  gray.emplace(stage_);
  gray.init(24, 24, ui::Canvas::GRAYSCALE);
  gray.fast_clear(0x00);
  gray.fast_draw_hairline_l8(2, 2, 20, 2, 0xCC);
  gray.fast_draw_line_l8(2, 10, 20, 18, 3, 0xFF);
  auto* gray_buf = lv_canvas_get_draw_buf(gray.get_lv_obj());
  ASSERT_NE(gray_buf, nullptr);
  EXPECT_EQ(gray_buf->data[2 * 24 + 10], 0xCC);
  EXPECT_EQ(gray_buf->data[14 * 24 + 11], 0xFF);
}

TEST_F(UiObjTest, DelayedEventLifecycleAndReentrancy) {
  auto advance_ms = [](uint32_t ms) {
    lv_tick_inc(ms);
    lv_timer_handler();
  };

  // Basic set & fire
  int hits = 0;
  ui::DelayedEvent ev;
  EXPECT_FALSE(ev.is_set());
  ev.set(50, [&hits] { ++hits; });
  EXPECT_TRUE(ev.is_set());

  advance_ms(30);
  EXPECT_EQ(hits, 0);
  EXPECT_TRUE(ev.is_set());

  advance_ms(30);
  EXPECT_EQ(hits, 1);
  EXPECT_FALSE(ev.is_set());

  // clear() prevents firing
  ev.set(50, [&hits] { ++hits; });
  ev.clear();
  EXPECT_FALSE(ev.is_set());
  advance_ms(100);
  EXPECT_EQ(hits, 1);

  // restart() defers firing
  ev.set(50, [&hits] { ++hits; });
  advance_ms(40);
  EXPECT_EQ(hits, 1);
  ev.restart();
  advance_ms(30);
  EXPECT_EQ(hits, 1);
  advance_ms(30);
  EXPECT_EQ(hits, 2);

  // Re-entrant set() inside callback
  int stage = 0;
  ev.set(20, [&ev, &stage] {
    stage = 1;
    ev.set(20, [&stage] { stage = 2; });
  });
  advance_ms(25);
  EXPECT_EQ(stage, 1);
  EXPECT_TRUE(ev.is_set());
  advance_ms(25);
  EXPECT_EQ(stage, 2);
  EXPECT_FALSE(ev.is_set());

  // Destroying while armed cancels safely
  int orphan_hits = 0;
  {
    ui::DelayedEvent scoped;
    scoped.set(20, [&orphan_hits] { ++orphan_hits; });
  }
  advance_ms(50);
  EXPECT_EQ(orphan_hits, 0);

  // Destroying inside its own callback is safe (ASan verifies no UAF)
  int self_delete_hits = 0;
  auto owned = std::make_unique<ui::DelayedEvent>();
  owned->set(20, [&owned, &self_delete_hits] {
    ++self_delete_hits;
    owned.reset();
  });
  advance_ms(30);
  EXPECT_EQ(self_delete_hits, 1);
  EXPECT_EQ(owned, nullptr);

  // run_once fires once
  int once_hits = 0;
  ui::DelayedEvent::run_once(25, [&once_hits] { ++once_hits; });
  advance_ms(10);
  EXPECT_EQ(once_hits, 0);
  advance_ms(25);
  EXPECT_EQ(once_hits, 1);
  advance_ms(100);
  EXPECT_EQ(once_hits, 1);
}

TEST_F(UiObjTest, SpinboxInteractionsAndClamping) {
  ui::Spinbox sb;
  sb.emplace(stage_).range(0, 200).step(10).value(20);
  // Children order in Spinbox::emplace: [0]=shift_left, [1]=dec, [2]=lv_spinbox, [3]=inc, [4]=shift_right
  ASSERT_EQ(sb.child_count(), 5u);
  lv_obj_t* shift_left = lv_obj_get_child(sb.get_lv_obj(), 0);
  lv_obj_t* dec_btn = lv_obj_get_child(sb.get_lv_obj(), 1);
  lv_obj_t* inc_btn = lv_obj_get_child(sb.get_lv_obj(), 3);
  lv_obj_t* shift_right = lv_obj_get_child(sb.get_lv_obj(), 4);

  // Increment & decrement clicks
  lv_obj_send_event(inc_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(sb.get_value(), 30);
  lv_obj_send_event(dec_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(sb.get_value(), 20);

  // Clamp at min
  sb.value(5);
  lv_obj_send_event(dec_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(sb.get_value(), 0);

  // Clamp at max
  sb.value(195);
  lv_obj_send_event(inc_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(sb.get_value(), 200);

  // Shift right: step 10 -> 1, disables shift_right at step 1
  EXPECT_FALSE(lv_obj_is_disabled(shift_right));
  lv_obj_send_event(shift_right, LV_EVENT_CLICKED, nullptr);
  EXPECT_TRUE(lv_obj_is_disabled(shift_right));
  sb.value(50);
  lv_obj_send_event(inc_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_EQ(sb.get_value(), 51);

  // Shift left: step 1 -> 10 -> 100 (disables shift_left since 1000 > max 200)
  lv_obj_send_event(shift_left, LV_EVENT_CLICKED, nullptr);
  EXPECT_FALSE(lv_obj_is_disabled(shift_right));
  EXPECT_FALSE(lv_obj_is_disabled(shift_left));
  lv_obj_send_event(shift_left, LV_EVENT_CLICKED, nullptr);
  EXPECT_TRUE(lv_obj_is_disabled(shift_left));

  // hide_arrows toggles visibility of shift buttons only
  sb.hide_arrows(true);
  EXPECT_TRUE(lv_obj_is_hidden(shift_left));
  EXPECT_TRUE(lv_obj_is_hidden(shift_right));
  EXPECT_FALSE(lv_obj_is_hidden(inc_btn));
  sb.hide_arrows(false);
  EXPECT_FALSE(lv_obj_is_hidden(shift_left));
  EXPECT_FALSE(lv_obj_is_hidden(shift_right));
}

TEST_F(UiObjTest, ArcButtonHitTestAndVariants) {
  auto hit_test = [](ui::ArcButton& btn, int32_t dx, int32_t dy) -> bool {
    lv_obj_update_layout(btn.get_lv_obj());
    lv_area_t coords;
    lv_obj_get_coords(btn.get_lv_obj(), &coords);
    const int32_t cx = coords.x1 + lv_obj_get_width(btn.get_lv_obj()) / 2;
    const int32_t cy = coords.y1 + lv_obj_get_height(btn.get_lv_obj()) / 2;

    lv_point_t pt{cx + dx, cy + dy};
    lv_hit_test_info_t info{};
    info.point = &pt;
    info.res = true;
    lv_obj_send_event(btn.get_lv_obj(), LV_EVENT_HIT_TEST, &info);
    return info.res;
  };

  ui::NeonArcButton neon;
  neon.emplace(stage_)
      .radii(50, 100)
      .angles(0, 90)
      .color(0x00FF88)
      .label("Line1\nLine2");

  // Multi-line label splits into 2 child labels inside label_container_
  lv_obj_t* label_container = lv_obj_get_child(neon.get_lv_obj(), 0);
  EXPECT_EQ(lv_obj_get_child_count(label_container), 2u);

  // Hit-test normal arc [0, 90], radius [50, 100] (+10px outer slop)
  EXPECT_TRUE(hit_test(neon, 55, 55));    // ~45 deg, r ~77 -> inside
  EXPECT_FALSE(hit_test(neon, 20, 20));   // r ~28 < 50 -> inside inner hole
  EXPECT_TRUE(hit_test(neon, 76, 76));    // r ~107 <= 110 -> within 10px slop
  EXPECT_FALSE(hit_test(neon, 85, 85));   // r ~120 > 110 -> outside slop
  EXPECT_FALSE(hit_test(neon, -75, 0));   // 180 deg -> outside angle

  // Hit-test wrap-around arc [340, 20]
  neon.angles(340, 20);
  EXPECT_TRUE(hit_test(neon, 75, -10));   // ~352 deg -> inside
  EXPECT_TRUE(hit_test(neon, 75, 10));    // ~8 deg -> inside
  EXPECT_FALSE(hit_test(neon, -75, 0));   // 180 deg -> outside

  // NeonArcButton::render_to_canvas & color_changed() tracking
  ui::Canvas canvas;
  canvas.emplace(stage_);
  canvas.init(220, 220, ui::Canvas::NORMAL);
  canvas.fast_clear(0x00);

  EXPECT_TRUE(neon.color_changed());
  neon.render_to_canvas(canvas, true);
  EXPECT_FALSE(neon.color_changed());
  neon.color(0xFF00AA);
  EXPECT_TRUE(neon.color_changed());
  neon.render_to_canvas(canvas, false);
  EXPECT_FALSE(neon.color_changed());

  // Hidden NeonArcButton skips render and keeps color_changed() dirty
  neon.color(0x112233).hidden(true);
  neon.render_to_canvas(canvas, false);
  EXPECT_TRUE(neon.color_changed());

  // BevelArcButton variants
  ui::BevelArcButton bevel_plain;
  bevel_plain.emplace(stage_, ui::ArcMask::NO_MASK).radii(40, 90).angles(10, 80).color(0x4488FF);
  EXPECT_TRUE(hit_test(bevel_plain, 45, 45));   // 45 deg, r ~64 in [40, 90]
  EXPECT_FALSE(hit_test(bevel_plain, -60, 0));  // 180 deg -> outside
  lv_obj_send_event(bevel_plain.get_lv_obj(), LV_EVENT_CLICKED, nullptr);

  ui::BevelArcButton bevel_bottom;
  bevel_bottom.emplace(stage_, ui::ArcMask::BOTTOM_SECTOR).color(0xFF8800, 0x111111);
  bevel_bottom.update_layout();
  EXPECT_EQ(bevel_bottom.get_width(), 350);  // radii(50, 175) -> 175 * 2
  lv_obj_send_event(bevel_bottom.get_lv_obj(), LV_EVENT_CLICKED, nullptr);

  ui::BevelArcButton bevel_top;
  bevel_top.emplace(stage_, ui::ArcMask::TOP_ARC).color(0x00CCFF, 0x000000);
  bevel_top.update_layout();
  EXPECT_EQ(bevel_top.get_width(), 340);  // radii(110, 170) -> 170 * 2
  lv_obj_send_event(bevel_top.get_lv_obj(), LV_EVENT_CLICKED, nullptr);
}

TEST_F(UiObjTest, PageMenuAndConfirmModalInteractions) {
  // PageMenu card click & back pill click + out-of-bounds guards
  ui::PageMenu menu;
  menu.emplace(stage_, {.anim_ms = 0});
  auto p0 = menu.add_page("One", LV_SYMBOL_AUDIO, 0x00E676);
  auto p1 = menu.add_page("Two", LV_SYMBOL_SETTINGS, 0x4FC3F7);
  ASSERT_EQ(menu.root_page().child_count(), 2u);

  // Clicking second nav card opens page 1
  lv_obj_t* card1 = lv_obj_get_child(menu.root_page().get_lv_obj(), 1);
  lv_obj_send_event(card1, LV_EVENT_CLICKED, nullptr);
  EXPECT_FALSE(menu.is_home());
  EXPECT_EQ(menu.active_page(), 1u);
  EXPECT_FALSE(p1.is_hidden());
  EXPECT_TRUE(p0.is_hidden());

  // Out-of-bounds open_page is a safe no-op
  menu.open_page(99);
  EXPECT_EQ(menu.active_page(), 1u);

  // Clicking back button inside header (child 0 of menu -> child 0 is back_btn_) returns home
  lv_obj_t* header = lv_obj_get_child(menu.get_lv_obj(), 0);
  lv_obj_t* back_btn = lv_obj_get_child(header, 0);
  lv_obj_send_event(back_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_TRUE(menu.is_home());
  EXPECT_TRUE(p1.is_hidden());

  // ConfirmModal confirm/cancel clicks & nullptr reset
  ui::ConfirmModal modal;
  int confirms = 0;
  int cancels = 0;
  modal.emplace({.parent = stage_.get_lv_obj(), .message = "Delete?"})
      .message("Really delete?")
      .on_confirm([&confirms] { ++confirms; })
      .on_cancel([&cancels] { ++cancels; })
      .show();

  // ConfirmModal tree: modal -> [0]=message_label, [1]=confirm_btn, [2]=cancel_btn
  ASSERT_EQ(modal.child_count(), 3u);
  lv_obj_t* message_lbl = lv_obj_get_child(modal.get_lv_obj(), 0);
  lv_obj_t* confirm_btn = lv_obj_get_child(modal.get_lv_obj(), 1);
  lv_obj_t* cancel_btn = lv_obj_get_child(modal.get_lv_obj(), 2);
  EXPECT_STREQ(lv_label_get_text(message_lbl), "Really delete?");

  EXPECT_FALSE(modal.is_hidden());
  lv_obj_send_event(confirm_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_TRUE(modal.is_hidden());
  EXPECT_EQ(confirms, 1);
  EXPECT_EQ(cancels, 0);

  modal.show();
  lv_obj_send_event(cancel_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_TRUE(modal.is_hidden());
  EXPECT_EQ(cancels, 1);

  // Resetting callbacks to nullptr still hides modal without crashing
  modal.on_confirm(nullptr).on_cancel(nullptr).show();
  lv_obj_send_event(confirm_btn, LV_EVENT_CLICKED, nullptr);
  EXPECT_TRUE(modal.is_hidden());
  EXPECT_EQ(confirms, 1);
}

}  // namespace
