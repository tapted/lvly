#include "ui/label_switch.h"

#include "ui/label.h"

namespace ui {

LabelSwitch::LabelSwitch(lv_obj_t* parent) : Object(parent) {
  // 1. Configure the Root Container
  container()
      .clickable(true)  // Make the ENTIRE row clickable, not just the switch
      .flex_flow(LV_FLEX_FLOW_ROW)
      .flex_align(LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER)
      .pad_gap(10)
      .pad_all(12);  // Give the container itself some internal breathing room

  // 2. Create internal widgets
  label_ = new Label(this);
  label_->text_str(text_off_).text_color(0xFFFFFF);
  lv_obj_remove_flag(label_->get_lv_obj(), LV_OBJ_FLAG_CLICKABLE);  // Pass touches through

  switch_obj_ = lv_switch_create(lv_obj());
  lv_obj_remove_flag(switch_obj_, LV_OBJ_FLAG_CLICKABLE);  // Pass touches through

  // 3. Dynamic Auto-Sizing
  // Listen to the container's size to dynamically scale the switch to 50% height
  on_event(LV_EVENT_SIZE_CHANGED, [this](lv_event_t*) {
    lv_coord_t container_h = lv_obj_get_height(lv_obj());
    if (container_h > 0) {
      lv_coord_t switch_h = container_h / 2;
      lv_coord_t switch_w = switch_h * 2;  // Maintain standard 2:1 switch aspect ratio
      lv_obj_set_size(switch_obj_, switch_w, switch_h);
    }
  });

  // 4. Handle Clicks at the Container Level
  on_event(LV_EVENT_CLICKED, [this](lv_event_t*) {
    state(!is_on());
    // Fire the value changed event so any user `on_change` callbacks trigger
    lv_obj_send_event(lv_obj(), LV_EVENT_VALUE_CHANGED, nullptr);
  });
}

LabelSwitch::LabelSwitch(ObjBase* parent) : LabelSwitch(parent->get_lv_obj()) {
}

LabelSwitch& LabelSwitch::labels(const std::string& off_text, const std::string& on_text) {
  text_off_ = off_text;
  text_on_ = on_text;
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

LabelSwitch& LabelSwitch::on_change(Callback::func_t cb) {
  change_event_token_ = on_event(LV_EVENT_VALUE_CHANGED, std::move(cb));
  return *this;
}

LabelSwitch& LabelSwitch::text_color(uint32_t hex, lv_style_selector_t selector) {
  label_->text_color(hex, selector);
  return *this;
}

LabelSwitch& LabelSwitch::text_font(const lv_font_t* font, lv_style_selector_t selector) {
  label_->text_font(font, selector);
  return *this;
}

void LabelSwitch::update_label() {
  if (is_on()) {
    label_->text_str(text_on_);
  } else {
    label_->text_str(text_off_);
  }
}

}  // namespace ui