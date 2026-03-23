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

  struct Config {
    lv_obj_t* parent = nullptr;
    std::optional<Size> size;
    Position pos = {Align::Default, 0, 0};
    bool hidden = false;
  };

  virtual ~Obj();

  void set_hidden(bool hidden);
  lv_obj_t* get_lv_obj() const;

 protected:
  // Derived classes must pass the created lv_obj_t* to this constructor
  explicit Obj(lv_obj_t* obj);

  void apply_base_config(const Config& config);
  static lv_align_t to_lv_align(Align align);

  lv_obj_t* lv_obj_ = nullptr;

 private:
  static void delete_event_cb(lv_event_t* e);
};

}  // namespace ui