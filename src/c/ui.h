#pragma once

#include <pebble.h>

#include "model.h"
#include "theme.h"

// Drawing helpers and menu parts that both windows use

void ui_draw_text(GContext *ctx, const char *text, const char *font_key,
                  GRect box, GTextAlignment align);
GSize ui_text_size(const char *text, const char *font_key);

StatusBarLayer *ui_status_bar_create(Layer *root);

// A dark MenuLayer under the status bar
MenuLayer *ui_menu_create(Window *window, MenuLayerCallbacks callbacks);

// The heights of the green band at the top of each list:
// with a title only, and with a title and a subtitle.
#define UI_HEADER_HEIGHT 30
#define UI_HEADER_TALL_HEIGHT 46

// subtitle can be NULL
void ui_draw_header(GContext *ctx, const Layer *layer, const char *title,
                    const char *subtitle);

// A thin line between rows on emery (Time 2).
// Gabbro (Round 2) draws no line.
void ui_draw_separator(GContext *ctx, const Layer *cell, MenuIndex *index,
                       void *context);

int16_t ui_basic_cell_height(MenuLayer *menu, MenuIndex *index);

// A plain row with a status message for a list that has no rows yet
void ui_draw_status_row(GContext *ctx, const Layer *cell, const Status *status);

#if defined(PBL_ROUND)
// The horizontal inset that keeps a line of text inside the round display
int16_t ui_round_inset(const Layer *cell, int16_t text_half_height);
#endif
