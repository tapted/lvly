#include "lvly/composite/label_switch.h"

#if LV_USE_LABEL && LV_USE_SWITCH

namespace lvly {

LabelSwitch& LabelSwitch::emplace(lv_obj_t* parent) {
  change_dsc_ = nullptr;
  set_lv_obj(lv_obj_create(parent));

  // 1. Configure the root container
  remove_style_all()
      .scrollable(false)
      .clickable(true)
      .pad({.all = 12})
      .flex_row({.main = FlexAlign::SpaceBetween, .gap = 10});

  // 2. Create internal widgets
  label_.emplace(lv_obj()).text_static(text_off_).text_color(0xFFFFFF).clickable(false);
  switch_.emplace(lv_obj()).clickable(false);  // Pass touches through to root

  // 3. Dynamic auto-sizing: scale switch to 50% of container height
  on_event(LV_EVENT_SIZE_CHANGED, [this](lv_event_t*) {
    int32_t container_h = get_height();
    if (container_h > 0) {
      int32_t switch_h = container_h / 2;
      int32_t switch_w = switch_h * 2;
      switch_.size(switch_w, switch_h);
    }
  });

  // 4. Handle clicks at the container level
  on_event(LV_EVENT_CLICKED, [this](lv_event_t*) {
    state(!is_on());
    lv_obj_send_event(lv_obj(), LV_EVENT_VALUE_CHANGED, nullptr);
  });

  return *this;
}

LabelSwitch& LabelSwitch::labels(const char* off_text, const char* on_text) {
  text_off_ = off_text ? off_text : "";
  text_on_ = on_text ? on_text : "";
  update_label();
  return *this;
}

LabelSwitch& LabelSwitch::state(bool is_on, lv_anim_enable_t /*anim*/) {
  switch_.checked(is_on);
  update_label();
  return *this;
}

bool LabelSwitch::is_on() const {
  return switch_.is_checked();
}

LabelSwitch& LabelSwitch::text_color(Color color, lv_style_selector_t selector) {
  label_.text_color(color, selector);
  return *this;
}

LabelSwitch& LabelSwitch::text_font(const lv_font_t* font, lv_style_selector_t selector) {
  label_.text_font(font, selector);
  return *this;
}

void LabelSwitch::update_label() {
  label_.text_static(is_on() ? text_on_ : text_off_);
}

}  // namespace lvly

#endif  // LV_USE_LABEL && LV_USE_SWITCH
