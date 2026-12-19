#pragma once
#include <pebble.h>

// Text is drawn from a blocky pixel font. The size of one font pixel (the
// "pitch") is measured in 1/16ths of a screen pixel.
#define PITCH_ONE 16

// Stands for a small battery picture, filled to the level last set.
#define BATTERY_CHAR '#'
void pixel_font_set_battery(int percent);

typedef struct {
  int max_width;  // in screen pixels
  int max_pitch;  // largest size to use, in 1/16 px
  int baseline;   // where the feet of the letters go, from the top of the bounds
  bool left;      // start at the left edge instead of centring
  int limit;      // draw only this many characters (0 = all) without moving them
  GColor color;
} TextStyle;

// Draws one line as large as fits. Moves up if a tail (g, y) would be cut off.
void pixel_font_draw(GContext *ctx, GRect bounds, const char *text, TextStyle style);
