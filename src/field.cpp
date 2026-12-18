#include "sound.hpp"
#include "field.hpp"
#include <cstdio>
#include <cstdlib>

namespace bm {
Scene scene;
static_assert(sizeof(Vertex)==32 && sizeof(Primitive)==12);
Matrix operator*(const Matrix& a,const Matrix& b){
    Matrix c{};
    for(int col=0;col<4;col++) for(int row=0;row<4;row++)
        for(int k=0;k<4;k++) c.m[col*4+row]+=a.m[k*4+row]*b.m[col*4+k];
    return c;
}
Matrix move(Vec p){
    return {{1,0,0,0, 0,1,0,0, 0,0,1,0, p.x,p.y,p.z,1}};
}
Matrix turn(float yaw,float pitch,float roll){
    float s=sinf(yaw),c=cosf(yaw),v=sinf(pitch),u=cosf(pitch),r=sinf(roll),q=cosf(roll);
    Matrix a{{c,0,-s,0, 0,1,0,0, s,0,c,0, 0,0,0,1}};
    Matrix b{{1,0,0,0, 0,u,-v,0, 0,v,u,0, 0,0,0,1}};
    Matrix d{{q,r,0,0, -r,q,0,0, 0,0,1,0, 0,0,0,1}};
    return a*b*d;
}
Matrix lens(float fov){
    const float f=1/tanf(.5f*fov),z=300.f/(300.f-.025f);
    return {{f*9/16,0,0,0, 0,f,0,0, 0,0,z,1, 0,0,-.025f*z,0}};
}
Matrix Camera::view(float fov,bool sky) const {
    return lens(fov)*turn(0,-pitch)*turn(-yaw)*move(sky?Vec{}:pos*-1);
}

static bool loadData(FILE* f,Scene& s,void* scratch){
    unsigned header[3];
    if(fread(header,sizeof header,1,f)!=1 || header[0]!=0x424d3303 || !header[1] ||
       header[1]>20 || !header[2] || header[2]>256) return false;
    for(unsigned i=0;i<header[1];i++){
        unsigned spec[3];
        if(fread(spec,sizeof spec,1,f)!=1) return false;
        unsigned w=spec[0],h=spec[1],levels=spec[2];
        if(!w||!h||w>2048||h>1024||!levels||levels>10||!createImage(i,w,h,levels)) return false;
        for(unsigned j=0;j<levels;j++){
            if(fread(scratch,4,w*h,f)!=w*h) return false;
            s.imageBytes+=w*h*4;
            upload(i,j,w,h,static_cast<uint32_t*>(scratch));
            w=w>1?w/2:1;
            h=h>1?h/2:1;
        }
    }
    s.batches=header[2];
    for(unsigned i=0;i<s.batches;i++){
        Primitive& p=s.parts[i];
        if(fread(&p,sizeof p,1,f)!=1||!p.count||p.count>65535||p.count%3||p.texture>=header[1])return false;
        if(fread(scratch,sizeof(Vertex),p.count,f)!=p.count||
           !uploadVertices(i,static_cast<Vertex*>(scratch),p.count)) return false;
        s.triangles+=p.count/3;
    }
    static_assert(sizeof(Cover)==20);
    if(fread(&s.wallCount,4,1,f)!=1||s.wallCount>80||
       fread(s.walls,20,s.wallCount,f)!=s.wallCount||!loadTactics(f)||!loadAudio(f))return false;
    return fgetc(f)==EOF && !ferror(f);
}
bool Scene::load(const char* path){
    auto* f=fopen(path,"rb");
    if(!f)return false;
    void* scratch=malloc(2048*1024*4);
    bool ok=scratch && loadData(f,*this,scratch);
    free(scratch);
    fclose(f);
    return ok;
}
void Scene::show(unsigned model,const Matrix& matrix,Vec gain,float haze) const {
    for(unsigned i=0;i<batches;i++)
        if(parts[i].model==model){
            ++draws;submitted+=parts[i].count/3;
            renderPart(i,matrix,gain,haze);
        }
}
}
