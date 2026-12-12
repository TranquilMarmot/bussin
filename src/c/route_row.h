#pragma once

#include <pebble.h>

#include "model.h"

// One route in the arrivals list:
// - route badge
// - the destination
// - up to MAX_CHIPS arrival chips

// On gabbro (Round 2) only the focused row is full size.
// A full row is taller when its destination wraps onto a second line.
// row_width is the width of the menu.
int16_t route_row_height(const RouteGroup *g, int16_t row_width, bool focused);

void route_row_draw(GContext *ctx, const Layer *cell, const RouteGroup *g);

#if defined(PBL_ROUND)
// One line:
// - small badge
// - the destination
// - pill with the next arrival
void route_row_draw_compact(GContext *ctx, const Layer *cell,
                            const RouteGroup *g);
#endif
