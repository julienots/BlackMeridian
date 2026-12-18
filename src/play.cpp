#include "field.hpp"
#include <cstdio>
namespace bm {
static float axis(int v){
    float a=limit((fabsf(float(v))-5400)/27367,0,1);
    return (v<0?-1:1)*a*(.4f+.6f*a);
}
void Game::tick(Input in,float dt){
    ++frames;
    elapsed+=dt;
    if(elapsed>=.5f){fps=unsigned(frames/elapsed+.5f);elapsed=0;frames=0;}
    dt=limit(dt,0,.05f);
    const auto& p=in.pad;
    quit=p.buttons&Back;
    eye.yaw+=axis(p.rx)*dt*3+in.dx;
    eye.pitch=limit(eye.pitch+axis(p.ry)*dt*2+in.dy,-1.3f,1.3f);
    Vec path{axis(p.lx),0,axis(p.ly)};
    float s=sinf(eye.yaw),c=cosf(eye.yaw);
    eye.pos=eye.pos+Vec{path.x*c+path.z*s,0,path.z*c-path.x*s}*(dt*4);
}
void Game::draw(Text text) const {
    scene.show(0,eye.view(1.05f,true),{1,1,1},0);
    scene.show(1,eye.view(1.05f));
    char line[80];
    if(fps)snprintf(line,sizeof line,"QUAI 07   /   %u FPS",fps);
    else snprintf(line,sizeof line,"QUAI 07");
    text(72,44,2,0xff121924,line);
    text(70,42,2,0xfffcf8ed,line);
}
}
