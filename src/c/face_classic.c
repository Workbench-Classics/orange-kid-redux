// The original look: when a line changes, the old words slide out to the left
// and the new ones slide in from the right.

#include "face.h"
#include "lines.h"
#include "palette.h"
#include "pixel_font.h"

typedef struct {
  char text[WORD_SIZE];
  const LineDesign *design;
} Line;

typedef struct {
  Layer *layer;
  Animation *animation;
  Line shown, wanted;
} Slot;

static const struct { int16_t in_ms, out_ms; } TIMING[WORD_LINES] = {
  { 300, 200 }, { 500, 500 }, { 400, 450 }, { 200, 400 }
};

static Slot s_slots[WORD_LINES];
static Layer *s_container;  // keeps sliding words inside the area
static GRect s_area;

static GRect home(const LineDesign *design) {
  const int top = line_scale(design->y, s_area);
  const int bottom = line_scale(design->y + design->height, s_area);
  return GRect(0, top, s_area.size.w, bottom - top);
}

static void slot_draw(Layer *layer, GContext *ctx) {
  const Line *line = &(*(Slot **)layer_get_data(layer))->shown;
  if (!line->text[0]) return;
  const int pitch = line_pitch(line->design, s_area);
  const int baseline = line_scale(line->design->baseline, s_area);
  const int foot = s_area.origin.y + home(line->design).origin.y + baseline;
  const int room = room_between(foot - 8 * pitch / PITCH_ONE, foot);
  pixel_font_draw(ctx, layer_get_bounds(layer), line->text, (TextStyle) {
    .max_width = room < s_area.size.w ? room : s_area.size.w,
    .max_pitch = pitch,
    .baseline = baseline,
    .color = palette_get()->text,
  });
}

static bool up_to_date(const Slot *slot) {
  return strcmp(slot->shown.text, slot->wanted.text) == 0 &&
         (!slot->wanted.text[0] || slot->shown.design == slot->wanted.design);
}

static void slide(Slot *slot, int from_x, int to_x, int ms, AnimationStoppedHandler stopped) {
  GRect from = home(slot->shown.design), to = from;
  from.origin.x += from_x;
  to.origin.x += to_x;
  layer_set_frame(slot->layer, from);
  PropertyAnimation *move = property_animation_create_layer_frame(slot->layer, &from, &to);
  slot->animation = property_animation_get_animation(move);
  animation_set_duration(slot->animation, ms);
  animation_set_curve(slot->animation, AnimationCurveEaseInOut);
  animation_set_handlers(slot->animation, (AnimationHandlers) { .stopped = stopped }, slot);
  animation_schedule(slot->animation);
}

static void slot_leave(Slot *slot);

static void arrived(Animation *animation, bool finished, void *context) {
  Slot *slot = context;
  if (!finished) return;
  slot->animation = NULL;
  if (!up_to_date(slot)) slot_leave(slot);
}

static void slot_enter(Slot *slot) {
  slot->animation = NULL;
  slot->shown = slot->wanted;
  if (slot->shown.text[0]) {
    slide(slot, s_area.size.w, 0, TIMING[slot - s_slots].in_ms, arrived);
  }
}

static void left(Animation *animation, bool finished, void *context) {
  if (finished) slot_enter(context);
}

static void slot_leave(Slot *slot) {
  if (slot->shown.text[0]) {
    slide(slot, 0, -s_area.size.w, TIMING[slot - s_slots].out_ms, left);
  } else {
    slot_enter(slot);
  }
}

static void stop(Slot *slot) {
  if (slot->animation) animation_unschedule(slot->animation);
  slot->animation = NULL;
}

static void classic_load(Layer *parent) {
  s_container = layer_create(GRectZero);
  layer_add_child(parent, s_container);
  for (int i = 0; i < WORD_LINES; i++) {
    Slot *slot = &s_slots[i];
    *slot = (Slot) { .layer = layer_create_with_data(GRectZero, sizeof(Slot *)) };
    *(Slot **)layer_get_data(slot->layer) = slot;
    layer_set_update_proc(slot->layer, slot_draw);
    layer_add_child(s_container, slot->layer);
  }
}

static void classic_unload(void) {
  for (int i = 0; i < WORD_LINES; i++) {
    stop(&s_slots[i]);
    layer_destroy(s_slots[i].layer);
  }
  layer_destroy(s_container);
}

static void classic_place(const Place *place) {
  const GRect area = place->area;
  s_area = area;
  layer_set_frame(s_container, area);
  for (int i = 0; i < WORD_LINES; i++) {
    Slot *slot = &s_slots[i];
    stop(slot);
    slot->shown = slot->wanted;
    if (slot->shown.text[0]) layer_set_frame(slot->layer, home(slot->shown.design));
    layer_mark_dirty(slot->layer);
  }
}

static void classic_show(const Words *words) {
  for (int i = 0; i < WORD_LINES; i++) {
    Slot *slot = &s_slots[i];
    strcpy(slot->wanted.text, words->line[i]);
    slot->wanted.design = line_design(words, i);
    if (!slot->animation && !up_to_date(slot)) slot_leave(slot);
  }
}

const Face CLASSIC_FACE = { classic_load, classic_unload, classic_place, classic_show };
