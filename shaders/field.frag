#version 450
layout(location=0) in vec2 uv;
layout(location=1) in vec4 light;
layout(location=0) out vec4 outputColor;
layout(set=0,binding=0) uniform sampler2D diffuse;
void main(){
    vec3 surface=texture(diffuse,uv).rgb*light.rgb;
    outputColor=vec4(mix(surface,vec3(0.78,0.71,0.63),light.a),1.0);
}
