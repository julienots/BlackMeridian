#pragma once
#include <cstdio>
namespace bm {
// One entry per event. The asset file stores several alternate takes for each,
// in this order. Keep scripts/art/compile.py in step.
enum Sound {
    Shot0,Shot1,Shot2,Shot3,Shot4,Shot5,
    Tail0,Tail1,Tail2,Far,Whiz,
    Heel0,Heel1,Heel2,Heel3,Heel4,Toe0,Toe1,Toe2,Toe3,Toe4,
    Land0,Land1,Land2,Land3,Land4,Slide0,Slide1,Slide2,Slide3,Slide4,
    Gear,Cloth,MagOut,MagIn,Bolt,PumpRack,Shell,Dry,Lid,Belt,Swap,Select,
    Brass,BrassSoft,Hull,HitStone,HitMetal,HitDirt,HitWood,Ricochet,
    Body,Helmet,Hurt,Fall,Air0,Air1,Air2,Rumble,Creak,Gust,
    Dash,Slam,Warp,Thermal,Shield,Thrust,Ready,
    Shot6,Shot7,Shot8,Shot9,Shot10,Shot11,Boom,Ring,Pin,Music0,Music1,Rain,Breath,Flame,Fireball,Zap,Ice,Cast,Whistle,Radio,Surf,Gull,SoundCount
};
struct Tone {
    float gain=1;
    float pan=0;       // -1 left, 1 right
    float rate=1;      // speed and pitch
    float filter=1;    // one-pole coefficient, 1 is open
    float delay=0;     // seconds
};
bool loadAudio(FILE*);
// Simulation thread only. Picks a take that was not heard recently and adds a
// slight change of pitch and level.
void play(Sound s,Tone tone={});
// Background bed and occasional far events. -1 fades to silence.
void ambience(int place);
// Music loop: 0 lobby theme, 1 match bed, -1 silence. Crossfades over two seconds.
void music(int track);
void mix(float* out,unsigned frames,bool planar);
unsigned takes(Sound s);
// Last take chosen for an event, for tests.
unsigned lastTake(Sound s);
}
