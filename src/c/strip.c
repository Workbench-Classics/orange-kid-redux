#include "strip.h"
#include "lines.h"
#include "palette.h"
#include "pixel_font.h"
#include "settings.h"
#include "text_window.h"

#define LOW_BATTERY_PERCENT 20

// Size of a font pixel, in whole screen pixels.
#define BOXED_PITCH 2
#ifdef PBL_PLATFORM_EMERY
#define PLAIN_PITCH 3
#else
#define PLAIN_PITCH 2
#endif

static Layer *s_layer;
static char s_text[16];
static bool s_boxed;
static int s_limit = -1;

int strip_height(bool boxed) {
  // Eight rows of letter and three of tail, plus a little air.
  return boxed ? 11 * BOXED_PITCH + 2 * WINDOW_BORDER + 2 : 11 * PLAIN_PITCH + 2;
}

static void strip_draw(Layer *layer, GContext *ctx) {
  const GRect frame = layer_get_frame(layer), bounds = layer_get_bounds(layer);
  const int pitch = s_boxed ? BOXED_PITCH : PLAIN_PITCH;
  const int baseline = 8 * pitch + (s_boxed ? WINDOW_BORDER + 2 : 0);
  int room = room_between(frame.origin.y, frame.origin.y + baseline);
  if (s_boxed) {
    text_window_draw(ctx, bounds);
    room = bounds.size.w - 2 * WINDOW_BORDER - 2;
  }
  if (s_limit == 0) return;
  pixel_font_draw(ctx, bounds, s_text, (TextStyle) {
    .max_width = room,
    .max_pitch = pitch * PITCH_ONE,
    .baseline = baseline,
    .limit = s_limit > 0 ? s_limit : 0,
    .color = palette_get()->date,
  });
}

bool strip_wanted(void) { return s_text[0]; }

int strip_length(void) { return strlen(s_text); }

void strip_limit(int count) {
  if (count == s_limit) return;
  s_limit = count;
  layer_mark_dirty(s_layer);
}

bool strip_update(const struct tm *now) {
  static const char DAYS[][4] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
  static const char MONTHS[][4] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
  const Settings *settings = settings_get();
  const BatteryChargeState battery = battery_state_service_peek();
  const bool low = battery.charge_percent <= LOW_BATTERY_PERCENT && !battery.is_charging;
  const bool show_battery = settings->battery_mode == BatteryAlways ||
                            (settings->battery_mode == BatteryWhenLow && low);
  const bool was_wanted = strip_wanted();

  const char *day = DAYS[now->tm_wday], *month = MONTHS[now->tm_mon];
  s_text[0] = '\0';
  if (settings->date_format == DateMonthFirst) {
    snprintf(s_text, sizeof(s_text), "%s %s %d", day, month, now->tm_mday);
  } else if (settings->date_format == DateDayFirst) {
    snprintf(s_text, sizeof(s_text), "%s %d %s", day, now->tm_mday, month);
  }
  if (show_battery) {
    pixel_font_set_battery(battery.charge_percent);
    const size_t used = strlen(s_text);
    snprintf(s_text + used, sizeof(s_text) - used, used ? " %c" : "%c", BATTERY_CHAR);
  }
  layer_mark_dirty(s_layer);
  return was_wanted != strip_wanted();
}

void strip_place(GRect frame, bool boxed, bool visible) {
  s_boxed = boxed;
  layer_set_frame(s_layer, frame);
  layer_set_hidden(s_layer, !visible);
  layer_mark_dirty(s_layer);
}

void strip_open(Layer *parent) {
  s_layer = layer_create(GRectZero);
  layer_set_update_proc(s_layer, strip_draw);
  layer_add_child(parent, s_layer);
}

void strip_close(void) { layer_destroy(s_layer); }
