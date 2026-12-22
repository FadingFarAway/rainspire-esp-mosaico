#include "platform.h"
#include "sound.h"
#include <atomic>
#include <algorithm>

namespace spire {
namespace {
// Control values cross from the game thread to the I2S/AudioQueue callback.
// The monotonically increasing tag retriggers identical short effects.
std::atomic<unsigned> voice{0},effect{0},config{0},mouth{0};
struct Stream {
    const uint8_t *data{};
    int length=0,head=0,val=0,index=0;
    void start(int id) {
        head=val=index=0;
        length=id?bytes(id)*2:0;
        data=id?asset(id):nullptr;
    }
    int next() {
        static constexpr int16_t step[]={
          7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,
          60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,
          307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,
          1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,
          4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,
          15289,16818,18500,20350,22385,24623,27086,29794,32767};
        static constexpr int mod[]={-1,-1,-1,-1,2,4,6,8};
        if(head>=length)return 0;
        int code=data[head>>1];
        code=(head&1)?code&15:code>>4;
        ++head;
        int s=step[index],d=s>>3;
        if(code&4)d+=s;
        if(code&2)d+=s>>1;
        if(code&1)d+=s>>2;
        index=std::clamp(index+mod[code&7],0,88);
        val=std::clamp(val+((code&8)?-d:d),-32768,32767);
        return val;
    }
};
void set(std::atomic<unsigned>& tag,int id) {
    tag.store(((tag.load()+256)&~255u)|id);
}
}
void music(int cue,int weather,int setting,int strength,int wind){
    // Publish a coherent snapshot in one native word. Mono only needs wind speed.
    config.store(unsigned(54+cue)|(unsigned(weather)<<8)|(unsigned(setting)<<11)|
                 (unsigned(strength)<<13)|(unsigned(std::abs(wind))<<20));
}
void speak(int id){set(voice,id<0?0:voiceAsset(id));}
int speechLevel(int id) {
    const unsigned sample=mouth.load(std::memory_order_relaxed);
    return (sample>>8)==unsigned(voiceAsset(id)) ? int(sample&15) : 0;
}
void sfx(Sfx sound){set(effect,sound);}
void mix(int16_t* dst,int n) {
    static Stream tracks[4],speech,channel[3];
    static unsigned lastSpeech=0,lastFx=0,seed=42;
    static int level[4]{},vol=0,air=0,rain=0,which=0;
    static int airVolume=0,rainVolume=0;
    static uint32_t age=0;
    unsigned cmd=config.load(),v=voice.load(),e=effect.load();
    int id=cmd&255,weather=(cmd>>8)&7,mode=(cmd>>11)&3;
    const int strength=(cmd>>13)&127,wind=(cmd>>20)&127;
    const int airTarget=wind*2+strength*(weather==4?4:weather==3?3:weather==1?2:weather==2?1:0);
    const int rainTarget=weather==1?strength*3:0;
    static unsigned envelope=0;
    if(lastSpeech!=v){speech.start(v&255);lastSpeech=v;envelope=0;}
    if(lastFx!=e){channel[which].start(e&255);which=(which+1)%3;lastFx=e;}
    for(int i=0;i<n;++i){
        // Independent tape heads resume each region and combat at their
        // previous position. Short encounters never reset the opening bar.
        int bed=0;
        for(int track=0;track<4;track++) {
            const int target=track+54==id?8192:0;
            int& k=level[track];
            k+=(k<target)-(k>target);
            if(!k)continue;
            Stream& st=tracks[track];
            if(st.head>=st.length)st.start(track+54);
            bed+=st.next()*k;
        }
        bed>>=13;
        bool talking=speech.head<speech.length;
        int gain=talking?98:355;
        if(gain<vol){if((age&3u)==0)--vol;}
        else if(gain>vol && age%24u==0)++vol;
        age++;
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        int noise=int(seed&65535)-32768;
        air+=(noise-air)>>6;
        rain+=(noise-rain)>>2;
        // Slew both noise bands independently over up to 0.4 s, so a
        // passing shower can leave the wind audible without a timbre jump.
        if(!(age&15u)){
            airVolume+=(airVolume<airTarget)-(airVolume>airTarget);
            rainVolume+=(rainVolume<rainTarget)-(rainVolume>rainTarget);
        }
        int phase=std::abs(int((age>>6)%1024u)-512);
        int layer=(air*airVolume+rain*rainVolume/2)>>12;
        int amb=(layer*(512+phase))>>10;
        int fx=channel[0].next()+channel[1].next()+channel[2].next();
        const int spoken=speech.next();
        // Absolute level detector with a 21 ms release, independent of
        // speaker volume. Music and impacts cannot animate a silent mouth.
        envelope+=unsigned(std::abs(spoken));
        envelope-=envelope>>9;
        int out=spoken+fx*(talking?2:3)/5;
        if(mode==0)out+=((bed*vol)>>10)+(talking?amb/3:amb);
        dst[i]=mode==2?0:int16_t(std::clamp(out,-32200,32200));
    }
    mouth.store(((v&255)<<8)|std::min(15u,envelope>>17),std::memory_order_relaxed);
}
}
