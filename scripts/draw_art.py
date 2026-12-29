#!/usr/bin/env python3
"""Drew the first version of art/*.png, from the Arduboy's own pictures (Cyberhack/src/images
and distributable/Banner.png), coloured dark, and with a city put round them.

    python3 scripts/draw_art.py                 (only the PNGs that are missing)
    python3 scripts/draw_art.py Player_Walk     (these ones, again)
    python3 scripts/draw_art.py --force         (all of them, again)

It never overwrites a PNG that is there unless you name it or pass --force, so your own
edits are safe. Font.png and Splash_*.png are not made here: they are German Whist's and
Regicide's.
"""
import random
import re
import sys
import warnings
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import CLEAR, PAL  # noqa: E402

warnings.filterwarnings("ignore")
ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
# The Arduboy project: in this folder if it is still here, or else beside it.
ARDUBOY = ROOT if (ROOT / "Cyberhack").exists() else ROOT.parent / "Cyberhack"
OLD = ARDUBOY / "Cyberhack" / "src" / "images"
BANNER = ARDUBOY / "distributable" / "Banner.png"

BLACK, PALE, NIGHT, SHADOW, MOSS, STEEL, BLOOD, DUSK, AMBER, RUST, SLATE, DEEP, SKIN, ICE, ROSE, _ = range(16)


# --- pictures as rows of palette numbers -------------------------------------------------

def new(w, h, c=CLEAR):
    return [[c] * w for _ in range(h)]


def put(im, x, y, c):
    if 0 <= y < len(im) and 0 <= x < len(im[0]):
        im[y][x] = c


def rect(im, x, y, w, h, c):
    for j in range(y, y + h):
        for i in range(x, x + w):
            put(im, i, j, c)


def frame(im, x, y, w, h, c):
    rect(im, x, y, w, 1, c)
    rect(im, x, y + h - 1, w, 1, c)
    rect(im, x, y, 1, h, c)
    rect(im, x + w - 1, y, 1, h, c)


def paste(im, src, x, y):
    for j, row in enumerate(src):
        for i, c in enumerate(row):
            if c != CLEAR:
                put(im, x + i, y + j, c)


def sheet(frames):
    return [sum((f[y] for f in frames), []) for y in range(len(frames[0]))]


def text(im, x, y, s, c, down=False):
    """The Arduboy's 3 x 5 font. down: one letter under another."""
    glyphs = font35()
    for ch in s:
        if ch in glyphs:
            for i, col in enumerate(glyphs[ch]):
                for j in range(6):
                    if col >> j & 1:
                        put(im, x + i, y + j, c)
        if down:
            y += 7
        else:
            x += 4


def font35():
    src = (ARDUBOY / "Cyberhack/src/fonts/Font3x5.cpp").read_text()
    body = re.search(r"font_images\[\] = \{\s*3, 8,(.*?)\};", src, re.S)[1]
    v = [int(b, 16) for b in re.findall(r"0[xX]([0-9A-Fa-f]{2})", re.sub(r"//[^\n]*", "", body))]
    return {ch: v[i * 3:i * 3 + 3] for i, ch in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!")}


# --- the Arduboy's pictures: '#' lit, 'o' black, '.' see-through --------------------------------

def old(file, name, mask=False):
    src = (OLD / file).read_text()
    body = re.search(r"\b" + name + r"\[\]\s*=\s*\{(.*?)\};", src, re.S)[1].split("#else")[0]
    body = re.sub(r"//[^\n]*|#\w+[^\n]*", "", body)
    v = [int(x, 0) for x in re.findall(r"0[xX][0-9a-fA-F]+|\d+", body)]
    w, h, b = v[0], v[1], v[2:]
    pages, k = (h + 7) // 8, 2 if mask else 1
    out = []
    for f in range(len(b) // (w * pages * k)):
        g = []
        for y in range(h):
            row = []
            for x in range(w):
                i = (f * w * pages + (y // 8) * w + x) * k
                lit = b[i] >> (y % 8) & 1
                solid = not mask or b[i + 1] >> (y % 8) & 1
                row.append("#" if lit else "o" if solid else ".")
            g.append(row)
        out.append(g)
    return out


def edge(g, x, y):
    """Whether a black pixel is part of the outline: next to something see-through."""
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        i, j = x + dx, y + dy
        if not (0 <= j < len(g) and 0 <= i < len(g[0])) or g[j][i] == ".":
            return True
    return False


def person(g, zones):
    """Colours somebody. zones: (from row, from column, lit, black inside), the last that fits wins."""
    im = new(len(g[0]), len(g))
    for y, row in enumerate(g):
        for x, p in enumerate(row):
            if p == ".":
                continue
            lit = fill = BLACK
            for zy, zx, a, b in zones:
                if y >= zy and x >= zx:
                    lit, fill = a, b
            im[y][x] = lit if p == "#" else BLACK if edge(g, x, y) else fill
    return im


def walking(head, body, zones):
    frames = []
    for i in range(4):
        dy = 1 if i == 1 else 0
        g = [["."] * 14 for _ in range(17)]
        for y in range(9):
            for x in range(12):
                if head[y][x] != ".":
                    g[y + dy][x + 1] = head[y][x]
        for y in range(8):
            for x in range(14):
                if body[4 + i][y][x] != ".":
                    g[y + 9][x] = body[4 + i][y][x]
        frames.append(person(g, [(zy + (dy if zy < 9 else 0), zx, a, b) for zy, zx, a, b in zones]))
    return frames


HERO = [(0, 0, STEEL, NIGHT), (5, 5, SKIN, BLACK), (7, 3, SKIN, RUST), (9, 0, RUST, DUSK), (13, 0, SLATE, NIGHT), (15, 0, STEEL, NIGHT)]
COP = [(0, 0, ICE, DEEP), (5, 5, BLOOD, DEEP), (6, 0, ICE, DEEP), (6, 5, SKIN, BLACK), (7, 3, SKIN, RUST), (9, 0, STEEL, DEEP), (13, 0, SLATE, NIGHT), (15, 0, STEEL, NIGHT)]


def player_walk():
    return sheet(walking(old("Player.h", "Player_Head", True)[1], old("Common.h", "Common", True), HERO))


def guard_walk():
    return sheet(walking(old("Guard.h", "Guard_Head", True)[1], old("Common.h", "Common", True), COP))


def player_crouch():
    g = old("Player.h", "Player_Crouch", True)[1][:17]
    return person(g, [(0, 0, STEEL, NIGHT), (7, 0, SKIN, BLACK), (7, 9, STEEL, NIGHT), (11, 0, RUST, DUSK), (14, 0, SLATE, NIGHT), (16, 0, STEEL, NIGHT)])


def player_hidden():
    g = old("Player.h", "Player_Hidden")[0]
    return [[(PALE if y == 6 else ICE) if p == "#" else CLEAR for p in row] for y, row in enumerate(g)]


def guard_lookup():
    g = old("Guard.h", "Guard_LookUp", True)[1][:17]
    return person(g, [(0, 0, STEEL, DEEP), (4, 0, SKIN, BLACK), (4, 9, STEEL, DEEP), (11, 0, ICE, DEEP), (14, 0, SLATE, NIGHT), (16, 0, STEEL, NIGHT)])


def two(file, name, lit, mask=True, size=None):
    g = old(file, name, mask)[0]
    if size:
        g = [row[:size[0]] for row in g[:size[1]]]
    return [[lit if p == "#" else BLACK if p == "o" and mask else CLEAR for p in row] for row in g]


def flashlight():
    frames = []
    for g in old("Guard.h", "Guard_Flashlight")[2:]:
        frames.append([[(PALE if x < 4 else AMBER) if p == "#" else CLEAR for x, p in enumerate(row)] for row in g])
    return sheet(frames)


def reticle():
    g = old("Player.h", "Reticle", True)[0][:13]
    return [[(BLOOD if 5 <= x <= 9 and 4 <= y <= 8 else ICE) if p == "#" else BLACK if p == "o" else CLEAR
             for x, p in enumerate(row)] for y, row in enumerate(g)]


# --- the street ----------------------------------------------------------------------------------

def windows(im, x, y, w, h, rnd, lit, dark, sx=4, sy=5, ww=2, wh=3, chance=0.14):
    for j in range(y, y + h - wh + 1, sy):
        for i in range(x, x + w - ww + 1, sx):
            c = rnd.choice(lit) if rnd.random() < chance else dark
            if c is not None:
                rect(im, i, j, ww, wh, c)


def coloured(g, zones, off=BLACK):
    """zones: (x0, y0, x1, y1, lit, black), the last that fits wins."""
    im = new(len(g[0]), len(g))
    for y, row in enumerate(g):
        for x, p in enumerate(row):
            if p == ".":
                continue
            lit, dark = STEEL, off
            for x0, y0, x1, y1, a, b in zones:
                if x0 <= x < x1 and y0 <= y < y1:
                    lit, dark = a, b
            im[y][x] = lit if p == "#" else dark
    return im


SHOP = [(0, 0, 12, 20, RUST, NIGHT), (10, 0, 12, 20, ICE, NIGHT)]


def building_low():
    """59 x 54: the Arduboy's shop, with a noodle bar's roof."""
    rnd = random.Random(4)
    im = new(59, 54)
    base = 20                                           # the Arduboy's top (y = 18) is here
    # Its roof: a tank, a dish, pipes.
    rect(im, 6, 6, 13, 12, DEEP); rect(im, 6, 6, 13, 1, STEEL); rect(im, 6, 6, 2, 12, SLATE); rect(im, 6, 11, 13, 1, NIGHT)
    rect(im, 8, 18, 1, 3, STEEL); rect(im, 16, 18, 1, 3, STEEL)
    rect(im, 48, 4, 1, 17, STEEL); rect(im, 45, 7, 7, 1, STEEL); rect(im, 46, 10, 5, 1, DEEP); put(im, 48, 3, BLOOD)
    paste(im, coloured(old("Buildings.h", "Building_Roof")[0], [(0, 0, 99, 9, RUST, DEEP)]), 8, base)
    rect(im, 0, base + 4, 59, 3, BLACK); rect(im, 1, base + 5, 57, 1, ROSE)
    rect(im, 3, base + 7, 20, 27, DEEP); rect(im, 3, base + 7, 1, 27, SLATE); rect(im, 22, base + 7, 1, 27, NIGHT)
    for y in range(base + 10, base + 33, 4):
        rect(im, 4, y, 18, 1, NIGHT)
    rect(im, 23, base + 7, 34, 27, NIGHT); rect(im, 23, base + 7, 33, 1, ICE); rect(im, 56, base + 7, 1, 27, ICE)
    # An awning over the window.
    for x in range(24, 56):
        rect(im, x, base + 8, 1, 5, DUSK if (x // 4) % 2 else DEEP)
    rect(im, 24, base + 13, 32, 1, BLACK)
    paste(im, coloured(old("Buildings.h", "Building_DarkSide_00")[0], SHOP), 25, base + 14)
    paste(im, coloured(old("Buildings.h", "Building_DarkSide_01")[0], [(0, 0, 17, 20, ICE, NIGHT)]), 39, base + 14)
    for x, y, w, c in ((45, 17, 7, RUST), (45, 21, 5, ROSE), (47, 25, 6, MOSS)):     # goods on the shelves
        rect(im, x, base + y, w, 2, c)
    rect(im, 6, base + 9, 13, 5, BLACK)
    paste(im, coloured(old("Buildings.h", "Building_Sign_01")[0][:6], [(0, 0, 13, 6, AMBER, BLACK)]), 6, base + 9)
    return im


def building_med():
    """41 x 74: the Arduboy's, with four more floors."""
    rnd = random.Random(11)
    im = new(41, 74)
    base = 40
    rect(im, 4, 6, 33, 35, DEEP); rect(im, 4, 6, 33, 1, ICE); rect(im, 4, 6, 1, 35, SLATE); rect(im, 26, 7, 11, 34, NIGHT); rect(im, 36, 7, 1, 34, DUSK)
    rect(im, 8, 1, 9, 5, DEEP); rect(im, 8, 1, 9, 1, STEEL); rect(im, 30, 0, 1, 6, STEEL); put(im, 30, 0, BLOOD)
    windows(im, 7, 10, 18, 27, rnd, [AMBER, RUST, ICE], NIGHT, 5, 7, 3, 4)
    windows(im, 28, 10, 8, 27, rnd, [ROSE, AMBER], None, 4, 7, 2, 4)
    g = [row[:] for row in old("Buildings.h", "Building_Med", True)[0]]
    zones = [(0, 0, 41, 48, STEEL, NIGHT), (0, 0, 24, 9, RUST, BLACK), (24, 0, 41, 9, ROSE, BLACK), (0, 9, 41, 12, ICE, BLACK),
             (3, 12, 23, 48, DEEP, BLACK), (6, 15, 18, 22, AMBER, BLACK), (3, 23, 21, 27, SLATE, NIGHT), (21, 12, 41, 28, MOSS, NIGHT),
             (24, 28, 36, 48, RUST, NIGHT), (36, 12, 41, 48, ICE, NIGHT)]
    paste(im, coloured(g, zones)[:34], 0, base)
    return im


def building_tall():
    """46 x 90: a corporation's tower."""
    rnd = random.Random(23)
    im = new(46, 90)
    rect(im, 0, 0, 46, 90, BLACK)
    rect(im, 1, 0, 23, 90, DEEP); rect(im, 1, 0, 1, 90, STEEL); rect(im, 23, 0, 1, 90, NIGHT)
    rect(im, 26, 0, 19, 90, NIGHT); rect(im, 25, 0, 1, 90, ICE); rect(im, 45, 0, 1, 90, DUSK)
    windows(im, 4, 2, 19, 46, rnd, [ICE, AMBER, SLATE], NIGHT, 5, 6, 3, 3, 0.18)
    windows(im, 28, 2, 16, 74, rnd, [AMBER, ROSE, RUST], None, 4, 6, 2, 3, 0.12)
    rect(im, 1, 48, 23, 2, ICE)
    sign = old("Buildings.h", "Building_Sign_00")[0][:7]
    rect(im, 2, 55, 21, 11, BLACK); frame(im, 2, 55, 21, 11, ROSE)
    paste(im, [[AMBER if 0 < x < 16 and p == "o" else CLEAR for x, p in enumerate(row)] for row in sign], 4, 57)
    rect(im, 26, 78, 19, 12, BLACK); rect(im, 26, 77, 19, 1, ICE)
    for x in range(28, 45, 4):
        rect(im, x, 80, 2, 10, SLATE)
    return im


def building_door():
    frames = []
    for g in old("Buildings.h", "Building_Door"):
        im = new(16, 19, BLACK)
        for y in range(19):
            for x in range(16):
                p = g[y][x]
                if x in (1, 13):
                    im[y][x] = ICE
                elif 3 <= x <= 11 and y < 18:
                    im[y][x] = (STEEL if p == "#" else DEEP) if p == "#" or any(g[y][k] == "#" for k in range(3, x + 1)) and any(g[y][k] == "#" for k in range(x, 12)) and frames == [] else (DUSK if (x + y) % 2 else SHADOW)
        rect(im, 3, 17, 9, 1, RUST)
        rect(im, 15, 0, 1, 19, DEEP)
        frames.append(im)
    return sheet(frames)


def neon(word, c):
    """A sign that hangs down a wall. The game darkens it when it flickers."""
    im = new(9, len(word) * 7 + 4, NIGHT)
    frame(im, 0, 0, 9, len(im), c)
    text(im, 3, 3, word, c, True)
    return im


def lightpole():
    im = new(20, 40)
    top = old("Buildings.h", "LightPole_Top", True)[0]
    for y in range(8):
        for x in range(20):
            p = top[y][x]
            if p != ".":
                im[y][x] = (PALE if 10 <= x <= 17 and y == 4 else STEEL) if p == "#" else BLACK
    for y in range(8, 40):
        for x, c in enumerate((BLACK, STEEL, DEEP, BLACK, SLATE, BLACK)):
            im[y][x] = c
    rect(im, 1, 26, 4, 5, DEEP); put(im, 2, 28, MOSS)
    return im


def lamp_light():
    """The light under a lamp: every other row, then every third, so the street shows through."""
    im = new(30, 35)
    for y in range(35):
        half = 4 + y * 11 // 34
        if y % 2 == 0 if y < 16 else y % 3 == 0:
            rect(im, 15 - half, y, half * 2, 1, AMBER if y < 9 else RUST)
    return im


def footpath():
    im = new(32, 11, BLACK)
    rect(im, 0, 0, 32, 1, STEEL); rect(im, 0, 1, 32, 4, DEEP); rect(im, 0, 1, 32, 1, SLATE)
    rect(im, 0, 1, 1, 4, NIGHT); rect(im, 16, 1, 1, 4, NIGHT)
    for x in (6, 7, 21, 27):
        put(im, x, 3, NIGHT)
    rect(im, 0, 6, 32, 2, DEEP); rect(im, 0, 8, 32, 3, NIGHT); rect(im, 0, 6, 32, 1, DUSK)
    return im


def terminal():
    g = old("Buildings.h", "Terminal")[0]
    im = coloured(g, [(0, 0, 13, 16, STEEL, BLACK), (2, 2, 6, 9, STEEL, MOSS), (2, 9, 6, 15, STEEL, DEEP), (6, 2, 11, 15, ICE, NIGHT), (11, 0, 13, 16, STEEL, BLACK)])
    put(im, 3, 11, BLOOD)
    return im


def flying_car():
    rows = ["......cccccc........", "....ccbbbbbbccc.....", "r.ssssbbbbbbsssssss.", "rssssssssssssssssswy", "rnnsssssssssssssnnn.", "..oo.........oo....."]
    key = dict(c=STEEL, b=NIGHT, s=DEEP, r=BLOOD, w=AMBER, y=AMBER, n=NIGHT, o=SLATE)
    return [[key.get(ch, CLEAR) for ch in r] for r in rows]


def moon():
    im = new(30, 30)
    for y in range(30):
        for x in range(30):
            d = (x - 14.5) ** 2 + (y - 14.5) ** 2
            if d < 14.8 ** 2:
                im[y][x] = STEEL if (x - 11) ** 2 + (y - 12) ** 2 < 13.5 ** 2 else SLATE
    for cx, cy, size in ((10, 9, 9), (18, 12, 7), (13, 20, 6), (21, 6, 4)):              # its seas
        for y in range(cy - 4, cy + 5):
            for x in range(cx - 4, cx + 5):
                if (x - cx) ** 2 + (y - cy) ** 2 < size and im[y][x] != CLEAR:
                    im[y][x] = SLATE
    for y, x0, x1 in ((16, 0, 22), (17, 4, 30), (21, 10, 30), (22, 0, 18), (26, 0, 30)):    # cloud
        rect(im, x0, y, x1 - x0, 1, NIGHT)
    return im


def city(w, h, seed, body, rim, lit, dark, chance):
    """A skyline that repeats: its towers wrap round from right to left."""
    rnd = random.Random(seed)
    im = new(w, h)
    x = 0
    while x < w:
        bw = rnd.randint(9, 19)
        top = rnd.randint(0, h * 5 // 8)
        for i in range(x, x + bw):
            rect(im, i % w, top, 1, h - top, body)
        for i in range(x, x + bw):
            put(im, i % w, top, rim)
        for j in range(top, h):
            put(im, x % w, j, rim if j < top + 9 else body)
        if rnd.random() < 0.5 and top > 5:
            rect(im, (x + bw // 2) % w, top - 5, 1, 5, rim); put(im, (x + bw // 2) % w, top - 5, BLOOD)
        for j in range(top + 4, h - 3, 5):
            for i in range(x + 3, x + bw - 2, 4):
                if rnd.random() < chance:
                    rect(im, i % w, j, 2 if i % w < w - 1 else 1, 2, rnd.choice(lit))
                elif dark is not None:
                    rect(im, i % w, j, 1, 2, dark)
        x += bw + rnd.randint(-2, 3)
    return im


# --- the map --------------------------------------------------------------------------------------

def tower(im, cx, base, half, height, colours, rnd, chance=0.5):
    """A block, seen from above a corner. (cx, base) is its nearest corner, on the ground."""
    left, right, top, lit = colours
    for i in range(-half, half):
        x, k = cx + i, -i - 1 if i < 0 else i               # k: columns from the near corner
        ground = base - k // 2
        for y in range(ground - height, ground + 1):
            put(im, x, y, left if i < 0 else right)
        for y in range(base - height - (half - 1) + k // 2, ground - height + 1):
            put(im, x, y, top)
        if k % 3 == 2 and k < half - 1:
            for y in range(ground - height + 3, ground - 1, 4):
                if rnd.random() < chance:
                    c = rnd.choice(lit)
                    put(im, x, y, c); put(im, x, y + 1, c)


GLASS = (SLATE, DEEP, STEEL, [AMBER, NIGHT, NIGHT])
CORP = (DUSK, NIGHT, ROSE, [AMBER, BLACK, BLOOD])
HOMES = (DEEP, NIGHT, SLATE, [AMBER, NIGHT])
SHACK = (RUST, DUSK, ROSE, [BLACK, AMBER])
GREY = (SLATE, SHADOW, STEEL, [AMBER, RUST])


def district(w, h, seed, blocks):
    rnd = random.Random(seed)
    im = new(w, h)
    for cx, base, half, height, colours in sorted(blocks, key=lambda b: b[1]):
        tower(im, cx, base, half, height, colours, rnd)
    return im


def district_commercial():
    im = district(54, 66, 5, [(26, 38, 8, 26, GLASS), (12, 46, 7, 22, CORP), (40, 46, 7, 20, CORP), (27, 54, 9, 28, CORP), (9, 58, 6, 10, GLASS), (44, 58, 7, 13, GLASS), (27, 65, 7, 9, GREY)])
    rect(im, 26, 0, 1, 4, STEEL); put(im, 26, 0, BLOOD)
    return im


def district_safehouse():
    return district(42, 60, 8, [(12, 24, 6, 9, HOMES), (29, 20, 6, 12, HOMES), (21, 34, 7, 11, GREY), (8, 42, 6, 9, HOMES), (34, 40, 6, 14, HOMES), (22, 52, 7, 13, HOMES), (35, 58, 5, 8, GREY), (8, 58, 5, 7, HOMES)])


def district_slums():
    return district(62, 46, 9, [(14, 18, 6, 7, SHACK), (31, 15, 5, 8, GREY), (47, 19, 6, 9, SHACK), (8, 30, 5, 6, SHACK), (24, 29, 7, 9, SHACK), (39, 30, 5, 5, GREY), (54, 32, 6, 8, SHACK), (17, 42, 6, 7, GREY), (34, 44, 7, 10, SHACK), (49, 44, 5, 6, SHACK)])


def map_arrow():
    rows = ["yyyyyyyyyyy", "kyyyyyyyyyk", ".kyyyyyyyk.", "..kyyyyyk..", "...kyyyk...", "....kyk....", ".....k....."]
    return [[dict(y=AMBER, k=BLACK).get(ch, CLEAR) for ch in r] for r in rows]


def pointer():
    rows = ["y....", "yy...", "yyy..", "yyyy.", "yyy..", "yy...", "y...."]
    return [[AMBER if ch == "y" else CLEAR for ch in r] for r in rows]


# --- faces ---------------------------------------------------------------------------------------------

def double(g):
    """Twice the size, its corners rounded (Scale2x)."""
    h, w = len(g), len(g[0])
    at = lambda x, y: g[min(max(y, 0), h - 1)][min(max(x, 0), w - 1)]
    out = [[None] * (w * 2) for _ in range(h * 2)]
    for y in range(h):
        for x in range(w):
            p, a, b, c, d = at(x, y), at(x, y - 1), at(x + 1, y), at(x - 1, y), at(x, y + 1)
            out[y * 2][x * 2] = a if c == a and c != d and a != b else p
            out[y * 2][x * 2 + 1] = b if a == b and a != c and b != d else p
            out[y * 2 + 1][x * 2] = c if d == c and d != b and c != a else p
            out[y * 2 + 1][x * 2 + 1] = d if b == d and b != a and d != c else p
    return out


def flood(g, starts, want):
    seen, todo = set(), list(starts)
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= y < len(g) and 0 <= x < len(g[0])) or g[y][x] != want:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen


def hero_face(talking):
    g = [row[:] for row in old("Maps.h", "Portrait_00")[0]]
    if talking:
        for y, row in enumerate(old("Maps.h", "Portrait_01")[0]):
            g[17 + y][11:21] = row
    g = double(g)
    h, w = len(g), len(g[0])
    back = flood(g, [(0, y) for y in range(h)] + [(w - 1, y) for y in range(h)] + [(x, h - 1) for x in range(w)], "#")
    im = new(w, h)
    for y in range(h):
        for x in range(w):
            if (x, y) in back:
                im[y][x] = SHADOW if y < 40 else DEEP
                if y % 4 == 3:
                    im[y][x] = NIGHT
            elif g[y][x] == "#":
                im[y][x] = SKIN
                if y >= 52:
                    im[y][x] = RUST if not 24 <= x <= 46 else SKIN
            else:
                im[y][x] = BLACK
    dark = lambda x, y: 0 <= x < w and 0 <= y < h and (x, y) not in back and g[y][x] == "o"
    for y in range(h):
        for x in range(w):
            if im[y][x] == SKIN:
                if dark(x - 1, y):      # the shaded side
                    im[y][x] = RUST
                elif x > 44 and dark(x + 1, y):
                    im[y][x] = AMBER
            elif im[y][x] == BLACK:
                if (x - 1, y) in back or (x, y - 1) in back:                # neon on the hair and the coat
                    im[y][x] = BLOOD
                elif (x + 1, y) in back:
                    im[y][x] = ICE
    return im


def terry_face(talking):
    g = [row[:] for row in old("Maps.h", "MapMenu_Face_00")[0]]
    if talking:
        for y, row in enumerate(old("Maps.h", "MapMenu_Face_01")[0]):
            g[17 + y][11:13] = row[:2]
        for x in range(12, 15):
            g[18][x] = "o"
    g = double(g)
    h, w = len(g), len(g[0])
    im = new(w, h)
    for y in range(h):
        for x in range(w):
            lit = g[y][x] == "#"
            if 18 <= x < 34 and 20 <= y < 46:
                im[y][x] = (SKIN if x > 23 else RUST) if lit else BLACK
            elif y >= 62:
                im[y][x] = ICE if lit else BLACK
            elif lit:
                im[y][x] = SLATE if y < 14 or y > 46 else DEEP
            else:
                im[y][x] = BLACK
    for y in range(24):                                                     # behind his hood
        for row in (range(w), range(w - 1, -1, -1)):
            for x in row:
                if g[y][x] == "#":
                    break
                im[y][x] = SHADOW if y % 4 != 3 else NIGHT
    for x in (16, 17, 18, 19, 26, 27, 28, 29):
        im[20][x] = im[21][x] = ICE                                        # his eyes
    return im


def crop(im, x, y, w, h):
    return [row[x:x + w] for row in im[y:y + h]]


# --- the title: the banner's lettering and its man ----------------------------------------------------------

def banner(box, size, keep=lambda x, y: True, thin=0.45):
    """A piece of distributable/Banner.png, reduced: ink black, its fringe red, the yellow clear."""
    src = Image.open(BANNER).convert("RGB").crop(box)
    w, h = size
    sx, sy = src.width / w, src.height / h
    im = new(w, h)
    for y in range(h):
        for x in range(w):
            n = ink = fringe = coat = 0
            for j in range(int(y * sy), max(int(y * sy) + 1, int((y + 1) * sy))):
                for i in range(int(x * sx), max(int(x * sx) + 1, int((x + 1) * sx))):
                    r, gg, b = src.getpixel((min(i, src.width - 1), min(j, src.height - 1)))
                    n += 1
                    ink += r < 110
                    fringe += r < 200 and b > 120
                    coat += r > 200 and b > 30
            if keep(x, y):
                im[y][x] = BLACK if ink >= n * thin else BLOOD if fringe >= n * 0.34 else SHADOW if coat > n * 0.6 else CLEAR
    return im


FRINGE = ICE                        # the title man's highlights; Title.cpp has the same


def title_logo():
    """The banner's lettering, in black. Its edge falls straight down, as there: amber, dithered into rust, then red."""
    src = Image.open(BANNER).convert("RGB").crop((22, 76, 554, 196))
    ink = Image.new("L", src.size)
    ink.putdata([255 if sum(p) < 200 else 0 for p in src.getdata()])
    ink.paste(0, (470, 105, 506, 120))                                      # the man's collar
    w, h = 124, 29
    small = ink.resize((w, h), Image.BOX)
    black = [(x, y) for y in range(h) for x in range(w) if small.getpixel((x, y)) >= 150]
    im = new(w, h + 1)
    for x, y in black:
        down = min(max((y - 4) / 9, 0), 1.99)                               # 0 amber, 1 rust, 2 red
        step = int(down) + (down % 1 * 4 > ((0, 2), (3, 1))[(y + 1) % 2][x % 2] + 0.5)
        put(im, x, y + 1, (AMBER, RUST, BLOOD)[step])
    for x, y in black:
        put(im, x, y, BLACK)
    return im


def title_man():
    """As he is on the banner: black ink, the title's one colour showing through."""
    # K's tail comes in at the left.
    im = banner((498, 46, 700, 257), (76, 79), lambda x, y: not (x < 24 and y < 57 + (x - 24) * 0.1 and y < 52 + x * 0.35), 0.5)
    return [[CLEAR if p == SHADOW else FRINGE if p == BLOOD else p for p in row] for row in im]


# --- small things ---------------------------------------------------------------------------------------------

def digits():
    rows = {
        "0": "xxxx x..x x..x x..x x..x x..x xxxx", "1": ".xx. ..x. ..x. ..x. ..x. ..x. .xxx", "2": "xxxx ...x ...x xxxx x... x... xxxx",
        "3": "xxxx ...x ...x .xxx ...x ...x xxxx", "4": "x..x x..x x..x xxxx ...x ...x ...x", "5": "xxxx x... x... xxxx ...x ...x xxxx",
        "6": "xxxx x... x... xxxx x..x x..x xxxx", "7": "xxxx ...x ...x ..x. ..x. .x.. .x..", "8": "xxxx x..x x..x xxxx x..x x..x xxxx",
        "9": "xxxx x..x x..x xxxx ...x ...x xxxx", "A": ".xx. x..x x..x xxxx x..x x..x x..x", "B": "xxx. x..x x..x xxx. x..x x..x xxx.",
        "C": "xxxx x... x... x... x... x... xxxx", "D": "xxx. x..x x..x x..x x..x x..x xxx.", "E": "xxxx x... x... xxx. x... x... xxxx",
        "F": "xxxx x... x... xxx. x... x... x..."}
    return sheet([[[PALE if ch == "x" else CLEAR for ch in r] for r in rows[k].split()] for k in "0123456789ABCDEF"])


def ascii_art(rows, **key):
    return [[key.get(ch, CLEAR) for ch in r] for r in rows]


def icon_health():
    return ascii_art([".rr.rr.", "rwrrrrr", "rrrrrrr", ".rrrrr.", "..rrr..", "...r..."], r=BLOOD, w=PALE)


def icon_memory():
    return ascii_art([".c.c.c.", "ccccccc", "cnnnnnc", "cnwwwnc", "cnnnnnc", "ccccccc", ".c.c.c."], c=ICE, n=DEEP, w=PALE)


def icon_threat():
    return ascii_art([".sssss.", "sssssss", "srrsrrs", "srrsrrs", "sssssss", ".s.s.s.", ".s.s.s."], s=PALE, r=BLOOD)


def icon_money():
    return ascii_art([".yyyyy.", "yywwwoy", "yywoooy", "yywwwoy", "yyoowoy", "yywwwoy", ".yyyyy."], y=AMBER, w=BLACK, o=AMBER)


def tick():
    return ascii_art(["......xx", ".....xx.", "x...xx..", "xx.xx...", ".xxx....", "..x....."], x=BLACK)


def cross():
    return ascii_art(["xx..xx", ".xxxx.", "..xx..", "..xx..", ".xxxx.", "xx..xx"], x=BLACK)


PICTURES = {
    "Player_Walk": player_walk, "Player_Crouch": player_crouch, "Player_Hidden": player_hidden,
    "Guard_Walk": guard_walk, "Guard_LookUp": guard_lookup, "Guard_Flashlight": flashlight,
    "Guard_Alert": lambda: two("Guard.h", "Guard_Alert", BLOOD, size=(4, 9)), "Guard_Question": lambda: two("Guard.h", "Guard_Question", ICE, size=(6, 10)),
    "Reticle": reticle,
    "Building_Low": building_low, "Building_Med": building_med, "Building_Tall": building_tall, "Building_Door": building_door,
    "Neon_Ramen": lambda: neon("RAMEN", BLOOD), "Neon_Bar": lambda: neon("BAR", SLATE), "Neon_Hotel": lambda: neon("HOTEL", RUST),
    "LightPole": lightpole, "Lamp_Light": lamp_light, "Footpath": footpath, "Terminal": terminal, "Flying_Car": flying_car, "Moon": moon,
    "City_Far": lambda: city(128, 46, 3, SHADOW, SHADOW, [DUSK, RUST], None, 0.07),
    "City_Near": lambda: city(128, 52, 14, NIGHT, SHADOW, [AMBER, RUST, SLATE], None, 0.1),
    "District_Commercial": district_commercial, "District_SafeHouse": district_safehouse, "District_Slums": district_slums,
    "Map_Arrow": map_arrow, "Pointer": pointer,
    "Portrait_Hero": lambda: hero_face(False), "Portrait_Hero_Talk": lambda: crop(hero_face(True), 20, 32, 24, 34),
    "Portrait_Terry": lambda: terry_face(False), "Portrait_Terry_Talk": lambda: crop(terry_face(True), 18, 30, 16, 12),
    "Title_Logo": title_logo, "Title_Man": title_man,
    "Digits": digits, "Icon_Health": icon_health, "Icon_Memory": icon_memory, "Icon_Threat": icon_threat, "Icon_Money": icon_money,
    "Tick": tick, "Cross": cross,
}


def main():
    force = "--force" in sys.argv
    names = [a for a in sys.argv[1:] if a != "--force"]
    unknown = [n for n in names if n not in PICTURES]
    if unknown:
        sys.exit("no such picture here: " + ", ".join(unknown))
    ART.mkdir(exist_ok=True)
    for name, make in PICTURES.items():
        path = ART / f"{name}.png"
        if name in names or force or not names and not path.exists():
            px = make()
            im = Image.new("RGB", (len(px[0]), len(px)))
            im.putdata([PAL[c] for row in px for c in row])
            im.save(path)
            print(f"art/{name}.png {im.width} x {im.height}")


if __name__ == "__main__":
    main()
