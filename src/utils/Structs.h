#pragma once

#include "Constants.h"
#include "Enums.h"
#include "../entities/Entities.h"

struct Building {

    BuildingType type = BuildingType::None;
    int16_t x = 0;
    uint8_t door = 0;

    bool incDoor() { // returns closing

        if (this->door > 0 && this->door < Constants::Door_Open_Length + 4) {
            this->door++;
        }
        else {
            this->door = 0;
        }

        return this->door >= Constants::Door_Open_Length;

    }

    uint8_t getDoorFrame() const {

        switch (this->door) {

            case 1 ... 4:
                return this->door - 1;

            case 5 ... Constants::Door_Open_Length:
                return 3;

            case Constants::Door_Open_Length + 1 ... Constants::Door_Open_Length + 4:
                return Constants::Door_Open_Length + 4 - this->door;

            default:
                return 0;

        }

    }

    bool getDoorOpen() const {

        return this->door > 0 && this->door < Constants::Door_Open_Length;

    }

};


struct ReticleTarget {

    int16_t x = 0;
    uint8_t y = 0;
    uint8_t buildingIdx = 0;
    TargetType type = TargetType::None;

};

struct World {

    int16_t backgroundXPos = 30;
    int16_t buildingXPos = 0;
    int16_t foregroundXPos = 60;

    void inc(const bool frame) {

        if (frame) backgroundXPos++;
        foregroundXPos = foregroundXPos + 2;
        buildingXPos++;

    }

    void dec(const bool frame) {

        if (frame) backgroundXPos--;
        foregroundXPos = foregroundXPos - 2;
        buildingXPos--;

    }

};

struct StealthGameVars {

    World world;
    Guard guards[Constants::Max_Guards];
    Building buildings[BUILDING_COUNT];
    ReticleTarget reticleTargets[Constants::Max_Targets];
    uint8_t questionCount = 0;                      // frames the hacked lamp still flickers for
    int8_t lampPoleIdx = 0;                         // that lamp: getPoleX()
    uint8_t reticleTargetCount = 0;
    uint8_t reticleTargetIdx = 0;
    int8_t moveOffset = 0;
    uint16_t distToGuard = 512;                     // the nearest that could see

    // The lamps along the street, for ever both ways.
    int16_t getPoleX(int8_t idx) const              { return 6 + this->world.foregroundXPos + idx * Constants::Pole_Spacing; }

};

struct MapGameVars {

    MapMenu menu = MapMenu::SafeHouse;
    MapMenu currentLocation = MapMenu::SafeHouse;
    MapMenu nextLocation = MapMenu::SafeHouse;
    uint8_t menu_Index = Constants::Map_Closed;
    Message message = Message::None;
    uint8_t letters = 0;                            // of the message, shown so far
    uint8_t threatPrice = 50;

    Message commercialDistrictMessage = Message::None;
    Message slumsDistrictMessage = Message::None;
    Message safeHouseMessage = Message::None;
    Message hackingMessage = Message::None;

};

struct HackGameVars {

    Grid grid;
    Objectives objectives;
    SelectionMode selectionMode = SelectionMode::Grid;
    HackEnd end = HackEnd::Disconnected;

    uint8_t installedHacks = 0;                     // these three: countHacks()
    uint8_t failedHacks = 0;
    uint8_t targetAchieved = 0;
    uint8_t timer = 0;
    uint8_t timerMax = 1;

    bool timerStart = false;

};
