#include "Game.h"
#include <string.h>

// The Arduboy's words, in the order of enum class Message.
static const char * const Messages[] = {
    "I NEED TO TAKE THAT\nCORP DOWN AT ALL COSTS!",
    "NOW TO MAKE IT HOME.\nJUST NEED TO AVOID\nNCPD'S LAMEST.",
    "NEED TO MAKE IT HOME.\nHACK THEIR SYSTEMS FOR\nMORE INTEL!",
    "WHAT THE HECK, CAN'T\nEVEN GET HOME WITHOUT A\nFIGHT!",
    "LET'S HIT THE CORP WHERE\nIT HURTS.",
    "HOW MUCH WILL I UNCOVER\nTODAY.",
    "I NEED MORE INTEL TO SELL\nTO TAKE THEM DOWN.",
    "I NEED TO GET TO TERRY,\nHE CAN CLEAR MY NAME...\nFOR A PRICE.",
    "WHEN PAYING THE RIGHT\nPEOPLE I CAN LOWER MY\nTHREAT LEVEL HERE.",
    "HOPE I WILL FIND THAT\nCONTACT TO HELP ME OUT.",
    "LET'S GET TO THE SHOPS.\nI NEED SOME UPGRADES.",
    "NEED UPGRADES. JUST NEED\nTO GET THERE WITHOUT\nGETTING CAUGHT.",
    "IF I AM STUCK, REMOTE\nHACKING MIGHT HELP ME\nOUT.",
    "THOSE CORPO CROOKS\nNEED TO PAY FOR WHAT\nTHEY HAVE DONE.",
    "BY HACKING THEIR SERVERS\nI CAN FIND INTEL AND\nSELL IT TO ALLOW ME TO\nHACK THEM FURTHER.",
    "ONCE I HAVE WHAT I NEED I\nCAN TAKE THEM DOWN FOR\nGOOD.",
    "DARN, I WASN'T PREPARED\nTO BREACH THROUGH THIS.\nUP GOES MY THREAT LEVEL!",
    "THANK YOU FOR THE INTEL!\nI WILL TAKE YOU DOWN\nWITH YOUR OWN DATA!",
    "ALL HACKS HAVE BEEN\nCOMPLETED. TO CONTINUE\nPURCHASE OR SWAP\nUPGRADES.",
    "ALL HACKS COMPLETED.\nUNFORTUNATELY, YOU\nCANNOT AFFORD ANY\nUPGRADES.",
    "UNFORTUNATELY, YOUR\nTIME HERE IS OVER!",
    "CONGRATULATIONS!\nALL HACKS COMPLETED.\nYOU TOOK THE CORP DOWN\nWITH A BALANCE OF",
};

static_assert(sizeof(Messages) / sizeof(Messages[0]) == static_cast<uint8_t>(Message::COUNT), "one for each Message");

static const char *getText()        { return Messages[static_cast<uint8_t>(mapGameVars.message)]; }
static bool isTerry()               { return mapGameVars.message == Message::Game_Over || mapGameVars.message == Message::Game_Over_Success; }
static bool isTalking()             { return mapGameVars.letters < strlen(getText()); }

static void setMessage(Message message) {

    mapGameVars.message = message;
    mapGameVars.letters = 0;

}

void showMessage(Message message) {

    setMessage(message);
    Sound::play(Sound::Tune::Map);
    setGameState(GameState::Message);

}

void showMessageAfterTV(Message message) {

    setMessage(message);
    Sound::play(Sound::Tune::Map);
    switchOn(GameState::Message);

}

// Where a message leads.
static void handleTransition() {

    switch (mapGameVars.message) {

        case Message::Intro_1:
            showMessage(Message::Intro_2);
            break;

        case Message::Intro_2:
            showMessage(Message::Intro_3);
            break;

        case Message::Hack_Fail:
            if (player.getThreatLevel() >= Constants::Threat_Max) {
                showMessage(Message::Game_Over);
            }
            else {
                map_Init();
            }
            break;

        case Message::Intro_3:
        case Message::Hack_Success:
        case Message::Hack_None_Available:
            map_Init();
            break;

        case Message::Hacking_1 ... Message::Hacking_3:
            hack_Init();
            switchOn(GameState::Hack);
            break;

        case Message::Hacks_Game_Over:
            showMessage(Message::Game_Over);
            break;

        case Message::Game_Over:
            title_Init();
            break;

        case Message::Game_Over_Success:
            Sound::play(Sound::Tune::Theme);
            setGameState(GameState::Credits);
            break;

        default:                                                    // on the way to a district
            stealth_Init();
            switchOn(GameState::Stealth);
            break;

    }

}

void message_Update() {

    if (isTalking()) {

        if (everyFrames(6)) Sound::play(Sound::Effect::Type);
        mapGameVars.letters++;

    }

    if (justPressed(B_BUTTON) && isTalking()) {
        mapGameVars.letters = strlen(getText());
    }
    else if (justPressed(A_BUTTON | B_BUTTON)) {
        handleTransition();
        return;
    }

    if (mapGameVars.message == Message::Game_Over_Success && everyFrames(24)) {
        fx::burst(fx::SPARK, fx::rndRange(10, 118), fx::rndRange(8, 60), 14, 26, everyFrames(48) ? Colour::Ice : Colour::Rose);
    }

}

void message_Render() {

    constexpr int16_t BoxY = 78;

    // The caller: a screen with lines running down it, and a wave of what they say.

    const bool terry = isTerry(), open = isTalking() && blink(10);
    const int16_t faceX = 4, faceY = 6;

    gfx_clear(Colour::Night);
    for (int16_t x = 0; x < 128; x += 16) gfx_vline(x + (frameCount / 4) % 16, 0, BoxY, Colour::Shadow);
    for (int16_t y = 5; y < BoxY; y += 12) gfx_hline(0, y, 128, Colour::Shadow);

    gfx_fillRect(faceX - 2, faceY - 2, 72, 72, Colour::Black);
    gfx_rect(faceX - 2, faceY - 2, 72, 72, terry ? Colour::Slate : Colour::Blood);

    if (terry) {
        sprite4(Images::Portrait_Terry, faceX + 11, faceY + 2);
        if (open) sprite4(Images::Portrait_Terry_Talk, faceX + 11 + 18, faceY + 2 + 30);
    }
    else {
        sprite4(Images::Portrait_Hero, faceX, faceY);
        if (open) sprite4(Images::Portrait_Hero_Talk, faceX + 20, faceY + 32);
    }

    const int16_t scan = (frameCount / 2) % 90;
    if (scan < 68) for (int16_t x = faceX + (scan & 1); x < faceX + 68; x += 2) gfx_pixel(x, faceY + scan, Colour::Steel);

    const uint8_t colour = terry ? Colour::Slate : Colour::Steel;
    drawSlab(76, 6, 46, 11, Colour::Deep);
    print(terry ? "TERRY B." : "CALLING", 85, 8, Colour::Pale);
    text35(78, 21, terry ? "THE SLUMS" : "SECURE LINE", Colour::Steel);

    for (uint8_t i = 0; i < 15; i++) {
        const int16_t swing = isTalking() ? 2 + abs(fx::isin(frameCount * 9 + i * 37) * (4 + i % 5)) / 256 : 1;
        gfx_vline(78 + i * 3, 42 - swing, swing * 2, colour);
    }

    sprite4(Images::Icon_Money, 78, 55);
    printNumber(player.getDollars(), 88, 56, Colour::Amber);
    sprite4(Images::Icon_Threat, 78, 65);
    text35(88 + printNumber(player.getThreatLevel(), 88, 66, Colour::Pale), 66, "%", Colour::Pale);

    // What they say.

    drawPlate(0, BoxY, 128, 128 - BoxY, Colour::Black, colour);
    print(getText(), 7, BoxY + 6, Colour::Pale, mapGameVars.letters);

    if (!isTalking()) {

        if (mapGameVars.message == Message::Game_Over_Success) {
            char text[8];
            *writeNumber(text, player.getDollars()) = 0;
            print(text, 7 + textWidth("WITH A BALANCE OF") + 5, BoxY + 6 + 27, Colour::Amber);
        }

        if (blink(40)) sprite4(Images::Pointer, 116, 116);

    }

}
