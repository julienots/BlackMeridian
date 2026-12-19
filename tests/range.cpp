#include "field.hpp"
#include "sound.hpp"
#include <SDL.h>
#include <cstdlib>
#include <cstdio>
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #test); std::exit(1); } } while (0)
using namespace bm;
constexpr float tick=1.f/60;
static void begin(Game& g){
    g.mode=Mode::Range;
    Input in{};
    in.pad.buttons=A;
    g.tick(in,tick);
    CHECK(g.screen==Screen::Playing);
    g.tick({},tick);
}
static void explore(){
    auto walk=[](int x,int z){
        Game scout;
        Input input{};
        input.pad.buttons=Left;
        scout.tick(input,tick);
        input.pad.buttons=A;
        scout.tick(input,tick);
        CHECK(scout.explore()&&scout.screen==Screen::Playing);
        input={};
        input.pad.lx=x<0?-32767:32767;
        for(int i=0;i<abs(x);i++)scout.tick(input,tick);
        input={};
        input.pad.ly=z<0?-32767:32767;
        for(int i=0;i<abs(z);i++)scout.tick(input,tick);
        for(int i=0;i<10;i++)scout.tick({},tick);
        printf("XL walk %d,%d ticks -> %.2f,%.2f m\n",x,z,scout.feet.x,scout.feet.z);
        scout.step=scout.duration();
        scout.tick({},tick);
        CHECK(scout.screen==Screen::Playing);
        return scout.feet;
    };
    CHECK(walk(-405,0).x< -26);
    CHECK(walk(360,180).z>11);
    CHECK(walk(0,-315).z< -20);
    CHECK(walk(226,780).z>51);
}
static void controls(){
    Game g;
    begin(g);
    Input in{};
    in.pad.rt=255;
    g.tick(in,tick);
    CHECK(g.ammo==29 && g.score==200 && g.shots==1 && g.hits==1 && g.heads==1);
    in={};in.pad.buttons=Start;
    g.tick(in,tick);
    auto step=g.step;
    for(int i=0;i<80;i++)g.tick(in,tick);
    CHECK(g.screen==Screen::Pause && g.step==step);
    g.tick({},tick);g.tick(in,tick);
    CHECK(g.screen==Screen::Playing);
    in.pad.buttons=X;
    g.tick(in,tick);
    CHECK(g.reload);
    for(int i=0;i<96;i++)g.tick({},tick);
    CHECK(g.ammo==30&&!g.reload);
    in.pad.buttons=A;
    g.tick(in,tick);
    CHECK(g.feet.y>0);
    for(int i=0;i<60;i++)g.tick({},tick);
    CHECK(g.feet.y==0);
    in.pad.buttons=B;
    for(int i=0;i<15;i++)g.tick(in,tick);
    CHECK(g.eye.pos.y<1.12f);
    in={};in.pad.lt=255;
    for(int i=0;i<15;i++)g.tick(in,tick);
    CHECK(g.ads==1);
    g.feet={-3,0,2};
    in={};in.pad.ly=32767;
    for(int i=0;i<240;i++)g.tick(in,tick);
    CHECK(g.feet.z>5.31f&&g.feet.z<5.34f);
    Game blocked;
    begin(blocked);
    CHECK(scene.maps[0].wallCount>15&&scene.maps[0].wallCount<maxWalls);
    scene.maps[0].walls[scene.maps[0].wallCount++]={0,5,1,1,2};
    blocked.shoot();
    CHECK(blocked.shots==1&&blocked.hits==0);
    scene.maps[0].wallCount--;
    puts("Range: head, fire, pause, reload, jump, crouch, ADS, obstacle and blocked ray checked");
}
static unsigned replay(unsigned seed){
    Game game;
    begin(game);
    unsigned hash=hashSeed;
    Input in{};
    while(game.screen==Screen::Playing){
        seed=1664525u*seed+1013904223u;
        if(game.step%50==1){
            in.pad.lx=int(seed&65535)-32768;
            in.pad.ly=int(seed>>16)-32768;
            in.pad.rx=int((seed>>9)&32767)-16384;
            in.pad.buttons=(seed&1)?LS:0;
        }
        in.pad.rt=255;
        in.pad.lt=seed%10>5?255:0;
        game.tick(in,tick);
        CHECK(game.step<=3600&&game.ammo<=30&&game.hits<=game.shots);
        CHECK(fabsf(game.feet.x)<=63.41f && game.feet.z>=-73.41f && game.feet.z<=101.41f);
        hash=hashPixel(hash,unsigned(100*(game.feet.x+64))+game.shots*41+game.score*127+game.ammo);
    }
    CHECK(game.screen==Screen::Score&&game.step==3600&&game.shots>300);
    begin(game);
    CHECK(!game.shots&&!game.score&&game.ammo==30);
    return hash;
}
static void sound(){
    float samples[6*256]{};
    for(int j=0;j<400;j++)mix(samples,256,true);
    for(int s=0;s<SoundCount;s++){
        trigger(Sound(s));
        float peak=0;
        for(int i=0;i<400;i++){
            mix(samples,256,true);
            for(unsigned k=0;k<256;k++){
                CHECK(samples[k]==samples[k+256]&&samples[k+512]==0);
                peak=fmaxf(peak,fabsf(samples[k]));
            }
        }
        CHECK(peak>.01f&&peak<=1);
    }
    trigger(Report);
    float peak=0;
    for(int i=0;i<10;i++){
        mix(samples,256,false);
        for(unsigned k=0;k<512;k+=2){
            CHECK(samples[k]==samples[k+1]);
            peak=fmaxf(peak,fabsf(samples[k]));
        }
    }
    CHECK(peak>.1f);
    puts("PCM: 11 clips, 48000 Hz, 6-channel planar and interleaved stereo checked");
}
int main(){
    CHECK(!SDL_Init(SDL_INIT_VIDEO));
    auto* window=SDL_CreateWindow("QA",0,0,width,height,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    CHECK(window);
    auto ctx=SDL_GL_CreateContext(window);
    CHECK(ctx&&rendererOpen());
    controls();
    explore();
    sound();
    unsigned hash=0;
    for(int i=0;i<60;i++){
        auto a=replay(i);
        CHECK(a==replay(i));
        hash=hashPixel(hash,a);
    }
    printf("120 range runs, 60 replay pairs, 7200 seconds simulated, hash %08x\n",hash);
    rendererClose();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
