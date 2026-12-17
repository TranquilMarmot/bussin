#include <pebble.h>

#include "arrivals_window.h"
#include "comm.h"
#include "stops_window.h"

static void prv_init(void) {
  comm_init((CommHandlers){
      .stops_changed = stops_window_reload,
      .arrivals_changed = arrivals_window_reload,
  });

  app_touch_navigation_enable(true);

  stops_window_push();
}

static void prv_deinit(void) {
  arrivals_window_deinit();
  stops_window_deinit();
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
