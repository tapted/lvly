#include "ui/delayed_event.h"

#include "loop.h"

namespace ui {

static void delayed_event_timer_cb(lv_timer_t* timer) {
  DelayedEvent* self = static_cast<DelayedEvent*>(lv_timer_get_user_data(timer));
  self->invoke();
}

DelayedEvent::DelayedEvent() = default;
DelayedEvent::~DelayedEvent() {
  if (timer_) {
    lv_timer_del(timer_);
  }
}

void DelayedEvent::run_once(uint32_t delay_ms, std::function<void()> callback) {
  DelayedEvent* event = new DelayedEvent();
  event->set(delay_ms, [event, callback = std::move(callback)]() {
    callback();
    delete event;  // Clean up after running
  });
}

void DelayedEvent::set(uint32_t delay_ms, std::function<void()> callback) {
  callback_ = std::move(callback);
  if (timer_) {
    lv_timer_set_period(timer_, delay_ms);
    lv_timer_reset(timer_);
    lv_timer_resume(timer_);
  } else {
    timer_ = lv_timer_create(delayed_event_timer_cb, delay_ms, this);
  }
}

void DelayedEvent::restart() {
  if (timer_) {
    lv_timer_reset(timer_);
  }
}

void DelayedEvent::invoke() {
  // Invoking the callback might require updates to `this`, so clear first.
  auto callback = std::move(callback_);
  clear();
  if (callback) callback();
}

void DelayedEvent::clear() {
  callback_ = nullptr;
  if (timer_) {
    // Put the timer to sleep indefinitely instead of deleting it.
    lv_timer_pause(timer_);
  }
}

}  // namespace ui