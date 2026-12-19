#pragma once
#include <pebble.h>

// The small line at the bottom with the date and battery.
void strip_open(Layer *parent);
void strip_close(void);

// Rebuilds the text. Returns whether the strip appeared or went away.
bool strip_update(const struct tm *now);
bool strip_wanted(void);

// Shows only the first `count` characters, for typing it out. -1 shows all.
int strip_length(void);
void strip_limit(int count);

// `boxed` puts it in its own text window.
int strip_height(bool boxed);
void strip_place(GRect frame, bool boxed, bool visible);
