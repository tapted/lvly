#pragma once

#include <lvgl.h>
#include <string_view>

#include "lvly/obj.h"

#if LV_USE_QRCODE

namespace lvly {

class QrCode : public Obj {
 public:
  QrCode() = default;

  static QrCode create(lv_obj_t* parent) {
    QrCode qr;
    qr.emplace(parent);
    return qr;
  }
  static QrCode create(const Obj& parent) { return create(parent.get_lv_obj()); }

  QrCode& emplace(lv_obj_t* parent) {
    set_lv_obj(lv_qrcode_create(parent));
    return *this;
  }
  QrCode& emplace(const Obj& parent) { return emplace(parent.get_lv_obj()); }

  QrCode& qr_size(int32_t sz) {
    lv_qrcode_set_size(lv_obj(), sz);
    return *this;
  }

  QrCode& dark_color(Color c) {
    lv_qrcode_set_dark_color(lv_obj(), c.value);
    return *this;
  }

  QrCode& light_color(Color c) {
    lv_qrcode_set_light_color(lv_obj(), c.value);
    return *this;
  }

  QrCode& quiet_zone(bool enabled) {
    lv_qrcode_set_quiet_zone(lv_obj(), enabled);
    return *this;
  }

  lv_result_t update(const void* data, uint32_t len) {
    return lv_qrcode_update(lv_obj(), data, len);
  }
  lv_result_t update(std::string_view data) {
    return lv_qrcode_update(lv_obj(), data.data(), static_cast<uint32_t>(data.size()));
  }
};

static_assert(sizeof(QrCode) == sizeof(lv_obj_t*));

}  // namespace lvly

#endif  // LV_USE_QRCODE
