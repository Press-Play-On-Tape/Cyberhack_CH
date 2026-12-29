// Cyberhack, for CHGame.
//
// Breach the corporation's servers, sneak home past the guards, sell what you find
// and buy a better cyberdeck. The original is Press Play On Tape's Arduboy game.
//
// The art is in art/*.png, at the size it is drawn: edit those, then run
// python3 scripts/make_art.py to rebuild src/images/Sprites.*.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/Game.h"

void setup() {

    chgame.boot();
    dbg::begin("CYHK 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A / FX_B
    chgame.setFrameRate(Constants::FrameRate);

    game_Setup();

}

void loop() {

    dbg::poll();

    // The game steps 50 times a second. If a picture takes longer than that to draw,
    // it catches up first, so that it never slows down.

    uint8_t steps = 0;

    while (steps < 3 && chgame.nextFrame()) {

        chgame.pollButtons();           // START held for 3 s leaves for the game menu, from here
        pal::tick();
        audio::update();
        game_Update();
        steps++;

    }

    if (steps == 0) return;

    gfx_wait();                         // the last frame has gone: draw this one
    cookie.flush();                     // a changed save is written here, clear of the flush

    game_Render();

    pal::commit();                      // the colours go out with the frame that needs them
    gfx_flushAsync();

}
