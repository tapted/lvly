#pragma once

#include <functional>
#include <type_traits>

#include "lvgl_wrapper.h"

namespace ui {
class ObjBase;
}  // namespace ui

namespace ui {

// 1. A C++11 safe equivalent of std::void_t
template <typename... Ts>
struct make_void {
  typedef void type;
};
template <typename... Ts>
using void_t = typename make_void<Ts...>::type;

// 2. Trait: Does the lambda accept an lv_event_t*?
template <typename F, typename = void>
struct takes_event : std::false_type {};

template <typename F>
struct takes_event<F, void_t<decltype(std::declval<F>()(std::declval<lv_event_t*>()))>>
    : std::true_type {};

// 3. Trait: Does the lambda accept NO arguments?
template <typename F, typename = void>
struct takes_void : std::false_type {};

template <typename F>
struct takes_void<F, void_t<decltype(std::declval<F>()())>> : std::true_type {};

class FlexCallback {
 public:
  std::function<void(lv_event_t*)> func;

  // Allow empty/null states
  FlexCallback() = default;
  FlexCallback(std::nullptr_t) {}

  // The lambda takes lv_event_t*. Store it directly.
  template <typename F, typename std::enable_if<takes_event<F>::value, int>::type = 0>
  FlexCallback(F f) : func(std::move(f)) {}

  // If the lambda takes no arguments, wrap it.
  template <typename F,
            typename std::enable_if<!takes_event<F>::value && takes_void<F>::value, int>::type = 0>
  FlexCallback(F f) : func([f](lv_event_t*) { f(); }) {}

  operator std::function<void(lv_event_t*)>() const { return func; }
  operator bool() const { return !!func; }
  void operator()(lv_event_t* e) const { func(e); }
};

/** Callback wrapper for LVGL events. */
class Callback {
 public:
  using func_t = FlexCallback;

  Callback(ObjBase* obj, func_t cb, lv_event_code_t filter = LV_EVENT_ALL);

  // Delete everything to enforce pointer stability
  Callback(const Callback& other) = delete;
  Callback& operator=(const Callback& other) = delete;
  Callback(Callback&& other) = delete;
  Callback& operator=(Callback&& other) = delete;

  ~Callback();

  void invoke(lv_event_t* e);

 private:
  ObjBase* obj_;
  func_t callback_;
  lv_event_dsc_t* event_descriptor_;
};

}  // namespace ui