#include "model.h"

Stop g_stops[MAX_STOPS];
int g_stop_count;
Status g_stops_status = {"Locating...", ""};

RouteGroup g_groups[MAX_GROUPS];
int g_group_count;
Status g_arrivals_status;

void status_set(Status *status, const char *title, const char *subtitle) {
  snprintf(status->title, sizeof(status->title), "%s", title);
  snprintf(status->subtitle, sizeof(status->subtitle), "%s",
           subtitle ? subtitle : "");
}
