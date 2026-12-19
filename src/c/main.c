// Orange Kid Redux: tells the time roughly, in a few lines of blocky text.

#include <pebble.h>
#include "bluetooth_alert.h"
#include "face.h"
#include "palette.h"
#include "settings.h"
#include "strip.h"
#include "text_window.h"

#define CREDITS_MS 1700
#define EXACT_TIME_MS 5000

static const Words CREDITS = { { "Tweaked by", "ihtnc", "", "@ 2013 ConvOKv2" } };  // '@' is (c)

static Window *s_window;
static Layer *s_border;
static GRect s_box;  // what the border goes around
static const Face *s_face;
static int s_visible_height;  // less than the screen during Timeline Quick View

static bool s_showing_credits, s_showing_exact;
static AppTimer *s_credits_timer, *s_exact_timer, *s_half_minute_timer;

// ---- Layout ----

static void border_draw(Layer *layer, GContext *ctx) {
  if (settings_get()->border) text_window_draw(ctx, s_box);
}

static void lay_out(void) {
  const GRect screen = layer_get_bounds(window_get_root_layer(s_window));
  const bool border = settings_get()->border;
  const bool covered = s_visible_height < screen.size.h;
  const bool strip = strip_wanted() && !covered;
  const bool boxed_strip = border && PBL_IF_RECT_ELSE(true, false);
  const int strip_h = strip_height(boxed_strip);

  const int inset = PBL_IF_ROUND_ELSE(screen.size.h / 10, 0);
  const int bottom = covered ? s_visible_height : screen.size.h - inset;
  s_box = GRect(0, inset, screen.size.w, bottom - inset - (strip ? strip_h : 0));
#ifdef PBL_ROUND
  if (border || s_face == &DIALOGUE_FACE) {  // the largest box that stays on a round screen
    const int d = screen.size.w, y = d * 19 / 100;
    const int limit = bottom - (strip ? strip_h + 1 : 0);
    const int end = limit < d * 79 / 100 ? limit : d * 79 / 100;
    s_box = GRect(d / 10, y, d * 8 / 10, end - y);
  }
#endif
  strip_place(GRect(0, bottom - strip_h, screen.size.w, strip_h), boxed_strip, strip);
  layer_mark_dirty(s_border);
  // Left-aligned words need a little air at the edge of the screen.
  const int u = WINDOW_UNIT;
  const GRect area = border ? grect_inset(s_box, GEdgeInsets(WINDOW_BORDER))
                   : s_face == &DIALOGUE_FACE ? grect_inset(s_box, GEdgeInsets(0, 2 * u))
                   : s_box;
  // The arrow goes in the corner of the border, or at the bottom of the screen.
  GPoint arrow = GPoint(area.origin.x + (area.size.w / u - 7) * u,
                        border ? area.origin.y + (area.size.h / u - 1) * u : bottom - u);
#ifdef PBL_ROUND
  if (!border) arrow = GPoint((screen.size.w - u) / 2, bottom + (covered ? -2 * u : inset / 2));
#endif
  s_face->place(&(Place) { .area = area, .arrow = arrow, .with_strip = strip && !border });
}

// ---- Updates ----

static void refresh(void);

static void half_minute_passed(void *context) {
  s_half_minute_timer = NULL;
  refresh();
}

// The clock only wakes the watchface once a minute. A 30-second grace period
// also needs a wake-up halfway through the minute before and after "It is".
static void schedule_half_minute(const struct tm *now) {
  if (s_half_minute_timer) app_timer_cancel(s_half_minute_timer);
  s_half_minute_timer = NULL;
  const Settings *settings = settings_get();
  const int past = now->tm_min % 15;
  if (settings->words.fuzziness == FuzzyQuarterHour && settings->words.grace_seconds == 30 &&
      (past == 14 || past == 1) && now->tm_sec < 30) {
    s_half_minute_timer = app_timer_register((30 - now->tm_sec) * 1000, half_minute_passed, NULL);
  }
}

static void refresh(void) {
  const time_t timestamp = time(NULL);
  const struct tm now = *localtime(&timestamp);

  if (palette_update(now.tm_hour)) {
    window_set_background_color(s_window, palette_get()->background);
    layer_mark_dirty(window_get_root_layer(s_window));
  }
  if (strip_update(&now)) lay_out();
  schedule_half_minute(&now);

  const Words words = s_showing_credits ? CREDITS
    : s_showing_exact ? exact_words(now.tm_hour, now.tm_min, clock_is_24h_style())
    : fuzzy_words((now.tm_hour * 60 + now.tm_min) * 60 + now.tm_sec, settings_get()->words);
  s_face->show(&words);
}

static void minute_passed(struct tm *now, TimeUnits changed) { refresh(); }
static void battery_changed(BatteryChargeState state) { refresh(); }

static void credits_over(void *context) {
  s_credits_timer = NULL;
  s_showing_credits = false;
  refresh();
}

static void exact_time_over(void *context) {
  s_exact_timer = NULL;
  s_showing_exact = false;
  refresh();
}

static void wrist_flicked(AccelAxisType axis, int32_t direction) {
  if (s_exact_timer) app_timer_cancel(s_exact_timer);
  s_exact_timer = app_timer_register(EXACT_TIME_MS, exact_time_over, NULL);
  s_showing_exact = true;
  refresh();
}

#ifndef PBL_PLATFORM_APLITE  // the oldest watches have no Timeline Quick View
static void visible_area_will_change(GRect final_area, void *context) {
  s_visible_height = final_area.size.h;
  lay_out();
}
#endif

// ---- Settings ----

static void apply_settings(void) {
  const Face *face = settings_get()->style == StyleDialogue ? &DIALOGUE_FACE : &CLASSIC_FACE;
  if (face != s_face) {
    if (s_face) s_face->unload();
    s_face = face;
    s_face->load(window_get_root_layer(s_window));
  }
  lay_out();

  accel_tap_service_unsubscribe();
  if (settings_get()->flick_for_time) accel_tap_service_subscribe(wrist_flicked);
  refresh();
}

// ---- Lifecycle ----

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_visible_height = layer_get_unobstructed_bounds(root).size.h;
  settings_init(apply_settings);
  bluetooth_alert_init();
  strip_open(root);
  s_border = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_border, border_draw);
  layer_add_child(root, s_border);

  s_showing_credits = settings_get()->show_credits;
  if (s_showing_credits) s_credits_timer = app_timer_register(CREDITS_MS, credits_over, NULL);
  apply_settings();

  tick_timer_service_subscribe(MINUTE_UNIT, minute_passed);
  battery_state_service_subscribe(battery_changed);
#ifndef PBL_PLATFORM_APLITE
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers) {
    .will_change = visible_area_will_change
  }, NULL);
#endif
}

static void window_unload(Window *window) {
#ifndef PBL_PLATFORM_APLITE
  unobstructed_area_service_unsubscribe();
#endif
  accel_tap_service_unsubscribe();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  AppTimer *timers[] = { s_credits_timer, s_exact_timer, s_half_minute_timer };
  for (unsigned i = 0; i < ARRAY_LENGTH(timers); i++) {
    if (timers[i]) app_timer_cancel(timers[i]);
  }
  bluetooth_alert_deinit();
  settings_deinit();
  s_face->unload();
  layer_destroy(s_border);
  strip_close();
}

int main(void) {
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
  app_event_loop();
  window_destroy(s_window);
}
