#include "field.hpp"
#include "sound.hpp"
#include <cstdio>
namespace bm {
constexpr float dt=1.f/60;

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
// Where a missed round ends up: wall material by shape, or the ground itself.
void Game::strike(Vec dir,float distance,unsigned pellet){
    const Cover* wall=nullptr;
    for(unsigned i=0;i<arena().wallCount;i++)
        if(trace(eye.pos,dir,arena().walls[i])<=distance+.01f){wall=arena().walls+i;break;}
    if(dir.y<-.001f){
        float ground=-eye.pos.y/dir.y;
        if(ground<distance){distance=ground;wall=nullptr;}
    }
    spark=eye.pos+dir*distance;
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
    float heavy=gun==1?1.10f:gun==2?.90f:gun==4?.84f:gun==5?1.04f:1;
    if(gun==3){
        if(at(.45f))play(Shell);
        return;
    }
    if(at(.03f))play(Cloth);
    if(gun==4){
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
    float moving=limit(sqrtf(velocity.x*velocity.x+velocity.z*velocity.z)/6,0,1),air=feet.y>0?1:0;
    float still=1-.30f*crouch;
    float hip=w.spread*(w.pellets>1?.12f:1)+kick*.13f+(.0011f*heat+.011f*moving)*still+.030f*air;
    float aimed=(.00016f*heat+.0022f*moving)*still+.018f*air;
    return hip*(1-ads)+aimed*ads;
}
static float approach(float a,float b,float by){return a+limit(b-a,-by,by);}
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
    play(Sound(Shot0+gun));
    // The first round wakes the whole place, a long burst covers its own echo.
    play(Sound(Tail0+mapIndex()),{heat<1?1.f:.72f,0,gun==1?1.08f:gun==2||gun==3?.93f:1,1,.008f});
    if(gun!=3)casing=18;
    Camera c=eye;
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
    // Range accuracy counts cartridges that connected, not pellet impacts.
    if(!match()&&hits>before)hits=before+1;
}
void Game::ray(Camera c,unsigned pellet){
    Vec dir=c.forward();
    float closest=300;
    for(unsigned i=0;i<arena().wallCount;i++)closest=fminf(closest,trace(c.pos,dir,arena().walls[i]));
    if(review||explore()){strike(dir,closest,pellet);return;}
    if(match()){shotAtRivals(dir,closest,pellet);return;}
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
    ambience(screen==Screen::Playing||screen==Screen::Pause?int(mapIndex()):-1);
    if(screen!=Screen::Playing){
        if(edge&(Up|Down|Left|Right|LB|RB|A|B|Y|X))play(Select);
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
        if(edge&X){mode=match()?Mode::Range:Mode::Free;row=0;screen=Screen::Title;}
        if(edge&LB)difficulty=(difficulty+3)%4;
        if(edge&RB)difficulty=(difficulty+1)%4;
        if(edge&(Up|Down))row=(row+((edge&Up)?4:1))%5;
        if(!match()&&row==2)row=(edge&Up)?1:3;
        if(mode==Mode::Range&&row==4)row=(edge&Up)?3:0;
        if(edge&(Left|Right)){
            bool back=edge&Left;
            if(row==0){
                constexpr Mode cycle[]={Mode::Free,Mode::Teams,Mode::Last,Mode::Triad,Mode::Royale,Mode::Control,Mode::Range,Mode::Explore};
                for(unsigned i=0;i<8;i++)if(mode==cycle[i]){
                    mode=cycle[(i+(back?7:1))%8];break;
                }
            }
            if(row==4&&mode!=Mode::Range)map=(map+(back?2:1))%3;
            if(row==1)gun=(gun+(back?weaponCount-1:1))%weaponCount;
            if(row==2)difficulty=(difficulty+(back?3:1))%4;
            if(row==3)english=!english;
        }
        if(edge&(A|Start|RS)){
            Game fresh;
            fresh.map=map;fresh.mode=mode;fresh.difficulty=difficulty;fresh.seed=seed;
            fresh.review=edge&RS;
            fresh.gun=fresh.review?0:gun;
            for(unsigned i=0;i<weaponCount;i++)fresh.stock[i]=weapons[i].capacity;
            fresh.ammo=fresh.stock[fresh.gun];
            play(Bolt,{.8f});
            if(fresh.review)fresh.eye.pitch=-.155f;
            else if(match())fresh.startMatch();
            fresh.record=record;fresh.english=english;fresh.previous=p.buttons;
            fresh.screen=Screen::Playing;
            *this=fresh;
        }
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
void Game::update(Pad p,unsigned edge){
    if(++step>=duration()&&!review&&!explore()){screen=Screen::Score;return;}
    if(review){
        if(edge&RS)holster=!holster;
    }else if(match()){
        ai();
        if(revive||screen!=Screen::Playing)return;
    }
    if(swap)--swap;
    if((edge&(Y|Left|Right))&&!swap&&!review){
        stock[gun]=ammo;gun=(gun+((edge&Left)?weaponCount-1:1))%weaponCount;ammo=stock[gun];
        play(Cloth,{1.3f});play(Swap,{1,0,gun==1?1.1f:gun==4?.86f:1,1,.07f});
        swap=17;reload=flash=burstLeft=casing=delay=0;heat=0;
    }
    const auto& w=weapons[gun];
    for(auto& t:down)if(t)--t;
    if(flash)--flash;
    if(marker)--marker;
    if(delay)--delay;
    if(casing)--casing;
    if(gun==3){
        if(delay==39)play(PumpRack);
        if(delay==29)casing=18;
    }
    if(casing==17){
        // Brass reaches the ground about half a second after ejection.
        bool hard=surface(feet)==Surface::Concrete||surface(feet)==Surface::Wood;
        float late=.36f-.12f*crouch;
        if(gun==3)play(Hull,{hard?1.f:.45f,.35f,1,hard?1.f:.4f,late});
        else play(hard?Brass:BrassSoft,{1,.35f,gun==1?1.14f:gun==2||gun==4?.88f:1,1,late});
    }
    if(gun==3&&reload&&ammo&&p.rt>45)reload=0;
    if(reload&&!--reload){
        if(gun!=3)ammo=w.capacity+(w.chamber&&ammo?1:0);
        else if(++ammo<w.capacity&&p.rt<=45)reload=reloadTotal=w.reload;
    }
    if(!swap&&!reload&&ammo<w.capacity&&(gun!=3||!delay)&&((edge&X)||(!ammo&&!delay))){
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
    bool run=path.z>.5f&&(p.buttons&LS)&&ads<.1f&&!pull&&!burstLeft;
    sprint=approach(sprint,run&&!reload?1:0,run?.09f:.15f);
    if(edge&B&&run&&feet.y==0){
        slide=27;play(Sound(Slide0+unsigned(surface(feet))));play(Gear,{1.2f});
    }else if((edge&B)&&feet.y==0)play(Cloth,{.9f,0,.86f});
    if(slide)--slide;
    crouch=approach(crouch,(p.buttons&B)||slide?1:0,.12f);
    float speed=slide?4+slide*.11f:crouch>.1f?1.6f:run?6:4-2.4f*ads;
    Vec wish=Vec{path.x*c+path.z*s,0,path.z*c-path.x*s}*(speed*mobility()/fmaxf(1,path.length()));
    velocity.x=approach(velocity.x,wish.x,.58f);
    velocity.z=approach(velocity.z,wish.z,.58f);
    if((edge&A)&&feet.y==0){
        velocity.y=4.4f;
        play(Sound(Toe0+unsigned(surface(feet))),{1.3f,0,.94f});play(Gear,{1.1f});
    }
    velocity.y-=dt*10.2f;
    Vec old=feet;
    feet=feet+velocity*dt;
    if(feet.y<=0){
        if(old.y>0){
            play(Sound(Land0+unsigned(surface(feet))),{limit(-velocity.y*.23f,.25f,1.1f)});
            play(Gear,{1.2f,0,1,1,.03f});
            dip+=limit(-velocity.y*.006f,0,.03f);stride=.3f;
        }
        feet.y=0;velocity.y=0;
    }
    feet.x=limit(feet.x,-32*extent()+.6f,32*extent()-.6f);
    feet.z=limit(feet.z,14-44*extent()+.6f,14+44*extent()-.6f);
    auto collide=[&](Cover w){
        float x=feet.x-w.x,z=feet.z-w.z;
        float a=w.w*.5f+.31f,b=w.d*.5f+.31f;
        if(fabsf(x)>=a||fabsf(z)>=b)return;
        if(a-fabsf(x)<b-fabsf(z)){feet.x=w.x+copysignf(a,x);velocity.x=0;}
        else{feet.z=w.z+copysignf(b,z);velocity.z=0;}
    };
    for(unsigned i=0;i<arena().wallCount;i++)collide(arena().walls[i]);
    if(review){
        feet.x=limit(feet.x,-10,10);
        feet.z=limit(feet.z,-4,16);
        collide({0,4,.74f,.85f,2});
    }else if(mode==Mode::Range)for(int i=0;i<count;i++){
        Vec t=target(i).center;
        collide({t.x,t.z,.62f,.32f,2});
    }
    float travel=hypotf(feet.x-old.x,feet.z-old.z);
    if(feet.y==0){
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
    eye.pos=feet+Vec{0,1.7f-.61f*crouch-dip+.018f*sinf(walk*2)*(1-ads),0};
    if((pull||burstLeft)&&!holster&&!swap&&!delay&&!reload&&ammo&&sprint<.3f){
        if(!burstLeft)burstLeft=w.burst;
        --burstLeft;
        shoot();
        if(!ammo)burstLeft=0;
        if(w.burst>1&&!burstLeft)delay+=10;
        if(match()&&finished())screen=Screen::Score;
    }
}
void Game::draw(Text text) const {
    constexpr unsigned models[weaponCount]={2,20,21,70,71,72};
    scene.draws=scene.submitted=0;
    bool active=screen==Screen::Playing;
    Camera camera=eye;
    bool title=screen==Screen::Title;
    if(title&&polar())camera={{-1,1.67f,-4},-.87f,.225f};
    else if(title&&trenches())camera={{-.5f,1.67f,-3.6f},-.24f,.045f};
    else if(title)camera={{1.21f,1.52f,2.43f},-1.10f,-.19f};
    const auto& w=weapons[gun];
    float fov=title?.78f:1.05f-w.zoom*ads;
    Matrix vp=camera.view(fov);
    Vec light=active?Vec{.94f,.953f,.99f}:Vec{.365f,.435f,.485f};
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
    if(!title&&royale()&&!review){
        for(int k=0;k<5;k++)if(!(collected&(1u<<k)))scene.show(56,vp*move(supplies[k]),light);
        for(int i=0;i<60;i++){
            float a=i*.104719755f;
            Vec p=center+Vec{radius()*sinf(a),0,radius()*cosf(a)};
            if(fabsf(p.x)<32*extent()&&fabsf(p.z-14)<44*extent())scene.show(52,vp*move(p),{1.3f,.87f,.95f},0);
        }
    }
    if(title){
        if(row==1){
            float distance=gun==1?1.67f:gun==2?2.23f:gun>=3?2.36f:1.98f;
            auto preview=lens(.78f)*move({.376f*distance,.092f,distance})*turn(-1.58f,-.08f,-.09f)*
                         move({0,0,gun==1?-.36f:gun==2?-.54f:gun>=3?-.52f:-.43f});
            scene.show(models[gun],preview,{1.34f,1.31f,1.28f},0);
            scene.show(24,preview,{1.14f,1.16f,1.18f},0);
            scene.show(gun>=3?70+gun:3,preview,{1.23f,1.20f,1.18f},0);
        }else if(!mapIndex())scene.show(40,vp,{1.27f,1.25f,1.21f});
    }else if(review){
        scene.show(45,vp,light);
        scene.show(41,vp,light);
        scene.show(40,vp,light);
    }else if(match()){
        if(screen!=Screen::Title)showRivals(vp,light);
    }else if(mode==Mode::Range)for(int i=0;i<count;i++){
        Vec center=target(i).center;
        Matrix base=vp*move(center);
        scene.show(6,base,light);
        float tilt=down[i]?limit(fminf(float(130-down[i]),float(down[i]))*.12f,0,1.52f):0;
        scene.show(7,base*move({0,.86f,0})*turn(0,tilt)*move({0,-.86f,0}),light);
    }
    if(active&&flash)scene.show(8,vp*move(spark),{2,1.5f,1},0);
    if(screen!=Screen::Title&&!revive&&!holster){
        Matrix p=lens(1.02f-.14f*ads);
        for(unsigned i=2;i<16;i+=4)p.m[i]*=.35f;
        float hip=1-ads;
        float reloadMotion=sinf(reload*(3.14159265f/reloadTotal));
        float bob=sinf(walk)*(.005f+.013f*sprint)*hip,rush=sprint*sprint*(3-2*sprint);
        float lift=feet.y>0?limit(velocity.y*.004f,-.016f,.014f):0;
        Vec origin{(.139f+bob)*hip+.034f*reloadMotion,
                   -.099f-.071f*hip-.21f*sinf(swap*3.14159f/17)+.002f*hip*sinf(step*.038f)-reloadMotion*.014f
                       -.036f*rush+.011f*rush*fabsf(sinf(walk))-dip*.9f-lift-lagY*.30f,
                   .012f-kick*1.1f-.03f*rush};
        origin.x+=.035f*rush-lagX*(.42f-.26f*ads);
        Matrix weapon=p*move(origin)*turn(-.132f*hip-.36f*reloadMotion-.40f*rush-lagX*(1-.75f*ads),.036f*hip+kick*2+.23f*reloadMotion-.10f*rush-lagY*(1-.75f*ads),
                                        -.055f*hip+.94f*reloadMotion+.30f*rush-lagX*1.3f*hip);
        if(active&&flash){
            light={1.43f,1.19f,1.03f};
            // Roll the flame around the bore so that no two flashes match.
            scene.show(5,weapon*move({0,.005f,gun==1?-.158f:gun==2?.137f:gun==3?.089f:gun==4?.157f:0})*
                turn(0,0,shots*2.39996f)*move({0,-.005f,0}),Vec{2.4f,1.38f,.84f}*(.34f*flash),0);
        }
        scene.show(review?42:models[gun],weapon,light,0);
        if(ads<.38f&&gun!=1&&gun<3)scene.show((gun==0?22:23)+(polar()?40:trenches()?32:0),weapon,{1,1,1},0);
        float pump=gun==3?-.114f*sinf(3.14159f*limit((39.f-delay)/28,0,1)):0;
        Vec motion=gun==3?Vec{0,0,pump}:Vec{0,-reloadMotion*.234f,0};
        scene.show(review?43:gun>=3?70+gun:3,weapon*move(motion),light,0);
        if(reload&&gun==3){
            float phase=float(reload)/w.reload;
            Vec round{-.06f*phase,-.045f-.17f*phase,.38f-.12f*phase};
            scene.show(77,weapon*move(round)*turn(.2f*phase,.61f*phase),light,0);
        }
        if(casing){
            float t=(18-casing)/60.f;
            Vec shell{origin.x+.051f+t*1.25f,origin.y+.02f+t*(1.3f-4.9f*t),.366f+t*.19f};
            scene.show(gun==3?77:76,p*move(shell)*turn(t*21,t*18),light,0);
        }
        scene.show(review?44:4,weapon*move({-.09f*reloadMotion,-.2f*reloadMotion,pump-.14f*reloadMotion-(gun==1?.047f:0)}),light,0);
    }
    if(explore()&&active&&!review){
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
    if(!active){
        if(title){
            rect(68,62,644,594,{.045f,.069f,.083f});
            rect(68,62,6,129,gold);
            rect(103,201,573,2,{.2f,.25f,.27f});
            for(unsigned i=0;i<5;i++){
                float y=212+i*56;
                rect(99,y,580,52,i==row?Vec{.96f,.678f,.259f}:Vec{.092f,.127f,.144f});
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
            if(triad()){
                digits(sideScore(0),2,82,50,1,{.39f,.83f,1});
                digits(sideScore(1),2,158,50,1,{1,.46f,.34f});
                digits(sideScore(2),2,234,50,1,gold);
            }else{
            digits(teams()?teamScore(true):kills,2,82,50,1,paper);
            digits(teams()?teamScore(false):last()?survivors():maxKills(),2,168,50,1,gold);
            rect(140,46,2,48,gold);
            }
            // North-up minimap. Only audible shots disclose an opponent.
            rect(1084,40,126,180,base);
            rect(1090,48,114,164,{.14f,.17f,.18f});
            float scale=1.75f/extent(),origin=130+14*scale;
            for(unsigned j=0;j<arena().wallCount;j++){
                const auto& c=arena().walls[j];
                if(fabsf(c.x)>32*extent()-.5f||fabsf(c.z-14)>44*extent()-1)continue;
                rect(1147+scale*(c.x-c.w*.5f),origin-scale*(c.z+c.d*.5f),
                     fmaxf(2,c.w*scale),fmaxf(2,c.d*scale),{.36f,.405f,.407f});
            }
            for(int i=0;i<botCount();i++){
                auto& b=bots[i];
                if(!b.respawn&&(ally(i)||(b.radar&&(b.pos-feet).length()<16)))
                    rect(1144+scale*b.pos.x,origin-3-scale*b.pos.z,6,6,
                         ally(i)?Vec{.28f,.86f,1}:Vec{1,.287f,.112f});
            }
            markers(1147,origin,scale);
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
        rect(1012,585,198,86,base);
        rect(1084,611,2,21,gold);
        digits(ammo,2,1028,596,1.48f,ammo<7?gold:paper);
        digits(w.capacity,2,1092,612,.8f,paper);
        for(unsigned j=0;j<w.capacity;j++)rect(1028+167.f*j/w.capacity,640,160.f/w.capacity-1,5,j<ammo?gold:Vec{.27f,.28f,.29f});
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
    }
    constexpr uint32_t amber=0xffffbd53,white=0xfff4f4eb,ink=0xff11191e;
    auto label=[&](int x,int y,int size,unsigned color,const char* s){
        text(x+2,y+2,size,ink,s);text(x,y,size,color,s);
    };
    char line[80];
    if(title){
        label(105,86,1,amber,polar()?(english?"POLAR RIDGE   /   96 x 132 M   /   SOLO":"CRÊTE POLAIRE   /   96 x 132 M   /   SOLO"):trenches()?(english?"ASH LINE   /   128 x 176 M   /   SOLO":"LIGNE DE CENDRE   /   128 x 176 M   /   SOLO"):english?"QUAY 07 XL   /   128 x 176 M   /   SOLO":"QUAI 07 XL   /   128 x 176 M   /   SOLO");
        label(101,111,4,white,"BLACK MERIDIAN");
        const char* labels[]={"MODE","ARME","NIVEAU","LANGUE","CARTE","MODE","WEAPON","SKILL","LANGUAGE","MAP"};
        const char* modes[]={"MÊLÉE","ÉQUIPES 6 VS 6","ÉLIMINATION","STAND DE TIR","EXPLORATION","3 DUOS","MINI ROYALE","DOMINATION",
                             "FREE FOR ALL","TEAMS 6 VS 6","LAST STANDING","FIRING RANGE","EXPLORE","3 DUOS","MINI ROYALE","DOMINATION"};
        const char* levels[]={"RECRUE","RÉGULIER","VÉTÉRAN","ÉLITE","ROOKIE","REGULAR","VETERAN","ELITE"};
        const char* rules[]={"11 BOTS   /   15 ÉLIMINATIONS   /   90 S","BLEUS CONTRE ROUGES   /   30 ÉLIMS   /   120 S",
                             "UNE VIE   /   DERNIER SURVIVANT   /   90 S","7 CIBLES   /   SCORE LIBRE   /   60 S",
                             "SANS BOTS   /   TEMPS LIBRE   /   START POUR LE PLAN",
                             "3 ÉQUIPES DE 2   /   20 ÉLIMS PAR DUO   /   120 S",
                             "12 JOUEURS   /   1 VIE   /   RESTEZ DANS LE CERCLE",
                             "6 VS 6    /    TENIR A B C    /    60 POINTS",
                             "11 BOTS   /   15 KILLS   /   90 S","BLUE VS RED   /   30 KILLS   /   120 S",
                             "ONE LIFE   /   LAST ONE ALIVE   /   90 S","7 TARGETS   /   SCORE ATTACK   /   60 S",
                             "NO BOTS   /   NO TIME LIMIT   /   START FOR MAP",
                             "3 TEAMS OF 2   /   20 KILLS PER DUO   /   120 S",
                             "12 PLAYERS   /   1 LIFE   /   STAY INSIDE THE RING",
                             "6 VS 6    /    HOLD A B C    /    60 POINTS"};
        int modeIndex=unsigned(mode)+(english?8:0);
        int offset=english?5:0;
        const char* values[]={modes[modeIndex],w.name,match()?levels[(english?4:0)+difficulty]:"-",
                              english?"ENGLISH":"FRANÇAIS",polar()?(english?"POLAR RIDGE":"CRÊTE POLAIRE"):trenches()?(english?"ASH LINE":"LIGNE DE CENDRE"):(english?"QUAY 07 XL":"QUAI 07 XL")};
        for(unsigned i=0;i<5;i++){
            int y=219+56*i;
            unsigned color=i==row?ink:((!match()&&i==2)||(i==4&&mode==Mode::Range))?0xff64747b:white;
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
        text(105,503,1,white,rules[modeIndex]);
        text(105,566,2,amber,english?"A  PLAY":"A  JOUER");
        text(342,576,1,white,english?"UP/DOWN    < > CHANGE":"HAUT/BAS    < > MODIFIER");
        text(105,618,1,white,english?"RS   INSPECTION       BACK   QUIT":"RS   INSPECTION       BACK   QUITTER");
        return;
    }
    if(!active){
        label(84,150,2,amber,polar()?(english?"POLAR RIDGE":"CRÊTE POLAIRE"):trenches()?(english?"ASH LINE":"LIGNE DE CENDRE"):english?"07   /   INDUSTRIAL DOCK":"07   /   QUAI INDUSTRIEL");
        label(80,202,5,white,screen==Screen::Title?"BLACK MERIDIAN":screen==Screen::Pause?"PAUSE":english?"RESULTS":"RÉSULTATS");
        if(screen==Screen::Pause){
            if(control()&&!review)for(int i=0;i<3;i++){
                Vec pos=arena().node(posts[i].cell);
                char name[]={char('A'+i),0};
                label(973+pos.x*6/extent(),355+(14-pos.z)*6/extent(),1,white,name);
            }
            label(895,67,1,white,polar()?"N   RADAR":trenches()?(english?"N   RIDGE":"N   CRÊTE"):english?"N   NORTH HALL":"N   HALLE NORD");
            label(731,334,1,white,mapIndex()?(english?"W":"O"):english?"TANKS":"CUVES");
            label(1156,334,1,white,mapIndex()?"E":english?"RAIL":"FRET");
            label(879,638,1,white,polar()?"S   BASE":trenches()?(english?"S   SOUTH LINE":"S   LIGNE SUD"):english?"S   POWER STATION":"S   POSTE ÉLECTRIQUE");
            label(86,241+45,1,amber,polar()?(english?"96 x 132 M   /   GOLD MARKER = YOU":"96 x 132 M   /   REPÈRE DORÉ = VOUS"):english?"128 x 176 M   /   GOLD MARKER = YOU":"128 x 176 M   /   REPÈRE DORÉ = VOUS");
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
            const char* names[]={"RIVE","BRUME","SUIE","SILEX","FALAISE","NORD","GIVRE","FOUDRE","AMBRE","SABLE","ECHO",english?"YOU":"TOI"};
            label(784,97,1,amber,english?"RANK   OPERATOR         KILLS":"RANG   OPÉRATEUR        ÉLIMS");
            unsigned rank=1;
            for(int j=0;j<=botCount();j++){
                unsigned who=order[j];
                if(better(who,playerId))rank++;
                snprintf(line,sizeof line,"%2d  %-8s  %02u",j+1,names[who],points(who));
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
            }else if(last()){
                snprintf(line,sizeof line,"%s   /   %u PTS",hp<=0?defeat:survivors()==1?win:draw,score);
            }else snprintf(line,sizeof line,"%s   %u / 12   %u PTS",rank==1?win:defeat,rank,score);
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
        if(royale()){
            bool danger=exposed(feet);
            snprintf(line,sizeof line,english?"RING %u M":"ZONE %u M",unsigned(radius()+.5f));
            label(592,92,1,amber,line);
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
    label(1028,648,1,white,w.name);
    label(81,643,1,amber,match()?(english?"HP      DEATHS":"VIE     MORTS"):(english?"HITS    SHOTS":"IMPACTS TIRS"));
    if(marker){
        label(615,330,1,amber,"\\   /");
        label(615,370,1,amber,"/   \\");
    }
    if(reload&&!revive)label(519,508,2,amber,english?"RELOADING":"RECHARGEMENT");
    if(fps){snprintf(line,sizeof line,"%u FPS",fps);label(1126,match()?226:45,1,white,line);}
}
}
