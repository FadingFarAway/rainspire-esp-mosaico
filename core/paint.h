#pragma once
#include "game.h"
#include "art/items.h"
#include <algorithm>
namespace spire::draw {
using Color=uint16_t;
inline constexpr Color hex(unsigned n){return ((n>>8)&0xf800)|((n>>5)&0x7e0)|((n>>3)&31);}
constexpr Color snow=hex(0xfff8e1),gold=hex(0xffd68a),copper=hex(0xb98547),black=hex(0x090e1b),
    ink=hex(0x101a2d),mist=hex(0xc2d7e5),aqua=hex(0x79f1eb),red=hex(0xff8880),ruby=hex(0x8e3235);
inline Color blend(Color a,Color b,int opacity) {
    uint32_t m=(a|(uint32_t(a)<<16))&0x07e0f81f, n=(b|(uint32_t(b)<<16))&0x07e0f81f;
    uint32_t x=(((n-m)*unsigned(opacity)>>5)+m)&0x07e0f81f;
    return Color(x|x>>16);
}
#ifdef ESP_PLATFORM
// The scenery worker has its own target. All actor and UI drawing stays on
// the game task, including writes to the actor lighting state.
extern __thread Color* screen;
inline void solidSpan(Color* p,int n,Color c){
    if(n<=0)return;
    if(uintptr_t(p)&2){*p++=c;--n;}
    uint32_t pair=uint32_t(c)*65537u;
    auto* aligned=static_cast<Color*>(__builtin_assume_aligned(p,4));
    while(n>=8){
        for(int i=0;i<8;i+=2)__builtin_memcpy(aligned+i,&pair,4);
        aligned+=8;n-=8;
    }
    while(n-->0)*aligned++=c;
}
#else
extern Color* screen;
#endif
inline void dot(int x,int y,Color color,int alpha=32) {
    if(unsigned(x)<480&&unsigned(y)<480){
        Color& d=screen[y*480+x];
        d=alpha==32?color:blend(d,color,alpha);
    }
}
void fill(int x,int y,int w,int h,Color color,int alpha=32);
void stroke(int x,int y,int x2,int y2,Color c,int a=32);
void star(int x,int y,int r,Color c,int alpha=32);
void light(int x,int y,int rx,int ry,Color color,int power);
void shade(int x,int y,int rx,int ry,int strength=25);
void diamond(int x,int y,int size,Color c);
void ring(int x,int y,int rx,int ry,Color c,int alpha=32);
void panel(int x,int y,int w,int h,bool selected=false,int a=30);

// Interface pigments kept separate from the stage lighting and weather.
constexpr Color indigo=hex(0x0b1d30),jade=hex(0x84e5d6),silk=hex(0xefd099),
    cinnabar=hex(0xf85b57),porcelain=hex(0xfff8e9),slate=hex(0xabc8cf);
void heading(int x,int y,const char* label,Color color=silk);
void numeral(int x,int y,int value,Color color=porcelain);
void warning(int x,int y);
void portrait(int id,int x,int y,int size);
void weather(int type,bool stage=false);
void world();
#ifdef ESP_PLATFORM
void backdrop(int zone,uint32_t ms,int panX,int panY,int feetY);
void stageLayer(int zone,int feetY,uint32_t ms,int pan,bool gentle);
#endif
void titleText(int x,int y,const char* label);
void duel();
void mapUI();
int width(const char* s,int sz=1);
void text(int x,int y,const char* s,Color color=snow,int sz=1,int align=0,bool shadow=true);
inline void mid(int x,int y,const char* s,Color color=snow,int sz=1){
    text(x,y,s,color,sz,1);
}
void para(int x,int y,const char* s,int w,Color c=snow,int sz=1,int dy=28,int bottom=421);
void fit(int x,int y,const char* s,int maxWidth,Color c=snow,int sz=1,int align=0);
void button(int x,int y,int w,int h,const char* label,bool selected=false);
void bubble(int x,int y,const char* label,Color color=gold);
const char* fmt(const char* f,...);
}
