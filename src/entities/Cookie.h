#pragma once

#include "Player.h"

// What is remembered: the sound setting and the saved game. On CHGame it is a
// save:: record in flash. save() only marks it changed: flush() writes it, clear
// of the screen's DMA (Cyberhack_CH.ino).
struct Cookie {

    enum : uint8_t { Sound_All, Sound_Effects, Sound_Off, Sound_Count };

    struct Data {
        uint8_t sound;
        bool gameSaved;
        Player player;
    };

    Data data;

    void load();
    void save()                         { this->changed = true; }
    void flush();

    private:

        bool changed = false;

};

extern Cookie cookie;
