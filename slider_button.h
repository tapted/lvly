#pragma once

#include <functional>
#include <lvgl.h>
#include <string>

#include "ui/obj.h"

namespace ui {

class SliderButton : public Obj<SliderButton, EventObjBase> {
 public:
  explicit SliderButton(lv_obj_t* parent);
  explicit SliderButton(ObjBase* parent);

  static SliderButton& in(ObjBase* parent) { return *new SliderButton(parent); }

  ~SliderButton() override;

  SliderButton& label(const std::string& text);
  SliderButton& on_click(Callback::func_t cb);

  template <class Dispatcher>
  SliderButton& on_click(Dispatcher& dispatcher, std::function<void()> action) {
    click_event_token_ = on_event(
        get_unlocked_event(),
        [this, &dispatcher, action = std::move(action)] { dispatcher.dispatch(this, action); });
    return *this;
  }

 private:
  static lv_event_code_t get_unlocked_event();

  lv_obj_t* lv_label_ = nullptr;
  SingleEventToken click_event_token_{this};
};

}  // namespace ui