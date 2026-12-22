#include "items.h"
#include "actors_blit.h"

namespace actors {
namespace {
using detail::Frame;
#include "items.inc"
constexpr char kTiles[] = "ybrYBRpPadst$?*";
static_assert(sizeof(kTiles)-1 == sizeof(frames)/sizeof(frames[0]));
} // namespace

void item(uint16_t* fb, int x, int y, char tile, int scale) {
    for (int i=0; kTiles[i]; ++i) {
        if (kTiles[i] == tile) {
            detail::blit(fb,x,y,frames[i],false,scale,rows,pixels,colors);
            return;
        }
    }
}

} // namespace actors
