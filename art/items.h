#pragma once
#include <stdint.h>

namespace actors {

// Ground contact is at (x,y). Unrelated map tiles are ignored.
void item(uint16_t* fb, int x, int y, char tile, int scale = 1);

} // namespace actors
