#pragma once
#include "platform.h"
#include "languages.h"
#include "quest.h"
#include "workshop.h"
#include "art/gear.h"
#include "sound.h"
#include "art/actors.h"

namespace spire {
#if defined(ESP_PLATFORM) || defined(RAIN_TOUCH)
inline constexpr bool touchBuild=true;
#else
inline constexpr bool touchBuild=false;
#endif
inline constexpr int pauseRows=touchBuild?11:10, pauseTop=touchBuild?66:75, pausePitch=touchBuild?33:35;
inline constexpr int languageRow=5, languageTop=137, languagePitch=62;
enum class Page { Title, Map, Script, Duel, Clash, Market, Decision, Pause, Guide, Journal, Reset, Epilogue, Kit, Commissions, Lesson, Repair, Languages };
using rain::State;
struct Snapshot {
    State state{};
    uint32_t heard=0;
    rain::Workshop bag{};
    int watch=0; // 0 case / 1 recovered hand / 2 restored
    int anchor=-1, ax=0, ay=0;
    int lesson=0;
};
struct Save {
    uint32_t magic;
    // The old 32-bit little-endian field used only its first three bits.
    uint8_t endings;
    Language language;
    uint16_t reserved;
    int mode;
    bool active;
    uint8_t fast;
    uint8_t gentle;
    uint8_t muteHaptics; // Previously the zero-filled byte before the aligned snapshot.
    Snapshot run;
    uint32_t sum;
};
static_assert(offsetof(Save,language)==5 && offsetof(Save,run)==16,"Preserve save files from earlier builds");
struct Line {const char* speaker; const char* caption;};
extern const Line lines[];
// kind: calm, rain, embers, snow, wind. Strength is 0..100, wind is signed.
struct Weather { int kind,strength,wind; bool lightning; };
struct Game {
    Save file{};
    State& s(){return file.run.state;}
    rain::Workshop& bag(){return file.run.bag;}
    Page page=Page::Title, after=Page::Map, origin=Page::Title;
    Input input{0,-1,-1,Missing};
    actors::Dir facing=actors::Dir::Down;
    uint32_t now=0,since=0,repeat=0,moved=0,expires=0,queuedUntil=0,dirty=0,arrival=0,note=0;
    int footX=240,footY=348;
    int dx=0,dy=0,choice=0,idx=0,dialog[10]{},count=0,prevX=0,prevY=0,hit=0;
    int trial=0,queued=0,angle=0,undoDepth=0,change=0;
    char text[104]{},foe=0;
    bool leave=false,touch=false,badSave=false;
    int tapX=-1,tapY=-1;
    unsigned pulseMs=0;
    int age()const{return int(now-since);}
    int moveAge()const{return int(now-moved);}
    int bg()const{return file.run.state.floor/4;}
    int line()const{return dialog[idx];}
    int scenery()const;
    Weather climate()const;
    int weather()const{return climate().kind;}
    int duration()const;
    void render(uint16_t* fb);
};
extern Game game;
}
