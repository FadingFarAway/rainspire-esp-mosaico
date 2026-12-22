#include "actors.h"
#include "actors_blit.h"
#include "actors_pose.h"

namespace actors {
namespace {

using detail::Frame;
#include "actors.inc"

// The order matches all_frames() in art/actors.py.
constexpr int kEnemyStart = 3*detail::kHeroStride;
constexpr int kEnemyStride = 8+8+4;
constexpr int kHumanStart = kEnemyStart+10*kEnemyStride;
static_assert(sizeof(frames)/sizeof(frames[0]) == kHumanStart+2*9);

void draw(uint16_t* fb, int x, int y, int index, bool flip, int scale, bool flash) {
    detail::blit(fb,x,y,frames[index],flip,scale,rows,pixels,flash ? flashColors : colors);
}

} // namespace

void hero(uint16_t* fb, int x, int y, Dir d, Pose p, uint32_t ms, int scale) {
    draw(fb,x,y,detail::heroFrame(d,p,ms),d==Dir::Left,scale,detail::flashAt(p,ms));
}

void enemy(uint16_t* fb, int x, int y, int id, Dir d, Pose p, uint32_t ms, int scale) {
    if (id<0 || id>=10) return;
    int n;
    if ((p==Pose::Slash || p==Pose::Riposte) && ms<320u) n = 8+int(ms/40u);
    else if (p==Pose::Hit && ms<260u) n = 16+int(ms/65u);
    else n = int(ms/(id==5 ? 58u : (id==3 ? 78u : 117u))%8u);
    draw(fb,x,y,kEnemyStart+id*kEnemyStride+n,d==Dir::Left,scale,detail::flashAt(p,ms));
}

void npc(uint16_t* fb, int x, int y, bool merchant, uint32_t ms, int scale) {
    draw(fb,x,y,kHumanStart+(merchant ? 9 : 0)+detail::idle(ms),false,scale,false);
}

} // namespace actors
