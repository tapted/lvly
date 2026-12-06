#pragma once

#include <initializer_list>
#include <lvgl.h>
#include <tuple>
#include <type_traits>
#include <utility>

#include "ui/callback.h"

namespace ui {

enum class Align {
  Default = LV_ALIGN_DEFAULT,
  TopLeft = LV_ALIGN_TOP_LEFT,
  TopMid = LV_ALIGN_TOP_MID,
  TopRight = LV_ALIGN_TOP_RIGHT,
  BottomLeft = LV_ALIGN_BOTTOM_LEFT,
  BottomMid = LV_ALIGN_BOTTOM_MID,
  BottomRight = LV_ALIGN_BOTTOM_RIGHT,
  LeftMid = LV_ALIGN_LEFT_MID,
  RightMid = LV_ALIGN_RIGHT_MID,
  Center = LV_ALIGN_CENTER,

  OutTopLeft = LV_ALIGN_OUT_TOP_LEFT,
  OutTopMid = LV_ALIGN_OUT_TOP_MID,
  OutTopRight = LV_ALIGN_OUT_TOP_RIGHT,
  OutBottomLeft = LV_ALIGN_OUT_BOTTOM_LEFT,
  OutBottomMid = LV_ALIGN_OUT_BOTTOM_MID,
  OutBottomRight = LV_ALIGN_OUT_BOTTOM_RIGHT,
  OutLeftTop = LV_ALIGN_OUT_LEFT_TOP,
  OutLeftMid = LV_ALIGN_OUT_LEFT_MID,
  OutLeftBottom = LV_ALIGN_OUT_LEFT_BOTTOM,
  OutRightTop = LV_ALIGN_OUT_RIGHT_TOP,
  OutRightMid = LV_ALIGN_OUT_RIGHT_MID,
  OutRightBottom = LV_ALIGN_OUT_RIGHT_BOTTOM,
};

// Lightweight, non-owning handle around an lv_obj_t*.
// LVGL's parent-child tree owns widget deletion; call destroy() explicitly to
// delete a widget (and its children) mid-screen.
class ObjBase {
 public:
  static void hide(std::initializer_list<ObjBase*> objects);
  static void show(std::initializer_list<ObjBase*> objects);

  ObjBase() = default;
  ~ObjBase() = default;

  lv_obj_t* get_lv_obj() const { return lv_obj_; }
  explicit operator bool() const { return lv_obj_ != nullptr; }

  void delete_all_children() {
    if (lv_obj_) lv_obj_clean(lv_obj_);
  }

  void destroy() {
    if (lv_obj_) {
      lv_obj_delete(lv_obj_);
      lv_obj_ = nullptr;
    }
  }

  // Clear the handle without deleting (e.g. after parent->delete_all_children()).
  void detach() { lv_obj_ = nullptr; }

  template <NullableEventCallback F>
  lv_event_dsc_t* on_event(lv_event_code_t filter, F&& callback) {
    return detail::add_event_cb(lv_obj_, filter, std::forward<F>(callback));
  }

  void remove_event(lv_event_dsc_t* dsc) { detail::remove_event_cb(lv_obj_, dsc); }

 protected:
  explicit ObjBase(lv_obj_t* obj) : lv_obj_(obj) {}

  void set_lv_obj(lv_obj_t* obj) { lv_obj_ = obj; }
  lv_obj_t* lv_obj() const { return lv_obj_; }

  static lv_align_t to_lv_align(Align align) { return static_cast<lv_align_t>(align); }
  static lv_text_align_t to_lv_text_align(Align align);

 private:
  lv_obj_t* lv_obj_ = nullptr;
};

static_assert(sizeof(ObjBase) == sizeof(lv_obj_t*),
              "ObjBase must remain a zero-overhead single-pointer handle");

namespace detail {
inline void set_hidden_one(ObjBase& obj, bool hidden) {
  if (auto* lv = obj.get_lv_obj()) {
    if (hidden) {
      lv_obj_add_flag(lv, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_remove_flag(lv, LV_OBJ_FLAG_HIDDEN);
    }
  }
}
inline void set_hidden_one(ObjBase* obj, bool hidden) {
  if (obj) set_hidden_one(*obj, hidden);
}
}  // namespace detail

template <typename... Ts>
inline void hide(Ts&&... objs) {
  (detail::set_hidden_one(objs, true), ...);
}

template <typename... Ts>
inline void show(Ts&&... objs) {
  (detail::set_hidden_one(objs, false), ...);
}

template <typename T>
class Obj : public ObjBase {
 public:
  using Size = std::pair<lv_coord_t, lv_coord_t>;
  using Position = std::tuple<Align, lv_coord_t, lv_coord_t>;

  T& set_state(lv_state_t state, bool enabled = true) {
    if (enabled) {
      lv_obj_add_state(lv_obj(), state);
    } else {
      lv_obj_remove_state(lv_obj(), state);
    }
    return static_cast<T&>(*this);
  }
  T& set_flag(lv_obj_flag_t flag, bool enabled = true) {
    if (enabled) {
      lv_obj_add_flag(lv_obj(), flag);
    } else {
      lv_obj_remove_flag(lv_obj(), flag);
    }
    return static_cast<T&>(*this);
  }
  T& scrollable(bool scrollable = true) {
    // Assume that if an object is scrollable, it should also be clickable to
    // allow for touch scrolling.
    return clickable(scrollable).set_flag(LV_OBJ_FLAG_SCROLLABLE, scrollable);
  }
  T& hidden(bool hidden = true) { return set_flag(LV_OBJ_FLAG_HIDDEN, hidden); }
  T& clickable(bool clickable = true) { return set_flag(LV_OBJ_FLAG_CLICKABLE, clickable); }
  T& disable(bool disable = true) { return set_state(LV_STATE_DISABLED, disable); }

  bool is_hidden() const { return lv_obj_has_flag(lv_obj(), LV_OBJ_FLAG_HIDDEN); }

  T& scrollbar_mode(lv_scrollbar_mode_t mode) {
    lv_obj_set_scrollbar_mode(lv_obj(), mode);
    return static_cast<T&>(*this);
  }
  T& size(lv_coord_t width, lv_coord_t height = LV_SIZE_CONTENT) {
    lv_obj_set_size(lv_obj(), width, height);
    return static_cast<T&>(*this);
  }
  T& pos(Align align, lv_coord_t x_offset = 0, lv_coord_t y_offset = 0) {
    lv_obj_align(lv_obj(), to_lv_align(align), x_offset, y_offset);
    return static_cast<T&>(*this);
  }
  T& center_on_parent() {
    lv_obj_center(lv_obj());
    return static_cast<T&>(*this);
  }
  T& move_foreground() {
    lv_obj_move_foreground(lv_obj());
    return static_cast<T&>(*this);
  }
  T& radius(lv_coord_t radius = LV_RADIUS_CIRCLE, lv_style_selector_t selector = 0) {
    lv_obj_set_style_radius(lv_obj(), radius, selector);
    return static_cast<T&>(*this);
  }
  T& clip_corner(bool clip = true, lv_style_selector_t selector = 0) {
    lv_obj_set_style_clip_corner(lv_obj(), clip, selector);
    return static_cast<T&>(*this);
  }

  T& bg_color(lv_color_t color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_color(lv_obj(), color, selector);
    return static_cast<T&>(*this);
  }
  T& bg_color(uint32_t hex, lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_color(lv_obj(), lv_color_hex(hex), selector);
    return static_cast<T&>(*this);
  }
  // Accept opacity as either a 0-255 integer or a 0.0-1.0 float. Takes int
  // because lv_opa_t is a typedef for uint8_t and will confuse overload
  // resolution.
  T& bg_opa(int opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_opa(lv_obj(), opa, selector);
    return static_cast<T&>(*this);
  }
  T& bg_opa(float opa, lv_style_selector_t selector = 0) {
    lv_obj_set_style_bg_opa(lv_obj(), static_cast<lv_opa_t>(opa * 255), selector);
    return static_cast<T&>(*this);
  }
  T& text_color(lv_color_t color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_color(lv_obj(), color, selector);
    return static_cast<T&>(*this);
  }
  T& text_color(uint32_t hex, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_color(lv_obj(), lv_color_hex(hex), selector);
    return static_cast<T&>(*this);
  }
  T& text_font(const lv_font_t* font, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_font(lv_obj(), font, selector);
    return static_cast<T&>(*this);
  }
  T& text_align(Align align = Align::Center, lv_style_selector_t selector = 0) {
    lv_obj_set_style_text_align(lv_obj(), to_lv_text_align(align), selector);
    return static_cast<T&>(*this);
  }

  T& border_width(int32_t width, lv_style_selector_t selector = 0) {
    lv_obj_set_style_border_width(lv_obj(), width, selector);
    return static_cast<T&>(*this);
  }
  T& border_color(lv_color_t color, lv_style_selector_t selector = 0) {
    lv_obj_set_style_border_color(lv_obj(), color, selector);
    return static_cast<T&>(*this);
  }
  T& border_color(uint32_t hex, lv_style_selector_t selector = 0) {
    lv_obj_set_style_border_color(lv_obj(), lv_color_hex(hex), selector);
    return static_cast<T&>(*this);
  }

  T& pad_all(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_all(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }
  T& pad_gap(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_gap(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }
  T& pad_bottom(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_bottom(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }
  T& pad_top(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_top(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }
  T& pad_left(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_left(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }
  T& pad_right(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_pad_right(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }

  T& margin_all(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_margin_all(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }
  T& margin_top(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_margin_top(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }
  T& margin_bottom(lv_coord_t value, lv_style_selector_t selector = 0) {
    lv_obj_set_style_margin_bottom(lv_obj(), value, selector);
    return static_cast<T&>(*this);
  }

  T& remove_style_all() {
    lv_obj_remove_style_all(lv_obj());
    return static_cast<T&>(*this);
  }

  T& container() { return bg_opa(LV_OPA_TRANSP).border_width(0).pad_all(0).scrollable(false); }

 protected:
  using ObjBase::lv_obj;
  using ObjBase::ObjBase;
};

}  // namespace ui
