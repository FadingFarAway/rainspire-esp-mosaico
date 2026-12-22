#pragma once
#include "actors.h"

namespace actors {

// A value of zero keeps the original courier. Sword 1/2 selects the
// minute-hand / star-trail blade, scarf 1/2 the emerald / violet cape,
// brooch 1/2 the sapphire clasp / gold star. Unknown values use the default.
void dressed(uint16_t* fb, int x, int y, Dir d, Pose p, uint32_t ms,
             int scale, int sword, int scarf, int brooch);

} // namespace actors
