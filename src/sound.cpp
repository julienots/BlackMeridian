#include "sound.hpp"
#include <cstdint>
#include <cstdlib>
namespace bm {
namespace {
constexpr unsigned maxTakes=10,voiceCount=48,queueSize=128;
struct Clip { const int16_t* samples; unsigned size; float step; };
struct Bank { unsigned count; Clip takes[maxTakes]; };
Bank banks[SoundCount];
int16_t* pool;

// Mix levels. One place to balance the whole game.
constexpr float level[SoundCount]={
    .72f,.62f,.82f,.86f,.74f,.68f,
    .30f,.36f,.34f,.80f,.55f,
    .50f,.50f,.54f,.48f,.52f,.43f,.45f,.52f,.43f,.48f,
    .48f,.48f,.52f,.46f,.48f,.42f,.42f,.42f,.42f,.42f,
    .58f,.55f,.60f,.62f,.64f,.64f,.58f,.46f,.62f,.62f,.60f,.50f,
    .38f,.46f,.46f,.44f,.44f,.50f,.44f,.36f,
    .54f,.62f,.80f,.60f,.15f,.14f,.24f,.17f,.085f,.15f,
    .62f,.92f,.70f,.48f,.52f,.50f,.34f,
    .86f,.78f,.80f,.66f,.84f,.90f,.96f,.42f,.55f,.30f,.17f,.26f,.5f,
    .72f,.86f,.92f,.7f,.66f,
    .78f,.5f,
    .62f,.3f};

struct Voice {
    const Clip* clip;
    unsigned pos,wait,sound;
    float part,step,gain,pan,filter,low1,low2,fade,fadeStep;
    bool loop;
};
Voice voices[voiceCount];
struct Cue { uint8_t sound,take; float gain,pan,rate,filter; unsigned delay; };
Cue cues[queueSize];
unsigned writer,reader;
int wanted=-1;

// Independent of Game::random so that sound can never alter a replay.
unsigned dice=0x51f15eed;
float chance(){
    dice=1664525u*dice+1013904223u;
    return float((dice>>8)&0xffff)*(1.f/65536);
}
uint8_t history[SoundCount][3];
float between(float a,float b){return a+(b-a)*chance();}
bool shotLike(unsigned s){return s<=Shot5||(s>=Shot6&&s<=Shot11);}
}

unsigned takes(Sound s){return banks[s].count;}
unsigned lastTake(Sound s){return history[s][0];}

bool loadAudio(FILE* f){
    unsigned header[2];
    if(fread(header,sizeof header,1,f)!=1||header[0]!=SoundCount||!header[1]||header[1]>16000000)return false;
    pool=static_cast<int16_t*>(malloc(header[1]*sizeof(int16_t)));
    if(!pool)return false;
    unsigned used=0;
    for(auto& bank:banks){
        if(fread(&bank.count,4,1,f)!=1||!bank.count||bank.count>maxTakes)return false;
        for(unsigned i=0;i<bank.count;i++){
            unsigned spec[2];
            // Two spare samples guard the interpolation at the end of a take.
            if(fread(spec,sizeof spec,1,f)!=1||spec[0]<64||spec[0]>1600000||used+spec[0]+2>header[1]||
               (spec[1]!=48000&&spec[1]!=24000)||fread(pool+used,2,spec[0],f)!=spec[0])return false;
            bank.takes[i]={pool+used,spec[0],spec[1]==24000?.5f:1.f};
            pool[used+spec[0]]=pool[used];
            pool[used+spec[0]+1]=pool[used+1];
            used+=spec[0]+2;
        }
    }
    return used==header[1];
}

void play(Sound s,Tone t){
    if(s==Music0||s==Music1||s==Rain||s==Surf)return; // music and weather beds only as loops
    const unsigned count=banks[s].count;
    unsigned next=(writer+1)%queueSize;
    if(!count||next==__atomic_load_n(&reader,__ATOMIC_ACQUIRE))return;
    const unsigned avoid=count>3?3:count-1;
    auto recent=[&](unsigned i){
        for(unsigned k=0;k<avoid;k++)if(history[s][k]==i)return true;
        return false;
    };
    unsigned take=unsigned(chance()*count)%count;
    while(recent(take))take=(take+1)%count;
    history[s][2]=history[s][1];history[s][1]=history[s][0];history[s][0]=uint8_t(take);
    // Cartridges are consistent, soles and cloth are not.
    float pitch=shotLike(s)?.022f:s>=Heel0&&s<=Cloth?.075f:.04f;
    float loud=shotLike(s)?.06f:s>=Heel0&&s<=Cloth?.20f:.11f;
    Cue& cue=cues[writer];
    cue.sound=uint8_t(s);cue.take=uint8_t(take);
    cue.gain=t.gain*level[s]*between(1-loud,1+loud);
    cue.pan=t.pan<-1?-1:t.pan>1?1:t.pan;
    cue.rate=t.rate*between(1-pitch,1+pitch);
    cue.filter=t.filter<.01f?.01f:t.filter>1?1:t.filter;
    cue.delay=t.delay>0?unsigned(t.delay*48000):0;
    __atomic_store_n(&writer,next,__ATOMIC_RELEASE);
}
void ambience(int place){__atomic_store_n(&wanted,place,__ATOMIC_RELEASE);}
int musicWanted=-1;
void music(int track){__atomic_store_n(&musicWanted,track,__ATOMIC_RELEASE);}

namespace {
Voice& allocate(){
    // Prefer a silent slot, then the faintest voice nearest its end.
    unsigned best=0;
    float worth=1e9f;
    for(unsigned i=0;i<voiceCount;i++){
        Voice& v=voices[i];
        if(!v.clip)return v;
        if(v.loop)continue;
        float left=v.wait?1.f:1.f-float(v.pos)/float(v.clip->size);
        float value=v.gain*v.fade*left;
        if(value<worth){worth=value;best=i;}
    }
    return voices[best];
}
void start(unsigned sound,unsigned take,float gain,float pan,float rate,float filter,unsigned delay,bool loop=false){
    // A new echo replaces the one before instead of piling up in automatic fire.
    if(sound>=Tail0&&sound<=Tail2)for(auto& v:voices)
        if(v.clip&&v.sound>=Tail0&&v.sound<=Tail2&&v.fadeStep==0)v.fadeStep=-1.f/9600;
    Voice& v=allocate();
    const Clip* clip=banks[sound].takes+take;
    v={clip,0,delay,sound,0,clip->step*rate,gain*(1.f/32768),pan,filter,0,0,loop?0.f:1.f,loop?1.f/72000:0.f,loop};
}
int place=-1;
unsigned distant=96000;
int playing=-1;
void background(unsigned frames){
    int track=__atomic_load_n(&musicWanted,__ATOMIC_ACQUIRE);
    if(track!=playing){
        // Two-second crossfade between themes; the new loop starts from its top.
        for(auto& v:voices)if(v.clip&&v.loop&&(v.sound==Music0||v.sound==Music1))v.fadeStep=-1.f/96000;
        playing=track;
        if(track>=0&&track<2){
            unsigned sound=Music0+unsigned(track);
            start(sound,0,level[sound],0,1,1,0,true);
        }
    }
    int target=__atomic_load_n(&wanted,__ATOMIC_ACQUIRE);
    if(target!=place){
        for(auto& v:voices)if(v.clip&&v.loop&&v.sound!=Music0&&v.sound!=Music1)v.fadeStep=-1.f/48000;
        place=target;
        if(place>=0){
            // One bed read twice, at two speeds and offsets. The pair repeats
            // only after several minutes and gives width to the mono take.
            for(int side=0;side<2;side++){
                unsigned sound=place==4?Surf:place==3?Rain:Air0+place;
                start(sound,0,level[sound],side?.8f:-.8f,side?1.f:.8713f,1,0,true);
                for(auto& v:voices)if(v.clip&&v.loop&&v.sound==sound&&v.pan==(side?.8f:-.8f)&&!v.pos&&side)
                    v.pos=v.clip->size*2/5;
            }
        }
        distant=144000;
    }
    if(place<0)return;
    if(distant>frames){distant-=frames;return;}
    static unsigned toss=77;
    auto random=[&]{toss=1664525u*toss+1013904223u;return float((toss>>8)&0xffff)*(1.f/65536);};
    unsigned sound=place==4?Gull:place==0?Creak:place==1||place==3?Rumble:Gust;
    unsigned take=unsigned(random()*banks[sound].count)%banks[sound].count;
    start(sound,take,level[sound]*(.45f+.55f*random()),random()*1.6f-.8f,.8f+.4f*random(),.25f+.4f*random(),0);
    distant=unsigned(48000*(place==1?4+random()*9:place==0?9+random()*16:6+random()*11));
}
}

void mix(float* out,unsigned count,bool planar){
    background(count);
    static float duck=1,ceiling=0;
    unsigned tail=__atomic_load_n(&writer,__ATOMIC_ACQUIRE);
    while(reader!=tail){
        const Cue& c=cues[reader];
        start(c.sound,c.take,c.gain,c.pan,c.rate,c.filter,c.delay);
        __atomic_store_n(&reader,(reader+1)%queueSize,__ATOMIC_RELEASE);
    }
    static float left[512],right[512];
    for(unsigned base=0;base<count;){
        unsigned frames=count-base>512?512:count-base;
        for(unsigned i=0;i<frames;i++)left[i]=right[i]=0;
        // The ear closes for a moment after a nearby muzzle blast.
        bool blast=false;
        for(auto& v:voices)blast|=v.clip&&shotLike(v.sound)&&!v.wait&&v.pos<4800&&v.gain>.3f/32768;
        float target=blast?.45f:1.f;
        duck+=(target-duck)*(blast?.35f:.018f*float(frames)/256);
        for(auto& v:voices){
            if(!v.clip)continue;
            unsigned i=0;
            if(v.wait>=frames){v.wait-=frames;continue;}
            i=v.wait;v.wait=0;
            const int16_t* data=v.clip->samples;
            const unsigned size=v.clip->size;
            const bool soft=v.sound>Whiz&&v.sound<HitStone;
            const bool bed=(v.sound>=Air0&&v.sound<=Gust)||v.sound==Music0||v.sound==Music1||v.sound==Rain||v.sound==Surf;
            const float gain=v.gain*(bed||soft?duck:1.f);
            // Constant-power panning, normalised to 1 in the middle.
            const float l=v.pan>0?1-v.pan*(.55f+.45f*v.pan):1+.12f*-v.pan;
            const float r=v.pan<0?1+v.pan*(.55f-.45f*v.pan):1+.12f*v.pan;
            const float f=v.filter;
            const bool open=f>=.999f;
            for(;i<frames;i++){
                float a=data[v.pos],x=a+(data[v.pos+1]-a)*v.part;
                v.part+=v.step;
                while(v.part>=1){v.part-=1;++v.pos;}
                if(v.pos>=size){
                    if(v.loop)v.pos-=size;
                    else{v.clip=nullptr;break;}
                }
                x*=gain;
                if(!open){
                    v.low1+=f*(x-v.low1);
                    v.low2+=f*(v.low1-v.low2);
                    x=v.low2;
                }
                if(v.fadeStep!=0){
                    v.fade+=v.fadeStep;
                    if(v.fade>=1){v.fade=1;v.fadeStep=0;}
                    if(v.fade<=0){v.clip=nullptr;break;}
                }
                x*=v.fade;
                left[i]+=x*l;right[i]+=x*r;
            }
        }
        for(unsigned i=0;i<frames;i++){
            // Bus limiter: fast attack, 120 ms release, then a soft knee.
            float a=left[i]<0?-left[i]:left[i],b=right[i]<0?-right[i]:right[i];
            float peak=a>b?a:b;
            ceiling=peak>ceiling?ceiling+(peak-ceiling)*.35f:ceiling*.99983f;
            float g=ceiling>.80f?.80f/ceiling:1.f;
            auto knee=[](float x){
                float m=x<0?-x:x;
                if(m<=.70f)return x;
                float y=1.f-.09f/(m-.4f);
                return x<0?-y:y;
            };
            float x=knee(left[i]*g),y=knee(right[i]*g);
            unsigned k=base+i;
            if(planar){
                out[k]=x;out[k+count]=y;
                for(unsigned c=2;c<6;c++)out[k+c*count]=0;
            }else{out[2*k]=x;out[2*k+1]=y;}
        }
        base+=frames;
    }
}
}
