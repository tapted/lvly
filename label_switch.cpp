#include "ui/label_switch.h"

#include "ui/label.h"

namespace ui {

LabelSwitch::LabelSwitch(lv_obj_t* parent) : Object(parent) {
  // 1. Configure the Root Container as a seamless wrapper
  container()
      .flex_flow(LV_FLEX_FLOW_ROW)
      .flex_align(LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER)
      .size(LV_SIZE_CONTENT, LV_SIZE_CONTENT)
      .pad_gap(10);  // Standard spacing between the label and the switch

  // 2. Create internal widgets
  label_ = new Label(this);
  label_->text(text_off_).text_color(0xFFFFFF);

  switch_obj_ = lv_switch_create(lv_obj_);

  // Force the switch to bubble its value-changed events up to the root container
  // so `on_event` bindings work naturally.
  lv_obj_add_flag(switch_obj_, LV_OBJ_FLAG_EVENT_BUBBLE);

  // 3. Internal hook to keep the label text in sync when toggled
  on_event(LV_EVENT_VALUE_CHANGED, [this](lv_event_t*) { update_label(); });
}

LabelSwitch::LabelSwitch(ObjBase* parent) : LabelSwitch(parent->get_lv_obj()) {
}

LabelSwitch& LabelSwitch::labels(const std::string& off_text, const std::string& on_text) {
  text_off_ = off_text;
  text_on_ = on_text;
  update_label();
  return *this;
}

LabelSwitch& LabelSwitch::state(bool is_on, lv_anim_enable_t anim) {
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
  // Binds the user's callback alongside our internal text-syncing hook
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
    label_->text(text_on_);
  } else {
    label_->text(text_off_);
  }
}

}  // namespace ui