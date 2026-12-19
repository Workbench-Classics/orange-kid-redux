#pragma once
#include <pebble.h>

typedef struct {
  GColor text, background, date;
  GColor border, border_shade;  // of the text window
} Palette;

const Palette *palette_get(void);

// Works out the colors for this hour. Returns whether any changed.
bool palette_update(int hour);
