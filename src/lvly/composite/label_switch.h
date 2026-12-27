#pragma once

#include <utility>

#include "lvly/label.h"
#include "lvly/obj.h"
#include "lvly/switch.h"

#if LV_USE_LABEL && LV_USE_SWITCH

namespace lvly {

class LabelSwitch : public Obj {
 public:
  LabelSwitch() = default;
  LabelSwitch(const LabelSwitch&) = delete;
  LabelSwitch& operator=(const LabelSwitch&) = delete;
  LabelSwitch(LabelSwitch&&) = delete;
  LabelSwitch& operator=(LabelSwitch&&) = delete;

  LabelSwitch& emplace(lv_obj_t* parent);
  LabelSwitch& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  // Labels must point to static/long-lived C strings (e.g. string literals).
  LabelSwitch& labels(const char* off_text, const char* on_text);

  // Programmatically change the switch state.
  LabelSwitch& state(bool is_on, lv_anim_enable_t anim = LV_ANIM_ON);
  bool is_on() const;

  template <NullableEventCallback F>
  LabelSwitch& on_change(F&& cb) {
    remove_event(change_dsc_);
    change_dsc_ = on_event(LV_EVENT_VALUE_CHANGED, std::forward<F>(cb));
    return *this;
  }

  // Route styling to the internal label.
  LabelSwitch& text_color(Color color, lv_style_selector_t selector = 0);
  LabelSwitch& text_font(const lv_font_t* font, lv_style_selector_t selector = 0);

 private:
  void update_label();

  Label label_;
  Switch switch_;
  const char* text_off_ = "Off";
  const char* text_on_ = "On";
  lv_event_dsc_t* change_dsc_ = nullptr;
};

}  // namespace lvly

#endif  // LV_USE_LABEL && LV_USE_SWITCH
