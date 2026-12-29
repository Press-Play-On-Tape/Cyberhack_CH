#include "Game.h"

using namespace Layout;

static uint8_t scoreShown;                                          // rows of the score, so far
static bool lost;                                                   // this frame: a hack can't be done any more

// How many of full's cells, running up to its end, begin sub. All of sub's if they are anywhere in it.
static uint8_t isSubArray(const uint8_t full[], const uint8_t sub[], uint8_t fullLength, uint8_t subLength) {

    uint8_t i = 0;
    uint8_t j = 0;

    while (i < fullLength && j < subLength) {

        if (full[i] == sub[j]) {

            i++;
            j++;

            if (i == fullLength) return j;
            if (j == subLength) return subLength;

        }
        else {
            i = i - j + 1;
            j = 0;
        }

    }

    return 0;

}

static uint8_t getProgress(Objective &objective) {

    Grid &grid = hackGameVars.grid;
    return isSubArray(grid.getSelections(), objective.getCells(), grid.getSelectionCount(), objective.getLength());

}

static bool isInstalled(Objective &objective)   { return getProgress(objective) == objective.getLength(); }

static bool isFailed(Objective &objective) {

    Grid &grid = hackGameVars.grid;
    return objective.getLength() - getProgress(objective) > grid.getBufferSize() - grid.getSelectionCount();

}

static void countHacks() {

    hackGameVars.installedHacks = 0;
    hackGameVars.failedHacks = 0;
    hackGameVars.targetAchieved = 0;

    for (uint8_t i = 0; i < hackGameVars.objectives.getCount(); i++) {

        Objective &objective = hackGameVars.objectives.getObjective(i);

        if (isInstalled(objective)) {
            hackGameVars.installedHacks++;
            hackGameVars.targetAchieved += objective.getScore();
        }
        else if (isFailed(objective)) {
            hackGameVars.failedHacks++;
        }

    }

}

// Swaps the puzzle's numbers for others, the same all over.
static void renumber() {

    static uint8_t swaps[256];
    Grid &grid = hackGameVars.grid;
    Objectives &objectives = hackGameVars.objectives;

    for (uint16_t i = 0; i < 256; i++) swaps[i] = i;

    for (uint16_t i = 0; i < 256; i++) {
        const uint8_t a = randomBetween(0, 255), b = randomBetween(0, 255);     // 255 is Grid_Blank: it stays
        const uint8_t c = swaps[a];
        swaps[a] = swaps[b];
        swaps[b] = c;
    }

    for (uint8_t y = 0; y < grid.getSize(); y++) {
        for (uint8_t x = 0; x < grid.getSize(); x++) grid.setCell(x, y, swaps[grid.getCell(x, y)]);
    }

    for (uint8_t y = 0; y < objectives.getCount(); y++) {
        Objective &objective = objectives.getObjective(y);
        for (uint8_t x = 0; x < objective.getLength(); x++) objective.setCell(x, swaps[objective.getCell(x)]);
    }

}

void hack_Init() {

    const uint8_t *hack = Hacks::hacks[player.getHackIndex()];
    uint8_t contiguous = 0;

    hackGameVars.grid.clear();
    hackGameVars.grid.setSize(*hack++);
    hackGameVars.grid.setBufferSize(*hack++);
    hackGameVars.timer = hackGameVars.timerMax = *hack++;
    hackGameVars.timerStart = false;
    hackGameVars.selectionMode = SelectionMode::Grid;
    hackGameVars.objectives.clear();

    const uint8_t clues = *hack++;
    const uint8_t maxNumber = *hack++;
    hackGameVars.grid.setTarget(*hack++);

    for (uint8_t i = 0; i < clues; i++) {

        const uint8_t length = *hack++;
        const uint8_t maxValue = *hack++;
        const uint8_t overlap = *hack++;
        const uint8_t overlapIdx = *hack++;

        if (i == 0 || overlap != Constants::No_Hack_Id) contiguous++;
        hackGameVars.objectives.generate(i, length, maxValue, overlap, overlapIdx);

    }

    hackGameVars.grid.placeObjectives(hackGameVars.objectives, contiguous, maxNumber);
    hackGameVars.objectives.shuffle();
    renumber();
    countHacks();
    Sound::play(Sound::Tune::Hack);

}

// Along the row or the column, over the cells that are gone.
static void moveInGrid() {

    Grid &grid = hackGameVars.grid;
    const bool column = grid.getSelectionType() == SelectionType::Column;
    const bool back = justPressed(column ? UP_BUTTON : LEFT_BUTTON), on = justPressed(column ? DOWN_BUTTON : RIGHT_BUTTON);

    if (!back && !on) return;

    int8_t x = grid.getX(), y = grid.getY();

    while (true) {

        (column ? y : x) += back ? -1 : 1;
        if (x < 0 || y < 0 || x >= grid.getSize() || y >= grid.getSize()) return;

        if (grid.getCell_Selection(x, y) == Constants::Grid_Blank) {
            grid.setX(x);
            grid.setY(y);
            Sound::play(Sound::Effect::Move);
            return;
        }

    }

}

static int16_t cellX(uint8_t x)     { return Grid_X + (Constants::Grid_Max_Size - hackGameVars.grid.getSize()) * Cell_W / 2 + x * Cell_W; }
static int16_t cellY(uint8_t y)     { return Grid_Y + (Constants::Grid_Max_Size - hackGameVars.grid.getSize()) * Cell_H / 2 + y * Cell_H; }

static void chooseCell() {

    Grid &grid = hackGameVars.grid;
    if (grid.getCell_Selection(grid.getX(), grid.getY()) != Constants::Grid_Blank) return;

    const uint8_t installed = hackGameVars.installedHacks, failed = hackGameVars.failedHacks;

    fx::burst(fx::SPARK, cellX(grid.getX()) + 6, cellY(grid.getY()) + 5, 8, 20, Colour::Ice);
    hackGameVars.timerStart = true;
    grid.select();
    countHacks();

    if (installed != hackGameVars.installedHacks) {
        Sound::play(Sound::Effect::Success);
        audio::led(audio::LED_BLINK);
    }
    else if (failed != hackGameVars.failedHacks) {
        Sound::play(Sound::Effect::Failure);
        fx::shake(6, 2);
        lost = true;
    }
    else {
        Sound::play(Sound::Effect::Choose);
    }

}

static void moveInObjectives() {

    Grid &grid = hackGameVars.grid;
    uint8_t x = grid.getObjX(), y = grid.getObjY();

    if (justPressed(LEFT_BUTTON) && x > 0)                                              x--;
    if (justPressed(RIGHT_BUTTON))                                                      x++;
    if (justPressed(UP_BUTTON) && y > 0)                                                y--;
    if (justPressed(DOWN_BUTTON) && y < hackGameVars.objectives.getCount() - 1)         y++;

    const uint8_t last = hackGameVars.objectives.getObjective(y).getLength() - 1;
    if (x > last) x = last;

    if (x != grid.getObjX() || y != grid.getObjY()) Sound::play(Sound::Effect::Move);
    grid.setObjX(x);
    grid.setObjY(y);

}

static void endHack(HackEnd end) {

    hackGameVars.end = end;
    hackGameVars.selectionMode = SelectionMode::Grid;
    Sound::play(Sound::Tune::None);
    Sound::play(hackGameVars.targetAchieved >= hackGameVars.grid.getTarget() ? Sound::Effect::Coin : Sound::Effect::Failure);
    setGameState(GameState::HackOver);

}

void hack_Update() {

    // Its seconds are 30 frames, as on the Arduboy: a little short.

    if (everyFrames(30) && hackGameVars.timerStart && hackGameVars.timer > 0) {
        hackGameVars.timer--;
        if (hackGameVars.timer < 6) Sound::play(Sound::Effect::Tick);
    }

    if (justPressed(B_BUTTON)) {
        hackGameVars.selectionMode = hackGameVars.selectionMode == SelectionMode::Grid ? SelectionMode::Objectives : SelectionMode::Grid;
        Sound::play(Sound::Effect::Move);
    }
    else if (hackGameVars.selectionMode == SelectionMode::Objectives) {
        moveInObjectives();
    }
    else {
        moveInGrid();
        if (justPressed(A_BUTTON)) chooseCell();
    }

    if (hackGameVars.timer == 0) {
        endHack(HackEnd::Disconnected);
    }
    else if (hackGameVars.installedHacks + hackGameVars.failedHacks == hackGameVars.objectives.getCount()) {
        endHack(HackEnd::AllHacksPlayed);
    }
    else if (hackGameVars.grid.getSelectionCount() == hackGameVars.grid.getBufferSize()) {
        endHack(HackEnd::BufferFull);
    }

}

void hackOver_Update() {

    if (justPressed(A_BUTTON)) {
        Sound::play(Sound::Effect::Choose);
        scoreShown = 0;
        setGameState(GameState::HackScore);
    }

}

void hackScore_Update() {

    const uint8_t count = hackGameVars.objectives.getCount();

    if (scoreShown < count && everyFrames(14)) {
        Sound::play(isInstalled(hackGameVars.objectives.getObjective(scoreShown)) ? Sound::Effect::Coin : Sound::Effect::Move);
        scoreShown++;
    }

    if (!justPressed(A_BUTTON)) return;

    if (scoreShown < count) {
        scoreShown = count;
        return;
    }

    const uint8_t score = hackGameVars.targetAchieved;

    player.setDollars(player.getDollars() + score);

    if (score < hackGameVars.grid.getTarget()) {
        player.incThreatLevel(10);
        showMessageAfterTV(Message::Hack_Fail);
        return;
    }

    player.incHackSuccess();                                        // this one, before looking for the next

    switch (player.getRandomPuzzle(true)) {

        case Constants::Hack_Game_Over:
            showMessageAfterTV(Message::Game_Over_Success);
            break;

        case Constants::Hack_None_Available:
            showMessageAfterTV(player.canPurchaseADeck() ? Message::Hack_Success : Message::Hacks_Game_Over);
            break;

        default:
            showMessageAfterTV(Message::Hack_Success);
            break;

    }

}


// ----------------------------------------------------------------------------
//  Drawing it.
//
static void printHex(uint8_t value, int16_t x, int16_t y, uint8_t colour) {       // large, for the grid

    uint8_t recolour[16];
    for (uint8_t i = 0; i < 16; i++) recolour[i] = colour;

    sprite4(Images::Digits[value >> 4], x, y, recolour);
    sprite4(Images::Digits[value & 15], x + 5, y, recolour);

}

static void printHexSmall(uint8_t value, int16_t x, int16_t y, uint8_t colour) {

    static const char Figures[] = "0123456789ABCDEF";
    const char text[3] = { Figures[value >> 4], Figures[value & 15], 0 };
    text35(x, y, text, colour);

}

static void header(const char *title) {

    gfx_clear(Colour::Black);
    for (int16_t y = 1; y < 128; y += 4) gfx_hline(0, y, 128, Colour::Night);
    drawSlab(-6, 0, 66, 12, Colour::Deep);
    print(title, 4, 3, Colour::Pale);

}

static void renderTimer() {

    const uint8_t timer = hackGameVars.timer;
    const bool late = timer <= 5;
    const uint8_t colour = late ? Colour::Blood : Colour::Amber;

    if (!late || timer == 0 || blink(15)) {
        text35(70, 4, "TIME", Colour::Steel);
        int16_t x = 89;
        x += printNumber(timer / 60, x, 4, colour, 2);
        x += text35(x, 4, ":", colour);
        printNumber(timer % 60, x, 4, colour, 2);
    }

    const int16_t left = timer * 128 / hackGameVars.timerMax;
    gfx_fillRect(0, 13, 128, 2, Colour::Shadow);
    gfx_fillRect(0, 13, left, 2, colour);

}

static void renderGrid() {

    Grid &grid = hackGameVars.grid;
    const uint8_t size = grid.getSize();
    const int16_t left = cellX(0), top = cellY(0);
    const bool choosing = hackGameVars.selectionMode == SelectionMode::Grid;

    drawPlate(0, 18, 75, 78, Colour::Black, Colour::Slate);

    // The row or the column to choose from.

    if (choosing) {
        const bool column = grid.getSelectionType() == SelectionType::Column;
        if (column) gfx_fillRect(cellX(grid.getX()), top, Cell_W, size * Cell_H, Colour::Deep);
        else        gfx_fillRect(left, cellY(grid.getY()), size * Cell_W, Cell_H, Colour::Deep);
    }

    const uint8_t wanted = hackGameVars.objectives.getObjective(grid.getObjY()).getCell(grid.getObjX());

    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {

            const int16_t px = cellX(x), py = cellY(y);
            const bool gone = grid.getCell_Selection(x, y) != Constants::Grid_Blank;
            const bool at = choosing ? x == grid.getX() && y == grid.getY() : grid.getCell(x, y) == wanted;
            uint8_t colour = gone ? Colour::Slate : Colour::Steel;

            if (at) {
                gfx_fillRect(px, py, Cell_W, Cell_H, choosing ? Colour::Pale : Colour::Rust);
                colour = Colour::Black;
            }
            else if (choosing && !gone && (grid.getSelectionType() == SelectionType::Column ? x == grid.getX() : y == grid.getY())) {
                colour = Colour::Pale;
            }

            printHex(grid.getCell(x, y), px + 1, py + 2, colour);
            if (gone) gfx_hline(px + 1, py + 5, 10, Colour::Blood);         // used

        }
    }

}

static void renderObjectives() {

    Grid &grid = hackGameVars.grid;
    const bool choosing = hackGameVars.selectionMode == SelectionMode::Grid;

    drawPlate(75, 18, 53, 78, Colour::Black, Colour::Slate);
    text35(81, 21, "HACKS", Colour::Steel);

    for (uint8_t j = 0; j < hackGameVars.objectives.getCount(); j++) {

        Objective &objective = hackGameVars.objectives.getObjective(j);
        const int16_t y = Hacks_Y + 1 + j * Hack_H;
        const uint8_t done = getProgress(objective);

        if (choosing && isInstalled(objective)) {
            gfx_fillRect(76, y, 51, 9, Colour::Moss);
            text35(79, y + 2, "INSTALLED", Colour::Black);
            sprite4(Images::Tick, 117, y + 1);
            continue;
        }

        if (choosing && isFailed(objective)) {
            gfx_fillRect(76, y, 51, 9, Colour::Dusk);
            text35(79, y + 2, "FAILED", Colour::Black);
            sprite4(Images::Cross, 118, y + 1);
            continue;
        }

        for (uint8_t i = 0; i < objective.getLength(); i++) {

            const int16_t x = Hacks_X + i * Byte_W;
            const bool here = !choosing && i == grid.getObjX() && j == grid.getObjY();
            uint8_t colour = Colour::Pale;

            if (here && blink(32)) {
                gfx_fillRect(x - 1, y, 9, 9, Colour::Rust);
                colour = Colour::Black;
            }
            else if (i < done) {
                gfx_fillRect(x - 1, y, i + 1 < done ? 10 : 9, 9, Colour::Ice);
                colour = Colour::Black;
            }

            printHexSmall(objective.getCell(i), x, y + 2, colour);

        }

    }

}

static void renderBuffer() {

    Grid &grid = hackGameVars.grid;
    const uint8_t target = grid.getTarget(), got = hackGameVars.targetAchieved;

    drawPlate(0, 98, 128, 30, Colour::Black, Colour::Slate);
    text35(7, 101, "BUFFER", Colour::Steel);

    for (uint8_t i = 0; i < grid.getBufferSize(); i++) {

        const int16_t x = Buffer_X + i * Buffer_W;
        const bool full = i < grid.getSelectionCount(), next = i == grid.getSelectionCount();

        gfx_rect(x, Buffer_Y, 15, 13, full ? Colour::Ice : next && blink(32) ? Colour::Pale : Colour::Deep);
        if (full) printHex(grid.getSelection(i), x + 3, Buffer_Y + 3, Colour::Ice);

    }

    // Money still to find, to come away with anything.

    char text[12];
    char *end = writeNumber(text, got);
    *end++ = '/';
    writeNumber(end, target);
    const uint8_t colour = got >= target ? Colour::Moss : Colour::Amber;
    text35(60, 101, "TARGET", Colour::Steel);
    text35(122 - text35Width(text), 101, text, colour);
    gfx_fillRect(7, 124, 112, 2, Colour::Shadow);
    gfx_fillRect(7, 124, 112 * min(got, target) / target, 2, colour);

}

static void renderHack() {

    header("BREACH");
    renderTimer();
    renderGrid();
    renderObjectives();
    renderBuffer();

}

void hack_Render() {

    renderHack();

    if (lost || (hackGameVars.timer < 6 && frameCount % 50 < 2)) drawGlitch(3);
    lost = false;

}

void hackOver_Render() {

    renderHack();

    const char *text = hackGameVars.end == HackEnd::Disconnected ? "DISCONNECTED" : hackGameVars.end == HackEnd::BufferFull ? "BUFFER FULL" : "ALL HACKS FINISHED";
    const uint8_t colour = hackGameVars.targetAchieved >= hackGameVars.grid.getTarget() ? Colour::Moss : Colour::Blood;

    dropShadow(12, 50, 104, 24);
    drawPlate(12, 50, 104, 24, Colour::Black, colour);
    printCentred(text, 64, 55, Colour::Pale);
    if (blink(50)) smallCentred("PRESS A", 64, 66, Colour::Steel);
    if (frameCount < 8) drawGlitch(2);

}

void hackScore_Render() {

    header("RESULTS");
    drawPlate(0, 16, 128, 80, Colour::Black, Colour::Slate);
    text35(8, 20, "STATUS", Colour::Steel);
    text35(60, 20, "HACK", Colour::Steel);
    sprite4(Images::Icon_Money, 113, 19);

    uint8_t score = 0;

    for (uint8_t j = 0; j < scoreShown; j++) {

        Objective &objective = hackGameVars.objectives.getObjective(j);
        const int16_t y = 30 + j * 11;
        const bool installed = isInstalled(objective);

        gfx_fillRect(3, y - 2, 50, 9, installed ? Colour::Moss : Colour::Dusk);
        text35(6, y, installed ? "INSTALLED" : "FAILED", Colour::Black);
        sprite4(installed ? Images::Tick : Images::Cross, 44, y - 1);
        for (uint8_t i = 0; i < objective.getLength(); i++) printHexSmall(objective.getCell(i), 58 + i * Byte_W, y, installed ? Colour::Pale : Colour::Slate);

        const uint8_t worth = installed ? objective.getScore() : 0;
        printNumber(worth, worth < 10 ? 119 : 115, y, installed ? Colour::Amber : Colour::Slate);
        score += worth;

    }

    const uint8_t target = hackGameVars.grid.getTarget();
    const bool finished = scoreShown == hackGameVars.objectives.getCount(), won = score >= target;

    drawPlate(0, 98, 128, 30, Colour::Black, !finished ? Colour::Slate : won ? Colour::Moss : Colour::Blood);
    char text[6];
    text35(8, 104, "TARGET", Colour::Steel);
    writeNumber(text, target);
    print(text, 36, 103, Colour::Pale);
    text35(66, 104, "TOTAL", Colour::Steel);
    writeNumber(text, score);
    print(text, 90, 103, won ? Colour::Amber : Colour::Steel);

    if (finished) printCentred(won ? "DATA STOLEN" : "TRACED!  THREAT UP 10", 64, 115, won ? Colour::Moss : Colour::Blood);

}
