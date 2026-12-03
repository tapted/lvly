#pragma once

#include "ui/obj.h"

namespace ui {

class Roller : public Obj<Roller> {
 public:
  Roller() = default;

  static Roller create(lv_obj_t* parent) {
    Roller roller;
    roller.emplace(parent);
    return roller;
  }
  static Roller create(const ObjBase& parent) { return create(parent.get_lv_obj()); }

  Roller& emplace(lv_obj_t* parent);
  Roller& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  Roller& options(const char* values, lv_roller_mode_t mode = LV_ROLLER_MODE_NORMAL) {
    lv_roller_set_options(lv_obj(), values, mode);
    return *this;
  }

  Roller& visible_row_count(uint32_t row_count) {
    lv_roller_set_visible_row_count(lv_obj(), row_count);
    return *this;
  }

  uint32_t get_selected() const { return lv_roller_get_selected(lv_obj()); }
  void set_selected(uint32_t value, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_roller_set_selected(lv_obj(), value, anim);
  }

  Roller& selected(uint32_t value, lv_anim_enable_t anim = LV_ANIM_OFF) {
    lv_roller_set_selected(lv_obj(), value, anim);
    return *this;
  }
};

static_assert(sizeof(Roller) == sizeof(lv_obj_t*));

}  // namespace ui
