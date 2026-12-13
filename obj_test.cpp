#include "ui/obj.h"

#include <array>
#include <gtest/gtest.h>
#include <memory>
#include <type_traits>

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

}  // namespace
