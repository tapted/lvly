#pragma once

#include <string>

#include "ui/object.h"

namespace ui {
class Label;

class LabelSwitch : public Object {
 public:
  explicit LabelSwitch(lv_obj_t* parent);
  explicit LabelSwitch(ObjBase* parent);
  ~LabelSwitch() override = default;

  // Set the text for the off and on states respectively
  LabelSwitch& labels(const std::string& off_text, const std::string& on_text);

  // Programmatically change the switch state
  LabelSwitch& state(bool is_on, lv_anim_enable_t anim = LV_ANIM_ON);
  bool is_on() const;

  // Register a callback for when the user toggles the switch
  LabelSwitch& on_change(Callback::func_t cb);

  // --- Route styling to the internal label ---
  LabelSwitch& text_color(uint32_t hex, lv_style_selector_t selector = 0);
  LabelSwitch& text_font(const lv_font_t* font, lv_style_selector_t selector = 0);

 private:
  void update_label();

  Label* label_ = nullptr;
  lv_obj_t* switch_obj_ = nullptr;

  std::string text_off_ = "Off";
  std::string text_on_ = "On";

  SingleEventToken change_event_token_{this};
};

}  // namespace ui