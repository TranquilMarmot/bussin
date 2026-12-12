#pragma once

#include <pebble.h>

#include "protocol.h"

typedef struct {
  char name[TEXT_LENGTH];

  // Subtitle in the stops list
  char detail[TEXT_LENGTH];

  // Stop number and direction for the header
  char info[TEXT_LENGTH];
} Stop;

typedef struct {
  // Predicted when known scheduled otherwise
  time_t time;
  time_t scheduled;

  // False when only the schedule is known
  bool predicted;
} Arrival;

// All upcoming arrivals of one route and destination at the selected stop
typedef struct {
  char route[ROUTE_LENGTH];

  // Trip headsign from OneBusAway
  char destination[TEXT_LENGTH];
  GColor badge;
  GColor badge_text;
  uint8_t arrival_count;
  Arrival arrivals[MAX_CHIPS];
} RouteGroup;

// The text that a list shows while it has no rows, for example "Locating..."
typedef struct {
  char title[TEXT_LENGTH];
  char subtitle[TEXT_LENGTH];
} Status;

// App state; comm.c writes it from phone messages, and the windows read it
extern Stop g_stops[MAX_STOPS];
extern int g_stop_count;
extern Status g_stops_status;

extern RouteGroup g_groups[MAX_GROUPS];
extern int g_group_count;
extern Status g_arrivals_status;

void status_set(Status *status, const char *title, const char *subtitle);
