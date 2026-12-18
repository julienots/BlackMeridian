#include "field.hpp"
#include "sound.hpp"
#include <cstdio>
namespace bm {
constexpr float dt=1.f/60;

static float axis(int v){
    float a=limit((fabsf(float(v))-5400)/27367,0,1);
    return (v<0?-1:1)*a*(.4f+.6f*a);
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
    trigger(Report);
    Camera c=eye;
    float spread=(1-ads)*(w.spread+kick*.13f);
    c.yaw+=spread*sinf(shots*37.f);
    c.pitch+=spread*cosf(shots*17.f);
    Vec dir=c.forward();
    float closest=300;
    for(unsigned i=0;i<scene.wallCount;i++)closest=fminf(closest,trace(c.pos,dir,scene.walls[i]));
    if(review){spark=c.pos+dir*closest;return;}
    if(match){shotAtRivals(dir,closest);return;}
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
        trigger(Impact);
        down[winner]=130; marker=16;
        heads+=head; ++hits;
        score+=head?200:100;
        if(score>record)record=score;
    }
}
void Game::tick(Input in,float delta){
    ++frames;elapsed+=delta;
    if(elapsed>=.5f){fps=unsigned(frames/elapsed+.5f);elapsed=0;frames=0;}
    const auto& p=in.pad;
    unsigned edge=p.buttons&~previous;
    previous=p.buttons;
    if(edge&Back){quit=true;return;}
    if(screen!=Screen::Playing){
        if(edge&Y)english=!english;
        if(screen!=Screen::Pause){
            if(edge&(Left|Right|X)){match=!match;screen=Screen::Title;}
            if(edge&LB)difficulty=(difficulty+3)%4;
            if(edge&RB)difficulty=(difficulty+1)%4;
        }
        if(screen==Screen::Pause){
            if(edge&(Start|A))screen=Screen::Playing;
            if(edge&B){
                screen=Screen::Title;
                ads=0;flash=0;review=false;holster=false;
            }
        }else if(edge&(A|Start|RS)){
            Game fresh;
            fresh.match=match;fresh.difficulty=difficulty;fresh.seed=seed;
            fresh.review=edge&RS;
            if(fresh.review)fresh.eye.pitch=-.155f;
            else if(match)fresh.startMatch();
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
    if(++step>=duration()&&!review){screen=Screen::Score;return;}
    if(review){
        if(edge&RS)holster=!holster;
    }else if(match){
        ai();
        if(revive||screen!=Screen::Playing)return;
    }
    if(swap)--swap;
    if((edge&Y)&&!swap&&!review){
        stock[gun]=ammo;gun=(gun+1)%3;ammo=stock[gun];
        swap=17;reload=flash=0;
    }
    const auto& w=weapons[gun];
    for(auto& t:down)if(t)--t;
    if(flash)--flash;
    if(marker)--marker;
    if(delay)--delay;
    if(reload&&!--reload)ammo=w.capacity;
    if(!swap&&!reload&&ammo<w.capacity&&((edge&X)||(!ammo&&!delay))){
        reload=w.reload;trigger(Magazine);
    }
    ads=approach(ads,p.lt>45&&!reload&&!swap&&!holster?1:0,.103f);
    eye.yaw+=axis(p.rx)*dt*3*(1-.6f*ads);
    eye.pitch=limit(eye.pitch+axis(p.ry)*dt*2*(1-.6f*ads),-1.3f,1.3f);
    float s=sinf(eye.yaw),c=cosf(eye.yaw);
    Vec path{axis(p.lx),0,axis(p.ly)};
    float run=path.z>.5f&&(p.buttons&LS)&&ads<.1f;
    if(edge&B&&run&&feet.y==0)slide=27;
    if(slide)--slide;
    crouch=approach(crouch,(p.buttons&B)||slide?1:0,.12f);
    float speed=slide?4+slide*.11f:crouch>.1f?1.6f:run?6:4-2.4f*ads;
    Vec wish=Vec{path.x*c+path.z*s,0,path.z*c-path.x*s}*(speed/fmaxf(1,path.length()));
    velocity.x=approach(velocity.x,wish.x,.58f);
    velocity.z=approach(velocity.z,wish.z,.58f);
    if((edge&A)&&feet.y==0)velocity.y=4.4f;
    velocity.y-=dt*10.2f;
    Vec old=feet;
    feet=feet+velocity*dt;
    if(feet.y<=0){feet.y=0;velocity.y=0;}
    feet.x=limit(feet.x,-10.36f,10.36f);
    feet.z=limit(feet.z,-4.36f,28.28f);
    auto collide=[&](Cover w){
        float x=feet.x-w.x,z=feet.z-w.z;
        float a=w.w*.5f+.31f,b=w.d*.5f+.31f;
        if(fabsf(x)>=a||fabsf(z)>=b)return;
        if(a-fabsf(x)<b-fabsf(z)){feet.x=w.x+copysignf(a,x);velocity.x=0;}
        else{feet.z=w.z+copysignf(b,z);velocity.z=0;}
    };
    for(unsigned i=0;i<scene.wallCount;i++)collide(scene.walls[i]);
    if(review){
        feet.x=limit(feet.x,-10,10);
        feet.z=limit(feet.z,-4,16);
        collide({0,4,.74f,.85f,2});
    }else if(!match)for(int i=0;i<count;i++){
        Vec t=target(i).center;
        collide({t.x,t.z,.62f,.32f,2});
    }
    float travel=hypotf(feet.x-old.x,feet.z-old.z);
    if(feet.y==0){
        walk+=travel*3.4f;stride+=travel;
        if(stride>.91f){stride-=.91f;trigger(foot++%2?LeftStep:RightStep);}
    }
    spring+=dt*(-550*kick-34*spring);
    float prev=kick;
    kick+=spring*dt;
    eye.pitch=limit(eye.pitch+kick-prev,-1.3f,1.3f);
    eye.pos=feet+Vec{0,1.7f-.61f*crouch+.018f*sinf(walk*2)*(1-ads),0};
    if(p.rt>45&&!holster&&!swap&&!delay&&!reload&&ammo){
        shoot();
        if(match&&kills>=15)screen=Screen::Score;
    }
}
void Game::draw(Text text) const {
    scene.draws=scene.submitted=0;
    bool active=screen==Screen::Playing;
    Camera camera=eye;
    if(screen==Screen::Title)camera={{-4.92f,1.52f,2.1f},.385f,.088f};
    const auto& w=weapons[gun];
    float fov=1.05f-w.zoom*ads;
    Matrix vp=camera.view(fov);
    Vec light=active?Vec{1,1,1}:Vec{.44f,.51f,.54f};
    scene.show(0,camera.view(fov,true),light,0);
    scene.show(1,vp,light);
    if(review){
        scene.show(45,vp,light);
        scene.show(41,vp,light);
        scene.show(40,vp,light);
    }else if(match){
        if(screen!=Screen::Title)showRivals(vp,light);
    }else for(int i=0;i<count;i++){
        Vec center=target(i).center;
        Matrix base=vp*move(center);
        scene.show(6,base,light);
        float tilt=down[i]?limit(fminf(float(130-down[i]),float(down[i]))*.12f,0,1.52f):0;
        scene.show(7,base*move({0,.86f,0})*turn(0,tilt)*move({0,-.86f,0}),light);
    }
    if(flash)scene.show(8,vp*move(spark),{2,1.5f,1},0);
    if(screen!=Screen::Title&&!revive&&!holster){
        Matrix p=lens(1.02f-.14f*ads);
        for(unsigned i=2;i<16;i+=4)p.m[i]*=.35f;
        float hip=1-ads;
        float reloadMotion=sinf(reload*(3.14159265f/w.reload));
        float bob=sinf(walk)*.005f*hip;
        Vec origin{(.139f+bob)*hip+.034f*reloadMotion,
                   -.099f-.071f*hip-.21f*sinf(swap*3.14159f/17)+.002f*hip*sinf(step*.038f)-reloadMotion*.014f,
                   .012f-kick*1.1f};
        Matrix weapon=p*move(origin)*turn(-.132f*hip-.36f*reloadMotion,.036f*hip+kick*2+.23f*reloadMotion,-.055f*hip+.94f*reloadMotion);
        if(flash){
            light={1.43f,1.19f,1.03f};
            scene.show(5,weapon*move({0,0,gun==1?-.158f:gun==2?.137f:0}),{2.4f,1.38f,.84f},0);
        }
        scene.show(review?42:gun==0?2:19+gun,weapon,light,0);
        scene.show(review?43:3,weapon*move({0,-reloadMotion*.234f,0}),light,0);
        scene.show(review?44:4,weapon*move({-.09f*reloadMotion,-.2f*reloadMotion,-.14f*reloadMotion-(gun==1?.047f:0)}),light,0);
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
    if(!active){
        if(screen==Screen::Score&&match)rect(791,110,412,451,base);
        rect(67,155,4,28,gold);
        rect(68,508,355,72,base);
        rect(68,508,4,72,gold);
    }else{
        rect(66,40,168,65,base);
        rect(66,40,4,65,gold);
        if(match){
            digits(kills,2,82,50,1,paper);
            digits(maxKills(),2,168,50,1,gold);
            rect(140,46,2,48,gold);
            // North-up minimap. Only audible shots disclose an opponent.
            rect(1084,40,126,180,base);
            rect(1090,48,114,164,{.14f,.17f,.18f});
            for(unsigned j=0;j<scene.wallCount;j++){
                const auto& c=scene.walls[j];
                if(fabsf(c.x)>10.5f||c.z< -4||c.z>28)continue;
                rect(1147+4.9f*(c.x-c.w*.5f),190-4.9f*(c.z+c.d*.5f),
                     c.w*4.9f,fmaxf(2,c.d*4.9f),{.36f,.405f,.407f});
            }
            for(const auto& b:bots)if(b.radar&&!b.respawn&&(b.pos-feet).length()<16)
                rect(1144+4.9f*b.pos.x,187-4.9f*b.pos.z,6,6,{1,.287f,.112f});
            float px=1147+4.9f*feet.x,py=190-4.9f*feet.z;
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
        digits(match?unsigned(hp<0?0:hp):hits,3,81,614,.94f,match&&hp<40?gold:paper);
        digits(match?deaths:shots,3,163,614,.94f,paper);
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
                float gap=9+kick*350;
                for(int s=-1;s<=1;s+=2){
                    rect(634+s*(gap+5),358,12,4,base);rect(638,354+s*(gap+5),4,12,base);
                    rect(635+s*(gap+5),359,10,2,paper);rect(639,355+s*(gap+5),2,10,paper);
                }
            }
        }else{
            rect(493,499,291,54,base);
            rect(493,549,291*(w.reload-reload)/w.reload,4,gold);
        }
    }
    constexpr uint32_t amber=0xffffbd53,white=0xfff4f4eb,ink=0xff11191e;
    auto label=[&](int x,int y,int size,unsigned color,const char* s){
        text(x+2,y+2,size,ink,s);text(x,y,size,color,s);
    };
    char line[80];
    if(!active){
        label(84,150,2,amber,english?"07   /   INDUSTRIAL DOCK":"07   /   QUAI INDUSTRIEL");
        label(80,202,5,white,screen==Screen::Title?"BLACK MERIDIAN":screen==Screen::Pause?"PAUSE":english?"RESULTS":"RÉSULTATS");
        if(screen==Screen::Score){
            if(match){
                unsigned rank=1;
                for(const auto& b:bots)rank+=b.kills>kills;
                const char* verdict=kills==maxKills()?(english?"FIRST":"PREMIER"):(english?"DEFEAT":"DÉFAITE");
                snprintf(line,sizeof line,"%s     %u / 7     %u PTS",verdict,rank,score);
                label(821,137,1,amber,english?"RANK   OPERATOR         KILLS":"RANG   OPÉRATEUR        ÉLIMS");
                unsigned order[7]={6,0,1,2,3,4,5};
                auto points=[&](unsigned i){return i==6?kills:bots[i].kills;};
                for(int i=1;i<7;i++){
                    for(int j=i;j>0&&points(order[j])>points(order[j-1]);j--){
                        unsigned tmp=order[j];order[j]=order[j-1];order[j-1]=tmp;
                    }
                }
                const char* names[]={"RIVE","BRUME","SUIE","SILEX","FALAISE","NORD",english?"YOU":"TOI"};
                for(int j=0;j<7;j++){
                    char row[48];
                    snprintf(row,sizeof row,"%d  %-8s  %02u",j+1,names[order[j]],points(order[j]));
                    label(820,172+54*j,2,order[j]==6?amber:white,row);
                }
            }else snprintf(line,sizeof line,"%04u PTS    %u / %u    %u %%",score,hits,shots,shots?hits*100/shots:0);
            label(84,330,2,white,line);
        }else if(screen==Screen::Pause){
            label(84,330,2,white,english?"B   /   MAIN MENU":"B   /   MENU PRINCIPAL");
        }else{
            label(84,322,2,white,match?(english?"FREE FOR ALL   /   6 BOTS":"MÊLÉE GÉNÉRALE   /   6 BOTS"):
                  (english?"FIRING RANGE   /   60 SEC":"STAND DE TIR   /   60 SEC"));
            label(84,376,1,amber,english?"X   CHANGE MODE":"X   CHANGER DE MODE");
        }
        if(match){
            const char* levels[]={"RECRUE","RÉGULIER","VÉTÉRAN","ÉLITE","ROOKIE","REGULAR","VETERAN","ELITE"};
            snprintf(line,sizeof line,"LB / RB    %s",levels[difficulty+(english?4:0)]);
            if(screen==Screen::Pause)snprintf(line,sizeof line,"15   /   90 SEC");
        }else snprintf(line,sizeof line,"RECORD   %04u",record);
        if(review)snprintf(line,sizeof line,"20 M  x  20 M");
        label(84,419,2,white,line);
        if(screen==Screen::Title)
            label(84,472,1,white,english?"RS   REVIEW BAY   /   20 M x 20 M":"RS   SCÈNE TÉMOIN   /   20 M x 20 M");
        label(84,526,2,amber,screen==Screen::Pause?(english?"A   /   RESUME":"A   /   REPRENDRE"):
              (english?"A   /   START":"A   /   DÉMARRER"));
        label(84,612,1,white,english?"Y   FRANÇAIS       BACK   QUIT":"Y   ENGLISH       BACK   QUITTER");
        return;
    }
    if(match){
        label(82,80,1,amber,english?"YOU     LEAD":"TOI     MAX");
        if(revive)label(467,407,2,amber,english?"RESPAWNING":"RETOUR EN JEU");
        else if(frag)label(530,436,2,amber,english?"ELIMINATION":"ÉLIMINATION");
    }else label(82,80,1,amber,english?"SCORE / RANGE":"SCORE / QUAI 07");
    label(1028,648,1,white,w.name);
    label(81,643,1,amber,match?(english?"HP      DEATHS":"VIE     MORTS"):(english?"HITS    SHOTS":"IMPACTS TIRS"));
    if(marker){
        label(615,330,1,amber,"\\   /");
        label(615,370,1,amber,"/   \\");
    }
    if(reload&&!revive)label(519,508,2,amber,english?"RELOADING":"RECHARGEMENT");
    if(fps){snprintf(line,sizeof line,"%u FPS",fps);label(1126,match?226:45,1,white,line);}
}
}
