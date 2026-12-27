// Verifies that every lvly header compiles cleanly when all optional LV_USE_* widgets are disabled.
#include "lvly/arc.h"
#include "lvly/bar.h"
#include "lvly/button.h"
#include "lvly/canvas.h"
#include "lvly/chart.h"
#include "lvly/checkbox.h"
#include "lvly/composite/arc_button.h"
#include "lvly/composite/bevel_arc_button.h"
#include "lvly/composite/confirm_modal.h"
#include "lvly/composite/label_switch.h"
#include "lvly/composite/led_ring.h"
#include "lvly/composite/neon_arc_button.h"
#include "lvly/composite/page_menu.h"
#include "lvly/composite/slider_button.h"
#include "lvly/composite/spinbox.h"
#include "lvly/container.h"
#include "lvly/delayed_event.h"
#include "lvly/dropdown.h"
#include "lvly/fmt.h"
#include "lvly/image.h"
#include "lvly/label.h"
#include "lvly/led.h"
#include "lvly/line.h"
#include "lvly/obj.h"
#include "lvly/object.h"
#include "lvly/qrcode.h"
#include "lvly/roller.h"
#include "lvly/screen.h"
#include "lvly/slider.h"
#include "lvly/spinner.h"
#include "lvly/switch.h"
#include "lvly/table.h"

int main() {
  lv_init();
  lv_display_t* disp = lv_display_create(120, 120);
  lv_display_set_flush_cb(disp, [](lv_display_t* d, const lv_area_t*, uint8_t*) {
    lv_display_flush_ready(d);
  });
  auto screen = lvly::Screen::active();
  auto box = lvly::Container::row(screen, {.gap = 4});
  auto obj = lvly::Object::create(box).size(20, 20);
  auto ring = lvly::LedRing::create(screen, 80);
  lvly::DelayedEvent ev;
  ev.clear();
  (void)lvly::fmt::to_string(42);
  (void)obj;
  (void)ring;
  return 0;
}
