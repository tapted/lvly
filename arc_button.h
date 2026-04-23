#pragma once

#include <string>

#include "ui/obj.h"

namespace ui {
class Label;

class ArcButton : public Obj<ArcButton> {
 public:
  // angles: 0 is 3 o'clock, 90 is 6 o'clock, 180 is 9 o'clock.
  // For a bottom arc, try start_angle=20, end_angle=160
  ArcButton(ObjBase* parent, int32_t start_angle, int32_t end_angle, int32_t thickness,
            uint32_t color);

  ArcButton& label(const std::string& text);

  ArcButton& on_click(Callback::func_t cb) {
    click_event_token_ = on_event(LV_EVENT_CLICKED, std::move(cb));
    return *this;
  }

 private:
  ui::Label* label_ = nullptr;
  SingleEventToken click_event_token_{this};
};

}  // namespace ui