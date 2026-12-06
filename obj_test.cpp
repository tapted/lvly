#include "ui/obj.h"

#include <gtest/gtest.h>
#include <memory>

#include "support/puck_test_base.h"
#include "ui/arc.h"
#include "ui/button.h"
#include "ui/confirm_modal.h"
#include "ui/image.h"
#include "ui/label.h"
#include "ui/label_switch.h"
#include "ui/led_ring.h"
#include "ui/neon_arc_button.h"
#include "ui/object.h"
#include "ui/roller.h"
#include "ui/slider_button.h"
#include "ui/spinbox.h"

namespace {

static_assert(sizeof(ui::ObjBase) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Object) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Image) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Label) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::LedRing) == sizeof(lv_obj_t*));
static_assert(sizeof(ui::Roller) == sizeof(lv_obj_t*));

static_assert(!std::is_copy_constructible_v<ui::Spinbox>);
static_assert(!std::is_move_constructible_v<ui::Spinbox>);
static_assert(!std::is_copy_constructible_v<ui::LabelSwitch>);
static_assert(!std::is_move_constructible_v<ui::LabelSwitch>);
static_assert(!std::is_copy_constructible_v<ui::ConfirmModal>);
static_assert(!std::is_move_constructible_v<ui::ConfirmModal>);
static_assert(!std::is_copy_constructible_v<ui::NeonArcButton>);
static_assert(!std::is_move_constructible_v<ui::NeonArcButton>);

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
}

}  // namespace
