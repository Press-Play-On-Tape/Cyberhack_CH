#include "Game.h"

static constexpr int16_t CommercialX = 3, CommercialY = 14;
static constexpr int16_t SafeHouseX = 84, SafeHouseY = 16;
static constexpr int16_t SlumsX = 34, SlumsY = 60;
static constexpr int16_t PanelY = 112;

void map_Init() {

    Sound::play(Sound::Tune::Map);
    setGameState(GameState::Map);

}

static void invalid()               { Sound::play(Sound::Effect::InvalidChoice); }

// The first, then the second and the third, then round again.
static Message nextMessage(Message now, Message first) {

    const uint8_t last = static_cast<uint8_t>(first) + 2;
    return now < first || static_cast<uint8_t>(now) >= last ? first : static_cast<Message>(static_cast<uint8_t>(now) + 1);

}

static void travel(MapMenu to, Message &message, Message first) {

    mapGameVars.nextLocation = to;
    message = nextMessage(message, first);
    Sound::play(Sound::Effect::Choose);
    showMessage(message);

}

static uint8_t menuCount() {

    if (mapGameVars.currentLocation != mapGameVars.menu) return 1;              // MOVE HERE

    switch (mapGameVars.menu) {
        case MapMenu::CommercialDistrict:   return 3;
        case MapMenu::SlumsDistrict:        return 2;
        default:                            return cookie.data.gameSaved ? 4 : 3;
    }

}

static void chooseCommercial() {

    const uint8_t deck = mapGameVars.menu_Index + 1;

    if (player.getDeck(deck) || player.getDeckPrice(deck) > player.getDollars()) {
        invalid();
        return;
    }

    player.setDeck(deck, true);
    player.decDollars(player.getDeckPrice(deck));
    Sound::play(Sound::Effect::Success);
    fx::burst(fx::SPARK, 40, 54 + deck * 9, 20, 30, Colour::Amber);

    const uint8_t i = player.getFirstAvailDeck(true);
    if (i != Constants::No_Deck_Avail) mapGameVars.menu_Index = i - 1;

}

static void chooseSlums() {

    if (mapGameVars.menu_Index == 1) {
        mapGameVars.menu_Index = Constants::Map_Closed;
        return;
    }

    if (player.getDollars() < mapGameVars.threatPrice) {
        invalid();
        return;
    }

    player.decDollars(mapGameVars.threatPrice);
    mapGameVars.threatPrice = 40 + randomBetween(0, 5) * 5;
    player.decThreatLevel(10);
    Sound::play(Sound::Effect::Success);
    fx::floatText("-10%", 90, PanelY - 2, Colour::Moss);

}

static void chooseSafeHouse() {

    switch (mapGameVars.menu_Index) {

        case 0:
            switch (player.getRandomPuzzle(false)) {

                case Constants::Hack_None_Available:
                case Constants::Hack_Game_Over:
                    mapGameVars.hackingMessage = Message::Hack_None_Available;
                    break;

                default:
                    mapGameVars.hackingMessage = nextMessage(mapGameVars.hackingMessage, Message::Hacking_1);
                    break;

            }
            Sound::play(Sound::Effect::Choose);
            showMessage(mapGameVars.hackingMessage);
            break;

        case 1:
            mapGameVars.menu = MapMenu::CyberDeck;
            Sound::play(Sound::Effect::Choose);
            break;

        case 2:
            cookie.data.player = player;
            cookie.data.gameSaved = true;
            cookie.save();
            Sound::play(Sound::Effect::LoadSave);
            fx::floatText("SAVED", 86, 88, Colour::Moss);
            break;

        case 3:
            player = cookie.data.player;
            Sound::play(Sound::Effect::LoadSave);
            fx::floatText("LOADED", 86, 88, Colour::Moss);
            break;

    }

}

void map_Update() {

    const MapMenu menu = mapGameVars.menu;
    const uint8_t index = mapGameVars.menu_Index;

    if (index == Constants::Map_Closed) {

        if (justPressed(LEFT_BUTTON)) {
            mapGameVars.menu = menu == MapMenu::CommercialDistrict ? MapMenu::SlumsDistrict : static_cast<MapMenu>(static_cast<uint8_t>(menu) - 1);
        }
        else if (justPressed(RIGHT_BUTTON)) {
            mapGameVars.menu = menu == MapMenu::SlumsDistrict ? MapMenu::CommercialDistrict : static_cast<MapMenu>(static_cast<uint8_t>(menu) + 1);
        }
        else if (justPressed(DOWN_BUTTON)) {
            mapGameVars.menu = MapMenu::SlumsDistrict;
        }
        else if (justPressed(UP_BUTTON) && menu == MapMenu::SlumsDistrict) {
            mapGameVars.menu = MapMenu::CommercialDistrict;
        }
        else if (justPressed(A_BUTTON)) {
            mapGameVars.menu_Index = 0;
            Sound::play(Sound::Effect::Choose);
        }

    }
    else if (menu == MapMenu::CyberDeck) {

        if (justPressed(UP_BUTTON))                         player.decDeckIndex();
        else if (justPressed(DOWN_BUTTON))                  player.incDeckIndex();
        else if (justPressed(A_BUTTON | B_BUTTON))          mapGameVars.menu = MapMenu::SafeHouse;

    }
    else if (justPressed(B_BUTTON)) {
        mapGameVars.menu_Index = Constants::Map_Closed;
    }
    else if (justPressed(UP_BUTTON)) {
        if (index > 0) mapGameVars.menu_Index--;
    }
    else if (justPressed(DOWN_BUTTON)) {
        if (index < menuCount() - 1) mapGameVars.menu_Index++;
    }
    else if (justPressed(A_BUTTON)) {

        const bool here = mapGameVars.currentLocation == menu;

        switch (menu) {

            case MapMenu::CommercialDistrict:
                if (here) chooseCommercial();
                else travel(menu, mapGameVars.commercialDistrictMessage, Message::CommercialDistrict_1);
                return;

            case MapMenu::SlumsDistrict:
                if (here) chooseSlums();
                else travel(menu, mapGameVars.slumsDistrictMessage, Message::SlumsDistrict_1);
                return;

            default:
                if (here) chooseSafeHouse();
                else travel(menu, mapGameVars.safeHouseMessage, Message::SafeHouse_1);
                return;

        }

    }

    if (justPressed(UP_BUTTON | DOWN_BUTTON | LEFT_BUTTON | RIGHT_BUTTON)) Sound::play(Sound::Effect::Move);

}


// ----------------------------------------------------------------------------
//  The map.
//
static void label(const char *text, const char *under, int16_t centre, int16_t y, bool chosen) {

    const int16_t w = max(text35Width(text), text35Width(under)) + 8;

    drawPlate(centre - w / 2, y, w, 17, Colour::Black, chosen ? Colour::Glow : Colour::Deep);
    smallCentred(text, centre, y + 3, chosen ? Colour::Amber : Colour::Steel);
    smallCentred(under, centre, y + 9, chosen ? Colour::Amber : Colour::Steel);

}

void renderDistricts() {

    static const uint8_t Dim[16] = { 0, 5, 2, 2, 11, 11, 7, 3, 9, 7, 11, 3, 5, 10, 7, 15 };
    const MapMenu at = mapGameVars.menu == MapMenu::CyberDeck ? MapMenu::SafeHouse : mapGameVars.menu;

    gfx_clear(Colour::Night);

    // The roads, and cars along them.

    for (int16_t i = -176; i < 128; i += 16) {
        for (int16_t x = 0; x < 128; x += 2) {
            gfx_hline(x, i + x / 2, 2, Colour::Shadow);
            gfx_hline(x, i + 176 - x / 2, 2, Colour::Shadow);
        }
    }

    for (uint8_t i = 0; i < 12; i++) {
        const int16_t x = (frameCount / (1 + i % 2) + i * 43) & 127;
        const int16_t lane = (i * 5 % 13) * 16 - 64;
        const bool down = i & 1;
        gfx_hline(down ? x : 127 - x, lane + x / 2, 2, down ? Colour::Blood : Colour::Pale);
    }

    sprite4(Images::District_Commercial, CommercialX, CommercialY, at == MapMenu::CommercialDistrict ? nullptr : Dim);
    sprite4(Images::District_SafeHouse, SafeHouseX, SafeHouseY, at == MapMenu::SafeHouse ? nullptr : Dim);
    sprite4(Images::District_Slums, SlumsX, SlumsY, at == MapMenu::SlumsDistrict ? nullptr : Dim);

    label("COMMERCIAL", "DISTRICT", 25, 80, at == MapMenu::CommercialDistrict);
    label("SAFE", "HOUSE", 64, 4, at == MapMenu::SafeHouse);
    label("THE SLUMS", "DISTRICT", 105, 95, at == MapMenu::SlumsDistrict);

}

static void renderPanel() {

    gfx_fillRect(0, PanelY, 128, 128 - PanelY, Colour::Black);
    gfx_hline(0, PanelY, 128, Colour::Slate);

    sprite4(Images::Icon_Money, 4, PanelY + 5);
    char text[8];
    writeNumber(text, player.getDollars());
    print(text, 14, PanelY + 5, Colour::Amber);

    // The threat: ten lamps.

    const uint8_t threat = player.getThreatLevel();

    sprite4(Images::Icon_Threat, 46, PanelY + 5);
    for (uint8_t i = 0; i < 10; i++) {
        const uint8_t colour = i * 10 >= threat ? Colour::Shadow : i < 4 ? Colour::Moss : i < 7 ? Colour::Rust : Colour::Blood;
        gfx_fillRect(56 + i * 5, PanelY + 5, 4, 7, colour);
    }
    text35(109 + printNumber(threat, 109, PanelY + 6, Colour::Pale), PanelY + 6, "%", Colour::Pale);

}

static void option(uint8_t i, const char *text, int16_t x, int16_t y, uint8_t colour = Colour::Pale) {

    const bool chosen = i == mapGameVars.menu_Index;
    if (chosen) sprite4(Images::Pointer, x + (blink(24) ? 1 : 0), y + i * 10);
    print(text, x + 8, y + i * 10, chosen && colour == Colour::Pale ? Colour::Amber : colour);

}

static void popup(int16_t x, int16_t y, int16_t w, int16_t h, const char *title) {

    dropShadow(x, y, w, h);
    drawPlate(x, y, w, h, Colour::Black, Colour::Steel);
    drawSlab(x + 6, y + 3, w - 16, 10, Colour::Deep);
    print(title, x + 14, y + 5, Colour::Pale);

}

// Decks and prices: the seller stands to the right.
static void popupWithSeller(const char *title) {

    popup(2, 22, 124, 72, title);
    sprite4(Images::Portrait_Terry, 76, 27);
    if (frameCount % 200 < 60 && blink(12)) sprite4(Images::Portrait_Terry_Talk, 76 + 18, 27 + 30);

}

static const char *writeDeck(char *text, uint8_t deck) {

    if (deck == 0) return "NO DECK";
    text[0] = 'D'; text[1] = 'E'; text[2] = 'C'; text[3] = 'K'; text[4] = ' '; text[5] = 'V'; text[6] = '0' + deck; text[7] = 0;
    return text;

}

void map_Render() {

    renderDistricts();

    // An arrow over the one chosen.

    const int16_t bob = blink(24) ? 0 : 2;
    const MapMenu at = mapGameVars.menu;

    if (at == MapMenu::CommercialDistrict)      sprite4(Images::Map_Arrow, CommercialX + 21, CommercialY - 9 + bob);
    else if (at == MapMenu::SlumsDistrict)      sprite4(Images::Map_Arrow, SlumsX + 26, SlumsY - 5 + bob);
    else                                        sprite4(Images::Map_Arrow, SafeHouseX + 21, SafeHouseY - 11 + bob);

    // Where you are.

    static const int16_t Here[3][2] = { { CommercialX + 27, CommercialY + 61 }, { SafeHouseX + 22, SafeHouseY + 50 }, { SlumsX + 34, SlumsY + 42 } };
    const int16_t *here = Here[static_cast<uint8_t>(mapGameVars.currentLocation)];
    const uint8_t ring = (frameCount / 3) % 14;
    gfx_rect(here[0] - ring, here[1] - ring / 2, ring * 2 + 1, ring + 1, Colour::Glow);

    renderPanel();

    if (mapGameVars.menu_Index == Constants::Map_Closed) return;

    if (at != MapMenu::CyberDeck && mapGameVars.currentLocation != at) {

        popup(25, 42, 78, 34, "TRAVEL");
        option(0, "MOVE HERE", 33, 61);
        return;

    }

    char text[12];

    switch (at) {

        case MapMenu::CommercialDistrict:
            popupWithSeller("DECKS");
            for (uint8_t i = 0; i < 3; i++) {
                const bool sold = player.getDeck(i + 1);
                const bool dear = player.getDeckPrice(i + 1) > player.getDollars();
                option(i, writeDeck(text, i + 1), 8, 44, sold || dear ? Colour::Steel : Colour::Pale);
                if (sold) text35(56, 45 + i * 10, "SOLD", Colour::Blood);
                else printNumber(player.getDeckPrice(i + 1), 57, 45 + i * 10, dear ? Colour::Blood : Colour::Moss);
            }
            text35(10, 80, "MORE CLUES,\nMORE MONEY", Colour::Ice);
            break;

        case MapMenu::SlumsDistrict:
            popupWithSeller("TERRY B.");
            text35(10, 42, "LOWER THREAT\nBY 10% FOR", Colour::Pale);
            sprite4(Images::Icon_Money, 52, 48);
            printNumber(mapGameVars.threatPrice, 61, 49, player.getDollars() < mapGameVars.threatPrice ? Colour::Blood : Colour::Moss);
            option(0, "YES", 10, 62);
            option(1, "NO", 10, 62);
            break;

        case MapMenu::SafeHouse:
            popup(22, 34, 84, 64, "SAFE HOUSE");
            option(0, "HACKING", 30, 53);
            option(1, "CYBERDECKS", 30, 53);
            option(2, "SAVE", 30, 53);
            if (cookie.data.gameSaved) option(3, "LOAD", 30, 53);
            break;

        case MapMenu::CyberDeck:
            popup(14, 34, 100, 64, "CYBERDECKS");
            for (uint8_t i = 0, row = 0; i < Constants::Max_Deck_Count; i++) {

                if (!player.getDeck(i)) continue;

                const int16_t y = 53 + row * 10;
                const uint8_t done = player.getHackSuccess(i), most = player.getHackSuccess_Max(i);
                const bool chosen = i == player.getDeckIndex();

                if (chosen) sprite4(Images::Pointer, 22, y);
                print(writeDeck(text, i), 30, y, chosen ? Colour::Amber : Colour::Pale);
                gfx_rect(69, y + 1, 18, 5, Colour::Deep);
                gfx_fillRect(70, y + 2, 16 * done / most, 3, done == most ? Colour::Moss : Colour::Ice);
                char *end = writeNumber(text, done);
                *end++ = '/';
                writeNumber(end, most);
                text35(90, y + 1, text, Colour::Pale);
                row++;

            }
            break;

    }

}
