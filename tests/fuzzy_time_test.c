// Checks the wording. Run from the project folder:
// cc -Wall -Wextra -o /tmp/fuzzy_time_test tests/fuzzy_time_test.c src/c/fuzzy_time.c && /tmp/fuzzy_time_test
#include <stdio.h>
#include <string.h>
#include "../src/c/fuzzy_time.h"
#include "../src/c/pixel_font_data.h"

static int s_failures;

static void expect(const char *what, int second, Words got, const char *want) {
  char text[80] = "";
  for (int i = 0; i < WORD_LINES; i++) {
    if (!got.line[i][0]) continue;
    if (text[0]) strcat(text, "/");
    strcat(text, got.line[i]);
    for (const char *c = got.line[i]; *c; c++) {
      int known = *c == ' ';
      for (size_t g = 0; g < sizeof(GLYPHS) / sizeof(GLYPHS[0]); g++) known |= GLYPHS[g].c == *c;
      static char reported[256];
      if (!known && !reported[(unsigned char)*c]) {
        reported[(unsigned char)*c] = 1;
        printf("no letter shape for '%c'\n", *c);
        s_failures++;
      }
    }
  }
  if (want && strcmp(text, want)) {
    printf("%s %02d:%02d:%02d: got \"%s\", want \"%s\"\n", what,
           second / 3600, second / 60 % 60, second % 60, text, want);
    s_failures++;
  }
}

static int at(int h, int m, int s) { return h * 3600 + m * 60 + s; }

// Every minute, against the same steps as state_determine_value() in
// ihtnc/Pebble-OrangeKid.
static void test_matches_original(void) {
  static const char *TOP[] = { "It is", "A little after", "A bit before", "Almost" };
  static const char *MID[] = { "Twelve", "One", "Two", "Three", "Four", "Five", "Six",
                               "Seven", "Eight", "Nine", "Ten", "Eleven" };
  static const char *BOT[] = { "o'Clock", "Fifteen", "Thirty", "Forty Five" };
  for (int s = 0; s < 24 * 3600; s++) {
    int h = s / 3600, m = s / 60 % 60, q = m / 15, r = m % 15;
    int top = r == 0 ? 0 : (r >= 1 && r <= 6) ? 1 : (r >= 7 && r <= 11) ? 2 : 3;
    int mid = ((r >= 7 && q == 3) ? (h % 12) + 1 : h % 12) % 12;
    int bot = (r >= 7 ? q + 1 : q) % 4;
    char want[80];
    snprintf(want, sizeof(want), "%s/%s/%s", TOP[top], MID[mid], BOT[bot]);
    expect("original", s, fuzzy_words(s, (WordRules) { FuzzyQuarterHour, false, 0 }), want);
  }
}

static void check(const char *what, WordRules rules, int second, const char *want) {
  expect(what, second, fuzzy_words(second, rules), want);
}

int main(void) {
  test_matches_original();

  const WordRules half = { FuzzyQuarterHour, false, 30 }, minute = { FuzzyQuarterHour, false, 60 };
  check("30s", half, at(10, 29, 29), "Almost/Ten/Thirty");
  check("30s", half, at(10, 29, 30), "It is/Ten/Thirty");
  check("30s", half, at(10, 31, 29), "It is/Ten/Thirty");
  check("30s", half, at(10, 31, 30), "A little after/Ten/Thirty");
  check("30s", half, at(23, 59, 30), "It is/Twelve/o'Clock");
  check("60s", minute, at(10, 13, 59), "Almost/Ten/Fifteen");
  check("60s", minute, at(10, 14, 0), "It is/Ten/Fifteen");
  check("60s", minute, at(10, 16, 59), "It is/Ten/Fifteen");
  check("60s", minute, at(10, 17, 0), "A little after/Ten/Fifteen");

  const WordRules military = { FuzzyQuarterHour, true, 0 };
  check("24h", military, at(19, 0, 0), "It is/Nineteen/Hundred");
  check("24h", military, at(7, 0, 0), "It is/Oh Seven/Hundred");
  check("24h", military, at(0, 0, 0), "It is/Zero/Hundred");
  check("24h", military, at(23, 52, 0), "A bit before/Zero/Hundred");
  check("24h", military, at(20, 57, 0), "Almost/Twenty/One/Hundred");
  check("24h", military, at(23, 24, 0), "A bit before/Twenty/Three/Thirty");
  check("24h", military, at(17, 45, 0), "It is/Seventeen/Forty Five");

  const WordRules halves = { FuzzyHalfHour, false, 0 }, hours = { FuzzyHour, false, 0 };
  check("half", halves, at(19, 33, 0), "Around/Seven/Thirty");
  check("half", halves, at(19, 14, 59), "Around/Seven/o'Clock");
  check("half", halves, at(23, 45, 0), "Around/Twelve/o'Clock");
  check("hour", hours, at(19, 44, 59), "It is/Seven/-ish");
  check("hour", hours, at(19, 45, 0), "It is/Eight/-ish");
  check("hour", (WordRules) { FuzzyHour, true, 0 }, at(22, 0, 0), "It is/Twenty/Two/-ish");

  const WordRules part = { FuzzyPartOfDay, false, 0 };
  check("part", part, at(0, 0, 0), "Middle of the/Night");
  check("part", part, at(10, 30, 0), "It is/Late/Morning");
  check("part", part, at(16, 0, 0), "It is/Late/After/noon");
  check("part", part, at(19, 33, 0), "It is/Evening");

  // Every wording in every mode can be drawn.
  for (int s = 0; s < 24 * 3600; s += 60) {
    for (int f = FuzzyQuarterHour; f <= FuzzyPartOfDay; f++) {
      expect("letters", s, fuzzy_words(s, (WordRules) { f, true, 0 }), NULL);
      expect("letters", s, fuzzy_words(s, (WordRules) { f, false, 0 }), NULL);
    }
    expect("letters", s, exact_words(s / 3600, s / 60 % 60, false), NULL);
  }
  expect("exact", at(19, 33, 0), exact_words(19, 33, false), "Exactly/7:33/PM");
  expect("exact", at(0, 5, 0), exact_words(0, 5, false), "Exactly/12:05/AM");
  expect("exact", at(19, 33, 0), exact_words(19, 33, true), "Exactly/19:33");

  printf("%d failures\n", s_failures);
  return s_failures != 0;
}
