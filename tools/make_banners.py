"""Draws the store's icons, and its 720x320 banner for each watch, from the images in store/.

Needs Pillow. Run from the project folder, after tools/record_store_images.py:
    python3 tools/make_banners.py
"""
from PIL import Image, ImageDraw, ImageFont
from make_font_data import ROWS, glyph, pixel_size

SIZE = (720, 320)
ORANGE, BLACK, WHITE, CASE = (255, 85, 0), (0, 0, 0), (255, 255, 255), (40, 40, 40)
FONT_PATH = "tools/orange_kid.otf"
FONT = ImageFont.truetype(FONT_PATH, pixel_size(FONT_PATH))
MARGIN, GAP = 24, 16
ROUND = ("chalk", "gabbro")
COLOR = ("basalt", "chalk", "emery", "gabbro")
TALL = (("Orange", BLACK), ("Kid", BLACK), ("Redux", WHITE))
WIDE = (("Orange Kid", BLACK), ("Redux", WHITE))


def write(banner, text, x, y, pitch, color):
    """Draws text with font pixels of `pitch` screen pixels. Returns its width."""
    start = x
    draw = ImageDraw.Draw(banner)
    for char in text:
        if char == " ":
            x += 2 * pitch
            continue
        rows = glyph(FONT, char)
        for r, row in enumerate(rows):
            for c, dot in enumerate(row):
                if dot == "#":
                    left, top = x + c * pitch, y + r * pitch
                    draw.rectangle((left, top, left + pitch - 1, top + pitch - 1), fill=color)
        x += (len(rows[0]) + 1) * pitch
    return x - pitch - start


def smooth(size, is_round, radius):
    """A mask with smooth edges."""
    big = Image.new("L", (size[0] * 4, size[1] * 4))
    box = (0, 0, big.width - 1, big.height - 1)
    if is_round:
        ImageDraw.Draw(big).ellipse(box, fill=255)
    else:
        ImageDraw.Draw(big).rounded_rectangle(box, radius * 4, fill=255)
    return big.resize(size, Image.LANCZOS)


def last_frame(path):
    image = Image.open(path)
    image.seek(getattr(image, "n_frames", 1) - 1)
    return image.convert("RGB")


def make(watch):
    names = ["2_dialogue.gif", "3_military.png" if watch in COLOR else "4_ish.png"]
    lines, pitch, case = TALL, 7, 12
    if watch == "emery":
        pitch, case = 6, 9
    if watch == "gabbro":  # so large that only one fits
        names, lines, pitch = names[1:], WIDE, 8
    screens = [last_frame(f"store/{watch}_{name}") for name in names]

    banner = Image.new("RGB", SIZE, ORANGE)
    step, tag = 11 * pitch, 3
    height = len(lines) * step + 12 + ROWS * tag
    y = (SIZE[1] - height) // 2
    title = 0
    for text, color in lines:
        title = max(title, write(banner, text, MARGIN, y, pitch, color))
        y += step
    write(banner, "Time, roughly.", MARGIN, y + 12, tag, BLACK)

    # Centre the watches in the space beside the name.
    left = MARGIN + title
    width = sum(s.width + 2 * case for s in screens) + GAP * (len(screens) - 1)
    x = left + (SIZE[0] - left - width) // 2
    assert x - left >= 12, (watch, x - left)
    for screen in screens:
        outside = (screen.width + 2 * case, screen.height + 2 * case)
        top = (SIZE[1] - outside[1]) // 2
        is_round = watch in ROUND
        banner.paste(CASE, (x, top), smooth(outside, is_round, case + 8))
        inside = smooth(screen.size, True, 0) if is_round else None
        banner.paste(screen, (x + case, top + case), inside)
        x += outside[0] + GAP
    banner.save(f"store/{watch}_banner.png", optimize=True)


def make_icon(size, pitch):
    """The O and K of the watch's menu icon, in the banner's colors."""
    art = Image.open("resources/images/menu_icon.png").convert("L")
    left, top, right, bottom = art.getbbox()
    split = next(x for x in range(left, right) if not art.crop((x, top, x + 1, bottom)).getbbox())
    icon = Image.new("RGB", (size, size), ORANGE)
    draw = ImageDraw.Draw(icon)
    x0, y0 = (size - (right - left) * pitch) // 2, (size - (bottom - top) * pitch) // 2
    for y in range(top, bottom):
        for x in range(left, right):
            if art.getpixel((x, y)):
                dot_x, dot_y = x0 + (x - left) * pitch, y0 + (y - top) * pitch
                draw.rectangle((dot_x, dot_y, dot_x + pitch - 1, dot_y + pitch - 1),
                               fill=BLACK if x < split else WHITE)
    icon.save(f"store/icon_{size}.png", optimize=True)


if __name__ == "__main__":
    make_icon(80, 3)
    make_icon(144, 5)
    for name in ("aplite", "basalt", "chalk", "diorite", "flint", "emery", "gabbro"):
        make(name)
