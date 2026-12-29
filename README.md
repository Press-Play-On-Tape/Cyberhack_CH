# Cyberhack for CHGame

Breach the corporation's servers against the clock, sneak through the city past its guards, and spend what you steal on better cyberdecks. Take all of its data to win. If your threat level reaches 100%, it's over.

This is Press Play On Tape's Arduboy game (code by @filmote, graphics by @vampirics), ported to CHGame. `scripts/draw_art.py` needs the Arduboy project, in a folder called `Cyberhack` beside this one; nothing else does. The splash screen is Regicide's.

Everything is in the program: there is no data file to copy to the SD card.

## Controls

| Button | Map and menus | Hacking | In the street |
|---|---|---|---|
| D-pad | Choose | Move along the lit row or column | LEFT / RIGHT walk |
| UP | | | Hide in an open door |
| DOWN | | | Crouch beside a terminal |
| A | Choose | Take the number | Aim at a lamp or door (LEFT / RIGHT), then hack it |
| B | Back | Look through the clues: the grid shows where each number is | Stop aiming |

Hold START for 3 s to go back to the CHGame menu.

**Hacking:** the first number comes from the top row, the next from its column, the next from that one's row, and so on. Put a clue's numbers in the buffer in order to install it. Reach the target before the time or the buffer runs out.

**The street:** walk to the right-hand end. Cutting a lamp makes the guards near it stop and stare; opening a door gives you somewhere to hide. Each costs three bars of memory, which come back slowly.

SAVE at the safe house. CONTINUE on the title carries on from there.

## Art

Every picture is a PNG in [art/](art/), at the size it is drawn. Edit them with any paint program, then rebuild the image data and the game:

```
python3 scripts/make_art.py
sh scripts/build.sh
```

`make_art.py` writes `src/images/Sprites.h` and `Sprites.cpp`, plus `art/sheet.png` (every sprite, 4x) so you can check the result. Don't edit `sheet.png`: it is not read. It needs Pillow (`pip3 install pillow`).

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** 16, kept dark. They are in [art/palette/](art/palette/) as swatches for the Mac colour picker and other paint programs. Any other colour becomes the nearest of the 16. The splash has colours of its own.
- **Changing the colours themselves:** they are in two places that must agree, `GAME` in [scripts/palette.py](scripts/palette.py) and `Palettes::Game` in [src/utils/Palettes.h](src/utils/Palettes.h). `make_art.py` stops if they don't. Then run `python3 scripts/make_swatches.py`.
- **Space is tight.** The program nearly fills the flash, and pictures are stored as runs of one colour. Flat areas cost little; dithering and fine texture cost a lot. `build.sh` says how many bytes are left. The last 512 hold the saved game: it warns if the program gets into them, and saving stops working if it takes both pages.
- **Sheets** are frames of one width, side by side. How many is in `SHEETS` in [scripts/make_art.py](scripts/make_art.py).
- **Positions** are in `Layout` in [src/utils/Constants.h](src/utils/Constants.h), and in the file for each screen.

The rain, reflections, sparks, panels, map roads and gauges are drawn by the program, so they have no PNGs.

`scripts/draw_art.py` drew the first versions, from the Arduboy's pictures. It never overwrites one already in `art/` unless you name it or pass `--force`, so your edits are safe.

## Changes from the Arduboy version

- **Colour, and the whole 128 x 128 screen:** a moon, two skylines, rain, neon and a wet road in the street; a city map; new portraits. The street is as long as it was, and distances are the same.
- **Music:** the title theme and most effects are the Arduboy's. Its other music was generated sound that CHGame's buzzer can't play, so the map, street and hacking tunes are new.
- **New:** CONTINUE, a sound setting (all, effects only, off) and credits on the title.

Fixed:

- **The game can be won.** The last hack wasn't counted in time, so the ending never came.
- **Two of the first deck's hacks** needed six numbers but had a buffer of five, so they could hardly ever be done. They have six now (`hacks_01_02` and `hacks_01_03` in [src/entities/Hacks.h](src/entities/Hacks.h)).
- **Hacks** count towards the deck they came from.
- **The threat level** could pass 100% without ending the game, and the game over screen led nowhere. It goes to the title now.
- **A new game** starts afresh, and a cut lamp stays the one that was cut.

Kept: a hack's seconds are a little short, and guards you have passed can still notice you.

## Building

Open `Cyberhack_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
python3 scripts/make_chgame.py # packs both into build/Cyberhack_CH.chgame, for the SD card menu
```

The game uses about 50.4 KB of the 50.9 KB of flash (the saved game has the rest) and 13.9 KB of the 18.4 KB of RAM. The menu picture, `docs/cart.png`, is the title screen, made by `python3 scripts/make_cart.py` after a host test run.

## Testing on a computer

```
sh scripts/host_test/run.sh
```

This plays 24 whole games on a Mac in under a minute, silently, with the CHGame library's own drawing and saving code, pressing the game's buttons. It checks scores, money, threat and saving against the rules written out a second time, and that every hack can be done. It saves pictures to `scripts/host_test/shots/`.
