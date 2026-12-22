#pragma once
#include <stdint.h>

namespace actors {

// Anchors are ground contact points on a 480 x 480 RGB565 framebuffer.
// Positive integer zoom, normally 1 for the map and 2 or 3 in close-ups.
enum class Dir : uint8_t { Down, Left, Right, Up };
enum class Pose : uint8_t { Idle, Walk, Slash, Riposte, Hit, Cheer };

// ms is elapsed time since the start of this pose. Walk loops every 400 ms.
// Each sword stroke lasts 320 ms, with impact at 145 ms. Hit lasts 260 ms.
void hero(uint16_t* fb, int x, int y, Dir d, Pose p, uint32_t ms, int scale = 1);

// id matches numeric map tiles 0..9. Left and right face the opponent.
// Down and up use the default three-quarter view.
void enemy(uint16_t* fb, int x, int y, int id, Dir d, Pose p, uint32_t ms, int scale = 1);

// '!' clockmaker = false, '@' travelling merchant = true.
void npc(uint16_t* fb, int x, int y, bool merchant, uint32_t ms, int scale = 1);

} // namespace actors
