#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 tint;
layout(location=2) in vec2 coordinates;
layout(location=0) out vec2 uv;
layout(location=1) out vec4 light;
layout(push_constant) uniform View { mat4 transform; vec4 factor; } pc;
void main(){
    vec4 clip=pc.transform*vec4(position,1.0);
    // A negative haze fades all the way into the fog (the island's horizon).
    light=vec4(tint*pc.factor.rgb,clamp((clip.w-4.0)*abs(pc.factor.a),0.0,pc.factor.a<0.0?1.0:0.78));
    uv=coordinates; gl_Position=clip;
}
