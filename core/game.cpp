#include "game.h"
#include <cstdio>
#include <algorithm>
#include <initializer_list>
#include <cstdlib>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

namespace spire {
Game game;
const Line lines[]={
#include "dialog.inc"
};
static_assert(sizeof(lines)/sizeof(Line)==46);
static_assert(sizeof(Save)<3500);
namespace {
using rain::Kind;
using actors::Dir;
Game& g=game;
constexpr uint32_t version=0x52530305;
constexpr int limit=128;
Snapshot* history=nullptr;
int first=0;
uint32_t checksum(const Save& f) {
    const auto* p=reinterpret_cast<const uint8_t*>(&f);
    uint32_t h=5381;
    for(size_t i=0;i<offsetof(Save,sum);i++)h=h*33u+p[i];
    return h;
}
void commit() {
    g.dirty=0;
    g.file.sum=checksum(g.file);
    g.badSave=!writeSave(&g.file,sizeof g.file);
}
void remember(const Snapshot& prev) {
    if(history){
        if(g.undoDepth==limit){first=(first+1)%limit;--g.undoDepth;}
        history[(first+g.undoDepth++)%limit]=prev;
    }
    if(!g.dirty)g.dirty=g.now|1;
}
void hint(const char* msg) {
    if(msg!=g.text)snprintf(g.text,sizeof g.text,"%s",msg);
    g.expires=g.now+1720;
}
// Game-thread event, independent of the sound setting. Queue at most one
// pulse per frame, so simultaneous feedback never stalls or stacks up.
void feedback(Sfx sound,unsigned ms) {
    sfx(sound);
    if(touchBuild && !g.file.muteHaptics)g.pulseMs=std::max(g.pulseMs,ms);
}
void page(Page p,int selected=0) {
    if(g.page==Page::Script || g.page==Page::Market || g.page==Page::Commissions)speak(-1);
    g.since=g.now;g.page=p;g.choice=selected;g.queued=0;
    g.tapX=-1;
    if(p==Page::Clash){g.hit=0;sfx(Swing);}
    if(p==Page::Journal||p==Page::Decision||p==Page::Market||p==Page::Kit||p==Page::Commissions||p==Page::Repair)g.expires=0;
    g.repeat=g.now+320;
}
void say(std::initializer_list<int> ids,Page next=Page::Map) {
    page(Page::Script);g.after=next;g.idx=g.count=0;
    for(int id:ids)g.dialog[g.count++]=id;
    speak(g.line());
}
void toTitle() {
    page(Page::Title);
    g.expires=0;g.moved=0;g.arrival=0;
}
void startNew(){
    g.file.run={};
    g.s()=rain::start();g.bag()=rain::init(g.s());
    rain::job(g.bag(),0);
    g.file.active=true;
    g.undoDepth=0;first=0;g.expires=g.arrival=g.moved=0;
    g.facing=Dir::Down;
    commit();
    say({0,1,2,43,26,30});
}
void nextDialogue(bool skip) {
    if(!skip && g.idx+1<g.count) {
        ++g.idx;g.since=g.now;speak(g.line());return;
    }
    page(g.after);
    if(g.after==Page::Map && !g.s().steps)hint(touchBuild?"点按移动，滑动一次走一格":"向上爬塔，靠近人物或物品互动");
    if(g.after==Page::Epilogue)sfx(Bell);
}
bool once(int id) {
    uint32_t mask=1u<<id;
    bool fresh=!(g.file.run.heard&mask);g.file.run.heard|=mask;return fresh;
}
void undo() {
    if(!g.undoDepth){hint("没有可撤销的行动");sfx(Dull);return;}
    g.file.run=history[(first+--g.undoDepth)%limit];
    g.moved=g.arrival=0;g.expires=0;g.queued=0;
    g.dirty=g.now|1;g.facing=Dir::Down;
    hint("已撤销一步");sfx(Tick);
}
void walk(int dx,int dy) {
    if(g.moved && g.moveAge()<162) {
        g.queued=dx<0?Left:dx>0?Right:dy<0?Up:Down;
        g.queuedUntil=g.now+192;return;
    }
    g.dx=dx;g.dy=dy;
    g.facing=dx<0?Dir::Left:dx>0?Dir::Right:dy<0?Dir::Up:Dir::Down;
    Snapshot before=g.file.run;
    auto e=rain::step(g.s(),dx,dy);
    rain::record(g.bag(),before.state,e,g.s());
    auto& s=g.s();
    switch(e.kind){
    case Kind::Blocked: return;
    case Kind::Locked:
        snprintf(g.text,sizeof g.text,tr("还缺一把%s"),tr(e.value==0?"黄钥匙":e.value==1?"蓝钥匙":"红钥匙"));
        hint(g.text);sfx(Dull);return;
    case Kind::Shop:
        page(Page::Market);
        speak(g.bag().jobs[1]==2?(g.bag().worn[1]?35:37):27);return;
    case Kind::Talk:
        if(g.bag().jobs[0]==2 && s.floor==0)say({45,6});
        else if(s.floor==0)say({3,6,34});
        else if(s.floor==8)say({28,13});
        else say({15,29});
        return;
    case Kind::Choice:
        page(Page::Decision);return;
    case Kind::Unsafe:
        if(touchBuild){
            if(e.value<0)snprintf(g.text,sizeof g.text,tr("无法破防，还差 %d 点攻击"),rain::enemy(e.tile).def+1-s.atk);
            else snprintf(g.text,sizeof g.text,tr("体力不足，还差 %d 点体力"),e.value+1-s.hp);
            hint(g.text);feedback(Dull,78);return;
        }
        [[fallthrough]];
    case Kind::Preview:{
        constexpr Page target=touchBuild?Page::Clash:Page::Duel;
        g.foe=e.tile;g.trial=e.value;
        if(e.tile=='8' && once(9))say({9},target);
        else if(e.tile=='9' && once(29))say({29},target);
        else page(target);
        return;
    }
    case Kind::Stairs:
        remember(before);g.moved=0;g.expires=0;g.arrival=g.now;
        sfx(Bell);g.facing=Dir::Down;
        if(s.floor>before.state.highest){
            if(s.floor==1){
                // The parcel is granted once. Undo also restores its unopened state.
                if(!g.bag().jobs[1])rain::job(g.bag(),1);
                g.bag().mat[0]+=2;g.bag().mat[1]+=2;
                g.file.run.lesson=1;
                say({4,38,32},Page::Lesson);
            }
            if(s.floor==4){
                if(g.bag().jobs[0]==1&&rain::job(g.bag(),0))say({31,7});
                else say({7});
            }
            if(s.floor==8){
                if(g.bag().jobs[1]==1&&rain::job(g.bag(),1))say({41,33,11});
                else say({41,11});
            }
            if(s.floor==10)say({13,14});
            if(s.floor==11)say({15,42});
        }
        commit();return;
    case Kind::Door:feedback(Unlock,54);hint("门锁开启");break;
    case Kind::Pickup:
        feedback(Spark,38);
        if(e.tile=='?'){
            say({e.value==1?5:e.value==2?8:12});
        }else{
            const char* attr=(e.tile=='a'||e.tile=='s')?"攻":(e.tile=='d'||e.tile=='t')?"防":
                             (e.tile=='p'||e.tile=='P')?"体力":"";
            snprintf(g.text,sizeof g.text,"%s  %s +%d",tr(rain::name(e.tile)),tr(attr),e.value);
            hint(g.text);
        }
        break;
    default:feedback(Foot,22);break;
    }
    remember(before);
    g.prevX=before.state.x;g.prevY=before.state.y;g.moved=g.now;g.change=e.kind==Kind::Pickup?1:e.kind==Kind::Door?2+e.value:0;
    if(e.tile=='?')commit();
}
void direction(int k) {
    if(k&Up)walk(0,-1);
    else if(k&Down)walk(0,1);
    else if(k&Left)walk(-1,0);
    else if(k&Right)walk(1,0);
}
void interact(){
    for(int k : {int(Up),int(Down),int(Left),int(Right)}) {
        const char c=rain::tile(g.s(),g.s().x+(k==Right)-(k==Left),g.s().y+(k==Down)-(k==Up));
        if(c=='!'||c=='@'||c=='*'){direction(k);return;}
    }
    if(g.dx||g.dy)walk(g.dx,g.dy);
    else hint("移动到目标格互动，菜单可查操作");
}
void settle(){
    Snapshot before=g.file.run;
    auto e=rain::step(g.s(),g.dx,g.dy,true);
    page(Page::Map);g.moved=0;
    if(e.kind!=Kind::Battle)return;
    rain::record(g.bag(),before.state,e,g.s());
    remember(before);
    snprintf(g.text,sizeof g.text,tr("%s  体力 -%d  金币 +%d"),tr(rain::enemy(e.tile).name),e.value,rain::enemy(e.tile).gold);
    hint(g.text);feedback(Win,e.tile>='8'?95:44);
    if(e.tile=='8'){
        g.file.run.watch=1;
        if(g.bag().jobs[0]==1 && rain::job(g.bag(),0))say({10,31,39},Page::Repair);
        else say({10,39},Page::Repair);
    }
    if(e.tile=='9')say({14,15});
    if(e.tile>='8')commit();
}
void cycle(int k,int size){
    int delta=k&(Right|Down)?1:k&(Left|Up)?-1:0;
    if(delta){g.choice=(g.choice+size+delta)%size;sfx(Tick);}
}
bool row(int y,int start,int spacing,int count) {
    if(y<start||y>=start+spacing*count)return false;
    g.choice=(y-start)/spacing;return true;
}
void goPause(int n=0){
    if(g.dirty)commit();
    page(Page::Pause,n);
}
// This shortcut is unlocked by repairing the story watch. It can visit only
// the lower landing of a chapter already entered on foot. Keep an exact
// return point, even if the courier takes the stairs during the detour.
void travel(int i) {
    Snapshot old=g.file.run;
    auto& a=g.file.run;
    if(a.watch!=2){hint("先找回怀表的分针");sfx(Dull);return;}
    if(i==3) {
        if(a.anchor<0){hint("还没有标记来处");return;}
        a.state.floor=a.anchor;a.state.x=a.ax;a.state.y=a.ay;a.anchor=-1;
    }else{
        int dest=rain::LetterFloors[i];
        if(dest>g.s().highest){hint("尚未到达这层");return;}
        if(dest==g.s().floor){hint("你就在这一层");return;}
        if(a.anchor<0){a.anchor=g.s().floor;a.ax=g.s().x;a.ay=g.s().y;}
        a.state.floor=dest;
        for(int y=0;y<9;y++)for(int x=0;x<9;x++)if(rain::tile(g.s(),x,y)=='['){
            g.s().x=x;g.s().y=y;
        }
    }
    remember(old);g.expires=0;g.moved=0;g.arrival=g.now;g.facing=Dir::Down;
    sfx(Chime);page(Page::Map);commit();
}
void changeGear(int id,bool makeMore){
    auto& w=g.bag();
    Snapshot before=g.file.run;
    if(!rain::owned(w,id)||(id>=6&&makeMore)){
        if(!rain::craft(w,id)){hint("材料不足，拾取物品或击败敌人可获得");sfx(Dull);return;}
        hint(id<6?"已合成，再次确认穿戴":"放入行囊，确认使用");feedback(Forge,56);
    }else if(id>=6){
        if(!rain::use(w,g.s(),id)){hint("现在无法使用");sfx(Dull);return;}
        hint("已恢复体力");sfx(Spark);
    }else {
        if(!rain::wear(w,g.s(),id))return;
        hint(rain::equipped(w,id)?"已穿戴":"已卸下");feedback(Equip,36);
    }
    remember(before);commit();
}
void action(unsigned key,int x,int y) {
    auto& f=g.file;auto& s=g.s();
    bool tap=x>=0;
    bool yes=key&OK,back=key&(Back|Menu);
    switch(g.page){
    case Page::Title:{
        int rows=f.active?4:3;
        cycle(key,rows+1);
        if((tap&&x>=279&&y<71)||(yes&&g.choice==rows)){
            g.origin=Page::Title;
            page(Page::Languages,int(f.language));sfx(Tick);break;
        }
        if(tap && x<249)yes=row(y,284,43,rows);
        if(yes){
            sfx(Tick);
            int n=g.choice+(f.active?0:1);
            if(!n){page(f.run.watch==1?Page::Repair:f.run.lesson==1?Page::Lesson:Page::Map);g.arrival=g.now;g.moved=0;}
            if(n==1){
                if(f.active){g.origin=Page::Title;page(Page::Reset,1);}
                else startNew();
            }
            if(n==2){g.origin=Page::Title;page(Page::Guide);}
            if(n==3)g.leave=true;
        }
        break;
    }
    case Page::Languages:{
        const int previous=g.origin==Page::Title?(f.active?4:3):languageRow;
        if(back||(tap&&y>=351)){
            page(g.origin,previous);sfx(Tick);break;
        }
        cycle(key,languageCount);
        if(yes||(tap&&x>=78&&x<402&&row(y,languageTop,languagePitch,languageCount))){
            if(g.choice!=int(f.language)){
                f.language=Language(g.choice);g.expires=0;
                commit();
            }
            sfx(Tick);
            page(g.origin,g.origin==Page::Title?0:previous);
        }
        break;
    }
    case Page::Script:
        if(key&Undo || (tap&&x<102&&y>=425)){g.since=g.now;speak(g.line());}
        else if(yes||tap||back)nextDialogue(back||(tap&&x>382&&y<65));
        break;
    case Page::Map:
        if(key&Undo || (tap&&y>=433&&x>=298&&x<387)){undo();break;}
        if(back || (tap&&y>=433&&x>=387)){goPause();break;}
        if(tap&&y>=433){g.angle=0;page(x<189?Page::Kit:Page::Journal);break;}
        if(tap){
            int dx=x-g.footX,dy=y-g.footY;
            if(abs(dx)<=21&&abs(dy)<=17){interact();break;}
            key=abs(dx)*38>abs(dy)*49?(dx<0?Left:Right):(dy<0?Up:Down);
        }
        if(yes)interact(); else direction(key);
        break;
    case Page::Duel:{
        if(key&(Right|Left)){g.choice=1-g.choice;sfx(Tick);}
        if(back||(yes&&g.choice)||(tap&&y>=394&&x<216)){page(Page::Map);break;}
        if(yes||(tap&&y>=394)){
            if(!rain::preview(s,g.foe).win){page(Page::Map);hint("先寻找装备或强化属性");break;}
            page(Page::Clash);
        }
        break;
    }
    case Page::Clash:
        if((yes||tap||back)&&g.age()>180)settle();
        break;
    case Page::Market:
        if(back||(tap&&y>401)){page(Page::Map);g.expires=0;break;}
        cycle(key,3);
        if(yes||(tap&&row(y,216,54,3))){
            Snapshot b=f.run;
            auto e=rain::buy(s,g.choice);
            if(e.kind==Kind::Bought){remember(b);sfx(Spark);hint("交易成功");}
            else {sfx(Dull);hint("金币不足");}
        }
        break;
    case Page::Decision:
        if(back||(tap&&y>398)){page(Page::Map);break;}
        cycle(key,3);
        if(yes||(tap&&row(y,203,56,3))){
            int n=g.choice+1;
            State ending=s;
            if(rain::decide(ending,n).kind!=Kind::End){
                hint("蓝钥匙能打开低层的信室");sfx(Dull);break;
            }
            // The persistent state remains at the mailbox so the other endings can be tried.
            f.endings|=1u<<(n-1);g.trial=n;commit();
            if(n==1)say({16,17},Page::Epilogue);
            if(n==2)say({18,19},Page::Epilogue);
            if(n==3)say({20,21,22,23,24,25},Page::Epilogue);
        }
        break;
    case Page::Pause:
        if(back||(tap&&y>433)){page(Page::Map);break;}
        cycle(key,pauseRows);
        if(yes||(tap&&row(y,pauseTop,pausePitch,pauseRows))){
            sfx(Tick);
            switch(g.choice){
            case 0: page(Page::Map);break;
            case 1: g.angle=0;page(Page::Kit);break;
            case 2: page(Page::Journal);break;
            case 3: page(Page::Commissions);break;
            case 4: g.origin=Page::Pause;page(Page::Guide);break;
            case languageRow: g.origin=Page::Pause;page(Page::Languages,int(f.language));break;
            case 6: f.mode=(f.mode+1)%3;commit();break;
            case 7: f.fast=!f.fast;commit();break;
            case 8: f.gentle=!f.gentle;commit();break;
            case 9:
                if(touchBuild){
                    f.muteHaptics=!f.muteHaptics;
                    if(!f.muteHaptics)g.pulseMs=46;
                    commit();break;
                }
                [[fallthrough]];
            case 10: commit();toTitle();break;
            }
        }
        break;
    case Page::Lesson:{
        cycle(key,3);
        if(back||yes||(tap&&row(y,295,49,3))){
            int id=2*g.choice;
            if(!back&&id<4){
                if(!rain::owned(g.bag(),id))rain::craft(g.bag(),id);
                if(!rain::equipped(g.bag(),id))rain::wear(g.bag(),s,id);
                hint(id?"穿上苔风披肩  防御 +1":"佩上霁雨剑  攻击 +1");sfx(Forge);
            }else hint("材料已收好，可从菜单进入工坊");
            f.run.lesson=2;page(Page::Map);commit();
        }
        break;
    }
    case Page::Repair:
        if(yes||back||(tap&&y>286)){
            f.run.watch=2;sfx(Chime);commit();say({40});
        }
        break;
    case Page::Kit:
        if(back||(tap&&y<54&&x>365)){page(Page::Map);g.expires=0;break;}
        if((key&Undo)||(tap&&x<235&&y>=74&&y<314)){
            g.angle=(g.angle+1)%4;sfx(Tick);break;
        }
        cycle(key&(Up|Down),8);
        if(tap&&x>=235&&row(y,64,35,8)){g.expires=0;sfx(Tick);break;}
        if(yes||(key&(Left|Right))||(tap&&y>=408)) {
            bool extra=(key&Left)||(tap&&x<240);
            if(g.choice>=6 && !rain::owned(g.bag(),g.choice) && ((tap&&x>=240)||(key&Right))){
                hint("先合成一件再使用");break;
            }
            changeGear(g.choice,extra);
        }
        break;
    case Page::Commissions:
        if(back||(tap&&y>408)){page(Page::Map);g.expires=0;break;}
        cycle(key,2);
        if(yes||(tap&&row(y,99,146,2))){
            int i=g.choice;
            auto& w=g.bag();int j=w.jobs[i];
            if(!j){hint("到达换邮所后就能收到委托");sfx(Dull);}
            else if(j==1&&rain::job(w,i)){sfx(Spark);speak(i?33:31);hint("回礼已放进行囊");commit();}
            else speak(i?(j==2?44:32):(j==2?45:w.kills?36:30));
        }
        break;
    case Page::Journal:{
        if(back||(tap&&y>409)){page(Page::Map);g.expires=0;break;}
        cycle(key&(Up|Down),4);
        if(yes||(key&Right)||(tap&&row(y,144,55,4))){
            int n=g.choice+1;
            if(n==4||(key&Right)||(tap&&x>300)||!rain::hasLetter(s,n))travel(n-1);
            else say({n==1?5:n==2?8:12},Page::Journal);
        }
        break;
    }
    case Page::Guide:
        if(back){page(g.origin,g.origin==Page::Pause?4:int(f.active)+1);break;}
        if(yes||tap){
            if(++g.choice>=3)page(g.origin,g.origin==Page::Pause?4:int(f.active)+1);
        }else cycle(key,3);
        break;
    case Page::Reset:
        if(back){page(g.origin);break;}
        cycle(key,2);
        if(yes||(tap&&row(y,245,56,2))){
            if(!g.choice)startNew();else page(g.origin);
        }
        break;
    case Page::Epilogue:
        if(yes||tap||back)toTitle();
        break;
    }
}
}
int Game::duration()const{
    int rounds=rain::preview(file.run.state,foe).rounds;
    return file.fast?400:rounds<=1?545:1180;
}
int Game::scenery()const{
    if(page==Page::Title||page==Page::Reset||((page==Page::Guide||page==Page::Languages)&&origin==Page::Title))return 0;
    if(page==Page::Epilogue)return trial-1;
    if(page==Page::Script){
        int id=line();
        if(id<=3||id==26||id==24||id==25||id==43)return 0;
        if(id==9||id==10||id==39||id==40)return 1;
    }
    return bg();
}
Weather Game::climate()const{
    if((page==Page::Script && (line()==24||line()==25)) ||
       (page==Page::Epilogue && trial==3))return {0,0,0,false};
    // Adjacent intervals with the same kind form one front. Fade in and out
    // only at a change of precipitation, keeping gusts continuous throughout.
    struct Front { int kind,amount,wind; };
    static constexpr Front forecast[3][8]={
        {{1,84,-58},{1,34,-21},{4,68,78},{3,24,26},{3,88,-65},{0,0,-8},{4,38,40},{1,43,-24}},
        {{2,34,22},{4,82,88},{2,86,-62},{2,48,-16},{4,31,24},{0,0,5},{2,58,-48},{2,94,76}},
        {{3,42,25},{3,90,79},{4,70,-82},{3,25,-28},{0,0,5},{1,32,28},{1,86,-56},{4,36,-38}}
    };
    const int zone=std::clamp(scenery(),0,2);
    const bool title=page==Page::Title || page==Page::Reset || ((page==Page::Guide||page==Page::Languages)&&origin==Page::Title);
    const auto *cycle=forecast[zone];
    const int i=((now/15600u)+(title?0:file.run.state.floor%4)*2)&7;
    const int t=now%15600u;
    const auto a=cycle[(i+7)&7],b=cycle[i],c=cycle[(i+1)&7];
    auto blend=[](int x,int y,int u){return x+(y-x)*u/2400;};
    int amount=b.amount,wind=b.wind;
    if(t<2400){
        amount=blend(a.kind==b.kind?(a.amount+b.amount)/2:0,b.amount,t);
        wind=blend((a.wind+b.wind)/2,b.wind,t);
    }else if(t>13200){
        amount=blend(b.amount,c.kind==b.kind?(b.amount+c.amount)/2:0,t-13200);
        wind=blend(b.wind,(b.wind+c.wind)/2,t-13200);
    }
    const int gust=100-abs(int(now%4600u)-2300)/23;
    wind=wind*(82+gust*36/100)/100;
    amount=std::min(100,amount*(85+gust*25/100)/100);
    return {b.kind,amount,std::clamp(wind,-100,100),
            !file.gentle && b.kind==1 && b.amount>=70 && t>=10538 && t<10990};
}
void init() {
    game=Game{};first=0;
    if(!history){
#ifdef ESP_PLATFORM
        history=static_cast<Snapshot*>(heap_caps_calloc(limit,sizeof(Snapshot),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
        static Snapshot cache[limit];history=cache;
#endif
    }
    if(!loadSave(&g.file,sizeof g.file) || g.file.magic!=version ||
       checksum(g.file)!=g.file.sum || g.file.mode<0 || g.file.mode>2 || !rain::valid(g.bag(),g.s()) ||
       g.file.run.watch<0 || g.file.run.watch>2 || g.file.run.anchor>g.s().highest ||
       (g.file.run.anchor>=0&&(unsigned(g.file.run.ax)>=9||unsigned(g.file.run.ay)>=9))){
        g.file={};g.file.magic=version;g.s()=rain::start();g.bag()=rain::init(g.s());
    }
    if(int(g.file.language)>=languageCount)g.file.language=Language::Chinese;
    speak(-1);music(0,1,g.file.mode);
}
void flushSave() { if(g.dirty || g.badSave)commit(); }
bool frame(uint16_t* fb,uint32_t ms,Input in) {
    g.now=ms;
    g.pulseMs=0;
    if(g.climate().lightning){
        static uint32_t lastStorm=UINT32_MAX;
        if(lastStorm!=ms/15600u){sfx(Thunder);lastStorm=ms/15600u;}
    }
    if(g.page==Page::Clash){
        int t=g.age();
        if(t>=g.duration())settle();
        else {
            bool exchange=!g.file.fast && rain::preview(g.s(),g.foe).rounds>1;
            int next=exchange&&t>=815?3:exchange&&t>=485?2:t>=145?1:0;
            if(next>g.hit){g.hit=next;feedback(Impact,next==2?42:g.foe>='8'?85:62);}
        }
    }
    unsigned press=in.held&~g.input.held;
    const unsigned d=in.held&15;
    if(d && (press&15))g.repeat=ms+320;
    else if(d&&int32_t(ms-g.repeat)>=0) {
        press|=d;g.repeat=ms+(g.page==Page::Map?193:210);
    }
    bool touched=in.touchX>=0&&!g.touch;
    int tx=in.touchX,ty=in.touchY;
    if(touchBuild && g.page==Page::Map){
        // Defer only map taps. A swipe consumes this contact until lift,
        // even if it crosses the bottom bar, reverses or begins a fight.
        if(press)g.tapX=-1;
        if(touched && ty<433){
            touched=false;
            if(!press){g.tapX=tx;g.tapY=ty;}
        }
        if(g.tapX>=0){
            if(tx<0){
                touched=true;tx=g.tapX;ty=g.tapY;g.tapX=-1;
            }else{
                const int dx=tx-g.tapX,dy=ty-g.tapY;
                if(std::max(abs(dx),abs(dy))>=24){
                    press=abs(dx)>abs(dy)?(dx<0?Left:Right):(dy<0?Up:Down);
                    g.tapX=-1;
                }
            }
        }
    }
    if(in.pad!=g.input.pad)g.note=ms+2000;
    g.input=in;g.touch=in.touchX>=0;
    if(press||touched)action(press,touched?tx:-1,ty);
    else if(g.queued && g.page==Page::Map && g.moveAge()>=165){
        int q=g.queued;g.queued=0;if(int32_t(g.queuedUntil-ms)>0)direction(q);
    }
    if(g.dirty && int32_t(ms-g.dirty)>8000)commit();
    if(g.expires&&int32_t(ms-g.expires)>=0)g.expires=0;
    if(g.note&&int32_t(ms-g.note)>=0)g.note=0;
    if(g.arrival&&int32_t(ms-g.arrival)>1560)g.arrival=0;
    if(g.moved&&g.moveAge()>800)g.moved=0;
    const int cue=(g.page==Page::Title||g.page==Page::Reset||
        ((g.page==Page::Guide||g.page==Page::Languages)&&g.origin==Page::Title)||g.page==Page::Epilogue)?0:
        (g.page==Page::Duel||g.page==Page::Clash)?3:g.scenery();
    const auto sky=g.climate();
    music(cue,sky.kind,g.file.mode,sky.strength,sky.wind);
    g.render(fb);
    return g.leave;
}
}
