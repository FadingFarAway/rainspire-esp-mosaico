#pragma once
#include <cstdint>
#include <cstring>
namespace spire {
#ifdef ESP_PLATFORM
extern const uint8_t pack[] asm("_binary_rain_data_start");
#else
extern const uint8_t* pack;
#endif
inline uint32_t word(const uint8_t* p) {
    uint32_t v;
    memcpy(&v,p,4);
    return v;
}
inline const uint8_t* asset(int i) {return pack+word(pack+8*i);}
inline int bytes(int i) {return int(word(pack+8*i+4));}
enum Sfx { Tick=58, Spark, Foot, Swing, Impact, Win, Dull, Bell, Thunder, Unlock, Forge, Equip, Chime };
void music(int cue,int weather,int setting,int strength=60,int wind=0);
inline int voiceAsset(int i){return i<30?24+i:88+i-30;}
void speak(int id);
int speechLevel(int id); // 0..15 from the actual decoded voice, before mixing
void sfx(Sfx sound);
}
