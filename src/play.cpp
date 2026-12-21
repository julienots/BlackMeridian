#include "field.hpp"
#include "sound.hpp"
#include <cstdio>
#include <cstring>
namespace bm {
constexpr float dt=1.f/60;
constexpr unsigned settings[]={0,1,2,3,5,4,6}; // Map stays one tap up from Mode; 6: players per team.
static unsigned settingSlot(unsigned row){
    for(unsigned i=0;i<7;i++)if(settings[i]==row)return i;
    return 0;
}
static float approach(float a,float b,float by){return a+limit(b-a,-by,by);}
const Look looks[weaponCount]={
    {2,3,{0,.005f,0},1.98f,-.43f,{},{0,-.234f,0},Action::Magazine,1,1,1,Shot0,22},
    {20,3,{0,.005f,-.158f},1.67f,-.36f,{0,0,-.047f},{0,-.234f,0},Action::Magazine,1.10f,1.08f,1.14f,Shot1,-1},
    {21,3,{0,.005f,.137f},2.23f,-.54f,{},{0,-.234f,0},Action::Magazine,.90f,.93f,.88f,Shot2,23},
    {70,73,{0,.005f,.089f},2.36f,-.52f,{},{},Action::Pump,1,.93f,1,Shot3,-1},
    {71,74,{0,.005f,.157f},2.36f,-.52f,{},{0,-.234f,0},Action::Belt,.84f,1,.88f,Shot4,-1},
    {72,75,{0,.005f,0},2.36f,-.52f,{},{0,-.234f,0},Action::Magazine,1.04f,1,1,Shot5,-1},
    {25,46,{0,.004f,.467f},2.6f,-.66f,{},{0,-.234f,0},Action::Bolt,.82f,.86f,.8f,Shot6,87},
    {26,47,{0,.006f,.132f},2.45f,-.56f,{},{0,-.234f,0},Action::Magazine,.95f,.93f,.92f,Shot7,88},
    {27,48,{0,.004f,.067f},2.2f,-.5f,{},{0,-.234f,0},Action::Magazine,.9f,.97f,.9f,Shot8,89},
    {28,49,{0,.055f,-.366f},1.05f,-.34f,{.01f,-.035f,-.24f},{0,-.26f,0},Action::Magazine,1.15f,1.1f,1.2f,Shot9,-1},
    {29,58,{0,.055f,-.304f},1.15f,-.38f,{.01f,-.03f,-.2f},{-.065f,-.03f,0},Action::Revolver,1,.95f,1,Shot10,-1},
    {38,59,{0,.02f,.117f},2.65f,-.45f,{},{0,-.32f,-.12f},Action::Launcher,.75f,.8f,1,Shot11,92}};

static float axis(int v){
    float a=limit((fabsf(float(v))-5400)/27367,0,1);
    return (v<0?-1:1)*a*(.4f+.6f*a);
}
// Walking surface under a point. Follows the ground built by scripts/art.
Surface Game::surface(Vec p) const {
    if(polar())return Surface::Snow;
    if(trenches()){
        constexpr float boards[][3]={{-24,-12,-2.1f},{-10,6,.52f},{9,20,-1.2f},{24,36,1.65f},{41,52,-3.3f}};
        for(auto& b:boards)if(p.z>b[0]&&p.z<b[1]&&fabsf(p.x-b[2])<.80f)return Surface::Wood;
        constexpr float farms[][2]={{-49,-54},{-48,-14},{-46,24},{-46,70},{41,-47},{47,-6},{46,34},{46,80},{-16,82},{21,67},{5,-54}};
        for(auto& f:farms)if(fabsf(p.x-f[0])<6.4f&&p.z>f[1]-1.4f&&p.z<f[1]+9.4f)return Surface::Gravel;
        return Surface::Mud;
    }
    if(island()){
        // Floors indoors, sand along the shore, meadow everywhere else.
        if(ceilingAt(p)<20)return Surface::Wood;
        float dz=p.z-14,q=sqrtf((p.x/228)*(p.x/228)+(dz/312)*(dz/312)),t=atan2f(p.x,dz);
        float e=1+.10f*sinf(3*t+.7f)+.07f*sinf(5*t+2.1f)+.04f*sinf(8*t+.3f);
        return q>e-.045f?Surface::Snow:Surface::Mud;
    }
    // Ballast and sleepers of the two sidings.
    if(fabsf(p.z-14)<44&&(fabsf(p.x-20)<1.35f||fabsf(p.x-28)<1.35f))return Surface::Gravel;
    return Surface::Concrete;
}
void Game::hear(unsigned sound,Vec from,float gain,float reach,float rate) const {
    Vec d=from-feet;
    float away=sqrtf(d.x*d.x+d.z*d.z);
    if(away>reach)return;
    float c=cosf(eye.yaw),s=sinf(eye.yaw),near=fmaxf(1.2f,away);
    float side=(d.x*c-d.z*s)/near,front=(d.x*s+d.z*c)/near;
    bool open=arena().clear(eye.pos,from+Vec{0,1.2f,0});
    // Air dulls the treble, walls do it at once, the ear a little from behind.
    float filter=limit(1.05f-away*.011f,.16f,1)*(open?1:.26f)*(front<-.2f?.72f:1);
    float edge=limit((reach-away)/(reach*.25f),0,1);
    play(Sound(sound),{gain*edge*(open?1:.58f)/(1+.15f*away),side*.85f,rate,filter,away/343});
}
void Game::footstep(float effort){
    unsigned ground=unsigned(surface(feet));
    float foot=this->foot++%2?.16f:-.16f;
    // Sole first, then the toe roll. The gap closes with speed.
    play(Sound(Heel0+ground),{.35f+.72f*effort,foot,.94f+.07f*effort,.45f+.55f*effort});
    play(Sound(Toe0+ground),{.45f+.40f*effort,foot,1,.55f+.45f*effort,.145f-.085f*effort});
    if(effort>.45f)play(Gear,{effort*effort,-foot*1.5f,1,1,.03f});
}
void Game::tracer(Vec from,Vec to,unsigned kind){
    tracers[tracerNext]={from,to,0,kind};
    tracerNext=(tracerNext+1)%10;
}
// Right palm, in the world, where every element leaves from.
Vec Game::hand() const {
    Vec side{cosf(eye.yaw),0,-sinf(eye.yaw)};
    return eye.pos+eye.forward()*.55f+side*.16f-Vec{0,.18f,0};
}
// Damage to a bot from the player's hands: credit, drops and the retreat rule.
void Game::harm(int i,int amount,bool head){
    auto& b=bots[i];
    if(b.respawn||(teams()&&ally(i)))return;
    b.hp-=amount;b.heard=132;b.memory=feet;
    ++hits;heads+=head;marker=12;
    if(b.hp>0&&b.hp<45&&!b.retreated){
        Vec away=b.pos-feet;
        float n=sqrtf(away.x*away.x+away.z*away.z);
        if(n>.1f){b.goal=arena().nearest(b.pos+Vec{away.x/n,0,away.z/n}*10);b.retreated=true;}
    }
    if(b.hp<=0){b.respawn=114;b.burn=b.chill=0;++kills;score+=head?150:100;frag=64;hear(Fall,b.pos,.9f,30);drop(b.pos,random());}
    else score+=5;
    if(finished())screen=Screen::Score;
}
// Lightning: the enemy nearest the crosshair within 38 m, then up to two more close to it.
void Game::bolt(){
    Vec dir=eye.forward(),from=hand();
    int best=-1;
    float bestAngle=.16f;
    for(int i=0;i<botCount();i++){
        const auto& b=bots[i];
        if(b.respawn||ally(i))continue;
        Vec d=b.pos+Vec{0,1.2f,0}-eye.pos;
        float dist=d.length();
        if(dist>38||dist<.5f)continue;
        float angle=acosf(limit(d.dot(dir)/dist,-1,1));
        if(angle<bestAngle&&arena().clear(eye.pos,b.pos+Vec{0,1.2f,0})){bestAngle=angle;best=i;}
    }
    play(Zap);
    if(best<0){
        float reach=40;
        for(unsigned i=0;i<arena().wallCount;i++)reach=fminf(reach,trace(eye.pos,dir,arena().walls[i]));
        arcs[0]={from,eye.pos+dir*reach,0};
        spark=eye.pos+dir*reach;
        mark(spark-dir*.004f,nullptr,dir);
        return;
    }
    Vec at=bots[best].pos+Vec{0,1.2f,0};
    arcs[0]={from,at,0};
    bots[best].stagger=30;
    int chained[2]={-1,-1};
    for(int link=0;link<2;link++){
        int next=-1;float near=9;
        for(int i=0;i<botCount();i++){
            const auto& b=bots[i];
            if(i==best||i==chained[0]||b.respawn||ally(i))continue;
            float d=(b.pos+Vec{0,1.2f,0}-at).length();
            if(d<near&&arena().clear(at,b.pos+Vec{0,1.2f,0})){near=d;next=i;}
        }
        if(next<0)break;
        Vec to=bots[next].pos+Vec{0,1.2f,0};
        arcs[1+link]={link?bots[chained[0]].pos+Vec{0,1.2f,0}:at,to,0};
        chained[link]=next;
        bots[next].stagger=20;
        hear(Zap,bots[next].pos,.6f,30,1.2f);
    }
    harm(best,55);
    for(int c:chained)if(c>=0)harm(c,32);
}
// The four elements on RT, switched with Y or the pad, paid for with energy.
void Game::cast(const Pad& p,unsigned edge){
    if(edge&(Y|Left|Right)){element=(element+((edge&Left)?elementCount-1:1))%elementCount;play(Select);play(Cloth,{.8f,0,1.2f});}
    if(casting)--casting;
    bool trigger=p.rt>45&&!cook&&!throwing&&!vault&&!rush&&sprint<.3f;
    if(!trigger||element!=0)energy=fminf(100,energy+.22f);
    Vec dir=eye.forward();
    switch(element){
        case 0:
            if(trigger&&energy>1){
                // Flame stream: embers that fly nine metres and set what they touch alight.
                energy-=.62f;casting=6;
                for(int k=0;k<2;k++){
                    float a=float(step*7+k*13),j=.07f;
                    Vec v=dir*14+Vec{j*14*sinf(a*1.3f),j*10*cosf(a*.7f)+.5f,j*14*cosf(a*1.9f)};
                    embers[emberNext]={hand()+dir*.2f,v,0};
                    emberNext=(emberNext+1)%64;
                }
                if(step%26==0)play(Flame,{.9f,0,1,1,0});
                if(step%3==0)for(int i=0;i<botCount();i++){
                    const auto& b=bots[i];
                    if(b.respawn||ally(i))continue;
                    Vec d=b.pos+Vec{0,1.1f,0}-eye.pos;
                    float dist=d.length();
                    if(dist>9.5f||d.dot(dir)<dist*.93f||!arena().clear(eye.pos,b.pos+Vec{0,1.1f,0}))continue;
                    bots[i].burn=bots[i].burn>150?bots[i].burn:150;bots[i].stagger=4;
                    harm(i,dist<4?6:4);
                }
            }
            break;
        case 1:
            if(trigger&&!delay&&energy>=35){
                energy-=35;delay=42;casting=22;
                launch(3,hand()+dir*.3f,dir*32+Vec{0,1,0},200);
                play(Fireball);
            }
            break;
        case 2:
            if(trigger&&!delay&&energy>=30){energy-=30;delay=36;casting=14;bolt();}
            break;
        case 4:
            if(trigger&&!delay&&energy>=70){
                // Meteor: called on the point under the crosshair (90 m at most); it falls
                // out of the sky a second later and flattens everything within ten metres.
                float reach=90;
                for(unsigned i=0;i<arena().wallCount;i++)reach=fminf(reach,trace(eye.pos,dir,arena().walls[i]));
                reach=groundHit(eye.pos,dir,reach);
                if(dir.y<-.001f&&!arena().columns)reach=fminf(reach,-eye.pos.y/dir.y);
                Vec at=eye.pos+dir*fmaxf(reach-.3f,2);
                at.y=floorAt(at,at.y+.5f);
                // It comes down from beyond the target, so the caster sees it fall.
                Vec away=at-eye.pos;away.y=0;away=away*(1.2f/fmaxf(away.length(),.1f));
                Vec from=away+Vec{0,1,0};from=from*(1/from.length());
                for(auto& m:meteors)if(!m.live){m={at,from,72,true};break;}
                energy-=70;delay=110;casting=22;
                play(Cast,{1,0,.7f});play(Radio,{.5f,0,.8f});
            }
            break;
        case 5:
            if(trigger&&!delay&&energy>=85&&!singular.live){
                // Black hole: a dark seed that flies 20 m, opens, swallows for three
                // seconds and bursts.
                singular={hand()+dir*.5f,dir*16,0,true,false};
                energy-=85;delay=150;casting=22;
                play(Cast,{1,0,.55f});play(Warp,{.8f,0,.7f});
            }
            break;
        case 6:
            if(trigger&&!delay&&energy>=26){
                // Blast: the element's pump-action, a cone of force out to nine metres.
                energy-=26;delay=44;casting=16;
                shockwave(hand(),dir,0);
                kick+=.03f;dip+=.012f;shake=unsigned(fmaxf(float(shake),14));
                play(Slam,{1.1f,0,1.3f});play(Boom,{.7f,0,1.6f});
                if(match())for(int i=0;i<botCount();i++){
                    auto& b=bots[i];
                    if(b.respawn||ally(i)||step<b.land)continue;
                    Vec d=b.pos+Vec{0,1.1f,0}-eye.pos;
                    float dist=d.length();
                    if(dist>9||d.dot(dir)<dist*.86f||!arena().clear(eye.pos,b.pos+Vec{0,1.1f,0}))continue;
                    float k=1-dist/9;
                    b.stagger=26;
                    Vec push=Vec{dir.x,0,dir.z}*(3.5f*k);
                    if(roomAt(b.pos+push)&&arena().clear(b.pos+Vec{0,.5f,0},b.pos+push+Vec{0,.5f,0}))b.pos=b.pos+push;
                    harm(i,int(25+105*k*k));
                }
            }
            break;
        case 7:
            if(trigger&&!delay&&energy>=55&&grounded){
                // Earthquake: the fist into the ground, a ring that runs out twelve metres.
                energy-=55;delay=100;casting=22;
                shockwave(feet,dir,1);
                shake=unsigned(fmaxf(float(shake),46));dip+=.05f;
                play(Slam,{1.2f,0,.7f});play(Rumble,{1.2f,0,.8f});play(Boom,{.9f,0,.55f});
            }
            break;
        default:
            if(trigger&&!delay&&energy>=14){
                energy-=14;delay=14;casting=10;
                launch(4,hand()+dir*.3f,dir*70,90);
                play(Ice);
            }
    }
}
// Radial damage of the heavy elements: falls off with distance, needs a line, throws.
void Game::crush(Vec at,float radius,float power,float push,unsigned burn){
    if(!match())return;
    for(int i=0;i<botCount();i++){
        auto& b=bots[i];
        if(b.respawn||ally(i)||step<b.land)continue;
        Vec r=b.pos+Vec{0,1,0}-at;
        float dist=r.length();
        if(dist>radius||!arena().clear(at+Vec{0,.4f,0},b.pos+Vec{0,1,0}))continue;
        float k=1-dist/radius;
        b.stagger=30;
        if(burn)b.burn=burn;
        Vec out=dist>.1f?Vec{r.x/dist,0,r.z/dist}*(push*k):Vec{};
        if(roomAt(b.pos+out)&&arena().clear(b.pos+Vec{0,.5f,0},b.pos+out+Vec{0,.5f,0}))b.pos=b.pos+out;
        harm(i,int(power*powf(k,1.1f)+12));
    }
}
void Game::shockwave(Vec at,Vec dir,unsigned kind){
    unsigned slot=0;
    for(unsigned k=1;k<3;k++)if(shocks[k].age>shocks[slot].age)slot=k;
    shocks[slot]={at,dir,0,kind};
}
// Meteors in flight, the black hole, the quake ring: one step of each.
void Game::elementStep(){
    for(auto& s:shocks){
        if(s.age>=99)continue;
        ++s.age;
        if(s.kind==1&&s.age<=30){
            // The ring hurts as it passes: a band 0.4 m wide per tick out to 12 m.
            float r0=12*float(s.age-1)/30,r1=12*float(s.age)/30;
            if(match())for(int i=0;i<botCount();i++){
                auto& b=bots[i];
                if(b.respawn||ally(i)||step<b.land)continue;
                Vec d=b.pos-s.at;float far=sqrtf(d.x*d.x+d.z*d.z);
                if(far<r0||far>=r1||fabsf(b.pos.y-s.at.y)>2.5f)continue;
                float k=1-far/12;
                b.stagger=40;
                Vec out=far>.1f?Vec{d.x/far,0,d.z/far}*(2.6f*k):Vec{};
                if(roomAt(b.pos+out)&&arena().clear(b.pos+Vec{0,.5f,0},b.pos+out+Vec{0,.5f,0}))b.pos=b.pos+out;
                harm(i,int(22+70*k));
            }
        }
        if(s.age>=60)s.age=99;
    }
    for(auto& m:meteors){
        if(!m.live)continue;
        if(m.delay==40)hear(Whistle,m.at,1.3f,300,.8f);
        if(m.delay--)continue;
        m.live=false;
        unsigned slot=0;
        for(unsigned k=1;k<4;k++)if(blasts[k].age>blasts[slot].age)slot=k;
        blasts[slot]={m.at,0,5};
        float away=(m.at-eye.pos).length();
        hear(Boom,m.at,1.8f,600,.7f);hear(Fireball,m.at,1.2f,200,.6f);hear(Rumble,m.at,1.2f,300,.8f);
        shake=unsigned(fmaxf(float(shake),70*limit(1-away/60,0,1)));
        if(away<16)dip+=.06f*(1-away/16);
        crush(m.at,10,210,3.2f,220);
        for(int k=0;k<24;k++){
            float a=k*.2618f,u=float(k%3);
            embers[emberNext]={m.at+Vec{0,.6f,0},Vec{cosf(a)*(7+2*u),5+3*u,sinf(a)*(7+2*u)},0};
            emberNext=(emberNext+1)%64;
        }
    }
    auto& h=singular;
    if(h.live){
        ++h.age;
        if(!h.open){
            Vec next=h.pos+h.vel*dt;
            bool stop=h.age>=75||next.y<arena().height(next)+.6f||!arena().clear(h.pos,next);
            if(!stop)h.pos=next;
            else{h.open=true;h.age=0;hear(Warp,h.pos,1.3f,90,.5f);hear(Boom,h.pos,.6f,120,.5f);}
        }else{
            // Everything within 16 m is dragged in, faster near the core.
            if(match())for(int i=0;i<botCount();i++){
                auto& b=bots[i];
                if(b.respawn||ally(i)||step<b.land)continue;
                Vec d=h.pos-b.pos;d.y=0;float far=d.length();
                if(far>16||far<.4f)continue;
                Vec pull=d*(1/far)*fminf(far-.3f,.05f+.13f*(1-far/16));
                if(roomAt(b.pos+pull)&&arena().clear(b.pos+Vec{0,.5f,0},b.pos+pull+Vec{0,.5f,0}))b.pos=b.pos+pull;
                b.stagger=8;b.enemy=-1;
                if(h.age%12==0)harm(i,far<3?9:4);
            }
            if(h.age%40==0)hear(Warp,h.pos,.9f,90,.5f);
            if(h.age>=180){
                h.live=false;
                unsigned slot=0;
                for(unsigned k=1;k<4;k++)if(blasts[k].age>blasts[slot].age)slot=k;
                blasts[slot]={h.pos,0,6};
                hear(Boom,h.pos,1.6f,400,.6f);hear(Warp,h.pos,1.4f,200,1.4f);
                float away=(h.pos-eye.pos).length();
                shake=unsigned(fmaxf(float(shake),50*limit(1-away/40,0,1)));
                crush(h.pos,8,150,4.5f,0);
            }
        }
    }
}
// Kill streaks, counted between two deaths. 3: radar on enemies for 30 s.
// 5: a mortar salvo of five shells on the enemy nearest the aim. 8: a barrage of ten.
void Game::streaks(){
    if(deaths!=seenDeaths){seenDeaths=deaths;streak=0;}
    if(radarTime)--radarTime;
    if(streakNotice)--streakNotice;
    while(seenKills<kills){
        ++seenKills;++streak;
        if(streak==3){radarTime=1800;streakNotice=150;streakKind=0;play(Select);}
        if(streak==5){callStrike(5,4.5f);streakNotice=150;streakKind=1;}
        if(streak==8){callStrike(10,9);streakNotice=150;streakKind=2;}
    }
}
void Game::callStrike(unsigned count,float spread){
    // The target is the live enemy closest to the line of sight, within 120 m.
    Vec look=eye.forward();
    int best=-1;float score=1e9f;
    for(int i=0;i<botCount();i++){
        const auto& b=bots[i];
        if(b.respawn||b.hp<=0||ally(i))continue;
        Vec d=b.pos-feet;float far=d.length();
        if(far>120||far<8)continue;
        float off=1.01f-d.dot(look)/fmaxf(far,.1f);
        if(off*far<score){score=off*far;best=i;}
    }
    Vec at=best<0?feet+Vec{look.x,0,look.z}*40:bots[best].pos;
    unsigned placed=0;
    for(auto& s:shells)if(!s.live&&placed<count){
        unsigned r=random();
        float a=float(r%628)*.01f,d=spread*sqrtf(float((r>>10)%100)*.01f);
        Vec p=at+Vec{d*cosf(a),0,d*sinf(a)};
        p=arena().node(arena().nearest(p));
        s={p,unsigned(150+placed*22+(r>>20)%14),true};
        ++placed;
    }
    play(Radio);
}
bool Game::shore(Vec p) const {
    if(!island())return true;
    float dz=p.z-14,q=sqrtf((p.x/228)*(p.x/228)+(dz/312)*(dz/312)),t=atan2f(p.x,dz);
    float e=1+.10f*sinf(3*t+.7f)+.07f*sinf(5*t+2.1f)+.04f*sinf(8*t+.3f);
    return q<e-.004f;
}
// Grand Royale: the plane, the free fall, the canopy. No weapon until the feet touch down.
void Game::skyDive(Pad p,unsigned edge){
    eye.yaw+=axis(p.rx)*dt*3;
    eye.pitch=limit(eye.pitch+axis(p.ry)*dt*2,-1.45f,1.f);
    float s=sinf(eye.yaw),c=cosf(eye.yaw);
    Vec path{axis(p.lx),0,axis(p.ly)};
    Vec wish{path.x*c+path.z*s,0,path.z*c-path.x*s};
    if(sky==1){
        ++planeTime;
        feet=planeAt();velocity=planeDir*45;
        if((edge&A)||float(planeTime)*.75f>860){
            sky=2;velocity=planeDir*24;velocity.y=-2;
            play(Gust,{1.2f});play(Cloth,{1.3f});
        }
    }else{
        float speed=sky==2?20:9;
        float sink=sky==2?-20-22*fmaxf(0,-eye.pitch):-5.5f;
        velocity.x=approach(velocity.x,wish.x*speed,sky==2?.09f:.06f);
        velocity.z=approach(velocity.z,wish.z*speed,sky==2?.09f:.06f);
        velocity.y=approach(velocity.y,sink,sky==2?.35f:.9f);
        feet=feet+velocity*dt;
        feet.x=limit(feet.x,-32*extent()+.6f,32*extent()-.6f);
        feet.z=limit(feet.z,14-44*extent()+.6f,14+44*extent()-.6f);
        float floor=floorAt(feet,feet.y+.02f);
        if(sky==2&&feet.y-floor<80){sky=3;play(Cloth,{1.5f,0,.7f});play(Gear,{1.2f,0,.7f});dip+=.04f;}
        if(sky==3&&step%50==0)play(Gust,{.5f,0,1.3f});
        if(!shore(feet)&&feet.y<30){
            // Blown back over the beach rather than into the sea.
            Vec in=Vec{0,0,14}-feet;in.y=0;in=in*(1/fmaxf(in.length(),1));
            velocity.x=in.x*9;velocity.z=in.z*9;
        }
        if(feet.y<=floor){
            if(!shore(feet))feet=arena().node(arena().nearest(feet));
            feet.y=floor;velocity={};sky=0;grounded=true;
            play(Sound(Land0+unsigned(surface(feet))),{.9f});play(Gear,{1.2f});dip+=.03f;
            ammo=weapons[gun].capacity;
        }
    }
    eye.roll=approach(eye.roll,-.08f*path.x,.008f);
    eye.pos=feet+Vec{0,1.7f-dip,0};
    dip*=.9f;
}
// Weapons lie on floors and in the open; walking over one takes it if it is new or better.
void Game::scatterLoot(){
    constexpr unsigned pool[]={0,0,1,1,2,3,3,4,5,5,6,7,8,8,9,10,0,1,3,5,8,11};
    unsigned placed=0;
    for(unsigned attempt=0;attempt<9000&&placed<96;attempt++){
        // Half on the floors of the houses (the walk graph does not enter them,
        // the roof list does), the rest in the open.
        Vec p;
        bool indoor=placed<48&&attempt<3000&&arena().roofCount;
        if(indoor){
            const auto& r=arena().roofs[random()%arena().roofCount];
            p={r.x+(float(random()%1000)*.001f-.5f)*(r.w-1.6f),0,r.z+(float(random()%1000)*.001f-.5f)*(r.d-1.6f)};
            if(!roomAt(p))continue;
        }else p=arena().node(random()%arena().total);
        bool apart=true;
        for(unsigned k=0;k<placed&&apart;k++)apart=(loot[k].pos-p).length()>(indoor?2.5f:8.f);
        if(!apart)continue;
        unsigned roll=random()%100,gun=pool[random()%(sizeof pool/sizeof pool[0])];
        unsigned char t=roll<40?0:roll<70?1:roll<88?2:roll<97?3:4;
        if(gun==11)t=4;
        loot[placed++]={p,(unsigned char)gun,t,true};
    }
}
void Game::pickLoot(unsigned){
    if(revive)return;
    for(auto& k:loot){
        if(!k.live)continue;
        Vec d=k.pos-feet;
        if(d.x*d.x+d.z*d.z>1.6f||fabsf(d.y)>1.5f)continue;
        unsigned bit=1u<<k.gun;
        const auto& w=weapons[k.gun];
        k.live=false;
        lootNotice=150;lootGun=k.gun|(k.tier<<8);
        if(!(owned&bit)||k.tier>tier[k.gun]){
            bool fresh=!(owned&bit);
            owned|=bit;tier[k.gun]=k.tier;
            reserve[k.gun]+=w.capacity*2;
            if(fresh||k.gun==gun){
                stock[gun]=ammo;gun=k.gun;ammo=w.capacity;
                swap=17;reload=flash=burstLeft=casing=delay=0;heat=0;
            }
            play(Swap,{1,0,looks[k.gun].heavy,1,.04f});play(MagIn,{.9f});
        }else{reserve[k.gun]+=w.capacity;play(Lid,{1,0,1.2f});lootGun|=1u<<16;}
        break;
    }
}
// Who fell, for the feed: the player's own kills, the player's death, the others.
void Game::watchDeaths(){
    if(step<=2){aliveMask=0;for(int i=0;i<botCount();i++)if(bots[i].hp>0)aliveMask|=1u<<i;feedKills=kills;}
    bool mine=kills>feedKills;feedKills=kills;
    if(hp<=0&&!feedDead){
        // The nearest bot that had us in its sights.
        int by=-1;float best=1e9f;
        for(int i=0;i<botCount();i++)if(bots[i].hp>0&&bots[i].enemy==playerId){
            float d=(bots[i].pos-feet).length();if(d<best){best=d;by=i;}
        }
        report(by,playerId);feedDead=true;placed=survivors()+1;
    }
    for(int i=0;i<botCount();i++){
        bool alive=bots[i].hp>0;
        if((aliveMask>>i&1)&&!alive)report(mine?playerId:-1,i);
        if(alive)aliveMask|=1u<<i;else aliveMask&=~(1u<<i);
    }
}
void Game::report(int killer,int victim){
    for(int k=3;k>0;k--)feed[k]=feed[k-1];
    feed[0]={killer,victim,0};
}
// A hole where the round struck: on the face it entered, or on the ground.
void Game::mark(Vec at,const Cover* wall,Vec dir){
    unsigned char side=4;
    if(wall){
        const auto& w=*wall;
        float ex=fabsf(at.x-w.x)/(w.w*.5f),ez=fabsf(at.z-w.z)/(w.d*.5f);
        if(at.y>w.height-.02f)side=4;
        else if(ex>ez)side=at.x>w.x?0:1;
        else side=at.z>w.z?2:3;
    }else if(dir.y>-.001f)return;
    // Stand off the face by the thickness of a painted skin, so the hole sits on top.
    constexpr Vec out[5]={{1,0,0},{-1,0,0},{0,0,1},{0,0,-1},{0,1,0}};
    holes[holeNext]=at+out[side]*(side==4?.008f:.032f);holeFace[holeNext]=side;
    holeNext=(holeNext+1)%40;
    puffs[puffNext]={at+out[side]*.06f,out[side]-dir*.35f,0};
    puffNext=(puffNext+1)%16;
}
// Scoped at a long zoom, the aim drifts with the breath; LS holds it for four seconds.
Vec Game::sway() const {
    const auto& w=weapons[gun];
    if(ads<.6f||w.zoom<.45f||review)return {};
    float k=(ads-.6f)/.4f*(breath&&!winded?.12f:winded?1.8f:1.f)*(1-.4f*crouch-.4f*lying);
    float t=step/60.f;
    return {.0042f*k*sinf(t*.9f)+.0016f*k*sinf(t*2.3f+1),.0034f*k*sinf(t*1.3f+.4f)+.0012f*k*cosf(t*3.1f),0};
}
// Distance along dir to the relief, or limit: march by 1 m, then refine between the samples.
float Game::groundHit(Vec from,Vec dir,float limit) const {
    if(!arena().columns)return limit;
    float prev=0;
    for(float t=.5f;t<limit;t+=1.f){
        Vec p=from+dir*t;
        if(p.y<arena().height(p)){
            float lo=prev,hi=t;
            for(int k=0;k<8;k++){float mid=.5f*(lo+hi);Vec q=from+dir*mid;(q.y<arena().height(q)?hi:lo)=mid;}
            return hi;
        }
        prev=t;
    }
    return limit;
}
// Where a missed round ends up: wall material by shape, or the ground itself.
void Game::strike(Vec dir,float distance,unsigned pellet){
    const Cover* wall=nullptr;
    for(unsigned i=0;i<arena().wallCount;i++)
        if(trace(eye.pos,dir,arena().walls[i])<=distance+.01f){wall=arena().walls+i;break;}
    if(dir.y<-.001f&&!arena().columns){
        float ground=-eye.pos.y/dir.y;
        if(ground<distance){distance=ground;wall=nullptr;}
    }else if(arena().columns){
        float ground=groundHit(eye.pos,dir,distance);
        if(ground<distance){distance=ground;wall=nullptr;}
    }
    spark=eye.pos+dir*distance;
    if(distance<=120&&pellet<2)mark(spark-dir*.004f,wall,dir);
    if(distance>120||pellet%4)return;
    Sound hit=HitDirt;
    bool hard=false;
    if(wall){
        const auto& w=*wall;
        if(trenches()){
            if(w.w<.5f&&w.d<.5f)hit=HitWood;
            else if(w.height==6)hit=HitWood;
            else if(w.height>2.24f&&w.height<2.255f)hit=HitMetal;
            else if(w.height==1.91f)hit=HitMetal;
            else if(w.height==2.26f)hit=HitStone;
        }else hit=w.height<1.7f||(w.w<1&&w.d<1)?HitStone:HitMetal;
        hard=hit==HitMetal||hit==HitStone;
    }else{
        Surface s=surface(spark);
        hit=s==Surface::Wood?HitWood:s==Surface::Concrete?HitStone:HitDirt;
        hard=hit==HitStone&&dir.y>-.22f;
    }
    // Flight at 800 m/s, return at the speed of sound.
    float late=distance/800+distance/343,gain=1/(1+.07f*distance);
    float filter=limit(1.05f-distance*.012f,.2f,1);
    play(hit,{gain,0,1,filter,late});
    if(hard&&(shots*7+pellet)%5==0)play(Ricochet,{gain,(shots%2?.5f:-.5f),1,filter,late+.012f});
}
void Game::reloadSounds() const {
    const auto& w=weapons[gun];
    unsigned gone=reloadTotal-reload;
    auto at=[&](float part){return gone==unsigned(w.reload*part);};
    // Heavier magazines and receivers ring lower.
    const Look& look=looks[gun];
    float heavy=look.heavy;
    if(look.action==Action::Pump){
        if(at(.45f))play(Shell);
        return;
    }
    if(at(.03f))play(Cloth);
    if(look.action==Action::Revolver){
        // Cylinder out, six cases tipped out, a speedloader, cylinder home.
        if(at(.12f))play(Lid,{1,0,1.2f});
        if(at(.24f))play(Brass,{.9f,.3f,1.1f});
        if(at(.27f))play(BrassSoft,{.8f,.35f,1.2f});
        if(at(.55f))play(Shell,{1,0,1.25f});
        if(at(.82f))play(Lid,{1,0,1.35f});
        return;
    }
    if(look.action==Action::Launcher){
        if(at(.2f))play(Gear,{1.1f,0,.8f});
        if(at(.58f))play(MagIn,{1.2f,0,.62f});
        if(at(.8f))play(Lid,{1,0,.7f});
        return;
    }
    if(look.action==Action::Belt){
        if(at(.13f))play(Lid,{1,0,1.08f});
        if(at(.26f))play(MagOut,{1,0,heavy});
        if(at(.50f))play(MagIn,{1,0,heavy});
        if(at(.62f))play(Belt);
        if(at(.80f))play(Lid,{1,0,.94f});
    }else{
        if(at(.17f))play(MagOut,{1,0,heavy});
        if(at(.42f))play(Cloth,{1.2f,0,.9f});
        if(at(.66f))play(MagIn,{1,0,heavy});
    }
    // Only an empty weapon needs its action worked.
    if(reloadTotal>w.reload&&gone==w.reload+w.empty/4)play(Bolt,{1,0,heavy});
}
float Game::spread() const {
    const auto& w=weapons[gun];
    float moving=limit(sqrtf(velocity.x*velocity.x+velocity.z*velocity.z)/6,0,1),air=grounded?0:1;
    float still=1-.30f*crouch-.25f*lying;
    float hip=w.spread*(w.pellets>1?.12f:1)+kick*.13f+(.0011f*heat+.011f*moving)*still+.030f*air;
    float aimed=(.00016f*heat+.0022f*moving)*still+.018f*air;
    return hip*(1-ads)+aimed*ads;
}
Target Game::target(int i) const {
    constexpr Target layout[count]={
        {{0,0,9},0,0},{{-3.85f,0,11},1.05f,1},{{3.45f,0,11},1.12f,2},
        {{-.55f,0,17},1.8f,3},{{-4.1f,0,22},.7f,4},{{2.4f,0,25},.92f,5},{{8.9f,0,6},.74f,6}};
    Target t=layout[i];
    t.center.x+=t.width*sinf(t.phase+step*dt*(1+.11f*i));
    return t;
}
float trace(Vec from,Vec direction,const Cover& wall){
    Vec r=from-Vec{wall.x,wall.height*.5f,wall.z};
    float lo=0,hi=300;
    auto slab=[&](float x,float a,float radius){
        if(fabsf(a)<1e-6f)return fabsf(x)<=radius;
        float z=-x/a,d=radius/fabsf(a);
        lo=fmaxf(lo,z-d);hi=fminf(hi,z+d);
        return lo<=hi;
    };
    return slab(r.x,direction.x,wall.w*.5f)&&slab(r.y,direction.y,wall.height*.5f)
        &&slab(r.z,direction.z,wall.d*.5f)?lo:300;
}
void Game::shoot(){
    const auto& w=weapons[gun];
    --ammo; ++shots; delay=w.interval; flash=3; spring+=w.kick;
    const Look& look=looks[gun];
    play(Sound(look.shot));
    // The first round wakes the whole place, a long burst covers its own echo.
    // Under a roof the room answers first, short and hard, and the outside tail is muffled.
    if(ceilingAt(feet)<100){
        play(Sound(look.shot),{.34f,0,1.04f,.7f,.014f});
        play(Sound(Tail0+(town()?0:mapIndex())),{heat<1?.42f:.3f,0,look.tail*1.3f,.45f,.02f});
    }else play(Sound(Tail0+(town()?0:mapIndex())),{heat<1?1.f:.72f,0,look.tail,1,.008f});
    if(look.action==Action::Magazine||look.action==Action::Belt)casing=18;
    if(look.action==Action::Launcher){
        // The rocket leaves from the tube on the right shoulder and flies on its motor.
        Vec dir=eye.forward();
        Vec side{cosf(eye.yaw),0,-sinf(eye.yaw)};
        launch(0,eye.pos+dir*.9f+side*.12f-Vec{0,.08f,0},dir*62,180);
        heat=fminf(heat+1,14);quiet=0;climbLeft+=w.climb;
        return;
    }
    Camera c=eye;
    Vec drift=sway();
    c.yaw+=drift.x;c.pitch+=drift.y;
    float error=spread();
    c.yaw+=error*sinf(shots*37.f);
    c.pitch+=error*cosf(shots*17.f);
    // Climb stays until the player pulls down. The side pull follows a pattern
    // that can be learned, with a small part that can not.
    float hold=(1-.22f*crouch)*(1-.12f*ads);
    climbLeft+=w.climb*hold*(heat<1?1.35f:1);
    pullLeft+=w.pull*hold*(.75f*sinf(heat*.83f+gun*1.9f)+.35f*sinf(shots*12.9898f));
    heat=fminf(heat+1,14);quiet=0;
    unsigned before=hits;
    for(unsigned j=0;j<w.pellets;++j){
        Camera pellet=c;
        float a=j*2.39996f+shots*.52f;
        float r=sqrtf(float(j))*w.spread*.39f*(1-.31f*ads);
        pellet.yaw+=r*cosf(a);
        pellet.pitch+=r*sinf(a);
        ray(pellet,j);
    }
    if(shots%3==0){
        Vec side{cosf(eye.yaw),0,-sinf(eye.yaw)};
        tracer(eye.pos+eye.forward()*.7f+side*.13f-Vec{0,.1f,0},spark);
    }
    // Range accuracy counts cartridges that connected, not pellet impacts.
    if(!match()&&hits>before)hits=before+1;
}
void Game::ray(Camera c,unsigned pellet){
    Vec dir=c.forward();
    float closest=300;
    int first=-1;
    for(unsigned i=0;i<arena().wallCount;i++){
        float t=trace(c.pos,dir,arena().walls[i]);
        if(t<closest){closest=t;first=int(i);}
    }
    float hill=groundHit(c.pos,dir,closest);
    if(hill<closest){closest=hill;first=-1;}
    if(review||explore()){strike(dir,closest,pellet);return;}
    if(match()){
        // Plaster partitions, thin walls and furniture let a full-power round through,
        // weaker on the other side. Thick walls, containers and concrete stop it.
        through=1;
        const auto& w=weapons[gun];
        float next=300;
        if(first>=0&&w.power>=26&&w.pellets==1){
            const auto& wall=arena().walls[first];
            if(fminf(wall.w,wall.d)<=.32f&&wall.height>1.2f)
                for(unsigned i=0;i<arena().wallCount;i++)if(int(i)!=first)next=fminf(next,trace(c.pos,dir,arena().walls[i]));
        }
        bool pierce=next>closest+.05f&&first>=0&&w.power>=26&&w.pellets==1&&fminf(arena().walls[first].w,arena().walls[first].d)<=.32f&&arena().walls[first].height>1.2f;
        if(shotAtRivals(dir,closest,pellet,!pierce)||!pierce)return;
        mark(c.pos+dir*(closest-.004f),arena().walls+first,dir);
        through=w.power>=60?.7f:.5f;
        shotAtRivals(dir,next,pellet);
        through=1;
        return;
    }
    int winner=-1;
    bool head=false;
    for(int i=0;i<count;i++){
        if(down[i]||fabsf(dir.z)<1e-5f)continue;
        Vec d=target(i).center-c.pos;
        float dist=d.z/dir.z;
        if(dist<=0||dist>=closest)continue;
        float dx=fabsf(dir.x*dist-d.x),y=dir.y*dist-d.y;
        if(y<.86f||y>1.85f||dx>(y>1.56f?.135f:.30f))continue;
        closest=dist; head=y>1.56f; winner=i;
    }
    spark=c.pos+dir*closest;
    if(winner>=0){
        play(HitMetal,{.9f/(1+.05f*closest),0,head?1.35f:1.12f,1,closest*.004f});
        down[winner]=130; marker=16;
        heads+=head; ++hits;
        score+=head?200:100;
        if(score>record)record=score;
    }else strike(dir,closest,pellet);
}
void Game::tick(Input in,float delta){
    ++frames;elapsed+=delta;
    if(elapsed>=.5f){fps=unsigned(frames/elapsed+.5f);elapsed=0;frames=0;}
    const auto& p=in.pad;
    unsigned edge=p.buttons&~previous;
    previous=p.buttons;
    if(edge&Back){quit=true;return;}
    ambience(screen==Screen::Playing||screen==Screen::Pause?int(town()?3:mapIndex()):-1);
    music(screen==Screen::Lobby||screen==Screen::Title||screen==Screen::Score?0:
          (screen==Screen::Playing||screen==Screen::Pause)&&match()&&!review?1:-1);
    if(screen==Screen::Score&&!awarded&&!review){
        // Session progress: eliminations, hits and a bonus for the match result.
        awarded=true;
        xp+=kills*100+hits*10+(match()?0:score/10);
        if(match()&&((teams()&&teamScore(true)>teamScore(false))||(!teams()&&!triad()&&!last()&&kills>=maxKills())||
           (last()&&hp>0)))xp+=500;
    }
    if(screen!=Screen::Playing){
        if(edge&(Up|Down|Left|Right|LB|RB|A|B|Y|X))play(Select);
        if(screen==Screen::Lobby){
            if(edge&Y)english=!english;
            if(lobbyPanel){
                // Loadout: one power per bumper, never the same on both.
                if(edge&(Up|Down))row^=1;
                if(edge&(Left|Right)){
                    unsigned& slot=loadout[row&1];
                    do slot=(slot+((edge&Left)?powerCount-1:1))%powerCount;while(slot==loadout[(row&1)^1]);
                }
                if(edge&(A|B)){lobbyPanel=false;row=0;}
                return;
            }
            if(edge&(Up|Down))lobbyRow=(lobbyRow+((edge&Up)?8:1))%9;
            if(edge&A){
                switch(lobbyRow){
                    case 0:screen=Screen::Title;row=0;if(mode==Mode::Powers||mode==Mode::Elements||battle()||grand())mode=Mode::Free;break;
                    case 1:screen=Screen::Title;row=0;mode=Mode::Powers;break;
                    case 2:screen=Screen::Title;row=0;mode=Mode::Elements;break;
                    // The big one: 10 vs 10 over the old harbour, twenty minutes by default.
                    case 3:screen=Screen::Title;row=0;mode=Mode::Battle;map=3;minutes=20;break;
                    // 32 players on the island, fifteen minutes of storm by default.
                    case 4:screen=Screen::Title;row=0;mode=Mode::Grand;minutes=15;break;
                    case 5:lobbyPanel=true;row=0;break;
                    case 6:mode=Mode::Range;begin(false,p.buttons);break;
                    case 7:begin(true,p.buttons);break;
                    default:quit=true;
                }
            }
            return;
        }
        if(screen==Screen::Pause){
            if(edge&(Up|Down|Left|Right))row^=1;
            if((edge&B)||((edge&A)&&row)){
                screen=Screen::Title;
                ads=0;flash=0;review=false;holster=false;row=0;
            }else if(edge&(Start|A)){screen=Screen::Playing;row=0;}
            return;
        }
        if(screen==Screen::Score && (edge&(B|Up|Down|Left|Right))){
            screen=Screen::Title;row=0;ads=0;flash=0;
            return;
        }
        if(edge&Y)english=!english;
        if(edge&B){screen=Screen::Lobby;row=0;return;}
        if(edge&X){mode=match()?Mode::Range:Mode::Free;row=0;screen=Screen::Title;}
        if(edge&LB)difficulty=(difficulty+3)%4;
        if(edge&RB)difficulty=(difficulty+1)%4;
        if(edge&(Up|Down)){
            unsigned slot=settingSlot(row);
            do {
                slot=(slot+((edge&Up)?6:1))%7;
                row=settings[slot];
            }while((!match()&&(row==2||row==5))||((mode==Mode::Range||grand())&&row==4)||(row==6&&!sized()));
        }
        if(edge&(Left|Right)){
            bool back=edge&Left;
            if(row==0){
                constexpr Mode cycle[]={Mode::Free,Mode::Teams,Mode::Last,Mode::Triad,Mode::Royale,Mode::Powers,Mode::Elements,Mode::Control,Mode::Battle,Mode::Grand,Mode::Range,Mode::Explore};
                constexpr unsigned n=sizeof cycle/sizeof cycle[0];
                for(unsigned i=0;i<n;i++)if(mode==cycle[i]){
                    mode=cycle[(i+(back?n-1:1))%n];break;
                }
            }
            if(row==4&&mode!=Mode::Range&&!grand()){
                // Quai, Ligne de Cendre, Vieux Port, Crête polaire: the old shortcuts still land
                // on the trenches (right) and the ridge (left).
                // The island (map 4) belongs to the Grand Royale and is not in this cycle.
                constexpr unsigned order[4]={0,1,3,2};
                unsigned at=0;
                while(at<3&&order[at]!=map)++at;
                map=order[(at+(back?3:1))%4];
            }
            if(row==1)gun=(gun+(back?weaponCount-1:1))%weaponCount;
            if(row==6){
                constexpr unsigned sizes[]={6,8,9,10,12,16};
                unsigned at=0;
                while(at<5&&sizes[at]!=crew)++at;
                crew=sizes[(at+(back?5:1))%6];
            }
            if(row==2)difficulty=(difficulty+(back?3:1))%4;
            if(row==3)english=!english;
            if(row==5){
                // 1 to 30 minutes one by one, then 45 and 60 for the long battles.
                if(back)minutes=!minutes?60:minutes==60?45:minutes==45?30:minutes-1;
                else minutes=minutes==30?45:minutes==45?60:minutes==60?0:minutes+1;
            }
        }
        if(edge&(A|Start|RS))begin(edge&RS,p.buttons);
        return;
    }
    if(edge&Start){screen=Screen::Pause;return;}
    eye.yaw+=in.dx*(1-.5f*ads);
    eye.pitch=limit(eye.pitch+in.dy*(1-.5f*ads),-1.3f,1.3f);
    carry+=limit(delta,0,.15f);
    pressed|=edge;
    while(carry>=dt && screen==Screen::Playing){
        update(p,pressed);
        pressed=0;
        carry-=dt;
    }
}
// A knocked-back bot must keep the clearance that navigation gives it.
bool Game::roomAt(Vec p) const {
    if(fabsf(p.x)>32*extent()-.6f||fabsf(p.z-14)>44*extent()-.6f)return false;
    for(unsigned i=0;i<arena().wallCount;i++){
        const auto& w=arena().walls[i];
        if(fabsf(p.x-w.x)<w.w*.5f+.32f&&fabsf(p.z-w.z)<w.d*.5f+.32f)return false;
    }
    return true;
}
void Game::launch(unsigned kind,Vec from,Vec velocity,unsigned fuse,int owner){
    for(auto& m:missiles)if(!m.live){m={from,velocity,kind,fuse,true,owner};return;}
}
// Release the grenade in hand. A frag cooked to the end goes off in the hand.
void Game::throwGrenade(){
    unsigned kind=cookKind+1;
    if(grenades[cookKind])--grenades[cookKind];
    if(kind==1&&cook>=210){cook=0;explode(eye.pos-Vec{0,.3f,0},1);return;}
    Vec dir=eye.forward(),side{cosf(eye.yaw),0,-sinf(eye.yaw)};
    Vec toss=dir*15.5f+Vec{0,3.2f,0}+Vec{velocity.x,0,velocity.z}*.6f;
    unsigned fuse=kind==1?(cook<204?210-cook:6):84;
    launch(kind,eye.pos+dir*.35f+side*.18f-Vec{0,.12f,0},toss,fuse);
    throwing=22;cook=0;
    play(Cloth,{1.4f,0,1.1f});play(Gear,{.9f});
}
// Rockets fly straight on their motor; grenades fall, bounce off walls and ground,
// then roll to a stop.
void Game::flyMissiles(){
    for(auto& b:blasts)if(b.age<99)++b.age;
    for(auto& m:missiles){
        if(!m.live)continue;
        bool rocket=m.kind==0||m.kind==3||m.kind==4;
        m.vel.y-=dt*(m.kind==4?0:m.kind==3?2.5f:rocket?1.2f:9.8f);
        Vec step=m.vel*dt;
        float len=step.length();
        if(len<1e-5f){if(!rocket&&m.fuse&&!--m.fuse){m.live=false;explode(m.pos,m.kind,m.owner);}continue;}
        Vec dir=step*(1/len);
        float hit=len+1;
        Vec normal{};
        for(unsigned i=0;i<arena().wallCount;i++){
            const auto& w=arena().walls[i];
            float t=trace(m.pos,dir,w);
            if(t>=hit)continue;
            hit=t;
            // Face struck: the axis on which the impact sits furthest out.
            Vec at=m.pos+dir*t;
            float ex=fabsf(at.x-w.x)/(w.w*.5f),ez=fabsf(at.z-w.z)/(w.d*.5f),ey=at.y/fmaxf(w.height,.01f);
            normal=ey>ex&&ey>ez?Vec{0,1,0}:ex>ez?Vec{copysignf(1,at.x-w.x),0,0}:Vec{0,0,copysignf(1,at.z-w.z)};
        }
        if(arena().columns){
            Vec end=m.pos+dir*len;
            float ground=arena().height(end)+.04f;
            if(end.y<ground){
                float before=m.pos.y-arena().height(m.pos)-.04f,after=end.y-ground;
                float t=len*limit(before/fmaxf(before-after,1e-4f),0,1);
                if(t<hit){
                    hit=t;Vec at=m.pos+dir*t;
                    float dx=arena().height(at.x+1,at.z)-arena().height(at.x-1,at.z),dz=arena().height(at.x,at.z+1)-arena().height(at.x,at.z-1);
                    normal=Vec{-dx*.5f,1,-dz*.5f};normal=normal*(1/normal.length());
                }
            }
        }else if(dir.y<0){
            float t=(m.pos.y-.04f)/-dir.y;
            if(t<hit){hit=fmaxf(t,0);normal={0,1,0};}
        }
        int struck=-1;
        if(rocket&&match())for(int i=0;i<botCount();i++){
            const auto& b=bots[i];
            if(b.respawn||(m.kind>=3&&ally(i)))continue;
            Vec c=b.pos+Vec{0,1,0}-m.pos;
            float along=limit(c.dot(dir),0,len);
            Vec off=c-dir*along;
            if(off.dot(off)<.36f&&along<hit){hit=along;normal=dir*-1;struck=i;}
        }
        if(hit<=len){
            Vec at=m.pos+dir*hit;
            if(m.kind==4){
                // Ice: the shard breaks; a bot it struck is hurt and chilled.
                m.live=false;
                unsigned slot=0;
                for(unsigned k=1;k<4;k++)if(blasts[k].age>blasts[slot].age)slot=k;
                blasts[slot]={at-dir*.1f,0,4};
                hear(Ice,at,.8f,30,1.3f);
                if(struck>=0){bots[struck].chill=200;bots[struck].stagger=12;harm(struck,40);}
                else mark(at-dir*.004f,nullptr,dir);
                continue;
            }
            if(rocket){m.live=false;explode(at-dir*.15f,m.kind,m.owner);continue;}
            // Bounce: reflect, lose most of the energy, the clink depends on speed.
            float into=m.vel.dot(normal);
            m.vel=(m.vel-normal*(2*into))*.42f;
            if(normal.y>.5f){m.vel.x*=.7f;m.vel.z*=.7f;}
            m.pos=at+normal*.05f;
            if(-into>1.2f)hear(normal.y>.5f?HitDirt:HitMetal,m.pos,limit(-into*.12f,.1f,.6f),25,1.7f);
        }else m.pos=m.pos+step;
        if(fabsf(m.pos.x)>34*extent()||fabsf(m.pos.z-14)>46*extent()||m.pos.y>80){m.live=false;continue;}
        if(m.fuse&&!--m.fuse){
            m.live=false;
            if(!rocket)explode(m.pos,m.kind,m.owner);
        }
    }
}
// Fragmentation: damage falls with distance and stops at cover. No friendly fire in teams.
void Game::explode(Vec at,unsigned kind,int owner){
    unsigned slot=0;
    for(unsigned k=1;k<4;k++)if(blasts[k].age>blasts[slot].age)slot=k;
    blasts[slot]={at,0,kind};
    Vec d=at-eye.pos;
    float away=d.length();
    hear(Boom,at,kind==2?1.1f:1.5f,400,kind==2?1.55f:1.f);
    shake=unsigned(fmaxf(float(shake),(kind==2?14:36)*limit(1-away/40,0,1)));
    if(away<12&&kind!=2)dip+=.03f*(1-away/12);
    bool sided=teams()||triad();
    int camp=side(owner);
    if(kind==2){
        // Flash: blinds whoever has a line to it, worst when looking straight at it.
        if(match())for(int i=0;i<botCount();i++){
            auto& b=bots[i];
            float dist=(b.pos+Vec{0,1.5f,0}-at).length();
            if(b.respawn||dist>15||!arena().clear(at+Vec{0,.2f,0},b.pos+Vec{0,1.5f,0}))continue;
            b.blind=unsigned(fmaxf(float(b.blind),110+160*(1-dist/15)));
            b.enemy=-1;b.focus=0;
            if(owner==playerId&&!(sided&&ally(i))){++hits;marker=10;}
        }
        if(away<20&&arena().clear(at+Vec{0,.2f,0},eye.pos)){
            float look=eye.forward().dot(d*(1/fmaxf(away,.1f)));
            float amount=(1-away/20)*(look>0?70+210*look:55);
            flashed=unsigned(fmaxf(float(flashed),amount));
            play(Ring,{limit(amount/180,.25f,1)});
        }
        return;
    }
    float radius=kind==0?7.f:kind==3?5.5f:7.5f,power=kind==0?165.f:kind==3?115.f:150.f;
    if(!match())return;
    for(int i=0;i<botCount();i++){
        auto& b=bots[i];
        if(b.respawn||(sided&&i!=owner&&side(i)==camp))continue;
        Vec r=b.pos+Vec{0,1,0}-at;
        float dist=r.length();
        if(dist>radius||!arena().clear(at+Vec{0,.3f,0},b.pos+Vec{0,1,0}))continue;
        float hurt=power*powf(1-dist/radius,1.2f)+10;
        b.hp-=int(hurt);b.stagger=22;b.heard=150;b.memory=feet;
        if(kind==3)b.burn=180;
        Vec push=dist>.1f?Vec{r.x/dist,0,r.z/dist}*(1.6f*(1-dist/radius)):Vec{};
        if(roomAt(b.pos+push)&&arena().clear(b.pos+Vec{0,.5f,0},b.pos+push+Vec{0,.5f,0}))b.pos=b.pos+push;
        if(owner==playerId){++hits;marker=14;}
        if(b.hp<=0){
            b.respawn=114;hear(Fall,b.pos,.9f,30);
            if(owner==playerId){++kills;score+=150;frag=64;drop(b.pos,random());}
            else if(owner!=i)++bots[owner].kills;
        }else if(owner==playerId)score+=10;
    }
    // The thrower is not spared, teammates are.
    float self=(eye.pos-Vec{0,.7f,0}-at).length();
    bool friendly=owner!=playerId&&sided&&camp==side(playerId);
    if(!revive&&!friendly&&self<radius&&arena().clear(at+Vec{0,.3f,0},eye.pos)){
        hp-=int(power*powf(1-self/radius,1.2f)+10);
        damage=24;rest=152;bearing=atan2f(at.x-feet.x,at.z-feet.z);play(Hurt);
        if(hp<=0){++deaths;revive=94;flash=marker=0;cook=0;if(owner!=playerId)++bots[owner].kills;}
    }
    if(finished())screen=Screen::Score;
}
// Three magazines in reserve, with a few exceptions for single loads.
unsigned Game::startReserve(unsigned gun){
    constexpr unsigned spare[weaponCount]={90,120,36,24,150,81,15,30,60,45,18,2};
    return spare[gun%weaponCount];
}
void Game::refill(){
    for(unsigned i=0;i<weaponCount;i++){reserve[i]=startReserve(i);stock[i]=weapons[i].capacity;}
}
// A fallen opponent sometimes leaves something behind, for thirty seconds.
void Game::drop(Vec at,unsigned roll){
    unsigned kind=roll%100<52?0:roll%100<80?1:roll%100<92?2:3;
    if(kind==3)return;
    for(auto& p:pickups)if(!p.life&&!p.cache&&!p.wait){p={at,kind,1800,0,false};return;}
}
// Walk over a pickup to take it, if it is of any use.
void Game::gather(){
    for(auto& p:pickups){
        if(p.wait&&!--p.wait)p.life=1;
        if(!p.life)continue;
        if(!p.cache&&!--p.life)continue;
        Vec d=p.pos-feet;
        if(d.x*d.x+d.z*d.z>1.1f||fabsf(feet.y-p.pos.y)>1.2f||revive)continue;
        bool used=false;
        if(p.kind==unsigned(Supply::Ammo)){
            for(unsigned i=0;i<weaponCount;i++){
                unsigned cap=startReserve(i)+startReserve(i)/2;
                unsigned more=i==gun?weapons[i].capacity*2:weapons[i].capacity;
                if(reserve[i]<cap){reserve[i]=reserve[i]+more>cap?cap:reserve[i]+more;used=true;}
            }
            if(grenades[0]<2){++grenades[0];used=true;}
            if(used){play(MagIn,{1,0,.9f});play(Cloth,{1.1f,0,1,1,.05f});play(Lid,{.6f,0,1.1f,1,.12f});}
        }else if(hp<100){
            hp=hp+(p.kind==unsigned(Supply::Bandage)?25:60)>100?100:hp+(p.kind==unsigned(Supply::Bandage)?25:60);
            used=true;
            if(p.kind==unsigned(Supply::Bandage)){play(Cloth,{1.3f,0,1.25f});play(Cloth,{1.1f,0,1.4f,1,.16f});}
            else{play(Lid,{1,0,1.25f});play(Cloth,{1.2f,0,1.1f,1,.1f});play(Shell,{.5f,0,1.4f,1,.25f});}
            rest=0;
        }
        if(!used)continue;
        notice=110;noticeKind=p.kind;
        p.life=0;
        if(p.cache)p.wait=1500;
    }
}
// Ticks of recharge and of effect, in the order of enum Power.
unsigned Game::cooldown(unsigned power){
    constexpr unsigned ticks[powerCount]={240,540,900,780,720};
    return ticks[power%powerCount];
}
unsigned Game::length(unsigned power){
    constexpr unsigned ticks[powerCount]={12,0,270,360,240};
    return ticks[power%powerCount];
}
// Highest top the player can stand on at p, ignoring anything above top.
float Game::floorAt(Vec p,float top) const {
    float y=arena().height(p);
    for(unsigned i=0;i<arena().wallCount;i++){
        const auto& w=arena().walls[i];
        if(w.height>top||w.height<=y)continue;
        if(fabsf(p.x-w.x)<w.w*.5f+.12f&&fabsf(p.z-w.z)<w.d*.5f+.12f)y=w.height;
    }
    return y;
}
// Underside of the roof above p, from the map data (sorting hall, dugouts, buildings).
float Game::ceilingAt(Vec p) const {
    if(review||mode==Mode::Range)return 1e6f;
    return arena().roof(p);
}
// Vault over a low, thin obstacle or climb onto a wider one, facing it.
bool Game::climb(Vec facing){
    auto span=[](float o,float d,float lo,float hi,float& t0,float& t1){
        if(fabsf(d)<1e-5f)return o>lo&&o<hi;
        float a=(lo-o)/d,b=(hi-o)/d;
        if(a>b){float k=a;a=b;b=k;}
        t0=fmaxf(t0,a);t1=fminf(t1,b);
        return t0<=t1;
    };
    const Cover* best=nullptr;
    float nearest=.62f,enter=0,leave=0;
    for(unsigned i=0;i<arena().wallCount;i++){
        const auto& w=arena().walls[i];
        float rise=w.height-feet.y;
        if(rise<.35f||rise>2.7f)continue;
        float t0=-1,t1=4;
        if(!span(feet.x,facing.x,w.x-w.w*.5f-.31f,w.x+w.w*.5f+.31f,t0,t1)||
           !span(feet.z,facing.z,w.z-w.d*.5f-.31f,w.z+w.d*.5f+.31f,t0,t1)||t1<0||t0>nearest)continue;
        float r0=-1,r1=6;
        if(!span(feet.x,facing.x,w.x-w.w*.5f,w.x+w.w*.5f,r0,r1)||!span(feet.z,facing.z,w.z-w.d*.5f,w.z+w.d*.5f,r0,r1))continue;
        best=&w;nearest=fmaxf(t0,0);enter=r0;leave=r1;
    }
    if(!best)return false;
    const auto& w=*best;
    float rise=w.height-feet.y,depth=leave-enter;
    Vec to;
    auto blocked=[&](Vec p,float y){
        if(fabsf(p.x)>32*extent()-.6f||fabsf(p.z-14)>44*extent()-.6f)return true;
        for(unsigned i=0;i<arena().wallCount;i++){
            const auto& o=arena().walls[i];
            if(o.height>y+.05f&&fabsf(p.x-o.x)<o.w*.5f+.3f&&fabsf(p.z-o.z)<o.d*.5f+.3f)return true;
        }
        return false;
    };
    if(rise<=1.2f&&depth<=1.05f){
        to=feet+facing*(leave+.5f);
        to.y=floorAt(to,feet.y+.34f);
        if(to.y>=w.height-.1f||blocked(to,to.y))return false;
        vaultTop=w.height+.12f;vaultTotal=26;
    }else if(depth>=.55f){
        to=feet+facing*(enter+fminf(.5f,depth*.5f));
        to.y=w.height;
        if(blocked(to,to.y))return false;
        vaultTop=w.height+.04f;vaultTotal=rise>2.1f?54:rise>1.3f?40:30;
    }else return false;
    if(to.y+1.8f>ceilingAt(to))return false;
    vaultFrom=feet;vaultTo=to;vault=vaultTotal;
    stance=0;slide=0;sprint=0;burstLeft=0;velocity={};
    play(Gear,{1.25f});play(Cloth,{1.3f,0,.92f});
    play(Sound(Toe0+unsigned(surface(feet))),{1.2f,-.2f,.9f,1,.06f});
    return true;
}
// Onde de choc: knocks back, staggers and hurts opponents within seven metres.
void Game::blast(){
    wave=feet;waveAge=0;shake=28;dip+=.03f;
    play(Slam);play(Sound(Land0+unsigned(surface(feet))),{1.2f,0,.7f});
    hear(HitDirt,feet+Vec{1.5f,0,0},.9f,30,.8f);
    if(!match())return;
    for(int i=0;i<botCount();i++){
        auto& b=bots[i];
        if(b.respawn||ally(i))continue;
        Vec d=b.pos-feet;
        float away=sqrtf(d.x*d.x+d.z*d.z);
        if(away>7||!arena().clear(feet+Vec{0,.9f,0},b.pos+Vec{0,.9f,0}))continue;
        float strength=1-away/7;
        Vec push=away>.1f?Vec{d.x/away,0,d.z/away}*(1.8f*strength+.4f):Vec{};
        if(roomAt(b.pos+push)&&arena().clear(b.pos+Vec{0,.5f,0},b.pos+push+Vec{0,.5f,0}))b.pos=b.pos+push;
        b.stagger=20;b.heard=120;b.memory=feet;
        b.hp-=int(25+65*strength);
        ++hits;marker=14;
        hear(Body,b.pos,.9f,30,.9f);
        if(b.hp<=0){b.respawn=114;++kills;score+=150;frag=64;hear(Fall,b.pos,.9f,30);drop(b.pos,random());}
    }
    if(finished())screen=Screen::Score;
}
void Game::begin(bool inspect,unsigned buttons){
    Game fresh;
    fresh.map=map;fresh.minutes=minutes;fresh.crew=crew;fresh.mode=mode;fresh.difficulty=difficulty;fresh.seed=seed;
    fresh.review=inspect;
    fresh.gun=fresh.review?0:gun;
    fresh.refill();
    fresh.ammo=fresh.stock[fresh.gun];
    play(Bolt,{.8f});
    if(fresh.review)fresh.eye.pitch=-.155f;
    else if(match())fresh.startMatch();
    fresh.record=record;fresh.english=english;fresh.previous=buttons;
    fresh.xp=xp;fresh.loadout[0]=loadout[0];fresh.loadout[1]=loadout[1];fresh.lobbyRow=lobbyRow;
    fresh.screen=Screen::Playing;
    *this=fresh;
}
void Game::update(Pad p,unsigned edge){
    if(++step>=duration()&&!review&&!explore()){screen=Screen::Score;return;}
    if(review){
        if(edge&RS)holster=!holster;
    }else if(match()){
        // Temps mort runs the world at 30 %. Bots are drawn between their last two steps.
        if(on(Power::Stasis))timeCarry+=.3f;else timeCarry=1;
        while(timeCarry>=1&&screen==Screen::Playing){
            timeCarry-=1;
            for(int i=0;i<botCount();i++)bots[i].last=bots[i].pos;
            ai();
        }
        if(revive||screen!=Screen::Playing)return;
    }
    flyMissiles();
    for(auto& t:tracers)if(t.age<99)++t.age;
    for(auto& a:arcs)if(a.age<99)++a.age;
    for(auto& e:embers)if(e.age<30){
        e.pos=e.pos+e.vel*dt;e.vel=e.vel*.955f;e.vel.y+=.5f*dt;++e.age;
        float under=arena().height(e.pos)+.05f;
        if(e.pos.y<under){e.pos.y=under;e.vel.y=0;}
        if(e.age>=30)e.age=99;
    }
    // Burning embers drop from the fireball as it flies.
    for(const auto& m:missiles)if(m.live&&m.kind==3&&step%2==0){
        embers[emberNext]={m.pos,m.vel*.1f+Vec{0,.4f,0},6};
        emberNext=(emberNext+1)%64;
    }
    for(auto& f:puffs)if(f.age<99&&++f.age>=40)f.age=99;
    for(auto& f:shells)if(f.live){
        if(f.delay==70)hear(Whistle,f.at,1.2f,260);
        if(!f.delay--){f.live=false;explode(f.at,0);}
    }
    if(screen!=Screen::Playing)return;
    if(limited())gather();
    if(notice)--notice;
    if(match()&&!review)streaks();
    if(swap)--swap;
    if(grand()&&sky){skyDive(p,edge);return;}
    if(grand()){pickLoot(edge);watchDeaths();if(lootNotice)--lootNotice;}
    for(auto& f:feed)if(f.age<999)++f.age;
    if(elements()&&!review){elementStep();cast(p,edge);}
    else if((edge&(Y|Left|Right))&&!swap&&!review&&(owned&~(1u<<gun)&((1u<<weaponCount)-1))){
        stock[gun]=ammo;
        do gun=(gun+((edge&Left)?weaponCount-1:1))%weaponCount;while(!(owned&(1u<<gun)));
        ammo=stock[gun];
        play(Cloth,{1.3f});play(Swap,{1,0,looks[gun].heavy,1,.07f});
        swap=17;reload=flash=burstLeft=casing=delay=0;heat=0;
    }
    const auto& w=weapons[gun];
    const Look& look=looks[gun];
    bool pumped=look.action==Action::Pump;
    for(auto& t:down)if(t)--t;
    if(flash)--flash;
    if(marker)--marker;
    if(delay)--delay;
    if(casing)--casing;
    if(pumped){
        if(delay==39)play(PumpRack);
        if(delay==29)casing=18;
    }else if(look.action==Action::Bolt&&delay){
        // Lift, pull back, the case flies, push, lock.
        if(delay==w.interval-18)play(Bolt,{1.1f,.15f,.82f});
        if(delay==w.interval-26)casing=18;
        if(delay==w.interval-36)play(Bolt,{.9f,.15f,.95f});
    }
    if(casing==17){
        // Brass reaches the ground about half a second after ejection.
        bool hard=surface(feet)==Surface::Concrete||surface(feet)==Surface::Wood;
        float late=.36f-.12f*crouch;
        if(pumped)play(Hull,{hard?1.f:.45f,.35f,1,hard?1.f:.4f,late});
        else play(hard?Brass:BrassSoft,{1,.35f,look.brass,1,late});
    }
    if(pumped&&reload&&ammo&&p.rt>45)reload=0;
    bool spare=!limited()||reserve[gun]>0;
    if(reload&&!--reload){
        if(!pumped){
            unsigned want=w.capacity+(w.chamber&&ammo?1:0),need=want-ammo;
            if(limited()){if(need>reserve[gun])need=reserve[gun];reserve[gun]-=need;}
            ammo+=need;
        }else{
            ++ammo;
            if(limited())--reserve[gun];
            if(ammo<w.capacity&&p.rt<=45&&(!limited()||reserve[gun]))reload=reloadTotal=w.reload;
        }
    }
    if(!elements()&&!swap&&!reload&&spare&&ammo<w.capacity&&(!pumped||!delay)&&((edge&X)||(!ammo&&!delay))){
        burstLeft=0;reload=reloadTotal=w.reload+(ammo?0:w.empty);
    }
    if(reload)reloadSounds();
    bool pull=p.rt>45;
    if(pull&&!held&&!ammo&&!holster&&!swap)play(Dry);
    held=pull;
    bool raise=p.lt>45&&!reload&&!swap&&!holster;
    if(raise!=aiming)play(Cloth,{raise?.8f:.5f});
    aiming=raise;
    ads=approach(ads,raise?1:0,w.handling);
    if(++quiet>w.interval+5)heat=fmaxf(0,heat-.35f);
    eye.yaw+=axis(p.rx)*dt*3*(1-.6f*ads);
    eye.pitch=limit(eye.pitch+axis(p.ry)*dt*2*(1-.6f*ads),-1.3f,1.3f);
    float s=sinf(eye.yaw),c=cosf(eye.yaw);
    Vec path{axis(p.lx),0,axis(p.ly)};
    // Shooting or aiming brings the weapon back up and ends the sprint.
    // Six seconds of sprint, then a jog until the lungs give some back.
    bool run=path.z>.5f&&(p.buttons&LS)&&ads<.1f&&!pull&&!burstLeft&&!vault&&!spent;
    if(run){if(stamina&&!--stamina){spent=1;play(Breath,{.9f});}}
    else if(stamina<360)stamina+=stamina%2?1:2;
    if(spent&&stamina>=150)spent=0;
    if(run&&stance){stance=0;standPending=false;}
    sprint=approach(sprint,run&&!reload?1:0,run?.09f:.15f);
    // B: a tap toggles crouch and it stays, holding goes prone, at a sprint it slides.
    bool hold=p.buttons&B;
    if(edge&B){
        holdB=0;standPending=false;
        if(run&&grounded&&!vault){
            slide=27;play(Sound(Slide0+unsigned(surface(feet))));play(Gear,{1.2f});
        }else{
            play(Cloth,{.9f,0,.86f});
            if(!stance)stance=1;else standPending=true;
        }
    }
    if(hold){
        if(++holdB==24&&grounded&&!slide&&!vault&&stance!=2){
            stance=2;standPending=false;dip+=.025f;
            play(Gear,{1.1f,0,.86f});play(Cloth,{1.2f,0,.78f,1,.06f});
        }
    }else{
        if(standPending&&holdB<24)stance=stance==2?1:0;
        standPending=false;holdB=0;
    }
    if(slide&&!--slide&&!stance&&hold)stance=1;
    crouch=approach(crouch,stance||slide?1:0,.12f);
    lying=approach(lying,stance==2?1:0,.055f);
    float speed=slide?4+slide*.11f:stance==2?.8f:crouch>.1f?1.6f:run?6:4-2.4f*ads;
    Vec wish=Vec{path.x*c+path.z*s,0,path.z*c-path.x*s}*(speed*mobility()/fmaxf(1,path.length()));
    // Full grip on the ground, the momentum of the take-off in the air.
    float grip=grounded?.58f:.10f;
    velocity.x=approach(velocity.x,wish.x,grip);
    velocity.z=approach(velocity.z,wish.z,grip);
    Vec facing{s,0,c};
    if(powers()&&!review){
        for(unsigned k=0;k<2;k++)if(recharge[k]&&!--recharge[k])play(Ready);
        for(auto& a:active)if(a)--a;
        for(unsigned k=0;k<2;k++)if(edge&(k?RB:LB)){
            unsigned power=loadout[k];
            if(recharge[k]||vault){play(Dry,{.5f,0,.7f});continue;}
            recharge[k]=cooldown(power)+length(power);
            switch(Power(power)){
                case Power::Rush:{
                    float n=hypotf(wish.x,wish.z);
                    rushDir=n>.3f?Vec{wish.x/n,0,wish.z/n}:facing;
                    rush=12;slide=0;stance=0;
                    play(Dash);play(Gear,{1.3f,0,1.1f});
                    break;
                }
                case Power::Wave:
                    if(grounded)blast();
                    else{slamming=1;velocity.x*=.25f;velocity.z*=.25f;velocity.y=-17;play(Dash,{.7f,0,.72f});}
                    break;
                case Power::Stasis:active[power]=length(power);play(Warp);break;
                case Power::Heat:active[power]=length(power);play(Thermal);break;
                case Power::Guard:active[power]=length(power);play(Shield);break;
            }
        }
    }
    // Grenades: Up for a frag, cooked as long as it is held; Down for a flash.
    if(throwing)--throwing;
    if(flashed)--flashed;
    // Holding breath on a scope: four seconds, then a winded spell.
    if(ads>.9f&&weapons[gun].zoom>=.45f&&(p.buttons&LS)&&!winded){if(++breath>=240){winded=150;breath=0;play(Cloth,{.5f,0,.7f});}}
    else{if(breath)breath=breath>3?breath-3:0;if(winded)--winded;}
    if(cook){
        ++cook;
        if(!(p.buttons&(cookKind?Down:Up))||(cookKind==0&&cook>=210))throwGrenade();
    }else if(!review&&mode!=Mode::Range&&!vault&&!swap&&!reload&&!throwing){
        if((edge&Up)&&grenades[0]){cook=1;cookKind=0;play(Pin);}
        else if((edge&Down)&&grenades[1]){cook=1;cookKind=1;play(Pin,{1,0,1.12f});}
    }
    if((edge&A)&&!vault){
        if(grounded){
            if(stance==2)stance=1;
            else if(!(path.z>.3f&&climb(facing))){
                stance=0;slide=0;
                velocity.y=4.4f;
                play(Sound(Toe0+unsigned(surface(feet))),{1.3f,0,.94f});play(Gear,{1.1f});
            }
        }else if(powers()&&!review&&!boosted&&!slamming){
            // Exosuit second jump of the Pouvoirs mode.
            boosted=true;velocity.y=5.1f;
            velocity.x+=wish.x*.35f;velocity.z+=wish.z*.35f;
            play(Thrust);play(Gear,{.8f,0,1.1f});
        }
    }
    if(rush){
        velocity.x=rushDir.x*34;velocity.z=rushDir.z*34;
        if(velocity.y<0)velocity.y=0;
        if(!--rush){velocity.x*=.3f;velocity.z*=.3f;}
    }
    if(waveAge<99)++waveAge;
    if(shake)--shake;
    fovKick=approach(fovKick,rush?.22f:slamming?.1f:on(Power::Stasis)?-.05f:0,rush?.05f:.012f);
    Vec old=feet;
    if(vault){
        // Hands on the edge, body up, then over or onto the top.
        float t=1-float(--vault)/vaultTotal;
        float flat,y;
        if(vaultTo.y>vaultFrom.y+.2f){
            float up=limit(t/.6f,0,1),across=limit((t-.32f)/.68f,0,1);
            y=vaultFrom.y+(vaultTop-vaultFrom.y)*up*up*(3-2*up);
            flat=across*across*(3-2*across);
        }else{
            y=vaultFrom.y+(vaultTop-vaultFrom.y)*sinf(3.14159265f*t)+(vaultTo.y-vaultFrom.y)*t;
            flat=t*t*(3-2*t);
        }
        feet=vaultFrom+(vaultTo-vaultFrom)*flat;
        feet.y=y;
        velocity={};
        if(vault==vaultTotal/2)play(Sound(Toe0+unsigned(surface(feet))),{1.1f,.2f,1.05f});
        if(!vault){
            feet=vaultTo;grounded=true;
            velocity=facing*2.2f;
            play(Sound(Land0+unsigned(surface(feet))),{.55f});play(Gear,{1,0,1,1,.02f});
            dip+=.012f;
        }
    }else{
        velocity.y-=dt*10.2f;
        if(slamming)velocity.y=fminf(velocity.y,-17.f);
        feet=feet+velocity*dt;
        feet.x=limit(feet.x,-32*extent()+.6f,32*extent()-.6f);
        feet.z=limit(feet.z,14-44*extent()+.6f,14+44*extent()-.6f);
        auto collide=[&](Cover w){
            // Tops can be stood on, kerbs and low steps are walked over.
            if(feet.y>=w.height-.02f||(grounded&&w.height-feet.y<=.34f))return;
            float x=feet.x-w.x,z=feet.z-w.z;
            float a=w.w*.5f+.31f,b=w.d*.5f+.31f;
            if(fabsf(x)>=a||fabsf(z)>=b)return;
            if(a-fabsf(x)<b-fabsf(z)){feet.x=w.x+copysignf(a,x);velocity.x=0;}
            else{feet.z=w.z+copysignf(b,z);velocity.z=0;}
        };
        for(unsigned i=0;i<arena().wallCount;i++)collide(arena().walls[i]);
        if(!shore(feet)){feet.x=old.x;feet.z=old.z;velocity.x=velocity.z=0;}
        if(review){
            feet.x=limit(feet.x,-10,10);
            feet.z=limit(feet.z,-4,16);
            collide({0,4,.74f,.85f,2});
        }else if(mode==Mode::Range)for(int i=0;i<count;i++){
            Vec t=target(i).center;
            collide({t.x,t.z,.62f,.32f,2});
        }
        float roof=ceilingAt(feet)-1.8f;
        if(feet.y>roof){
            // Head against a beam: the climb stops there.
            if(velocity.y>1)play(Gear,{.9f,0,.8f});
            feet.y=fmaxf(roof,old.y<roof?roof:old.y);
            if(velocity.y>0)velocity.y=0;
        }
        float floor=review||mode==Mode::Range?0:floorAt(feet,fmaxf(old.y,feet.y)+(grounded?.34f:.02f));
        // Down a slope the feet keep to the ground instead of hopping.
        if(arena().columns&&grounded&&velocity.y<=0&&feet.y>floor&&feet.y-floor<.35f)feet.y=floor;
        if(feet.y<=floor){
            if(!grounded){
                float fall=-velocity.y;
                play(Sound(Land0+unsigned(surface(feet))),{limit(fall*.23f,.25f,1.1f)});
                play(Gear,{1.2f,0,1,1,.03f});
                dip+=limit(fall*.006f,0,slamming?.06f:.03f);stride=.3f;
                // A long drop bends the knees for longer.
                if(fall>7.5f&&!slamming){dip+=.02f;play(Body,{.5f,0,.8f});}
                // Above four metres the legs pay for it.
                if(fall>9&&!slamming&&match()&&!revive){
                    hp-=int((fall-9)*12);damage=16;rest=152;play(Hurt,{.8f});
                    if(hp<=0){++deaths;revive=94;flash=marker=0;}
                }
                boosted=false;
                if(slamming){slamming=0;blast();}
            }
            feet.y=floor;velocity.y=0;grounded=true;
        }else grounded=false;
    }
    float lean=rush?-.07f*(rushDir.x*c-rushDir.z*s):vault?.035f*sinf(3.14159265f*float(vault)/vaultTotal):
        slide?-.045f:grounded?0:-.04f*path.x;
    eye.roll=approach(eye.roll,lean,.006f);
    float travel=hypotf(feet.x-old.x,feet.z-old.z);
    if(grounded&&!vault){
        walk+=travel*3.4f;stride+=travel;
        // Pace grows with speed: short steps when crouched, long ones at a run.
        float now=hypotf(velocity.x,velocity.z),pace=.62f+.165f*limit(now,0,6);
        if(stride>pace&&!slide){
            stride=0;
            footstep(limit((now-.9f)/5.1f,0,1)*(crouch>.5f?.35f:1));
        }
    }
    // Feed the climb over a few ticks, then give part of it back at rest.
    float up=climbLeft*.34f,across=pullLeft*.34f;
    climbLeft-=up;pullLeft-=across;rise=fminf(rise+up,.16f);
    if(quiet>9&&rise>0){float back=fminf(rise,.0005f+rise*.07f);rise-=back;up-=back*.45f;}
    if(fabsf(p.ry)>9000)rise=0;
    // A heavy scoped rifle breathes with its owner.
    float sway=ads*(.10f+w.zoom*w.zoom)*(1-.55f*crouch)*.0011f;
    eye.pitch=limit(eye.pitch+up+sway*cosf(step*.031f)*.8f,-1.3f,1.3f);
    eye.yaw+=across+sway*sinf(step*.019f);
    spring+=dt*(-550*kick-34*spring);
    float prev=kick;
    kick+=spring*dt;
    eye.pitch=limit(eye.pitch+kick-prev,-1.3f,1.3f);
    dip*=.86f;
    // The weapon trails the view, then catches up.
    float turned=eye.yaw-heading,tipped=eye.pitch-tilt;
    heading=eye.yaw;tilt=eye.pitch;
    lagX=limit(lagX*.80f+limit(turned,-.08f,.08f)*.22f,-.045f,.045f);
    lagY=limit(lagY*.80f+limit(tipped-(kick-prev)-up,-.08f,.08f)*.20f,-.035f,.035f);
    // Body folded low while vaulting, so the head clears window heads and rails.
    float duck=vault?.95f*sinf(3.14159265f*(1-float(vault)/vaultTotal)):0;
    eye.pos=feet+Vec{0,1.7f-.61f*crouch-.67f*lying-dip-duck+.018f*sinf(walk*2)*(1-ads)*(1-lying),0};
    if(!elements()&&(pull||burstLeft)&&!holster&&!swap&&!delay&&!reload&&ammo&&sprint<.3f&&!vault&&!rush&&!cook&&!throwing){
        if(!burstLeft)burstLeft=w.burst;
        --burstLeft;
        shoot();
        if(!ammo)burstLeft=0;
        if(w.burst>1&&!burstLeft)delay+=10;
        if(match()&&finished())screen=Screen::Score;
    }
}
void Game::draw(Text text) const {
    scene.draws=scene.submitted=0;
    // Orthographic overlay at Z=0, issued before SDK glyphs switch the pipeline.
    constexpr Vec paper{.955f,.958f,.908f},gold{1,.656f,.214f},base{.057f,.079f,.092f};
    auto rect=[](float x,float y,float w,float h,Vec color,unsigned model=9){
        Matrix m=move({x/640-1,1-y/360,0});
        m.m[0]=w/640;m.m[5]=-h/360;
        scene.show(model,m,color,0);
    };
    auto digits=[&](unsigned value,int n,float x,float y,float size,Vec color){
        for(int i=n-1;i>=0;i--){
            rect(x+i*18*size,y,14*size,25*size,color,10+value%10);
            value/=10;
        }
    };
    auto markers=[&](float x,float y,float scale){
        if(control()&&!review)for(auto& post:posts){
            Vec p=arena().node(post.cell);
            float X=x+scale*p.x,Y=y-scale*p.z;
            rect(X-5,Y-5,10,10,base);
            rect(X-4,Y-4,8,8,post.tint());
        }
        if(!royale()||review)return;
        for(int k=0;k<5;k++)if(!(collected&(1u<<k))){
            float X=x+scale*supplies[k].x,Y=y-scale*supplies[k].z;
            Vec mint{.37f,1,.71f};
            rect(X-1,Y-4,2,8,mint);
            rect(X-4,Y-1,8,2,mint);
        }
        for(int i=0;i<88;i++){
            float a=i*.07139983f;
            float dx=center.x+radius()*sinf(a),dz=center.z+radius()*cosf(a);
            if(fabsf(dx)<32*extent()&&fabsf(dz-14)<44*extent())
                rect(x+scale*dx-1.5f,y-scale*dz-1.5f,3,3,{1,.35f,.08f});
        }
        rect(x+scale*center.x-2,y-scale*center.z-2,5,5,gold);
    };
    constexpr uint32_t amber=0xffffbd53,white=0xfff4f4eb,ink=0xff11191e;
    auto label=[&](int x,int y,int size,unsigned color,const char* s){
        text(x+2,y+2,size,ink,s);text(x,y,size,color,s);
    };
    const char* const powerNames[]={"RUÉE","ONDE DE CHOC","TEMPS MORT","THERMIQUE","BOUCLIER",
                                    "RUSH","SHOCKWAVE","STASIS","THERMAL","SHIELD"};
    auto scaled=[](Matrix m,float k){for(int i=0;i<12;i++)m.m[i]*=k;return m;};
    // A soft additive sprite facing the camera: fire, sparks and the light they throw.
    if(screen==Screen::Lobby){drawLobby(text);return;}
    bool active=screen==Screen::Playing;
    Camera camera=eye;
    bool title=screen==Screen::Title;
    if(title&&polar())camera={{-1,1.67f,-4},-.87f,.225f};
    else if(title&&trenches())camera={{-.5f,1.67f,-3.6f},-.24f,.045f};
    else if(title&&town())camera={{4,1.7f,-2},-.35f,.06f};
    else if(title)camera={{1.21f,1.52f,2.43f},-1.10f,-.19f};
    else if(title&&island())camera={{-6,1.7f,-8},.2f,.05f};
    if(title)camera.roll=0;
    else if(grand()&&sky==1){
        // In the plane: a chase view behind and above it, free to look around.
        camera.pos=planeAt()-eye.forward()*34+Vec{0,6,0};
    }
    else if(active&&!sky){Vec drift=sway();camera.yaw+=drift.x;camera.pitch+=drift.y;}
    else if(active&&shake){
        float k=shake*.0012f;
        camera.pitch+=k*sinf(step*1.93f);camera.yaw+=k*.8f*sinf(step*2.71f);
    }
    const auto& w=weapons[gun];
    float fov=title?.78f:1.05f-w.zoom*ads+fovKick*(1-ads);
    // The island is seen from the plane: a far plane that reaches across it.
    Matrix vp=camera.view(fov,false,island()&&!title?(camera.pos.y>26?6000.f:520.f):300.f);
    auto flare=[&](Vec at,float size,Vec gain,float spin,bool dark=false){
        scene.glow(scaled(vp*move(at)*turn(camera.yaw,camera.pitch,camera.roll+spin),size),gain,dark);
    };
    Vec light=active?Vec{.94f,.953f,.99f}:Vec{.365f,.435f,.485f};
    // Thermal sight darkens and cools the scenery, Temps mort drains its warmth.
    if(active&&on(Power::Heat))light={.30f,.40f,.56f};
    else if(active&&on(Power::Stasis))light={.70f,.84f,1.08f};
    for(const auto& a:arcs)if(active&&a.age<3)light=light+Vec{.1f,.14f,.28f}*(1-a.age/3.f);
    if(active&&flashed){
        float k=limit(flashed/110.f,0,1);
        light=light*(1+2.2f*k)+Vec{1.4f,1.4f,1.4f}*k;
    }
    for(const auto& b:blasts)if(active&&b.age<6){
        float near=limit(1-(b.at-eye.pos).length()/45,0,1)*(1-b.age/6.f);
        light=light+Vec{.55f,.35f,.12f}*near;
    }
    if(polar()){
        scene.show(61,camera.view(fov,true),light,0);
        scene.show(60,vp,light,.006f,true);
        if(active)for(int i=0;i<4;i++){
            float phase=fmodf(step/60.f+i*1.5f,6.f);
            scene.show(64,vp*move({eye.pos.x+phase-3,9-3*phase,eye.pos.z+phase*.47f}),{1.22f,1.3f,1.36f},0);
        }
    }else if(trenches()){
        scene.show(51,camera.view(fov,true),light,0);
        scene.show(50,vp,light,.012f,true);
        if(active){
            float t=step/60.f;
            for(int i=0;i<2;i++){
                float phase=fmodf(t+i*6,12);
                scene.show(53,vp*move({eye.pos.x+phase-6,5-.66f*phase,eye.pos.z+phase*.38f}),light);
            }
        }
    }else if(island()){
        // Late afternoon over the island: warm light, a long haze that swallows the horizon.
        Vec sun{light.x*1.04f,light.y*.98f,light.z*.9f};
        // The sky sits at the very back of the depth range, behind the sea 6 km away:
        // a dome of colours that meets the haze at the horizon, the sun, the clouds.
        Matrix dome=camera.view(fov,true)*Matrix{{200,0,0,0, 0,200,0,0, 0,0,200,0, 0,0,0,1}};
        auto back=[](Matrix m,float d){for(int k=0;k<4;k++)m.m[4*k+2]=d*m.m[4*k+3];return m;};
        scene.show(121,back(dome,.99999f),{1,1,1},0);
        Vec toSun=Vec{.63f,.56f,.54f}*(1/sqrtf(.63f*.63f+.56f*.56f+.54f*.54f));
        scene.glow(back(dome*turn(step*.00004f),.99998f),{.42f,.4f,.38f},false,122);
        Matrix disc=camera.view(fov,true)*move(toSun*150)*turn(camera.yaw,camera.pitch,camera.roll);
        for(int k=0;k<3;k++){disc.m[k]*=9;disc.m[4+k]*=9;disc.m[8+k]*=9;}
        scene.glow(back(disc,.99997f),{1,.86f,.62f});
        for(int k=0;k<3;k++){disc.m[k]*=5;disc.m[4+k]*=5;disc.m[8+k]*=5;}
        scene.glow(back(disc,.99997f),{.2f,.12f,.06f});
        // Looking toward the sun: a soft glare and the reflections of the lens across the frame,
        // only when nothing stands between the eye and the sun.
        {
            Vec f=camera.forward(),r{cosf(camera.yaw),0,-sinf(camera.yaw)};
            Vec u{-sinf(camera.pitch)*sinf(camera.yaw),cosf(camera.pitch),-sinf(camera.pitch)*cosf(camera.yaw)};
            float sz=toSun.dot(f);
            if(sz>.55f&&arena().clear(camera.pos,camera.pos+toSun*120)){
                float sx=toSun.dot(r)/sz,sy=toSun.dot(u)/sz,k=(sz-.55f)/.45f;
                Matrix lensM=lens(fov);
                constexpr float along[6]={1,.55f,.2f,-.25f,-.6f,-1.1f},size[6]={.9f,.12f,.06f,.18f,.09f,.3f};
                constexpr Vec tint[6]={{.5f,.38f,.22f},{.18f,.14f,.08f},{.12f,.16f,.2f},{.1f,.14f,.08f},{.16f,.1f,.14f},{.08f,.1f,.14f}};
                for(int i=0;i<6;i++){
                    Matrix m=lensM*move({sx*along[i],sy*along[i],1});
                    for(int c=0;c<3;c++){m.m[c]*=size[i];m.m[4+c]*=size[i];m.m[8+c]*=size[i];}
                    scene.glow(m,tint[i]*(k*k));
                }
            }
        }
        // Foam: a surge runs up the sand every eight seconds and sinks back.
        for(int k=0;k<2;k++){
            float t=fmodf(step/480.f+k*.5f,1.f),surge=sinf(t*3.14159f);
            float grow=1-.0065f*surge;
            Matrix m=vp*move({0,0,14})*Matrix{{grow,0,0,0, 0,1,0,0, 0,0,grow,0, 0,0,0,1}}*move({0,0,-14});
            scene.glow(m,Vec{.55f,.6f,.6f}*(surge*(1-t)*1.4f),false,125);
        }
        // Gulls gliding over the nearest beach.
        {
            float bearing=atan2f(camera.pos.x,camera.pos.z-14);
            for(int k=0;k<7;k++){
                float t=bearing+(k-3)*.05f,e=1+.10f*sinf(3*t+.7f)+.07f*sinf(5*t+2.1f)+.04f*sinf(8*t+.3f);
                Vec c{228*e*sinf(t),18+5.f*(k%4),14+312*e*cosf(t)};
                float r=14+3.f*k,a=step*(.004f+.0007f*k)*(k%2?1:-1)+k*.9f;
                Vec at=c+Vec{r*cosf(a),1.5f*sinf(step*.01f+k),r*sinf(a)};
                if((at-camera.pos).length()>220)continue;
                float heading=atan2f(-sinf(a),cosf(a))*(k%2?1.f:-1.f);
                scene.show(123,vp*move(at)*turn(heading+(k%2?0:3.14159f),.05f*sinf(step*.03f+k),(k%2?-.25f:.25f)),light*1.05f,-.0032f);
            }
        }
        float drift=fmodf(step*.006f,14.f);
        float haze=camera.pos.y>26?-.0016f:-.0032f;
        scene.show(115,vp*move({drift,0,drift*.4f}),sun,haze);
        if(camera.pos.y>26)scene.show(119,vp,sun,haze,true);
        else scene.show(113,vp,sun,-.0042f,true);
    }else if(town()){
        // A rainy morning over the old harbour: grey sky, wet and darker streets, haze.
        scene.show(0,camera.view(fov,true),Vec{light.x*.62f,light.y*.68f,light.z*.78f},0);
        scene.show(100,vp,Vec{light.x*.82f,light.y*.86f,light.z*.94f},.008f,true);
    }else{
        scene.show(0,camera.view(fov,true),light,0);
        scene.show(1,vp,light,.010f,true);
    }
    if(!title&&control()&&!review){
        for(auto& post:posts){
            Vec pos=arena().node(post.cell);
            Matrix base=vp*move(pos);
            scene.show(65,base,post.tint(),.002f);
            float dx=pos.x-camera.pos.x,dz=pos.z-camera.pos.z;
            if(dx*dx+dz*dz>1.0f)scene.show(66,base,post.tint(),.002f);
        }
    }
    if(!title&&grand()){
        // The storm: a violet curtain on the circle, glowing at its foot and fading upward.
        Matrix wall=vp*move({center.x,-2,center.z});
        for(int k=0;k<3;k++){wall.m[k]*=ring;wall.m[8+k]*=ring;wall.m[4+k]*=140;}
        scene.glow(wall,Vec{.5f,.16f,.8f}*(.75f+.08f*sinf(step*.05f)),false,116);
        if(sky==1)scene.show(117,vp*move(planeAt())*turn(atan2f(-planeDir.x,-planeDir.z)),light*1.1f,-.0032f);
        if(sky==3){
            // The lines meet above and behind the head, so they frame the view instead of crossing it.
            Vec behind{-sinf(eye.yaw)*.45f,0,-cosf(eye.yaw)*.45f};
            scene.show(118,vp*move(feet+behind+Vec{0,2.05f,0})*turn(eye.yaw)*turn(0,0,eye.roll*2),light*1.15f,0);
        }
        // Loot: the weapon turning above the floor, a beam in the colour of its rarity.
        constexpr Vec hue[5]={{.55f,.55f,.55f},{.25f,.85f,.3f},{.25f,.55f,1},{.7f,.3f,1},{1,.66f,.18f}};
        // A weapon model is 5 000 to 17 000 triangles: only the two nearest, within 15 m.
        int nearest[2]={-1,-1};float gap[2]={15,15};
        for(int i=0;i<96;i++){
            if(!loot[i].live)continue;
            float far=(loot[i].pos-camera.pos).length();
            if(far<gap[0]){gap[1]=gap[0];nearest[1]=nearest[0];gap[0]=far;nearest[0]=i;}
            else if(far<gap[1]){gap[1]=far;nearest[1]=i;}
        }
        for(int i=0;i<96;i++){
            const auto& k=loot[i];
            if(!k.live)continue;
            Vec d=k.pos-camera.pos;float far=d.length();
            if(far>110||d.dot(camera.forward())<-2)continue;
            if(i==nearest[0]||i==nearest[1]){
                const Look& look=looks[k.gun];
                Matrix m=vp*move(k.pos+Vec{0,.55f+.06f*sinf(step*.05f+k.pos.x),0})*turn(step*.02f+k.pos.z)*move({0,0,look.back});
                scene.show(look.body,m,light*1.15f,0);
                if(k.gun<6)scene.show(24,m,light,0);
                scene.show(look.part,m,light*1.1f,0);
            }
            Matrix beam=scaled(vp*move(k.pos+Vec{0,1.6f,0})*turn(camera.yaw),1.f);
            beam.m[0]*=.35f;beam.m[1]*=.35f;beam.m[2]*=.35f;beam.m[4]*=3.4f;beam.m[5]*=3.4f;beam.m[6]*=3.4f;
            scene.glow(beam,hue[k.tier]*(.35f+.04f*k.tier));
            flare(k.pos+Vec{0,.08f,0},1.2f,hue[k.tier]*.3f,step*.01f);
        }
    }
    if(!title&&royale()&&!review){
        for(int k=0;k<5;k++)if(!(collected&(1u<<k)))scene.show(56,vp*move(supplies[k]),light);
        if(!grand())for(int i=0;i<60;i++){
            float a=i*.104719755f;
            Vec p=center+Vec{radius()*sinf(a),0,radius()*cosf(a)};
            if(fabsf(p.x)<32*extent()&&fabsf(p.z-14)<44*extent())scene.show(52,vp*move(p),{1.3f,.87f,.95f},0);
        }
    }
    if(title){
        if(row==1){
            const Look& look=looks[gun];
            float distance=look.distance;
            auto preview=lens(.78f)*move({.376f*distance,.092f,distance})*turn(-1.58f,-.08f,-.09f)*
                         move({0,0,look.back});
            scene.show(look.body,preview,{1.34f,1.31f,1.28f},0);
            if(gun<6)scene.show(24,preview,{1.14f,1.16f,1.18f},0);
            scene.show(look.part,preview,{1.23f,1.20f,1.18f},0);
        }else if(!mapIndex())scene.show(40,vp,{1.27f,1.25f,1.21f});
    }else if(review){
        scene.show(45,vp,light);
        scene.show(41,vp,light);
        scene.show(40,vp,light);
    }else if(match()){
        if(screen!=Screen::Title){
            showRivals(vp,light);
            if(active&&on(Power::Heat))showRivals(vp,light,true);
        }
    }else if(mode==Mode::Range)for(int i=0;i<count;i++){
        Vec center=target(i).center;
        Matrix base=vp*move(center);
        scene.show(6,base,light);
        float tilt=down[i]?limit(fminf(float(130-down[i]),float(down[i]))*.12f,0,1.52f):0;
        scene.show(7,base*move({0,.86f,0})*turn(0,tilt)*move({0,-.86f,0}),light);
    }
    if(active&&flash)scene.show(8,vp*move(spark),{2,1.5f,1},0);
    if(!title&&limited())for(const auto& k:pickups)if(k.life){
        // Turning slowly a hand above the ground, blinking before a drop expires.
        if(!k.cache&&k.life<180&&(k.life/8)%2)continue;
        float spin=step*.025f+k.pos.x,bob=.06f+.035f*sinf(step*.06f+k.pos.z);
        Matrix m=vp*move(k.pos+Vec{0,bob,0})*turn(spin);
        scene.show(k.kind==0?78:k.kind==1?86:79,scaled(m,1.7f),light*1.2f,0);
    }
    if(!title)for(unsigned k=0;k<40;k++){
        Vec h=holes[k];
        if(h.x==0&&h.y==0&&h.z==0)continue;
        float dx=h.x-eye.pos.x,dz=h.z-eye.pos.z;
        if(dx*dx+dz*dz>900)continue;
        constexpr float yaws[]={1.5707963f,-1.5707963f,0,3.14159265f,0};
        unsigned f=holeFace[k];
        Matrix m=vp*move(h)*(f==4?turn(k*.7f,1.5707963f):turn(yaws[f],0,k*.9f));
        scene.show(95,m,light,0);
    }
    // Dust from the impacts: a quick spark, then a puff that drifts out and settles.
    if(!title)for(const auto& f:puffs){
        if(f.age>=40)continue;
        float t=f.age/40.f;
        Vec at=f.at+f.out*(.35f*sqrtf(t))+Vec{0,.25f*t,0};
        if(f.age<3)flare(f.at,.18f,Vec{.9f,.7f,.4f}*(1-f.age/3.f),f.age*1.3f);
        // Lit dust: a little light added, so the puff reads on dark asphalt as on concrete.
        flare(at,.25f+.9f*sqrtf(t),Vec{.2f,.185f,.16f}*(1-t)*(1-t),f.age*.04f+at.x);
    }
    for(unsigned k=0;k<64;k++){
        const auto& e=embers[k];
        if(!active||e.age>=30)continue;
        // Flame: many small tongues, saturated so they read as light rather than solid,
        // white-yellow at the palm, orange, then red embers and a little smoke.
        // Each tongue is a soft additive sprite: blue-white at the palm, yellow, orange,
        // then a dull red that fades into a thin grey smoke.
        float a=e.age/30.f,size=(.12f+.75f*sqrtf(a))*(.75f+.5f*float((k*37)%10)/10);
        Vec wobble{.08f*sinf(e.age*.9f+k),.06f*sinf(e.age*1.3f+k*.7f)+.25f*a*a,.08f*cosf(e.age*.8f+k)};
        float spin=k*1.7f+e.age*.06f*(k&1?1:-1);
        if(a<.08f)flare(e.pos+wobble*a,size*.7f,Vec{.35f,.42f,.65f},spin);
        else if(a<.8f){
            float heat=1-a;
            Vec hot=Vec{1.f,.5f+.4f*heat*heat,.1f+.3f*heat*heat*heat}*(.27f*heat+.07f);
            flare(e.pos+wobble*a,size,hot,spin);
        }else flare(e.pos+wobble*a,size*1.1f,Vec{.16f,.17f,.18f}*(1.f-a)*5,spin,true);
    }
    for(const auto& a:arcs)if(active&&a.age<7){
        // Lightning: a jagged line of seven legs that changes shape every tick.
        Vec d=a.to-a.from;
        float len=d.length();
        if(len<.5f)continue;
        Vec prev=a.from;
        for(int k=1;k<=7;k++){
            float t=k/7.f;
            unsigned h=unsigned(k*2654435761u+step*40503u+a.age*97u);
            Vec jitter=k==7?Vec{}:Vec{float(int(h%200)-100)*.004f*len*.1f,float(int((h>>8)%200)-100)*.004f*len*.1f,float(int((h>>16)%200)-100)*.004f*len*.1f};
            Vec next=a.from+d*t+jitter;
            Vec seg=next-prev;
            float l=seg.length();
            Vec dir=seg*(1/fmaxf(l,.01f));
            Matrix m=vp*move(prev)*turn(atan2f(dir.x,dir.z),asinf(limit(dir.y,-1,1)));
            for(int i=0;i<4;i++){m.m[8+i]*=l;m.m[i]*=1.1f;m.m[4+i]*=1.1f;}
            scene.show(103,m,Vec{.7f,.9f,2.6f}*(1.3f-a.age/7.f),0);
            prev=next;
        }
        float fade=1-a.age/7.f;
        flare(a.to,1.4f*fade+.3f,Vec{.35f,.5f,1}*fade,step*.7f);
        flare(a.from+d*(.5f/len),.5f,Vec{.4f,.55f,1}*fade,-step*.5f);
    }
    for(const auto& t:tracers)if(active&&t.age<8){
        // A four-metre streak running down the path at about 900 m/s.
        Vec d=t.to-t.from;
        float len=d.length();
        if(len<1)continue;
        float at=t.age*15.f;
        if(at>len)continue;
        Vec dir=d*(1/len);
        Matrix m=vp*move(t.from+dir*at)*turn(atan2f(dir.x,dir.z),asinf(limit(dir.y,-1,1)));
        float l=fminf(4,len-at);
        if(t.kind==1){
            // An enemy's fire bolt: a ball of flame instead of a streak.
            Vec ball=t.from+dir*fminf(at,len);
            flare(ball,.9f,Vec{.9f,.45f,.12f},t.age*.4f);
            flare(ball,.4f,Vec{.8f,.7f,.4f},-t.age*.6f);
            flare(ball-dir*.5f,.6f,Vec{.4f,.15f,.03f},t.age*.3f+1);
            continue;
        }
        for(int i=0;i<4;i++)m.m[8+i]*=l;
        scene.show(103,m,{1,1,1},0);
    }
    if(active&&raining()&&ceilingAt(eye.pos)>100){
        // Rain around the camera: two layers falling at different speeds.
        for(int k=0;k<2;k++){
            float fall=fmodf(step*(k?.31f:.24f),12.f);
            Vec base{floorf(eye.pos.x/16)*16+8*k,-fall+(k?0:12)-12,floorf(eye.pos.z/16)*16};
            for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){
                Vec c=base+Vec{dx*16.f,0,dz*16.f};
                if(fabsf(c.x-eye.pos.x)>24||fabsf(c.z-eye.pos.z)>24)continue;
                scene.show(104,vp*move(c),light*(k?.9f:1.f),0);
                scene.show(104,vp*move(c+Vec{0,12,0}),light*(k?.9f:1.f),0);
            }
        }
    }
    for(const auto& m:missiles)if(m.live){
        float speed=m.vel.length();
        if(m.kind==0){
            Matrix r=vp*move(m.pos)*turn(atan2f(m.vel.x,m.vel.z),asinf(limit(m.vel.y/fmaxf(speed,.01f),-1,1)));
            scene.show(69,r,light,0);
            scene.show(8,scaled(r*move({0,0,-.5f}),1.6f),Vec{2.6f,1.6f,.6f},0);
            Vec back=m.vel*(-1/fmaxf(speed,.01f));
            flare(m.pos+back*.55f,.9f+.15f*sinf(step*1.9f),Vec{.9f,.55f,.2f},step*.5f);
        }else if(m.kind==3){
            // A rolling ball of flame: a bright core and four tongues turning around it.
            float f=.9f+.1f*sinf(step*1.1f);
            Vec back=m.vel*(-1/fmaxf(speed,.01f));
            flare(m.pos,1.3f*f,Vec{.85f,.42f,.1f},step*.2f);
            flare(m.pos,.55f*f,Vec{.9f,.8f,.5f},-step*.3f);
            for(int k=0;k<4;k++){
                float a=step*.35f+k*1.5708f;
                flare(m.pos+Vec{.18f*cosf(a),.18f*sinf(a),0}+back*(.15f+.12f*k),.7f-.1f*k,Vec{.6f,.26f,.05f},a);
            }
        }else if(m.kind==4){
            Matrix r=vp*move(m.pos)*turn(atan2f(m.vel.x,m.vel.z),asinf(limit(m.vel.y/fmaxf(speed,.01f),-1,1)),step*.3f);
            scene.show(105,r,Vec{1.2f,1.4f,1.9f},0);
        }else scene.show(66+m.kind,vp*move(m.pos)*turn(m.fuse*.31f,m.fuse*.17f),light,0);
    }
    for(const auto& b:blasts)if(active&&b.age<60){
        if(b.kind==6){
            // The black hole lets go: a violet flash, a ring of light, a dark core that fades.
            if(b.age<24){
                float f=b.age/24.f;
                flare(b.at,2+14*sqrtf(f),Vec{.55f,.25f,.9f}*(1-f)*(1-f),b.age*.1f);
                flare(b.at,1.5f+6*f,Vec{.9f,.85f,1}*(1-f)*(1-f)*(1-f),-b.age*.2f);
                flare(b.at,3*(1-f),Vec{.6f,.6f,.6f},0,true);
            }
            continue;
        }
        if(b.kind==4){
            // Shattered ice: a short pale burst.
            if(b.age<10){
                flare(b.at,.5f+.12f*b.age,Vec{.7f,.85f,1}*(1-b.age/10.f),-b.age*.3f);
                flare(b.at,1.2f+.2f*b.age,Vec{.3f,.45f,.7f}*(1-b.age/10.f),b.age*.2f);
            }
            continue;
        }
        // Fireball, pressure ring, smoke and grit. A meteor's is more than twice as big.
        float t=b.age/60.f,S=b.kind==5?2.3f:1.f;
        if(b.age<16){
            float f=b.age/16.f;
            // A billowing fireball: lobes that swell and cool from yellow-white to deep orange.
            if(b.kind!=2)for(int k=0;k<9;k++){
                float a=k*2.399f,lift=.35f+.9f*f+.25f*float(k%3),out=(.3f+.9f*sqrtf(f))*(.4f+.6f*float((k*5)%7)/6);
                Vec at=b.at+Vec{out*cosf(a)*S,lift*S,out*sinf(a)*S};
                float cool=limit(f*1.3f+.1f*float(k%4),0,1);
                Vec tone=Vec{1,.75f-.4f*cool,.4f-.36f*cool}*(.75f*(1-cool*cool)+.05f);
                flare(at,(1.2f+2.2f*sqrtf(f))*(.7f+.3f*float(k%3))*S,tone,a+b.age*.03f);
            }
            // The flash and the glow of the burning gas around the fireball.
            Vec tone=b.kind==2?Vec{.9f,.9f,.95f}:Vec{1,.55f,.18f};
            flare(b.at+Vec{0,(.6f+.9f*f)*S,0},(b.kind==2?4.f:6.f)*(.5f+.7f*sqrtf(f))*S,tone*(1-f)*(1-f),b.age*.05f);
            if(b.age<4)flare(b.at+Vec{0,.4f,0},b.kind==2?7.f:5.f,Vec{1,.9f,.75f}*(1-b.age/4.f),0);
        }
        if(b.kind!=2)for(int k=0;k<7;k++){
            // A column of grey smoke that rises, spreads and thins out.
            float a=k*2.1f+1,s=t*(.85f+.3f*float(k%3)),out=(.3f+1.4f*sqrtf(s))*(.5f+.5f*float((k*3)%5)/4);
            Vec at=b.at+Vec{(out*cosf(a)+.6f*s)*S,(.5f+(1.2f+.5f*float(k%4))*2.4f*sqrtf(s))*S,out*sinf(a)*S};
            float thin=limit(b.age/8.f,0,1)*(1-t)*(1-t);
            flare(at,(1.6f+3.6f*sqrtf(s))*(.8f+.2f*float(k%2))*S,Vec{.62f,.6f,.58f}*thin,a+t*.6f,true);
        }
        float u=limit(t*1.6f,0,1);
        if(u<1){
            Matrix ring=vp*move(b.at+Vec{0,.04f,0});
            float r=(.5f+7.5f*sqrtf(u))*S;
            for(int i=0;i<4;i++){ring.m[i]*=r/3.5f;ring.m[8+i]*=r/3.5f;ring.m[4+i]*=2.f;}
            scene.show(65,ring,Vec{1.3f,1.1f,.9f}*(1-u)*(1-u),0);
        }
        scene.show(53,scaled(vp*move(b.at+Vec{0,(2.4f*t-2.6f*t*t)-.3f,0})*turn(2+t),.12f+.28f*sqrtf(t)),Vec{1.f,.9f,.75f}*(1-t),0);
    }
    if(active&&elements()){
        // Meteors coming down: a white-hot head, a long burning trail, a glow on the ground.
        for(const auto& m:meteors){
            if(!m.live)continue;
            Vec from=m.from;
            float up=float(m.delay)*2.2f;
            Vec head=m.at+from*up;
            for(int k=0;k<8;k++){
                Vec at=head+from*(k*2.6f+.6f*sinf(step*.4f+k));
                float f=k/8.f;
                flare(at,(4.5f-2.8f*f),Vec{1,.55f-.3f*f,.15f}*(.9f-.8f*f),step*.2f+k);
                if(k>2)flare(at+from*1.5f,5-2*f,Vec{.35f,.33f,.3f}*(1-f),k*1.3f,true);
            }
            flare(head,2.2f,Vec{1,.95f,.85f},0);
            float warn=.4f+.25f*sinf(step*.5f);
            Matrix mark=vp*move(m.at+Vec{0,.08f,0})*turn(step*.02f,-1.5708f);
            for(int c=0;c<3;c++){mark.m[c]*=10;mark.m[4+c]*=10;mark.m[8+c]*=10;}
            scene.glow(mark,Vec{1,.3f,.05f}*warn*(1-float(m.delay)/90.f));
        }
        // The black hole: a dark core, a violet rim turning, matter spiralling in.
        if(singular.live){
            const auto& h=singular;
            float grow=h.open?fminf(1,h.age/20.f):.35f,pulse=1+.08f*sinf(step*.3f);
            flare(h.pos,5.2f*grow*pulse,Vec{.9f,.9f,.9f},0,true);
            flare(h.pos,3.2f*grow,Vec{.97f,.97f,.97f},0,true);
            flare(h.pos,8.5f*grow,Vec{.4f,.14f,.7f}*pulse,step*.05f);
            flare(h.pos,6.4f*grow,Vec{.25f,.3f,.75f},-step*.08f);
            flare(h.pos,4.8f*grow,Vec{.9f,.7f,1}*(.25f+.1f*sinf(step*.7f)),step*.2f);
            if(h.open)for(int k=0;k<14;k++){
                float t=fmodf(step*.012f+k/14.f,1.f),r=(1-t)*7+.8f,a=k*1.7f+t*9;
                Vec at=h.pos+Vec{r*cosf(a),.4f*sinf(a*2)*(1-t),r*sinf(a)};
                flare(at,.5f+.5f*t,Vec{.6f,.4f,1}*(.25f+.5f*t),a);
            }
        }
        // Shock fronts: the blast's cone of pressure, the quake's ring of dust and cracks.
        for(const auto& s:shocks){
            if(s.age>=60)continue;
            float t=s.age/60.f;
            if(s.kind==0){
                if(s.age>14)continue;
                float f=s.age/14.f;
                Vec side{s.dir.z,0,-s.dir.x};side=side*(1/fmaxf(side.length(),.01f));
                for(int k=0;k<9;k++){
                    float along=1+8*f*(.6f+.4f*float(k%3)/2),spread=(float(k%5)-2)*.18f*along;
                    Vec at=s.at+s.dir*along+side*spread;
                    flare(at,.6f+1.2f*f,Vec{.6f,.75f,1}*(1-f)*(1-f)*.7f,k+s.age*.2f);
                    flare(at,1+2*f,Vec{.4f,.38f,.35f}*(1-f),k*1.1f,true);
                }
            }else{
                float r=12*fminf(1,t*2);
                for(int k=0;k<20;k++){
                    float a=k*.31416f;
                    Vec at=s.at+Vec{r*cosf(a),.3f+.6f*t,r*sinf(a)};
                    at.y+=arena().height(at)-arena().height(s.at);
                    flare(at,1.8f+2.5f*t,Vec{.5f,.45f,.38f}*(1-t)*(1-t),a,true);
                    if(t<.5f)flare(at,1.2f,Vec{1,.5f,.15f}*(.5f-t),a);
                }
            }
        }
    }
    if(active&&waveAge<48){
        // Onde de choc: a pressure ring then a dust ring racing over the ground, grit thrown up.
        float t=waveAge/48.f;
        for(int k=0;k<2;k++){
            float u=limit(t*1.35f-k*.2f,0,1);
            if(u<=0||u>=1)continue;
            float r=.4f+(7.2f-.6f*k)*sqrtf(u),fade=(1-u)*(1-u);
            Matrix ring=vp*move(wave+Vec{0,.03f+.04f*k,0});
            for(int i=0;i<4;i++){ring.m[i]*=r/3.5f;ring.m[8+i]*=r/3.5f;ring.m[4+i]*=k?2.2f:1.f;}
            scene.show(65,ring,k?Vec{1.15f,1.02f,.84f}*fade:Vec{2.2f,2.0f,1.7f}*fade,0);
        }
        float lift=2.6f*t-3.2f*t*t;
        scene.show(53,scaled(vp*move(wave+Vec{0,lift-.4f,0})*turn(t),.14f+.22f*sqrtf(t)),Vec{1.05f,.96f,.82f}*(1-t),0);
        scene.show(53,scaled(vp*move(wave+Vec{0,lift*.6f-.3f,0})*turn(1.7f+t),.1f+.3f*sqrtf(t)),Vec{.9f,.84f,.74f}*(1-t),0);
        if(waveAge<6)scene.show(8,scaled(vp*move(wave+Vec{0,.25f,0}),4-waveAge*.5f),Vec{3,2.4f,1.6f}*(1-waveAge/6.f),0);
    }
    scene.flushGlows();
    if(screen!=Screen::Title&&!revive&&elements()){
        // Bare hands: the right one open, palm up, holding the element; the left one raised
        // and open toward the target. Both push forward when an element leaves.
        Matrix p=lens(1.02f);
        for(unsigned i=2;i<16;i+=4)p.m[i]*=.35f;
        float bob=sinf(walk)*(.006f+.014f*sprint),push=casting?sinf(float(casting)/22*3.14159f)*(element==1?.09f:.05f):0;
        float idle=.004f*sinf(step*.04f),drop=-dip*.9f-.03f*sprint;
        constexpr float H[12]={.13f,-.15f,.3f,-.3f,.15f,-.25f,-.14f,-.15f,.28f,.35f,.3f,.85f};
        Matrix rightHeld=move({H[0]+bob,H[1]+drop-idle,H[2]+push})*turn(H[3],H[4]+push*2,H[5]);
        Matrix right=p*rightHeld;
        float flicker=.85f+.15f*sinf(step*.9f)+.08f*sinf(step*2.3f);
        // The element lights the hands that hold it.
        Vec warm[elementCount]={{.2f,.09f,.02f},{.24f,.11f,.03f},{.06f,.1f,.24f},{.04f,.07f,.12f},{.26f,.1f,.02f},{.12f,.04f,.2f},{.08f,.1f,.14f},{.14f,.08f,.03f}};
        Vec lit=light+warm[element]*flicker*(1+float(casting>0));
        scene.show(107,right,lit,0);
        bool both=element==1||element==4||element==5||element==6||(element==0&&casting);
        Matrix left=p*move({H[6]+bob*.6f,H[7]+drop+idle+(both?.03f:0),H[8]+(both?push:push*.3f)})*turn(H[9],H[10],both?H[11]*.4f:H[11]);
        scene.show(108,left,light+warm[element]*(.5f*flicker),0);
        Matrix palm=right*move({0,.05f,.055f});
        Matrix palmAt=rightHeld*move({0,.05f,.055f});
        Vec at{palmAt.m[12]-.014f,palmAt.m[13]-.006f,palmAt.m[14]};
        // Sprites in eye space: no rotation needed to face the camera.
        auto held=[&](Vec o,float size,Vec gain,float spin,bool dark=false){scene.glow(scaled(p*move(at+o)*turn(0,0,spin),size),gain,dark);};
        Vec glow[4]={{2.6f,1.3f,.4f},{3,1.6f,.5f},{1.4f,1.8f,3.2f},{1.4f,1.8f,2.4f}};
        if(element==4){
            // A burning stone in the palm, cracks glowing through a dark crust.
            held({0,.04f,0},.075f*flicker,Vec{1,.45f,.08f}*.7f,step*.03f);
            held({0,.04f,0},.045f,Vec{.8f,.8f,.8f},step*.02f,true);
            for(int k=0;k<4;k++){float a=step*.05f+k*1.57f;held({.012f*cosf(a),.04f+.012f*sinf(a),0},.02f,Vec{1,.7f,.25f}*flicker,a);}
        }else if(element==5){
            // A pocket of night: dark core, violet rim, sparks drawn into it.
            held({0,.04f,0},.1f,Vec{.4f,.15f,.7f}*flicker,step*.06f);
            held({0,.04f,0},.055f,Vec{.95f,.95f,.95f},0,true);
            for(int k=0;k<5;k++){
                float t=fmodf(step*.02f+k/5.f,1.f),a=k*1.3f+t*8;
                held({(1-t)*.05f*cosf(a),.04f+(1-t)*.03f*sinf(a),0},.012f+.01f*t,Vec{.7f,.5f,1}*t,a);
            }
        }else if(element==6){
            // Compressed air between the fingers, rippling.
            float r=.06f+.015f*sinf(step*.4f);
            held({0,.035f,0},r,Vec{.35f,.45f,.6f}*flicker,step*.1f);
            held({0,.035f,0},r*.6f,Vec{.5f,.6f,.75f},-step*.15f);
        }else if(element==7){
            // Dust and grit turning above the palm, a glow of molten rock beneath.
            for(int k=0;k<6;k++){float a=step*.08f+k*1.05f;held({.03f*cosf(a),.035f+.01f*sinf(step*.1f+k),0},.025f,Vec{.45f,.4f,.33f},a,true);}
            held({0,.03f,0},.06f,Vec{.6f,.3f,.08f}*flicker,step*.02f);
        }
        if(element==0){
            // A live flame: tongues that rise, sway and shrink off the palm.
            for(int k=0;k<6;k++){
                float t=fmodf(step*.045f+k/6.f,1.f),sway=.012f*sinf(step*.13f+k*2.1f)*t;
                Vec hot=Vec{1.f,.5f+.45f*(1-t),.1f+.3f*(1-t)*(1-t)}*(.55f*(1-t)+.05f);
                // Tongues are taller than wide and lean with the sway.
                Matrix m=scaled(p*move(at+Vec{sway,.008f+.05f*t,0})*turn(0,0,-sway*12+.15f*sinf(k*2.7f)),(.05f-.02f*t)*flicker);
                for(int i=4;i<8;i++)m.m[i]*=1.7f-.4f*t;
                scene.glow(m,hot);
            }
            held({0,.008f,0},.035f,Vec{.2f,.26f,.5f},step*.05f);
            held({0,.012f,0},.028f,Vec{.6f,.55f,.4f}*flicker,-step*.04f);
        }else if(element==1){
            // A ball of fire turning in the palm.
            held({0,.035f,0},.11f*flicker,Vec{.8f,.38f,.08f},step*.08f);
            held({0,.035f,0},.06f,Vec{.9f,.8f,.5f}*flicker,-step*.1f);
            for(int k=0;k<3;k++){
                float a=step*.2f+k*2.094f;
                held({.02f*cosf(a),.035f+.02f*sinf(a),0},.06f,Vec{.6f,.25f,.05f},a);
            }
        }else if(element==2){
            held({0,.03f,0},.09f+.03f*sinf(step*1.7f),Vec{.25f,.38f,.9f}*flicker,step*.6f);
            scene.show(8,scaled(palm*turn(step*.6f,step*.4f),.25f+.08f*sinf(step*1.7f)),glow[2],0);
            scene.show(8,scaled(palm*turn(-step*.5f,1.3f),.18f),glow[2]*.8f,0);
        }else if(element==3){
            scene.show(105,scaled(palm*turn(step*.03f,-.4f+.1f*sinf(step*.05f)),.2f),glow[3]*.7f,0);
            held({0,.04f,0},.09f,Vec{.12f,.2f,.32f}*flicker,step*.02f);
        }
    }
    if(screen!=Screen::Title&&!revive&&!holster&&!elements()&&!sky){
        Matrix p=lens(1.02f-.14f*ads);
        for(unsigned i=2;i<16;i+=4)p.m[i]*=.35f;
        float hip=1-ads;
        const Look& look=looks[gun];
        float reloadMotion=sinf(reload*(3.14159265f/reloadTotal));
        float cycle=look.action==Action::Bolt&&delay?sinf(3.14159265f*limit((float(w.interval-delay)-12)/30,0,1)):0;
        float tuck=vault?sinf(3.14159265f*float(vault)/vaultTotal):rush?.45f:0;
        if(cook)tuck=fmaxf(tuck,.5f);
        if(throwing)tuck=fmaxf(tuck,.5f*throwing/22);
        float bob=sinf(walk)*(.005f+.013f*sprint)*hip,rush=sprint*sprint*(3-2*sprint);
        float lift=!grounded?limit(velocity.y*.004f,-.016f,.014f):0;
        Vec origin{(.139f+bob)*hip+.034f*reloadMotion,
                   -.099f-.071f*hip-.21f*sinf(swap*3.14159f/17)+.002f*hip*sinf(step*.038f)-reloadMotion*.014f
                       -.036f*rush+.011f*rush*fabsf(sinf(walk))-dip*.9f-lift-lagY*.30f-.16f*tuck-.03f*lying,
                   .012f-kick*1.1f-.03f*rush};
        origin.x+=.035f*rush-lagX*(.42f-.26f*ads);
        Matrix held=move(origin)*turn(-.132f*hip-.36f*reloadMotion-.40f*rush-lagX*(1-.75f*ads),.036f*hip+kick*2+.23f*reloadMotion-.10f*rush-lagY*(1-.75f*ads),
                                        -.055f*hip+.94f*reloadMotion+.30f*rush-lagX*1.3f*hip+.30f*cycle);
        Matrix weapon=p*held;
        if(active&&flash){
            // The light of the muzzle blast, facing the eye.
            Matrix at=held*move(look.muzzle);
            scene.glow(scaled(p*move({at.m[12],at.m[13],at.m[14]})*turn(0,0,shots*2.39996f),.16f+.03f*flash),
                       Vec{1,.62f,.3f}*(.16f*flash)*(look.action==Action::Launcher?1.6f:1.f));
            light={1.43f,1.19f,1.03f};
            // Roll the flame around the bore so that no two flashes match.
            scene.show(5,weapon*move(look.muzzle)*
                turn(0,0,shots*2.39996f)*move({0,-.005f,0}),Vec{2.4f,1.38f,.84f}*(.34f*flash)*(look.action==Action::Launcher?2.f:1.f),0);
        }
        scene.show(review?42:look.body,weapon,light,0);
        if(ads<.38f&&look.scope>=0)scene.show(unsigned(look.scope)+(look.scope>30?0:polar()?40:trenches()?32:0),weapon,{1,1,1},0);
        bool pumped=look.action==Action::Pump;
        float pump=pumped?-.114f*sinf(3.14159f*limit((39.f-delay)/28,0,1)):0;
        Vec motion=pumped?Vec{0,0,pump}:look.swing*reloadMotion;
        // A launcher shows its rocket only when one is loaded or on its way in.
        bool loaded=look.action!=Action::Launcher||ammo||(reload&&reload<reloadTotal/2);
        if(loaded)scene.show(review?43:look.part,weapon*move(motion),light,0);
        if(reload&&pumped){
            float phase=float(reload)/w.reload;
            Vec round{-.06f*phase,-.045f-.17f*phase,.38f-.12f*phase};
            scene.show(77,weapon*move(round)*turn(.2f*phase,.61f*phase),light,0);
        }
        if(casing){
            float t=(18-casing)/60.f;
            Vec shell{origin.x+.051f+t*1.25f,origin.y+.02f+t*(1.3f-4.9f*t),.366f+t*.19f};
            scene.show(pumped?77:76,p*move(shell)*turn(t*21,t*18),light,0);
        }
        if(cook)scene.show(67+cookKind,p*move({-.15f,-.15f+.004f*sinf(cook*.2f),.47f})*turn(.4f,.3f),light,0);
        scene.show(review?44:4,weapon*move(look.arms+Vec{-.09f*reloadMotion,-.2f*reloadMotion,pump-.14f*reloadMotion}),light,0);
    }
    scene.flushGlows();
    auto overlays=[&](bool rects){
        if(!active||review)return;
        const char* names[]={"FEU","BOULE DE FEU","FOUDRE","GLACE","MÉTÉORE","TROU NOIR","DÉFLAGRATION","SÉISME",
                             "FLAME","FIREBALL","LIGHTNING","ICE","METEOR","BLACK HOLE","BLAST","EARTHQUAKE"};
        if(elements()&&!revive){
            if(rects){
                rect(1012,585,198,86,base);
                rect(1012,585,4,86,gold);
                Vec tint[elementCount]={{1,.45f,.12f},{1,.6f,.15f},{.45f,.7f,1},{.6f,.85f,1},{1,.35f,.05f},{.6f,.3f,1},{.75f,.85f,1},{.8f,.55f,.3f}};
                rect(1028,650,166*energy/100,6,tint[element]);
            }else{
                label(1028,597,2,white,names[element+(english?elementCount:0)]);
                char row[24];snprintf(row,sizeof row,english?"ENERGY %u":"ÉNERGIE %u",unsigned(energy));
                label(1028,627,1,amber,row);
                label(1100,627,1,0xff9aa6ab,english?"   Y SWITCH":"   Y CHANGER");
            }
        }
        if(rects){
            if(flashed>75)rect(0,0,1280,720,{1,1,1});
            else if(flashed){
                // The white closes in from the edges as the eyes recover.
                float k=flashed/75.f,h=360*k*k,w=640*k*k;
                rect(0,0,1280,h,{1,1,1});rect(0,720-h,1280,h,{1,1,1});
                rect(0,0,w,720,{1,1,1});rect(1280-w,0,w,720,{1,1,1});
            }
            if(mode!=Mode::Range){
                rect(1012,548,198,30,base);
                rect(1012,548,4,30,gold);
            }
            if(cook&&!cookKind){
                rect(540,560,200,8,base);
                rect(542,562,196.f*cook/210,4,cook>150?Vec{1,.2f,.08f}:gold);
            }
            // Enemy frag nearby: a red pip toward it.
            for(const auto& m:missiles)if(m.live&&m.kind==1&&m.owner!=playerId){
                Vec d=m.pos-feet;
                if(d.x*d.x+d.z*d.z>81)continue;
                float a=atan2f(d.x,d.z)-eye.yaw;
                rect(630+120*sinf(a),352-120*cosf(a),20,20,{1,.15f,.05f});
            }
            return;
        }
        char row[32];
        if(mode!=Mode::Range){
            snprintf(row,sizeof row,english?"FRAG %u   FLASH %u":"FRAG %u   FLASH %u",grenades[0],grenades[1]);
            label(1028,553,1,white,row);
        }
        if(cook&&!cookKind)label(560,536,1,cook>150?0xffff5a3a:amber,english?"COOKING":"GOUPILLE RETIRÉE");
        for(const auto& m:missiles)if(m.live&&m.kind==1&&m.owner!=playerId){
            Vec d=m.pos-feet;
            if(d.x*d.x+d.z*d.z<=81){label(566,250,2,0xffff5a3a,"GRENADE !");break;}
        }
    };
    auto powerHud=[&](bool rects){
        if(!powers()||review||!active||revive)return;
        if(rects){
            // Frames for the effects that are running.
            Vec frame=on(Power::Guard)?Vec{.25f,.9f,1}:on(Power::Heat)?Vec{1,.45f,.12f}:on(Power::Stasis)?Vec{.35f,.6f,1}:Vec{};
            if(frame.x>0){
                float th=on(Power::Stasis)?9:5;
                rect(0,0,1280,th,frame);rect(0,720-th,1280,th,frame);
                rect(0,0,th,720,frame);rect(1280-th,0,th,720,frame);
                for(int c=0;c<4;c++){
                    float x=c%2?1180:40,y=c/2?640:40;
                    rect(x,y,60,4,frame);rect(c%2?x+56:x,y,4,40,frame);
                }
            }
            if(fovKick>.07f){
                // Dash streaks along both edges, outside the HUD cards.
                for(int k=0;k<11;k++){
                    float y=150+k*38.f+float((k*37+step*11)%19);
                    float len=(60+float((k*53)%120))*fovKick*3.4f,shade=.45f+.05f*float(k%4);
                    rect(0,y,len,1,paper*shade);rect(1280-len,y+17,len,1,paper*shade);
                }
            }
            for(unsigned k=0;k<2;k++){
                float x=482+k*166,y=598;
                unsigned pw=loadout[k];
                bool ready=!recharge[k];
                rect(x,y,150,66,base);
                rect(x,y,4,66,ready?gold:Vec{.30f,.33f,.35f});
                float total=float(cooldown(pw)+length(pw));
                rect(x+14,y+54,124*(ready?1:1-recharge[k]/total),4,ready?gold:Vec{.42f,.47f,.5f});
                if(this->active[pw])rect(x+14,y+48,124.f*this->active[pw]/length(pw),3,{.3f,.88f,1});
            }
            return;
        }
        char row[24];
        for(unsigned k=0;k<2;k++){
            int x=482+k*166,y=598;
            unsigned pw=loadout[k];
            label(x+14,y+10,1,amber,k?"RB":"LB");
            label(x+44,y+10,1,white,powerNames[pw+(english?5:0)]);
            if(recharge[k])snprintf(row,sizeof row,"%u S",(recharge[k]+59)/60);
            else snprintf(row,sizeof row,"%s",english?"READY":"PRÊT");
            label(x+14,y+30,1,recharge[k]?0xff9aa6ab:amber,row);
        }
        if(on(Power::Stasis))label(574,118,2,0xff8fc4ff,english?"STASIS":"TEMPS MORT");
        else if(on(Power::Heat))label(574,118,2,0xffff8a3c,english?"THERMAL":"THERMIQUE");
        else if(on(Power::Guard))label(586,118,2,0xff6fe6ff,english?"SHIELD":"BOUCLIER");
    };
    if(explore()&&active&&!review){
        overlays(true);
        powerHud(true);
        overlays(false);
        powerHud(false);
        const char* zone=feet.z< -8?(english?"SUBSTATION":"POSTE SUD"):
            feet.x>16?(english?"FREIGHT":"FRET EST"):feet.x< -16?(english?"TANK FARM":"CUVES OUEST"):
            feet.z>=35?(english?"NORTH HALL":"HALLE NORD"):(english?"CONTAINERS":"CONTENEURS");
        if(trenches())zone=feet.x< -18?(english?"WEST RUINS":"RUINES OUEST"):
            feet.x>18?(english?"EAST RUINS":"RUINES EST"):feet.z>38?(english?"NORTH RIDGE":"CRÊTE NORD"):
            feet.z< -10?(english?"SOUTH LINE":"LIGNE SUD"):(english?"TRENCHES":"TRANCHÉES");
        if(trenches()&&(feet.z>58||feet.z< -30))
            zone=feet.z>58?(english?"SECOND LINE":"SECONDE LIGNE"):(english?"SOUTH FARMS":"FERMES SUD");
        else if(trenches()&&fabsf(feet.x)>32)zone=english?"WRECKS":"ÉPAVES";
        if(!mapIndex()&&(feet.z>58||feet.z< -30||fabsf(feet.x)>32))
            zone=feet.z>58?(english?"NORTH DOCKS":"DOCKS NORD"):feet.z< -30?(english?"FUEL TERMINAL":"TERMINAL SUD"):
                feet.x<0?(english?"WEST YARD":"PARC OUEST"):(english?"EAST DOCK":"DOCK EST");
        if(town())zone=fabsf(feet.x-0)<20&&fabsf(feet.z-20)<16?(english?"THE SQUARE":"LA PLACE"):
            fabsf(feet.x)<10?(english?"MAIN AVENUE":"GRANDE AVENUE"):feet.z>95?(english?"NORTH QUAYS":"QUAIS NORD"):
            feet.z< -55?(english?"OLD TOWN":"VIEILLE VILLE"):feet.x<0?(english?"WEST QUARTER":"QUARTIER OUEST"):(english?"EAST QUARTER":"QUARTIER EST");
        if(polar())zone=feet.z>46?(english?"NORTH ARRAY":"RADAR NORD"):feet.z< -20?(english?"SOUTH BASE":"BASE SUD"):
            feet.x< -24?(english?"WEST MAST":"RELAIS OUEST"):feet.x>24?(english?"EAST MAST":"RELAIS EST"):
            (english?"LABORATORIES":"LABORATOIRES");
        text(69,51,2,0xff0a131a,zone);
        text(67,49,2,0xffffbd53,zone);
        text(68,96,1,0xff071018,english?"START   MAP":"START   PLAN");
        text(67,95,1,0xfffafaf2,english?"START   MAP":"START   PLAN");
        if(ads>.9f)text(635,350,1,0xffff4332,"●");
        return;
    }
    if(review&&active){
        if(ads>.9f)text(635,350,1,0xffff4332,"●");
        return;
    }
    if(!active){
        if(title){
            rect(68,62,644,594,{.045f,.069f,.083f});
            rect(68,62,6,129,gold);
            rect(103,201,573,2,{.2f,.25f,.27f});
            for(unsigned i:settings){
                if(i==6&&!sized())continue;
                float y=210+settingSlot(i)*41;
                rect(99,y,580,38,i==row?Vec{.96f,.678f,.259f}:Vec{.092f,.127f,.144f});
            }
            rect(100,553,577,2,{.2f,.25f,.27f});
            if(row==1){
                rect(753,481,447,108,base);
                rect(753,481,4,108,gold);
            }
        }else{
        if(screen==Screen::Score&&match())rect(760,72,448,587,base);
        rect(67,155,4,28,gold);
        if(screen==Screen::Score){
            rect(68,508,355,72,base);
            rect(68,508,4,72,gold);
        }
        if(screen==Screen::Pause){
            // North-up plan scaled to the current arena.
            rect(724,49,477,620,base);
            rect(771,101,384,528,{.113f,.16f,.18f});
            for(int i=-3;i<=3;i++)rect(963+i*60,101,1,528,{.16f,.21f,.226f});
            for(int i=-4;i<=4;i++)rect(771,365+i*60,384,1,{.16f,.21f,.226f});
            float scale=6/extent(),origin=365+14*scale;
            if(!mapIndex())for(int track=0;track<2;track++){
                rect(963+scale*(19.2f+8*track),101,2,528,{.39f,.32f,.22f});
                rect(963+scale*(20.8f+8*track),101,2,528,{.39f,.32f,.22f});
            }
            for(unsigned i=0;i<arena().wallCount;i++){
                auto c=arena().walls[i];
                if(fabsf(c.x)>32*extent()-.5f||fabsf(c.z-14)>44*extent()-1)continue;
                rect(963+scale*(c.x-c.w*.5f),origin-scale*(c.z+c.d*.5f),scale*c.w,scale*c.d,
                     c.height>1.5f?Vec{.412f,.49f,.527f}:Vec{.285f,.345f,.38f});
            }
            markers(963,origin,scale);
            float x=963+scale*feet.x,y=origin-scale*feet.z;
            rect(x-7,y-7,14,14,base);
            rect(x-5,y-5,10,10,gold);
            for(int d=8;d<18;d+=3)rect(x-1+d*sinf(eye.yaw),y-1-d*cosf(eye.yaw),3,3,gold);
            rect(68,394,420,65,row?base:gold);
            rect(68,468,420,65,row?gold:base);
        }
        }
    }else{
        rect(66,40,triad()?240:168,65,base);
        rect(66,40,4,65,gold);
        if(control()){
            rect(477,88,326,37,base);
            for(auto& post:posts){
                Vec p=arena().node(post.cell);
                float dx=p.x-feet.x,dz=p.z-feet.z;
                if(dx*dx+dz*dz<=12.25f&&!revive&&arena().clear(feet+Vec{0,1.48f,0},p+Vec{0,1.48f,0})){
                    rect(436,472,408,61,base);
                    rect(436,529,408.f*abs(post.progress)/180,4,post.tint());
                }
            }
        }
        if(match()){
            auto tally=[&](unsigned value,float x,Vec color){
                int n=value>=1000?4:value>=100?3:2;
                digits(value,n,x,50,n==4?.76f:1.f,color);
            };
            if(triad()){
                tally(sideScore(0),82,{.39f,.83f,1});
                tally(sideScore(1),158,{1,.46f,.34f});
                tally(sideScore(2),234,gold);
            }else{
                tally(teams()?teamScore(true):kills,82,paper);
                tally(teams()?teamScore(false):last()?survivors():maxKills(),168,gold);
                rect(140,46,2,48,gold);
            }
            // North-up minimap. Only audible shots disclose an opponent.
            rect(1084,40,126,180,base);
            rect(1090,48,114,164,{.14f,.17f,.18f});
            float scale=1.75f/extent(),origin=130+14*scale;
            if(island()){
                // The island: the coast as a dotted line, the houses from the roof list.
                for(int k=0;k<72;k++){
                    float t=k*.0872665f,e=1+.10f*sinf(3*t+.7f)+.07f*sinf(5*t+2.1f)+.04f*sinf(8*t+.3f);
                    rect(1147+scale*228*e*sinf(t)-1,origin-scale*(14+312*e*cosf(t))-1,2,2,{.45f,.62f,.55f});
                }
                for(unsigned j=0;j<arena().roofCount;j++){
                    const auto& c=arena().roofs[j];
                    rect(1147+scale*(c.x-c.w*.5f),origin-scale*(c.z+c.d*.5f),fmaxf(2,c.w*scale),fmaxf(2,c.d*scale),{.5f,.53f,.52f});
                }
                if(sky==1)for(int k=-8;k<=8;k++){
                    Vec p=Vec{0,0,14}+planeDir*(k*52.f);
                    rect(1146+scale*p.x,origin-1-scale*p.z,2,2,paper);
                }
            }
            for(unsigned j=0;j<arena().wallCount&&!island();j++){
                const auto& c=arena().walls[j];
                if(fabsf(c.x)>32*extent()-.5f||fabsf(c.z-14)>44*extent()-1)continue;
                // A big map keeps its radar to the buildings: one draw per wall adds up.
                if(arena().wallCount>300&&(c.height<3||fmaxf(c.w,c.d)<2))continue;
                rect(1147+scale*(c.x-c.w*.5f),origin-scale*(c.z+c.d*.5f),
                     fmaxf(2,c.w*scale),fmaxf(2,c.d*scale),{.36f,.405f,.407f});
            }
            for(int i=0;i<botCount();i++){
                auto& b=bots[i];
                if(!b.respawn&&(ally(i)||on(Power::Heat)||(radarTime&&(radarTime/20)%3)||(b.radar&&(b.pos-feet).length()<16)))
                    rect(1144+scale*b.pos.x,origin-3-scale*b.pos.z,6,6,
                         ally(i)?Vec{.28f,.86f,1}:Vec{1,.287f,.112f});
            }
            markers(1147,origin,scale);
            if(limited())for(const auto& k:pickups)if(k.life&&(k.cache||k.life>=180||(k.life/8)%2==0))
                rect(1146+scale*k.pos.x,origin-2-scale*k.pos.z,4,4,k.kind==0?Vec{1,.85f,.25f}:Vec{.4f,1,.6f});
            float px=1147+scale*feet.x,py=origin-scale*feet.z;
            rect(px-3,py-3,7,7,paper);
            rect(px-1+7*sinf(eye.yaw),py-1-7*cosf(eye.yaw),3,3,gold);
            if(damage){
                Vec red{.65f,.07f,.03f};
                for(int j=-4;j<=4;j++){
                    float a=bearing-eye.yaw+j*.052f;
                    rect(636+92*sinf(a),356-92*cosf(a),8,8,red);
                }
                rect(0,0,1280,damage,red);rect(0,720-damage,1280,damage,red);
                rect(0,0,damage,720,red);rect(1280-damage,0,damage,720,red);
            }
        }else digits(score,5,82,50,1,paper);
        rect(577,40,126,42,base);
        unsigned seconds=(duration()-step+59)/60;
        digits(seconds/60,2,597,49,.92f,paper);
        digits(seconds%60,2,652,49,.92f,seconds<=10?gold:paper);
        rect(638,55,4,4,gold);
        rect(638,64,4,4,gold);
        rect(66,602,180,69,base);
        digits(match()?unsigned(hp<0?0:hp):hits,3,81,614,.94f,match()&&hp<40?gold:paper);
        digits(match()?deaths:shots,3,163,614,.94f,paper);
        rect(145,612,1,47,gold);
        if(!elements()){
            rect(1012,585,198,86,base);
            rect(1084,611,2,21,gold);
            digits(ammo,2,1028,596,1.48f,ammo<7?gold:paper);
            if(limited())digits(reserve[gun],3,1092,612,.8f,reserve[gun]?paper:Vec{1,.3f,.2f});
            else digits(w.capacity,2,1092,612,.8f,paper);
            for(unsigned j=0;j<w.capacity;j++)rect(1028+167.f*j/w.capacity,640,160.f/w.capacity-1,5,j<ammo?gold:Vec{.27f,.28f,.29f});
        }
        if(revive){
            rect(433,399,415,56,base);
        }else if(!reload){
            if(ads>.9f){
                rect(637,357,6,6,{1,.16f,.04f});
                rect(639,359,2,2,paper);
            }else{
                float gap=7+spread()*620;
                for(int s=-1;s<=1;s+=2){
                    rect(634+s*(gap+5),358,12,4,base);rect(638,354+s*(gap+5),4,12,base);
                    rect(635+s*(gap+5),359,10,2,paper);rect(639,355+s*(gap+5),2,10,paper);
                }
            }
        }else{
            rect(493,499,291,54,base);
            rect(493,549,291*(reloadTotal-reload)/reloadTotal,4,gold);
        }
        overlays(true);
        powerHud(true);
    }
    char line[80];
    if(title){
        if(island())label(105,86,1,amber,english?"MERIDIAN ISLAND   /   576 x 792 M   /   32 PLAYERS":"ÎLE DE MERIDIAN   /   576 x 792 M   /   32 JOUEURS");
        else if(town())label(105,86,1,amber,english?"OLD HARBOUR   /   192 x 264 M   /   SOLO":"VIEUX PORT   /   192 x 264 M   /   SOLO");
        else label(105,86,1,amber,polar()?(english?"POLAR RIDGE   /   96 x 132 M   /   SOLO":"CRÊTE POLAIRE   /   96 x 132 M   /   SOLO"):trenches()?(english?"ASH LINE   /   128 x 176 M   /   SOLO":"LIGNE DE CENDRE   /   128 x 176 M   /   SOLO"):english?"QUAY 07 XL   /   128 x 176 M   /   SOLO":"QUAI 07 XL   /   128 x 176 M   /   SOLO");
        label(101,111,4,white,"BLACK MERIDIAN");
        const char* labels[]={"MODE","ARME","NIVEAU","LANGUE","CARTE","DURÉE","JOUEURS","MODE","WEAPON","SKILL","LANGUAGE","MAP","TIME","PLAYERS"};
        const char* modes[]={"MÊLÉE","ÉQUIPES","ÉLIMINATION","STAND DE TIR","EXPLORATION","3 DUOS","MINI ROYALE","DOMINATION","POUVOIRS","ÉLÉMENTS","BATAILLE 10 VS 10","GRAND ROYALE",
                             "FREE FOR ALL","TEAMS","LAST STANDING","FIRING RANGE","EXPLORE","3 DUOS","MINI ROYALE","DOMINATION","POWERS","ELEMENTS","BATTLE 10 VS 10","GRAND ROYALE"};
        const char* levels[]={"RECRUE","RÉGULIER","VÉTÉRAN","ÉLITE","ROOKIE","REGULAR","VETERAN","ELITE"};
        const char* rules[]={"11 BOTS   /   15 ÉLIMINATIONS   /   90 S","BLEUS CONTRE ROUGES   /   30 ÉLIMS   /   120 S",
                             "UNE VIE   /   DERNIER SURVIVANT   /   90 S","7 CIBLES   /   SCORE LIBRE   /   60 S",
                             "SANS BOTS   /   TEMPS LIBRE   /   START POUR LE PLAN",
                             "3 ÉQUIPES DE 2   /   20 ÉLIMS PAR DUO   /   120 S",
                             "12 JOUEURS   /   1 VIE   /   RESTEZ DANS LE CERCLE",
                             "6 VS 6    /    TENIR A B C    /    60 POINTS",
                             "6 VS 6   /   LB RB POUVOIRS   /   DOUBLE SAUT",
                             "SANS ARMES   /   8 ÉLÉMENTS   /   6 VS 6",
                             "10 VS 10   /   75 ÉLIMS   /   SÉRIES : RADAR, MORTIER",
                             "32 JOUEURS   /   ÎLE DE MERIDIAN   /   DERNIER EN VIE",
                             "11 BOTS   /   15 KILLS   /   90 S","BLUE VS RED   /   30 KILLS   /   120 S",
                             "ONE LIFE   /   LAST ONE ALIVE   /   90 S","7 TARGETS   /   SCORE ATTACK   /   60 S",
                             "NO BOTS   /   NO TIME LIMIT   /   START FOR MAP",
                             "3 TEAMS OF 2   /   20 KILLS PER DUO   /   120 S",
                             "12 PLAYERS   /   1 LIFE   /   STAY INSIDE THE RING",
                             "6 VS 6    /    HOLD A B C    /    60 POINTS",
                             "6 VS 6   /   LB RB POWERS   /   DOUBLE JUMP",
                             "NO GUNS   /   8 ELEMENTS   /   6 VS 6",
                             "10 VS 10   /   75 KILLS   /   STREAKS: RADAR, MORTAR",
                             "32 PLAYERS   /   MERIDIAN ISLAND   /   LAST ALIVE"};
        int modeIndex=unsigned(mode)+(english?12:0);
        int offset=english?7:0;
        char clock[24];
        snprintf(clock,sizeof clock,"%u MIN",minutes);
        const char* preset=explore()?(english?"UNLIMITED":"LIBRE"):!match()?"1 MIN":!minutes?"EXPRESS":clock;
        char crewText[16];
        snprintf(crewText,sizeof crewText,"%u VS %u",crew,crew);
        const char* values[]={modes[modeIndex],elements()?(english?"BARE HANDS":"MAINS NUES"):w.name,match()?levels[(english?4:0)+difficulty]:"-",
                              english?"ENGLISH":"FRANÇAIS",island()?(english?"MERIDIAN ISLAND":"ÎLE DE MERIDIAN"):town()?(english?"OLD HARBOUR":"VIEUX PORT"):polar()?(english?"POLAR RIDGE":"CRÊTE POLAIRE"):trenches()?(english?"ASH LINE":"LIGNE DE CENDRE"):(english?"QUAY 07 XL":"QUAI 07 XL"),preset,crewText};
        for(unsigned i:settings){
            if(i==6&&!sized())continue;
            int y=212+41*settingSlot(i);
            unsigned color=i==row?ink:((!match()&&(i==2||i==5))||(i==4&&mode==Mode::Range))?0xff64747b:white;
            text(117,y,2,color,labels[offset+i]);
            text(343,y,2,color,values[i]);
            if(i==row){text(304,y,2,ink,"<");text(646,y,2,ink,">");}
        }
        if(row==1){
            text(779,497,2,white,w.name);
            if(w.pellets>1)
                snprintf(line,sizeof line,english?"%u SHELLS   PUMP   %u x %u DMG":"%u CART.   POMPE   %u x %u DÉGÂTS",w.capacity,w.pellets,w.power);
            else if(w.burst>1)
                snprintf(line,sizeof line,english?"%u ROUNDS   BURST %u   %u DMG":"%u BALLES   RAFALE %u   %u DÉGÂTS",w.capacity,w.burst,w.power);
            else snprintf(line,sizeof line,english?"%u ROUNDS    %u RPM    %u DMG":"%u BALLES    %u CPM    %u DÉGÂTS",
                          w.capacity,3600/w.interval,w.power);
            text(780,553,1,amber,line);
        }
        const char* rule=rules[modeIndex];
        char sizedRule[80];
        if(sized()&&crew!=6&&!timed()){
            if(mode==Mode::Teams)snprintf(sizedRule,sizeof sizedRule,english?"%u VS %u   /   %u KILLS   /   120 S":"%u VS %u   /   %u ÉLIMS   /   120 S",crew,crew,30*crew/6);
            else if(elements())snprintf(sizedRule,sizeof sizedRule,english?"%u VS %u   /   NO GUNS   /   8 ELEMENTS":"%u VS %u   /   SANS ARMES   /   8 ÉLÉMENTS",crew,crew);
            else if(powers())snprintf(sizedRule,sizeof sizedRule,english?"%u VS %u   /   LB RB POWERS   /   DOUBLE JUMP":"%u VS %u   /   LB RB POUVOIRS   /   DOUBLE SAUT",crew,crew);
            else snprintf(sizedRule,sizeof sizedRule,english?"%u VS %u    /    HOLD A B C    /    60 POINTS":"%u VS %u    /    TENIR A B C    /    60 POINTS",crew,crew);
            rule=sizedRule;
        }
        if(timed()){
            if(last())rule=english?"ONE LIFE   /   TIME LIMIT":"UNE VIE   /   DURÉE MAXIMALE";
            else if(control())rule=english?"HOLD A B C   /   MOST POINTS AT TIME":"TENIR A B C   /   AUX POINTS À LA FIN";
            else if(elements())rule=english?"ELEMENTS ONLY   /   MOST KILLS AT TIME":"SANS ARMES   /   MEILLEUR SCORE À LA FIN";
            else if(battle())rule=english?"10 VS 10   /   MOST KILLS AT TIME":"10 VS 10   /   AU SCORE À LA FIN";
            else if(powers())rule=english?"LB RB POWERS   /   MOST KILLS AT TIME":"LB RB POUVOIRS   /   AU SCORE À LA FIN";
            else rule=english?"MOST KILLS WHEN TIME RUNS OUT":"MEILLEUR SCORE À LA FIN";
        }
        text(105,503,1,white,rule);
        if(row==5)text(105,527,1,amber,english?"1-30 MIN   /   EXPRESS FOR SCORE LIMITS":"1-30 MIN   /   EXPRESS POUR LES RÈGLES COURTES");
        text(105,566,2,amber,english?"A  PLAY":"A  JOUER");
        text(342,576,1,white,english?"UP/DOWN    < > CHANGE":"HAUT/BAS    < > MODIFIER");
        text(105,618,1,white,english?"RS   INSPECTION     B   LOBBY     BACK   QUIT":"RS   INSPECTION     B   SALON     BACK   QUITTER");
        return;
    }
    if(!active){
        label(84,150,2,amber,island()?(english?"MERIDIAN ISLAND   /   GRAND ROYALE":"ÎLE DE MERIDIAN   /   GRAND ROYALE"):town()?(english?"OLD HARBOUR   /   TOWN":"VIEUX PORT   /   VILLE"):polar()?(english?"POLAR RIDGE":"CRÊTE POLAIRE"):trenches()?(english?"ASH LINE":"LIGNE DE CENDRE"):english?"07   /   INDUSTRIAL DOCK":"07   /   QUAI INDUSTRIEL");
        label(80,202,5,white,screen==Screen::Title?"BLACK MERIDIAN":screen==Screen::Pause?"PAUSE":english?"RESULTS":"RÉSULTATS");
        if(screen==Screen::Pause){
            if(control()&&!review)for(int i=0;i<3;i++){
                Vec pos=arena().node(posts[i].cell);
                char name[]={char('A'+i),0};
                label(973+pos.x*6/extent(),355+(14-pos.z)*6/extent(),1,white,name);
            }
            label(895,67,1,white,town()?(english?"N   NORTH QUAYS":"N   QUAIS NORD"):polar()?"N   RADAR":trenches()?(english?"N   RIDGE":"N   CRÊTE"):english?"N   NORTH HALL":"N   HALLE NORD");
            label(731,334,1,white,mapIndex()?(english?"W":"O"):english?"TANKS":"CUVES");
            label(1156,334,1,white,mapIndex()?"E":english?"RAIL":"FRET");
            label(879,638,1,white,town()?(english?"S   OLD TOWN":"S   VIEILLE VILLE"):polar()?"S   BASE":trenches()?(english?"S   SOUTH LINE":"S   LIGNE SUD"):english?"S   POWER STATION":"S   POSTE ÉLECTRIQUE");
            label(86,241+45,1,amber,town()?(english?"192 x 264 M   /   GOLD MARKER = YOU":"192 x 264 M   /   REPÈRE DORÉ = VOUS"):polar()?(english?"96 x 132 M   /   GOLD MARKER = YOU":"96 x 132 M   /   REPÈRE DORÉ = VOUS"):english?"128 x 176 M   /   GOLD MARKER = YOU":"128 x 176 M   /   REPÈRE DORÉ = VOUS");
            if(royale()&&!review)label(85,365,1,0xff75ffbd,english?"+  ARMOR    +40 HP":"+  PROTECTION    +40 PV");
            label(84,321,2,white,review?"20 M x 20 M":w.name);
            text(90,406,2,row?white:ink,english?"RESUME":"REPRENDRE");
            text(90,480,2,row?ink:white,english?"MAIN MENU":"MENU PRINCIPAL");
            label(84,578,1,amber,english?"UP / DOWN    A  CONFIRM":"HAUT / BAS    A  VALIDER");
            return;
        }
        if(match()){
            unsigned order[botLimit+1]={playerId};
            for(int i=0;i<botCount();++i)order[i+1]=i;
            auto points=[&](unsigned i){return i==playerId?kills:bots[i].kills;};
            auto alive=[&](unsigned i){return i==playerId?hp>0:bots[i].hp>0;};
            auto better=[&](unsigned i,unsigned j){
                if(last()&&alive(i)!=alive(j))return alive(i);
                return points(i)>points(j);
            };
            for(int i=1;i<=botCount();i++)
                for(int j=i;j>0&&better(order[j],order[j-1]);j--){
                    unsigned tmp=order[j];order[j]=order[j-1];order[j-1]=tmp;
                }
            const char* names[botLimit+1]={"RIVE","BRUME","SUIE","SILEX","FALAISE","NORD","GIVRE","FOUDRE","AMBRE","SABLE","ECHO",
                                           "CENDRE","ORAGE","LICHEN","BASALTE","TOURBE","RAFALE","GRANIT","HOULE","ROCHE","SEL",
                                           "ARGILE","VALLON","GALET","AUBE","CRÊTE","FJORD","LANDE","MISTRAL","PRAIRIE","TORRENT",english?"YOU":"TOI"};
            label(784,97,1,amber,english?"RANK   OPERATOR         KILLS":"RANG   OPÉRATEUR        ÉLIMS");
            unsigned rank=1;
            // Twelve lines at most; in the battle the player keeps the last one if lower.
            int shown=botCount()+1>12?12:botCount()+1,mine=0;
            for(int j=0;j<=botCount();j++){if(order[j]==playerId)mine=j;if(better(order[j],playerId))rank++;}
            for(int j=0;j<shown;j++){
                int at=j==shown-1&&mine>j?mine:j;
                unsigned who=order[at];
                snprintf(line,sizeof line,"%2d  %-8s  %02u",at+1,names[who],points(who));
                unsigned color=who==playerId?amber:triad()&&side(who)==2?0xffffdd64:(teams()||triad())?(ally(who)?0xff79d8fa:0xfffa9474):white;
                label(784,136+42*j,2,color,line);
            }
            const char* win=english?"VICTORY":"VICTOIRE";
            const char* defeat=english?"DEFEAT":"DÉFAITE";
            const char* draw=english?"DRAW":"ÉGALITÉ";
            if(triad()){
                unsigned a=sideScore(0),b=sideScore(1),c=sideScore(2);
                unsigned other=b>c?b:c;
                snprintf(line,sizeof line,"%s    %u - %u - %u",a==other?draw:a>other?win:defeat,a,b,c);
                label(85,377,1,amber,english?"BLUE   /   RED   /   GOLD":"BLEU   /   ROUGE   /   OR");
            }else if(teams()){
                unsigned a=teamScore(true),b=teamScore(false);
                snprintf(line,sizeof line,"%s    %u - %u",a==b?draw:a>b?win:defeat,a,b);
            }else if(grand()){
                unsigned top=hp>0?survivors():placed;
                snprintf(line,sizeof line,english?"%s   TOP %u / %d   %u KILLS":"%s   TOP %u / %d   %u ÉLIMS",
                         top==1?(english?"ROYAL VICTORY":"VICTOIRE ROYALE"):defeat,top,botCount()+1,kills);
            }else if(last()){
                snprintf(line,sizeof line,"%s   /   %u PTS",hp<=0?defeat:survivors()==1?win:draw,score);
            }else snprintf(line,sizeof line,"%s   %u / %d   %u PTS",rank==1?win:defeat,rank,botCount()+1,score);
        }else snprintf(line,sizeof line,"%04u PTS    %u / %u    %u %%",score,hits,shots,shots?hits*100/shots:0);
        label(84,330,2,white,line);
        label(84,421,2,white,english?"B  /  MAIN MENU":"B  /  MENU PRINCIPAL");
        label(84,526,2,amber,english?"A  /  PLAY AGAIN":"A  /  REJOUER");
        return;
    }
    if(match()){
        if(control()){
            for(int i=0;i<3;i++){
                auto& p=posts[i];
                unsigned color=p.owner==1?0xff61dfff:p.owner==-1?0xffff7453:amber;
                Vec d=arena().node(p.cell)-feet;
                float distance=sqrtf(d.x*d.x+d.z*d.z);
                snprintf(line,sizeof line,"%c %02uM",'A'+i,unsigned(distance));
                label(501+105*i,98,1,color,line);
                if(distance<=3.5f&&!revive&&arena().clear(feet+Vec{0,1.48f,0},arena().node(p.cell)+Vec{0,1.48f,0})){
                    snprintf(line,sizeof line,"%c   %s   %u %%",'A'+i,p.contested?(english?"CONTESTED":"CONTESTÉ"):
                        p.owner==1?(english?"HELD":"CONTRÔLÉ"):("CAPTURE"),unsigned(abs(p.progress))*100/180);
                    label(456,483,2,color,line);
                }
            }
        }
        if(grand()){
            // Players left, the circle, and when the storm moves next.
            float total=float(duration()),t=float(step)/total;
            float next=phase<6?.10f+.14f*float(phase):1.f,shrinking=phase?.10f+.14f*float(phase-1)+.07f:0;
            bool closing=phase&&t<shrinking;
            unsigned wait=unsigned(((closing?shrinking:next)-t)*total/60);
            snprintf(line,sizeof line,english?"%u ALIVE   /   RING %u M   /   %s %u:%02u":"%u EN VIE   /   ZONE %u M   /   %s %u:%02u",
                     survivors(),unsigned(radius()+.5f),closing?(english?"CLOSING":"FERMETURE"):(english?"STORM IN":"TEMPÊTE DANS"),wait/60,wait%60);
            label(640-int(strlen(line))*5,92,1,amber,line);
            if(sky==1){
                label(560,300,3,white,english?"A   JUMP":"A   SAUTER");
                label(548,350,1,amber,english?"STEER THE FALL WITH THE LEFT STICK":"STICK GAUCHE POUR DIRIGER LA CHUTE");
            }else if(sky){
                snprintf(line,sizeof line,english?"ALTITUDE %u M":"ALTITUDE %u M",unsigned(fmaxf(0,feet.y)));
                label(566,560,2,white,line);
                label(sky==3?572:536,596,1,amber,sky==3?(english?"CANOPY OPEN":"VOILE OUVERTE"):(english?"LOOK DOWN TO DIVE":"REGARDE EN BAS POUR PIQUER"));
            }
            if(lootNotice){
                const char* tiers[]={"COMMUN","PEU COMMUN","RARE","ÉPIQUE","LÉGENDAIRE","COMMON","UNCOMMON","RARE","EPIC","LEGENDARY"};
                constexpr uint32_t colours[5]={0xffc8c8c8,0xff5cdc66,0xff4f9dff,0xffc070ff,0xffffb02e};
                unsigned g=lootGun&255,t=(lootGun>>8)&255;
                snprintf(line,sizeof line,"%s %s   %s",(lootGun>>16)?(english?"AMMO":"MUNITIONS"):"+",weapons[g].name,tiers[t+(english?5:0)]);
                label(640-int(strlen(line))*10,470,2,colours[t],line);
            }
            for(int k=0;k<4;k++){
                const auto& f=feed[k];
                if(f.age>420)continue;
                const char* names[]={"RIVE","BRUME","SUIE","SILEX","FALAISE","NORD","GIVRE","FOUDRE","AMBRE","SABLE","ECHO",
                                     "CENDRE","ORAGE","LICHEN","BASALTE","TOURBE","RAFALE","GRANIT","HOULE","ROCHE","SEL",
                                     "ARGILE","VALLON","GALET","AUBE","CRÊTE","FJORD","LANDE","MISTRAL","PRAIRIE","TORRENT"};
                const char* you=english?"YOU":"TOI";
                const char* who=f.killer==playerId?you:f.killer>=0?names[f.killer]:(english?"STORM":"TEMPÊTE");
                const char* lost=f.victim==playerId?you:names[f.victim];
                if(f.killer<0&&f.victim!=playerId)snprintf(line,sizeof line,english?"%s IS OUT":"%s ÉLIMINÉ",lost);
                else snprintf(line,sizeof line,"%s  >  %s",who,lost);
                label(40,380+22*k,1,f.killer==playerId||f.victim==playerId?amber:white,line);
            }
        }
        if(royale()&&!grand()){
            snprintf(line,sizeof line,english?"RING %u M":"ZONE %u M",unsigned(radius()+.5f));
            label(592,92,1,amber,line);
        }
        if(royale()){
            bool danger=exposed(feet)&&!sky;
            if(protectionNotice)label(489,505,2,0xff75ffbd,english?"ARMOR +40 HP":"PROTECTION +40 PV");
            if(danger){
                float a=atan2f(center.x-feet.x,center.z-feet.z)-eye.yaw;
                label(469,148,2,0xffff5d32,english?"RETURN TO ZONE":"REJOINS LA ZONE");
                label(628+107*sinf(a),342-107*cosf(a),2,amber,"+");
            }
        }
        label(82,80,1,amber,triad()?(english?"BLUE    RED     GOLD":"BLEU    ROUGE   OR"):teams()?(english?"BLUE    RED":"BLEU    ROUGE"):last()?(english?"KILLS   LEFT":"ÉLIMS   VIFS"):(english?"YOU     LEAD":"TOI     MAX"));
        if(revive)label(467,407,2,amber,english?"RESPAWNING":"RETOUR EN JEU");
        else if(frag)label(530,436,2,amber,english?"ELIMINATION":"ÉLIMINATION");
    }else label(82,80,1,amber,english?"SCORE / RANGE":"SCORE / QUAI 07");
    if(!elements())label(1028,648,1,white,w.name);
    label(81,643,1,amber,match()?(english?"HP      DEATHS":"VIE     MORTS"):(english?"HITS    SHOTS":"IMPACTS TIRS"));
    if(marker){
        label(615,330,1,amber,"\\   /");
        label(615,370,1,amber,"/   \\");
    }
    if(reload&&!revive)label(519,508,2,amber,english?"RELOADING":"RECHARGEMENT");
    if(streakNotice&&match()){
        const char* fr[]={"SÉRIE DE 3  /  RADAR 30 S","SÉRIE DE 5  /  MORTIER EN APPROCHE","SÉRIE DE 8  /  BARRAGE D'ARTILLERIE"};
        const char* en[]={"3 STREAK  /  RADAR 30 S","5 STREAK  /  MORTAR INBOUND","8 STREAK  /  ARTILLERY BARRAGE"};
        const char* say=english?en[streakKind]:fr[streakKind];
        int glyphs=0;for(const char* c=say;*c;c++)if((*c&0xc0)!=0x80)++glyphs;
        label(640-glyphs*10,170,2,0xffffbd53,say);
    }
    if(match()&&!review&&streak&&!revive){
        snprintf(line,sizeof line,english?"STREAK %u":"SÉRIE %u",streak);
        label(1098,232,1,streak>=3?0xffffbd53:0xfff4f4eb,line);
    }
    if(notice&&limited()){
        const char* fr[]={"MUNITIONS","BANDAGE  +25 PV","TROUSSE DE SOIN  +60 PV"};
        const char* en[]={"AMMUNITION","BANDAGE  +25 HP","MEDICAL KIT  +60 HP"};
        label(520,440,2,noticeKind?0xff75ffbd:amber,english?en[noticeKind]:fr[noticeKind]);
    }
    overlays(false);
    powerHud(false);
    if(fps){snprintf(line,sizeof line,"%u FPS",fps);label(1126,match()?226:45,1,white,line);}
}
// Salon: the operator and his squad on the quay at dusk, menu on the left.
void Game::drawLobby(Text text) const {
    const Camera camera{{2.2f,1.25f,1.2f},-.92f,-.045f};
    Matrix vp=camera.view(.74f);
    Vec light{.74f,.70f,.66f};
    scene.show(0,camera.view(.74f,true),{1.02f,.86f,.74f},0);
    scene.show(1,vp,light,.010f,true);
    scene.show(40,vp,{1.22f,1.17f,1.10f});
    // Five squad mates, each in an at-ease stance of its own.
    constexpr float squad[5][3]={{-1.21f,3.98f,.42f},{-.60f,6.11f,-.38f},{-2.16f,5.88f,.55f},{-.80f,8.49f,-.25f},{-4.01f,5.59f,.66f}};
    constexpr Vec tints[5]={{.80f,.90f,1.02f},{1.05f,1.01f,.96f},{.95f,1.06f,1.0f},{1.10f,1.02f,.9f},{.86f,.9f,.96f}};
    for(int i=0;i<5;i++){
        Vec at{squad[i][0],0,squad[i][1]};
        float yaw=atan2f(camera.pos.x-at.x,camera.pos.z-at.z)+squad[i][2];
        Matrix root=vp*move(at)*turn(yaw);
        Vec tone={light.x*tints[i].x*1.12f,light.y*tints[i].y*1.12f,light.z*tints[i].z*1.12f};
        float breath=.012f*sinf(step*.035f+i*1.7f);
        scene.show(36,root,light);
        Matrix torso=root*move({0,1,0})*turn(.05f*sinf(i*2.1f),breath)*move({0,-1,0});
        scene.show(30,torso,tone);
        scene.show(31,torso*move({0,1.55f,.08f})*turn(.22f*sinf(step*.011f+i*2.3f))*move({0,-1.55f,-.08f}),tone);
        for(int leg=0;leg<2;leg++){
            float spread=(leg?1.f:-1.f)*(.05f+.02f*i);
            Matrix thigh=root*move({0,.875f,0})*turn(0,0,spread)*move({0,-.875f,0});
            scene.show(32+leg*2,thigh,tone);
            scene.show(33+leg*2,thigh,tone);
        }
    }
    constexpr Vec gold{1,.656f,.214f},panel{.045f,.069f,.083f};
    auto rect=[](float x,float y,float w,float h,Vec color){
        Matrix m=move({x/640-1,1-y/360,0});
        m.m[0]=w/640;m.m[5]=-h/360;
        scene.show(9,m,color,0);
    };
    constexpr uint32_t amber=0xffffbd53,white=0xfff4f4eb,ink=0xff11191e,grey=0xff8b979c,mint=0xff75ffbd;
    auto label=[&](int x,int y,int size,unsigned color,const char* s){text(x+2,y+2,size,ink,s);text(x,y,size,color,s);};
    unsigned level=xp/1000+1;
    // Left column.
    rect(56,48,436,600,panel);
    rect(56,48,6,140,gold);
    rect(88,204,372,6,{.16f,.2f,.22f});
    rect(88,204,372.f*(xp%1000)/1000,6,gold);
    if(!lobbyPanel){
        for(unsigned i=0;i<9;i++)rect(84,224+i*35,380,31,i==lobbyRow?Vec{.96f,.678f,.259f}:Vec{.092f,.127f,.144f});
    }else{
        for(unsigned i=0;i<2;i++)rect(84,232+i*58,380,50,i==(row&1)?Vec{.96f,.678f,.259f}:Vec{.092f,.127f,.144f});
        rect(84,358,380,168,{.07f,.1f,.115f});
        rect(84,358,4,168,gold);
    }
    rect(84,564,380,2,{.2f,.25f,.27f});
    // Loadout card above, squad card below, the operator between them.
    rect(952,48,272,116,panel);
    rect(952,48,272,4,gold);
    rect(952,400,272,248,panel);
    rect(952,400,272,4,gold);
    for(int i=0;i<6;i++)rect(964,446+i*32,248,28,i?Vec{.075f,.105f,.12f}:Vec{.12f,.16f,.18f});
    const char* const names[]={"FALAISE","RIVE","BRUME","SILEX","GIVRE"};
    const char* const powers[]={"RUÉE","ONDE DE CHOC","TEMPS MORT","THERMIQUE","BOUCLIER","RUSH","SHOCKWAVE","STASIS","THERMAL","SHIELD"};
    char line[64];
    label(90,66,1,amber,english?"QUAY 07   /   SQUAD LOBBY":"QUAI 07   /   SALON D'ESCOUADE");
    label(86,90,4,white,english?"LOBBY":"SALON");
    snprintf(line,sizeof line,english?"LEVEL %u        %u XP":"NIVEAU %u        %u XP",level,xp);
    label(90,178,1,white,line);
    if(!lobbyPanel){
        const char* fr[]={"JOUER","MODE POUVOIRS","MODE ÉLÉMENTS","GRANDE BATAILLE","GRAND ROYALE","ÉQUIPEMENT","STAND DE TIR","INSPECTION","QUITTER"};
        const char* en[]={"PLAY","POWERS MODE","ELEMENTS MODE","GREAT BATTLE","GRAND ROYALE","LOADOUT","FIRING RANGE","INSPECTION","QUIT"};
        const char* hintFr[]={"MODE, CARTE, ARME ET NIVEAU","6 À 16 PAR ÉQUIPE, LB RB","8 ÉLÉMENTS : MÉTÉORE, TROU NOIR...","10 VS 10 AU VIEUX PORT, 20 MIN","32 JOUEURS, SAUT, BUTIN, TEMPÊTE","DEUX POUVOIRS POUR LB ET RB",
                              "SEPT CIBLES, 60 SECONDES","ÉQUIPEMENT DE LA SENTINELLE","RETOUR À AURORA"};
        const char* hintEn[]={"MODE, MAP, WEAPON AND SKILL","6 TO 16 A SIDE, LB RB","8 ELEMENTS: METEOR, BLACK HOLE...","10 VS 10 IN THE OLD HARBOUR, 20 MIN","32 PLAYERS, DROP, LOOT, STORM","TWO POWERS FOR LB AND RB",
                              "SEVEN TARGETS, 60 SECONDS","THE SENTINEL'S GEAR","BACK TO AURORA"};
        for(unsigned i=0;i<9;i++)text(104,231+i*35,2,i==lobbyRow?ink:white,english?en[i]:fr[i]);
        text(92,544,1,amber,english?hintEn[lobbyRow]:hintFr[lobbyRow]);
    }else{
        for(unsigned i=0;i<2;i++){
            bool on=i==(row&1);
            text(104,237+i*58,2,on?ink:amber,i?"RB":"LB");
            text(170,237+i*58,2,on?ink:white,powers[loadout[i]+(english?5:0)]);
            if(on){text(404,237+i*58,2,ink,"<");text(436,237+i*58,2,ink,">");}
        }
        unsigned pw=loadout[row&1];
        const char* about[][4]={
            {"POUSSÉE DE 7 M EN 0,2 S","AU SOL OU EN PLEIN SAUT","PUSH OF 7 M IN 0.2 S","ON THE GROUND OR MID-AIR"},
            {"IMPACT OU PIQUÉ DEPUIS LES AIRS","7 M, REPOUSSE ET BLESSE","GROUND IMPACT OR DIVE FROM ABOVE","7 M, KNOCKS BACK AND HURTS"},
            {"LE MONDE TOURNE À 30 %","VOUS GARDEZ VOTRE VITESSE","THE WORLD RUNS AT 30 %","YOU KEEP YOUR OWN SPEED"},
            {"ENNEMIS À TRAVERS LES MURS","SIGNATURE CHAUDE, RADAR AUSSI","ENEMIES THROUGH WALLS","HEAT SIGNATURE, ON RADAR TOO"},
            {"DÉGÂTS REÇUS RÉDUITS DE 70 %","LISERÉ CYAN","DAMAGE TAKEN CUT BY 70 %","CYAN EDGE"}};
        label(104,372,2,white,powers[pw+(english?5:0)]);
        text(104,416,1,white,about[pw][english?2:0]);
        text(104,438,1,white,about[pw][english?3:1]);
        unsigned span=length(pw),wait=cooldown(pw);
        if(span>30)snprintf(line,sizeof line,english?"LASTS %u.%u S     RECHARGE %u S":"DURÉE %u,%u S     RECHARGE %u S",span/60,span%60/6,wait/60);
        else snprintf(line,sizeof line,english?"INSTANT     RECHARGE %u S":"INSTANTANÉ     RECHARGE %u S",wait/60);
        label(104,488,1,amber,line);
        text(92,538,1,amber,english?"LEFT / RIGHT CHANGES   A  BACK":"GAUCHE / DROITE CHANGE   A  RETOUR");
    }
    label(90,582,1,white,english?"UP / DOWN    A  SELECT":"HAUT / BAS    A  VALIDER");
    label(90,608,1,white,english?"Y  LANGUAGE    BACK  QUIT":"Y  LANGUE      BACK  QUITTER");
    label(968,62,1,amber,english?"LOADOUT":"ÉQUIPEMENT");
    text(968,86,1,white,weapons[gun].name);
    snprintf(line,sizeof line,"LB  %s",powers[loadout[0]+(english?5:0)]);
    text(968,110,1,grey,line);
    snprintf(line,sizeof line,"RB  %s",powers[loadout[1]+(english?5:0)]);
    text(968,132,1,grey,line);
    label(968,414,2,white,english?"SQUAD":"ESCOUADE");
    label(1166,422,1,amber,"6 / 6");
    snprintf(line,sizeof line,"%-9s NIV %u",english?"YOU":"TOI",level);
    label(974,451,1,amber,line);
    label(1158,451,1,mint,english?"READY":"PRÊT");
    for(int i=0;i<5;i++){
        snprintf(line,sizeof line,"%-9s NIV %u",names[i],(level+i*3+2)%9+level);
        text(974,483+32*i,1,white,line);
        text(1158,483+32*i,1,mint,english?"READY":"PRÊT");
    }
}
}
