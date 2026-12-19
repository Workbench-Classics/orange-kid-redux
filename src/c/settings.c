#include "settings.h"

static Settings s_settings;
static SettingsChangedHandler s_changed;

typedef struct {
  const uint32_t *key;
  int32_t value;  // starts as the default
  int32_t max;
} Field;

enum { Invert, Alerts, TextColor, BackgroundColor, DateColor, Date, Battery, Credits,
       StyleField, FlavorField, FuzzinessField, HourWords, Grace, Flick,
       Border, BorderColor, BorderShadeColor, FIELD_COUNT };

static Field s_fields[FIELD_COUNT] = {
  [Invert]          = { &MESSAGE_KEY_InvertMode, InvertNever, InvertAlways },
  [Alerts]          = { &MESSAGE_KEY_BTNotification, true, true },
  [TextColor]       = { &MESSAGE_KEY_TextColor, 0xFFFFFF, 0xFFFFFF },
  [BackgroundColor] = { &MESSAGE_KEY_BackgroundColor, 0x000000, 0xFFFFFF },
  [DateColor]       = { &MESSAGE_KEY_DateColor, 0xFF5500, 0xFFFFFF },
  [Date]            = { &MESSAGE_KEY_DateFormat, DateMonthFirst, DateDayFirst },
  [Battery]         = { &MESSAGE_KEY_BatteryMode, BatteryWhenLow, BatteryAlways },
  [Credits]         = { &MESSAGE_KEY_ShowCredits, false, true },
  [StyleField]      = { &MESSAGE_KEY_Style, StyleClassic, StyleDialogue },
  [FlavorField]     = { &MESSAGE_KEY_WindowFlavor, FlavorPlain, FlavorCustom },
  [FuzzinessField]  = { &MESSAGE_KEY_Fuzziness, FuzzyQuarterHour, FuzzyPartOfDay },
  [HourWords]       = { &MESSAGE_KEY_HourWords, 0, 1 },  // 1 is "Nineteen Hundred"
  [Grace]           = { &MESSAGE_KEY_ItIsGrace, 0, 2 },  // in half minutes
  [Flick]           = { &MESSAGE_KEY_FlickTime, false, true },
  [Border]          = { &MESSAGE_KEY_Border, false, true },
  [BorderColor]     = { &MESSAGE_KEY_BorderColor, 0xFFFFFF, 0xFFFFFF },
  [BorderShadeColor] = { &MESSAGE_KEY_BorderShadeColor, 0xAAAAAA, 0xFFFFFF },
};

const Settings *settings_get(void) { return &s_settings; }

static void set_field(Field *field, int32_t value) {
  if (value >= 0 && value <= field->max) field->value = value;
}

static void refresh(void) {
  s_settings = (Settings) {
    .invert_mode = (InvertMode)s_fields[Invert].value,
    .date_format = (DateFormat)s_fields[Date].value,
    .battery_mode = (BatteryMode)s_fields[Battery].value,
    .bluetooth_alerts = s_fields[Alerts].value,
    .show_credits = s_fields[Credits].value,
    .flick_for_time = s_fields[Flick].value,
    .border = s_fields[Border].value,
    .style = (Style)s_fields[StyleField].value,
    .flavor = (Flavor)s_fields[FlavorField].value,
    .words = {
      .fuzziness = (Fuzziness)s_fields[FuzzinessField].value,
      .hours_24 = s_fields[HourWords].value == 1,
      .grace_seconds = s_fields[Grace].value * 30,
    },
#ifdef PBL_COLOR
    .text_color = GColorFromHEX(s_fields[TextColor].value),
    .background_color = GColorFromHEX(s_fields[BackgroundColor].value),
    .date_color = GColorFromHEX(s_fields[DateColor].value),
    .border_color = GColorFromHEX(s_fields[BorderColor].value),
    .border_shade_color = GColorFromHEX(s_fields[BorderShadeColor].value),
#else
    .text_color = GColorWhite,
    .background_color = GColorBlack,
    .date_color = GColorWhite,
#endif
  };
}

// Clay sends radio buttons as text, and toggles and colors as numbers.
static int32_t tuple_to_int(const Tuple *tuple) {
  if (tuple->type == TUPLE_CSTRING) return atoi(tuple->value->cstring);
  return tuple->length == 1 ? tuple->value->int8
       : tuple->length == 2 ? tuple->value->int16
       : tuple->value->int32;
}

static void inbox_received(DictionaryIterator *iter, void *context) {
  for (int i = 0; i < FIELD_COUNT; i++) {
    const Tuple *tuple = dict_find(iter, *s_fields[i].key);
    if (!tuple) continue;
    set_field(&s_fields[i], tuple_to_int(tuple));
    persist_write_int(*s_fields[i].key, s_fields[i].value);
  }
  refresh();
  if (s_changed) s_changed();
}

void settings_init(SettingsChangedHandler changed) {
  s_changed = changed;
  for (int i = 0; i < FIELD_COUNT; i++) {
    // Version 1.0 saved the Bluetooth switch as a bool.
    if (i == Alerts && persist_exists(*s_fields[i].key) &&
        persist_get_size(*s_fields[i].key) == sizeof(bool)) {
      set_field(&s_fields[i], persist_read_bool(*s_fields[i].key));
    } else if (persist_exists(*s_fields[i].key)) {
      set_field(&s_fields[i], persist_read_int(*s_fields[i].key));
    }
  }
  refresh();
  app_message_register_inbox_received(inbox_received);
  app_message_open(256, 64);
}

void settings_deinit(void) {
  app_message_deregister_callbacks();
}
