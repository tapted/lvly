#pragma once

#include <string>
#include <utility>

#include "lvly/button.h"
#include "lvly/label.h"
#include "lvly/obj.h"

#if LV_USE_BUTTON && LV_USE_LABEL

namespace lvly {

struct ConfirmModalConfig {
  lv_obj_t* parent = nullptr;
  const char* message = "";
  const char* confirm_text = "Yes";
  const char* cancel_text = "No";
  Opa overlay_opacity = LV_OPA_90;
};

class ConfirmModal : public Obj {
 public:
  ConfirmModal() = default;
  ConfirmModal(const ConfirmModal&) = delete;
  ConfirmModal& operator=(const ConfirmModal&) = delete;
  ConfirmModal(ConfirmModal&&) = delete;
  ConfirmModal& operator=(ConfirmModal&&) = delete;

  ConfirmModal& emplace(const ConfirmModalConfig& config = {});

  ConfirmModal& message(const char* value);
  ConfirmModal& message(const std::string& value) { return message(value.c_str()); }

  template <NullableEventCallback F>
  ConfirmModal& on_confirm(F&& cb) {
    if constexpr (std::same_as<std::decay_t<F>, std::nullptr_t>) {
      confirm_btn_.on_click([this] { hide(); });
    } else {
      confirm_btn_.on_click([this, fn = std::forward<F>(cb)](lv_event_t* e) mutable {
        hide();
        detail::invoke_functor(fn, e);
      });
    }
    return *this;
  }

  template <NullableEventCallback F>
  ConfirmModal& on_cancel(F&& cb) {
    if constexpr (std::same_as<std::decay_t<F>, std::nullptr_t>) {
      cancel_btn_.on_click([this] { hide(); });
    } else {
      cancel_btn_.on_click([this, fn = std::forward<F>(cb)](lv_event_t* e) mutable {
        hide();
        detail::invoke_functor(fn, e);
      });
    }
    return *this;
  }

  ConfirmModal& show();
  ConfirmModal& hide();

 private:
  Label message_label_;
  Button confirm_btn_;
  Button cancel_btn_;
};

}  // namespace lvly

#endif  // LV_USE_BUTTON && LV_USE_LABEL
