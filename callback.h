#pragma once

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <type_traits>
#include <utility>

#include "lvgl_wrapper.h"

namespace ui {

template <typename F>
concept EventCallbackWithArg = std::invocable<std::decay_t<F>&, lv_event_t*>;

template <typename F>
concept EventCallbackVoid = !EventCallbackWithArg<F> && std::invocable<std::decay_t<F>&>;

template <typename F>
concept EventCallback = EventCallbackWithArg<F> || EventCallbackVoid<F>;

template <typename F>
concept NullableEventCallback = std::same_as<std::decay_t<F>, std::nullptr_t> || EventCallback<F>;

// Functor that can be packed directly into LVGL's void* user_data with zero
// heap allocation and zero LV_EVENT_DELETE overhead.
template <typename F>
concept SmallInlineFunctor =
    std::is_trivially_copyable_v<F> && std::is_trivially_destructible_v<F> &&
    sizeof(F) <= sizeof(void*) && alignof(F) <= alignof(void*);

class FlexCallback {
 public:
  std::function<void(lv_event_t*)> func;

  FlexCallback() = default;
  FlexCallback(std::nullptr_t) {}

  template <typename F>
    requires(!std::same_as<std::decay_t<F>, FlexCallback> && EventCallbackWithArg<F>)
  FlexCallback(F&& f) : func(std::forward<F>(f)) {}

  template <typename F>
    requires(!std::same_as<std::decay_t<F>, FlexCallback> && EventCallbackVoid<F>)
  FlexCallback(F&& f) : func([fn = std::forward<F>(f)](lv_event_t*) mutable { fn(); }) {}

  explicit operator bool() const { return static_cast<bool>(func); }
  void operator()(lv_event_t* e) const {
    if (func) func(e);
  }
};

namespace detail {

template <typename F>
inline void invoke_functor(F& fn, lv_event_t* e) {
  if constexpr (EventCallbackWithArg<F>) {
    fn(e);
  } else {
    fn();
  }
}

template <typename F>
inline bool is_empty_callback(const F& fn) {
  using DecayF = std::decay_t<F>;
  if constexpr (std::same_as<DecayF, std::nullptr_t>) {
    return true;
  } else if constexpr (std::is_pointer_v<DecayF> || std::same_as<DecayF, FlexCallback>) {
    return !fn;
  } else if constexpr (requires {
                         typename DecayF::result_type;
                         static_cast<bool>(fn);
                       }) {
    // Handles std::function<...>
    return !static_cast<bool>(fn);
  } else {
    return false;
  }
}

struct HeapCallbackBase {
  void (*invoke)(HeapCallbackBase*, lv_event_t*) = nullptr;
  void (*destroy)(HeapCallbackBase*) = nullptr;
  lv_event_dsc_t* delete_dsc = nullptr;
  uint8_t invoke_depth = 0;
  bool pending_destroy = false;
};

template <typename F>
struct HeapCallbackNode final : HeapCallbackBase {
  F fn;

  explicit HeapCallbackNode(F&& f) : fn(std::move(f)) {
    invoke = [](HeapCallbackBase* base, lv_event_t* e) {
      auto* self = static_cast<HeapCallbackNode*>(base);
      invoke_functor(self->fn, e);
    };
    destroy = [](HeapCallbackBase* base) { delete static_cast<HeapCallbackNode*>(base); };
  }

  explicit HeapCallbackNode(const F& f) : fn(f) {
    invoke = [](HeapCallbackBase* base, lv_event_t* e) {
      auto* self = static_cast<HeapCallbackNode*>(base);
      invoke_functor(self->fn, e);
    };
    destroy = [](HeapCallbackBase* base) { delete static_cast<HeapCallbackNode*>(base); };
  }
};

void heap_invoke_trampoline(lv_event_t* e);
void heap_delete_trampoline(lv_event_t* e);
void remove_event_cb(lv_obj_t* obj, lv_event_dsc_t* dsc);

template <NullableEventCallback F>
lv_event_dsc_t* add_event_cb(lv_obj_t* obj, lv_event_code_t filter, F&& fn) {
  using DecayF = std::decay_t<F>;
  if (!obj) return nullptr;
  if constexpr (std::same_as<DecayF, std::nullptr_t>) {
    return nullptr;
  } else {
    if (is_empty_callback(fn)) return nullptr;

    if constexpr (std::is_empty_v<DecayF> && std::is_default_constructible_v<DecayF>) {
      auto* thunk = +[](lv_event_t* e) {
        DecayF f{};
        invoke_functor(f, e);
      };
      return lv_obj_add_event_cb(obj, thunk, filter, nullptr);
    } else if constexpr (SmallInlineFunctor<DecayF>) {
      uintptr_t raw = 0;
      std::memcpy(&raw, &fn, sizeof(DecayF));
      auto* thunk = +[](lv_event_t* e) {
        uintptr_t bits = reinterpret_cast<uintptr_t>(lv_event_get_user_data(e));
        struct Storage {
          std::array<std::byte, sizeof(DecayF)> data;
        };
        Storage s;
        std::memcpy(s.data.data(), &bits, sizeof(DecayF));
        DecayF f = std::bit_cast<DecayF>(s);
        invoke_functor(f, e);
      };
      return lv_obj_add_event_cb(obj, thunk, filter, reinterpret_cast<void*>(raw));
    } else {
      auto* node = new HeapCallbackNode<DecayF>(std::forward<F>(fn));
      lv_event_dsc_t* dsc = lv_obj_add_event_cb(obj, heap_invoke_trampoline, filter, node);
      node->delete_dsc = lv_obj_add_event_cb(obj, heap_delete_trampoline, LV_EVENT_DELETE, node);
      return dsc;
    }
  }
}

}  // namespace detail
}  // namespace ui
