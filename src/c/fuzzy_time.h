#pragma once
#include <stdbool.h>

// What the watchface says, as up to four lines. Line 0 is the small lead-in,
// lines 1 and 2 are the big words, and line 3 is the ending. Unused lines are "".
#define WORD_LINES 4
#define WORD_SIZE 16

typedef struct {
  char line[WORD_LINES][WORD_SIZE];
} Words;

typedef enum { FuzzyQuarterHour, FuzzyHalfHour, FuzzyHour, FuzzyPartOfDay } Fuzziness;

typedef struct {
  Fuzziness fuzziness;
  bool hours_24;      // "Nineteen Hundred" instead of "Seven o'Clock"
  int grace_seconds;  // how far "It is" reaches either side of the exact minute
} WordRules;

Words fuzzy_words(int second_of_day, WordRules rules);
Words exact_words(int hour, int minute, bool hours_24);
