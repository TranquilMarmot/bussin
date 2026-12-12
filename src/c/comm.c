#include "comm.h"

#include "model.h"
#include "theme.h"

static CommHandlers s_handlers;
static int s_open_stop = -1;

// The phone sends one message for each row.
//
// The rows of a new list wait here until all of them arrive.
// The list replaces the old list in one step,
// so the screen never shows a mix of old and new rows.
static Stop s_new_stops[MAX_STOPS];
static uint32_t s_new_stops_mask;
static RouteGroup s_new_groups[MAX_GROUPS];
static uint32_t s_new_groups_mask;
static int s_new_groups_stop = -1;

static bool prv_complete(uint32_t mask, int count) {
  const uint32_t all = (1u << count) - 1;
  return (mask & all) == all;
}

void comm_set_open_stop(int stop_index) { s_open_stop = stop_index; }

void comm_send_command(int32_t command, int32_t stop_index) {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Outbox busy, command %d skipped",
            (int)command);
    return;
  }

  dict_write_int32(iter, MESSAGE_KEY_Command, command);
  if (stop_index >= 0) {
    dict_write_int32(iter, MESSAGE_KEY_StopIndex, stop_index);
  }

  app_message_outbox_send();
}

static int32_t prv_read_int(DictionaryIterator *iter, uint32_t key,
                            int32_t fallback) {
  Tuple *t = dict_find(iter, key);

  if (!t) {
    return fallback;
  }

  const bool is_signed = t->type == TUPLE_INT;

  switch (t->length) {
  case 1:
    return is_signed ? t->value->int8 : t->value->uint8;
  case 2:
    return is_signed ? t->value->int16 : t->value->uint16;
  default:
    return t->value->int32;
  }
}

static void prv_read_string(DictionaryIterator *iter, uint32_t key, char *buf,
                            size_t size) {
  Tuple *t = dict_find(iter, key);
  snprintf(buf, size, "%s",
           (t && t->type == TUPLE_CSTRING) ? t->value->cstring : "");
}

static void prv_read_status(DictionaryIterator *iter, Status *status) {
  prv_read_string(iter, MESSAGE_KEY_Title, status->title,
                  sizeof(status->title));
  prv_read_string(iter, MESSAGE_KEY_Subtitle, status->subtitle,
                  sizeof(status->subtitle));
}

static void prv_read_group(DictionaryIterator *iter, RouteGroup *g) {
  prv_read_string(iter, MESSAGE_KEY_Route, g->route, sizeof(g->route));
  prv_read_string(iter, MESSAGE_KEY_Title, g->destination,
                  sizeof(g->destination));

  const int32_t color = prv_read_int(iter, MESSAGE_KEY_RouteColor, -1);
  const int32_t text_color = prv_read_int(iter, MESSAGE_KEY_RouteTextColor, -1);
  g->badge = color >= 0 ? GColorFromHEX(color) : COLOR_BADGE;
  g->badge_text =
      text_color >= 0 ? GColorFromHEX(text_color) : COLOR_BADGE_TEXT;

  const int32_t count = prv_read_int(iter, MESSAGE_KEY_ArrivalCount, 0);
  g->arrival_count = count < 0 ? 0 : (count > MAX_CHIPS ? MAX_CHIPS : count);
  for (int i = 0; i < g->arrival_count; i++) {
    Arrival *a = &g->arrivals[i];
    a->time = prv_read_int(iter, MESSAGE_KEY_Time + i, 0);
    a->scheduled = prv_read_int(iter, MESSAGE_KEY_Scheduled + i, a->time);
    a->predicted = prv_read_int(iter, MESSAGE_KEY_Predicted + i, 0) != 0;
  }
}

static void prv_inbox_received_handler(DictionaryIterator *iter,
                                       void *context) {
  const int32_t type = prv_read_int(iter, MESSAGE_KEY_MessageType, 0);
  const int32_t index = prv_read_int(iter, MESSAGE_KEY_Index, -1);
  const int32_t count = prv_read_int(iter, MESSAGE_KEY_Count, 0);
  const int32_t stop_index = prv_read_int(iter, MESSAGE_KEY_StopIndex, -1);

  switch (type) {
  case MESSAGE_STOP: {
    if (index < 0 || index >= MAX_STOPS || count <= index) {
      return;
    }

    if (index == 0) {
      s_new_stops_mask = 0;
    }

    Stop *stop = &s_new_stops[index];
    prv_read_string(iter, MESSAGE_KEY_Title, stop->name, sizeof(stop->name));
    prv_read_string(iter, MESSAGE_KEY_Subtitle, stop->detail,
                    sizeof(stop->detail));
    prv_read_string(iter, MESSAGE_KEY_Info, stop->info, sizeof(stop->info));
    s_new_stops_mask |= 1u << index;

    const int n = count < MAX_STOPS ? count : MAX_STOPS;
    if (index == n - 1 && prv_complete(s_new_stops_mask, n)) {
      memcpy(g_stops, s_new_stops, n * sizeof(Stop));
      g_stop_count = n;
      s_new_stops_mask = 0;
      s_handlers.stops_changed();
    }

    break;
  }

  case MESSAGE_STOPS_STATUS:
    s_new_stops_mask = 0;
    g_stop_count = 0;
    prv_read_status(iter, &g_stops_status);
    s_handlers.stops_changed();
    break;

  case MESSAGE_GROUP: {
    // Ignore late messages for a stop that is no longer open
    if (stop_index != s_open_stop || index < 0 || index >= MAX_GROUPS ||
        count <= index) {
      return;
    }

    if (index == 0 || stop_index != s_new_groups_stop) {
      s_new_groups_mask = 0;
      s_new_groups_stop = stop_index;
    }
    prv_read_group(iter, &s_new_groups[index]);
    s_new_groups_mask |= 1u << index;

    const int n = count < MAX_GROUPS ? count : MAX_GROUPS;
    if (index == n - 1 && prv_complete(s_new_groups_mask, n)) {
      memcpy(g_groups, s_new_groups, n * sizeof(RouteGroup));
      g_group_count = n;
      s_new_groups_mask = 0;
      s_handlers.arrivals_changed();
    }

    break;
  }

  case MESSAGE_ARRIVALS_STATUS:
    if (stop_index != s_open_stop) {
      return;
    }

    s_new_groups_mask = 0;
    g_group_count = 0;
    prv_read_status(iter, &g_arrivals_status);
    s_handlers.arrivals_changed();

    break;
  }
}

static void prv_inbox_dropped_handler(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Inbox dropped: %d", (int)reason);
}

static void prv_outbox_failed_handler(DictionaryIterator *iter,
                                      AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox failed: %d", (int)reason);
}

void comm_init(CommHandlers handlers) {
  s_handlers = handlers;
  app_message_register_inbox_received(prv_inbox_received_handler);
  app_message_register_inbox_dropped(prv_inbox_dropped_handler);
  app_message_register_outbox_failed(prv_outbox_failed_handler);
  app_message_open(512, 64);
}
