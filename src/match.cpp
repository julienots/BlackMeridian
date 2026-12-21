#include "field.hpp"
#include "sound.hpp"
namespace bm {
Weapon weapons[weaponCount];
namespace {
// Grow a reverse breadth-first tree only until this bot can reach its goal.
// Retain the frontier across steps. A new destination discards that tree.
struct Route {
    unsigned destination=maxCells, first=0, end=0;
    uint16_t next[maxCells],queue[maxCells];
    const Arena* source=nullptr;
    unsigned toward(const Arena& field,unsigned from,unsigned goal){
        if(source!=&field||destination!=goal){
            source=&field;
            destination=goal;
            for(unsigned k=0;k<field.total;k++)next[k]=maxCells;
            first=0;end=1;
            queue[0]=next[goal]=goal;
        }
        while(next[from]==maxCells && first<end){
            unsigned cell=queue[first++];
            for(auto n:field.cells[cell].links)if(next[n]==maxCells){
                next[n]=cell;
                queue[end++]=n;
            }
        }
        return next[from]==maxCells?from:next[from];
    }
};
Route routes[botLimit];
float squared(Vec d){return d.x*d.x+d.z*d.z;}
}
unsigned Arena::nearest(Vec p) const {
    unsigned best=0;
    float dist=10000;
    for(unsigned i=0;i<total;i++){
        float d=squared(node(i)-p);
        if(d<dist){best=i;dist=d;}
    }
    return best;
}
float Arena::height(float x,float z) const {
    if(!columns)return 0;
    float fx=limit((x+float(size))*.25f,0,float(columns)-1.001f);
    float fz=limit((z-14+float(size*11/8))*.25f,0,float(rows)-1.001f);
    unsigned i=unsigned(fz),j=unsigned(fx);
    float a=fz-float(i),b=fx-float(j);
    const float* r=heights+i*columns+j;
    return (r[0]*(1-b)+r[1]*b)*(1-a)+(r[columns]*(1-b)+r[columns+1]*b)*a;
}
bool Arena::clear(Vec a,Vec b) const {
    Vec dir=b-a;
    if(columns){
        // Hills hide: walk the line every 2.5 m and stop where it dips under the ground.
        float len=sqrtf(dir.x*dir.x+dir.z*dir.z);
        unsigned n=unsigned(len/2.5f);
        for(unsigned k=1;k<n;k++){
            Vec p=a+dir*(float(k)/float(n));
            if(p.y<height(p.x,p.z)+.05f)return false;
        }
    }
    for(unsigned i=0;i<wallCount;i++){
        const auto& w=walls[i];
        if(a.y>w.height&&b.y>w.height)continue;
        if(trace(a,dir,w)<1)return false;
    }
    return true;
}
namespace {
float angle(float a){return atan2f(sinf(a),cosf(a));}
Sound hitSound(unsigned map){return map==1||map==2?HitDirt:HitStone;}
constexpr Vec shoulder{0,1.48f,0};
}
float Arena::roof(Vec p) const {
    float low=1e6f;
    for(unsigned i=0;i<roofCount;i++){
        const auto& r=roofs[i];
        if(fabsf(p.x-r.x)<r.w*.5f&&fabsf(p.z-r.z)<r.d*.5f&&r.height<low)low=r.height;
    }
    return low;
}
bool Arena::load(FILE* f){
    static_assert(sizeof(Weapon)==76&&sizeof(Point)==24);
    if(fread(&total,4,1,f)!=1||total<2200||total>maxCells||
       fread(cells,sizeof(Point),total,f)!=total)return false;
    for(unsigned i=0;i<total;i++){
        if(!(fabsf(cells[i].x)<=float(size)-1 && fabsf(cells[i].z-14)<=float(size*11/8)-1))return false;
        for(auto n:cells[i].links)if(n>=total)return false;
    }
    if(fread(&columns,4,1,f)!=1||fread(&rows,4,1,f)!=1||columns*rows>maxHeights||
       (columns&&(columns!=unsigned(size)/2+1||rows!=unsigned(size*11/8)/2+1))||
       fread(heights,4,columns*rows,f)!=columns*rows)return false;
    for(unsigned k=0;k<columns*rows;k++)if(!(heights[k]>=0&&heights[k]<60))return false;
    for(auto& path:routes)path.destination=maxCells;
    // Refuse a damaged graph that would leave a bot on an isolated island.
    for(unsigned i=1;i<total;i++)if(routes[0].toward(*this,i,0)==i)return false;
    return true;
}
bool loadWeapons(FILE* f){
    if(fread(weapons,sizeof weapons,1,f)!=1)return false;
    for(auto& w:weapons)if(w.name[15]||!w.capacity||w.capacity>90||!w.pellets||w.pellets>9||!w.burst||w.burst>3||w.reload<20||w.reload>300||
        !w.interval||w.interval>90||!w.power||w.power>150||!(w.zoom>0&&w.zoom<.8f)||!(w.climb>=0&&w.climb<.05f)||!(w.pull>=0&&w.pull<.05f)||
        !(w.handling>.03f&&w.handling<.3f)||!(w.range>=2&&w.range<200)||w.chamber>1||w.empty>120)return false;
    return true;
}
unsigned Game::random(){seed=1664525u*seed+1013904223u;return seed>>8;}
unsigned Game::maxKills() const {
    unsigned high=kills;
    for(auto& b:bots)if(b.kills>high)high=b.kills;
    return high;
}
unsigned Game::sideScore(int team) const {
    unsigned points=team==0?kills:0;
    for(int i=0;i<botCount();++i)if(side(i)==team)points+=bots[i].kills;
    return points;
}
unsigned Game::teamScore(bool ours) const {
    if(control())return points[ours?0:1];
    unsigned points=ours?kills:0;
    for(int i=0;i<botCount();++i)if(ally(i)==ours)points+=bots[i].kills;
    return points;
}
unsigned Game::survivors() const {
    unsigned alive=hp>0;
    for(int i=0;i<botCount();++i)alive+=bots[i].hp>0;
    return alive;
}
bool Game::finished() const {
    if(last())return hp<=0 || survivors()<=1;
    if(timed())return false;
    if(triad())return sideScore(0)>=20||sideScore(1)>=20||sideScore(2)>=20;
    if(control())return points[0]>=60||points[1]>=60;
    if(teams()){unsigned cap=battle()?75:sized()?30*crew/6:30;return teamScore(true)>=cap||teamScore(false)>=cap;}
    return maxKills()>=15;
}
void Game::startMatch(){
    constexpr Vec spawns[]={{-3,0,10},{3,0,15},{-21,0,17},{24,0,22},{0,0,38},{9,0,-13},
        {-22,0,-12},{19,0,45},{-24,0,43},{18,0,3},{-11,0,24}};
    constexpr Vec scattered[]={{-23,0,9},{22,0,8},{-16,0,32},{18,0,37},{-2,0,49},{14,0,-19},
        {-26,0,-17},{26,0,-5},{-24,0,48},{23,0,49},{-9,0,2}};
    constexpr Vec pairs[]={{5,0,-6},{-24,0,31},{-18,0,36},{23,0,36},{27,0,31}};
    auto scale=[&](Vec p){return Vec{p.x*extent(),0,14+(p.z-14)*extent()};};
    {
        // Six supply caches spread over the arena: ammunition, bandages, a kit.
        constexpr Vec caches[]={{-18,0,0},{18,0,6},{0,0,24},{-20,0,36},{20,0,42},{0,0,-8}};
        constexpr unsigned kinds[]={0,1,0,2,0,1};
        for(int k=0;k<6;k++){
            auto& p=pickups[10+k];
            p={arena().node(arena().nearest(scale(caches[k]))),kinds[k],1,0,true};
        }
    }
    if(control()){
        constexpr Vec positions[]={{-23,0,9},{0,0,14},{23,0,19}};
        for(int i=0;i<3;i++)posts[i].cell=arena().nearest(scale(positions[i]));
    }
    if(grand()){
        // The plane crosses the island on a random heading; everyone jumps from it.
        float a=float(random()%6283)*.001f;
        planeDir={sinf(a),0,cosf(a)};
        planeFrom=Vec{0,0,14}-planeDir*430;
        planeTime=0;sky=1;
        feet=planeAt();velocity={};
        eye.pos=feet+Vec{0,1.7f,0};eye.yaw=atan2f(planeDir.x,planeDir.z);eye.pitch=-.35f;
        centerCell=arena().nearest({0,0,14});
        center=ringFrom=ringTo=arena().node(centerCell);
        ring=ringStart=ringEnd=430;phase=0;
        owned=1u<<9;gun=9;
        for(auto& t:tier)t=0;
        scatterLoot();
        // Supply crates fall near the first circle.
        for(int i=0;i<5;i++){
            float b=float(random()%6283)*.001f,r=60+float(random()%160);
            supplies[i]=arena().node(arena().nearest(center+Vec{r*sinf(b),0,r*cosf(b)}));
        }
    }else if(royale()){
        feet=arena().node(arena().nearest(scale({-2,0,-21})));
        eye.pos=feet+Vec{0,1.7f,0};
        centerCell=arena().nearest({0,0,14});
        center=arena().node(centerCell);
        constexpr Vec drops[]={{-2,0,-17},{-19,0,9},{19,0,24},{-6,0,39},{9,0,6}};
        for(int i=0;i<5;i++)supplies[i]=arena().node(arena().nearest(scale(drops[i])));
    }
    constexpr Vec squads[]={{-8,0,-3},{9,0,-4},{-20,0,-7},{20,0,-8},{0,0,4},
        {-16,0,33},{0,0,29},{16,0,31},{-24,0,24},{24,0,25},{7,0,39}};
    for(int i=0;i<botCount();i++){
        auto& b=bots[i];
        Vec start=triad()?pairs[i]:teams()?squads[i%squad]:last()?scattered[i%squad]:spawns[i%squad];
        if(grand()){
            // They jump along the plane's track and glide up to 170 m to the side,
            // landing at least 25 m apart over the first half minute.
            float along=0;
            for(int attempt=0;attempt<40;attempt++){
                along=float(int(random()%660)-330);
                float off=(20+float(random()%150))*(random()%2?1.f:-1.f);
                Vec side{planeDir.z,0,-planeDir.x};
                start=arena().node(arena().nearest(Vec{0,0,14}+planeDir*along+side*off));
                bool apart=true;
                for(int j=0;j<i&&apart;j++)apart=squared(bots[j].pos-start)>625;
                if(apart)break;
            }
            b.cell=b.next=arena().nearest(start);b.goal=random()%arena().total;
            b.pos=b.last=arena().node(b.cell);b.yaw=float(random()%628)*.01f;b.cooldown=60+random()%54;
            unsigned leave=unsigned((along+430)/.75f)+random()%50;
            b.jump=planeFrom+planeDir*((float(leave)*.75f))+Vec{0,180,0};
            b.land=leave+1060+random()%160;
            continue;
        }
        if(battle()||(sized()&&crew!=6)){
            // Bigger teams: ours around the south squad posts, theirs in the north, each
            // further wave a few metres behind the last.
            int mates=battle()?9:int(crew)-1;
            bool ours=i<mates;
            int k=ours?i:i-mates,wave=k/(ours?5:6);
            start=ours?squads[k%5]:squads[5+k%6];
            start=start+Vec{3.5f*float(wave),0,(ours?-1.f:1.f)*4.f*float(wave)};
        }
        b.cell=b.next=arena().nearest(scale(start));b.goal=random()%arena().total;
        b.pos=arena().node(b.cell);
        b.yaw=atan2f(-b.pos.x,14-b.pos.z);
        b.cooldown=60+random()%54;
    }
}
bool Game::shotAtRivals(Vec dir,float distance,unsigned pellet,bool final){
    int target=-1;
    bool head=false,legs=false;
    // Real rounds fall: half g t squared over the flight at the weapon's muzzle velocity.
    constexpr float muzzle[weaponCount]={880,400,820,400,850,880,900,850,800,360,420,60};
    for(int i=0;i<botCount();i++){
        auto& b=bots[i];
        if(b.respawn||ally(i)||step<b.land)continue;
        for(int j=0;j<3;j++){
            Vec delta=b.pos+Vec{0,j==0?1.66f:j==1?1.22f:.55f,0}-eye.pos;
            float flight=delta.length()/muzzle[gun];
            delta.y+=4.9f*flight*flight;
            float along=delta.dot(dir);
            if(along<=0||along>=distance)continue;
            Vec offset=delta-dir*along;
            float radius=j==0?.158f:j==1?.278f:.205f;
            if(squared(offset)>radius*radius||fabsf(offset.y)>(j==0?.17f:j==1?.295f:.40f))continue;
            distance=along;head=j==0;target=i;legs=j==2;
            break;
        }
    }
    spark=eye.pos+dir*distance;
    if(target<0){if(final)strike(dir,distance,pellet);return false;}
    auto& b=bots[target];
    ++hits;heads+=head;marker=12;
    if(pellet<2)play(head?Helmet:Body,{1/(1+.05f*distance),0,1,1,distance*.004f});
    b.stagger=6;
    const auto& w=weapons[gun];
    float loss=limit((distance-w.range)/w.range*.35f,0,w.pellets>1?.75f:.45f);
    b.hp-=int(weapons[gun].power*(head?3.f:legs?.75f:1.f)*(1-loss)*through*(1+.1f*tier[gun]));
    b.heard=132;b.memory=feet;
    // Badly hurt, a bot breaks off and falls back ten metres away from the shooter, once.
    if(b.hp>0&&b.hp<45&&!b.retreated){
        Vec away=b.pos-feet;
        float n=sqrtf(away.x*away.x+away.z*away.z);
        if(n>.1f){
            b.goal=arena().nearest(b.pos+Vec{away.x/n,0,away.z/n}*10);
            b.retreated=true;
        }
    }
    // Enemies of the Pouvoirs mode answer a hit with a burst of speed.
    if(mode==Mode::Powers&&b.hp>0&&!b.evade&&random()%100<45){b.dodge=21;b.evade=180;}
    if(b.hp<=0){b.respawn=114;++kills;score+=head?150:100;frag=64;hear(Fall,b.pos,.9f,30);drop(b.pos,random());}
    else score+=10;
    return true;
}
void Game::collect(Vec pos,int& health,bool player){
    if(health<=0||health>100)return;
    for(int k=0;k<5;k++){
        if((collected&(1u<<k))||squared(pos-supplies[k])>1.16f)continue;
        if(!arena().clear(pos+shoulder,supplies[k]+Vec{0,.4f,0}))continue;
        collected|=1u<<k;
        health+=40;
        if(player){protectionNotice=96;play(MagIn,{.6f,0,.8f});play(Cloth);}
        return;
    }
}
// One damage pulse per second outside the ring. No regeneration in the storm.
// Six phases: hold, then the storm closes on a new circle inside the last one.
void Game::closeRing(){
    constexpr float radii[]={430,250,150,90,48,20,0};
    float total=float(duration()),t=float(step)/total;
    unsigned k=0;
    while(k<6&&t>=.10f+.14f*float(k))++k;
    if(k!=phase){
        phase=k;
        ringFrom=ringTo;ringStart=radii[k-1];ringEnd=radii[k];
        float room=(ringStart-ringEnd)*.8f,a=float(random()%6283)*.001f,r=room*sqrtf(float(random()%1000)*.001f);
        centerCell=arena().nearest(ringFrom+Vec{r*sinf(a),0,r*cosf(a)});
        ringTo=arena().node(centerCell);
        if(phase>1)play(Ready);
    }
    if(!phase){ring=radii[0];center=ringFrom;return;}
    float shrink=limit((t-(.10f+.14f*float(phase-1)))/.07f,0,1);
    ring=ringStart+(ringEnd-ringStart)*shrink;
    center=ringFrom+(ringTo-ringFrom)*shrink;
}
bool Game::storm(){
    if(grand())closeRing();
    if(step%60)return false;
    if(grand()&&sky)return finished();
    if(exposed(feet)){
        hp-=step<duration()-900?12:25;
        rest=90;
        if(hp<=0)++deaths;
    }
    for(int i=0;i<botCount();i++){
        auto& b=bots[i];
        if(!b.respawn&&exposed(b.pos)){
            b.hp-=step<duration()-900?12:25;
            if(b.hp<=0)b.respawn=114;
        }
    }
    return finished();
}
void Game::capturePosts(){
    for(auto& post:posts){
        Vec target=arena().node(post.cell);
        auto inside=[&](Vec p){
            return squared(p-target)<=3.5f*3.5f&&arena().clear(p+shoulder,target+shoulder);
        };
        bool blue=!revive&&inside(feet),red=false;
        for(int i=0;i<botCount();i++){
            if(bots[i].respawn||!inside(bots[i].pos))continue;
            if(ally(i))blue=true;else red=true;
        }
        post.contested=blue&&red;
        if(blue!=red){
            post.progress+=blue?1:-1;
            if(post.progress>=180){post.owner=1;post.progress=180;}
            if(post.progress<=-180){post.owner=-1;post.progress=-180;}
            if(!post.progress)post.owner=0;
        }
        if(step%120==0&&post.owner&&!post.contested){
            unsigned& score=points[post.owner<0];
            if(timed()||score<60)++score;
        }
    }
}
void Game::ai(){
    if(control()){
        capturePosts();
        if(finished()){screen=Screen::Score;return;}
    }
    if(royale()){
        if(protectionNotice)--protectionNotice;
        if(storm()){screen=Screen::Score;return;}
        collect(feet,hp,true);
        for(int i=0;i<botCount();i++)collect(bots[i].pos,bots[i].hp,false);
    }
    if(damage)--damage;
    if(frag)--frag;
    if(rest)--rest;
    // The body steadies itself up to 60; beyond that it takes bandages or a kit.
    else if(hp>0&&hp<60&&step%2==0)++hp;
    auto spawn=[&](int owner){
        float best=-1e9f;
        unsigned cell=0;
        for(int attempt=0;attempt<48;attempt++){
            unsigned candidate=random()%arena().total;
            Vec p=arena().node(candidate);
            float separation=10000;
            for(int j=0;j<=playerId;j++){
                if((j!=playerId&&j>=botCount())||owner==j||(j==playerId?revive:bots[j].respawn))continue;
                Vec opponent=j==playerId?feet:bots[j].pos;
                separation=fminf(separation,squared(opponent-p));
            }
            // Prefer a covered approach within running distance of action.
            float value=separation<100?separation-500:-fabsf(sqrtf(separation)-17.f);
            if(value<=best)continue;
            for(int j=0;j<=playerId;j++){
                if(owner==j||(j!=playerId&&j>=botCount())||side(j)==side(owner))continue;
                if(j==playerId?revive:bots[j].respawn)continue;
                Vec enemy=j==playerId?eye.pos:bots[j].pos+shoulder;
                if(squared(p-enemy)<26*26&&arena().clear(p+shoulder,enemy))value-=18;
            }
            if(value>best){best=value;cell=candidate;}
        }
        return cell;
    };
    if(revive&&!--revive){
        feet=arena().node(spawn(playerId)); velocity={};
        eye.pos=feet+Vec{0,1.7f,0};eye.yaw=atan2f(-feet.x,14-feet.z);eye.pitch=0;
        hp=100;damage=rest=0;ads=crouch=kick=spring=0;slide=flash=swap=reload=0;
        stance=vault=rush=slamming=0;lying=eye.roll=fovKick=0;grounded=true;boosted=false;
        grenades[0]=grenades[1]=2;cook=throwing=flashed=0;
        heat=climbLeft=pullLeft=rise=sprint=dip=lagX=lagY=tilt=0;heading=eye.yaw;
        refill();
        ammo=stock[gun];burstLeft=casing=0;
    }
    for(int i=0;i<botCount();i++){
        auto& b=bots[i];
        if(step<b.land)continue;          // still under its canopy
        if(b.respawn){
            if(last()&&b.respawn<=2)continue;
            if(!--b.respawn){
                unsigned tally=b.kills;
                b=Rival{};b.kills=tally;
                b.cell=b.next=spawn(i);b.goal=random()%arena().total;b.pos=arena().node(b.cell);
                b.yaw=atan2f(-b.pos.x,14-b.pos.z);
                b.cooldown=32;
            }
            continue;
        }
        if(b.cooldown)--b.cooldown;
        if(b.heard)--b.heard;
        if(b.stagger)--b.stagger;
        if(b.muzzle)--b.muzzle;
        if(b.radar)--b.radar;
        if(b.dodge)--b.dodge;
        if(b.blind){--b.blind;b.enemy=-1;b.focus=0;}
        if(b.chill)--b.chill;
        if(b.burn){
            // On fire: a little damage every sixth of a second, credited to the player.
            --b.burn;
            if(b.burn%10==0&&!b.respawn){
                b.hp-=4;
                if(b.hp<=0){b.respawn=114;b.burn=0;++kills;score+=100;frag=64;hear(Fall,b.pos,.9f,30);drop(b.pos,random());
                    if(finished()){screen=Screen::Score;return;}}
            }
        }
        if(!b.mag&&b.cooldown==40){
            constexpr unsigned kitBox[squad]={30,40,27,30,75,30,40,27,75,30,40};
            b.mag=kitBox[i%squad];hear(MagIn,b.pos,.8f,22);
        }
        if(b.evade)--b.evade;
        auto alive=[&](int j){return j==playerId?!revive:!bots[j].respawn&&step>=bots[j].land;};
        auto centre=[&](int j){return j==playerId?eye.pos-Vec{0,.17f,0}:bots[j].pos+shoulder;};
        Vec origin=b.pos+shoulder;
        if(b.enemy>=0&&!alive(b.enemy)){b.enemy=-1;b.focus=0;}
        if((step+i)%6==0&&!b.blind){
            float best=38*38;
            int chosen=-1;
            for(int j=0;j<=playerId;j++){
                if((j!=playerId&&j>=botCount())||i==j||side(i)==side(j)||!alive(j))continue;
                Vec pos=centre(j),r=pos-origin;
                float d=squared(r);
                if((j==playerId?flash>0:bots[j].muzzle>0)&&d<15*15){
                    b.memory=pos;b.heard=100;
                }
                if(d>best||d<.01f)continue;
                float facing=r.x*sinf(b.yaw)+r.z*cosf(b.yaw);
                if(facing<.37f*sqrtf(d)||!arena().clear(origin,pos))continue;
                chosen=j;best=d;
            }
            if(chosen!=b.enemy)b.focus=0;
            b.enemy=chosen;
            if(chosen>=0){b.memory=centre(chosen);b.heard=84;}
        }
        if(b.cell==b.next){
            if(b.heard&&b.enemy<0)b.goal=arena().nearest(b.memory);
            if(b.hp<45&&b.focus>20&&b.enemy>=0){
                float best=1e6f;
                for(int sample=0;sample<32;sample++){
                    unsigned cell=random()%arena().total;
                    Vec spot=arena().node(cell);
                    float cost=squared(spot-b.pos);
                    if(cost<best&&!arena().clear(b.memory,spot+shoulder)){
                        b.goal=cell;best=cost;
                    }
                }
            }
            if(b.cell==b.goal)b.goal=random()%arena().total;
            if(royale()){
                float safe=fmaxf(1.02f,radius()-4);
                if((b.pos-center).length()>safe)b.goal=centerCell;
                else if((arena().node(b.goal)-center).length()>safe){
                    // Stay inside the closing zone while patrolling nearby portals.
                    b.goal=b.cell;
                    for(int attempt=0;attempt<8;++attempt){
                        auto to=arena().cells[b.cell].links[(attempt+i+step/20)%8];
                        if(to!=b.cell&&(arena().node(to)-center).length()<=radius()){
                            b.goal=to;break;
                        }
                    }
                    if(b.goal==b.cell)b.goal=centerCell;
                }
            }
            if(control()){
                // Split up for the opening, rotate to an unsecured flag when held.
                int target=ally(i)?i%3:(i-5)%3;
                int camp=ally(i)?1:-1;
                for(int j=0;j<2&&posts[target].owner==camp&&!posts[target].contested;j++)
                    target=(target+1)%3;
                auto cell=posts[target].cell;
                b.goal=cell;
                if(b.cell==cell){
                    for(int j=0;j<8;j++){
                        unsigned n=arena().cells[cell].links[(i+j+step/30)%8];
                        if(n!=cell){b.goal=n;break;}
                    }
                }
            }
            b.next=routes[i].toward(arena(),b.cell,b.goal);
        }
        Vec d=arena().node(b.next)-b.pos;
        float len=sqrtf(squared(d));
        bool tracking=b.enemy>=0;
        Vec aim=b.heard?b.memory-b.pos:d;
        float error=angle(atan2f(aim.x,aim.z)-b.yaw);
        b.yaw=angle(b.yaw+limit(error,-.078f,.078f));
        float advance=(tracking?1.48f:3.34f)*(b.dodge?2.6f:1)*(b.blind?.45f:1)*(b.chill?.4f:1);
        if(len<=advance/60){b.cell=b.next;b.pos=arena().node(b.next);}
        else b.pos=b.pos+d*(advance/(60*len));
        float footYaw=angle(atan2f(d.x,d.z)-b.yaw);
        bool reverse=fabsf(footYaw)>1.57f;
        if(reverse)footYaw=angle(footYaw+3.14159265f);
        b.legs+=limit(limit(footYaw,-1.05f,1.05f)-b.legs,-.11f,.11f);
        b.speed=advance;
        int pace=int(floorf(b.phase/3.14159265f));
        b.phase+=advance*(reverse?-.066f:.066f);
        if(int(floorf(b.phase/3.14159265f))!=pace){
            // Opponents can be located by ear. Friendly boots stay discreet.
            float gain=(tracking?.45f:.95f)*(ally(i)?.5f:1.f);
            unsigned ground=unsigned(surface(b.pos));
            hear(Heel0+ground,b.pos,gain,18);
            hear(Toe0+ground,b.pos,gain*.8f,11);
        }
        if(!tracking)continue;
        ++b.focus;
        {
            // A frag lobbed at a target out of easy reach, once per life.
            Vec at=centre(b.enemy);
            float dx=at.x-b.pos.x,dz=at.z-b.pos.z,flat=sqrtf(dx*dx+dz*dz);
            if(b.grenade&&b.focus>50&&flat>9&&flat<24&&random()%260==0){
                float time=flat/13+.25f;
                Vec toss{dx/time,((at.y-1.2f)-shoulder.y+4.9f*time*time)/time,dz/time};
                launch(1,origin+Vec{0,.2f,0},toss,unsigned(time*60)+45,i);
                b.grenade=0;b.cooldown=40;
                hear(Pin,b.pos,.8f,14);
                continue;
            }
        }
        if(b.cooldown||b.focus<36-difficulty*8||fabsf(error)>.15f)continue;
        Vec point=centre(b.enemy);
        if(!arena().clear(origin,point))continue;
        b.cooldown=11+random()%7;b.muzzle=6;b.radar=35;
        if(b.mag)--b.mag;
        if(!b.mag){
            // Empty: two and a half seconds to change magazines, and it can be heard.
            b.cooldown=150;
            hear(MagOut,b.pos,.8f,22);
        }
        float distance=(point-origin).length();
        Vec offset=b.pos-eye.pos;
        if(b.focus%2==0||elements()){
            // Every other round glows; a miss passes close by. In Éléments, every cast is a fire bolt.
            Vec end=point+(random()%1000>=500?Vec{(float(random()%100)-50)*.012f,.2f,0}:Vec{});
            tracer(origin+Vec{0,.05f,0},end,elements()?1:0);
        }
        {
            // Near: the weapon itself. Far: pressure and echo, late by the speed of sound.
            constexpr unsigned kit[squad]={0,1,5,0,4,0,1,5,4,0,1};
            float away=offset.length(),far=limit((away-9)/26,0,1);
            if(elements())hear(Cast,b.pos,(1-.7f*far)*1.1f,90);
            else{
                hear(Shot0+kit[i%squad],b.pos,(1-.85f*far)*1.15f,90);
                hear(Far,b.pos,.25f+.95f*far,190,kit[i%squad]==1?1.12f:kit[i%squad]==4?.92f:1);
            }
        }
        float accuracy=limit(.53f+.105f*difficulty-distance*.018f,.12f,.88f);
        if(float(random()%1000) >= accuracy*1000){
            if(b.enemy==playerId){
                // The crack of a near miss outruns the report.
                float side=(offset.x*cosf(eye.yaw)-offset.z*sinf(eye.yaw))/fmaxf(1,offset.length());
                play(Whiz,{1,side*.8f,1,1,distance*.0012f});
                if(b.focus%3==0)hear(hitSound(mapIndex()),feet+Vec{side,0,0},.5f,20);
            }
            continue;
        }
        int& health=b.enemy==playerId?hp:bots[b.enemy].hp;
        health-=b.enemy==playerId&&on(Power::Guard)?7:22;
        if(b.enemy==playerId){
            damage=20;rest=152;bearing=atan2f(offset.x,offset.z);play(Hurt);dip+=.020f;
            // Flinch: a hit knocks the aim a little.
            eye.pitch+=.009f;eye.yaw+=(step%2?.007f:-.007f);
        }
        else bots[b.enemy].stagger=5;
        if(health<=0){
            ++b.kills;
            if(b.enemy==playerId){++deaths;revive=94;flash=marker=0;}
            else bots[b.enemy].respawn=114;
            b.enemy=-1;b.focus=0;
            if(finished()){screen=Screen::Score;return;}
        }
    }
    if(finished())screen=Screen::Score;
}
}
namespace bm {
void Game::showRivals(const Matrix& view,Vec light,bool heat) const {
    // Thermal signatures: depth squeezed in front of the scenery, behind the weapon.
    Matrix vp=view;
    if(heat)for(int k=0;k<4;k++)vp.m[4*k+2]=.02f*vp.m[4*k+2]+.36f*vp.m[4*k+3];
    for(int i=0;i<botCount();i++){
        Rival b=bots[i];
        if(step<b.land){
            // Up in the air: free fall, then the canopy, gliding from the plane to its spot.
            if(heat)continue;
            float left=float(b.land-step),y=left>870?80+(left-870)*.52f:left*5.5f/60;
            float glide=limit(1-left/1100.f,0,1);
            Vec at=b.jump+(b.pos-b.jump)*glide;at.y=b.pos.y+fminf(y,180);
            if((at-eye.pos).length()>700)continue;
            Matrix body=vp*move(at)*turn(atan2f(b.pos.x-b.jump.x,b.pos.z-b.jump.z));
            if(left<=870)scene.show(118,body*move({0,1.45f,0}),light,-.0032f);
            if(left>870)body=body*turn(0,-1.2f);
            scene.show(110,body,light,-.0032f);
            continue;
        }
        if(b.respawn&&b.respawn<32)continue;
        if(heat&&(ally(i)||b.respawn))continue;
        if(on(Power::Stasis)&&!b.respawn){
            Vec step=b.pos-b.last;
            if(step.length()<1)b.pos=b.last+step*timeCarry;
        }
        float fall=b.respawn?limit((114-b.respawn)/29.f,0,1):0;
        fall=fall*fall;
        Vec d=b.pos-eye.pos;
        float front=d.dot(eye.forward());
        float lateral=d.x*cosf(eye.yaw)-d.z*sinf(eye.yaw);
        if(front< -1.65f||fabsf(lateral)>1.1f*front+2.4f)continue;
        if(!heat&&!arena().clear(eye.pos,b.pos+Vec{0,1.8f,0})&&!arena().clear(eye.pos,b.pos+shoulder)
          &&!arena().clear(eye.pos,b.pos+Vec{0,.45f,0}))continue;
        Matrix root=vp*move(b.pos)*turn(b.yaw);
        if(!heat)scene.show(36,root,light);
        if(ally(i)&&!b.respawn){
            // A depth-tested cyan tab marks a teammate even at long range.
            Matrix tab=vp*move(b.pos+Vec{0,2.01f,0})*turn(eye.yaw);
            tab.m[0]*=.24f;tab.m[1]*=.24f;tab.m[2]*=.24f;tab.m[3]*=.24f;
            tab.m[4]*=.062f;tab.m[5]*=.062f;tab.m[6]*=.062f;tab.m[7]*=.062f;
            scene.show(9,tab*move({-.5f,0,0}),{.18f,.89f,1.0f},0);
        }
        float walk=b.speed>0&&!b.respawn?sinf(b.phase):0;
        float stride=b.speed*.142f;
        float bend=.043f*fabsf(walk)*stride;
        root=root*move({0,.245f*fall-bend,0})*turn(0,(i%2?1.54f:-1.55f)*fall,.18f*fall);
        constexpr Vec colors[]={{1.05f,1.01f,.96f},{.79f,.89f,1.02f},{1.17f,1.09f,.93f},
            {.95f,1.08f,1.01f},{.84f,.87f,.9f},{1.12f,1.03f,.88f}};
        Vec tint=triad()&&side(i)==2?Vec{1.31f,1.14f,.46f}:(teams()||triad())?(ally(i)?Vec{.57f,1.06f,1.49f}:Vec{1.24f,.86f,.69f}):colors[i%6];
        Vec tone=Vec{light.x*tint.x,light.y*tint.y,light.z*tint.z}*(b.stagger?1.28f:1.04f);
        if(heat){float pulse=.9f+.1f*sinf(step*.21f+i);tone=Vec{3.4f,1.35f,.36f}*pulse;}
        else if(b.chill)tone=Vec{tone.x*.7f,tone.y*.88f,tone.z*1.45f};
        Matrix torso=root*move({0,1,0})*turn(.037f*walk,.016f*b.stagger-(b.muzzle?.04f:0))*move({0,-1,0});
        // Full detail within 10 m, coarser to 30 m, and only for the six nearest: a 10 vs 10 crowd stays in budget.
        unsigned nearer=0;
        for(int j=0;j<botCount();j++)if(j!=i&&!bots[j].respawn){Vec e=bots[j].pos-eye.pos;if(e.dot(e)<d.dot(d))++nearer;}
        unsigned lod=d.dot(d)>100?50:0;
        // Past 30 m, or beyond the four nearest: one plain mesh for the body and one per leg.
        bool far=!heat&&(d.dot(d)>900||nearer>=4);
        if(far)scene.show(110,torso,tone);
        else{
            scene.show(lod+30,torso,tone);
            scene.show(lod+31,torso*move({0,1.55f,.08f})*turn(-.045f*walk)*move({0,-1.55f,-.08f}),tone);
        }
        if(b.muzzle>3&&!heat&&!elements())scene.show(37,torso,{2,1.6f,1},0);
        if(b.burn&&!heat&&!b.respawn){
            // Flames on a burning body.
            float f=.8f+.2f*sinf(step*.9f+i);
            for(int k=0;k<4;k++){
                float t=fmodf(step*.05f+k*.25f,1.f),size=.7f-.3f*t;
                Vec at=b.pos+Vec{.12f*sinf(k*2.4f+i),.75f+.15f*k+.55f*t,.1f*cosf(k*1.7f+i)};
                Matrix m=vp*move(at)*turn(eye.yaw,eye.pitch,eye.roll+k*1.9f+step*.03f);
                for(int j=0;j<12;j++)m.m[j]*=size;
                scene.glow(m,Vec{1,.5f+.4f*(1-t),.12f}*(.45f*(1-t)+.05f)*f);
            }
        }
        for(int leg=0;leg<2;leg++){
            float phase=(leg?1.f:-1.f)*walk;
            float lift=fmaxf(0,(leg?1.f:-1.f)*cosf(b.phase))*stride;
            Matrix thigh=root*turn(b.legs)*move({0,.875f,0})*turn(0,phase*stride+.5f*lift)*move({0,-.875f,0});
            Matrix shin=thigh*move({0,.485f,.02f})*turn(0,-lift*1.38f)*move({0,-.485f,-.02f});
            if(far){scene.show(111+leg,thigh,tone);continue;}
            scene.show(lod+32+leg*2,thigh,tone);
            scene.show(lod+33+leg*2,shin,tone);
        }
    }
}
}
