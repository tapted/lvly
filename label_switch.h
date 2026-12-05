#pragma once

#include <utility>

#include "ui/label.h"
#include "ui/obj.h"

namespace ui {

class LabelSwitch : public Obj<LabelSwitch> {
 public:
  LabelSwitch() = default;
  LabelSwitch(const LabelSwitch&) = delete;
  LabelSwitch& operator=(const LabelSwitch&) = delete;
  LabelSwitch(LabelSwitch&&) = delete;
  LabelSwitch& operator=(LabelSwitch&&) = delete;

  LabelSwitch& emplace(lv_obj_t* parent);
  LabelSwitch& emplace(const ObjBase& parent) { return emplace(parent.get_lv_obj()); }

  // Labels must point to static/long-lived C strings (e.g. string literals).
  LabelSwitch& labels(const char* off_text, const char* on_text);

  // Programmatically change the switch state
  LabelSwitch& state(bool is_on, lv_anim_enable_t anim = LV_ANIM_ON);
  bool is_on() const;

  template <NullableEventCallback F>
  LabelSwitch& on_change(F&& cb) {
    remove_event(change_dsc_);
    change_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

  // Route styling to the internal label
  LabelSwitch& text_color(uint32_t hex, lv_style_selector_t selector = 0);
  LabelSwitch& text_font(const lv_font_t* font, lv_style_selector_t selector = 0);

 private:
  void update_label();

  Label label_;
  lv_obj_t* switch_obj_ = nullptr;
  const char* text_off_ = "Off";
  const char* text_on_ = "On";
  lv_event_dsc_t* change_dsc_ = nullptr;
};

}  // namespace ui
