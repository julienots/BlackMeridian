#include "field.hpp"
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using namespace bm;
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #test); std::exit(1); } } while (0)
constexpr float dt=1.f/60;
static void press(Game& g,unsigned key){
    Input input{};
    input.pad.buttons=key;
    g.tick(input,dt);
    g.tick({},dt);
}
static void rules(){
    Game inspect;
    press(inspect,RS);
    CHECK(inspect.review && inspect.screen==Screen::Playing);
    press(inspect,RS);
    CHECK(inspect.holster);
    Input run{};
    run.pad.ly=-32767;
    for(int i=0;i<6000;i++)inspect.tick(run,dt);
    CHECK(inspect.screen==Screen::Playing&&inspect.feet.z== -4.f);
    press(inspect,Start);
    press(inspect,B);
    CHECK(!inspect.review&&inspect.screen==Screen::Title);
    puts("Review: entry, holster, boundary, no time limit at 100s, return checked");
    Game g;
    press(g,X);
    CHECK(!g.match());
    press(g,X);
    press(g,RB);
    CHECK(g.match()&&g.difficulty==2);
    press(g,A);
    CHECK(g.screen==Screen::Playing);
    for(unsigned i=1;i<=3;i++){
        press(g,Y);
        for(int j=0;j<20;j++)g.tick({},dt);
        CHECK(g.gun==i%3&&g.ammo==weapons[g.gun].capacity);
    }
    press(g,Start);
    CHECK(g.screen==Screen::Pause);
    press(g,B);
    CHECK(g.screen==Screen::Title);
    press(g,A);
    g.bots[0].pos={0,0,8};
    CHECK(scene.wallCount<maxWalls);
    scene.walls[scene.wallCount++]={0,4,1,1,2};
    g.shoot();
    CHECK(g.hits==0);
    scene.wallCount--;
    g.kills=14;
    g.shoot();
    CHECK(g.hits==1&&g.kills==15&&g.heads==1&&g.bots[0].respawn);
    g.tick({},dt);
    CHECK(g.screen==Screen::Score);
    press(g,A);
    CHECK(g.screen==Screen::Playing&&g.kills==0&&g.hp==100);
    g.hp=0;g.revive=2;
    g.tick({},dt);
    CHECK(g.revive==1);
    g.tick({},dt);
    CHECK(g.hp==100&&!g.revive);
    puts("FFA: mode, difficulty, 3 weapons, pause, cover, headshot, victory, restart, respawn checked");
}
static unsigned longest,finished,frags,totalSteps,visits[4];
static unsigned simulate(unsigned seed,bool stats){
    Game g;
    g.difficulty=seed%4;
    g.seed=seed;
    press(g,A);
    Vec last[6]{};
    unsigned idle[6]{};
    unsigned h=hashSeed;
    Input input{};
    while(g.screen==Screen::Playing){
        input.pad.rt=(g.step/50)%2?255:0;
        input.pad.rx=12930;
        input.pad.ly=(g.step/90)%2?32767:-32767;
        input.pad.buttons=(g.step%260==0)?Y:0;
        g.tick(input,dt);
        CHECK(g.step<=5400&&g.ammo<=weapons[g.gun].capacity);
        for(unsigned j=0;j<6;j++){
            auto& b=g.bots[j];
            if(b.respawn){idle[j]=0;continue;}
            if((b.pos-last[j]).dot(b.pos-last[j])<.09f)++idle[j];
            else{last[j]=b.pos;idle[j]=0;}
            CHECK(idle[j]<=180);
            if(idle[j]>longest)longest=idle[j];
            if(stats&&g.step>600&&b.speed>0){
                if(b.pos.x< -22)visits[0]++;
                if(b.pos.x>22)visits[1]++;
                if(b.pos.z>42)visits[2]++;
                if(b.pos.z< -15)visits[3]++;
            }
            if(g.step%10==0)for(unsigned w=0;w<scene.wallCount;w++){
                auto& c=scene.walls[w];
                CHECK(fabsf(b.pos.x-c.x)>=c.w*.5f+.25f||fabsf(b.pos.z-c.z)>=c.d*.5f+.25f);
            }
            h=hashPixel(h,unsigned((b.pos.z+31)*50)+b.kills*67+b.hp);
        }
    }
    CHECK(g.screen==Screen::Score&&(g.step==g.duration()||g.maxKills()>=15));
    CHECK(g.maxKills()>0);
    if(stats){
        totalSteps+=g.step;
        if(g.maxKills()>=15)++finished;
        for(auto& b:g.bots)frags+=b.kills;
    }
    return hashPixel(h,g.kills*100+g.deaths);
}
static void expandedRules(){
    Game menu;
    press(menu,Right);
    CHECK(menu.teams()&&menu.botCount()==5);
    press(menu,Down);
    press(menu,Left);
    CHECK(menu.row==1&&menu.gun==2);
    press(menu,Down);press(menu,Right);
    CHECK(menu.difficulty==2);
    press(menu,Down);press(menu,Right);
    CHECK(menu.english);
    press(menu,A);
    CHECK(menu.screen==Screen::Playing&&menu.gun==2&&menu.ammo==12);
    press(menu,Left);
    CHECK(menu.gun==1&&menu.ammo==40);
    for(int i=0;i<20;i++)menu.tick({},dt);
    press(menu,Right);
    CHECK(menu.gun==2&&menu.ammo==12);
    press(menu,Start);press(menu,Down);press(menu,A);
    CHECK(menu.screen==Screen::Title&&menu.row==0);
    press(menu,Right);press(menu,Right);
    CHECK(!menu.match());
    press(menu,Down);press(menu,Down);
    CHECK(menu.row==3);
    press(menu,Up);press(menu,Up);press(menu,Right);
    CHECK(menu.explore());
    press(menu,Right);
    CHECK(menu.mode==Mode::Free);
    press(menu,Left);press(menu,A);
    for(int i=0;i<7500;i++)menu.tick({},dt);
    CHECK(menu.explore()&&menu.screen==Screen::Playing&&menu.deaths==0);
    Game team;
    team.mode=Mode::Teams;
    press(team,A);
    team.bots[0].pos={0,0,3};
    team.bots[2].pos={0,0,6};
    team.shoot();
    CHECK(team.bots[0].hp==100&&team.bots[2].hp<=0&&team.teamScore(true)==1);
    team.bots[1].kills=29;
    CHECK(team.finished()&&team.teamScore(false)==0);
    Game last;
    last.mode=Mode::Last;
    press(last,A);
    for(auto& bot:last.bots){bot.hp=0;bot.respawn=2;}
    last.tick({},dt);
    CHECK(last.screen==Screen::Score&&last.survivors()==1);
    press(last,B);
    CHECK(last.screen==Screen::Title);
    for(auto mode:{Mode::Teams,Mode::Last}){
        unsigned deaths=0,outer=0;
        for(int seed=1;seed<=20;seed++){
            Game g;
            g.mode=mode;g.seed=seed;g.difficulty=seed%4;
            press(g,A);
            bool dead[6]{};
            while(g.screen==Screen::Playing){
                g.tick({},dt);
                CHECK(g.step<=g.duration());
                for(int i=0;i<g.botCount();++i){
                    auto& b=g.bots[i];
                    if(g.teams()&&b.enemy>=0)CHECK(g.ally(i)!=g.ally(b.enemy));
                    if(g.last()&&dead[i])CHECK(b.hp<=0);
                    if(!dead[i]&&b.hp<=0){dead[i]=true;deaths++;}
                    if(fabsf(b.pos.x)>16||b.pos.z>36||b.pos.z< -8)outer++;
                }
            }
            CHECK(g.screen==Screen::Score&&(g.finished()||g.step==g.duration()));
            if(g.last())CHECK(g.deaths<=1);
        }
        CHECK(deaths>0&&outer>0);
        printf("Mode %u: 20 matches, %u first deaths, %u bot ticks outside old bounds\n",
               unsigned(mode),deaths,outer);
    }
    puts("D-pad menu, loadout, pause, teams, friendly fire, last survivor and new routes checked");
}
int main(){
    CHECK(!SDL_Init(SDL_INIT_VIDEO));
    auto win=SDL_CreateWindow("FFA",0,0,width,height,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    CHECK(win);
    auto context=SDL_GL_CreateContext(win);
    CHECK(context&&rendererOpen());
    rules();
    expandedRules();
    unsigned replayHash=0;
    for(unsigned i=0;i<100;i++){
        auto run=simulate(i,true);
        if(i<4)CHECK(run==simulate(i,false));
        replayHash=hashPixel(replayHash,run);
    }
    for(unsigned n:visits)CHECK(n>0);
    printf("XL bot ticks after 10 s: W=%u E=%u N=%u S=%u\n",visits[0],visits[1],visits[2],visits[3]);
    printf("FFA: 100 matches without drawing, 6 bots each, 4 duplicate seeds, hash=%08x\n",replayHash);
    printf("Bot kills=%u, limit reached=%u, timer=%u, ticks=%u, longest <0.3m=%u ticks (limit 180)\n",frags,finished,100-finished,totalSteps,longest);
    rendererClose();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
