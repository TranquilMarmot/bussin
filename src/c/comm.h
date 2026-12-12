#pragma once

#include <pebble.h>

// AppMessage traffic with the phone.
// Incoming messages update the state in model.h,
// then comm calls the matching handler so a window can redraw.
typedef struct {
  void (*stops_changed)(void);
  void (*arrivals_changed)(void);
} CommHandlers;

void comm_init(CommHandlers handlers);

// Sets the stop that the arrivals window shows,
// or -1 when that window is closed.
// comm ignores the arrivals messages for all other stops.
void comm_set_open_stop(int stop_index);

// stop_index is -1 for commands that do not need it
void comm_send_command(int32_t command, int32_t stop_index);
