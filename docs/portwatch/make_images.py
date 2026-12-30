"""Draws icon.png (256x256). Needs Pillow."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).parent
S = 3  # drawn larger, then reduced
BACK, CARD, EDGE, WORN, WHITE, GREY = "#1c1838", "#322b5c", "#0f0c20", "#ff8fc0", "#ffffff", "#c9c3e6"
# Half a T-shirt, from the collar down; the other half is its mirror. 100 wide.
HALF = [(12, -42), (30, -36), (50, -12), (34, 2), (27, -5), (27, 42)]


def font(name, size):
    return ImageFont.truetype(f"C:/Windows/Fonts/{name}", round(size * S))


def canvas(w, h):
    im = Image.new("RGB", (w * S, h * S), BACK)
    return im, ImageDraw.Draw(im)


def save(im, path):
    im.resize((im.width // S, im.height // S), Image.LANCZOS).save(path, optimize=True)


def outfit(d, x, y, size, number, worn):
    """A place of the trunk: a card, a T-shirt and its number."""
    h = size / 2
    d.rounded_rectangle([v * S for v in (x - h, y - h, x + h, y + h)], size * 0.16 * S, fill=CARD,
                        outline=WORN if worn else None, width=round(size * 0.045 * S))
    k = size * 0.0074
    pts = HALF + [(-a, b) for a, b in reversed(HALF)]
    d.polygon([((x + a * k) * S, (y + b * k) * S) for a, b in pts], fill=WORN if worn else GREY)
    d.ellipse([v * S for v in (x - 12 * k, y - 52 * k, x + 12 * k, y - 33 * k)], fill=CARD)
    d.text((x * S, (y + 8 * k) * S), str(number), font=font("ariblk.ttf", 40 * k), fill=EDGE, anchor="mm")


def icon():
    im, d = canvas(256, 256)
    outfit(d, 128, 128, 204, 3, True)
    save(im, OUT / "icon.png")


icon()
