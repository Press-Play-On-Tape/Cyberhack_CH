#include <CHGame.h>

#include "Cookie.h"

Cookie cookie;

static constexpr uint32_t Magic = save::magic("CYHK");
static constexpr uint8_t Version = 1;

void Cookie::load() {

    if (save::load(Magic, Version, this->data)) return;

    this->data.sound = Sound_All;
    this->data.gameSaved = false;
    this->data.player = Player();

}

void Cookie::flush() {

    if (!this->changed) return;
    this->changed = false;
    save::store(Magic, Version, this->data);

}
