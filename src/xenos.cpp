#include "field.hpp"
#include "xenos.hpp"
#include <cstring>
#include <xsdk/gpu.h>
#include <xsdk/texture.h>
#include <xsdk/shader.h>
#include "meridian_shaders.h"

namespace bm {
static XsdkTexture images[20];
static volatile uint32_t* streams[maxBatches];
static XsdkShader vertex,pixel;
static XsdkSamplerState filter;
static XsdkDepthStencilState depth,glowDepth;
static XsdkBlendState additive,darken,opaque;
bool createImage(unsigned id,unsigned w,unsigned h,unsigned levels){
    return NT_SUCCESS(xsdk_texture_create(images+id,XSDK_FORMAT_A8R8G8B8,w,h,levels,true));
}
void upload(unsigned id,unsigned level,unsigned w,unsigned,const uint32_t* pixels){
    auto& t=images[id];
    xsdk_texture_upload(&t,level,pixels,w*4);
    if(level+1==t.levels)xsdk_gpu_invalidate(t.address,t.size_bytes);
}
static volatile uint32_t* vertexBuffer(const Vertex* v,unsigned n){
    uint32_t bytes=n*sizeof(Vertex);
    auto* out=xsdk_gpu_alloc(bytes);
    if(!out)return nullptr;
    for(unsigned i=0;i<bytes/4;i++){
        uint32_t word;
        memcpy(&word,reinterpret_cast<const char*>(v)+4*i,4);
        out[i]=word;
    }
    xsdk_gpu_invalidate(xsdk_gpu_address(out),bytes);
    return out;
}
bool uploadVertices(unsigned id,const Vertex* v,unsigned n){
    streams[id]=vertexBuffer(v,n);
    return streams[id]!=nullptr;
}
bool rendererOpen(){
    XsdkVertexElement elem[3]{};
    elem[0].usage=XSDK_USAGE_POSITION;
    elem[0].format=XSDK_VERTEX_FLOAT3;
    elem[1].usage=XSDK_USAGE_COLOR;
    elem[1].format=XSDK_VERTEX_FLOAT3;
    elem[1].offset_bytes=12;
    elem[2].usage=XSDK_USAGE_TEXCOORD;
    elem[2].format=XSDK_VERTEX_FLOAT2;
    elem[2].offset_bytes=24;
    const uint32_t stride=sizeof(Vertex);
    XsdkDepthStencil d{};
    d.depth_test=d.depth_write=true;
    d.depth_compare=XSDK_COMPARE_LESS_EQUAL;
    xsdk_gpu_depth_stencil_state(&depth,&d);
    d.depth_write=false;
    xsdk_gpu_depth_stencil_state(&glowDepth,&d);
    XsdkBlend b{XSDK_BLEND_ONE,XSDK_BLEND_ONE,XSDK_BLEND_OP_ADD,XSDK_BLEND_ONE,XSDK_BLEND_ONE,XSDK_BLEND_OP_ADD,XSDK_WRITE_ALL,false};
    xsdk_gpu_blend_state(&additive,&b);
    b.color_source=b.alpha_source=XSDK_BLEND_ZERO;
    b.color_dest=b.alpha_dest=XSDK_BLEND_ONE_MINUS_SRC_COLOR;
    xsdk_gpu_blend_state(&darken,&b);
    b.color_source=b.alpha_source=XSDK_BLEND_ONE;
    b.color_dest=b.alpha_dest=XSDK_BLEND_ZERO;
    xsdk_gpu_blend_state(&opaque,&b);
    XsdkSampler s{};
    s.mag_filter=s.min_filter=s.mip_filter=XSDK_FILTER_LINEAR;
    s.address_u=s.address_v=XSDK_ADDRESS_WRAP;
    s.max_anisotropy=4;
    xsdk_texture_sampler_state(&filter,&s);
    return NT_SUCCESS(xsdk_shader_load(&vertex,field_vert.container,field_vert.container_bytes)) &&
           NT_SUCCESS(xsdk_shader_load(&pixel,field_frag.container,field_frag.container_bytes)) &&
           NT_SUCCESS(xsdk_shader_set_vertex_layout(&vertex,elem,3,&stride)) && scene.load("game:/assets/field.bin");
}
void rendererBegin(){
    xsdk_gpu_set_depth_stencil(&depth);
    xsdk_gpu_set_shaders(&vertex,&pixel);
    xsdk_built_shader_set_literals(&field_vert);
    xsdk_built_shader_set_literals(&field_frag);
}
void renderPart(unsigned i,const Matrix& transform,Vec gain,float haze){
    static_assert(FIELD_VERT_PUSH_REGISTERS==5);
    float constants[20];
    memcpy(constants,transform.m,64);
    constants[16]=gain.x; constants[17]=gain.y; constants[18]=gain.z; constants[19]=haze;
    xsdk_gpu_set_vertex_constants(FIELD_VERT_PUSH,constants,5);
    auto part=scene.parts[i];
    xsdk_gpu_set_texture(FIELD_FRAG_SAMPLER_0_0,images+part.texture,&filter);
    xsdk_gpu_set_vertices(0,xsdk_gpu_address(streams[i]),part.count*sizeof(Vertex));
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST,part.count);
}
void renderAdditive(int mode){
    xsdk_gpu_set_blend(mode==1?&additive:mode==2?&darken:&opaque);
    xsdk_gpu_set_depth_stencil(mode?&glowDepth:&depth);
}
static XsdkTexture frame;
static volatile uint32_t* quad;
static XsdkSamplerState screenFilter;

bool openScaler(){
    const Vertex vertices[]={
        {{-1, 1,0},{1,1,1},0,0}, {{1, 1,0},{1,1,1},1,0},
        {{-1,-1,0},{1,1,1},0,1}, {{1,-1,0},{1,1,1},1,1}
    };
    XsdkSampler sampler{};
    sampler.mag_filter=sampler.min_filter=XSDK_FILTER_LINEAR;
    sampler.address_u=sampler.address_v=XSDK_ADDRESS_CLAMP;
    xsdk_texture_sampler_state(&screenFilter,&sampler);
    quad=vertexBuffer(vertices,4);
    if(!quad)return false;
    return NT_SUCCESS(xsdk_texture_create(&frame,XSDK_FORMAT_R8G8B8A8,width,height,1,true));
}

void clearScene(uint32_t background){
    // The smaller pass overlaps the next frame's depth tiles.
    xsdk_gpu_set_target(width,height);
    xsdk_gpu_resolve_texture(&frame,background);
}

void scaleScene(uint32_t address,uint32_t w,uint32_t h,bool wide){
    xsdk_gpu_resolve_texture(&frame,0xff000000);
    xsdk_gpu_set_target(w,h);
    xsdk_gpu_resolve(address,w,h,0xff000000);
    xsdk_gpu_set_target(w,h);
    // Kernel pixels need not be square. Use the physical display aspect.
    const float dw=w,dh=wide?float(h):h*.75f;
    xsdk_gpu_set_viewport((w-dw)*.5f,(h-dh)*.5f,dw,dh,0,1);
    xsdk_gpu_set_shaders(&vertex,&pixel);
    xsdk_built_shader_set_literals(&field_vert);
    xsdk_built_shader_set_literals(&field_frag);
    const float pass[20]={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1, 1,1,1,0};
    xsdk_gpu_set_vertex_constants(FIELD_VERT_PUSH,pass,5);
    xsdk_gpu_set_texture(FIELD_FRAG_SAMPLER_0_0,&frame,&screenFilter);
    xsdk_gpu_set_vertices(0,xsdk_gpu_address(quad),4*sizeof(Vertex));
    xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_STRIP,4);
    xsdk_gpu_resolve(address,w,h,0xff000000);
}

void rendererClose(){
    if(quad)xsdk_gpu_free(quad);
    if(frame.texels)xsdk_texture_free(&frame);
    for(auto* s:streams)if(s)xsdk_gpu_free(s);
    for(auto& image:images)if(image.texels)xsdk_texture_free(&image);
    xsdk_shader_free(&pixel);
    xsdk_shader_free(&vertex);
}
}
