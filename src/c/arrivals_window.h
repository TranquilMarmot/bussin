#pragma once

// The arrivals for one stop, one row per route and destination

// Opens the window for g_stops[stop_index] and requests its arrivals
void arrivals_window_push(int stop_index);

void arrivals_window_reload(void);

void arrivals_window_deinit(void);
