#include "arrivals_window.h"

#include "comm.h"
#include "route_row.h"
#include "ui.h"

// Fetch new arrivals this often while the window is open. The minute counts
// update every minute from the stored arrival times.
#define REFRESH_MINUTES 2

// Stop the automatic refresh after this many minutes with no button push.
// Each refresh keeps Bluetooth in a higher-power state for a short time. The
// next push starts the refresh again.
#define IDLE_MINUTES 10

static Window *s_window;
static StatusBarLayer *s_status_bar;
static MenuLayer *s_menu;

static int s_stop_index;
static int s_minutes_since_refresh;
static int s_minutes_idle;

static void prv_request_arrivals(void) {
  s_minutes_since_refresh = 0;
  comm_send_command(COMMAND_GET_ARRIVALS, s_stop_index);
}

static uint16_t prv_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  return g_group_count > 0 ? g_group_count : 1;
}

static int16_t prv_cell_height(MenuLayer *menu, MenuIndex *index,
                               void *context) {
  if (g_group_count == 0) {
    return ui_basic_cell_height(menu, index);
  }

  const int16_t row_width = layer_get_bounds(menu_layer_get_layer(menu)).size.w;
  return route_row_height(&g_groups[index->row], row_width,
                          menu_layer_is_index_selected(menu, index));
}

static void prv_draw_header(GContext *ctx, const Layer *cell, uint16_t section,
                            void *context) {
  const Stop *stop = &g_stops[s_stop_index];
  ui_draw_header(ctx, cell, stop->name, stop->info);
}

static int16_t prv_header_height(MenuLayer *menu, uint16_t section,
                                 void *context) {
  return UI_HEADER_TALL_HEIGHT;
}

static void prv_draw_row(GContext *ctx, const Layer *cell, MenuIndex *index,
                         void *context) {
  if (g_group_count == 0) {
    ui_draw_status_row(ctx, cell, &g_arrivals_status);
    return;
  }

  const RouteGroup *g = &g_groups[index->row];
#if defined(PBL_ROUND)
  // Focused row sits in the middle of the screen
  if (!menu_layer_is_index_selected(s_menu, index)) {
    route_row_draw_compact(ctx, cell, g);
    return;
  }
#else
  if (menu_cell_layer_is_highlighted(cell)) {
    GRect bounds = layer_get_bounds(cell);
    graphics_context_set_stroke_color(ctx, COLOR_FOCUS_RING);
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_round_rect(
        ctx, GRect(1, 1, bounds.size.w - 2, bounds.size.h - 2), 5);
  }
#endif
  route_row_draw(ctx, cell, g);
}

// Up and Down count as button pushes for IDLE_MINUTES
static void prv_selection_changed(MenuLayer *menu, MenuIndex new_index,
                                  MenuIndex old_index, void *context) {
  s_minutes_idle = 0;
}

static void prv_select(MenuLayer *menu, MenuIndex *index, void *context) {
  s_minutes_idle = 0;
  if (g_group_count == 0) {
    status_set(&g_arrivals_status, "Loading...", NULL);
    menu_layer_reload_data(menu);
  }
  prv_request_arrivals();
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  arrivals_window_reload();
  // The SDK calls this handler one time when the window subscribes
  // with no changed units. That call is not a new minute.
  if (!(units_changed & MINUTE_UNIT)) {
    return;
  }

  ++s_minutes_since_refresh;
  if (++s_minutes_idle <= IDLE_MINUTES &&
      s_minutes_since_refresh >= REFRESH_MINUTES) {
    prv_request_arrivals();
  }
}

static void prv_window_load(Window *window) {
  s_status_bar = ui_status_bar_create(window_get_root_layer(window));
  s_menu =
      ui_menu_create(window, (MenuLayerCallbacks){
                                 .get_num_rows = prv_num_rows,
                                 .get_cell_height = prv_cell_height,
                                 .get_header_height = prv_header_height,
                                 .draw_header = prv_draw_header,
                                 .draw_row = prv_draw_row,
                                 .draw_separator = ui_draw_separator,
                                 .select_click = prv_select,
                                 .selection_changed = prv_selection_changed,
                             });
  // The rows draw their own selection mark, keep the highlight dark
  menu_layer_set_highlight_colors(s_menu, COLOR_BG, COLOR_TEXT);
}

static void prv_window_appear(Window *window) {
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick_handler);
}

static void prv_window_disappear(Window *window) {
  tick_timer_service_unsubscribe();
}

static void prv_window_unload(Window *window) {
  menu_layer_destroy(s_menu);
  s_menu = NULL;
  status_bar_layer_destroy(s_status_bar);
  comm_set_open_stop(-1);
}

void arrivals_window_push(int stop_index) {
  if (!s_window) {
    s_window = window_create();
    window_set_window_handlers(s_window, (WindowHandlers){
                                             .load = prv_window_load,
                                             .appear = prv_window_appear,
                                             .disappear = prv_window_disappear,
                                             .unload = prv_window_unload,
                                         });
  }
  s_stop_index = stop_index;
  s_minutes_idle = 0;
  comm_set_open_stop(stop_index);
  g_group_count = 0;
  status_set(&g_arrivals_status, "Loading...", NULL);
  window_stack_push(s_window, true);
  prv_request_arrivals();
}

void arrivals_window_reload(void) {
  if (s_menu) {
    menu_layer_reload_data(s_menu);
  }
}

void arrivals_window_deinit(void) {
  if (s_window) {
    window_destroy(s_window);
    s_window = NULL;
  }
}
