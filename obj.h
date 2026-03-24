#pragma once

#include <optional>
#include <tuple>
#include <utility>

#include "lvgl_wrapper.h"

namespace ui {

enum class Align {
  TopMid,
  Center,
  LeftMid,
  BottomMid,
  Default,
};

class ObjBase {
 public:
  virtual ~ObjBase();

  void set_hidden(bool hidden);
  lv_obj_t* get_lv_obj() const;

 protected:
  ObjBase() = default;
  explicit ObjBase(lv_obj_t* obj);

  static lv_align_t to_lv_align(Align align);

  lv_obj_t* lv_obj_ = nullptr;

 private:
  static void delete_event_cb(lv_event_t* e);
};

template <typename T>
class Obj : public ObjBase {
 public:
  using Size = std::pair<lv_coord_t, lv_coord_t>;
  using Position = std::tuple<Align, lv_coord_t, lv_coord_t>;

  T& hidden(bool hidden) {
    set_hidden(hidden);
    return static_cast<T&>(*this);
  }
  T& size(lv_coord_t width, lv_coord_t height) {
    lv_obj_set_size(lv_obj_, width, height);
    return static_cast<T&>(*this);
  }
  T& pos(Align align, lv_coord_t x_offset = 0, lv_coord_t y_offset = 0) {
    lv_obj_align(lv_obj_, to_lv_align(align), x_offset, y_offset);
    return static_cast<T&>(*this);
  }

 protected:
  using ObjBase::ObjBase;  // Inherit the base constructor
};

}  // namespace ui