#pragma once

#include <stdint.h>

#define BUILDING_COUNT 14
#define BUILDING_LOW_WIDTH 59
#define BUILDING_LOW_DOOR_X 6
#define BUILDING_MED_WIDTH 48
#define BUILDING_MED_DOOR_X 6
#define BUILDING_HIGH_WIDTH 46
#define BUILDING_HIGH_DOOR_X 4
#define BUILDING_DOOR_WIDTH 16
#define BUILDING_LIGHTPOLE_WIDTH 20
#define BUILDING_LIGHTPOLE_BULB_X 11
#define BUILDING_LIGHTPOLE_BULB_WIDTH 8
#define BUILDING_TERMINAL_WIDTH 13

// How far the street has gone, and so every distance in the stealth game, is the
// Arduboy's: its screen was as wide as this one.
namespace Constants {

    constexpr uint8_t FrameRate = 50;                                       // the Arduboy's: the game counts frames

    constexpr uint8_t Hack_Max_Success[4] = { 8, 10, 12, 14 };              // hacks in each cyberdeck
    constexpr uint16_t Deck_Price[4] = { 0, 100, 150, 200 };

    constexpr uint8_t Player_CentrePos = 60;
    constexpr int16_t Town_RightPos = -600;
    constexpr int16_t Town_LeftPos = 130;
    constexpr uint8_t Score_Length_2 = 3;
    constexpr uint8_t Score_Length_3 = 8;
    constexpr uint8_t Score_Length_4 = 15;
    constexpr uint8_t Score_Length_5 = 30;
    constexpr uint8_t Map_Closed = 255;
    constexpr uint8_t Max_Guards = 4;
    constexpr uint8_t Max_Targets = 8;
    constexpr uint8_t Door_Open_Length = 240;
    constexpr uint8_t Max_Deck_Count = 4;
    constexpr uint8_t Dist_To_Torch = 27;
    constexpr uint8_t Hack_None_Available = 255;
    constexpr uint8_t Hack_Game_Over = 254;
    constexpr uint8_t No_Deck_Avail = 255;
    constexpr uint8_t No_Hack_Id = 255;
    constexpr uint8_t Objectives_Max_Number = 6;
    constexpr uint8_t Objective_Max_Length = 5;
    constexpr uint8_t Buffer_Max_Length = 7;
    constexpr uint8_t Grid_Max_Size = 6;
    constexpr uint8_t Grid_Blank = 255;
    constexpr uint8_t Hack_Reach = 3;                                       // memory it takes to use the reticle
    constexpr uint8_t Threat_Max = 100;                                     // per cent: the game is over

    constexpr uint8_t Pole_Spacing = 81;

}

// Where things go on the 128 x 128 screen.
namespace Layout {

    constexpr int16_t Ground = 100;                 // the buildings stand here (the Arduboy's 52)
    constexpr int16_t Street_Down = 48;             // so everything in the street is this much lower
    constexpr int16_t Footpath = 101;
    constexpr int16_t Road = 112;                   // wet, to the bottom of the screen
    constexpr int16_t Sky_Top = 10;                 // under the gauges

    constexpr int16_t Grid_X = 2, Grid_Y = 26;      // the hacking grid, 6 x 6 cells
    constexpr int16_t Cell_W = 12, Cell_H = 11;
    constexpr int16_t Hacks_X = 79, Hacks_Y = 28, Hack_H = 10;
    constexpr int16_t Byte_W = 10;
    constexpr int16_t Buffer_X = 5, Buffer_Y = 109, Buffer_W = 17;

}
