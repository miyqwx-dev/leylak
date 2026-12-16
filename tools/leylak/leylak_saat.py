"""kilit ekrani saatlerinin rakamlarini ve onizlemelerini cizer (tek renk, saydamlik olarak)."""
import math, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

here = Path(__file__).resolve().parent
root = here.parent / "LeylakLauncher"
out = root / "assets/romfs/leylak"
out.mkdir(parents=True, exist_ok=True)
INK = 270          # the height of a digit
PAD = 14
CELL_H = INK + PAD * 2
COLS = 4

# id, name, the axes of a variable font
FACES = [
    ("metro", "Metro", None), ("inflate", "Şişme", None),
    ("manrope", "Manrope", {"Weight": 700}), ("oxanium", "Oxanium", {"Weight": 600}), ("bodonimoda", "Bodoni", {"Weight": 600}),
    ("doto", "Doto", {"Weight": 900, "ROND": 100}), ("caveat", "Caveat", {"Weight": 600}), ("courierprime", "Courier Prime", None),
    ("syne", "Syne", {"Weight": 700}), ("bricolagegrotesque", "Bricolage", {"Weight": 700}), ("synemono", "Syne Mono", None),
    ("majormonodisplay", "Major Mono", None), ("spacemono", "Space Mono", None), ("fjallaone", "Fjalla", None),
    ("grandstander", "Grandstander", {"Weight": 700}), ("bevan", "Bevan", None), ("gasoekone", "Gasoek", None),
    ("blackopsone", "Black Ops", None), ("sairastencilone", "Saira Stencil", None), ("monofett", "Monofett", None),
    ("vt323", "VT323", None), ("micro5", "Micro 5", None), ("jersey20", "Jersey 20", None), ("handjet", "Handjet", {"Weight": 600}),
    ("rubikbubbles", "Rubik Bubbles", None), ("rubikvinyl", "Rubik Vinyl", None), ("rubikiso", "Rubik Iso", None),
    ("rubikglitch", "Rubik Glitch", None), ("rubikwetpaint", "Rubik Wet Paint", None), ("rubikdoodleshadow", "Rubik Doodle", None),
    ("rubikbeastly", "Rubik Beastly", None), ("rubikscribble", "Rubik Scribble", None), ("rubikmarkerhatch", "Rubik Hatch", None),
    ("rubikgemstones", "Rubik Gemstones", None), ("rubikmoonrocks", "Rubik Moonrocks", None), ("rubikspraypaint", "Rubik Spray", None),
]


def load(face, axes, size):
    font = ImageFont.truetype(str(here / f"saat/font/{face}.ttf"), size)
    if axes:
        values = []
        try:
            found = font.get_variation_axes()
        except OSError:
            print(face, "has one weight")
            return font
        for a in found:
            name = a["name"].decode() if isinstance(a["name"], bytes) else a["name"]
            v = next((v for k, v in axes.items() if k.lower() in name.lower()), a["default"])
            values.append(min(max(v, a["minimum"]), a["maximum"]))
        font.set_variation_by_axes(values)
    return font


def from_font(face, axes):
    """the ten digits and the colon, on one line."""
    probe = load(face, axes, 400)
    top = min(probe.getbbox(c, anchor="ls")[1] for c in "0123456789")
    low = max(probe.getbbox(c, anchor="ls")[3] for c in "0123456789")
    size = max(8, round(400 * INK / (low - top)))
    font = load(face, axes, size)
    top = min(font.getbbox(c, anchor="ls")[1] for c in "0123456789")
    glyphs = []
    for c in "0123456789:":
        l, t, r, b = font.getbbox(c, anchor="ls")
        im = Image.new("L", (r - l, CELL_H), 0)
        ImageDraw.Draw(im).text((-l, PAD - top), c, font=font, fill=255, anchor="ls")
        glyphs.append(im)
    return glyphs


# ---- the two that are drawn here. a digit is lines and arcs in a box of 100 x 160.
def arc(cx, cy, rx, ry, a, b, n=48):
    return [(cx + rx * math.cos(math.radians(a + (b - a) * i / n)), cy + ry * math.sin(math.radians(a + (b - a) * i / n))) for i in range(n + 1)]


DIGITS = {
    "0": [arc(50, 50, 50, 50, 180, 360) + arc(50, 110, 50, 50, 0, 180) + [(0, 50)]],
    "1": [[(14, 34), (54, 0), (54, 160)]],
    "2": [arc(50, 50, 50, 50, 180, 395) + [(0, 160), (100, 160)]],
    "3": [arc(50, 41, 44, 41, 195, 450) + arc(50, 118, 50, 42, -90, 165)],
    "4": [[(78, 160), (78, 0), (0, 112), (100, 112)]],
    "5": [[(92, 0), (14, 0), (6, 74)] + arc(48, 108, 52, 52, 215, 510)],
    "6": [[(76, 0), (12, 78)], arc(50, 108, 50, 52, 0, 360)],
    "7": [[(0, 0), (100, 0), (34, 160)]],
    "8": [arc(50, 39, 41, 39, 0, 360), arc(50, 118, 50, 42, 0, 360)],
    "9": [[(24, 160), (88, 82)], arc(50, 52, 50, 52, 0, 360)],
    ":": [[(10, 50), (10, 50.1)], [(10, 115), (10, 115.1)]],
}


def distance(c, s, margin, width):
    """how far each pixel is from the line, in its own units."""
    w = int((width + margin * 2) * s)
    ys, xs = np.mgrid[0:CELL_H, 0:w]
    px, py = xs / s - margin, (ys - PAD) / s - margin
    best = np.full(px.shape, 1e9)
    for line in DIGITS[c]:
        for (ax, ay), (bx, by) in zip(line, line[1:]):
            dx, dy = bx - ax, by - ay
            t = np.clip(((px - ax) * dx + (py - ay) * dy) / max(dx * dx + dy * dy, 1e-9), 0, 1)
            best = np.minimum(best, np.hypot(px - ax - t * dx, py - ay - t * dy))
    return best


def drawn(kind):
    glyphs = []
    margin = {"metro": 21, "inflate": 29}[kind]
    s = INK / (160 + margin * 2)
    for c in "0123456789:":
        width = 20 if c == ":" else 72 if c == "1" else 100
        d = distance(c, s, margin, width)
        edge = lambda v: np.clip(v * s + .5, 0, 1)
        if kind == "metro":
            # three lines that run side by side.
            a = np.maximum.reduce([edge(3.4 - d), edge(3.4 - np.abs(d - 12.5)) * (d < 17)]) if c != ":" else edge(12 - d)
        else:
            # fat, with a light that makes it look full of air.
            a = edge(28 - d)
            shine = np.clip(1 - np.abs(d - 17) / 3.2, 0, 1)
            ys, xs = np.mgrid[0:d.shape[0], 0:d.shape[1]]
            gy, gx = np.gradient(d)
            shine *= np.clip((-gx - gy) * s * .9 - .35, 0, 1)
            a = a * (1 - .55 * shine)
        glyphs.append(Image.fromarray((a * 255).astype("uint8")))
    return glyphs


lines, sheet = [], []
TW, TH = 252, 120
for face, name, axes in FACES:
    glyphs = drawn(face) if face in ("metro", "inflate") else from_font(face, axes)
    cell = max(g.width for g in glyphs) + PAD * 2
    atlas = Image.new("L", (cell * COLS, CELL_H * 3), 0)
    for i, g in enumerate(glyphs):
        atlas.paste(g, (i % COLS * cell + (cell - g.width) // 2, i // COLS * CELL_H))
    atlas.save(out / f"{face}.png", optimize=True)
    widths = ", ".join(str(g.width) for g in glyphs)
    lines.append(f'    {{"{face}", "{name}", {cell}, {{{widths}}}}},')
    # the preview
    gap = 18
    seq = [glyphs[int(c)] if c != ":" else glyphs[10] for c in "10:28"]
    w = sum(g.width for g in seq) + gap * (len(seq) - 1)
    im = Image.new("L", (w, CELL_H), 0)
    x = 0
    for g in seq:
        im.paste(g, (x, 0))
        x += g.width + gap
    k = min((TW - 28) / w, (TH - 44) / CELL_H)
    im = im.resize((max(1, int(w * k)), int(CELL_H * k)), Image.LANCZOS)
    t = Image.new("L", (TW, TH), 0)
    t.paste(im, ((TW - im.width) // 2, (TH - im.height) // 2))
    sheet.append(t)
big = Image.new("L", (TW * 8, TH * math.ceil(len(sheet) / 8)), 0)
for i, t in enumerate(sheet):
    big.paste(t, (i % 8 * TW, i // 8 * TH))
big.save(out / "onizleme.png", optimize=True)
(root / "sphaira/include/ui/menus/leylak_clocks.hpp").write_text(f'''#pragma once

// made by leylak_saat.py: the digits of the clocks of the lock screen are images
// in romfs:/leylak, where the brightness is the alpha.
namespace sphaira::ui::menu::homebrew::clocks {{

struct Face {{
    const char* id;
    const char* name;
    // the width of a cell, and of the ten digits and the colon.
    int cell;
    int widths[11];
}};

constexpr int COLS = {COLS}, ROWS = 3, CELL_H = {CELL_H}, PAD = {PAD}, INK = {INK};
constexpr int THUMB_W = {TW}, THUMB_H = {TH}, THUMB_COLS = 8, THUMB_ROWS = {math.ceil(len(sheet) / 8)};

constexpr Face FACES[]{{
''' + "\n".join(lines) + '''
};

} // namespace sphaira::ui::menu::homebrew::clocks
''', encoding="utf-8", newline="\n")
print(len(FACES), sum(f.stat().st_size for f in out.iterdir()) // 1024, "KB", max(Image.open(f).size for f in out.glob("*.png")))
