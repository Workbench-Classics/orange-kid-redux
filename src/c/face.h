#pragma once
#include <pebble.h>
#include "fuzzy_time.h"

typedef struct {
  GRect area;       // for the words
  GPoint arrow;     // the tip of the arrow that ends a typed message
  bool with_strip;  // the date is the last line of the message, so type it too
} Place;

// A way of showing the words. Call load, then place, then show.
typedef struct {
  void (*load)(Layer *parent);
  void (*unload)(void);
  void (*place)(const Place *place);  // moves everything there at once
  void (*show)(const Words *words);   // animates if the words changed
} Face;

extern const Face CLASSIC_FACE;   // big words that slide
extern const Face DIALOGUE_FACE;  // left-aligned words that type themselves out
