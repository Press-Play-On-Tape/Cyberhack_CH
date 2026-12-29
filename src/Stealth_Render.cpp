#include "Game.h"
#include <string.h>

using namespace Layout;

// Each colour a step darker: for the wet road.
static const uint8_t Darker[16] = {
    Colour::Black, Colour::Steel, Colour::Black, Colour::Night, Colour::Deep, Colour::Deep, Colour::Dusk, Colour::Night,
    Colour::Rust, Colour::Dusk, Colour::Deep, Colour::Night, Colour::Dusk, Colour::Slate, Colour::Dusk, Colour::Deep,
};

static void renderSky() {

    gfx_fillRect(0, 0, 128, 58, Colour::Black);
    dither(0, 50, 128, 8, Colour::Night, 0);
    gfx_fillRect(0, 58, 128, Footpath - 58, Colour::Night);

    const int16_t far = stealthGameVars.world.backgroundXPos;

    sprite4(Images::Moon, 84 + far / 16, 16);

    const int16_t x = (far / 2) & 127;
    sprite4(Images::City_Far, x - 128, 40);
    sprite4(Images::City_Far, x, 40);

    // Somebody rich, on their way home.

    const int16_t car = (frameCount / 2) % 420;
    sprite4(Images::Flying_Car, car - 40, 30 + fx::isin(frameCount) / 128);

    const int16_t near = far & 127;
    sprite4(Images::City_Near, near - 128, 50);
    sprite4(Images::City_Near, near, 50);

}

static void renderNeon(const uint8_t *sign, int16_t x, int16_t y, uint8_t i) {

    const uint8_t beat = (frameCount + i * 61) % 200;
    const bool out = beat == 30 || beat == 34 || beat == 35 || (beat > 120 && beat < 124);
    sprite4(sign, x, y, out ? Darker : nullptr);

}

static void renderBuilding(uint8_t i) {

    const Building &building = stealthGameVars.buildings[i];
    const int16_t x = building.x + stealthGameVars.world.buildingXPos;
    const uint8_t * const door = Images::Building_Door[building.getDoorFrame()];
    constexpr int16_t DoorY = 33 + Street_Down;

    if (x < -70 || x > 128) return;

    switch (building.type) {

        case BuildingType::LowBuilding:
            sprite4(Images::Building_Low, x, Ground - Images::Building_Low_Height);
            sprite4(door, x + BUILDING_LOW_DOOR_X, DoorY);
            renderNeon(Images::Neon_Ramen, x + 24, Ground - 74, i);
            break;

        case BuildingType::MedBuilding:
            sprite4(Images::Building_Med, x, Ground - Images::Building_Med_Height);
            sprite4(door, x + BUILDING_MED_DOOR_X, DoorY);
            renderNeon(Images::Neon_Hotel, x + 37, Ground - 72, i);
            break;

        case BuildingType::HighBuilding:
            sprite4(Images::Building_Tall, x, Ground - Images::Building_Tall_Height);
            sprite4(door, x + BUILDING_HIGH_DOOR_X, DoorY);
            renderNeon(Images::Neon_Bar, x + 44, Ground - 58, i);
            break;

        default: break;

    }

}

static void renderFootpath() {

    gfx_hline(0, Ground, 128, Colour::Black);

    int16_t x = (stealthGameVars.world.foregroundXPos + 6) % 32;
    if (x > 0) x -= 32;
    for (; x < 128; x += 32) sprite4(Images::Footpath, x, Footpath);

}

static void renderLamps() {

    for (int8_t i = -4; i < 20; i++) {

        const int16_t x = stealthGameVars.getPoleX(i);
        if (x <= -30 || x >= 128) continue;

        const bool hacked = stealthGameVars.questionCount > 0 && i == stealthGameVars.lampPoleIdx;
        const bool out = hacked && fx::rndRange(0, 3) > 0;

        if (!out) sprite4(Images::Lamp_Light, x, 18 + Street_Down);
        sprite4(Images::LightPole, x, 12 + Street_Down);
        if (out) gfx_hline(x + 10, 16 + Street_Down, 8, Colour::Shadow);

    }

}

static void renderFigure(const uint8_t * const *walk, bool left, bool walking, uint8_t speed, int16_t x) {

    const uint8_t frame = walking ? (frameCount % speed) * 4 / speed : 0;
    sprite4(walk[frame], x, 36 + Street_Down, nullptr, 256, left ? SPR_FLIP_H : 0);

}

static void renderPlayer() {

    const bool alive = player.getHealth() > 0;
    const int16_t x = player.getX();

    switch (player.getMovement()) {

        case Movement::CrouchLeft:
        case Movement::CrouchRight:
            sprite4(Images::Player_Crouch, x, 37 + Street_Down, nullptr, 256, player.getMovement() == Movement::CrouchLeft ? SPR_FLIP_H : 0);
            break;

        case Movement::Hidden:
            sprite4(Images::Player_Hidden, x, 37 + Street_Down);
            break;

        default:
        {
            const Movement movement = player.getMovement();
            const bool left = movement == Movement::IdleLeft || movement == Movement::WalkingLeft;
            const bool walking = movement == Movement::WalkingLeft || movement == Movement::WalkingRight;
            renderFigure(Images::Player_Walk, left, walking && alive, 24, x);
            break;
        }

    }

}

static void renderGuard(Guard &guard) {

    const int16_t x = guard.getX() + stealthGameVars.world.buildingXPos;
    if (x < -34 || x > 146) return;

    constexpr int16_t Y = Street_Down;
    const bool alive = player.getHealth() > 0;
    const uint8_t speed = player.getShowReticle() ? 96 : 24;
    const Movement movement = guard.getMovement();

    if (guard.isDazedAndConfused()) {

        sprite4(Images::Guard_LookUp, x, 36 + Y, nullptr, 256, movement == Movement::LookingUpLeft ? SPR_FLIP_H : 0);
        if (guard.getSteps() > 64 || blink(32)) sprite4(Images::Guard_Question, x + 4, 24 + Y);

    }
    else {

        const bool left = guard.isFacingLeft();
        const bool walking = movement == Movement::WalkingLeft || movement == Movement::WalkingRight;
        const uint8_t flicker = alive ? (frameCount / 12) & 1 : 0;

        renderFigure(Images::Guard_Walk, left, walking && alive, speed, x);
        sprite4(Images::Guard_Flashlight[flicker], left ? x - 16 : x + 14, 44 + Y, nullptr, 256, left ? SPR_FLIP_H : 0);

    }

    if (guard.getAlertCount() > 0) sprite4(Images::Guard_Alert, x + 5, 25 + Y - (guard.getAlertCount() > 58 ? 2 : 0));

}

static void renderTerminals() {

    for (uint8_t i = BUILDING_COUNT / 2; i < BUILDING_COUNT; i++) {

        const int16_t x = stealthGameVars.buildings[i].x + stealthGameVars.world.foregroundXPos;

        if (x >= -BUILDING_TERMINAL_WIDTH && x <= 128) {
            sprite4(Images::Terminal, x, 39 + Street_Down);
            if (blink(40 + i)) gfx_pixel(x + 3, 39 + Street_Down + 11, Colour::Black);
        }

    }

}

// The street upside down in the wet road, squashed, rippling and dark.
static void renderRoad() {

    for (int16_t y = Road; y < 128; y++) {

        const int16_t from = Ground - 1 - (y - Road) * 3;
        const int8_t ripple = fx::isin(y * 34 + frameCount * 5) / 170;
        const uint8_t *above = (const uint8_t *)gfx_fb + from * GFX_FB_STRIDE;
        uint8_t *line = (uint8_t *)gfx_fb + y * GFX_FB_STRIDE;

        for (int16_t i = 0; i < GFX_FB_STRIDE; i++) {
            const uint8_t two = above[(i + ripple) & (GFX_FB_STRIDE - 1)];
            line[i] = Darker[two & 15] | Darker[two >> 4] << 4;
        }

    }

    gfx_hline(0, Road, 128, Colour::Black);

}

static void renderRain() {

    const int16_t shift = stealthGameVars.world.foregroundXPos;
    const uint16_t t = player.getShowReticle() ? frameCount / 4 : frameCount;

    for (uint8_t i = 0; i < 28; i++) {

        const uint16_t fall = t * (5 + i % 3) + i * 71;
        const int16_t y = fall % 136 - 8;
        const int16_t x = (i * 37 + (fall / 136) * 29 - y / 5 + shift) & 127;

        gfx_vline(x, y, 3 + i % 3, i % 4 ? Colour::Deep : Colour::Slate);
        if (y > Footpath && i % 2) gfx_hline(x - 1, Footpath + 2 + i % 9 + (i & 4 ? 12 : 0), 3, Colour::Slate);

    }

}

static void renderGauges() {

    gfx_fillRect(0, 0, 128, Sky_Top, Colour::Black);
    gfx_hline(0, Sky_Top, 128, Colour::Deep);

    // Health: 192 of it, in 24 bars.

    const uint8_t health = player.getHealth();
    const bool hurt = health > 0 && stealthGameVars.distToGuard <= Constants::Dist_To_Torch && !player.isHiddenOrCrouching();

    if (!hurt || frameCount & 4) sprite4(Images::Icon_Health, 2, 2);
    gfx_fillRect(11, 2, 32, 6, Colour::Shadow);
    gfx_fillRect(11, 2, (health + 5) / 6, 6, health > 64 ? Colour::Steel : Colour::Blood);

    // How far along the street.

    gfx_hline(50, 5, 29, Colour::Slate);
    const int16_t way = (Constants::Town_LeftPos - stealthGameVars.world.buildingXPos) * 28 / (Constants::Town_LeftPos - Constants::Town_RightPos);
    gfx_fillRect(49 + way, 3, 3, 5, Colour::Pale);
    gfx_vline(79, 2, 7, Colour::Amber);

    // Memory. The reticle takes three.

    sprite4(Images::Icon_Memory, 88, 2);
    for (uint8_t i = 0; i < 6; i++) {
        gfx_fillRect(97 + i * 5, 2, 4, 6, i >= player.getMemory() ? Colour::Shadow : player.getMemory() < Constants::Hack_Reach ? Colour::Rust : Colour::Ice);
    }

}

// Red creeps in from the sides as a guard comes near (the Arduboy lit its red LED).
static void renderDanger() {

    if (stealthGameVars.distToGuard >= 48 || player.getHealth() == 0) return;

    const int16_t depth = (48 - stealthGameVars.distToGuard) / 6 + 1;

    for (int16_t i = 0; i < depth; i++) {
        for (int16_t y = Sky_Top + 1 + (i & 1); y < 128; y += 1 + i / 2) {
            gfx_pixel(i, y, Colour::Blood);
            gfx_pixel(127 - i, y, Colour::Blood);
        }
    }

}

void stealth_Render() {

    renderSky();
    for (uint8_t i = 0; i < BUILDING_COUNT / 2; i++) renderBuilding(i);
    renderFootpath();
    renderLamps();
    for (Guard &guard : stealthGameVars.guards) renderGuard(guard);
    renderPlayer();
    renderTerminals();
    renderRoad();
    renderRain();
    renderDanger();
    renderGauges();

    if (player.getShowReticle()) {

        // The rest of the street goes dim.

        for (int16_t y = Sky_Top + 1; y < 128; y += 2) gfx_hline(0, y, 128, Colour::Black);

        const ReticleTarget &target = stealthGameVars.reticleTargets[stealthGameVars.reticleTargetIdx];
        const bool door = target.type == TargetType::Door;

        const uint8_t gap = blink(24) ? 0 : 1;
        gfx_rect(target.x - 3 - gap, target.y - 3 - gap, 21 + gap * 2, 19 + gap * 2, Colour::Glow);
        sprite4(Images::Reticle, target.x, target.y);

        const int16_t x = constrain(target.x + 7, 24, 103);
        drawPlate(x - 22, target.y + 20, 45, 11, Colour::Black, Colour::Steel);
        smallCentred(door ? "OPEN DOOR" : "CUT LAMP", x, target.y + 23, Colour::Pale);

    }

    if (player.getHealth() == 0) {

        drawPlate(5, 48, 118, 30, Colour::Black, Colour::Blood);
        printCentred("YOU HAVE BEEN CAPTURED!", 64, 54, Colour::Pale);
        if (blink(50)) smallCentred("PRESS A", 64, 67, Colour::Blood);

    }

}
