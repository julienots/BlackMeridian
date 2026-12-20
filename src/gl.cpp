#include <initializer_list>
#include "field.hpp"
#include <SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <SDL_opengl.h>
#include <cstdio>

namespace bm {
static GLuint images[20],streams[maxBatches],program,overlay;
static GLint factor;
static GLuint shader(GLenum type,const char* source){
    GLuint s=glCreateShader(type);
    glShaderSource(s,1,&source,nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char info[2048];
        glGetShaderInfoLog(s,sizeof info,nullptr,info);
        fprintf(stderr,"%s\n",info);
        return 0;
    }
    return s;
}
bool createImage(unsigned id,unsigned,unsigned,unsigned levels){
    glBindTexture(GL_TEXTURE_2D,images[id]);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,levels-1);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    return !glGetError();
}
void upload(unsigned,unsigned level,unsigned w,unsigned h,const uint32_t* pixels){
    glTexImage2D(GL_TEXTURE_2D,level,GL_RGBA8,w,h,0,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
}
bool uploadVertices(unsigned id,const Vertex* v,unsigned n){
    glBindBuffer(GL_ARRAY_BUFFER,streams[id]);
    glBufferData(GL_ARRAY_BUFFER,n*sizeof(Vertex),v,GL_STATIC_DRAW);
    return !glGetError();
}
bool rendererOpen(){
    const char* vs=R"(#version 120
uniform vec4 factor;
varying vec2 uv;
varying vec4 light;
void main(){
    gl_Position=gl_ProjectionMatrix*gl_Vertex;
    gl_Position.z=2.0*gl_Position.z-gl_Position.w;
    light=vec4(gl_Color.rgb*factor.rgb,clamp((gl_Position.w-4.0)*abs(factor.a),0.0,factor.a<0.0?1.0:0.78));
    uv=gl_MultiTexCoord0.xy;
})";
    const char* fs=R"(#version 120
uniform sampler2D diffuse;
varying vec2 uv;
varying vec4 light;
void main(){
    vec3 surface=texture2D(diffuse,uv).rgb*light.rgb;
    gl_FragColor=vec4(mix(surface,vec3(0.78,0.71,0.63),light.a),1.0);
})";
    program=glCreateProgram();
    for(auto s:{shader(GL_VERTEX_SHADER,vs),shader(GL_FRAGMENT_SHADER,fs)}){
        if(!s)return false;
        glAttachShader(program,s);
        glDeleteShader(s);
    }
    glLinkProgram(program);
    GLint ok;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok)return false;
    factor=glGetUniformLocation(program,"factor");
    glGenTextures(20,images);
    glGenBuffers(maxBatches,streams);
    glGenTextures(1,&overlay);
    glBindTexture(GL_TEXTURE_2D,overlay);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_BGRA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glMatrixMode(GL_PROJECTION);
    return scene.load();
}
void rendererBegin(){
    glViewport(0,0,width,height);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
}
void renderPart(unsigned i,const Matrix& transform,Vec gain,float haze){
    auto part=scene.parts[i];
    glLoadMatrixf(transform.m);
    glUniform4f(factor,gain.x,gain.y,gain.z,haze);
    glBindTexture(GL_TEXTURE_2D,images[part.texture]);
    glBindBuffer(GL_ARRAY_BUFFER,streams[i]);
    glVertexPointer(3,GL_FLOAT,sizeof(Vertex),nullptr);
    glColorPointer(3,GL_FLOAT,sizeof(Vertex),reinterpret_cast<void*>(12));
    glTexCoordPointer(2,GL_FLOAT,sizeof(Vertex),reinterpret_cast<void*>(24));
    glDrawArrays(GL_TRIANGLES,0,part.count);
}
void renderAdditive(int mode){
    if(mode){glEnable(GL_BLEND);glBlendFunc(mode==1?GL_ONE:GL_ZERO,mode==1?GL_ONE:GL_ONE_MINUS_SRC_COLOR);glDepthMask(GL_FALSE);}
    else{glDisable(GL_BLEND);glDepthMask(GL_TRUE);}
}
void composite(void* pixels){
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glUseProgram(0);
    glDisable(GL_DEPTH_TEST);
    glLoadIdentity();
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D,overlay);
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
    glColor4f(1,1,1,1);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(-1,1);
    glTexCoord2f(0,1);glVertex2f(-1,-1);
    glTexCoord2f(1,1);glVertex2f(1,-1);
    glTexCoord2f(1,0);glVertex2f(1,1);
    glEnd();
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
}
void rendererClose(){
    glDeleteBuffers(maxBatches,streams);
    glDeleteTextures(20,images);
    glDeleteTextures(1,&overlay);
    glDeleteProgram(program);
}
}
