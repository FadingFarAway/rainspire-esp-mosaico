#pragma once
#include <stdint.h>

namespace actors {
// The light travels through the same per-row silhouettes as the current
// animation frame. Its edge follows the hair, sword and individual gear
// layers. The render loop has one owner on both targets.
struct KeyLight {
    uint16_t color=0;
    int power=0;
    bool fromLeft=false;
    uint16_t illuminate(uint16_t original,int fromLeftEdge,int fromRightEdge) const {
        if(!power)return original;
        int d=fromLeft?fromLeftEdge:fromRightEdge;
        int amount=d==0?power:d==1?power/2:d<=3?power/4:0;
        if(!amount)return original;
        auto mix=[amount](int a,int b,int cap){
            int v=a+((b*amount+16)>>5);
            return v>cap?cap:v;
        };
        return uint16_t((mix(original>>11,color>>11,31)<<11)|
            (mix((original>>5)&63,(color>>5)&63,63)<<5)|mix(original&31,color&31,31));
    }
};
inline KeyLight currentLight;
struct Illuminate {
    const KeyLight previous;
    explicit Illuminate(KeyLight next):previous(currentLight){currentLight=next;}
    ~Illuminate(){currentLight=previous;}
    Illuminate(const Illuminate&)=delete;
    Illuminate& operator=(const Illuminate&)=delete;
};
}
