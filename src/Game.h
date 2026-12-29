#pragma once

#include <CHGame.h>
#include <CHGfx.h>
#include <stdint.h>

#include "entities/Cookie.h"
#include "entities/Entities.h"
#include "fx/Fx.h"
#include "images/Sprites.h"
#include "sounds/Sound.h"
#include "utils/Constants.h"
#include "utils/Enums.h"
#include "utils/Palettes.h"
#include "utils/Random.h"
#include "utils/Structs.h"


// --- the game (Game.cpp) ----------------------------------------------------------------

extern GameState gameState;
extern uint16_t frameCount;                         // since the screen began
extern Player player;
extern MapGameVars mapGameVars;
extern StealthGameVars stealthGameVars;
extern HackGameVars hackGameVars;

void game_Setup();
void game_Update();                                 // a step, 50 a second
void game_Render();                                 // a picture of it
void setGameState(GameState state);
void switchOn(GameState next);                      // the television comes on, then next
void startGame(bool saved);

static inline bool justPressed(uint8_t button)      { return chgame.justPressed(button); }
static inline bool everyFrames(uint16_t frames)     { return frameCount % frames == 0; }
static inline bool blink(uint16_t frames)           { return frameCount % frames > frames / 2; }


// --- the screens ----------------------------------------------------------------------------

void splash_Update();       void splash_Render();
void title_Update();        void title_Render();
void credits_Update();      void credits_Render();
void tv_Update();           void tv_Render();
void map_Update();          void map_Render();
void message_Update();      void message_Render();
void stealth_Update();      void stealth_Render();
void hack_Update();         void hack_Render();
void hackOver_Update();     void hackOver_Render();
void hackScore_Update();    void hackScore_Render();

void title_Init();
void map_Init();
void showMessage(Message message);                  // (Message.cpp) and then wherever it leads
void showMessageAfterTV(Message message);
void stealth_Init();
void hack_Init();
void renderDistricts();                             // (Map.cpp) the whole map, without its menus


// --- words (Text.cpp), in the font of art/Font.png. The little ones are text35(), CHGame's ----

int16_t textWidth(const char *text);
void print(const char *text, int16_t x, int16_t y, uint8_t colour, uint8_t letters = 255);     // '\n': a new line
void printCentred(const char *text, int16_t centre, int16_t y, uint8_t colour);
void smallCentred(const char *text, int16_t centre, int16_t y, uint8_t colour);
int16_t printNumber(uint16_t value, int16_t x, int16_t y, uint8_t colour, uint8_t digits = 1);  // small; its width
char *writeNumber(char *to, uint16_t value, uint8_t digits = 1);                                // where it ended
void drawPlate(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t fill, uint8_t rim);           // a box, two corners cut
void drawSlab(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t colour);                       // a bar, its ends sloping
