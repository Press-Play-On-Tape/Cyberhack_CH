#pragma once

#include <stdint.h>

namespace Palettes {

    // The game's colours, in RGB444: GAME in scripts/palette.py (make_art.py
    // checks that they agree). They are in the order of CHGame's house colours
    // (chgame/Palette.h: WHITE, RED, GOLD ...) as far as the library's particles
    // use them.
    static const uint16_t Game[16] = {
        0x000,      //  0 black
        0xCDD,      //  1 pale
        0x112,      //  2 night
        0x223,      //  3 shadow
        0x5A7,      //  4 moss
        0x789,      //  5 steel
        0xB22,      //  6 blood
        0x423,      //  7 dusk
        0xDA4,      //  8 amber
        0x953,      //  9 rust
        0x358,      // 10 slate
        0x134,      // 11 deep
        0xB87,      // 12 skin
        0x6AB,      // 13 ice
        0x845,      // 14 rose
        0xF0F,      // 15 clear in the sprites; what the code draws in it glows
    };

    // The splash screen's own colours, Regicide's: SPLASH in scripts/palette.py.
    static const uint16_t Splash[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x00F,      //  2 blue
        0x29F,      //  3 light blue
        0xF04,      //  4 red
        0xF91,      //  5 orange
        0xFF1,      //  6 yellow
        0x174,      //  7 dark green
        0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
        0xF0F,      // 15 clear: never drawn
    };

    namespace SplashColour {
        constexpr uint8_t White = 1;
    }

}

// The game's colours by name (Palettes::Game), for what the code draws itself.
namespace Colour {

    constexpr uint8_t Black = 0;
    constexpr uint8_t Pale = 1;
    constexpr uint8_t Night = 2;
    constexpr uint8_t Shadow = 3;
    constexpr uint8_t Moss = 4;
    constexpr uint8_t Steel = 5;
    constexpr uint8_t Blood = 6;
    constexpr uint8_t Dusk = 7;
    constexpr uint8_t Amber = 8;
    constexpr uint8_t Rust = 9;
    constexpr uint8_t Slate = 10;
    constexpr uint8_t Deep = 11;
    constexpr uint8_t Skin = 12;
    constexpr uint8_t Ice = 13;
    constexpr uint8_t Rose = 14;
    constexpr uint8_t Glow = 15;        // its colour changes every frame (updateGlow())

}
