#include "pixel_font.h"
#include "pixel_font_data.h"

// The Time 2 has enough pixels to make every block the same whole size. The
// smaller screens use fractional sizes, as the original artwork did.
#if PBL_DISPLAY_WIDTH >= 200
#define STEP PITCH_ONE
#else
#define STEP 1
#endif

#define BATTERY_CELLS 5

static Glyph s_battery = { BATTERY_CHAR, 8, { 0 } };

void pixel_font_set_battery(int percent) {
  int cells = (percent * BATTERY_CELLS + 50) / 100;
  if (cells == 0 && percent > 0) cells = 1;
  const uint8_t inside = 0x82 | ((0x7c << (BATTERY_CELLS - cells)) & 0x7c);
  s_battery.rows[2] = s_battery.rows[7] = 0xfe;
  s_battery.rows[3] = s_battery.rows[6] = inside;
  s_battery.rows[4] = s_battery.rows[5] = inside | 0x01;
}

static const Glyph *find_glyph(char c) {
  if (c == BATTERY_CHAR) return &s_battery;
  for (unsigned i = 0; i < ARRAY_LENGTH(GLYPHS); i++) {
    if (GLYPHS[i].c == c) return &GLYPHS[i];
  }
  return NULL;
}

// Everything needed to place one line of text, in 1/16 px.
typedef struct {
  int pitch;  // size of a font pixel
  int gap;    // between letters
  int space;  // between words
} Fit;

// Space after `c`. Small letters tuck in under the arm of a T or F.
static int gap_after(char c, char next, const Fit *fit) {
  if (next == '\0' || next == ' ') return 0;
  if (c == ' ') return fit->space;
  if ((c == 'T' || c == 'F') && (next == 'o' || next == 'w' || next == 'e' || next == 'u')) return 0;
  return fit->gap;
}

static int text_width(const char *text, const Fit *fit) {
  int width = 0;
  for (const char *p = text; *p; p++) {
    const Glyph *glyph = find_glyph(*p);
    if (glyph) width += glyph->width * fit->pitch;
    width += gap_after(*p, p[1], fit);
  }
  return width;
}

static int whole_steps(int value) { return value / STEP * STEP; }

// Picks the largest size that fits, narrowing the spacing before the letters.
static Fit find_fit(const char *text, int max_width, int max_pitch) {
  Fit fit;
  for (fit.pitch = whole_steps(max_pitch); fit.pitch > STEP; fit.pitch -= STEP) {
    const int tightest = whole_steps(fit.pitch / 2 + STEP - 1);
    for (fit.gap = whole_steps(fit.pitch * 3 / 4 + STEP / 2); fit.gap >= tightest; fit.gap -= STEP) {
      fit.space = fit.pitch * 3;
      if (text_width(text, &fit) <= max_width) return fit;
      fit.space = whole_steps(fit.pitch * 9 / 4);
      if (text_width(text, &fit) <= max_width) return fit;
    }
  }
  fit.gap = STEP;
  fit.space = STEP * 2;
  return fit;
}

static int to_px(int sixteenths) {
  return (sixteenths + PITCH_ONE / 2) >> 4;
}

void pixel_font_draw(GContext *ctx, GRect bounds, const char *text, TextStyle style) {
  int first_row = GLYPH_ROWS, last_row = BASELINE_ROW;
  for (const char *p = text; *p; p++) {
    const Glyph *glyph = find_glyph(*p);
    for (int row = 0; glyph && row < GLYPH_ROWS; row++) {
      if (!glyph->rows[row]) continue;
      if (row < first_row) first_row = row;
      if (row >= last_row) last_row = row + 1;
    }
  }
  const int height = bounds.size.h * PITCH_ONE;
  const int tallest = height / (last_row - first_row);
  const Fit fit = find_fit(text, style.max_width * PITCH_ONE,
                           style.max_pitch < tallest ? style.max_pitch : tallest);
  const int pitch = fit.pitch;

  const int lowest = height - (last_row - BASELINE_ROW) * pitch;
  int foot = style.baseline * PITCH_ONE;
  if (foot < 8 * pitch) foot = 8 * pitch;  // room for the capitals
  if (foot > lowest) foot = lowest;

  const int top = (bounds.origin.y + to_px(foot)) * PITCH_ONE - BASELINE_ROW * pitch;
  int pen = bounds.origin.x * PITCH_ONE;
  if (!style.left) pen += to_px((bounds.size.w * PITCH_ONE - text_width(text, &fit)) / 2) * PITCH_ONE;

  graphics_context_set_fill_color(ctx, style.color);
  for (const char *p = text; *p && (!style.limit || p - text < style.limit); p++) {
    const Glyph *glyph = find_glyph(*p);
    for (int row = 0; glyph && row < GLYPH_ROWS; row++) {
      const int y0 = to_px(top + row * pitch), y1 = to_px(top + (row + 1) * pitch);
      for (int col = 0; col < glyph->width; col++) {
        if (!(glyph->rows[row] & (0x80 >> col))) continue;
        const int start = col;
        while (col < glyph->width && (glyph->rows[row] & (0x80 >> col))) col++;
        const int x0 = to_px(pen + start * pitch), x1 = to_px(pen + col * pitch);
        graphics_fill_rect(ctx, GRect(x0, y0, x1 - x0, y1 - y0), 0, GCornerNone);
      }
    }
    if (glyph) pen += glyph->width * pitch;
    pen += gap_after(*p, p[1], &fit);
  }
}
