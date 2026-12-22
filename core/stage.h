#pragma once
#include <cstdint>
namespace spire::draw {
// The skyline and the performance area use the same moving camera. With
// feetY == 0 the near plane is the walkable tower instead of a balustrade.
void sky(int zone, uint32_t ms, int panX, int panY, int feetY=0);
void stage(int zone, int feetY, uint32_t ms, int panX);
}
