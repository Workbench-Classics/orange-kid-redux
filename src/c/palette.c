#include "palette.h"
#include "settings.h"

static Palette s_palette;

const Palette *palette_get(void) { return &s_palette; }

#ifdef PBL_COLOR
// Named after the game's window flavors: light line, then the shade beside it.
static const uint8_t BORDERS[][2] = {
  [FlavorPlain]      = { GColorWhiteARGB8, GColorLightGrayARGB8 },
  [FlavorMint]       = { GColorMintGreenARGB8, GColorMayGreenARGB8 },
  [FlavorStrawberry] = { GColorMelonARGB8, GColorSunsetOrangeARGB8 },
  [FlavorBanana]     = { GColorPastelYellowARGB8, GColorChromeYellowARGB8 },
  [FlavorPeanut]     = { GColorRajahARGB8, GColorWindsorTanARGB8 },
  [FlavorBlueberry]  = { GColorPictonBlueARGB8, GColorBlueMoonARGB8 },
};
#endif

static GColor visible_on(GColor background, GColor color, GColor fallback) {
  return gcolor_equal(color, background) ? fallback : color;
}

bool palette_update(int hour) {
  const Settings *settings = settings_get();
  const bool swap = settings->invert_mode == InvertAlways ||
                    (settings->invert_mode == InvertInMorning && hour < 12);
  const GColor background = swap ? settings->text_color : settings->background_color;
  const GColor text = visible_on(background, swap ? settings->background_color : settings->text_color,
                                 gcolor_legible_over(background));
#ifdef PBL_COLOR
  const Flavor flavor = settings->flavor == FlavorCustom ? FlavorPlain : settings->flavor;
#endif
  Palette next = {
    .text = text,
    .background = background,
    .date = visible_on(background, settings->date_color, text),
#ifdef PBL_COLOR
    .border = visible_on(background, (GColor) { .argb = BORDERS[flavor][0] }, text),
    .border_shade = { .argb = BORDERS[flavor][1] },
#else
    .border = text,
    .border_shade = background,
#endif
  };
#ifdef PBL_COLOR
  // Either custom color may match the background, but not both.
  if (settings->flavor == FlavorCustom) {
    next.border_shade = settings->border_shade_color;
    next.border = gcolor_equal(next.border_shade, background)
      ? visible_on(background, settings->border_color, text) : settings->border_color;
  }
#endif
  if (memcmp(&next, &s_palette, sizeof(next)) == 0) return false;
  s_palette = next;
  return true;
}
