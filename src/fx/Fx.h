#pragma once

// The particles and floating words are CHGame's (chgame/Sizzle.h), set up here. Their
// colours are the game's palette by CHGame's names for the same places.

#include <CHGame.h>

#define SIZZLE_CONFIGURED 1
#define SIZZLE_POOL 64
#define SIZZLE_KIND_STAR 0
#define SIZZLE_HUES { RED, GOLD, CYAN, BLUE, WHITE }
#define SIZZLE_HUES_EXPORT 0
#define SIZZLE_CONFETTI_COLOURS { RED, GOLD, FELT_LT, CYAN, WHITE, FX_A }
#define SIZZLE_STYLES SIZZLE_CYAN
#define SIZZLE_FLOAT_CHARS 6
#define SIZZLE_FLOAT_CLAMP 1
#define SIZZLE_HOLD_BANNER 0

#include <chgame/Sizzle.h>

// Colour 15, Colour::Glow: once a frame.
void updateGlow();

// The picture opens from the middle of the screen, like a television's.
void openPicture();
void drawOpening();

// A slice or two of the picture jumps sideways for a moment.
void drawGlitch(uint8_t amount);
