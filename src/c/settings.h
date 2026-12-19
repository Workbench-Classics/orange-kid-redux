#pragma once
#include <pebble.h>
#include "fuzzy_time.h"

typedef enum { InvertNever, InvertInMorning, InvertAlways } InvertMode;
typedef enum { DateOff, DateMonthFirst, DateDayFirst } DateFormat;
typedef enum { BatteryOff, BatteryWhenLow, BatteryAlways } BatteryMode;
typedef enum { StyleClassic, StyleDialogue } Style;
typedef enum { FlavorPlain, FlavorMint, FlavorStrawberry, FlavorBanana, FlavorPeanut,
               FlavorBlueberry, FlavorCustom } Flavor;

typedef struct {
  InvertMode invert_mode;  // swaps the text and background colors
  DateFormat date_format;
  BatteryMode battery_mode;
  bool bluetooth_alerts;
  bool show_credits;
  bool flick_for_time;
  Style style;
  bool border;    // a game-style frame around the words and the date
  Flavor flavor;  // its colors
  GColor border_color, border_shade_color;  // for FlavorCustom
  WordRules words;
  GColor text_color, background_color, date_color;
} Settings;

typedef void (*SettingsChangedHandler)(void);

void settings_init(SettingsChangedHandler changed);
void settings_deinit(void);
const Settings *settings_get(void);
