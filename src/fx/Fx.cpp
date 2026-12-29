#pragma GCC optimize("Os")
#include "Fx.h"
#include <chgame/Sizzle.inl>

#include <string.h>
#include "../utils/Palettes.h"

void updateGlow() {

    static const uint16_t Dim[8] = { 0x6AB, 0x589, 0x467, 0x356, 0x245, 0x356, 0x467, 0x589 };

    static uint8_t t = 0;
    t++;
    pal::setFx(Colour::Glow, Dim[(t >> 3) & 7]);

}

static uint8_t opening = 0;                         // rows still shut, top and bottom

void openPicture() { opening = 60; }

void drawOpening() {

    if (!opening) return;

    gfx_fillRect(0, 0, 128, opening, Colour::Black);
    gfx_fillRect(0, 128 - opening, 128, opening, Colour::Black);
    gfx_hline(0, opening, 128, Colour::Pale);
    gfx_hline(0, 127 - opening, 128, Colour::Pale);
    opening = opening > 6 ? opening - (opening >> 2) - 2 : 0;

}

void drawGlitch(uint8_t amount) {

    while (amount--) {

        const uint8_t y = fx::rndRange(0, 118), h = fx::rndRange(2, 9), by = fx::rndRange(1, 5);
        uint8_t row[GFX_FB_STRIDE];

        for (uint8_t j = y; j < y + h; j++) {

            uint8_t *line = (uint8_t *)gfx_fb + j * GFX_FB_STRIDE;
            memcpy(row, line, GFX_FB_STRIDE);
            memcpy(line + by, row, GFX_FB_STRIDE - by);
            memcpy(line, row + GFX_FB_STRIDE - by, by);

        }

    }

}
