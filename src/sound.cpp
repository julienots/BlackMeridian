#include "sound.hpp"
#include <cstdint>
namespace bm {
struct Clip { unsigned size; int16_t samples[96000]; };
static Clip clips[SoundCount];
static unsigned pending;
struct Voice { const Clip* clip; unsigned pos; float gain; };
static Voice channels[16];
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
    constexpr float gain[]={.73f,.48f,.78f,.24f,.24f};
    for(unsigned i=0;i<SoundCount;i++)if(mask&(1u<<i))
        channels[cursor++%16]={clips+i,0,gain[i]/32768};
    for(unsigned i=0;i<count;i++){
        float f=0;
        for(auto& v:channels)if(v.clip&&v.pos<v.clip->size)
            f+=v.gain*v.clip->samples[v.pos++];
        f=f>1?1:f<-1?-1:f;
        if(planar){
            out[i]=out[i+count]=f;
            for(unsigned c=2;c<6;c++)out[i+c*count]=0;
        }else out[2*i]=out[2*i+1]=f;
    }
}
}
