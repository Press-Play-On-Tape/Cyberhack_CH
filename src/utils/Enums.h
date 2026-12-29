#pragma once

#include <stdint.h>

enum class GameState : uint8_t {
    Splash,
    Title,
    Credits,
    TV,                 // the picture comes on, then nextState
    Map,
    Message,
    Stealth,
    Hack,
    HackOver,
    HackScore,
};

enum class HackEnd : uint8_t { Disconnected, BufferFull, AllHacksPlayed };

// In the order of Messages:: in Message.cpp.
enum class Message : uint8_t {
    None,
    SafeHouse_1,
    SafeHouse_2,
    SafeHouse_3,
    Hacking_1,
    Hacking_2,
    Hacking_3,
    SlumsDistrict_1,
    SlumsDistrict_2,
    SlumsDistrict_3,
    CommercialDistrict_1,
    CommercialDistrict_2,
    CommercialDistrict_3,
    Intro_1,
    Intro_2,
    Intro_3,
    Hack_Fail,
    Hack_Success,
    Hack_None_Available,
    Hacks_Game_Over,
    Game_Over,
    Game_Over_Success,
    COUNT,
};

enum class TargetType : uint8_t {
    None,
    Door,
    LightPole,
};

enum class Movement : uint8_t {
    IdleLeft,
    IdleRight,
    WalkingLeft,
    WalkingRight,
    CrouchLeft,
    CrouchRight,
    Hidden,
    LookingUpLeft,
    LookingUpRight,
};

enum class SelectionType : uint8_t {
    Cell,
    Row,
    Column,
};

enum class SelectionMode : uint8_t {
    Grid,
    Objectives
};

enum class MapMenu : uint8_t {
    CommercialDistrict,
    SafeHouse,
    SlumsDistrict,
    CyberDeck
};

enum class BuildingType : uint8_t {
    None,
    LowBuilding,
    MedBuilding,
    HighBuilding,
    Terminal,
    Min = LowBuilding,
    Max = HighBuilding,
};
