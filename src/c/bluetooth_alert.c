#include <pebble.h>
#include "bluetooth_alert.h"
#include "settings.h"

// While the phone stays away, remind less and less often, then give up.
static const uint8_t REMINDER_MINUTES[] = { 1, 1, 1, 1, 5, 5, 5, 5, 5, 30, 30, 30 };

static const uint32_t DISCONNECTED[] = { 200, 100, 200, 100, 400 };
static const uint32_t CONNECTED[] = { 100, 100, 100 };

static AppTimer *s_timer;
static unsigned s_reminder;

static void buzz(const uint32_t *durations, uint32_t count) {
  if (!settings_get()->bluetooth_alerts || quiet_time_is_active()) return;
  vibes_enqueue_custom_pattern((VibePattern) { .durations = durations, .num_segments = count });
}

static void remind(void *context);

static void schedule_reminder(void) {
  if (s_reminder < ARRAY_LENGTH(REMINDER_MINUTES)) {
    s_timer = app_timer_register(REMINDER_MINUTES[s_reminder++] * 60 * 1000, remind, NULL);
  }
}

static void cancel_reminder(void) {
  if (s_timer) app_timer_cancel(s_timer);
  s_timer = NULL;
  s_reminder = 0;
}

static void remind(void *context) {
  s_timer = NULL;
  buzz(DISCONNECTED, ARRAY_LENGTH(DISCONNECTED));
  schedule_reminder();
}

static void connection_changed(bool connected) {
  cancel_reminder();
  if (connected) {
    buzz(CONNECTED, ARRAY_LENGTH(CONNECTED));
  } else {
    buzz(DISCONNECTED, ARRAY_LENGTH(DISCONNECTED));
    schedule_reminder();
  }
}

void bluetooth_alert_init(void) {
  // Opening the watchface is not a connection change, so it never buzzes here.
  if (!connection_service_peek_pebble_app_connection()) schedule_reminder();
  connection_service_subscribe((ConnectionHandlers) {
    .pebble_app_connection_handler = connection_changed
  });
}

void bluetooth_alert_deinit(void) {
  connection_service_unsubscribe();
  cancel_reminder();
}
