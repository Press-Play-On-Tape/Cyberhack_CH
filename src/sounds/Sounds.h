#pragma once

// The first seven effects and the title's tune are the Arduboy's, an octave or two up,
// where CHGame's small buzzer can be heard. The Arduboy played byte beats in the game
// itself. A buzzer that only does one note at a time can't, so MAP, STREET and HACK are
// new: a pulse for each place the byte beats were.

#include <CHGame.h>

namespace Sounds {

    AUDIO_STEPS(SUCCESS)        = { AUDIO_STEP(1397, 0, 80), AUDIO_STEP(3136, 0, 80) };
    AUDIO_STEPS(FAILURE)        = { AUDIO_STEP(3136, 0, 80), AUDIO_STEP(1397, 0, 80) };
    AUDIO_STEPS(INVALID)        = { AUDIO_STEP(784, 0, 80), AUDIO_STEP(349, 0, 80) };
    AUDIO_STEPS(LOADSAVE)       = { AUDIO_STEP(1568, 0, 60), AUDIO_REST(60), AUDIO_STEP(1568, 0, 60) };
    AUDIO_STEPS(RETICLE_SELECT) = { AUDIO_STEP(698, 0, 60), AUDIO_STEP(698, 2800, 110) };
    AUDIO_STEPS(MEMORY_FULL)    = { AUDIO_STEP(1397, 0, 20) };
    AUDIO_STEPS(RETICLE_SHOWN)  = { AUDIO_STEP(1397, 0, 60) };
    AUDIO_STEPS(MOVE)           = { AUDIO_STEP(1760, 0, 12) };
    AUDIO_STEPS(CHOOSE)         = { AUDIO_STEP(1760, 0, 24), AUDIO_STEP(2637, 0, 40) };
    AUDIO_STEPS(TYPE)           = { AUDIO_STEP(2200, 0, 6) };
    AUDIO_STEPS(HIDE)           = { AUDIO_STEP(1200, 500, 60) };
    AUDIO_STEPS(ALERT)          = { AUDIO_STEP(2093, 0, 50), AUDIO_REST(20), AUDIO_STEP(2794, 0, 90) };
    AUDIO_STEPS(COIN)           = { AUDIO_STEP(1976, 0, 40), AUDIO_STEP(2637, 0, 90) };
    AUDIO_STEPS(CAPTURED)       = { AUDIO_STEP(1568, 700, 180), AUDIO_STEP(1175, 500, 180), AUDIO_STEP(880, 220, 400) };
    AUDIO_STEPS(TICK)           = { AUDIO_STEP(3136, 0, 20) };
    AUDIO_STEPS(PICTURE)        = { AUDIO_STEP(300, 4000, 90) };

    // In the order of Sound::Effect.
    static const audio::Effect EFFECTS[] = {
        AUDIO_EFFECT(SUCCESS, 5),
        AUDIO_EFFECT(FAILURE, 5),
        AUDIO_EFFECT(INVALID, 3),
        AUDIO_EFFECT(LOADSAVE, 3),
        AUDIO_EFFECT(RETICLE_SELECT, 4),
        AUDIO_EFFECT(MEMORY_FULL, 1),
        AUDIO_EFFECT(RETICLE_SHOWN, 3),
        AUDIO_EFFECT(MOVE, 1),
        AUDIO_EFFECT(CHOOSE, 2),
        AUDIO_EFFECT(TYPE, 0),
        AUDIO_EFFECT(HIDE, 2),
        AUDIO_EFFECT(ALERT, 4),
        AUDIO_EFFECT(COIN, 3),
        AUDIO_EFFECT(CAPTURED, 7),
        AUDIO_EFFECT(TICK, 2),
        AUDIO_EFFECT(PICTURE, 3),
    };

    constexpr uint8_t EFFECT_COUNT = sizeof(EFFECTS) / sizeof(EFFECTS[0]);

    // (MIDI note, length) pairs; 0 is a rest.

    static const uint8_t THEME_NOTES[] = {                      // Sounds::Score, two octaves up, in sixths of a second
        93, 2, 88, 4, 91, 2, 86, 2, 0, 2, 91, 4, 88, 6, 88, 2, 0, 2,
        93, 2, 88, 4, 91, 2, 86, 2, 0, 2, 91, 4, 88, 6, 88, 6, 0, 2,
        93, 2, 88, 4, 91, 2, 86, 2, 0, 2, 91, 4, 88, 6, 88, 6, 0, 2,
        93, 2, 88, 4, 91, 2, 86, 2, 0, 2, 91, 4, 88, 14, 0, 8,
    };

    #define PULSE(a, b) a, 1, a, 1, b, 1, a, 1, 0, 1, a, 1, b, 1, 0, 1

    static const uint8_t MAP_NOTES[] = {                        // slow, in E minor
        PULSE(64, 76), PULSE(64, 79), PULSE(60, 72), PULSE(62, 74),
        PULSE(64, 76), PULSE(64, 83), PULSE(67, 79), PULSE(62, 78),
    };

    static const uint8_t STREET_NOTES[] = {                     // creeping
        64, 1, 0, 3, 64, 1, 0, 1, 65, 1, 0, 1,   64, 1, 0, 3, 71, 1, 0, 1, 70, 1, 0, 1,
        64, 1, 0, 3, 64, 1, 0, 1, 65, 1, 0, 1,   67, 1, 0, 1, 65, 1, 0, 1, 62, 1, 0, 3,
    };

    static const uint8_t HACK_NOTES[] = {                       // hurrying
        76, 1, 79, 1, 83, 1, 88, 1, 83, 1, 79, 1,   76, 1, 79, 1, 83, 1, 88, 1, 83, 1, 79, 1,
        72, 1, 76, 1, 79, 1, 84, 1, 79, 1, 76, 1,   72, 1, 76, 1, 79, 1, 84, 1, 79, 1, 76, 1,
        69, 1, 72, 1, 76, 1, 81, 1, 76, 1, 72, 1,   69, 1, 72, 1, 76, 1, 81, 1, 76, 1, 72, 1,
        71, 1, 75, 1, 78, 1, 83, 1, 78, 1, 75, 1,   71, 1, 75, 1, 78, 1, 83, 1, 81, 1, 78, 1,
    };

    #undef PULSE

    #define TUNE(notes, unit, gap) { notes, sizeof(notes) / 2, unit, gap }

    static const audio::Melody THEME = TUNE(THEME_NOTES, 167, 12);
    static const audio::Melody MAP = TUNE(MAP_NOTES, 140, 60);
    static const audio::Melody STREET = TUNE(STREET_NOTES, 130, 50);
    static const audio::Melody HACK = TUNE(HACK_NOTES, 95, 25);

    #undef TUNE

}
