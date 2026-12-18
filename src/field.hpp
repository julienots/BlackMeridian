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
Matrix lens(float fov);
struct Vertex { Vec position, color; float u,v; };
struct Primitive { unsigned model, texture, count; };
struct Cover {float x,z,w,d,height;};
constexpr unsigned maxWalls=160;
struct Bounds { Vec center,half; bool visible(const Matrix&) const; };
struct Scene {
    Cover walls[maxWalls]{};
    Bounds bounds[256]{};
    unsigned wallCount{};
    Primitive parts[256]{};
    unsigned batches{},triangles{},imageBytes{};
    mutable unsigned draws{},submitted{};
    bool load(const char* path="assets/field.bin");
    void show(unsigned model,const Matrix& transform,Vec gain={1,1,1},float haze=.010f) const;
};
extern Scene scene;
bool createImage(unsigned id,unsigned w,unsigned h,unsigned levels);
void upload(unsigned id,unsigned level,unsigned w,unsigned h,const uint32_t* pixels);
bool uploadVertices(unsigned id,const Vertex* v,unsigned n);
void renderPart(unsigned id,const Matrix& transform,Vec gain,float haze);
bool rendererOpen();
void rendererBegin();
void rendererClose();
struct Camera {
    Vec pos{0,1.7f,0};
    float yaw=0,pitch=0;
    Vec forward() const {return {sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};}
    Matrix view(float fov,bool sky=false) const;
};
struct Input {
    Pad pad{};
    float dx=0,dy=0;
};
enum class Mode {Free,Teams,Last,Range,Explore};
enum class Screen {Title,Playing,Pause,Score};
struct Target { Vec center; float width,phase; };
struct Weapon {
    char name[16];
    unsigned capacity,interval,reload,power;
    float kick,spread,zoom;
};
extern Weapon weapons[3];
struct Rival {
    Vec pos{},memory{};
    float yaw=0,phase=0,speed=0,legs=0;
    int hp=100,enemy=-1;
    unsigned cell=0,next=0,goal=0,cooldown=0,respawn=0,focus=0,heard=0,kills=0,muzzle=0,stagger=0,radar=0;
};
float trace(Vec from,Vec direction,const Cover& wall);
bool loadTactics(FILE* file);
struct Game {
    Mode mode=Mode::Free;
    bool review=false,holster=false;
    unsigned row=0;
    bool explore() const { return mode==Mode::Explore; }
    bool match() const { return mode!=Mode::Range&&!explore(); }
    bool teams() const { return mode==Mode::Teams; }
    bool last() const { return mode==Mode::Last; }
    int botCount() const { return teams()?5:6; }
    bool ally(int i) const { return teams() && (i<2 || i==6); }
    unsigned teamScore(bool ours) const;
    unsigned survivors() const;
    bool finished() const;
    unsigned difficulty=1,gun=0,stock[3]{30,40,12},seed=47;
    unsigned kills=0,deaths=0,revive=0,damage=0,rest=0,frag=0,swap=0;
    float bearing=0;
    int hp=100;
    Rival bots[6]{};
    unsigned random();
    unsigned maxKills() const;
    unsigned duration() const {return !match()?3600:teams()?7200:5400;}
    void startMatch();
    void ai();
    void shotAtRivals(Vec dir,float distance);
    void showRivals(const Matrix& vp,Vec light) const;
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
    void shoot();
    void draw(Text text) const;
};
}
