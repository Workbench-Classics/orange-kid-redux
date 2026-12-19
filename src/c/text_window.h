#pragma once
#include <pebble.h>

// The thin stepped border of EarthBound's text boxes.
#define WINDOW_UNIT (PBL_DISPLAY_WIDTH >= 200 ? 2 : 1)
#define WINDOW_BORDER (3 * WINDOW_UNIT)
void text_window_draw(GContext *ctx, GRect rect);

// Fills a rectangle measured in units from the corner of `rect`.
void fill_units(GContext *ctx, GRect rect, int x, int y, int w, int h, int unit);
