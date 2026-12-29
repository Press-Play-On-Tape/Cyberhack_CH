#include "Game.h"

GameState gameState = GameState::Splash;
uint16_t frameCount = 0;
Player player;
MapGameVars mapGameVars;
StealthGameVars stealthGameVars;
HackGameVars hackGameVars;

static GameState nextState;

void setGameState(GameState state) {

    gameState = state;
    frameCount = 0;

}

void game_Setup() {

    cookie.load();
    Sound::begin();

}

void startGame(bool saved) {

    mapGameVars = MapGameVars();
    player.reset();

    if (saved) {
        player = cookie.data.player;
        Sound::play(Sound::Effect::LoadSave);
        switchOn(GameState::Map);
    }
    else {
        Sound::play(Sound::Effect::Choose);
        showMessageAfterTV(Message::Intro_1);
    }

}

void game_Update() {

    frameCount++;

    switch (gameState) {
        case GameState::Splash:     splash_Update(); break;
        case GameState::Title:      title_Update(); break;
        case GameState::Credits:    credits_Update(); break;
        case GameState::TV:         tv_Update(); break;
        case GameState::Map:        map_Update(); break;
        case GameState::Message:    message_Update(); break;
        case GameState::Stealth:    stealth_Update(); break;
        case GameState::Hack:       hack_Update(); break;
        case GameState::HackOver:   hackOver_Update(); break;
        case GameState::HackScore:  hackScore_Update(); break;
    }

    if (gameState != GameState::Splash) {
        updateGlow();
        fx::update();
        fx::shakeTick();
    }

}

void game_Render() {

    switch (gameState) {
        case GameState::Splash:     splash_Render(); return;        // in its own colours
        case GameState::Title:      title_Render(); break;
        case GameState::Credits:    credits_Render(); break;
        case GameState::TV:         tv_Render(); return;
        case GameState::Map:        map_Render(); break;
        case GameState::Message:    message_Render(); break;
        case GameState::Stealth:    stealth_Render(); break;
        case GameState::Hack:       hack_Render(); break;
        case GameState::HackOver:   hackOver_Render(); break;
        case GameState::HackScore:  hackScore_Render(); break;
    }

    fx::drawParticles();
    fx::drawFloats();
    fx::applyShake(0, 127, Colour::Black);
    drawOpening();

}


// ----------------------------------------------------------------------------
//  The television coming on: the Arduboy's, a line that spreads from a dot.
//
static constexpr uint8_t TV_Dot = 8, TV_Line = 14, TV_End = 30;

void switchOn(GameState next) {

    fx::clear();
    nextState = next;
    setGameState(GameState::TV);

}

void tv_Update() {

    if (frameCount == TV_Dot) Sound::play(Sound::Effect::Picture);

    if (frameCount >= TV_End) {
        setGameState(nextState);
        openPicture();
    }

}

void tv_Render() {

    gfx_clear(Colour::Black);
    if (frameCount < TV_Dot) return;

    if (frameCount < TV_Line) {                                     // the cathode
        gfx_hline(61, 64, 7, Colour::Ice);
        gfx_vline(64, 61, 7, Colour::Rose);
        gfx_fillRect(63, 63, 3, 3, Colour::Pale);
        return;
    }

    static const uint8_t Offsets[4] = { 54, 25, 10, 0 };
    const uint8_t offset = Offsets[(frameCount - TV_Line) / 4 & 3];

    gfx_hline(offset, 63, 128 - offset * 2, Colour::Rose);
    gfx_hline(offset, 65, 128 - offset * 2, Colour::Ice);
    gfx_hline(offset, 64, 128 - offset * 2, Colour::Pale);

}


// ----------------------------------------------------------------------------
//  The Press Play On Tape splash: Regicide's pictures (art/Splash_*.png),
//  animation and palette (Palettes::Splash, loaded in setup()). The game's
//  palette comes in when it is left.
//
void splash_Update() {

    constexpr uint8_t Before = 32;                                  // a moment before a button can skip it

    if (frameCount > Before && justPressed(A_BUTTON | B_BUTTON | START_BUTTON | SELECT_BUTTON)) {

        seedRandom(micros());
        pal::init(Palettes::Game);
        pal::setCycling(false);
        title_Init();

    }

}

void splash_Render() {

    constexpr int16_t CentreY = 32;
    constexpr uint8_t Step = 20;                                    // frames of each of its four steps (0.4 s, Regicide's)

    gfx_clear(0);
    sprite4(Images::Splash_PPOT, 32, CentreY + 17);

    const uint8_t step = (frameCount / Step) % 4;

    if (step < 2) sprite4(Images::Splash_Arrow, 91, CentreY + 25);

    // The tape's reels turn: the dot goes round, the spindle comes and goes.

    if (step > 0) gfx_pixel(52, CentreY + 29 + step, Palettes::SplashColour::White);
    if (step == 1 || step == 3) sprite4(Images::Splash_Spindle, 45, CentreY + 28);

}
