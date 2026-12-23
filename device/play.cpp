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
std::string prefix;
void sample(int x=-1,int y=-1,unsigned key=0){ samples.push({key,x,y,Panel}); }
void draw(unsigned dt=32){
    assert(!frame(fb,now+=dt,samples.pop()));
    assert(g.page!=Page::Duel && !g.badSave);
    assert(g.pulseMs<=100 && !(g.file.muteHaptics && g.pulseMs));
}
void capture(const char* id){
    if(!std::getenv("RAIN_CAPTURE"))return;
    std::ofstream out(std::string("out/device/")+prefix+id+".raw",std::ios::binary);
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
void replay(Language lang,const char* label){
    prefix=label;
    save.clear();now=4100;
    init();sample();draw();draw(1100);
    assert(g.file.language==Language::Chinese);
    // The globe can be selected with the d-pad or opened directly by touch.
    key(Up);key(OK);assert(g.page==Page::Languages);
    key(Down);key(Back);assert(g.page==Page::Title&&g.file.language==Language::Chinese);
    tap(372,36);assert(g.page==Page::Languages);
    capture("language");
    tap(220,languageTop+int(lang)*languagePitch+24);
    assert(g.page==Page::Title&&g.file.language==lang);
    init();sample();draw();draw(1100);
    assert(g.file.language==lang&&!g.file.active);
    capture("title");climate();
    tap(121,301);assert(g.page==Page::Script);
    draw(420);capture("dialogue");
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
    const int y=pauseTop+languageRow*pausePitch+12;
    const int steps=g.s().steps,hpBefore=g.s().hp,depth=g.undoDepth;
    tap(174,y);assert(g.page==Page::Languages);
    key(Down);key(OK);
    assert(g.page==Page::Pause&&g.file.language==Language((int(lang)+1)%languageCount));
    assert(g.s().steps==steps && g.s().hp==hpBefore && g.undoDepth==depth);
    tap(174,y);tap(220,languageTop+int(lang)*languagePitch+20);
    assert(g.page==Page::Pause&&g.file.language==lang);
    tap(140,372);assert(g.file.muteHaptics==1);
    init();sample();draw();tap(112,303);expect(4,6,5);
    assert(g.file.muteHaptics==1&&g.file.language==lang);
    sample(330,300);draw();sample(330,206);draw();expect(4,5,6);assert(!g.pulseMs);
    sample();draw(220);key(Menu);tap(146,372);assert(!g.file.muteHaptics);key(Back);
    const auto original=g.s();
    const int kills=g.bag().kills,undo=g.undoDepth;
    const auto hp=rain::preview(original,'0').damage;
    assert(hp==8);
    // Exact defence and exact lethal damage must both stay on the map.
    g.s().atk=rain::enemy('0').def;
    swipe(-76,4);expect(4,5,6);assert(g.expires && std::strstr(g.text,lang==Language::Chinese?"破防":lang==Language::English?"ATK":"防御") && g.s().hp==original.hp);
    g.s()=original;g.s().hp=hp;
    key(Left);expect(4,5,6);assert(std::strstr(g.text,lang==Language::Chinese?"还差 1 点体力":lang==Language::English?"1 more HP":"あと 1") && g.s().hp==hp);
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
    std::printf("PASS  %s, language selector, restart, tap, swipe, toolbar, save, weather, battle, warnings, undo\n",languageNames[int(lang)]);
}
int main(){
    std::ifstream file("assets/rain.bin",std::ios::binary);
    const std::vector<uint8_t> data{std::istreambuf_iterator<char>(file),{}};
    assert(data.size()>1024);
    pack=data.data();
    replay(Language::Chinese,"");
    replay(Language::English,"en-");
    replay(Language::Japanese,"ja-");
}
