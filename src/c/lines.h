#pragma once
#include <pebble.h>
#include "fuzzy_time.h"

// Where a line of words goes, in the original watchface's 144x168 layout.
#define DESIGN_H 168

typedef struct {
  int16_t y, height;
  int16_t baseline;   // from y
  int16_t max_pitch;  // size of a font pixel, in 1/16 px
} LineDesign;

// The place of one line, which depends on which other lines are in use.
// NULL if the line is empty.
const LineDesign *line_design(const Words *words, int index);

// Scales the layout to an area of the screen.
int line_scale(int design_units, GRect area);
int line_pitch(const LineDesign *design, GRect area);

// How wide centred text may be between two heights on the screen. This only
// varies on round watches.
int room_between(int y0, int y1);
