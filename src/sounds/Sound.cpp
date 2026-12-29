#include "Sound.h"
#include "Sounds.h"
#include "../entities/Cookie.h"

namespace Sound {

    static_assert(Sounds::EFFECT_COUNT == static_cast<uint8_t>(Effect::COUNT), "one for each Effect");

    static Tune playing = Tune::None;

    void begin() {

        audio::begin(Sounds::EFFECTS, Sounds::EFFECT_COUNT, true);
        apply();

    }

    void apply() {

        audio::setMusic(cookie.data.sound == Cookie::Sound_All ? audio::ARPEGGIO : audio::MUSIC_OFF);

    }

    void play(Effect effect)            { if (cookie.data.sound != Cookie::Sound_Off) audio::sfx(effect); }

    void play(Tune tune) {

        if (tune == playing) return;
        playing = tune;

        switch (tune) {
            case Tune::None:    audio::stopMusic(); break;
            case Tune::Theme:   audio::melody(Sounds::THEME, true); break;
            case Tune::Map:     audio::melody(Sounds::MAP, true); break;
            case Tune::Street:  audio::melody(Sounds::STREET, true); break;
            case Tune::Hack:    audio::melody(Sounds::HACK, true); break;
        }

    }

}
