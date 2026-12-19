#include "sound.hpp"
#include <cstdint>
namespace bm {
struct Clip { unsigned size; int16_t samples[96000]; };
static Clip clips[SoundCount];
static unsigned pending;
struct Voice { const Clip* clip; unsigned pos; float gain,pan,filter,previous; unsigned wait; };
static Voice channels[24];
struct Cue {float leftRight,volume,filter; unsigned delay;};
static Cue cues[32];
static unsigned writer,reader;
void remoteShot(float distance,float pan,bool visible){
    unsigned next=(writer+1)%32;
    if(next==__atomic_load_n(&reader,__ATOMIC_ACQUIRE))return;
    cues[writer]={pan,(visible?.47f:.19f)/(1+.17f*distance),visible?.73f:.10f,unsigned(distance*140)};
    __atomic_store_n(&writer,next,__ATOMIC_RELEASE);
}
bool loadAudio(FILE* f){
    for(auto& c:clips){
        if(fread(&c.size,4,1,f)!=1||!c.size||c.size>96000||
           fread(c.samples,2,c.size,f)!=c.size)return false;
    }
    return true;
}
void trigger(Sound s){__atomic_fetch_or(&pending,1u<<s,__ATOMIC_RELEASE);}
void mix(float* out,unsigned count,bool planar){
    static unsigned cursor;
    unsigned mask=__atomic_exchange_n(&pending,0,__ATOMIC_ACQUIRE);
    constexpr float gain[]={.79f,.43f,.50f,.29f,.29f,.62f,.96f,.32f,.93f,.81f,.77f};
    for(unsigned i=0;i<SoundCount;i++)if(mask&(1u<<i))
        channels[cursor++%16]={clips+i,0,gain[i]/32768,0,1,0,0};
    unsigned tail=__atomic_load_n(&writer,__ATOMIC_ACQUIRE);
    while(reader!=tail){
        auto cue=cues[reader];
        channels[16+cursor++%8]={clips+(reader%3==0?Smg:Report),0,cue.volume/32768,cue.leftRight,cue.filter,0,cue.delay};
        __atomic_store_n(&reader,(reader+1)%32,__ATOMIC_RELEASE);
    }
    for(unsigned i=0;i<count;i++){
        float f=0,r=0;
        for(auto& v:channels)if(v.clip&&v.pos<v.clip->size){
            if(v.wait){--v.wait;continue;}
            v.previous+=v.filter*(v.gain*v.clip->samples[v.pos++]-v.previous);
            f+=v.previous*(1-v.pan);r+=v.previous*(1+v.pan);
        }
        auto limitPeak=[](float x){
            float a=x<0?-x:x;
            if(a<=.70f)return x;
            float y=1.f-.09f/(a-.4f);
            return x<0?-y:y;
        };
        r=limitPeak(r); f=limitPeak(f);
        if(planar){
            out[i]=f;out[i+count]=r;
            for(unsigned c=2;c<6;c++)out[i+c*count]=0;
        }else {out[2*i]=f;out[2*i+1]=r;}
    }
}
}
