#include "Game.h"

static constexpr int16_t Space_Width = 3, Line_Height = 9;

static const uint8_t *letter(char c) {

    if (c < '!' || c > 'z') return nullptr;
    const uint8_t *glyph = Images::Font[c - '!'];
    return glyph[0] ? glyph : nullptr;

}

int16_t textWidth(const char *text) {                               // the widest line's

    int16_t width = 0, widest = 0;

    for (;; text++) {

        if (*text == '\n' || *text == 0) {
            if (width > widest) widest = width;
            if (*text == 0) break;
            width = 0;
            continue;
        }

        const uint8_t *image = letter(*text);
        width += image ? image[0] + 1 : Space_Width;

    }

    return widest ? widest - 1 : 0;

}

void print(const char *text, int16_t x, int16_t y, uint8_t colour, uint8_t letters) {

    const int16_t left = x;

    for (; *text && letters; text++, letters--) {

        if (*text == '\n') {
            x = left;
            y += Line_Height;
            continue;
        }

        const uint8_t *image = letter(*text);

        if (image) {
            glyph(x, y, image + 1, image[0], colour);
            x += image[0] + 1;
        }
        else {
            x += Space_Width;
        }

    }

}

void printCentred(const char *text, int16_t centre, int16_t y, uint8_t colour) {

    print(text, centre - textWidth(text) / 2, y, colour);

}

void smallCentred(const char *text, int16_t centre, int16_t y, uint8_t colour) {

    text35(centre - text35Width(text) / 2, y, text, colour);

}

char *writeNumber(char *to, uint16_t value, uint8_t digits) {

    char figures[5];
    uint8_t count = 0;

    do {
        figures[count++] = '0' + value % 10;
        value /= 10;
    } while (value || count < digits);

    while (count) *to++ = figures[--count];
    *to = 0;
    return to;

}

int16_t printNumber(uint16_t value, int16_t x, int16_t y, uint8_t colour, uint8_t digits) {

    char text[6];
    writeNumber(text, value, digits);
    return text35(x, y, text, colour);

}

void drawPlate(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t fill, uint8_t rim) {

    constexpr int16_t Cut = 4;                                      // off the top left and the bottom right

    for (int16_t j = 0; j < h; j++) {
        const int16_t left = j < Cut ? Cut - j : 0, right = j >= h - Cut ? j - (h - Cut) + 1 : 0;
        const bool end = j == 0 || j == h - 1;
        gfx_hline(x + left, y + j, w - left - right, end ? rim : fill);
        gfx_pixel(x + left, y + j, rim);
        gfx_pixel(x + w - 1 - right, y + j, rim);
    }

}

void drawSlab(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t colour) {

    for (int16_t j = 0; j < h; j++) gfx_hline(x + (h - 1 - j) / 2, y + j, w, colour);

}
