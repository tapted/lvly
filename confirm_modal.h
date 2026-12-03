#pragma once

#include <string>

#include "ui/button.h"
#include "ui/label.h"
#include "ui/obj.h"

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
  ConfirmModal() = default;
  ConfirmModal(const ConfirmModal&) = delete;
  ConfirmModal& operator=(const ConfirmModal&) = delete;
  ConfirmModal(ConfirmModal&&) = delete;
  ConfirmModal& operator=(ConfirmModal&&) = delete;

  ConfirmModal& emplace(const ConfirmModalConfig& config = {});

  ConfirmModal& message(const std::string& value);
  ConfirmModal& on_confirm(FlexCallback cb);
  ConfirmModal& on_cancel(FlexCallback cb);
  ConfirmModal& show();
  ConfirmModal& hide();

 private:
  FlexCallback on_confirm_cb_;
  FlexCallback on_cancel_cb_;

  Label message_label_;
  Button confirm_btn_;
  Button cancel_btn_;
};

}  // namespace ui
