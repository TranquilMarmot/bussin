#pragma once

#include <pebble.h>

// The app targets emery (Time 2, 200x228) and gabbro (Round 2, 260x260) only.
// Both have color screens, so there is no black-and-white path.

#define COLOR_BG GColorBlack
#define COLOR_TEXT GColorWhite
#define COLOR_MUTED GColorLightGray
#define COLOR_SEPARATOR GColorDarkGray
#define COLOR_BRAND GColorMayGreen
#define COLOR_ROW_SELECTED GColorDarkGray
#define COLOR_FOCUS_RING GColorLightGray
#define COLOR_BADGE GColorChromeYellow
#define COLOR_BADGE_TEXT GColorBlack

// Arrival chips: green on time, blue late, red early, gray when only the
// schedule is known.
#define COLOR_ON_TIME GColorIslamicGreen
#define COLOR_LATE GColorBlueMoon
#define COLOR_EARLY GColorRed
#define COLOR_SCHEDULED GColorDarkGray
