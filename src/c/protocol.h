#pragma once

// Must match src/pkjs/protocol.ts

#define MAX_STOPS 10
#define MAX_GROUPS 12
#define MAX_CHIPS 3

// Size of the text buffers, in bytes, with the 0 at the end
#define TEXT_LENGTH 48
#define ROUTE_LENGTH 12

// watch -> phone (`Command`)
enum { COMMAND_REFRESH_STOPS = 1, COMMAND_GET_ARRIVALS = 2 };

// phone -> watch (`MessageType`)
enum {
  MESSAGE_STOP = 1,
  MESSAGE_GROUP = 2,
  MESSAGE_STOPS_STATUS = 3,
  MESSAGE_ARRIVALS_STATUS = 4
};
