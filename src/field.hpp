#pragma once
#include "diagnostic.hpp"
#include <cmath>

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
struct Scene {
    Primitive parts[256]{};
    unsigned batches{},triangles{};
    bool load();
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
struct Game {
    Camera eye;
    bool quit=false;
    unsigned fps=0, frames=0;
    float elapsed=0;
    void tick(Input in,float dt);
    void draw(Text text) const;
};
}
