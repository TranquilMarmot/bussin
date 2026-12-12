#include "ui.h"

void ui_draw_text(GContext *ctx, const char *text, const char *font_key,
                  GRect box, GTextAlignment align) {
  graphics_draw_text(ctx, text, fonts_get_system_font(font_key), box,
                     GTextOverflowModeTrailingEllipsis, align, NULL);
}

GSize ui_text_size(const char *text, const char *font_key) {
  return graphics_text_layout_get_content_size(
      text, fonts_get_system_font(font_key), GRect(0, 0, PBL_DISPLAY_WIDTH, 40),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);
}

StatusBarLayer *ui_status_bar_create(Layer *root) {
  StatusBarLayer *bar = status_bar_layer_create();

  status_bar_layer_set_colors(bar, COLOR_BG, COLOR_MUTED);
  layer_add_child(root, status_bar_layer_get_layer(bar));

  return bar;
}

MenuLayer *ui_menu_create(Window *window, MenuLayerCallbacks callbacks) {
  window_set_background_color(window, COLOR_BG);
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  GRect frame = GRect(0, STATUS_BAR_LAYER_HEIGHT, bounds.size.w,
                      bounds.size.h - STATUS_BAR_LAYER_HEIGHT);

  MenuLayer *menu = menu_layer_create(frame);
  menu_layer_set_callbacks(menu, NULL, callbacks);
  menu_layer_set_normal_colors(menu, COLOR_BG, COLOR_TEXT);
  menu_layer_set_click_config_onto_window(menu, window);
  layer_add_child(root, menu_layer_get_layer(menu));

  return menu;
}

void ui_draw_header(GContext *ctx, const Layer *layer, const char *title,
                    const char *subtitle) {
  GRect bounds = layer_get_bounds(layer);
  const int16_t inset = PBL_IF_ROUND_ELSE(bounds.size.w / 6, 4);
  const int16_t text_width = bounds.size.w - 2 * inset;

  graphics_context_set_fill_color(ctx, COLOR_BRAND);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  graphics_context_set_text_color(ctx, COLOR_TEXT);
  ui_draw_text(ctx, title, FONT_KEY_GOTHIC_24_BOLD,
               GRect(inset, -2, text_width, 28), GTextAlignmentCenter);

  if (subtitle && subtitle[0]) {
    ui_draw_text(ctx, subtitle, FONT_KEY_GOTHIC_14_BOLD,
                 GRect(inset, 24, text_width, 18), GTextAlignmentCenter);
  }
}

void ui_draw_separator(GContext *ctx, const Layer *cell, MenuIndex *index,
                       void *context) {
#if !defined(PBL_ROUND)
  // No line between the header and the first row
  if (index->row == 0) {
    return;
  }

  GRect bounds = layer_get_bounds(cell);
  graphics_context_set_stroke_color(ctx, COLOR_SEPARATOR);
  graphics_draw_line(ctx, GPoint(4, 0), GPoint(bounds.size.w - 4, 0));
#endif
}

int16_t ui_basic_cell_height(MenuLayer *menu, MenuIndex *index) {
#if defined(PBL_ROUND)
  return menu_layer_is_index_selected(menu, index)
             ? MENU_CELL_ROUND_FOCUSED_TALL_CELL_HEIGHT
             : MENU_CELL_ROUND_UNFOCUSED_SHORT_CELL_HEIGHT;
#else
  return 44;
#endif
}

void ui_draw_status_row(GContext *ctx, const Layer *cell,
                        const Status *status) {
  graphics_context_set_text_color(ctx, COLOR_TEXT);
  menu_cell_basic_draw(ctx, cell, status->title,
                       status->subtitle[0] ? status->subtitle : NULL, NULL);
}

#if defined(PBL_ROUND)
static int32_t prv_isqrt(int32_t n) {
  int32_t x = 0;

  while ((x + 1) * (x + 1) <= n) {
    x++;
  }

  return x;
}

// The rows move as the menu scrolls,
// so this uses the position of the row on the screen.
int16_t ui_round_inset(const Layer *cell, int16_t text_half_height) {
  GRect bounds = layer_get_bounds(cell);
  GPoint origin = layer_convert_point_to_screen(cell, GPointZero);
  const int32_t radius = PBL_DISPLAY_WIDTH / 2;

  int32_t dy = origin.y + bounds.size.h / 2 - PBL_DISPLAY_HEIGHT / 2;
  dy = (dy < 0 ? -dy : dy) + text_half_height;

  const int32_t half_chord =
      dy < radius ? prv_isqrt(radius * radius - dy * dy) : 0;
  const int32_t inset = radius - half_chord + 6;

  return inset < 20 ? 20 : inset;
}
#endif
