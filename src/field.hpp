#pragma once
#include "diagnostic.hpp"
#include <cmath>
#include <cstdio>

namespace bm {
struct Vec {
    float x=0,y=0,z=0;
    Vec operator+(Vec r) const {return {x+r.x,y+r.y,z+r.z};}
    Vec operator-(Vec r) const {return {x-r.x,y-r.y,z-r.z};}
    Vec operator*(float f) const {return {x*f,y*f,z*f};}
    float dot(Vec v) const {return x*v.x+y*v.y+z*v.z;}
    float length() const {return sqrtf(dot(*this));}
};
inline float limit(float x,float low,float high) {return x<low?low:x>high?high:x;}
struct Matrix { float m[16]; };
Matrix operator*(const Matrix& a,const Matrix& b);
Matrix move(Vec p);
Matrix turn(float yaw,float pitch=0,float roll=0);
Matrix lens(float fov,float far=300);
struct Vertex { Vec position, color; float u,v; };
struct Primitive { unsigned model, texture, count; };
struct Cover {float x,z,w,d,height;};
constexpr unsigned maxWalls=1400,maxBatches=6144,weaponCount=12,maxRoofs=48,maxModels=128,mapCount=5;
// Room for the 32-player Grand Royale; the battle uses nineteen, the other modes eleven (squad).
constexpr int botLimit=31,playerId=botLimit,squad=11,legion=19;
struct Bounds { Vec center,half; bool visible(const Matrix&) const; };
constexpr unsigned maxCells=65000;
struct Point {float x,z; uint16_t links[8];};
struct Arena {
    Cover walls[maxWalls]{};
    Cover roofs[maxRoofs]{};   // undersides of roofs that are not obstacles; height = underside
    unsigned wallCount{},total{},roofCount{},size=64;   // size: half width in metres
    float roof(Vec p) const;
    Point cells[maxCells]{};
    // Relief (island only): heights on a 4 m grid from (-size, 14 - size*11/8); none elsewhere.
    static constexpr unsigned maxHeights=145*199;
    unsigned columns{},rows{};
    float heights[maxHeights]{};
    float height(float x,float z) const;
    float height(Vec p) const {return height(p.x,p.z);}
    Vec node(unsigned i) const {return {cells[i].x,height(cells[i].x,cells[i].z),cells[i].z};}
    unsigned nearest(Vec p) const;
    bool clear(Vec a,Vec b) const;
    bool load(FILE* f);
};
struct Scene {
    Arena maps[mapCount];
    unsigned first[maxModels]{},next[maxBatches]{};
    Bounds bounds[maxBatches]{};
    Primitive parts[maxBatches]{};
    unsigned batches{},triangles{},imageBytes{};
    mutable unsigned draws{},submitted{};
    bool load(const char* path="assets/field.bin");
    void show(unsigned model,const Matrix& transform,Vec gain={1,1,1},float haze=.010f,bool cull=false) const;
    // Soft additive sprites (fire, sparks, glows), drawn after the opaque pass without writing depth.
    struct Glow {Matrix transform; Vec gain; bool dark; unsigned model;};
    static constexpr unsigned maxGlows=224;
    mutable Glow glows[maxGlows]{};
    mutable unsigned glowCount{};
    // dark: the sprite darkens what is behind it instead (smoke), by the gain.
    void glow(const Matrix& transform,Vec gain,bool dark=false,unsigned model=109) const {if(glowCount<maxGlows)glows[glowCount++]={transform,gain,dark,model};}
    void flushGlows() const;
};
extern Scene scene;
bool createImage(unsigned id,unsigned w,unsigned h,unsigned levels);
void upload(unsigned id,unsigned level,unsigned w,unsigned h,const uint32_t* pixels);
bool uploadVertices(unsigned id,const Vertex* v,unsigned n);
void renderPart(unsigned id,const Matrix& transform,Vec gain,float haze);
void renderAdditive(int mode);   // 0 opaque, 1 additive, 2 darkening
bool rendererOpen();
void rendererBegin();
void rendererClose();
struct Camera {
    Vec pos{0,1.7f,0};
    float yaw=0,pitch=0,roll=0;
    Vec forward() const {return {sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};}
    Matrix view(float fov,bool sky=false,float far=300) const;
};
struct Input {
    Pad pad{};
    float dx=0,dy=0;
};
enum class Mode {Free,Teams,Last,Range,Explore,Triad,Royale,Control,Powers,Elements,Battle,Grand};
enum class Screen {Title,Playing,Pause,Score,Lobby};
// Abilities of the Pouvoirs mode, in the order of the loadout cycle.
enum class Power : unsigned {Rush,Wave,Stasis,Heat,Guard};
constexpr unsigned powerCount=5;
struct Target { Vec center; float width,phase; };
struct Weapon {
    char name[16];
    unsigned capacity,interval,reload,power;
    float kick,spread,zoom;
    unsigned pellets,burst;
    // Muzzle climb and lateral pull that the player has to hold down, in radians
    // per shot. Aiming speed per tick, metres before damage falls off.
    float climb,pull,handling,range;
    unsigned chamber,empty;   // keeps a round chambered; extra ticks to work the bolt
};
extern Weapon weapons[weaponCount];
// How each weapon works and sits in the hands. Not part of the data file.
enum class Action : unsigned {Magazine,Pump,Belt,Bolt,Revolver,Launcher};
struct Look {
    unsigned body,part;   // models: receiver and the part that moves on reload
    Vec muzzle;           // flash origin relative to the flash mesh at z=.853
    float distance,back;  // armory preview framing
    Vec arms,swing;       // offset of the support arm, path of the moving part
    Action action;
    float heavy,tail,brass;
    unsigned shot;        // Sound of the report
    int scope;            // reflection model for the sight glass, -1 if none
};
extern const Look looks[weaponCount];
// Rockets and grenades in flight, and the blasts they leave.
struct Missile { Vec pos{},vel{}; unsigned kind=0,fuse=0; bool live=false; int owner=-1; };
struct Blast { Vec at{}; unsigned age=99,kind=0; };
// Ammunition can, bandage pack, medical kit. Fixed caches come back, drops expire.
enum class Supply : unsigned {Ammo,Bandage,Medkit};
struct Pickup { Vec pos{}; unsigned kind=0,life=0,wait=0; bool cache=false; };
struct Rival {
    Vec pos{},memory{},last{};
    Vec jump{};                 // Grand Royale: where it left the plane
    unsigned land=0;            // and the tick it touches down
    float yaw=0,phase=0,speed=0,legs=0;
    int hp=100,enemy=-1;
    unsigned cell=0,next=0,goal=0,cooldown=0,respawn=0,focus=0,heard=0,kills=0,muzzle=0,stagger=0,radar=0,dodge=0,evade=0,blind=0,grenade=1,mag=30,burn=0,chill=0;
    bool retreated=false;
};
enum class Surface : unsigned {Concrete,Gravel,Mud,Wood,Snow};
float trace(Vec from,Vec direction,const Cover& wall);
bool loadWeapons(FILE* file);
struct Game {
    Mode mode=Mode::Free;
    unsigned map=0;
    unsigned mapIndex() const {return review||mode==Mode::Range?0:mode==Mode::Grand?4:map;}
    bool trenches() const {return mapIndex()==1;}
    bool polar() const {return mapIndex()==2;}
    bool town() const {return mapIndex()==3;}
    bool island() const {return mapIndex()==4;}
    bool shore(Vec p) const;
    float groundHit(Vec from,Vec dir,float limit) const;   // on the island's land (same curve as scripts/art/island.py)
    float extent() const {return arena().size/32.f;}
    const Arena& arena() const {return scene.maps[mapIndex()];}
    bool review=false,holster=false;
    unsigned row=0;
    unsigned minutes=0;  // Zero keeps Express rules for short replays.
    void openLobby(){screen=Screen::Lobby;minutes=10;}
    bool timed() const {return minutes&&match()&&!review;}
    bool explore() const { return mode==Mode::Explore; }
    bool match() const { return mode!=Mode::Range&&!explore(); }
    bool control() const {return mode==Mode::Control;}
    bool teams() const {return mode==Mode::Teams||mode==Mode::Powers||mode==Mode::Elements||battle()||control();}
    bool battle() const {return mode==Mode::Battle;}
    bool powers() const {return mode==Mode::Powers||mode==Mode::Elements||explore();}
    bool elements() const {return mode==Mode::Elements;}
    struct Post {
        unsigned cell=0;
        int progress=0,owner=0;
        bool contested=false;
        Vec tint() const {return owner==1?Vec{.16f,.76f,1}:owner==-1?Vec{1,.27f,.12f}:Vec{1,.81f,.46f};}
    };
    Post posts[3]{};
    unsigned points[2]{};
    void capturePosts();
    bool triad() const {return mode==Mode::Triad;}
    bool royale() const {return mode==Mode::Royale||grand();}
    bool grand() const {return mode==Mode::Grand;}
    bool last() const {return mode==Mode::Last||royale();}
    Vec center{};
    unsigned centerCell=0;
    // Grand Royale: a closing storm in phases, the drop from the plane, loot with rarity.
    float ring=0;
    Vec ringFrom{},ringTo{};
    float ringStart=0,ringEnd=0;
    unsigned phase=0;
    void closeRing();
    unsigned sky=0;            // 0 on the ground, 1 in the plane, 2 free fall, 3 under canopy
    unsigned planeTime=0;
    Vec planeFrom{},planeDir{};
    Vec planeAt() const {return planeFrom+planeDir*(float(planeTime)*.75f)+Vec{0,180,0};}
    struct Loot { Vec pos{}; unsigned char gun=0,tier=0; bool live=false; };
    Loot loot[96]{};
    unsigned owned=~0u;        // weapons in hand: all, except in the Grand Royale
    unsigned char tier[weaponCount]{};
    unsigned lootNotice=0,lootGun=0;
    void scatterLoot();
    void pickLoot(unsigned edge);
    struct Feed { int killer=-1,victim=-1; unsigned age=999; };
    Feed feed[4]{};
    void report(int killer,int victim);
    Vec supplies[5]{};
    unsigned collected=0,protectionNotice=0;
    void collect(Vec pos,int& health,bool player);
    float radius() const {return grand()?ring:58.f*extent()-(58.f*extent()-1.5f)*limit((float(step)-600)/(duration()-1500.f),0,1);}
    bool exposed(Vec p) const {return (p-center).length()>radius();}
    bool storm();
    // Players per team in the team modes: 6 (the original), 8, 9, 10, 12 or 16 (32 players).
    unsigned crew=6;
    bool sized() const {return mode==Mode::Teams||mode==Mode::Powers||mode==Mode::Elements||mode==Mode::Control;}
    int botCount() const { return grand()?botLimit:battle()?legion:sized()&&crew!=6?int(2*crew-1):triad()?5:squad; }
    int side(int i) const {
        if(triad())return i==playerId?0:(i+1)/2;
        if(teams())return i<(battle()?9:sized()?int(crew)-1:5)||i==playerId?0:1;
        return i;
    }
    bool ally(int i) const {return (triad()||teams())&&side(i)==0;}
    unsigned sideScore(int team) const;
    unsigned teamScore(bool ours) const;
    unsigned survivors() const;
    bool finished() const;
    unsigned difficulty=1,gun=0,stock[weaponCount]{30,40,12,8,75,27,5,10,20,15,6,1},seed=47;
    unsigned kills=0,deaths=0,revive=0,damage=0,rest=0,frag=0,swap=0;
    float bearing=0;
    int hp=100;
    Rival bots[botLimit]{};
    unsigned random();
    unsigned maxKills() const;
    unsigned duration() const {return timed()?minutes*3600:!match()?3600:grand()?54000:battle()?10800:teams()||triad()?7200:royale()?6300:5400;}
    void startMatch();
    void ai();
    bool shotAtRivals(Vec dir,float distance,unsigned pellet,bool final=true);
    void showRivals(const Matrix& vp,Vec light,bool heat=false) const;
    Missile missiles[8]{};
    Blast blasts[4]{};
    void launch(unsigned kind,Vec from,Vec velocity,unsigned fuse,int owner=playerId);
    void flyMissiles();
    void explode(Vec at,unsigned kind,int owner=playerId);
    // Hand grenades: 0 frag (cooked while held), 1 flash. Counts per life.
    unsigned grenades[2]{2,2},cook=0,cookKind=0,throwing=0,flashed=0;
    void throwGrenade();
    bool roomAt(Vec p) const;
    // Limited reserves in matches, refilled by ammunition cans and on respawn.
    unsigned reserve[weaponCount]{};
    Pickup pickups[16]{};
    unsigned notice=0,noticeKind=0;
    bool limited() const {return match()&&!review;}
    static unsigned startReserve(unsigned gun);
    void refill();
    void drop(Vec at,unsigned roll);
    void gather();
    Camera eye;
    bool quit=false,english=false;
    unsigned fps=0,frames=0;
    float elapsed=0,carry=0;
    Screen screen=Screen::Title;
    unsigned previous=0,pressed=0,step=0,shots=0,hits=0,heads=0,score=0,record=0;
    unsigned ammo=30,delay=0,reload=0,flash=0,marker=0,slide=0,foot=0;
    float crouch=0,ads=0,walk=0,stride=0,spring=0,kick=0;
    Vec feet{},velocity{},spark{};
    static constexpr int count=7;
    unsigned down[count]{};
    Target target(int i) const;
    void tick(Input in,float dt);
    void update(Pad p,unsigned edge);
    unsigned burstLeft=0,casing=0;
    // Weapon handling
    float heat=0,climbLeft=0,pullLeft=0,rise=0,sprint=0,dip=0,lagX=0,lagY=0,heading=0,tilt=0;
    unsigned reloadTotal=1,quiet=0;
    bool held=false,aiming=false;
    float spread() const;
    float mobility() const {return limit(1+(weapons[gun].handling-.103f)*2.2f,.88f,1.08f);}
    Surface surface(Vec p) const;
    void footstep(float effort);
    void hear(unsigned sound,Vec from,float gain,float reach,float rate=1) const;
    void strike(Vec direction,float distance,unsigned pellet);
    // Realism: bullet holes that stay, rounds through thin walls, breath when scoped.
    Vec holes[40]{};
    unsigned char holeFace[40]{};
    unsigned holeNext=0,breath=0,winded=0;
    // Dust kicked up where a round strikes: a short grey puff and a few grains.
    struct Puff { Vec at{},out{}; unsigned age=99; };
    Puff puffs[16]{};
    unsigned puffNext=0;
    // Kill streaks without dying: 3 radar, 5 mortar, 8 barrage line.
    unsigned streak=0,seenKills=0,seenDeaths=0,radarTime=0,streakNotice=0,streakKind=0;
    struct Mortar { Vec at{}; unsigned delay=0; bool live=false; };
    Mortar shells[10]{};
    void callStrike(unsigned count,float spread);
    void streaks();
    void skyDive(Pad p,unsigned edge);
    unsigned aliveMask=0,feedKills=0;
    bool feedDead=false;
    unsigned placed=0;
    void watchDeaths();
    void mark(Vec at,const Cover* wall,Vec dir);
    Vec sway() const;
    float through=1;   // damage left after a wall the round went through
    // Visible rounds, sprint stamina, weather.
    struct Tracer { Vec from{},to{}; unsigned age=99,kind=0; };
    Tracer tracers[10]{};
    unsigned tracerNext=0,stamina=360,spent=0;
    void tracer(Vec from,Vec to,unsigned kind=0);
    // Éléments mode: bare hands, eight elements on RT, energy instead of ammunition.
    // 0 flame, 1 fireball, 2 lightning, 3 ice, 4 meteor, 5 black hole, 6 blast (the
    // element's pump-action: a cone of force), 7 earthquake.
    static constexpr unsigned elementCount=8;
    unsigned element=0,casting=0;
    struct Meteor { Vec at{},from{}; unsigned delay=0; bool live=false; };
    Meteor meteors[3]{};
    struct Singularity { Vec pos{},vel{}; unsigned age=0; bool live=false,open=false; };
    Singularity singular{};
    struct Shock { Vec at{},dir{}; unsigned age=99,kind=0; };
    Shock shocks[3]{};
    void elementStep();
    void crush(Vec at,float radius,float power,float push,unsigned burn);
    void shockwave(Vec at,Vec dir,unsigned kind);
    float energy=100;
    struct Ember { Vec pos{},vel{}; unsigned age=99; };
    Ember embers[64]{};
    unsigned emberNext=0;
    struct Arc { Vec from{},to{}; unsigned age=99; };
    Arc arcs[4]{};
    Vec hand() const;
    void cast(const Pad& p,unsigned edge);
    void harm(int i,int amount,bool head=false);
    void bolt();
    bool raining() const {return town();}
    void reloadSounds() const;
    void shoot();
    void ray(Camera c,unsigned pellet=0);
    void draw(Text text) const;
    // Salon, loadout and session progress. Kept across matches by begin().
    unsigned lobbyRow=0,xp=0,loadout[2]{0,1};
    bool lobbyPanel=false,awarded=false;
    void begin(bool review,unsigned buttons);
    void drawLobby(Text text) const;
    // Powers: per-bumper recharge, per-power remaining effect, and their state.
    unsigned recharge[2]{},active[powerCount]{};
    unsigned rush=0,slamming=0,shake=0,waveAge=99;
    bool boosted=false,grounded=true;
    float timeCarry=1,fovKick=0;
    Vec wave{},rushDir{};
    bool on(Power p) const {return active[unsigned(p)]>0;}
    static unsigned cooldown(unsigned power);
    static unsigned length(unsigned power);
    void usePower(unsigned slot);
    void blast();
    // Stance (0 standing, 1 crouched, 2 prone), held B, and climbing.
    unsigned stance=0,holdB=0,vault=0,vaultTotal=1;
    bool standPending=false;
    float lying=0;
    Vec vaultFrom{},vaultTo{};
    float vaultTop=0;
    float floorAt(Vec p,float top) const;
    float ceilingAt(Vec p) const;
    bool climb(Vec facing);
};
}
