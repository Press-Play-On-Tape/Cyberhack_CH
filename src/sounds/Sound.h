#pragma once

#include <stdint.h>

// The game's sounds (the tables are in Sounds.h, compiled in Sound.cpp alone).
namespace Sound {

    enum class Effect : uint8_t {
        Success, Failure, InvalidChoice, LoadSave, ReticleSelect, MemoryFull, ReticleShown,     // the Arduboy's
        Move, Choose, Type, Hide, Alert, Coin, Captured, Tick, Picture, COUNT                   // new
    };

    enum class Tune : uint8_t { None, Theme, Map, Street, Hack };

    void begin();
    void apply();                       // the cookie's setting has changed
    void play(Effect effect);
    void play(Tune tune);               // carries on if it is this one already

}
