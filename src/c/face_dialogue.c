// Words in the style of EarthBound's text boxes: a bullet, letters that type
// themselves out, and an arrow when the message is complete.

#include "face.h"
#include "lines.h"
#include "palette.h"
#include "pixel_font.h"
#include "strip.h"
#include "text_window.h"

#define TYPE_MS 45
#define ARROW_ROWS 4
#define ARROW_MS 350
#define ARROW_FLIPS 12  // then it rests, to save the battery

#define PADDING WINDOW_UNIT
#define BULLET_UNIT (PBL_DISPLAY_WIDTH >= 200 ? 3 : 2)
#define INDENT (4 * BULLET_UNIT)

static Layer *s_layer;
static AppTimer *s_timer;
static Place s_place;
static Words s_words;
static bool s_typing;
static int s_typed, s_length;  // in letters; the length is of the words alone
static int s_flips;

static void draw_arrow(GContext *ctx, bool large) {
  const int u = WINDOW_UNIT, rows = large ? ARROW_ROWS : 2;
  const GRect tip = { s_place.arrow, GSizeZero };
  for (int row = 0; row < rows; row++) {
    const int half = rows - 1 - row;
    fill_units(ctx, tip, -half, -half, 2 * half + 1, 1, u);
  }
}

static void dialogue_draw(Layer *layer, GContext *ctx) {
  GRect inside = grect_inset(s_place.area, GEdgeInsets(PADDING));
  // Keep tails clear of the arrow, unless that would cost a whole letter size.
  const LineDesign *big = line_design(&s_words, 1);
  GRect above_arrow = inside;
  above_arrow.size.h -= ARROW_ROWS * WINDOW_UNIT;
  const bool arrow_inside = s_place.arrow.y < s_place.area.origin.y + s_place.area.size.h;
  if (big && arrow_inside &&
      (PBL_DISPLAY_WIDTH < 200 || line_pitch(big, above_arrow) / PITCH_ONE ==
                                  line_pitch(big, inside) / PITCH_ONE)) {
    inside = above_arrow;
  }
  const GColor color = palette_get()->text;

  int left = s_typed;
  for (int i = 0; i < WORD_LINES && left > 0; i++) {
    const LineDesign *design = line_design(&s_words, i);
    if (!design) continue;
    const int top = line_scale(design->y, inside);
    const int baseline = line_scale(design->baseline, inside);
    const int pitch = line_pitch(design, inside);
    const GRect bounds = GRect(inside.origin.x + INDENT, inside.origin.y + top,
                               inside.size.w - INDENT, line_scale(design->height, inside));
    pixel_font_draw(ctx, bounds, s_words.line[i], (TextStyle) {
      .max_width = bounds.size.w - 2 * WINDOW_UNIT,
      .max_pitch = pitch,
      .baseline = baseline,
      .left = true,
      .limit = left,
      .color = color,
    });
    if (i == 0) {
      graphics_context_set_fill_color(ctx, color);
      const GRect bullet = GRect(inside.origin.x, bounds.origin.y + baseline - 6 * BULLET_UNIT, 0, 0);
      fill_units(ctx, bullet, 1, 0, 1, 4, BULLET_UNIT);
      fill_units(ctx, bullet, 0, 1, 3, 2, BULLET_UNIT);
    }
    left -= strlen(s_words.line[i]);
  }
  if (!s_typing) {
    graphics_context_set_fill_color(ctx, color);
    draw_arrow(ctx, s_flips % 2 == 0);
  }
}

// The date, when it is part of the message, waits its turn after the words.
static void update_strip(void) {
  const int typed = s_typed > s_length ? s_typed - s_length : 0;
  strip_limit(s_typing && s_place.with_strip ? typed : -1);
}

static void step(void *context) {
  s_timer = NULL;
  if (s_typing) {
    s_typed++;
    s_typing = s_typed < s_length + (s_place.with_strip ? strip_length() : 0);
    update_strip();
    s_timer = app_timer_register(TYPE_MS, step, NULL);
  } else if (s_flips < ARROW_FLIPS) {
    s_flips++;
    s_timer = app_timer_register(ARROW_MS, step, NULL);
  }
  layer_mark_dirty(s_layer);
}

static void stop(void) {
  if (s_timer) app_timer_cancel(s_timer);
  s_timer = NULL;
}

static void dialogue_load(Layer *parent) {
  s_words = (Words) { 0 };
  s_typing = false;
  s_typed = s_length = 0;
  s_flips = ARROW_FLIPS;
  s_layer = layer_create(layer_get_bounds(parent));
  layer_set_update_proc(s_layer, dialogue_draw);
  layer_add_child(parent, s_layer);
}

static void dialogue_unload(void) {
  stop();
  strip_limit(-1);
  layer_destroy(s_layer);
}

static void dialogue_place(const Place *place) {
  s_place = *place;
  update_strip();
  layer_mark_dirty(s_layer);
}

static void dialogue_show(const Words *words) {
  bool same = true;
  for (int i = 0; i < WORD_LINES; i++) same = same && !strcmp(words->line[i], s_words.line[i]);
  if (same) return;
  s_words = *words;
  s_typing = true;
  s_typed = s_length = s_flips = 0;
  for (int i = 0; i < WORD_LINES; i++) s_length += strlen(words->line[i]);
  stop();
  step(NULL);
}

const Face DIALOGUE_FACE = { dialogue_load, dialogue_unload, dialogue_place, dialogue_show };
