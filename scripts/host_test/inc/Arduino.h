#pragma once
// Host stand-in: Arduino.h for the game and the CHGame library.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern uint32_t hostMicros;
inline uint32_t micros() { return hostMicros; }
inline uint32_t millis() { return hostMicros / 1000; }

// (Arduino's are macros, which the C++ library's own headers can't live with.)
template <class A, class B> constexpr auto min(A a, B b) -> decltype(a + b) { return a < b ? a : b; }
template <class A, class B> constexpr auto max(A a, B b) -> decltype(a + b) { return a > b ? a : b; }
template <class T> constexpr int constrain(T v, int low, int high) { return v < low ? low : v > high ? high : v; }
