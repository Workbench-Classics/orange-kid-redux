"""Writes src/c/pixel_font_data.h from the Orange Kid font (Typodermic, CC0).

Needs Pillow. Run from the project folder:
    python3 tools/make_font_data.py
"""
from PIL import Image, ImageDraw, ImageFont

CHARS = "\u20190123456789:-ACDEFHIJKLMNOPSTWZabcdefghiklmnoprstuvwxy\u00a9"
ROWS, BASELINE_ROW = 12, 9
CELL = 20  # screen pixels per font pixel while sampling


def pixel_size(path):
    """Finds the font size at which the capital I, 8 font pixels tall, is 8 cells tall."""
    for size in range(100, 600):
        box = ImageFont.truetype(path, size).getbbox("I", anchor="ls")
        if box[3] - box[1] >= 8 * CELL:
            return size


def glyph(font, char):
    image = Image.new("L", (CELL * 16, CELL * 16))
    base = CELL * BASELINE_ROW
    ImageDraw.Draw(image).text((CELL * 2, base), char, font=font, fill=255, anchor="ls")
    left, _, right, _ = image.getbbox()
    width = round((right - left) / CELL)
    return [
        "".join(
            "#" if image.getpixel((left + CELL * x + CELL // 2, CELL * y + CELL // 2)) > 127 else "."
            for x in range(width))
        for y in range(ROWS)
    ]


def main(font_path="tools/orange_kid.otf", out_path="src/c/pixel_font_data.h"):
    font = ImageFont.truetype(font_path, pixel_size(font_path))
    with open(out_path, "w") as out:
        out.write(f"""#pragma once
#include <stdint.h>

// Made by tools/make_font_data.py from the Orange Kid font by Typodermic (CC0).
// Each row is one byte, leftmost pixel in the top bit. Row 0 sits above the
// capitals, rows 1-8 are the capitals, and rows 9-11 hold the tails of g and y.
#define GLYPH_ROWS {ROWS}
#define BASELINE_ROW {BASELINE_ROW}

typedef struct {{
  char c;
  uint8_t width;
  uint8_t rows[GLYPH_ROWS];
}} Glyph;

static const Glyph GLYPHS[] = {{
""")
        for char in CHARS:
            rows = glyph(font, char)
            assert 0 < len(rows[0]) <= 8, char
            data = ", ".join(
                "0x%02x" % int(r.replace("#", "1").replace(".", "0").ljust(8, "0"), 2) for r in rows)
            name = {"\u2019": "\\'", "\u00a9": "@"}.get(char, char)
            note = "  // copyright sign" if name == "@" else ""
            out.write("  { '%s', %d, { %s } },%s\n" % (name, len(rows[0]), data, note))
        out.write("};\n")


if __name__ == "__main__":
    main()
