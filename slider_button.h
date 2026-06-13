#pragma once

#include <functional>
#include <string>

#include "lvgl_wrapper.h"

#include "ui/obj.h"

namespace ui {

class SliderButton : public Obj<SliderButton> {
 public:
  explicit SliderButton(lv_obj_t* parent);
  explicit SliderButton(ObjBase* parent);

  static SliderButton& in(ObjBase* parent) { return *new SliderButton(parent); }

  ~SliderButton() override;

  SliderButton& label(const std::string& text);
  SliderButton& on_click(Callback::func_t cb);

 private:
  lv_obj_t* lv_label_ = nullptr;
  SingleEventToken click_event_token_{this};
};

}  // namespace ui