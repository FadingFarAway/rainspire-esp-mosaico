#include "game.h"
#include <cstring>

namespace spire {
namespace {
struct Phrase {
    const char *zh,*en,*ja;
    const char* current() const {
        switch(game.file.language){
            case Language::English:return en;
            case Language::Japanese:return ja;
            default:return zh;
        }
    }
};
constexpr Phrase dialogue[]={
#include "locale_dialog.inc"
};
static_assert(sizeof(dialogue)/sizeof(*dialogue)==46);
constexpr Phrase phrases[]={
#include "locale_ui.inc"
#include "locale_world.inc"
    {"语言","Language","言語"},
    {"配音为日语","Voices in Japanese","音声は日本語です"},
    {"取消","Cancel","キャンセル"},
};

// Keep the lookup table in flash. No file parsing or allocation per frame.
constexpr unsigned slots=512;
constexpr unsigned bucket(const char* s){
    unsigned key=0;
    while(*s)key=key*31+uint8_t(*s++);
    return key%slots;
}
struct Index {
    uint16_t ids[slots]{};
    constexpr Index(){
        for(unsigned i=0;i<sizeof(phrases)/sizeof(*phrases);++i){
            unsigned slot=bucket(phrases[i].zh);
            while(ids[slot])slot=(slot+1)%slots;
            ids[slot]=i+1;
        }
    }
};
static_assert(sizeof(phrases)/sizeof(*phrases)<slots);
constexpr Index indexBySource;
}
const char* caption(int id){
    return dialogue[id].current();
}
const char* tr(const char* source){
    if(game.file.language==Language::Chinese)return source;
    for(unsigned slot=bucket(source);indexBySource.ids[slot];slot=(slot+1)%slots){
        const auto& phrase=phrases[indexBySource.ids[slot]-1];
        if(!std::strcmp(source,phrase.zh))return phrase.current();
    }
    return source;
}
}
