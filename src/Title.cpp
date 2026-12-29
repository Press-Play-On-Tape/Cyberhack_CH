#include "Game.h"

enum class Option : uint8_t { Continue, Breach, Sound, Credits };

static uint8_t cursor = 0;

static constexpr int16_t LogoX = 2, LogoY = 16;
static constexpr int16_t MenuX = 3, MenuY = 62, MenuStep = 14, MenuW = 56;


// ----------------------------------------------------------------------------
//  The title: the Arduboy project's banner gone dark, with a menu.
//
static uint8_t getOptions(Option *options) {

    uint8_t count = 0;

    if (cookie.data.gameSaved) options[count++] = Option::Continue;
    options[count++] = Option::Breach;
    options[count++] = Option::Sound;
    options[count++] = Option::Credits;
    return count;

}

static const char *getLabel(Option option) {

    static const char * const Sounds[Cookie::Sound_Count] = { "SOUND: ALL", "SOUND: SFX", "SOUND: OFF" };

    switch (option) {
        case Option::Continue:  return "CONTINUE";
        case Option::Breach:    return cookie.data.gameSaved ? "NEW BREACH" : "BREACH";
        case Option::Sound:     return Sounds[cookie.data.sound];
        default:                return "CREDITS";
    }

}

void title_Init() {

    cursor = 0;
    fx::clear();
    Sound::play(Sound::Tune::Theme);
    setGameState(GameState::Title);
    openPicture();

}

void title_Update() {

    Option options[4];
    const uint8_t count = getOptions(options);

    if (justPressed(UP_BUTTON) && cursor > 0)               { cursor--; Sound::play(Sound::Effect::Move); }
    if (justPressed(DOWN_BUTTON) && cursor < count - 1)     { cursor++; Sound::play(Sound::Effect::Move); }

    if (!justPressed(A_BUTTON | START_BUTTON)) return;

    switch (options[cursor]) {

        case Option::Continue:
            startGame(true);
            break;

        case Option::Breach:
            startGame(false);
            break;

        case Option::Sound:
            cookie.data.sound = (cookie.data.sound + 1) % Cookie::Sound_Count;
            cookie.save();
            Sound::apply();
            Sound::play(Sound::Effect::Choose);
            break;

        case Option::Credits:
            Sound::play(Sound::Effect::Choose);
            setGameState(GameState::Credits);
            break;

    }

}

// The Arduboy project's banner: black on one colour, which shows through the man and the
// lettering. The bars slide in; the lettering jumps, as on the Arduboy.
static constexpr uint8_t Back = Colour::Deep, Fringe = Colour::Ice;

static void bar(int16_t x, int16_t y, int16_t w, int16_t h) {

    gfx_fillRect(x + 1, y + 1, w, h, Fringe);
    gfx_fillRect(x, y, w, h, Colour::Black);

}

static void renderBanner() {

    const int16_t in = frameCount < 16 ? (16 - frameCount) * 8 : 0;

    gfx_clear(Back);

    for (int16_t j = 0; j < 5; j++) gfx_hline(22 - j + in, 2 + j, 128, Colour::Black);
    gfx_hline(18 + in, 7, 128, Fringe);
    bar(13 + in, 9, 128, 1);
    gfx_fillRect(-in, 14, 74, 1, Colour::Black);
    gfx_fillRect(76 - in, 14, 2, 1, Colour::Black);
    gfx_fillRect(80 - in, 14, 2, 1, Colour::Black);

    const uint8_t beat = frameCount % 192;
    const bool out = beat == 61 || beat == 64 || beat == 65 || beat == 70 || beat == 132 || beat == 136;
    sprite4(Images::Title_Logo, out ? LogoX - 2 : LogoX, LogoY);

    gfx_fillRect(50 + in, 46, 128, 1, Colour::Black);
    gfx_fillRect(44 + in, 46, 2, 1, Colour::Black);
    gfx_fillRect(39 + in, 46, 2, 1, Colour::Black);
    bar(-in, 119, 128, 1);
    bar(-in, 122, 128, 6);

}

void title_Render() {

    renderBanner();

    const int16_t in = frameCount < 24 ? (24 - frameCount) * 4 : 0;
    sprite4(Images::Title_Man, 128 - Images::Title_Man_Width + in, 128 - Images::Title_Man_Height);

    Option options[4];
    const uint8_t count = getOptions(options);

    for (uint8_t i = 0; i < count; i++) {

        const bool chosen = i == cursor;
        const int16_t late = frameCount < 20 + i * 4 ? (20 + i * 4 - frameCount) * 6 : 0;
        const int16_t x = MenuX - late, y = MenuY + i * MenuStep + (count < 4 ? 6 : 0);

        if (chosen) drawSlab(x - 1, y + 1, MenuW, 11, Fringe);
        drawSlab(x, y, MenuW, 11, Colour::Black);
        print(getLabel(options[i]), x + 8, y + 2, chosen ? Colour::Amber : Colour::Steel);
        if (chosen && !blink(32)) gfx_fillRect(x + 52, y + 2, 2, 7, Colour::Amber);        // a cursor

    }

    if (frameCount % 192 == 66) drawGlitch(3);

}


// ----------------------------------------------------------------------------
//  The credits, one after another.
//
void credits_Update() {

    if (justPressed(A_BUTTON | B_BUTTON | START_BUTTON)) {
        Sound::play(Sound::Effect::Move);
        title_Init();
    }

}

void credits_Render() {

    static const char * const Lines[5][2] = {
        { "PRESS PLAY ON TAPE", "2021" }, { "DEVELOPER", "FILMOTE" }, { "GRAPHICS", "VAMPIRICS" },
        { "TESTING", "TUXINATOR2009" }, { "MORAL SUPPORT", "JESSICA" },
    };

    renderBanner();

    for (uint8_t i = 0; i < 5; i++) {

        const int16_t y = 54 + i * 14;
        if (frameCount < 10 + i * 8) break;
        drawSlab(6, y, 110, 12, Colour::Black);
        text35(16, y + 4, Lines[i][0], Colour::Ice);
        print(Lines[i][1], 112 - textWidth(Lines[i][1]), y + 3, Colour::Amber);

    }

}
