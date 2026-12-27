#include "lvly/callback.h"

namespace lvly::detail {

void heap_invoke_trampoline(lv_event_t* e) {
  auto* cb = static_cast<HeapCallbackBase*>(lv_event_get_user_data(e));
  ++cb->invoke_depth;
  cb->invoke(cb, e);
  --cb->invoke_depth;
  if (cb->invoke_depth == 0 && cb->pending_destroy) {
    cb->destroy(cb);
  }
}

void heap_delete_trampoline(lv_event_t* e) {
  auto* cb = static_cast<HeapCallbackBase*>(lv_event_get_user_data(e));
  if (cb->invoke_depth > 0) {
    cb->pending_destroy = true;
  } else {
    cb->destroy(cb);
  }
}

void remove_event_cb(lv_obj_t* obj, lv_event_dsc_t* dsc) {
  if (!obj || !dsc) return;
  if (lv_event_dsc_get_cb(dsc) == heap_invoke_trampoline) {
    auto* node = static_cast<HeapCallbackBase*>(lv_event_dsc_get_user_data(dsc));
    lv_event_dsc_t* del_dsc = node->delete_dsc;
    lv_obj_remove_event_dsc(obj, dsc);
    if (del_dsc) {
      lv_obj_remove_event_dsc(obj, del_dsc);
      node->delete_dsc = nullptr;
    }
    if (node->invoke_depth > 0) {
      node->pending_destroy = true;
    } else {
      node->destroy(node);
    }
  } else {
    lv_obj_remove_event_dsc(obj, dsc);
  }
}

}  // namespace lvly::detail
