#include "text_window.h"
#include "palette.h"

void fill_units(GContext *ctx, GRect rect, int x, int y, int w, int h, int unit) {
  graphics_fill_rect(ctx, GRect(rect.origin.x + x * unit, rect.origin.y + y * unit,
                                w * unit, h * unit), 0, GCornerNone);
}

void text_window_draw(GContext *ctx, GRect rect) {
  const int u = WINDOW_UNIT, w = rect.size.w / u, h = rect.size.h / u;
  for (int ring = 0; ring < 3; ring++) {
    graphics_context_set_fill_color(ctx, ring == 1 ? palette_get()->border
                                                   : palette_get()->border_shade);
    fill_units(ctx, rect, 3, ring, w - 6, 1, u);
    fill_units(ctx, rect, 3, h - 1 - ring, w - 6, 1, u);
    fill_units(ctx, rect, ring, 3, 1, h - 6, u);
    fill_units(ctx, rect, w - 1 - ring, 3, 1, h - 6, u);
  }
  // Stepped corners, as (x, y, light) from each corner.
  static const uint8_t CORNER[][3] = { { 1, 1, 0 }, { 2, 1, 0 }, { 1, 2, 0 }, { 2, 2, 1 }, { 3, 3, 0 } };
  for (unsigned i = 0; i < ARRAY_LENGTH(CORNER); i++) {
    const int x = CORNER[i][0], y = CORNER[i][1];
    graphics_context_set_fill_color(ctx, CORNER[i][2] ? palette_get()->border
                                                      : palette_get()->border_shade);
    fill_units(ctx, rect, x, y, 1, 1, u);
    fill_units(ctx, rect, w - 1 - x, y, 1, 1, u);
    fill_units(ctx, rect, x, h - 1 - y, 1, 1, u);
    fill_units(ctx, rect, w - 1 - x, h - 1 - y, 1, 1, u);
  }
}
