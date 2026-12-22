// Replay touch contacts through the 125 Hz input queue and the real board frame loop.
#include "main/controls.hpp"
#include "core/game.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
#include <string>

namespace spire {
const uint8_t *pack;
static std::vector<uint8_t> save;
bool loadSave(void *p,size_t n){
    if(save.size()!=n)return false;
    memcpy(p,save.data(),n);return true;
}
bool writeSave(const void *p,size_t n){
    save.resize(n);memcpy(save.data(),p,n);return true;
}
}
using namespace spire;
static_assert(touchBuild);
namespace {
Game& g=game;
board::Samples samples;
uint16_t fb[480*480];
uint32_t now=4100;
void sample(int x=-1,int y=-1,unsigned key=0){ samples.push({key,x,y,Panel}); }
void draw(unsigned dt=32){
    assert(!frame(fb,now+=dt,samples.pop()));
    assert(g.page!=Page::Duel && !g.badSave);
    assert(g.pulseMs<=100 && !(g.file.muteHaptics && g.pulseMs));
}
void capture(const char* id){
    if(!std::getenv("RAIN_CAPTURE"))return;
    std::ofstream out(std::string("out/device/")+id+".raw",std::ios::binary);
    out.write(reinterpret_cast<char*>(fb),sizeof fb);
    assert(out.good());
}
void tap(int x,int y){
    sample(x,y);sample();draw();draw();
}
void swipe(int dx,int dy){
    // Complete the whole gesture between two renders.
    sample(211,180);sample(212,181);sample(211+dx,180+dy);sample();
    draw();draw();draw();draw(190);
}
void key(int k){sample(-1,-1,k);sample();draw();draw();}
void expect(int x,int y,int steps){
    assert(g.page==Page::Map && g.s().x==x && g.s().y==y && g.s().steps==steps);
}
void climate(){
    int high[5]{},low[5]={100,100,100,100,100},minWind=0,maxWind=0;
    bool lightning=false;
    const auto last=g.now;
    for(int i=0;i<8*15600;i+=50){
        g.now=uint32_t(i);
        const auto w=g.climate();
        assert(w.kind>=0 && w.kind<=4 && w.strength>=0 && w.strength<=100 && std::abs(w.wind)<=100);
        high[w.kind]=std::max(high[w.kind],w.strength);
        low[w.kind]=std::min(low[w.kind],w.strength);
        minWind=std::min(minWind,w.wind);maxWind=std::max(maxWind,w.wind);
        if(w.lightning){
            assert(w.kind==1);
            lightning=true;g.file.gentle=1;assert(!g.climate().lightning);g.file.gentle=0;
        }
    }
    for(int i:{1,3,4})assert(low[i]<25 && high[i]>65);
    assert(lightning && minWind<-35 && maxWind>35);
    g.now=last;
}
}
int main(){
    std::ifstream file("assets/rain.bin",std::ios::binary);
    const std::vector<uint8_t> data{std::istreambuf_iterator<char>(file),{}};
    assert(data.size()>1024);
    pack=data.data();
    init();sample();draw();draw(1100);capture("title");climate();
    tap(121,301);assert(g.page==Page::Script);
    tap(440,30);draw(2300);expect(4,7,0);capture("rain");
    // Start on the left side but slide right. Reversal and a held finger
    // must not retrigger or open a toolbar as we drag across it.
    sample(60,170);draw();expect(4,7,0);
    sample(171,182);draw();expect(5,7,1);assert(g.pulseMs==22);
    sample(25,454);draw(540);sample();draw();expect(5,7,1);
    swipe(-90,6);expect(4,7,2);
    swipe(4,-120);expect(4,6,3);
    swipe(6,88);expect(4,7,4);
    swipe(0,60);expect(4,7,4); // wall
    // Touch, a few pixels of jitter, lift: use tap semantics exactly once.
    sample(240,115);draw();sample(243,112);draw();expect(4,7,4);
    sample();draw();expect(4,6,5);draw(225);
    tap(421,458);assert(g.page==Page::Pause);capture("menu");
    tap(140,372);assert(g.file.muteHaptics==1);
    init();sample();draw();tap(112,303);expect(4,6,5);
    assert(g.file.muteHaptics==1);
    sample(330,300);draw();sample(330,206);draw();expect(4,5,6);assert(!g.pulseMs);
    sample();draw(220);key(Menu);tap(146,372);assert(!g.file.muteHaptics);key(Back);
    const auto original=g.s();
    const int kills=g.bag().kills,undo=g.undoDepth;
    const auto hp=rain::preview(original,'0').damage;
    assert(hp==8);
    // Exact defence and exact lethal damage must both stay on the map.
    g.s().atk=rain::enemy('0').def;
    swipe(-76,4);expect(4,5,6);assert(g.expires && std::strstr(g.text,"破防") && g.s().hp==original.hp);
    g.s()=original;g.s().hp=hp;
    key(Left);expect(4,5,6);assert(std::strstr(g.text,"还差 1 点体力") && g.s().hp==hp);
    assert(g.bag().kills==kills && g.undoDepth==undo && g.s().gold==original.gold);
    assert(rain::tile(g.s(),3,5)=='0');capture("warning");
    g.s()=original;
    sample(340,210);draw();sample(250,210);draw();
    assert(g.page==Page::Clash && g.hit==0);
    draw(165);assert(g.pulseMs==62 && g.hit==1);capture("clash");
    draw(1300);sample();draw();expect(3,5,7);
    assert(g.s().hp==original.hp-hp && g.s().gold==original.gold+3 && g.bag().kills==kills+1);
    key(Undo);expect(4,5,6);assert(g.s().hp==original.hp && rain::tile(g.s(),3,5)=='0');
    draw(39000-now);assert(g.weather()==4);capture("wind");
    draw(69500-now);assert(g.weather()==3);capture("snow");
    std::puts("PASS  tap, four swipes, quick flick, held/reversed drag, toolbar, vibration/save, weather, auto battle, two warnings, undo");
}
