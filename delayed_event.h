#pragma once

#include <functional>

#include "lvgl_wrapper.h"

namespace ui {

class DelayedEvent {
 public:
  DelayedEvent() = default;
  ~DelayedEvent();

  static void run_once(uint32_t delay_ms, std::function<void()> callback);

  void set(uint32_t delay_ms, std::function<void()> callback);
  bool is_set() const { return callback_ != nullptr; }
  void restart();
  void clear();

  void invoke();

 private:
  lv_timer_t* timer_ = nullptr;
  std::function<void()> callback_;

  DelayedEvent(const DelayedEvent&) = delete;
  DelayedEvent& operator=(const DelayedEvent&) = delete;
};

}