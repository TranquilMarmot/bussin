#include "route_row.h"

#include "ui.h"

typedef struct {
  int16_t row_height;
  int16_t inset;
  int16_t badge_width;
  int16_t badge_height;
  int16_t chips_y;
  int16_t chip_height;
  int16_t gap;
} RowLayout;

#if defined(PBL_ROUND)
static const RowLayout ROW = {.row_height = 86,
                              .inset = 16,
                              .badge_width = 46,
                              .badge_height = 38,
                              .chips_y = 28,
                              .chip_height = 52,
                              .gap = 4};
#define COMPACT_ROW_HEIGHT 34
#else
static const RowLayout ROW = {.row_height = 82,
                              .inset = 4,
                              .badge_width = 42,
                              .badge_height = 36,
                              .chips_y = 26,
                              .chip_height = 52,
                              .gap = 3};
#endif

// Thin stripe on the right side of each route badge.
// Color comes from the route name.
static const uint8_t STRIPE_COLORS[] = {
    GColorTiffanyBlueARGB8,   GColorBrassARGB8,      GColorFashionMagentaARGB8,
    GColorVividCeruleanARGB8, GColorOrangeARGB8,     GColorVividVioletARGB8,
    GColorJaegerGreenARGB8,   GColorWindsorTanARGB8,
};

// The destination line starts after the arrow and uses the full row width
#define DESTINATION_FONT FONT_KEY_GOTHIC_18_BOLD
#define DESTINATION_LINE_HEIGHT 18

static int16_t prv_destination_x(void) { return ROW.inset + 14; }

static int16_t prv_destination_width(int16_t row_width) {
  return row_width - ROW.inset - prv_destination_x();
}

// The extra height for a destination that wraps onto a second line, or 0
static int16_t prv_extra_height(const RouteGroup *g, int16_t row_width) {
  const GSize size = graphics_text_layout_get_content_size(
      g->destination, fonts_get_system_font(DESTINATION_FONT),
      GRect(0, 0, prv_destination_width(row_width),
            3 * DESTINATION_LINE_HEIGHT),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);
  return size.h > DESTINATION_LINE_HEIGHT + 6 ? DESTINATION_LINE_HEIGHT : 0;
}

int16_t route_row_height(const RouteGroup *g, int16_t row_width, bool focused) {
#if defined(PBL_ROUND)
  if (!focused) {
    return COMPACT_ROW_HEIGHT;
  }
#endif
  return ROW.row_height + prv_extra_height(g, row_width);
}

static GColor prv_stripe_color(const char *route) {
  uint32_t hash = 5381;
  for (const char *c = route; *c; c++) {
    hash = hash * 33 + (uint8_t)*c;
  }

  const size_t count = sizeof(STRIPE_COLORS) / sizeof(STRIPE_COLORS[0]);
  return (GColor){.argb = STRIPE_COLORS[hash % count]};
}

// An arrival within one minute of the schedule is on time.
// The chip color and the crossed-out scheduled time both use this rule.
static bool prv_off_schedule(const Arrival *a) {
  // The seconds that the bus is late (> 0) or early (< 0)
  const int32_t deviation = (int32_t)(a->time - a->scheduled);
  return a->predicted && (deviation >= 60 || deviation <= -60);
}

static GColor prv_arrival_color(const Arrival *a) {
  if (!a->predicted) {
    return COLOR_SCHEDULED;
  }

  if (!prv_off_schedule(a)) {
    return COLOR_ON_TIME;
  }

  return a->time > a->scheduled ? COLOR_LATE : COLOR_EARLY;
}

// "11:46" in 12-hour or "23:46" in 24-hour style. The chips have no room for
// AM/PM.
static void prv_format_clock(time_t when, char *buf, size_t size) {
  struct tm *tm = localtime(&when);
  strftime(buf, size, clock_is_24h_style() ? "%H:%M" : "%I:%M", tm);

  if (!clock_is_24h_style() && buf[0] == '0') {
    memmove(buf, buf + 1, strlen(buf));
  }
}

// "9" + "min", or "1h" + "5m" for an hour or more
static void prv_format_minutes(int minutes, char *big, size_t big_size,
                               char *small, size_t small_size) {
  if (minutes >= 60 || minutes <= -60) {
    const int rest = (minutes < 0 ? -minutes : minutes) % 60;
    snprintf(big, big_size, "%dh", minutes / 60);

    if (rest) {
      snprintf(small, small_size, "%dm", rest);
    } else {
      small[0] = '\0';
    }
  } else {
    snprintf(big, big_size, "%d", minutes);
    snprintf(small, small_size, "min");
  }
}

// Draws one arrival: the minutes in a large font, the scheduled time crossed
// out when the bus is off schedule, and the expected time.
static void prv_draw_chip(GContext *ctx, GRect r, const Arrival *a,
                          time_t now) {
  graphics_context_set_fill_color(ctx, prv_arrival_color(a));
  graphics_fill_rect(ctx, r, 4, GCornersAll);
  graphics_context_set_text_color(ctx, COLOR_TEXT);

  char big[12];
  char small[6];

  prv_format_minutes((int)((a->time - now) / 60), big, sizeof(big), small,
                     sizeof(small));

  const char *big_font = FONT_KEY_GOTHIC_28_BOLD;
  const char *small_font = FONT_KEY_GOTHIC_14_BOLD;
  const GSize big_size = ui_text_size(big, big_font);

  GSize small_size = small[0] ? ui_text_size(small, small_font) : GSizeZero;
  if (big_size.w + small_size.w + 1 > r.size.w - 4) {
    small[0] = '\0';
    small_size = GSizeZero;
  }

  const int16_t total_width = big_size.w + (small[0] ? small_size.w + 1 : 0);
  const int16_t x = r.origin.x + (r.size.w - total_width) / 2;
  ui_draw_text(ctx, big, big_font, GRect(x, r.origin.y - 7, big_size.w + 2, 32),
               GTextAlignmentLeft);

  if (small[0]) {
    ui_draw_text(
        ctx, small, small_font,
        GRect(x + big_size.w + 1, r.origin.y + 7, small_size.w + 2, 18),
        GTextAlignmentLeft);
  }

  char clock[8];
  prv_format_clock(a->time, clock, sizeof(clock));
  int16_t clock_y = r.origin.y + 26;
  if (prv_off_schedule(a)) {
    char scheduled[8];
    prv_format_clock(a->scheduled, scheduled, sizeof(scheduled));

    const int16_t y = r.origin.y + 19;

    ui_draw_text(ctx, scheduled, FONT_KEY_GOTHIC_14,
                 GRect(r.origin.x, y, r.size.w, 16), GTextAlignmentCenter);

    const int16_t w = ui_text_size(scheduled, FONT_KEY_GOTHIC_14).w;
    const int16_t strike_x = r.origin.x + (r.size.w - w) / 2;

    graphics_context_set_stroke_color(ctx, COLOR_TEXT);
    graphics_draw_line(ctx, GPoint(strike_x, y + 10),
                       GPoint(strike_x + w - 1, y + 10));

    clock_y = r.origin.y + 32;
  }

  ui_draw_text(ctx, clock, FONT_KEY_GOTHIC_14,
               GRect(r.origin.x, clock_y, r.size.w, 16), GTextAlignmentCenter);
}

static void prv_fill_badge(GContext *ctx, GRect r, uint16_t radius,
                           int16_t stripe_width, const RouteGroup *g) {
  graphics_context_set_fill_color(ctx, g->badge);
  graphics_fill_rect(ctx, r, radius, GCornersAll);
  graphics_context_set_fill_color(ctx, prv_stripe_color(g->route));
  graphics_fill_rect(ctx,
                     GRect(r.origin.x + r.size.w - stripe_width, r.origin.y,
                           stripe_width, r.size.h),
                     radius, GCornersRight);
}

static void prv_draw_badge(GContext *ctx, GRect r, const RouteGroup *g) {
  const int16_t stripe_width = 5;
  prv_fill_badge(ctx, r, 4, stripe_width, g);

  // Two digits fit in the large font.
  // Three digits fit in a smaller font.
  // Longer names such as "H Line" wrap onto two lines.
  const size_t len = strlen(g->route);
  const char *font = len <= 2   ? FONT_KEY_GOTHIC_28_BOLD
                     : len == 3 ? FONT_KEY_GOTHIC_24_BOLD
                                : FONT_KEY_GOTHIC_14_BOLD;
  const int16_t text_y = len <= 2 ? -6 : (len == 3 ? -3 : 1);

  graphics_context_set_text_color(ctx, g->badge_text);
  graphics_draw_text(ctx, g->route, fonts_get_system_font(font),
                     GRect(r.origin.x + 1, r.origin.y + text_y,
                           r.size.w - stripe_width - 2, r.size.h + 6),
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

static void prv_draw_arrow(GContext *ctx, GPoint p) {
  graphics_context_set_stroke_color(ctx, COLOR_MUTED);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, p, GPoint(p.x + 8, p.y));
  graphics_draw_line(ctx, GPoint(p.x + 5, p.y - 3), GPoint(p.x + 8, p.y));
  graphics_draw_line(ctx, GPoint(p.x + 5, p.y + 3), GPoint(p.x + 8, p.y));
}

void route_row_draw(GContext *ctx, const Layer *cell, const RouteGroup *g) {
  const GRect b = layer_get_bounds(cell);
  const time_t now = time(NULL);

  const int16_t extra = prv_extra_height(g, b.size.w);
  prv_draw_arrow(ctx, GPoint(ROW.inset + 2, 13));
  graphics_context_set_text_color(ctx, COLOR_TEXT);
  ui_draw_text(ctx, g->destination, DESTINATION_FONT,
               GRect(prv_destination_x(), 1, prv_destination_width(b.size.w),
                     22 + extra),
               GTextAlignmentLeft);

  const int16_t chips_y = ROW.chips_y + extra;
  const int16_t badge_y = chips_y + (ROW.chip_height - ROW.badge_height) / 2;
  prv_draw_badge(
      ctx, GRect(ROW.inset, badge_y, ROW.badge_width, ROW.badge_height), g);

  const int16_t right_x = ROW.inset + ROW.badge_width + 6;
  const int16_t right_width = b.size.w - ROW.inset - right_x;
  const int16_t chip_width =
      (right_width - (MAX_CHIPS - 1) * ROW.gap) / MAX_CHIPS;

  for (int i = 0; i < g->arrival_count; i++) {
    prv_draw_chip(ctx,
                  GRect(right_x + i * (chip_width + ROW.gap), chips_y,
                        chip_width, ROW.chip_height),
                  &g->arrivals[i], now);
  }
}

#if defined(PBL_ROUND)
void route_row_draw_compact(GContext *ctx, const Layer *cell,
                            const RouteGroup *g) {
  const GRect b = layer_get_bounds(cell);
  const int16_t mid = b.size.h / 2;

  // A row with its middle above or below the menu is almost all hidden.
  // Its inset is for a point near the top or bottom of the circle,
  // so only a thin slice of the badge would show, for example under the clock.
  const int16_t screen_mid =
      layer_convert_point_to_screen(cell, GPointZero).y + mid;

  if (screen_mid < STATUS_BAR_LAYER_HEIGHT || screen_mid > PBL_DISPLAY_HEIGHT) {
    return;
  }

  const int16_t inset = ui_round_inset(cell, 11);

  const GSize route_size = ui_text_size(g->route, FONT_KEY_GOTHIC_18_BOLD);
  const GRect badge = GRect(inset, mid - 11, route_size.w + 10, 22);
  prv_fill_badge(ctx, badge, 3, 3, g);
  graphics_context_set_text_color(ctx, g->badge_text);
  ui_draw_text(ctx, g->route, FONT_KEY_GOTHIC_18_BOLD,
               GRect(badge.origin.x + 3, mid - 15, route_size.w + 2, 22),
               GTextAlignmentLeft);

  int16_t pill_x = b.size.w - inset;
  if (g->arrival_count > 0) {
    const Arrival *a = &g->arrivals[0];
    char big[12];
    char small[6];
    char text[20];

    prv_format_minutes((int)((a->time - time(NULL)) / 60), big, sizeof(big),
                       small, sizeof(small));
    snprintf(text, sizeof(text), "%s %s", big, small);
    const GSize size = ui_text_size(text, FONT_KEY_GOTHIC_18_BOLD);
    pill_x = b.size.w - inset - size.w - 8;

    // Near the edge of the circle the row is too narrow for the pill
    if (pill_x < badge.origin.x + badge.size.w + 4) {
      return;
    }

    graphics_context_set_fill_color(ctx, prv_arrival_color(a));
    graphics_fill_rect(ctx, GRect(pill_x, mid - 11, size.w + 8, 22), 4,
                       GCornersAll);
    graphics_context_set_text_color(ctx, COLOR_TEXT);
    ui_draw_text(ctx, text, FONT_KEY_GOTHIC_18_BOLD,
                 GRect(pill_x + 4, mid - 15, size.w + 2, 22),
                 GTextAlignmentLeft);
  }

  const int16_t destination_x = badge.origin.x + badge.size.w + 5;
  const int16_t destination_width = pill_x - 5 - destination_x;

  if (destination_width >= 24) {
    graphics_context_set_text_color(ctx, COLOR_MUTED);
    ui_draw_text(ctx, g->destination, FONT_KEY_GOTHIC_14,
                 GRect(destination_x, mid - 10, destination_width, 18),
                 GTextAlignmentLeft);
  }
}
#endif
