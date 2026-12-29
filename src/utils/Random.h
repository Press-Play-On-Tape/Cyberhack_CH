#pragma once

#include <stdint.h>

// The game's random numbers (the library's fx::rnd() is for show, from a fixed seed).
void seedRandom(uint32_t value);
uint16_t randomBetween(uint16_t low, uint16_t high);    // low ... high - 1, as Arduino's random()
