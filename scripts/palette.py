"""Cyberhack's colours: the one place they are defined for the scripts.

A dark city: black and cold steel, with little light. Amber is a lamp or a window,
blood is danger. Keep the bright ones rare. Each colour is exact in RGB444, the 12-bit colour the CHGame screen shows (every
channel a multiple of 17), so a colour picked from the swatches
(art/palette/Cyberhack.clr) is the colour on the screen.

15 is "clear" in the PNGs: the sprites never draw it. (The game itself draws
glowing outlines in 15, whose colour it changes all the time.)

If you change GAME, change Palettes::Game in src/utils/Palettes.h to match,
then run:

    python3 scripts/make_art.py         (the sprites)
    python3 scripts/make_swatches.py    (the swatch files)
"""

# (name, (r, g, b)), by palette index.
GAME = [
    ("black",       (0x00, 0x00, 0x00)),    #  0
    ("pale",        (0xCC, 0xDD, 0xDD)),    #  1
    ("night",       (0x11, 0x11, 0x22)),    #  2
    ("shadow",      (0x22, 0x22, 0x33)),    #  3
    ("moss",        (0x55, 0xAA, 0x77)),    #  4
    ("steel",       (0x77, 0x88, 0x99)),    #  5
    ("blood",       (0xBB, 0x22, 0x22)),    #  6
    ("dusk",        (0x44, 0x22, 0x33)),    #  7
    ("amber",       (0xDD, 0xAA, 0x44)),    #  8
    ("rust",        (0x99, 0x55, 0x33)),    #  9
    ("slate",       (0x33, 0x55, 0x88)),    # 10
    ("deep",        (0x11, 0x33, 0x44)),    # 11
    ("skin",        (0xBB, 0x88, 0x77)),    # 12
    ("ice",         (0x66, 0xAA, 0xBB)),    # 13
    ("rose",        (0x88, 0x44, 0x55)),    # 14
    ("clear",       (0xFF, 0x00, 0xFF)),    # 15
]

# The splash screen's own colours (Press Play On Tape's splash, Regicide's),
# loaded while it shows: Palettes::Splash.
SPLASH = [
    ("black",       (0, 0, 0)),
    ("white",       (255, 255, 255)),
    ("blue",        (0, 0, 255)),
    ("light blue",  (37, 155, 255)),
    ("red",         (251, 0, 61)),
    ("orange",      (253, 146, 9)),
    ("yellow",      (255, 255, 10)),
    ("dark green",  (15, 119, 64)),
] + [("", (0, 0, 0))] * 7 + [("clear", (255, 0, 255))]

PAL = [c for _, c in GAME]
SPLASH_PAL = [c for _, c in SPLASH]

CLEAR = 15
