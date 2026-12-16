"""Generate the baby penguin pixel-art sprites.

Draws a 32x32 sprite, then scales it up with hard pixel edges:
  ~color (Time 2 / emery, 200x228): 4x -> 128x128, transparent background
  ~bw    (Pebble 2 Duo / flint, 144x168): 3x -> 96x96, black on white

Run from the project root:
  uv run --no-project --with pillow python tools/make_penguin.py
"""
from PIL import Image, ImageDraw

GRID = 32

# Pebble palette colors (each channel must be 0, 85, 170 or 255).
NAVY = (0, 0, 85, 255)
WHITE = (255, 255, 255, 255)
ORANGE = (255, 170, 0, 255)
PINK = (255, 170, 170, 255)
CLEAR = (0, 0, 0, 0)


def px(d, points, color):
    for x, y in points:
        d.point((x, y), fill=color)


def penguin(happy, cheeks=True):
    im = Image.new("RGBA", (GRID, GRID), CLEAR)
    d = ImageDraw.Draw(im)

    # Flippers: drooping when lost, raised in a little cheer when found.
    if happy:
        d.ellipse((1, 10, 7, 19), fill=NAVY)
        d.ellipse((24, 10, 30, 19), fill=NAVY)
    else:
        d.ellipse((3, 16, 8, 27), fill=NAVY)
        d.ellipse((23, 16, 28, 27), fill=NAVY)

    # Chubby body and big round head.
    d.ellipse((5, 10, 26, 31), fill=NAVY)
    d.ellipse((5, 1, 26, 22), fill=NAVY)

    # Heart-shaped white face and round belly.
    d.ellipse((8, 5, 16, 17), fill=WHITE)
    d.ellipse((15, 5, 23, 17), fill=WHITE)
    d.ellipse((10, 9, 21, 20), fill=WHITE)
    d.ellipse((10, 18, 21, 30), fill=WHITE)

    # Feet.
    d.rectangle((9, 29, 13, 31), fill=ORANGE)
    d.rectangle((18, 29, 22, 31), fill=ORANGE)

    if happy:
        # Closed, smiling ^ ^ eyes.
        px(d, [(10, 12), (11, 11), (12, 11), (13, 12)], NAVY)
        px(d, [(18, 12), (19, 11), (20, 11), (21, 12)], NAVY)
        # Rosy cheeks.
        if cheeks:
            px(d, [(9, 14), (10, 14), (11, 14), (20, 14), (21, 14), (22, 14)], PINK)
        # Open, smiling beak.
        px(d, [(14, 13), (15, 13), (16, 13), (17, 13)], ORANGE)
        px(d, [(15, 14), (16, 14)], PINK)
        px(d, [(14, 14), (17, 14)], ORANGE)
        px(d, [(15, 15), (16, 15)], ORANGE)
    else:
        # Big, glossy, pleading eyes: two highlights each.
        d.rectangle((10, 9, 13, 13), fill=NAVY)
        d.rectangle((18, 9, 21, 13), fill=NAVY)
        px(d, [(10, 9), (13, 9), (18, 9), (21, 9)], WHITE)  # rounded corners
        px(d, [(11, 10), (19, 10), (12, 12), (20, 12)], WHITE)
        # Little cheeks and a small beak.
        px(d, [(9, 15), (10, 15), (21, 15), (22, 15)], PINK)
        px(d, [(15, 14), (16, 14)], ORANGE)
        px(d, [(15, 15), (16, 15)], ORANGE)
    return im


def to_bw(im):
    """Penguins are already black and white: navy/orange -> black, rest -> white."""
    out = Image.new("1", im.size, 1)
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = im.getpixel((x, y))
            if a and (r, g, b) in ((0, 0, 85), (255, 170, 0)):
                out.putpixel((x, y), 0)
    return out


def main():
    for name, happy in (("penguin_sad", False), ("penguin_happy", True)):
        im = penguin(happy)
        im.resize((GRID * 4, GRID * 4), Image.NEAREST).save(
            f"resources/images/{name}~color.png")
        to_bw(im).resize((GRID * 3, GRID * 3), Image.NEAREST).save(
            f"resources/images/{name}~bw.png")


# ---------- 25x25 menu icon (the SDK's maximum size for "menuIcon") ----------

ICON = 25
BLACK = (0, 0, 0, 255)


def edge_pixels(shape):
    """Pixels of a 1-bit shape that touch the outside (4-neighbour)."""
    pts = []
    for y in range(ICON):
        for x in range(ICON):
            if shape.getpixel((x, y)) and any(
                    not (0 <= x + dx < ICON and 0 <= y + dy < ICON)
                    or not shape.getpixel((x + dx, y + dy))
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                pts.append((x, y))
    return pts


def union(boxes):
    shape = Image.new("1", (ICON, ICON), 0)
    d = ImageDraw.Draw(shape)
    for box in boxes:
        d.ellipse(box, fill=1)
    return shape


def menu_icon():
    """The star penguin in miniature, as an outline: round head, chubby body,
    rounded flippers, heart-shaped face and belly line, happy face."""
    outer = union([(4, 0, 20, 16),     # head
                   (4, 7, 20, 24),     # body
                   (1, 11, 6, 21),     # left flipper
                   (18, 11, 23, 21)])  # right flipper
    inner = union([(7, 4, 12, 12), (12, 4, 17, 12),  # heart-shaped face
                   (8, 8, 16, 15),
                   (8, 13, 16, 22)])                  # belly

    im = Image.new("RGBA", (ICON, ICON), CLEAR)
    d = ImageDraw.Draw(im)
    px(d, edge_pixels(outer), BLACK)
    px(d, edge_pixels(inner), BLACK)
    # Happy ^ ^ eyes, beak and feet.
    px(d, [(8, 8), (9, 7), (10, 8)], BLACK)
    px(d, [(14, 8), (15, 7), (16, 8)], BLACK)
    px(d, [(11, 10), (12, 10), (13, 10), (12, 11)], ORANGE)
    d.rectangle((7, 23, 10, 24), fill=ORANGE)
    d.rectangle((14, 23, 17, 24), fill=ORANGE)
    return im


def menu_icon_filled():
    """Alternative: the star penguin's colors, shrunk (navy back, white face)."""
    im = Image.new("RGBA", (ICON, ICON), CLEAR)
    d = ImageDraw.Draw(im)
    for box in [(4, 0, 20, 16), (4, 7, 20, 24), (1, 11, 6, 21), (18, 11, 23, 21)]:
        d.ellipse(box, fill=NAVY)
    for box in [(7, 4, 12, 12), (12, 4, 17, 12), (8, 8, 16, 15), (8, 13, 16, 22)]:
        d.ellipse(box, fill=WHITE)
    px(d, [(8, 8), (9, 7), (10, 8)], NAVY)
    px(d, [(14, 8), (15, 7), (16, 8)], NAVY)
    px(d, [(11, 10), (12, 10), (13, 10), (12, 11)], ORANGE)
    d.rectangle((7, 23, 10, 24), fill=ORANGE)
    d.rectangle((14, 23, 17, 24), fill=ORANGE)
    return im


# Set to True to use the outline-only icon instead of the filled one.
OUTLINE_ICON = False


def save_menu_icon():
    im = menu_icon() if OUTLINE_ICON else menu_icon_filled()
    im.save("resources/images/menu_icon~color.png")
    # Black-and-white: dark colors -> black, white stays white, rest clear.
    bw = Image.new("RGBA", im.size, CLEAR)
    for y in range(ICON):
        for x in range(ICON):
            r, g, b, a = im.getpixel((x, y))
            if a:
                bw.putpixel((x, y), WHITE if (r, g, b) == (255, 255, 255) else BLACK)
    bw.save("resources/images/menu_icon~bw.png")


# ---------- Appstore icons (80x80 small, 144x144 large) ----------

ICE = (170, 255, 255, 255)  # GColorCeleste, the app's background


def save_store_icons():
    """Happy penguin on the app's icy background, scaled by whole steps."""
    # No cheeks on the store icons: small and without context, they looked
    # like whiskers. (The app and its screenshots keep them.)
    happy = penguin(True, cheeks=False)
    for size, scale in ((80, 2), (144, 4)):
        icon = Image.new("RGBA", (size, size), CLEAR)
        ImageDraw.Draw(icon).rounded_rectangle(
            (0, 0, size - 1, size - 1), radius=size // 5, fill=ICE)
        sprite = happy.resize((GRID * scale, GRID * scale), Image.NEAREST)
        offset = (size - GRID * scale) // 2
        icon.alpha_composite(sprite, (offset, offset))
        icon.save(f"store/icon_{size}x{size}.png")


if __name__ == "__main__":
    main()
    save_menu_icon()
    save_store_icons()
