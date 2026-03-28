#pragma once

#include <string>

#include "button.h"
#include "label.h"
#include "obj.h"

namespace ui {

struct ConfirmModalConfig {
  lv_obj_t* parent = nullptr;
  std::string message = "";
  std::string confirm_text = "Yes";
  std::string cancel_text = "No";
  lv_opa_t overlay_opacity = LV_OPA_90;
};

class ConfirmModal : public Obj<ConfirmModal> {
 public:
  explicit ConfirmModal(const ConfirmModalConfig& config = {});
  ~ConfirmModal() override = default;

  ConfirmModal& message(const std::string& value);
  ConfirmModal& on_confirm(Callback::func_t cb);
  ConfirmModal& on_cancel(Callback::func_t cb);
  ConfirmModal& show();
  ConfirmModal& hide();

 private:
  Callback::func_t on_confirm_cb_;
  Callback::func_t on_cancel_cb_;

  Label* message_label_ = nullptr;
  Button* confirm_btn_ = nullptr;
  Button* cancel_btn_ = nullptr;
};

}  // namespace ui
