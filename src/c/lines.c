#include "lines.h"
#include "pixel_font.h"

#define SIDE_MARGIN 1

// "It is / Ten / Thirty", exactly as in the original.
static const LineDesign THREE[WORD_LINES] = {
  { 0, 30, 27, 48 }, { 30, 74, 62, 104 }, { 0, 0, 0, 0 }, { 104, 64, 47, 88 }
};
// "It is / Twenty / Three / Thirty". Places overlap to leave room for tails.
static const LineDesign FOUR[WORD_LINES] = {
  { 0, 30, 25, 40 }, { 26, 60, 41, 72 }, { 70, 58, 40, 72 }, { 110, 58, 42, 72 }
};
// "It is / Evening", in the middle.
static const LineDesign TWO[WORD_LINES] = {
  { 22, 30, 27, 48 }, { 62, 80, 60, 104 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }
};

const LineDesign *line_design(const Words *words, int index) {
  if (!words->line[index][0]) return NULL;
  return words->line[2][0] ? &FOUR[index] : words->line[3][0] ? &THREE[index] : &TWO[index];
}

int line_scale(int design_units, GRect area) {
  return design_units * area.size.h / DESIGN_H;
}

int line_pitch(const LineDesign *design, GRect area) {
  // Big screens use whole pixels, so round to the nearest instead of down.
  return line_scale(design->max_pitch, area) + (PBL_DISPLAY_WIDTH >= 200 ? PITCH_ONE / 2 : 0);
}

int room_between(int y0, int y1) {
  int half = PBL_DISPLAY_WIDTH / 2;
#ifdef PBL_ROUND
  const int radius = half;
  const int d0 = abs(y0 - radius), d1 = abs(y1 - radius);
  const int d = d0 > d1 ? d0 : d1;
  while (half > 0 && half * half + d * d > radius * radius) half--;
#endif
  return 2 * (half - SIDE_MARGIN);
}
