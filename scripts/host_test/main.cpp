// Plays Cyberhack on this computer (not the board): see run.sh. The game and the
// CHGame library's drawing, particles, palette and saving are the real ones; only
// CHGfx (the screen), the buttons and the sound are stand-ins. Nothing is heard.
//
// An autopilot presses the buttons. Every frame it checks the game against rules
// written out again here, and it stops on any undefined behaviour or drawing outside
// the screen.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <set>
#include <string>
#include <vector>
#include "src/Game.h"
#include "CHGfx_internal.h"

uint32_t hostMicros = 0;
constexpr int FB = GFX_FB_STRIDE * GFX_H, GUARD = 4096, SCRATCH = 1024;
static uint8_t screen[GUARD + FB + GUARD] __attribute__((aligned(4)));
uint8_t * const gfx_fb = screen + GUARD;
uint16_t gfx_pal[16];
GfxClip gfx__clip = { 0, 0, GFX_W, GFX_H };
static long frames = 0;

static void fail(const std::string &what) { fprintf(stderr, "FAILED at frame %ld, state %d: %s\n", frames, (int)gameState, what.c_str()); exit(1); }
#define expect(ok, what) do { if (!(ok)) fail(what); } while (0)

// --- the screen ------------------------------------------------------------------------

void gfx_setPalette(const uint16_t *p, int n) { memcpy(gfx_pal, p, n * 2); }
void gfx_pixel(int x, int y, uint8_t c) {
    expect(c < 16, "a colour over 15");
    if (x < gfx__clip.x0 || y < gfx__clip.y0 || x >= gfx__clip.x1 || y >= gfx__clip.y1) return;
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
void gfx_clear(uint8_t c) { memset(gfx_fb, c * 17, FB); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) gfx_pixel(x + i, y + j, c); }
void gfx_hline(int x, int y, int w, uint8_t c) { gfx_fillRect(x, y, w, 1, c); }
void gfx_vline(int x, int y, int h, uint8_t c) { gfx_fillRect(x, y, 1, h, c); }
void gfx_rect(int x, int y, int w, int h, uint8_t c) { gfx_hline(x, y, w, c); gfx_hline(x, y + h - 1, w, c); gfx_vline(x, y, h, c); gfx_vline(x + w - 1, y, h, c); }
void gfx_line(int, int, int, int, uint8_t) { fail("gfx_line"); }
void gfx_scroll(int y0, int h, int dx, int dy, int fill) {
    static uint8_t old[FB]; memcpy(old, gfx_fb, FB);
    for (int y = y0; y < y0 + h; y++) for (int x = 0; x < 128; x++) {
        int fx = x - dx, fy = y - dy; bool in = fx >= 0 && fx < 128 && fy >= y0 && fy < y0 + h;
        if (!in && fill < 0) continue;
        uint8_t b = in ? old[fy * GFX_FB_STRIDE + fx / 2] : 0; gfx_pixel(x, y, in ? (fx & 1 ? b >> 4 : b & 15) : fill);
    }
}
void gfx_resetClip() { gfx__clip = { 0, 0, GFX_W, GFX_H }; }
void gfx_setClip(int x, int y, int w, int h) {
    auto in = [](int v) { return (int16_t)(v < 0 ? 0 : v > 128 ? 128 : v); };
    gfx__clip = { in(x), in(y), in(x + w), in(y + h) };
}
static uint8_t scratch[SCRATCH + GUARD] __attribute__((aligned(4)));
uint8_t *gfx_chunkScratch() { return scratch; }
static void checkGuards() {
    static const uint8_t zero[GUARD] = {};
    expect(!memcmp(screen, zero, GUARD) && !memcmp(screen + GUARD + FB, zero, GUARD), "drew outside the screen's memory");
    expect(!memcmp(scratch + SCRATCH, zero, GUARD), "ran past the 1 KB scratch");
}

static int shotCount = 0;
static bool picturing = true;                                         // the first part only
static void shot(const std::string &name) {
    static std::set<std::string> taken;
    if (!picturing || !taken.insert(name).second) return;
    shotCount++;
    FILE *f = fopen(("shots/" + name + ".ppm").c_str(), "wb");
    expect(f, "shots/ is missing");
    fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint8_t b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
        uint16_t c = gfx_pal[(x & 1) ? b >> 4 : b & 15];
        uint8_t rgb[3] = { (uint8_t)((c >> 12) * 17), (uint8_t)((c >> 7 & 15) * 17), (uint8_t)((c >> 1 & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

// --- the buttons -------------------------------------------------------------------------

static uint8_t nextButtons = 0;
uint8_t chgame_readButtons() { return nextButtons; }

// --- the rules, written out again ----------------------------------------------------------

static long hacks = 0, breached = 0, hopeless = 0, walks = 0, captured = 0, hides = 0, lampsCut = 0, doorsOpened = 0, winsSeen = 0, lossesSeen = 0;
static long hopelessIn[20];
static uint32_t messagesSeen = 0, decksSeen = 0, tablesSeen = 0;

static int worth(int length) { return length == 2 ? 3 : length == 3 ? 8 : length == 4 ? 15 : length == 5 ? 30 : 0; }
static int scoreOf(const uint8_t *picked, int n) {
    int total = 0; Objectives &all = hackGameVars.objectives;
    for (int i = 0; i < all.getCount(); i++) { Objective &o = all.getObjective(i); if (std::search(picked, picked + n, o.getCells(), o.getCells() + o.getLength()) != picked + n) total += worth(o.getLength()); }
    return total;
}
static void checkHack() {
    Grid &g = hackGameVars.grid; int n = g.getSelectionCount();
    expect(n <= g.getBufferSize() && g.getBufferSize() <= 7, "the buffer");
    expect(g.getX() < g.getSize() && g.getY() < g.getSize(), "off the grid");
    expect(hackGameVars.targetAchieved == scoreOf(g.getSelections(), n), "the hack's score");
    expect(g.getObjX() < hackGameVars.objectives.getObjective(g.getObjY()).getLength(), "past the end of a clue");
    int used = 0; for (int y = 0; y < g.getSize(); y++) for (int x = 0; x < g.getSize(); x++) used += g.getCell_Selection(x, y) != 255;
    expect(used == n, "cells used");
}
static void checkPlayer() {
    expect(player.getThreatLevel() <= 100 && player.getMemory() <= 6 && player.getHealth() <= 192, "the player's numbers");
    for (int i = 0; i < 4; i++) expect(player.getHackSuccess(i) <= player.getHackSuccess_Max(i), "too many hacks in a deck");
    expect(player.getDeck(player.getDeckIndex()), "using a deck not owned");
}

static void frame(uint8_t buttons, bool draw = true) {
    frames++; hostMicros += 20000 + rand() % 7; nextButtons = buttons;
    chgame.frameCount++; chgame.pollButtons();
    pal::tick(); audio::update(); game_Update(); cookie.flush();
    if (gameState == GameState::Hack) checkHack();
    checkPlayer();
    if (gameState == GameState::Message) messagesSeen |= 1u << (int)mapGameVars.message;
    if (!draw) return;
    memset(scratch, 0xA5, SCRATCH);
    game_Render();
    expect(gfx__clip.x1 == 128 && gfx__clip.y1 == 128 && !gfx__clip.x0 && !gfx__clip.y0, "the clip was left on");
    checkGuards();
    pal::commit();
}
static void press(uint8_t b) { frame(b); frame(0); }
static void idle(int n) { while (n--) frame(0); }
static void waitTV() { int n = 0; while (gameState == GameState::TV) { frame(0); if (n == 12 || n == 20) shot("tv_" + std::to_string(n)); expect(++n < 60, "the TV never came on"); } }

// --- the autopilot -----------------------------------------------------------------------------

static bool shooting = false, careful = true;

static void readMessage() {                                          // wait for it, then go on
    waitTV(); expect(gameState == GameState::Message, "a message");
    Message m = mapGameVars.message; std::string name = "message_" + std::to_string((int)m);
    if (shooting) { idle(17); shot(name + "_talking"); idle(150); shot(name); } else press(B_BUTTON);
    expect(mapGameVars.message == m && gameState == GameState::Message, "B went past the message");
    press(A_BUTTON); waitTV();
}

static uint8_t street() {
    StealthGameVars &s = stealthGameVars; static int hiding = 0;
    if (player.getShowReticle()) {
        if (frameCount % 2 || (shooting && frameCount % 40)) return 0;
        const ReticleTarget &t = s.reticleTargets[s.reticleTargetIdx]; static int turns = 0;
        if (t.type == TargetType::LightPole ? ++turns % 4 > 0 : ++turns % 4 == 0) { (t.type == TargetType::Door ? doorsOpened : lampsCut)++; return A_BUTTON; }
        return RIGHT_BUTTON;
    }
    int ahead = 999; for (Guard &g : s.guards) { int d = g.getX() + s.world.buildingXPos - player.getX(); if (!g.isDazedAndConfused() && d > -40) ahead = std::min(ahead, abs(d)); }
    if (player.isHiddenOrCrouching()) { if (++hiding < 300 && ahead < 70) return 0; hiding = 0; return RIGHT_BUTTON; }
    hiding = 0;
    for (Building &b : s.buildings) { int at = player.getX() - s.world.buildingXPos; if (b.type != BuildingType::Terminal && careful && ahead < 70 && b.getDoorOpen() && at > b.x && at < b.x + 10) return frameCount % 2 ? UP_BUTTON : 0; }
    if (careful && ahead < 60 && frameCount % 2 == 0) {
        if (player.getMemory() >= 3 && s.reticleTargetCount) return A_BUTTON;
        uint8_t b = frameCount % 4 ? UP_BUTTON : DOWN_BUTTON; return b;
    }
    return RIGHT_BUTTON;
}
static bool walk() {                                                 // true: arrived
    waitTV(); expect(gameState == GameState::Stealth, "the street"); walks++;
    int n = 0; bool wasHidden = false;
    while (gameState == GameState::Stealth && player.getHealth()) {
        frame(street(), shooting || n % 4 == 0); expect(++n < 60000, "lost in the street");
        bool h = player.isHiddenOrCrouching(); if (h && !wasHidden) hides++; wasHidden = h;
        if (shooting) {
            if (n % 97 == 60) shot("street_" + std::to_string(walks) + "_" + std::to_string(n));
            if (player.getShowReticle() && frameCount % 40 == 20) shot("reticle_" + std::to_string(walks) + "_" + std::to_string(n));
            if (h && n % 20 == 10) shot(player.getMovement() == Movement::Hidden ? "hidden" : "crouching");
            if (stealthGameVars.questionCount > 200 && n % 9 == 0) shot("lamp_out");
            if (stealthGameVars.distToGuard < 26 && n % 20 == 0) shot("danger_" + std::to_string(walks));
        }
    }
    if (gameState == GameState::Stealth) {
        captured++; idle(shooting ? 60 : 3); shot("captured");
        int threat = player.getThreatLevel(), by = mapGameVars.nextLocation == MapMenu::CommercialDistrict ? 10 : 5;
        press(A_BUTTON); expect(player.getThreatLevel() == std::min(100, threat + by), "the threat for being caught");
        waitTV(); return false;
    }
    waitTV(); expect(gameState == GameState::Map && mapGameVars.currentLocation == mapGameVars.nextLocation, "arrived");
    return true;
}

// The best that can be made of a hack: every way through the grid.
static std::vector<std::pair<int, int>> best, path; static int bestScore;
static void search(uint8_t *picked, int n, int x, int y) {
    Grid &g = hackGameVars.grid;
    int score = scoreOf(picked, n); if (score > bestScore) { bestScore = score; best = path; }
    if (n == g.getBufferSize()) return;
    for (int i = 0; i < g.getSize(); i++) {
        int nx = n % 2 ? x : i, ny = n % 2 ? i : y;                   // along the top row, then down a column, along a row...
        if (std::count(path.begin(), path.end(), std::make_pair(nx, ny))) continue;
        path.push_back({ nx, ny }); picked[n] = g.getCell(nx, ny); search(picked, n + 1, nx, ny); path.pop_back();
    }
}

static void hack(bool clever) {                                       // from its first frame to the map, or an ending
    waitTV(); expect(gameState == GameState::Hack, "the hack"); hacks++; tablesSeen |= 1u << player.getHackIndex();
    Grid &g = hackGameVars.grid; std::string name = "hack_" + std::to_string(g.getSize()) + "_";
    bestScore = 0; best.clear(); path.clear(); uint8_t picked[8]; search(picked, 0, 0, 0);
    if (bestScore < g.getTarget()) { hopeless++; hopelessIn[player.getHackIndex()]++; }
    idle(shooting ? 40 : 2); shot(name + "start");
    press(B_BUTTON); for (int i = 0; i < 6; i++) press(RIGHT_BUTTON); for (int i = 0; i < 6; i++) press(DOWN_BUTTON);
    if (shooting) { while (!(frameCount % 32 > 20)) frame(0); shot(name + "clues"); }
    press(B_BUTTON);
    int n = 0;
    while (gameState == GameState::Hack) {
        int k = g.getSelectionCount();
        if (clever && k < (int)best.size()) {
            int x = best[k].first, y = best[k].second;
            press(g.getX() < x ? RIGHT_BUTTON : g.getX() > x ? LEFT_BUTTON : g.getY() < y ? DOWN_BUTTON : g.getY() > y ? UP_BUTTON : A_BUTTON);
            if (shooting && k > 1) { idle(6); shot(name + "pick_" + std::to_string(k)); }
        }
        else if (rand() % 3) press((uint8_t[]){ LEFT_BUTTON, RIGHT_BUTTON, UP_BUTTON, DOWN_BUTTON }[rand() % 4]);
        else if (rand() % 40) press(A_BUTTON);
        else idle(3000);                                             // run out of time
        expect(++n < 4000, "a hack that never ends");
    }
    expect(gameState == GameState::HackOver, "the hack's end");
    int score = scoreOf(g.getSelections(), g.getSelectionCount()); expect(score == hackGameVars.targetAchieved, "the final score");
    bool won = score >= g.getTarget(); idle(shooting ? 40 : 10); shot(won ? "hackover_won" : "hackover_lost");
    press(A_BUTTON); idle(100); shot(won ? "score_won" : "score_lost");
    int dollars = player.getDollars(), threat = player.getThreatLevel(), deck = player.getHackIndex() / 5, had = player.getHackSuccess(deck);
    press(A_BUTTON);
    expect(player.getDollars() == dollars + score, "paid");
    expect(player.getThreatLevel() == (won ? threat : std::min(100, threat + 10)), "the threat after a hack");
    expect((int)player.getHackSuccess(deck) == had + won, "the hack wasn't counted in its deck");
    if (won) { breached++; decksSeen |= 1u << deck; }
    readMessage();
}

static void openMenu(MapMenu to) {
    idle(shooting ? 25 : 1);
    if (mapGameVars.menu == to && mapGameVars.menu_Index != 255) return;
    int n = 0;
    while (mapGameVars.menu_Index != 255 || mapGameVars.menu == MapMenu::CyberDeck) { press(B_BUTTON); expect(++n < 5, "a menu that won't close"); }
    if (shooting) { idle(9); shot("map_" + std::to_string((int)mapGameVars.menu)); }
    while (mapGameVars.menu != to) { press(RIGHT_BUTTON); expect(++n < 9, "a district out of reach"); }
    press(A_BUTTON);
}
static void choose(int i) {
    int n = 0; while (mapGameVars.menu_Index != i) { press(mapGameVars.menu_Index < i ? DOWN_BUTTON : UP_BUTTON); expect(++n < 9, "a menu line out of reach"); }
    if (shooting) { idle(30); shot("menu_" + std::to_string((int)mapGameVars.menu) + "_" + std::to_string(i) + (mapGameVars.menu == mapGameVars.currentLocation ? "" : "_move")); }
    press(A_BUTTON);
}
static void go(MapMenu to) {
    while (gameState == GameState::Map && mapGameVars.currentLocation != to) { openMenu(to); choose(0); readMessage(); walk(); }
}

// Whether the game is won, or lost.
static bool wholeGame(bool clever) {
    int n = 0;
    while (gameState != GameState::Title && gameState != GameState::Credits) {
        expect(++n < 3000, "a game that never ends");
        if (gameState == GameState::Message || gameState == GameState::TV) {
            waitTV(); if (gameState != GameState::Message) continue;
            Message m = mapGameVars.message; readMessage();
            if (m == Message::Hacking_1 || m == Message::Hacking_2 || m == Message::Hacking_3) hack(clever);
            continue;
        }
        expect(gameState == GameState::Map, "on the map");
        if (clever && player.getThreatLevel() >= 50 && player.getDollars() >= 65) {
            go(MapMenu::SlumsDistrict); if (gameState != GameState::Map) continue;
            openMenu(MapMenu::SlumsDistrict); int t = player.getThreatLevel(), d = player.getDollars(), p = mapGameVars.threatPrice;
            choose(0); shot("threat_down"); expect(player.getDollars() == d - p && player.getThreatLevel() == std::max(0, t - 10), "Terry's price");
            continue;
        }
        int deck = -1; for (int i = 0; i < 4; i++) if (player.getDeck(i) && player.getHackSuccess(i) < player.getHackSuccess_Max(i)) { deck = i; break; }
        if (deck < 0) {                                              // buy one
            int buy = 1; while (buy < 4 && player.getDeck(buy)) buy++;
            expect(buy < 4, "nothing left to do");
            go(MapMenu::CommercialDistrict); if (gameState != GameState::Map) continue;
            openMenu(MapMenu::CommercialDistrict); int d = player.getDollars(); choose(buy - 1); if (shooting) { idle(6); shot("bought"); }
            expect(d < (int)player.getDeckPrice(buy) || (player.getDeck(buy) && player.getDollars() == d - player.getDeckPrice(buy)), "bought a deck");
            if (!player.getDeck(buy)) return false;                   // (a dead end the game should not allow)
            continue;
        }
        go(MapMenu::SafeHouse); if (gameState != GameState::Map) continue;
        openMenu(MapMenu::SafeHouse);
        if (player.getDeckIndex() != deck) {
            choose(1); int k = 0; while (player.getDeckIndex() != deck) { press(player.getDeckIndex() < deck ? DOWN_BUTTON : UP_BUTTON); expect(++k < 5, "a deck out of reach"); }
            if (shooting) { idle(30); shot("decks_" + std::to_string(deck)); } press(B_BUTTON); expect(mapGameVars.menu == MapMenu::SafeHouse, "back from the decks");
        }
        choose(0); expect(gameState == GameState::Message, "off to hack"); 
    }
    bool won = gameState == GameState::Credits;
    if (won) { winsSeen++; idle(90); shot("credits_won"); press(A_BUTTON); } else lossesSeen++;
    expect(gameState == GameState::Title, "back to the title");
    return won;
}

static void begin(bool saved) {                                       // from the title: BREACH, or CONTINUE
    idle(3); int line = saved ? 0 : cookie.data.gameSaved ? 1 : 0;
    for (int i = 0; i < 5; i++) press(UP_BUTTON); for (int i = 0; i < line; i++) press(DOWN_BUTTON);
    press(A_BUTTON); expect(gameState == GameState::TV, "the game began");
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 4; int part = argc > 2 ? atoi(argv[2]) : 1;
    srand(part); picturing = part == 1;

    pal::init(Palettes::Splash); pal::setCycling(false); game_Setup();
    for (int i = 0; i < 90; i++) { frame(0); if (i % 20 == 10) shot("splash_" + std::to_string(i / 20)); }
    press(A_BUTTON); expect(gameState == GameState::Title, "the title");
    seedRandom(part * 7919);
    for (int i = 0; i < 200; i++) { frame(0); if (i == 6 || i == 14 || i == 24 || i == 64) shot("title_in_" + std::to_string(i)); if (i == 110) shot("title"); }

    // The sound setting is saved; then the credits.
    press(DOWN_BUTTON); press(A_BUTTON); press(A_BUTTON); expect(cookie.data.sound == Cookie::Sound_Off, "sound off");
    cookie.load(); expect(cookie.data.sound == Cookie::Sound_Off, "sound off, saved"); press(A_BUTTON); expect(cookie.data.sound == Cookie::Sound_All, "sound on");
    press(DOWN_BUTTON); press(A_BUTTON); expect(gameState == GameState::Credits, "the credits"); idle(80); shot("credits"); press(B_BUTTON);

    // Every letter used is in art/Font.png, and every message fits its box.
    for (const char *c = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!':"; *c; c++) expect(Images::Font[*c - '!'][0], std::string("no letter ") + *c);
    idle(40);                                                         // (the title has finished opening)
    for (int m = 1; m < (int)Message::COUNT; m++) {
        showMessage((Message)m); press(B_BUTTON); while (frameCount % 40 > 15) frame(0); shot("text_" + std::to_string(m));
        for (int y = 83; y < 116; y++) for (int x = 123; x < 126; x++) expect(((gfx_fb[y * GFX_FB_STRIDE + x / 2] >> (x & 1) * 4) & 15) == 0, "message too wide: " + std::to_string(m));
        for (int x = 8; x < 110; x++) expect(((gfx_fb[121 * GFX_FB_STRIDE + x / 2] >> (x & 1) * 4) & 15) == 0, "message too long: " + std::to_string(m));
    }

    // In a door, and at Terry's.
    stealth_Init(); setGameState(GameState::Stealth);
    stealthGameVars.buildings[0].x = 55; for (Guard &g : stealthGameVars.guards) g.setX(400);
    stealthGameVars.buildings[0].door = 1; idle(3); for (int d = 0; d < 4; d++) { idle(2); shot("door_" + std::to_string(d)); }
    idle(12); press(UP_BUTTON); expect(player.getMovement() == Movement::Hidden, "hid in the door"); idle(30); shot("hidden");
    for (int i = 0; i < 700 && player.getMovement() == Movement::Hidden; i++) frame(0); expect(player.getMovement() != Movement::Hidden, "the door shut on them");
    mapGameVars = MapGameVars(); mapGameVars.menu = mapGameVars.currentLocation = MapMenu::SlumsDistrict; mapGameVars.menu_Index = 0;
    player.setDollars(60); player.incThreatLevel(40); map_Init(); idle(40); shot("terry"); press(A_BUTTON); idle(8); shot("terry_paid");
    expect(player.getDollars() == 10 && player.getThreatLevel() == 30, "Terry's price"); title_Init();

    // A new game: save it, spoil it, load it; then go on from the title.
    shooting = part == 1; begin(false); readMessage(); readMessage(); readMessage();
    expect(gameState == GameState::Map && mapGameVars.currentLocation == MapMenu::SafeHouse && player.getDollars() == 0, "a new game's map");
    idle(60); shot("map");
    player.setDollars(123); openMenu(MapMenu::SafeHouse); choose(2); shot("saved"); expect(cookie.data.gameSaved, "saved");
    player.setDollars(5); choose(3); expect(player.getDollars() == 123, "loaded");
    cookie = Cookie(); cookie.load(); title_Init(); idle(70); shot("title_continue");
    begin(true); waitTV(); expect(gameState == GameState::Map && player.getDollars() == 123, "went on with the saved game");
    player.setDollars(0); wholeGame(true);

    for (int g = 1; g < n; g++) {
        shooting = part == 1 && g < 2; careful = g % 3 != 2; begin(false);
        expect(player.getDollars() == 0 && player.getThreatLevel() == 0 && !player.getDeck(1), "a new game starts from nothing");
        wholeGame(g % 2 == 0);
    }
    printf("part %d: won %ld lost %ld | hacks %ld, breached %ld, can't be done %ld, tables %05x | walks %ld, caught %ld, hid %ld, lamps %ld, doors %ld | messages %06x | %ld frames, %d shots, save %zu of %d bytes\n",
           part, winsSeen, lossesSeen, hacks, breached, hopeless, tablesSeen, walks, captured, hides, lampsCut, doorsOpened, messagesSeen, frames, shotCount, sizeof(Cookie::Data), save::MAX_DATA);
    for (int i = 0; i < 20; i++) if (hopelessIn[i]) printf("    table %d: %ld that can't be done\n", i, hopelessIn[i]);
}
