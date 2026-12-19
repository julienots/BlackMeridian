#pragma once
#include <cstdio>
namespace bm {
enum Sound {Report,Magazine,Impact,LeftStep,RightStep,Smg,Precision,Selector,Pump,Belt,Burst,SoundCount};
bool loadAudio(FILE*);
void trigger(Sound s);
void remoteShot(float distance,float pan,bool visible);
void mix(float* out,unsigned frames,bool planar);
}
