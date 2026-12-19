#include "fuzzy_time.h"
#include <stdio.h>

#define MINUTE 60
#define QUARTER (15 * MINUTE)
#define HALF_HOUR (30 * MINUTE)
#define HOUR (60 * MINUTE)

static const char *const HOURS[] = {
  "Twelve", "One", "Two", "Three", "Four", "Five",
  "Six", "Seven", "Eight", "Nine", "Ten", "Eleven"
};
static const char *const HOURS_24[] = {
  "Zero", "Oh One", "Oh Two", "Oh Three", "Oh Four", "Oh Five", "Oh Six",
  "Oh Seven", "Oh Eight", "Oh Nine", "Ten", "Eleven", "Twelve", "Thirteen",
  "Fourteen", "Fifteen", "Sixteen", "Seventeen", "Eighteen", "Nineteen", "Twenty"
};
static const char *const QUARTERS[] = { "o'Clock", "Fifteen", "Thirty", "Forty Five" };

static Words words(const char *lead, const char *big, const char *big2, const char *ending) {
  Words w;
  snprintf(w.line[0], WORD_SIZE, "%s", lead);
  snprintf(w.line[1], WORD_SIZE, "%s", big);
  snprintf(w.line[2], WORD_SIZE, "%s", big2);
  snprintf(w.line[3], WORD_SIZE, "%s", ending);
  return w;
}

static Words with_hour(const char *lead, int hour, const char *ending, bool hours_24) {
  if (!hours_24) return words(lead, HOURS[hour % 12], "", ending);
  if (hour <= 20) return words(lead, HOURS_24[hour], "", ending);
  return words(lead, "Twenty", HOURS[hour - 20], ending);
}

// Minutes past the quarter    Phrase
//   0                         It is <quarter>
//   1 - 6                     A little after <quarter>
//   7 - 11                    A bit before <next quarter>
//   12 - 14                   Almost <next quarter>
// The grace period lets "It is" start earlier and end later.
static Words by_quarter(int second, WordRules rules) {
  const int past = second % QUARTER;
  int quarter = second / QUARTER;
  const char *lead;
  if (past < MINUTE + rules.grace_seconds) {
    lead = "It is";
  } else if (past >= QUARTER - rules.grace_seconds) {
    lead = "It is";
    quarter++;
  } else if (past < 7 * MINUTE) {
    lead = "A little after";
  } else {
    lead = past < 12 * MINUTE ? "A bit before" : "Almost";
    quarter++;
  }
  const char *ending = quarter % 4 == 0 && rules.hours_24 ? "Hundred" : QUARTERS[quarter % 4];
  return with_hour(lead, quarter / 4 % 24, ending, rules.hours_24);
}

static Words by_half_hour(int second, WordRules rules) {
  const int half = (second + QUARTER) / HALF_HOUR;
  const char *ending = half % 2 ? "Thirty" : rules.hours_24 ? "Hundred" : "o'Clock";
  return with_hour("Around", half / 2 % 24, ending, rules.hours_24);
}

static Words by_hour(int second, WordRules rules) {
  return with_hour("It is", (second + QUARTER) / HOUR % 24, "-ish", rules.hours_24);
}

static Words by_part_of_day(int hour) {
  if (hour < 5) return words("Middle of the", "Night", "", "");
  if (hour < 8) return words("It is", "Early", "", "Morning");
  if (hour < 10) return words("It is", "Morning", "", "");
  if (hour < 12) return words("It is", "Late", "", "Morning");
  if (hour < 13) return words("It is", "Midday", "", "");
  if (hour < 16) return words("It is", "After", "", "noon");
  if (hour < 18) return words("It is", "Late", "After", "noon");
  if (hour < 21) return words("It is", "Evening", "", "");
  if (hour < 22) return words("It is", "Late", "", "Evening");
  return words("It is", "Night", "", "");
}

Words fuzzy_words(int second_of_day, WordRules rules) {
  switch (rules.fuzziness) {
    case FuzzyHalfHour: return by_half_hour(second_of_day, rules);
    case FuzzyHour: return by_hour(second_of_day, rules);
    case FuzzyPartOfDay: return by_part_of_day(second_of_day / HOUR);
    default: return by_quarter(second_of_day, rules);
  }
}

Words exact_words(int hour, int minute, bool hours_24) {
  char digits[WORD_SIZE];
  const int shown_hour = hours_24 ? hour : (hour + 11) % 12 + 1;
  snprintf(digits, sizeof(digits), "%d:%02d", shown_hour, minute);
  return words("Exactly", digits, "", hours_24 ? "" : hour < 12 ? "AM" : "PM");
}
