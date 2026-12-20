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
    CHECK(g.ammo==31&&!g.reload); // full magazine plus the chambered round
    in.pad.buttons=0;
    g.tick(in,tick);in.pad.buttons=X;g.tick(in,tick);
    CHECK(!g.reload);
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
static void handling(){
    Game g;
    begin(g);
    // Empty magazine: longer reload and no extra round.
    g.ammo=1;
    Input fire{};fire.pad.rt=255;
    g.tick(fire,tick);
    for(int i=0;i<8;i++)g.tick({},tick);
    CHECK(!g.ammo&&g.reload&&g.reloadTotal==weapons[0].reload+weapons[0].empty);
    for(unsigned i=0;i<g.reloadTotal;i++)g.tick({},tick);
    CHECK(g.ammo==30&&!g.reload);
    // Sustained fire climbs, part of it comes back once released.
    float start=g.eye.pitch;
    for(int i=0;i<60;i++)g.tick(fire,tick);
    float high=g.eye.pitch-start;
    for(int i=0;i<60;i++)g.tick({},tick);
    float rest=g.eye.pitch-start;
    printf("Recoil: 10 rounds climb %.2f deg, %.2f deg left after one second\n",high*57.3f,rest*57.3f);
    CHECK(high>.03f&&high<.12f&&rest<high&&rest>.012f);
    // Moving, jumping and long bursts cost accuracy, crouching helps.
    Game a;
    begin(a);
    float calm=a.spread();
    a.velocity={4,0,0};
    float walking=a.spread();
    a.crouch=1;
    CHECK(walking>calm*2&&a.spread()<walking);
    a.crouch=0;a.velocity={};a.grounded=false;
    CHECK(a.spread()>walking);
    a.grounded=true;a.ads=1;
    CHECK(a.spread()==0);
    // Sprint lowers the weapon, the trigger brings it back.
    Game r;
    begin(r);
    Input run{};run.pad.ly=32767;run.pad.buttons=LS;
    for(int i=0;i<20;i++)r.tick(run,tick);
    CHECK(r.sprint==1);
    run.pad.rt=255;
    r.tick(run,tick);
    CHECK(!r.shots);
    for(int i=0;i<8;i++)r.tick(run,tick);
    CHECK(r.shots>0);
    for(unsigned i=0;i<weaponCount;i++)CHECK(weapons[i].climb>0&&weapons[i].handling>.05f);
    Game ground;
    ground.mode=Mode::Explore;
    CHECK(ground.surface({0,0,0})==Surface::Concrete&&ground.surface({20,0,10})==Surface::Gravel);
    ground.map=1;
    CHECK(ground.surface({.5f,0,0})==Surface::Wood&&ground.surface({4,0,8})==Surface::Mud);
    ground.map=2;
    CHECK(ground.surface({0,0,0})==Surface::Snow);
    puts("Handling: chambered round, climb, dispersion, sprint-out and ground surfaces checked");
}
static void sound(){
    static float samples[6*256];
    ambience(-1);
    for(int j=0;j<1200;j++)mix(samples,256,true);
    unsigned total=0;
    for(int s=0;s<SoundCount;s++){
        total+=takes(Sound(s));
        play(Sound(s));
        float peak=0;
        for(int i=0;i<700;i++){
            mix(samples,256,true);
            for(unsigned k=0;k<256;k++){
                CHECK(samples[k]==samples[k+256]&&samples[k+512]==0);
                peak=fmaxf(peak,fabsf(samples[k]));
            }
        }
        if(s!=Music0&&s!=Music1&&s!=Rain&&s!=Surf&&!(peak>.005f&&peak<=1))printf("event %d peak %.4f\n",s,peak);
        if(s!=Air0&&s!=Air1&&s!=Air2&&s!=Rain&&s!=Surf&&s!=Music0&&s!=Music1)CHECK(peak>.005f&&peak<=1);
        for(int i=0;i<2000&&(s>=Air0&&s<=Air2);i++)mix(samples,256,true);
    }
    // Music: the lobby theme fades in and loops, silence fades it out.
    music(0);
    float loud=0;
    for(int i=0;i<900;i++){mix(samples,256,true);if(i>500)for(unsigned k=0;k<256;k++)loud=fmaxf(loud,fabsf(samples[k]));}
    CHECK(loud>.02f&&loud<=1);
    music(-1);
    for(int i=0;i<900;i++)mix(samples,256,true);
    float quiet=0;
    for(int i=0;i<50;i++){mix(samples,256,true);for(unsigned k=0;k<256;k++)quiet=fmaxf(quiet,fabsf(samples[k]));}
    printf("Music: theme peak %.3f, after fade %.4f\n",loud,quiet);
    CHECK(quiet<loud*.05f);
    // No take may return within three plays when the event has enough of them.
    for(int s=0;s<SoundCount;s++)if(s!=Music0&&s!=Music1&&s!=Rain&&s!=Surf&&takes(Sound(s))>3){
        unsigned a=99,b=99,c=99;
        for(int i=0;i<200;i++){
            play(Sound(s),{.01f});
            unsigned now=lastTake(Sound(s));
            CHECK(now!=a&&now!=b&&now!=c);
            c=b;b=a;a=now;
            mix(samples,256,false);
        }
    }
    for(int i=0;i<3000;i++)mix(samples,256,false);
    play(Shot0);
    float peak=0;
    for(int i=0;i<10;i++){
        mix(samples,256,false);
        for(unsigned k=0;k<512;k+=2){
            CHECK(samples[k]==samples[k+1]);
            peak=fmaxf(peak,fabsf(samples[k]));
        }
    }
    CHECK(peak>.3f);
    // Worst case: every event at once, twice. The limiter keeps the bus in range.
    for(int round=0;round<2;round++)for(int s=0;s<SoundCount;s++)play(Sound(s),{1.4f,s%2?.8f:-.8f});
    for(int i=0;i<800;i++){
        mix(samples,512,false);
        for(unsigned k=0;k<1024;k++)CHECK(fabsf(samples[k])<=1);
    }
    // The bed of each map starts, loops past its own length and stops.
    for(int place=0;place<3;place++){
        ambience(place);
        double energy=0;
        for(int i=0;i<4500;i++){
            mix(samples,256,false);
            for(unsigned k=0;k<512;k++){CHECK(fabsf(samples[k])<.8f);energy+=samples[k]*samples[k];}
        }
        CHECK(energy>1);
    }
    ambience(-1);
    for(int i=0;i<2000;i++)mix(samples,256,false);
    for(unsigned k=0;k<512;k++)CHECK(samples[k]==0);
    printf("PCM: %d events, %u takes, no repeat within 3 plays, limiter, ambience, planar and stereo checked\n",int(SoundCount),total);
}
int main(){
    CHECK(!SDL_Init(SDL_INIT_VIDEO));
    auto* window=SDL_CreateWindow("QA",0,0,width,height,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    CHECK(window);
    auto ctx=SDL_GL_CreateContext(window);
    CHECK(ctx&&rendererOpen());
    controls();
    handling();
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
