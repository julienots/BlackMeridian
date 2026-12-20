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
Matrix lens(float fov,float far){
    const float f=1/tanf(.5f*fov),z=far/(far-.025f);
    return {{f*9/16,0,0,0, 0,f,0,0, 0,0,z,1, 0,0,-.025f*z,0}};
}
Matrix Camera::view(float fov,bool sky,float far) const {
    return lens(fov,far)*turn(0,0,-roll)*turn(0,-pitch)*turn(-yaw)*move(sky?Vec{}:pos*-1);
}

static bool loadData(FILE* f,Scene& s,void* scratch){
    unsigned header[3];
    if(fread(header,sizeof header,1,f)!=1 || header[0]!=0x424d330a || !header[1] ||
       header[1]>20 || !header[2] || header[2]>maxBatches) return false;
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
    for(auto& head:s.first)head=0;
    for(unsigned i=0;i<s.batches;i++){
        Primitive& p=s.parts[i];
        if(fread(&p,sizeof p,1,f)!=1||!p.count||p.count>65535||p.count%3||p.texture>=header[1])return false;
        if(fread(scratch,sizeof(Vertex),p.count,f)!=p.count||
           !uploadVertices(i,static_cast<Vertex*>(scratch),p.count)) return false;
        // Compute all bounds at load time. Selecting sparse model IDs here
        // produced a 64-bit bitmask via rldic, skipped by Xenia Canary.
        auto* vertices=static_cast<Vertex*>(scratch);
        Vec low=vertices[0].position,high=low;
        for(unsigned j=1;j<p.count;j++){
            Vec v=vertices[j].position;
            low={fminf(low.x,v.x),fminf(low.y,v.y),fminf(low.z,v.z)};
            high={fmaxf(high.x,v.x),fmaxf(high.y,v.y),fmaxf(high.z,v.z)};
        }
        s.bounds[i]={(low+high)*.5f,(high-low)*.5f};
        s.triangles+=p.count/3;
        if(p.model>=maxModels)return false;
        // A distant tile immediately precedes its detailed mesh. Share bounds
        // so both passes agree on the transition, even at grazing angles.
        if(i&&((p.model==1&&s.parts[i-1].model==90)||(p.model==50&&s.parts[i-1].model==91)||(p.model==100&&s.parts[i-1].model==102)||(p.model==113&&s.parts[i-1].model==114)))
            s.bounds[i-1]=s.bounds[i];
        unsigned parent=p.model==57||p.model==91?50:p.model==90?1:p.model==102?100:p.model==114?113:p.model;
        s.next[i]=s.first[parent];
        s.first[parent]=i+1;
    }
    static_assert(sizeof(Cover)==20);
    for(auto& arena:s.maps){
        if(fread(&arena.size,4,1,f)!=1||arena.size<32||arena.size>320||
           fread(&arena.wallCount,4,1,f)!=1||arena.wallCount>maxWalls||
           fread(arena.walls,20,arena.wallCount,f)!=arena.wallCount||
           fread(&arena.roofCount,4,1,f)!=1||arena.roofCount>maxRoofs||
           fread(arena.roofs,20,arena.roofCount,f)!=arena.roofCount||!arena.load(f))return false;
    }
    if(!loadWeapons(f)||!loadAudio(f))return false;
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
void Scene::flushGlows() const {
    if(!glowCount)return;
    // Smoke first so that flames shine through it.
    for(int mode=2;mode>=1;mode--){
        renderAdditive(mode);
        for(unsigned i=0;i<glowCount;i++)if(glows[i].dark==(mode==2))show(glows[i].model,glows[i].transform,glows[i].gain,0);
    }
    renderAdditive(0);
    glowCount=0;
}
bool Bounds::visible(const Matrix& vp) const {
    // Conservatively reject a batch only when its whole box is beyond a side plane.
    const float* m=vp.m;
    for(int axis=0;axis<2;axis++)for(int s=-1;s<=1;s+=2){
        Vec n{m[3]+s*m[axis],m[7]+s*m[axis+4],m[11]+s*m[axis+8]};
        float r=fabsf(n.x)*half.x+fabsf(n.y)*half.y+fabsf(n.z)*half.z;
        if(n.dot(center)+m[15]+s*m[12+axis]+r<-.01f)return false;
    }
    return true;
}
void Scene::show(unsigned model,const Matrix& matrix,Vec gain,float haze,bool cull) const {
    for(unsigned link=first[model];link;link=next[link-1]){
            unsigned i=link-1;
            if(cull&&!bounds[i].visible(matrix))continue;
            if(model==1||model==50||model==100||model==113){
                // Use a shared depth slightly biased towards the near face of each tile.
                const float* m=matrix.m;
                Vec n{m[3],m[7],m[11]};
                const auto& b=bounds[i];
                float radius=fabsf(n.x)*b.half.x+fabsf(n.y)*b.half.y+fabsf(n.z)*b.half.z;
                float depth=n.dot(b.center)+m[15]-radius*.4f;
                bool coarse=parts[i].model==90||parts[i].model==91||parts[i].model==102||parts[i].model==114;
                if(parts[i].model==57?depth>13:coarse!=(depth>17))continue;
                // The island fades into the haze; past 320 m nothing is drawn.
                if(model==113&&depth>320)continue;
            }
            ++draws;submitted+=parts[i].count/3;
            renderPart(i,matrix,gain,haze);
        }
}
}
