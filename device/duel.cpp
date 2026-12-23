// Combat presentation probes for the touch build. Drive
// platform input, inspect the actual rendered HP bars and check settlement.
#include "core/paint.h"
#include "art/lighting.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>

namespace spire {
const uint8_t* pack;
bool loadSave(void*,size_t){return false;}
bool writeSave(const void*,size_t){return true;}
}
using namespace spire;
static_assert(touchBuild);
namespace {
Game& g=game;
uint16_t pixels[480*480];
void show(int t,unsigned held=0,int x=-1,int y=-1){
    bool quit=frame(pixels,t,{held,x,y,Missing});
    assert(!quit&&actors::currentLight.power==0);
}
void start(){
    init();
    show(0);show(50,OK);show(100);show(150,Back);
    assert(g.page==Page::Map);
    show(400,Up);show(500);show(700,Up);show(900);
    assert(rain::tile(g.s(),g.s().x-1,g.s().y)=='0');
}
void bars(int hero,int foe,int total){
    int a=0,b=0;
    for(int x=0;x<190;++x){
        a+=pixels[480*81+31+x]==draw::jade;
        b+=pixels[480*81+259+x]==draw::gold;
    }
    assert(a==(190*hero+total-1)/total);
    assert(b==(190*foe+16)/17);
}
void route(bool fast,bool gentle,int mode,bool skip){
    start();
    g.file.fast=fast;g.file.gentle=gentle;
    auto& s=g.s();
    if(mode==1)s.atk=22; // one hit
    if(mode==2)s.def=9;  // block
    int hp=s.hp,gold=s.gold;
    auto f=rain::preview(s,'0');
    show(1200,Left);
    assert(g.page==Page::Clash&&g.foe=='0');
    int startMs=g.since,length=g.duration();
    bool combo=!fast&&mode!=1;
    assert(length==(fast?400:combo?1180:545));
    for(int ms:{1,53,119,144,145,166,180,222,291,342,399,484,485,520,646,743,814,815,872,949,1020,1179}){
        if(ms>=length|| (skip&&ms>180))break;
        show(startMs+ms,ms==180?OK:0);
        assert(g.page==Page::Clash&&s.hp==hp&&s.gold==gold);
        bars(hp-(ms>=(combo?485:145)?f.damage:0),ms<145?17:combo&&ms<815?10:0,hp);
    }
    show(startMs+(skip?181:length),skip?Back:0);
    assert(g.page==Page::Map&&s.hp==hp-f.damage&&s.gold==gold+3);
    show(startMs+length+250);
    assert(s.hp==hp-f.damage&&s.gold==gold+3&&g.bag().kills==1);
}
}
int main(){
    std::ifstream file("assets/rain.bin",std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(file),{}};
    assert(data.size()>1024);pack=data.data();
    for(bool fast:{false,true})for(bool gentle:{false,true})
        for(int mode:{0,1,2})for(bool skip:{false,true})route(fast,gentle,mode,skip);
    start();g.s().hp=8;show(1000,Left);
    assert(g.page==Page::Map&&g.s().hp==8&&g.bag().kills==0);
    std::puts("PASS  24 combat timelines, HP bars, block, lethal preview, skip, settlement");
}
