#pragma once

#include <lvgl.h>
#include <optional>
#include <tuple>
#include <utility>

namespace ui {

enum class Align {
  TopMid,
  Center,
  LeftMid,
  BottomMid,
  Default,
};

class Obj {
 public:
  using Size = std::pair<lv_coord_t, lv_coord_t>;
  using Position = std::tuple<Align, lv_coord_t, lv_coord_t>;

  virtual ~Obj();

  Obj& hidden(bool hidden) {
    set_hidden(hidden);
    return *this;
  }
  Obj& size(lv_coord_t width, lv_coord_t height) {
    lv_obj_set_size(lv_obj_, width, height);
    return *this;
  }
  Obj& pos(Align align, lv_coord_t x_offset = 0, lv_coord_t y_offset = 0) {
    lv_obj_align(lv_obj_, to_lv_align(align), x_offset, y_offset);
    return *this;
  }

  void set_hidden(bool hidden);
  lv_obj_t* get_lv_obj() const;

 protected:
  // Derived classes must pass the created lv_obj_t* to this constructor
  explicit Obj(lv_obj_t* obj);

  static lv_align_t to_lv_align(Align align);

  lv_obj_t* lv_obj_ = nullptr;

 private:
  static void delete_event_cb(lv_event_t* e);
};

}  // namespace ui