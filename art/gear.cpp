#include "gear.h"
#include "actors_blit.h"
#include "actors_pose.h"

namespace actors {
namespace {
using detail::Frame;
#include "gear.inc"
static_assert(sizeof(layers)/sizeof(layers[0]) == 3*detail::kHeroStride);

inline int valid(int slot) {
    return slot==1 || slot==2 ? slot : 0;
}
} // namespace

void dressed(uint16_t* fb, int x, int y, Dir d, Pose p, uint32_t ms,
             int scale, int sword, int scarf, int brooch) {
    hero(fb,x,y,d,p,ms,scale);
    if (!(sword || scarf || brooch)) return;
    const uint16_t* patches = layers[detail::heroFrame(d,p,ms)];
    const uint16_t* palette = detail::flashAt(p,ms) ? flashColors : colors;

    // Index by the cumulative outfit so even a sword crossing the scarf
    // on a reverse stroke has its original occlusion.
    int style = 0;
    auto add = [&](int slot) {
        if (slot==0) return;
        style += slot;
        const uint16_t id = patches[style-1];
        if (id!=0xffff) {
            detail::blit(fb,x,y,frames[id],d==Dir::Left,scale,rows,pixels,palette);
        }
    };
    add(valid(sword)*9);
    add(valid(scarf)*3);
    add(valid(brooch));
}

} // namespace actors
