#pragma once
#include "actors.h"

namespace actors::detail {

// All clothing layers use exactly the same frame and flash window as the body.
constexpr int kHeroStride = 9+8+8+8+4+8;

inline int idle(uint32_t ms) {
    return ms % 3200u >= 3110u ? 8 : int(ms/133u % 8u);
}

inline bool flashAt(Pose p, uint32_t ms) {
    return p==Pose::Hit && (ms<55u || (ms>=120u && ms<155u));
}

inline int heroFrame(Dir d, Pose p, uint32_t ms) {
    const int direction = d==Dir::Down ? 0 : (d==Dir::Up ? 2 : 1);
    int n;
    if (p==Pose::Walk) n = 9+int(ms/50u%8u);
    else if ((p==Pose::Slash || p==Pose::Riposte) && ms<320u)
        n = (p==Pose::Slash ? 17 : 25)+int(ms/40u);
    else if (p==Pose::Hit && ms<260u) n = 33+int(ms/65u);
    else if (p==Pose::Cheer) n = 37+int(ms/90u%8u);
    else n = idle(ms);
    return direction*kHeroStride+n;
}

} // namespace actors::detail
