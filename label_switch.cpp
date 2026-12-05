#include "ui/label_switch.h"

namespace ui {

LabelSwitch& LabelSwitch::emplace(lv_obj_t* parent) {
  change_dsc_ = nullptr;
  set_lv_obj(lv_obj_create(parent));

  // 1. Configure the Root Container
  container().clickable(true).pad_gap(10).pad_all(12);
  lv_obj_set_layout(lv_obj(), LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(lv_obj(), LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(lv_obj(), LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);

  // 2. Create internal widgets
  label_.emplace(lv_obj()).text_static(text_off_).text_color(0xFFFFFF).clickable(false);

  switch_obj_ = lv_switch_create(lv_obj());
  lv_obj_remove_flag(switch_obj_, LV_OBJ_FLAG_CLICKABLE);  // Pass touches through

  // 3. Dynamic Auto-Sizing
  // Listen to the container's size to dynamically scale the switch to 50% height
  on_event(LV_EVENT_SIZE_CHANGED, [this](lv_event_t*) {
    lv_coord_t container_h = lv_obj_get_height(lv_obj());
    if (container_h > 0) {
      lv_coord_t switch_h = container_h / 2;
      lv_coord_t switch_w = switch_h * 2;
      lv_obj_set_size(switch_obj_, switch_w, switch_h);
    }
  });

  // 4. Handle Clicks at the Container Level
  on_event(LV_EVENT_CLICKED, [this](lv_event_t*) {
    state(!is_on());
    // Fire the value changed event so any user `on_change` callbacks trigger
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
  if (is_on) {
    lv_obj_add_state(switch_obj_, LV_STATE_CHECKED);
  } else {
    lv_obj_remove_state(switch_obj_, LV_STATE_CHECKED);
  }
  update_label();
  return *this;
}

bool LabelSwitch::is_on() const {
  return lv_obj_has_state(switch_obj_, LV_STATE_CHECKED);
}

LabelSwitch& LabelSwitch::text_color(uint32_t hex, lv_style_selector_t selector) {
  label_.text_color(hex, selector);
  return *this;
}

LabelSwitch& LabelSwitch::text_font(const lv_font_t* font, lv_style_selector_t selector) {
  label_.text_font(font, selector);
  return *this;
}

void LabelSwitch::update_label() {
  if (is_on()) {
    label_.text_static(text_on_);
  } else {
    label_.text_static(text_off_);
  }
}

}  // namespace ui
