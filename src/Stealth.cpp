#include "Game.h"

// Where to hide in each building's door (by BuildingType).
static const uint8_t DoorOffsets[4] = { 0, 8, 8, 6 };

static void findTargets();

void stealth_Init() {

    stealthGameVars = StealthGameVars();
    player.resetStealth();
    Sound::play(Sound::Tune::Street);

    const uint8_t max = BUILDING_COUNT / 2;
    uint16_t x = 10;

    for (uint8_t i = 0; i < max; i++) {

        Building &building = stealthGameVars.buildings[i];
        building.type = static_cast<BuildingType>(randomBetween(static_cast<uint8_t>(BuildingType::Min), static_cast<uint8_t>(BuildingType::Max) + 1));
        building.x = x;

        x = x + randomBetween(BUILDING_LOW_WIDTH + 10, BUILDING_LOW_WIDTH + 80);

    }

    x = 30;

    for (uint8_t i = max; i < BUILDING_COUNT; i++) {

        Building &building = stealthGameVars.buildings[i];
        building.type = BuildingType::Terminal;
        building.x = x;

        x = x + randomBetween(100, 300);

    }

    const uint16_t span = -(Constants::Town_RightPos) / Constants::Max_Guards;
    const uint16_t walkSpan = span + 60;

    for (uint8_t i = 0; i < Constants::Max_Guards; i++) {

        Guard &guard = stealthGameVars.guards[i];
        guard.setSpan(walkSpan);
        guard.setMovement(i % 2 == 0 ? Movement::WalkingRight : Movement::WalkingLeft);
        guard.setX(70 + (span / 2) + (span * i));
        guard.setSteps(randomBetween(walkSpan / 4, walkSpan / 2));
        guard.setAlerted(false);

    }

    findTargets();

}

static void clearGuardAlerts() {

    for (Guard &guard : stealthGameVars.guards) guard.setAlerted(false);

}

static void addTarget(int16_t x, uint8_t y, uint8_t idx, TargetType type) {

    if (stealthGameVars.reticleTargetCount == Constants::Max_Targets) return;

    ReticleTarget &target = stealthGameVars.reticleTargets[stealthGameVars.reticleTargetCount++];
    target.x = x;
    target.y = y;
    target.buildingIdx = idx;
    target.type = type;

}

// The doors and lamps on the screen: what the reticle can choose from.
static void findTargets() {

    stealthGameVars.reticleTargetCount = 0;

    for (uint8_t i = 0; i < BUILDING_COUNT / 2; i++) {

        const Building &building = stealthGameVars.buildings[i];
        const int16_t doorX = building.type == BuildingType::LowBuilding ? BUILDING_LOW_DOOR_X : building.type == BuildingType::MedBuilding ? BUILDING_MED_DOOR_X : BUILDING_HIGH_DOOR_X;
        const int16_t x = building.x + stealthGameVars.world.buildingXPos + doorX;

        if (x >= -(BUILDING_DOOR_WIDTH / 2) && x <= 128 - (BUILDING_DOOR_WIDTH / 2)) {
            addTarget(x - 1, 36 + Layout::Street_Down, i, TargetType::Door);
        }

    }

    for (int8_t i = -4; i < 20; i++) {

        const int16_t x = stealthGameVars.getPoleX(i);

        if (x >= -BUILDING_LIGHTPOLE_WIDTH + BUILDING_LIGHTPOLE_BULB_X && x <= 128 - BUILDING_LIGHTPOLE_BULB_X - BUILDING_LIGHTPOLE_BULB_WIDTH) {
            addTarget(x + 7, 10 + Layout::Street_Down, i, TargetType::LightPole);
        }

    }

    if (stealthGameVars.reticleTargetIdx >= stealthGameVars.reticleTargetCount) stealthGameVars.reticleTargetIdx = 0;

}

// Doors, guards, health and memory. With the reticle up, time runs at a quarter of its speed.
static void moveWorld() {

    stealthGameVars.distToGuard = 512;

    if (player.getShowReticle() && !everyFrames(4)) return;

    if (everyFrames(128) && player.getMemory() < 6) {
        if (player.incMemory()) Sound::play(Sound::Effect::MemoryFull);
    }

    if (everyFrames(64)) player.incHealth();

    if (everyFrames(2)) {

        for (uint8_t i = 0; i < BUILDING_COUNT; i++) {
            if (stealthGameVars.buildings[i].incDoor() && player.getMovement() == Movement::Hidden) player.setMovement(Movement::IdleRight);
        }

        // Slide to the hiding place.

        if (stealthGameVars.moveOffset < 0) {
            stealthGameVars.world.inc(0);
            stealthGameVars.moveOffset++;
        }
        else if (stealthGameVars.moveOffset > 0) {
            stealthGameVars.world.dec(0);
            stealthGameVars.moveOffset--;
        }

    }

    for (Guard &guard : stealthGameVars.guards) {

        const int16_t dist = guard.getX() + stealthGameVars.world.buildingXPos - player.getX();

        if (abs(dist) < stealthGameVars.distToGuard && !guard.isDazedAndConfused()) stealthGameVars.distToGuard = abs(dist);

        if (dist <= Constants::Dist_To_Torch && !player.isHiddenOrCrouching() && !guard.isDazedAndConfused()) {

            const bool before = guard.getAlerted();
            guard.setAlerted(true);
            if (!before && abs(dist) < 80) Sound::play(Sound::Effect::Alert);

        }

        guard.move(-dist);

    }

}

static void useReticle() {

    const ReticleTarget target = stealthGameVars.reticleTargets[stealthGameVars.reticleTargetIdx];

    player.decMemory(Constants::Hack_Reach);
    player.setShowReticle(false);
    Sound::play(Sound::Effect::ReticleSelect);
    fx::burst(fx::SPARK, target.x + 7, target.y + 6, 16, 28, target.type == TargetType::Door ? Colour::Ice : Colour::Amber);

    if (target.type == TargetType::Door) {
        stealthGameVars.buildings[target.buildingIdx].door = 1;
        return;
    }

    // A lamp: the guards near it stop and stare.

    stealthGameVars.questionCount = 255;
    stealthGameVars.lampPoleIdx = target.buildingIdx;

    for (Guard &guard : stealthGameVars.guards) {

        const int16_t x = guard.getX() + stealthGameVars.world.buildingXPos;

        if (x >= -30 && x < 128 + 30) {
            guard.setMovement(x < target.x ? Movement::LookingUpRight : Movement::LookingUpLeft);
            guard.setSteps(255);
        }

    }

}

static void moveReticle() {

    const uint8_t count = stealthGameVars.reticleTargetCount;
    uint8_t &idx = stealthGameVars.reticleTargetIdx;

    if (justPressed(LEFT_BUTTON))           { idx = idx > 0 ? idx - 1 : count - 1; Sound::play(Sound::Effect::Move); }
    else if (justPressed(RIGHT_BUTTON))     { idx = idx < count - 1 ? idx + 1 : 0; Sound::play(Sound::Effect::Move); }

    if (justPressed(A_BUTTON))              useReticle();
    else if (justPressed(B_BUTTON))         player.setShowReticle(false);

}

static void hideInDoor() {

    const int16_t x = player.getX() - stealthGameVars.world.buildingXPos;

    for (uint8_t i = 0; i < BUILDING_COUNT / 2; i++) {

        const Building &building = stealthGameVars.buildings[i];

        if (building.x - 2 < x && building.x + 12 > x && building.getDoorOpen()) {

            player.setMovement(Movement::Hidden);
            clearGuardAlerts();
            Sound::play(Sound::Effect::Hide);
            stealthGameVars.moveOffset = building.x - x + DoorOffsets[static_cast<uint8_t>(building.type)];

        }

    }

}

static void hideByTerminal() {

    const int16_t x = player.getX() - stealthGameVars.world.foregroundXPos;

    for (uint8_t i = BUILDING_COUNT / 2; i < BUILDING_COUNT; i++) {

        const Building &building = stealthGameVars.buildings[i];

        if (building.x - 20 < x && building.x - 10 > x) {

            player.setMovement(Movement::CrouchRight);
            stealthGameVars.moveOffset = (building.x - x - 12) / 2;

        }
        else if (building.x + BUILDING_TERMINAL_WIDTH - 5 < x && building.x + BUILDING_TERMINAL_WIDTH + 5 > x) {

            player.setMovement(Movement::CrouchLeft);
            stealthGameVars.moveOffset = (building.x - x + 10) / 2;

        }
        else {
            continue;
        }

        clearGuardAlerts();
        Sound::play(Sound::Effect::Hide);

    }

}

static void arrive() {

    mapGameVars.currentLocation = mapGameVars.nextLocation;
    mapGameVars.menu_Index = 0;

    if (mapGameVars.currentLocation == MapMenu::CommercialDistrict) {
        mapGameVars.menu_Index = player.getFirstAvailDeck(false) - 1;
    }

    Sound::play(Sound::Tune::Map);
    switchOn(GameState::Map);

}

static void movePlayer() {

    World &world = stealthGameVars.world;

    if (justPressed(LEFT_BUTTON)) {
        player.setMovement(Movement::IdleLeft);
    }
    else if (chgame.pressed(LEFT_BUTTON)) {

        player.setMovement(Movement::WalkingLeft);

        if (player.getX() > Constants::Player_CentrePos)                player.decX();
        else if (world.buildingXPos < Constants::Town_LeftPos)          world.inc(frameCount & 1);
        else if (player.getX() > 2)                                     player.decX();

    }
    else if (player.getMovement() == Movement::WalkingLeft) {
        player.setMovement(Movement::IdleLeft);
    }

    if (justPressed(RIGHT_BUTTON)) {
        player.setMovement(Movement::IdleRight);
    }
    else if (chgame.pressed(RIGHT_BUTTON)) {

        player.setMovement(Movement::WalkingRight);

        if (player.getX() < Constants::Player_CentrePos)                player.incX();
        else if (world.buildingXPos > Constants::Town_RightPos)         world.dec(frameCount & 1);
        else if (player.getX() < 128)                                   player.incX();
        else {
            arrive();
            return;
        }

    }
    else if (player.getMovement() == Movement::WalkingRight) {
        player.setMovement(Movement::IdleRight);
    }

    if (justPressed(UP_BUTTON))         hideInDoor();
    if (justPressed(DOWN_BUTTON))       hideByTerminal();

}

static void missionOver() {

    if (!justPressed(A_BUTTON)) return;

    player.incThreatLevel(mapGameVars.nextLocation == MapMenu::CommercialDistrict ? 10 : 5);
    Sound::play(Sound::Tune::Map);

    if (player.getThreatLevel() >= Constants::Threat_Max) {
        showMessageAfterTV(Message::Game_Over);
    }
    else {
        switchOn(GameState::Map);
    }

}

void stealth_Update() {

    if (player.getHealth() == 0) {
        missionOver();
        return;
    }

    moveWorld();

    if (stealthGameVars.distToGuard <= Constants::Dist_To_Torch && !player.isHiddenOrCrouching()) {

        player.decHealth();

        if (player.getHealth() == 0) {
            player.setShowReticle(false);
            Sound::play(Sound::Tune::None);
            Sound::play(Sound::Effect::Captured);
            audio::led(audio::LED_TRIPLE);
            fx::shake(16, 3);
            return;
        }

    }

    if (player.getShowReticle()) {
        moveReticle();
    }
    else if (justPressed(A_BUTTON)) {

        if (player.getMemory() >= Constants::Hack_Reach && stealthGameVars.reticleTargetCount > 0) {

            if (player.getMovement() == Movement::WalkingLeft)          player.setMovement(Movement::IdleLeft);
            else if (player.getMovement() == Movement::WalkingRight)    player.setMovement(Movement::IdleRight);

            player.setShowReticle(true);
            Sound::play(Sound::Effect::ReticleShown);

        }
        else {
            Sound::play(Sound::Effect::InvalidChoice);
        }

    }
    else {
        movePlayer();
        if (gameState != GameState::Stealth) return;
    }

    if (stealthGameVars.questionCount > 0) stealthGameVars.questionCount--;
    findTargets();

}
