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
static void arsenal(){
    Game burst;
    burst.mode=Mode::Range;
    burst.gun=5;
    press(burst,A);
    Input trigger{};trigger.pad.rt=255;
    burst.tick(trigger,dt);
    CHECK(burst.burstLeft==2&&burst.ammo==26);
    for(int i=0;i<24;i++)burst.tick({},dt);
    CHECK(!burst.burstLeft&&burst.ammo==24&&burst.shots==3);
    burst.tick(trigger,dt);
    press(burst,Left);
    CHECK(!burst.burstLeft&&burst.gun==4&&burst.ammo==75);
    for(int i=0;i<20;i++)burst.tick({},dt);
    press(burst,Right);
    CHECK(burst.ammo==23);
    Game pump;
    pump.gun=3;
    press(pump,A);
    pump.bots[0].pos={0,0,3};
    pump.eye.pitch=-.15f;
    pump.shoot();
    CHECK(pump.hits>=5&&pump.kills==1&&pump.ammo==7&&!pump.casing);
    for(int i=0;i<15;i++)pump.tick({},dt);
    CHECK(pump.casing&&pump.shots==1);
    Game tube;
    tube.mode=Mode::Range;tube.gun=3;
    press(tube,A);
    tube.ammo=3;
    press(tube,X);
    for(unsigned i=0;i<weapons[3].reload;i++)tube.tick({},dt);
    CHECK(tube.ammo==4&&tube.reload>0);
    tube.tick(trigger,dt);
    CHECK(!tube.reload&&tube.shots==1&&tube.ammo==3);
    puts("Pump: single-shell reload interrupted by trigger");
    puts("Arsenal: 3-round burst, interruption, belt capacity, magazine memory, buckshot and ejection checked");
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
    for(unsigned i=1;i<=weaponCount;i++){
        press(g,Y);
        for(int j=0;j<20;j++)g.tick({},dt);
        CHECK(g.gun==i%weaponCount&&g.ammo==weapons[g.gun].capacity);
    }
    press(g,Start);
    CHECK(g.screen==Screen::Pause);
    press(g,B);
    CHECK(g.screen==Screen::Title);
    press(g,A);
    g.bots[0].pos={0,0,8};
    CHECK(scene.maps[0].wallCount<maxWalls);
    scene.maps[0].walls[scene.maps[0].wallCount++]={0,4,1,1,2};
    g.shoot();
    CHECK(g.hits==0);
    scene.maps[0].wallCount--;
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
    puts("FFA: mode, difficulty, 6 weapons, pause, cover, headshot, victory, restart, respawn checked");
}
static unsigned longest,finished,frags,totalSteps,visits[4];
static unsigned simulate(unsigned seed,bool stats){
    Game g;
    g.difficulty=seed%4;
    g.seed=seed;
    press(g,A);
    Vec last[botLimit]{};
    unsigned idle[botLimit]{};
    unsigned h=hashSeed;
    Input input{};
    while(g.screen==Screen::Playing){
        input.pad.rt=(g.step/50)%2?255:0;
        input.pad.rx=12930;
        input.pad.ly=(g.step/90)%2?32767:-32767;
        input.pad.buttons=(g.step%260==0)?Y:0;
        g.tick(input,dt);
        CHECK(g.step<=5400&&g.ammo<=weapons[g.gun].capacity);
        for(unsigned j=0;j<unsigned(g.botCount());j++){
            auto& b=g.bots[j];
            if(b.respawn){idle[j]=0;continue;}
            if((b.pos-last[j]).dot(b.pos-last[j])<.09f)++idle[j];
            else{last[j]=b.pos;idle[j]=0;}
            CHECK(idle[j]<=180);
            if(idle[j]>longest)longest=idle[j];
            if(stats&&g.step>600&&b.speed>0){
                if(b.pos.x< -32)visits[0]++;
                if(b.pos.x>32)visits[1]++;
                if(b.pos.z>58)visits[2]++;
                if(b.pos.z< -30)visits[3]++;
            }
            if(g.step%10==0)for(unsigned w=0;w<scene.maps[0].wallCount;w++){
                auto& c=scene.maps[0].walls[w];
                CHECK(fabsf(b.pos.x-c.x)>=c.w*.5f+.25f||fabsf(b.pos.z-c.z)>=c.d*.5f+.25f);
            }
            h=hashPixel(h,unsigned((b.pos.z+75)*50)+b.kills*67+b.hp);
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
    CHECK(menu.teams()&&menu.botCount()==squad);
    press(menu,Down);
    press(menu,Right);press(menu,Right);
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
    CHECK(menu.triad());press(menu,Right);CHECK(menu.royale());press(menu,Right);
    CHECK(menu.mode==Mode::Powers&&menu.teams()&&menu.powers());press(menu,Right);
    CHECK(menu.elements()&&menu.teams()&&menu.powers());press(menu,Right);CHECK(menu.control());press(menu,Right);
    CHECK(menu.battle()&&menu.teams()&&menu.botCount()==legion&&menu.side(8)==0&&menu.side(9)==1);press(menu,Right);
    CHECK(menu.grand()&&menu.royale()&&menu.botCount()==botLimit&&menu.mapIndex()==4);press(menu,Right);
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
    team.bots[5].pos={0,0,6};
    team.shoot();
    CHECK(team.bots[0].hp==100&&team.bots[5].hp<=0&&team.teamScore(true)==1);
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
            bool dead[botLimit]{};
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
static void frontRules(){
    Game menu;
    press(menu,Up);press(menu,Right);
    CHECK(menu.row==4&&menu.trenches());
    press(menu,Down);press(menu,Left);press(menu,A);
    CHECK(menu.explore()&&menu.trenches());
    Input in{};
    in.pad.ly=32767;
    for(int i=0;i<195;i++)menu.tick(in,dt);
    CHECK(menu.feet.z>12);
    in={};in.pad.lx=32767;
    for(int i=0;i<90;i++)menu.tick(in,dt);
    CHECK(menu.feet.x<1.8f);
    press(menu,Start);press(menu,B);press(menu,Left);press(menu,A);
    CHECK(!menu.trenches()&&menu.mode==Mode::Range);
    press(menu,Start);press(menu,B);press(menu,Right);press(menu,Right);
    CHECK(menu.trenches()&&menu.mode==Mode::Free);
    for(bool front:{false,true}){
        Game duo;
        duo.map=front;duo.mode=Mode::Triad;
        press(duo,A);
        CHECK(duo.botCount()==5&&duo.ally(0)&&duo.side(1)==duo.side(2)
            &&duo.side(3)==duo.side(4)&&duo.side(1)!=duo.side(3));
        duo.bots[0].pos={0,0,1};
        duo.bots[3].pos={0,0,3};
        duo.shoot();
        CHECK(duo.bots[0].hp==100&&duo.sideScore(0)==1);
        duo.bots[1].kills=9;duo.bots[2].kills=11;
        CHECK(duo.sideScore(1)==20&&duo.sideScore(2)==0&&duo.finished());
        Game ring;
        ring.map=front;ring.mode=Mode::Royale;
        press(ring,A);
        CHECK(ring.radius()==116&&!ring.exposed(ring.feet));
        ring.collect(ring.supplies[0],ring.hp,true);
        CHECK(ring.collected==1&&ring.hp==140&&ring.protectionNotice>0);
        ring.hp=100;
        ring.collect(ring.supplies[0],ring.hp,true);
        CHECK(ring.hp==100);
        ring.collect(ring.supplies[1],ring.bots[1].hp,false);
        CHECK(ring.bots[1].hp==140&&ring.collected==3);
        ring.step=5399;
        ring.bots[4].pos=ring.feet;
        ring.bots[4].hp=24;
        ring.bots[0].pos=ring.center;
        ring.tick({},dt);
        CHECK(ring.radius()==1.5f&&ring.hp==75&&ring.bots[4].hp<1&&ring.bots[0].hp==100);
        press(ring,Start);
        unsigned frozen=ring.step;
        for(int i=0;i<90;i++)ring.tick({},dt);
        CHECK(ring.step==frozen&&ring.hp==75);
        press(ring,Start);
        for(int i=0;i<180;i++)ring.tick({},dt);
        CHECK(ring.screen==Screen::Score&&ring.deaths<=1);
        press(ring,A);
        CHECK(ring.radius()==116&&ring.hp==100&&ring.trenches()==front);
        for(auto mode:{Mode::Triad,Mode::Royale}){
            unsigned longestRun=0,seed=0;
            for(unsigned k=1;k<=25;k++){
                Game g;
                g.map=front;g.mode=mode;g.seed=k;
                press(g,A);
                bool down[botLimit]{};
                Vec last[botLimit]{};
                unsigned idle[botLimit]{};
                while(g.screen==Screen::Playing){
                    g.tick({},dt);
                    for(int i=0;i<g.botCount();++i){
                        auto& b=g.bots[i];
                        if(g.royale()&&down[i])CHECK(b.hp<=0);
                        if(b.hp<=0){idle[i]=0;down[i]=true;continue;}
                        if(b.enemy>=0)CHECK(g.side(i)!=g.side(b.enemy));
                        if((b.pos-last[i]).length()>.3f){last[i]=b.pos;idle[i]=0;}
                        CHECK(++idle[i]<=180);
                        if(g.step%30==0)for(unsigned j=0;j<g.arena().wallCount;++j){
                            const auto& c=g.arena().walls[j];
                            CHECK(fabsf(b.pos.x-c.x)>=c.w*.5f+.25f||fabsf(b.pos.z-c.z)>=c.d*.5f+.25f);
                        }
                    }
                }
                CHECK(g.step==g.duration()||g.finished());
                if(g.step>longestRun){longestRun=g.step;seed=k;}
            }
            printf("Arena %d mode %u: 25 matches, longest %u ticks (seed %u)\n",front,unsigned(mode),longestRun,seed);
        }
    }
    puts("Trench access and cover, friendly fire, storm, pause and restart checked");
    // Vieux Port: matches run to the end, bots keep moving and stay out of walls.
    for(auto mode:{Mode::Teams,Mode::Royale,Mode::Control,Mode::Battle}){
        unsigned longestRun=0,kills=0;
        for(unsigned k=1;k<=6;k++){
            Game g;
            g.map=3;g.mode=mode;g.seed=k;
            press(g,A);
            CHECK(g.town()&&g.extent()==3&&g.arena().size==96);
            Vec last[botLimit]{};
            unsigned idle[botLimit]{};
            while(g.screen==Screen::Playing){
                g.tick({},dt);
                for(int i=0;i<g.botCount();++i){
                    auto& b=g.bots[i];
                    if(b.hp<=0||b.respawn){idle[i]=0;continue;}
                    if((b.pos-last[i]).length()>.3f){last[i]=b.pos;idle[i]=0;}
                    CHECK(++idle[i]<=240);
                    if(g.step%60==0)for(unsigned j=0;j<g.arena().wallCount;++j){
                        const auto& c=g.arena().walls[j];
                        CHECK(fabsf(b.pos.x-c.x)>=c.w*.5f+.25f||fabsf(b.pos.z-c.z)>=c.d*.5f+.25f);
                    }
                }
            }
            CHECK(g.step==g.duration()||g.finished());
            if(g.step>longestRun)longestRun=g.step;
            if(g.battle()){kills+=g.teamScore(true)+g.teamScore(false);CHECK(g.teamScore(true)+g.teamScore(false)>=20);}
        }
        printf("Vieux Port mode %u: 6 matches, longest %u ticks, %u battle kills\n",unsigned(mode),longestRun,kills);
    }
}
static void polarRules(){
    for(int dir=0;dir<4;dir++){
        Game walk;
        press(walk,Up);press(walk,Left);press(walk,Down);press(walk,Left);press(walk,A);
        CHECK(walk.polar()&&walk.explore()&&walk.arena().total>9000);
        Input movement{};
        if(dir<2)movement.pad.lx=dir==0?32767:-32767;
        else movement.pad.ly=dir==2?32767:-32767;
        for(int i=0;i<1300;i++)walk.tick(movement,dt);
        printf("Polar walk %d: x=%.1f z=%.1f\n",dir,walk.feet.x,walk.feet.z);
        CHECK(dir==0?walk.feet.x>47:dir==1?walk.feet.x< -47:dir==2?walk.feet.z>79:walk.feet.z< -51);
    }
    Game br;
    br.map=2;br.mode=Mode::Royale;
    press(br,A);
    CHECK(br.radius()==87&&br.feet.z< -37&&!br.exposed(br.feet));
    for(auto& bot:br.bots)CHECK(!br.exposed(bot.pos));
    for(int k=0;k<3;k++){
        Game g;
        g.map=k;g.mode=Mode::Control;
        press(g,A);
        CHECK(g.control()&&g.teams()&&g.botCount()==squad);
        for(auto& b:g.bots)b.respawn=2;
        g.feet=g.arena().node(g.posts[1].cell);
        for(int t=1;t<=240;t++){g.step=t;g.capturePosts();}
        CHECK(g.posts[1].owner==1&&g.teamScore(true)==1);
        g.bots[5].respawn=0;g.bots[5].pos=g.feet;
        g.step=360;g.capturePosts();
        CHECK(g.posts[1].contested&&g.teamScore(true)==1);
        g.revive=1;
        for(int t=361;t<=720;t++){g.step=t;g.capturePosts();}
        CHECK(g.posts[1].owner==-1&&g.teamScore(false)==1);
        g.points[1]=60;
        CHECK(g.finished());
        unsigned score=0,steps=0;
        for(unsigned seed=1;seed<=12;seed++){
            Game game;
            game.mode=Mode::Control;game.map=k;game.seed=seed;
            press(game,A);
            Vec pos[botLimit]{};unsigned idle[botLimit]{};
            while(game.screen==Screen::Playing){
                game.tick({},dt);
                for(int i=0;i<game.botCount();i++){
                    auto& b=game.bots[i];
                    if(b.respawn){idle[i]=0;continue;}
                    if((pos[i]-b.pos).length()>.3f){pos[i]=b.pos;idle[i]=0;}
                    CHECK(++idle[i]<=180);
                    if(b.enemy>=0)CHECK(game.side(i)!=game.side(b.enemy));
                }
            }
            CHECK(game.finished()||game.step==game.duration());
            CHECK(game.points[0]+game.points[1]>0);
            score+=game.points[0]+game.points[1];steps+=game.step;
            press(game,A);
            CHECK(!game.points[0]&&!game.points[1]&&game.mapIndex()==unsigned(k));
        }
        printf("Control arena %d: 12 matches, %u points, %u ticks\n",k,score,steps);
    }
}
// Salon, loadout, stances, climbing, roofs and the five powers.
static void lobbyAndPowers(){
    Game lobby;
    lobby.screen=Screen::Lobby;
    press(lobby,A);
    CHECK(lobby.screen==Screen::Title);
    press(lobby,B);
    CHECK(lobby.screen==Screen::Lobby);
    // Great battle: 10 vs 10, old harbour, twenty minutes.
    press(lobby,Down);press(lobby,Down);press(lobby,Down);press(lobby,A);
    CHECK(lobby.screen==Screen::Title&&lobby.battle()&&lobby.mapIndex()==3&&lobby.minutes==20);
    press(lobby,B);
    press(lobby,Down);press(lobby,A);
    CHECK(lobby.screen==Screen::Title&&lobby.grand()&&lobby.minutes==15);
    press(lobby,B);
    press(lobby,Down);press(lobby,A);
    CHECK(lobby.lobbyPanel);
    for(int i=0;i<12;i++){
        press(lobby,i%3?Right:Left);
        if(i==5)press(lobby,Down);
        CHECK(lobby.loadout[0]!=lobby.loadout[1]&&lobby.loadout[0]<powerCount&&lobby.loadout[1]<powerCount);
    }
    unsigned chosen[2]={lobby.loadout[0],lobby.loadout[1]};
    press(lobby,B);press(lobby,Up);press(lobby,Up);press(lobby,Up);press(lobby,Up);press(lobby,A);
    CHECK(lobby.screen==Screen::Title&&lobby.mode==Mode::Powers);
    lobby.xp=1234;
    press(lobby,A);
    CHECK(lobby.screen==Screen::Playing&&lobby.powers()&&lobby.teams()&&lobby.xp==1234&&
          lobby.loadout[0]==chosen[0]&&lobby.loadout[1]==chosen[1]);
    // Crouch stays after a tap, prone after a hold, a tap from prone comes back to crouch.
    Game walk;
    walk.mode=Mode::Explore;
    press(walk,A);
    press(walk,B);
    for(int i=0;i<20;i++)walk.tick({},dt);
    CHECK(walk.stance==1&&walk.eye.pos.y<1.15f);
    press(walk,B);
    for(int i=0;i<20;i++)walk.tick({},dt);
    CHECK(walk.stance==0&&walk.eye.pos.y>1.6f);
    Input hold{};hold.pad.buttons=B;
    for(int i=0;i<30;i++)walk.tick(hold,dt);
    for(int i=0;i<30;i++)walk.tick({},dt);
    CHECK(walk.stance==2&&walk.eye.pos.y<.5f);
    press(walk,B);
    CHECK(walk.stance==1);
    // Vault the lone jersey barrier south of the quay, then climb a container block.
    walk.feet={3,0,-26.2f};walk.eye.yaw=0;walk.velocity={};
    Input go{};go.pad.ly=32767;go.pad.buttons=A;
    walk.tick(go,dt);go.pad.buttons=0;
    CHECK(walk.vault);
    for(int i=0;i<40;i++)walk.tick(go,dt);
    CHECK(walk.feet.z>-24.6f&&walk.grounded&&walk.feet.y==0);
    walk.feet={-9,0,38.4f};walk.velocity={};
    go.pad.buttons=A;walk.tick(go,dt);go.pad.buttons=0;
    CHECK(walk.vault==53);
    for(int i=0;i<60;i++)walk.tick({},dt);
    CHECK(walk.grounded&&fabsf(walk.feet.y-2.58f)<.01f);
    // Under the hall roof a double jump stops at the beams.
    go.pad.ly=0;go.pad.buttons=A;walk.tick(go,dt);
    for(int i=0;i<15;i++)walk.tick({},dt);
    walk.tick(go,dt);
    float top=0;
    for(int i=0;i<60;i++){walk.tick({},dt);top=fmaxf(top,walk.feet.y);}
    CHECK(walk.boosted||walk.grounded);
    CHECK(top<=5.4f-1.8f+.001f&&top>3.4f);
    // Rush: about seven metres in a fifth of a second, then the recharge.
    Game power;
    power.mode=Mode::Powers;power.loadout[0]=unsigned(Power::Rush);power.loadout[1]=unsigned(Power::Wave);
    press(power,A);
    power.feet={-40,0,70};power.eye.yaw=0;power.velocity={};
    for(auto& b:power.bots)b.pos={60,0,-60};
    float start=power.feet.z;
    press(power,LB);
    for(int i=0;i<12;i++)power.tick({},dt);
    CHECK(power.feet.z-start>6&&power.recharge[0]>200);
    press(power,LB);
    CHECK(!power.rush);
    // Onde de choc at two metres eliminates a wounded enemy and spares an ally.
    power.bots[0].pos=power.feet+Vec{1.5f,0,0};
    power.bots[7].pos=power.feet+Vec{0,0,2};power.bots[7].hp=40;
    unsigned before=power.kills;
    press(power,RB);
    CHECK(power.kills==before+1&&power.bots[7].respawn&&power.bots[0].hp==100&&power.waveAge<5);
    // Shield cuts incoming damage, Temps mort slows the bots.
    Game guard;
    guard.mode=Mode::Powers;guard.loadout[0]=unsigned(Power::Guard);guard.loadout[1]=unsigned(Power::Stasis);
    press(guard,A);
    press(guard,LB);
    CHECK(guard.on(Power::Guard));
    guard.difficulty=3;
    for(int i=5;i<botLimit;i++){
        auto& b=guard.bots[i];
        b.pos=guard.feet+Vec{float(i-8)*.6f,0,5};
        b.yaw=3.14159265f;b.enemy=playerId;b.focus=60;b.cooldown=0;
        b.cell=b.next=guard.arena().nearest(b.pos);
    }
    unsigned steps=0;
    for(int i=0;i<240&&guard.hp>=100;i++){guard.tick({},dt);++steps;}
    CHECK(guard.hp<100&&(100-guard.hp)%7==0);
    int shielded=guard.hp;
    Rival copy=guard.bots[6];
    Game slow=guard;
    press(slow,RB);
    CHECK(slow.on(Power::Stasis));
    for(int i=0;i<60;i++){slow.tick({},dt);guard.tick({},dt);}
    float fast=(guard.bots[6].pos-copy.pos).length(),crawl=(slow.bots[6].pos-copy.pos).length();
    printf("Powers: rush %.1f m, shield hp %d after %u ticks, bot moved %.2f m normal vs %.2f m in stasis\n",
           power.feet.z-start,shielded,steps,fast,crawl);
    CHECK(crawl<fast*.6f+.05f);
    puts("Salon, loadout, stances, vault, climb, roof, rush, shockwave, shield and stasis checked");
    // Twelve weapons load; the launcher's rocket flies, hits and blasts a group.
    for(unsigned i=0;i<weaponCount;i++)CHECK(weapons[i].capacity>0&&looks[i].body<96&&looks[i].part<96);
    Game rocket;
    press(rocket,A);
    rocket.gun=11;rocket.ammo=1;
    rocket.feet={-40,0,70};rocket.eye.pos=rocket.feet+Vec{0,1.7f,0};rocket.eye.yaw=0;rocket.eye.pitch=0;
    for(int i=0;i<botLimit;i++){rocket.bots[i].pos={60,0,-60};}
    rocket.bots[2].pos={-40,0,80};rocket.bots[3].pos={-38.5f,0,80.5f};
    rocket.shoot();
    CHECK(!rocket.ammo&&rocket.missiles[0].live);
    for(int i=0;i<30&&rocket.missiles[0].live;i++)rocket.flyMissiles();
    CHECK(!rocket.missiles[0].live&&rocket.blasts[0].age<5&&rocket.kills==2&&rocket.hp==100);
    puts("Arsenal 0.4.1: twelve weapons, rocket flight, blast radius and kill credit checked");
    // Frag: cooked, thrown, bounces and blasts two enemies; a flash blinds one.
    Game frag;
    press(frag,A);
    frag.feet={-40,0,70};frag.eye.pos=frag.feet+Vec{0,1.7f,0};frag.eye.yaw=0;frag.eye.pitch=-.1f;frag.velocity={};
    for(int i=0;i<botLimit;i++)frag.bots[i].pos={60,0,-60};
    frag.bots[4].pos={-40,0,79};frag.bots[5].pos={-39,0,79.5f};
    Input up{};up.pad.buttons=Up;
    for(int i=0;i<60;i++)frag.tick(up,dt);
    CHECK(frag.cook>50);
    frag.tick({},dt);
    CHECK(!frag.cook&&frag.grenades[0]==1&&frag.missiles[0].live);
    unsigned before2=frag.kills;
    for(int i=0;i<200&&frag.missiles[0].live;i++){frag.bots[4].pos={-40,0,79};frag.bots[5].pos={-39,0,79.5f};frag.tick({},dt);}
    printf("Frag: landed at %.1f %.2f %.1f, kills %u hp %d %d resp %u\n",frag.blasts[0].at.x,frag.blasts[0].at.y,frag.blasts[0].at.z,frag.kills-before2,frag.bots[4].hp,frag.bots[5].hp,frag.bots[4].respawn*1000+frag.bots[5].respawn);
    CHECK(frag.blasts[0].age<5&&frag.kills>=before2+1);
    frag.bots[6].pos={-40,0,77};frag.bots[6].hp=100;frag.bots[6].respawn=0;
    Input down{};down.pad.buttons=Down;
    frag.tick(down,dt);frag.tick({},dt);
    CHECK(frag.grenades[1]==1);
    for(int i=0;i<120&&!frag.bots[6].blind;i++){frag.bots[6].pos={-40,0,77};frag.tick({},dt);}
    CHECK(frag.bots[6].blind>60&&frag.bots[6].enemy<0);
    // Held too long, the frag goes off in the hand.
    Game late;
    press(late,A);
    late.feet={-40,0,70};
    for(int i=0;i<215;i++){
        for(auto& b:late.bots)b.pos={60,0,-60};
        if(late.cook<200)late.hp=100;
        late.tick(up,dt);
    }
    CHECK(late.deaths==1&&late.grenades[0]==1);
    puts("Grenades: cooking, throw, bounce, blast, flash blindness and cooking off checked");
    // Limited reserves, caches, drops, bandages and kits.
    Game kit;
    press(kit,A);
    CHECK(kit.limited()&&kit.reserve[0]==90&&kit.pickups[10].cache&&kit.pickups[10].life);
    kit.ammo=0;kit.reserve[0]=12;
    Input x{};x.pad.buttons=X;
    kit.tick(x,dt);
    for(int i=0;i<140;i++)kit.tick({},dt);
    CHECK(kit.ammo==12&&kit.reserve[0]==0);
    kit.ammo=0;
    for(int i=0;i<140;i++)kit.tick({},dt);
    CHECK(kit.ammo==0&&!kit.reload);
    for(auto& b:kit.bots)b.pos={60,0,-60};
    Pickup& can=kit.pickups[10];
    can.kind=unsigned(Supply::Ammo);
    kit.feet=can.pos;kit.velocity={};
    kit.tick({},dt);
    CHECK(kit.reserve[0]==60&&!can.life&&can.wait>1000&&kit.notice);
    Pickup& band=kit.pickups[11];
    band.kind=unsigned(Supply::Bandage);
    kit.hp=50;kit.feet=band.pos;kit.velocity={};
    kit.tick({},dt);
    CHECK(kit.hp>=75&&kit.hp<=76&&!band.life);
    for(int i=0;i<1500;i++){kit.pickups[10].pos={-50,0,-60};kit.feet={50,0,80};kit.tick({},dt);if(kit.screen!=Screen::Playing)break;}
    CHECK(kit.pickups[10].life||kit.screen!=Screen::Playing);
    // A kill leaves a pickup behind about four times in five.
    unsigned dropped=0;
    for(unsigned roll=0;roll<100;roll++){
        Game d;
        d.drop({1,0,1},roll);
        for(auto& p:d.pickups)dropped+=p.life>0;
    }
    CHECK(dropped==92);
    puts("Supplies: limited reserve, empty reload, ammunition can, bandage, cache return and drops checked");
    // Harbour office: roofs come from the data, its door lets you in, a window lets you out,
    // and the walk graph reaches both rooms.
    const Arena& quay=scene.maps[0];
    CHECK(quay.size==64&&quay.roofCount==2&&scene.maps[1].roofCount==3&&scene.maps[2].size==48);
    CHECK(fabsf(quay.roof({-45,0,-37})-3.06f)<.01f&&quay.roof({0,0,46})==5.4f&&quay.roof({-30,0,-37})>1000);
    Game office;
    office.mode=Mode::Explore;
    press(office,A);
    office.feet={-45,0,-42.5f};office.eye.yaw=0;office.velocity={};
    Input in{};in.pad.ly=32767;
    for(int i=0;i<90;i++)office.tick(in,dt);
    CHECK(office.feet.z>-38&&fabsf(office.feet.x+45)<.3f&&office.ceilingAt(office.feet)<3.1f);
    office.feet={-45,0,-33.1f};office.velocity={};
    in.pad.buttons=A;office.tick(in,dt);in.pad.buttons=0;
    CHECK(office.vault);
    for(int i=0;i<40;i++)office.tick(in,dt);
    CHECK(office.feet.z>-31.6f&&office.grounded);
    unsigned west=quay.nearest({-51,0,-37}),east=quay.nearest({-44,0,-35}),yardCell=quay.nearest({-30,0,-36});
    CHECK(fabsf(quay.node(west).x+51)<1&&fabsf(quay.node(east).x+44)<1);
    static int hops[maxCells];
    for(unsigned i=0;i<quay.total;i++)hops[i]=-1;
    static unsigned queue[maxCells];
    unsigned head=0,tail=0;
    hops[yardCell]=0;queue[tail++]=yardCell;
    while(head<tail){
        unsigned c=queue[head++];
        for(auto n:quay.cells[c].links)if(n!=c&&hops[n]<0){hops[n]=hops[c]+1;queue[tail++]=n;}
    }
    CHECK(hops[west]>0&&hops[east]>0);
    unsigned cellsWalked=unsigned(hops[west]);
    printf("Office: walked in, vaulted out of a window, bots reach the far room in %u cells\n",cellsWalked);
    // Realism: a round through the office partition, holes that stay, fall damage, breath.
    Game wall;
    press(wall,A);
    for(auto& b:wall.bots)b.pos={60,0,-60};
    wall.gun=7;wall.ammo=10;   // Vigie 7, 62 per round
    wall.feet={-50.5f,0,-35};wall.eye.pos=wall.feet+Vec{0,1.7f,0};wall.eye.yaw=1.5707963f;wall.eye.pitch=-.12f;
    wall.bots[6].pos={-46.5f,0,-35};wall.bots[6].hp=100;wall.bots[6].respawn=0;
    unsigned holesBefore=wall.holeNext;
    wall.shoot();
    printf("Through the partition: bot hp %d, holes %u\n",wall.bots[6].hp,wall.holeNext-holesBefore);
    CHECK(wall.bots[6].hp<100&&wall.bots[6].hp>40&&wall.holeNext!=holesBefore);
    wall.ammo=10;wall.bots[6].pos={-55.5f,0,-38};wall.eye.yaw=-1.5707963f;wall.feet={-51.5f,0,-38};wall.eye.pos=wall.feet+Vec{0,1.7f,0};
    wall.bots[6].hp=100;
    wall.shoot();
    CHECK(wall.bots[6].hp==100);
    Game fall;
    press(fall,A);
    for(auto& b:fall.bots)b.pos={60,0,-60};
    fall.feet={-40,7,70};fall.grounded=false;fall.velocity={};
    for(int i=0;i<90;i++)fall.tick({},dt);
    CHECK(fall.hp<100&&fall.hp>60&&fall.grounded);
    Game scope;
    scope.mode=Mode::Explore;press(scope,A);
    scope.gun=6;scope.ads=1;
    for(int i=0;i<40;i++)scope.tick({},dt);
    float loose=0,held=0;
    Input steady{};steady.pad.lt=255;
    for(int i=0;i<60;i++){scope.tick(steady,dt);Vec d=scope.sway();loose=fmaxf(loose,fabsf(d.x)+fabsf(d.y));}
    steady.pad.buttons=LS;
    for(int i=0;i<60;i++){scope.tick(steady,dt);Vec d=scope.sway();held=fmaxf(held,fabsf(d.x)+fabsf(d.y));}
    printf("Scope sway %.4f loose, %.4f holding breath\n",loose,held);
    CHECK(loose>.002f&&held<loose*.3f);
    puts("Realism: wall penetration, bullet holes, concrete stops rounds, fall damage, breath control checked");
    // Sprint runs out after six seconds and comes back; bots change magazines; rounds glow.
    Game run;
    run.mode=Mode::Explore;press(run,A);
    Input sprint{};sprint.pad.ly=32767;sprint.pad.buttons=LS;
    for(int i=0;i<370;i++)run.tick(sprint,dt);
    CHECK(run.spent&&run.sprint<.5f);
    for(int i=0;i<120;i++)run.tick({},dt);
    CHECK(!run.spent&&run.stamina>=150);
    Game reload;
    press(reload,A);
    unsigned emptied=0,refilled=0,glows=0;
    for(int i=0;i<3600&&reload.screen==Screen::Playing;i++){
        reload.tick({},dt);
        for(int k=0;k<reload.botCount();k++){
            const auto& b=reload.bots[k];
            if(!b.mag&&b.cooldown>100)++emptied;
            if(b.mag==40||b.mag==75)++refilled;
        }
        for(const auto& t:reload.tracers)glows+=t.age==1;
    }
    printf("Bots: %u ticks spent reloading, %u tracers\n",emptied,glows);
    CHECK(emptied>0&&glows>20&&refilled>0);
    Game wet;
    wet.map=3;wet.mode=Mode::Explore;press(wet,A);
    CHECK(wet.raining()&&!run.raining());
    puts("Stamina, bot reloads, tracers and rain checked");
    // Éléments: no gun, energy, flame, fireball, chained lightning and ice.
    Game magic;
    magic.mode=Mode::Elements;
    press(magic,A);
    CHECK(magic.elements()&&magic.teams()&&magic.powers()&&magic.energy==100);
    auto clearOut=[&]{for(auto& b:magic.bots){b.pos={60,0,-60};b.hp=100;b.respawn=0;b.burn=b.chill=0;}};
    clearOut();
    magic.feet={-40,0,70};magic.velocity={};magic.eye.yaw=0;magic.eye.pitch=0;
    unsigned ammoBefore=magic.ammo;
    Input fire{};fire.pad.rt=255;
    magic.bots[7].pos={-40,0,75};
    for(int i=0;i<40;i++){magic.bots[7].pos={-40,0,75};magic.tick(fire,dt);}
    CHECK(magic.ammo==ammoBefore&&magic.energy<90&&(magic.bots[7].burn>0||magic.bots[7].respawn));
    printf("Flame: target hp %d burn %u energy %.0f\n",magic.bots[7].hp,magic.bots[7].burn,magic.energy);
    magic.tick({},dt);
    press(magic,Y);
    CHECK(magic.element==1);
    clearOut();magic.energy=100;magic.delay=0;
    magic.bots[6].pos={-40,0,80};magic.bots[8].pos={-39,0,80.5f};
    unsigned k0=magic.kills;
    magic.tick(fire,dt);magic.tick({},dt);
    CHECK(magic.energy<70);
    for(int i=0;i<60;i++){magic.bots[6].pos={-40,0,80};magic.bots[8].pos={-39,0,80.5f};magic.tick({},dt);}
    CHECK(magic.kills>=k0+1);
    press(magic,Y);
    CHECK(magic.element==2);
    clearOut();magic.energy=100;magic.delay=0;
    magic.bots[5].pos={-40,0,79};magic.bots[9].pos={-37,0,79.5f};magic.bots[10].pos={-35,0,80.5f};
    magic.eye.yaw=0;magic.eye.pitch=-.02f;
    magic.tick(fire,dt);
    printf("Lightning: hp %d %d %d\n",magic.bots[5].hp,magic.bots[9].hp,magic.bots[10].hp);
    CHECK(magic.bots[5].hp==45&&magic.bots[9].hp==68&&magic.arcs[0].age<3);
    magic.tick({},dt);
    press(magic,Y);
    CHECK(magic.element==3);
    clearOut();magic.energy=100;magic.delay=0;
    magic.bots[5].pos={-40,0,78};
    magic.tick(fire,dt);
    for(int i=0;i<30;i++){magic.bots[5].pos={-40,0,78};magic.tick({},dt);}
    CHECK(magic.bots[5].chill>100&&magic.bots[5].hp==60);
    puts("Elements: no gun, energy, flame and burning, fireball blast, chained lightning, ice chill checked");
}
static void clockRules(){
    Game menu;
    menu.openLobby();
    press(menu,A);
    CHECK(menu.minutes==10&&menu.duration()==36000);
    press(menu,Up);press(menu,Up);
    CHECK(menu.row==5);
    for(int i=0;i<10;i++)press(menu,Left);
    CHECK(!menu.timed()&&menu.duration()==5400);
    press(menu,Left);CHECK(menu.minutes==60);
    press(menu,Right);CHECK(!menu.minutes);
    press(menu,Right);press(menu,Y);
    CHECK(menu.minutes==1&&menu.english);
    press(menu,Down);press(menu,Down);press(menu,Left);
    CHECK(menu.explore()&&!menu.timed());
    press(menu,Up);press(menu,Up);CHECK(menu.row==3);
    press(menu,Down);press(menu,Down);press(menu,Left);
    CHECK(menu.mode==Mode::Range&&menu.duration()==3600);
    press(menu,Up);CHECK(menu.row==3);
    press(menu,Down);press(menu,Right);press(menu,Right);
    CHECK(menu.mode==Mode::Free&&menu.minutes==1);
    for(Mode mode:{Mode::Free,Mode::Teams,Mode::Triad,Mode::Control,Mode::Powers,Mode::Elements}){
        Game g;
        g.mode=mode;g.minutes=30;press(g,A);
        CHECK(g.duration()==108000);
        g.kills=100;g.points[0]=1000;
        CHECK(!g.finished());
        press(g,Start);unsigned paused=g.step;
        for(int i=0;i<60;i++)g.tick({},dt);
        CHECK(g.step==paused&&g.screen==Screen::Pause);
        press(g,Start);
        g.step=g.duration()-2;
        g.tick({},dt);CHECK(g.screen==Screen::Playing);
        g.tick({},dt);CHECK(g.screen==Screen::Score);
        press(g,A);CHECK(g.step==1&&g.minutes==30&&!g.kills);
        press(g,Start);press(g,B);press(g,B);
        CHECK(g.screen==Screen::Lobby&&g.minutes==30);
    }
    for(Mode mode:{Mode::Last,Mode::Royale}){
        Game g;g.mode=mode;g.minutes=10;press(g,A);
        CHECK(!g.finished());
        if(g.royale()){
            float full=g.radius();
            g.step=(600+g.duration()-900)/2;
            CHECK(fabsf(g.radius()-(full+1.5f)*.5f)<.001f);
            g.step=g.duration()-900;CHECK(fabsf(g.radius()-1.5f)<.001f);
        }
        g.hp=0;CHECK(g.finished());
    }
    Game g;
    g.openLobby();press(g,A);g.mode=Mode::Control;press(g,A);
    while(g.screen==Screen::Playing&&g.step<=36000)g.tick({},dt);
    CHECK(g.screen==Screen::Score&&g.step==36000&&(g.points[0]>60||g.points[1]>60));
    printf("Clock: Domination 10 min, %u ticks, %u-%u. Express, 1/30 min, pause, replay and survival checked\n",
           g.step,g.points[0],g.points[1]);
}
// Grande bataille: 10 vs 10, kill streaks, radar, mortar, dust, streak lost on death.
// Grand Royale: 32 players on the island, the plane, the fall, loot, storm phases, a full match.
// The four heavy elements and the team sizes.
static void heavyElements(){
    auto fresh=[](unsigned element){
        Game g;g.mode=Mode::Elements;press(g,A);
        g.feet={-40,0,69};g.eye.yaw=0;g.eye.pitch=-.06f;
        for(int i=0;i<g.botCount();i++){g.bots[i].pos={60,0,-60};g.bots[i].hp=100;}
        g.tick({},dt);g.feet={-40,0,69};g.eye.yaw=0;g.eye.pitch=-.06f;g.tick({},dt);
        g.element=element;g.energy=100;g.delay=0;
        return g;
    };
    Input fire{};fire.pad.rt=255;
    // Meteor: called on the ground ahead, lands 72 ticks later, kills in 10 m.
    {
        Game g=fresh(4);
        g.tick(fire,dt);
        CHECK(g.meteors[0].live&&g.energy<31);
        Vec near=g.meteors[0].at+Vec{0,0,-2.5f};near.y=0;
        for(int i=0;i<80;i++){g.bots[6].pos=near;g.hp=100;g.tick({},dt);}
        CHECK(!g.meteors[0].live&&g.bots[6].hp<=0&&g.kills>=1);
    }
    // Black hole: drags a bot in, then bursts.
    {
        Game g=fresh(5);
        g.tick(fire,dt);
        CHECK(g.singular.live);
        for(int i=0;i<80&&!g.singular.open;i++)g.tick({},dt);
        CHECK(g.singular.open);
        Vec core=g.singular.pos;
        g.bots[6].pos=core+Vec{9,0,0};g.bots[6].pos.y=0;
        float before=(g.bots[6].pos-core).length();
        for(int i=0;i<60;i++){g.hp=100;g.tick({},dt);}
        CHECK((g.bots[6].pos-core).length()<before-2);
        for(int i=0;i<200&&g.singular.live;i++){g.hp=100;g.tick({},dt);}
        CHECK(!g.singular.live&&g.bots[6].hp<100);
    }
    // Blast: a cone of force; the bot in front is thrown back and hurt, the one behind is not.
    {
        Game g=fresh(6);
        g.bots[6].pos=g.feet+Vec{0,0,3};g.bots[8].pos=g.feet+Vec{0,0,-3};
        Vec was=g.bots[6].pos;
        g.tick(fire,dt);
        CHECK(g.bots[6].hp<70&&g.bots[6].pos.z>was.z+1&&g.bots[8].hp==100);
    }
    // Quake: the ring runs out and hurts on both sides.
    {
        Game g=fresh(7);
        g.bots[6].pos=g.feet+Vec{0,0,5};g.bots[8].pos=g.feet+Vec{-5,0,0};
        g.tick(fire,dt);
        for(int i=0;i<35;i++){g.hp=100;g.tick({},dt);}
        CHECK(g.bots[6].hp<100&&g.bots[8].hp<100);
    }
    // Team sizes: 9 vs 9 and 16 vs 16 in Elements, the score cap grows with them.
    {
        Game g;g.mode=Mode::Elements;g.crew=9;press(g,A);
        CHECK(g.botCount()==17&&g.side(7)==0&&g.side(8)==1&&g.side(16)==1);
        Game h;h.mode=Mode::Teams;h.crew=16;press(h,A);
        CHECK(h.botCount()==31&&h.side(14)==0&&h.side(15)==1);
        for(int i=0;i<3600&&h.screen==Screen::Playing;i++){h.hp=100;h.tick({},dt);}
        unsigned stuck=0;
        for(int i=0;i<h.botCount();i++)stuck+=!h.roomAt(h.bots[i].pos);
        CHECK(stuck==0);
    }
    printf("Elements: meteor, black hole, blast, quake; teams of 9 and 16 checked\n");
}
static void grandRules(){
    Game g;g.mode=Mode::Grand;g.minutes=4;press(g,A);
    CHECK(g.grand()&&g.royale()&&g.island()&&g.botCount()==31&&g.sky==1&&g.feet.y>170&&g.owned==(1u<<9)&&g.gun==9);
    CHECK(g.arena().total>40000&&g.arena().size==288);
    unsigned live=0,indoor=0;
    for(auto& k:g.loot)if(k.live){++live;indoor+=g.ceilingAt(k.pos)<20;CHECK(g.shore(k.pos));}
    CHECK(live>=80&&indoor>=40);
    for(int i=0;i<g.botCount();i++)CHECK(g.shore(g.bots[i].pos)&&g.bots[i].hp>0);
    // Jump, fall, open the canopy, land on the island without a scratch.
    for(int i=0;i<60;i++)g.tick({},dt);
    press(g,A);CHECK(g.sky==2);
    bool canopy=false;
    for(int i=0;i<6000&&g.sky;i++){g.eye.pitch=-1.2f;g.tick({},dt);canopy|=g.sky==3;}
    CHECK(canopy&&!g.sky&&g.hp==100&&g.shore(g.feet));
    // Walking onto a weapon takes it, better rarity upgrades it.
    Vec at=g.feet;
    g.loot[0]={at,6,3,true};
    g.tick({},dt);
    CHECK((g.owned&(1u<<6))&&g.gun==6&&g.tier[6]==3&&!g.loot[0].live&&g.lootNotice);
    g.loot[1]={at,6,1,true};unsigned before=g.reserve[6];
    g.tick({},dt);
    CHECK(g.tier[6]==3&&g.reserve[6]>before);
    // The relief: down the Mont du Pic and back up, feet on the ground, no fall damage,
    // and the hill hides what is behind it.
    {
        Game h;h.mode=Mode::Grand;press(h,A);h.sky=0;h.grounded=true;h.feet={-118,h.arena().height(-118,178),178};
        CHECK(h.feet.y>15);
        Input walk{};walk.pad.ly=32767;
        float worst=0;unsigned airborne=0;
        for(int i=0;i<900;i++){
            h.hp=100;h.eye.yaw=i<450?2.52f:-0.62f;h.tick(walk,dt);
            worst=fmaxf(worst,fabsf(h.feet.y-h.floorAt(h.feet,h.feet.y+.5f)));
            airborne+=!h.grounded;
        }
        CHECK(h.hp==100&&worst<.4f&&airborne<20);
        CHECK(!h.arena().clear({-118,1.7f,100},{-118,1.7f,260}));
    }
    // The sea stops the player.
    Game s;s.mode=Mode::Grand;press(s,A);s.sky=0;s.feet={0,0,14+312*.9f};
    Input walk{};walk.pad.ly=32767;s.eye.yaw=0;
    for(int i=0;i<900;i++){s.hp=100;s.eye.yaw=0;s.tick(walk,dt);}
    CHECK(s.shore(s.feet));
    // A whole four-minute match: phases close, the circle shrinks, bots fight and stay on land.
    unsigned phases=0;float smallest=1e9f;
    for(int i=0;i<4*3600+10&&g.screen==Screen::Playing;i++){
        g.hp=100;
        g.tick({},dt);
        if(g.phase>phases)phases=g.phase;
        smallest=fminf(smallest,g.radius());
        if(i%600==0)for(int j=0;j<g.botCount();j++)if(g.bots[j].hp>0)CHECK(g.shore(g.bots[j].pos));
    }
    CHECK(phases==6&&smallest<1&&g.survivors()<20);
    printf("Grand Royale: plane, fall, canopy, loot, sea, 6 phases, %u survivors of 32, %u loot (%u indoors)\n",g.survivors(),live,indoor);
}
static void battleRules(){
    Game g;g.mode=Mode::Battle;g.map=3;g.minutes=20;press(g,A);
    CHECK(g.battle()&&g.botCount()==legion&&g.duration()==72000&&g.side(8)==0&&g.side(9)==1&&g.ally(3)&&!g.ally(12));
    Vec f=g.eye.forward();f.y=0;f=f*(1/f.length());
    for(int i=9;i<19;i++){auto& b=g.bots[i];b.pos=g.arena().node(g.arena().nearest(g.feet+f*30));b.hp=100;b.respawn=0;}
    g.kills=3;g.tick({},dt);
    CHECK(g.streak==3&&g.radarTime>0&&g.streakNotice);
    g.kills=5;g.tick({},dt);
    unsigned live=0;for(auto& s:g.shells)live+=s.live;
    CHECK(g.streak==5&&live==5);
    for(int i=0;i<260;i++){g.hp=100;g.tick({},dt);}
    live=0;for(auto& s:g.shells)live+=s.live;
    CHECK(g.kills>5);  // the salvo kills, and a kill past 8 calls the barrage
    unsigned before=g.deaths;g.hp=1;g.deaths++;g.tick({},dt);
    CHECK(g.streak==0&&g.deaths==before+1);
    Game d;d.mode=Mode::Explore;press(d,A);
    d.mark({0,0,0},nullptr,{0,-1,0});
    CHECK(d.puffs[0].age==0);
    printf("Battle: 19 bots, streak radar and mortar (%u kills), dust, reset checked\n",g.kills);
}
int main(){
    CHECK(!SDL_Init(SDL_INIT_VIDEO));
    auto win=SDL_CreateWindow("FFA",0,0,width,height,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    CHECK(win);
    auto context=SDL_GL_CreateContext(win);
    CHECK(context&&rendererOpen());
    arsenal();
    clockRules();
    battleRules();
    grandRules();
    heavyElements();
    rules();
    expandedRules();
    frontRules();
    polarRules();
    lobbyAndPowers();
    unsigned replayHash=0;
    for(unsigned i=0;i<100;i++){
        auto run=simulate(i,true);
        if(i<4)CHECK(run==simulate(i,false));
        replayHash=hashPixel(replayHash,run);
    }
    for(unsigned n:visits)CHECK(n>0);
    printf("XL bot ticks after 10 s: W=%u E=%u N=%u S=%u\n",visits[0],visits[1],visits[2],visits[3]);
    printf("FFA: 100 matches without drawing, 11 bots each, 4 duplicate seeds, hash=%08x\n",replayHash);
    printf("Bot kills=%u, limit reached=%u, timer=%u, ticks=%u, longest <0.3m=%u ticks (limit 180)\n",frags,finished,100-finished,totalSteps,longest);
    rendererClose();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
