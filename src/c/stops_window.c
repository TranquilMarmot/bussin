#include "stops_window.h"

#include "arrivals_window.h"
#include "comm.h"
#include "ui.h"

static Window *s_window;
static StatusBarLayer *s_status_bar;
static MenuLayer *s_menu;

static uint16_t prv_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  return g_stop_count > 0 ? g_stop_count : 1;
}

static int16_t prv_cell_height(MenuLayer *menu, MenuIndex *index,
                               void *context) {
  return ui_basic_cell_height(menu, index);
}

static int16_t prv_header_height(MenuLayer *menu, uint16_t section,
                                 void *context) {
  return UI_HEADER_HEIGHT;
}

static void prv_draw_header(GContext *ctx, const Layer *cell, uint16_t section,
                            void *context) {
  ui_draw_header(ctx, cell, "Nearby", NULL);
}

static void prv_draw_row(GContext *ctx, const Layer *cell, MenuIndex *index,
                         void *context) {
  if (g_stop_count == 0) {
    ui_draw_status_row(ctx, cell, &g_stops_status);
    return;
  }

  const Stop *stop = &g_stops[index->row];
  menu_cell_basic_draw(ctx, cell, stop->name, stop->detail, NULL);
}

static void prv_select(MenuLayer *menu, MenuIndex *index, void *context) {
  if (g_stop_count == 0) {
    comm_send_command(COMMAND_REFRESH_STOPS, -1);
    return;
  }

  arrivals_window_push(index->row);
}

static void prv_window_load(Window *window) {
  s_status_bar = ui_status_bar_create(window_get_root_layer(window));
  s_menu = ui_menu_create(window, (MenuLayerCallbacks){
                                      .get_num_rows = prv_num_rows,
                                      .get_cell_height = prv_cell_height,
                                      .get_header_height = prv_header_height,
                                      .draw_header = prv_draw_header,
                                      .draw_row = prv_draw_row,
                                      .draw_separator = ui_draw_separator,
                                      .select_click = prv_select,
                                  });
  menu_layer_set_highlight_colors(s_menu, COLOR_ROW_SELECTED, COLOR_TEXT);
}

static void prv_window_unload(Window *window) {
  menu_layer_destroy(s_menu);
  s_menu = NULL;
  status_bar_layer_destroy(s_status_bar);
}

void stops_window_push(void) {
  if (!s_window) {
    s_window = window_create();
    window_set_window_handlers(s_window, (WindowHandlers){
                                             .load = prv_window_load,
                                             .unload = prv_window_unload,
                                         });
  }
  window_stack_push(s_window, true);
}

void stops_window_reload(void) {
  if (s_menu) {
    menu_layer_reload_data(s_menu);
  }
}

void stops_window_deinit(void) {
  if (s_window) {
    window_destroy(s_window);
    s_window = NULL;
  }
}
