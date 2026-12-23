#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "common.glsl"
layout(location=0) out vec3 dir;
layout(location=1) out vec2 uv;
void main() {
    vec2 p = vec2((gl_VertexIndex<<1)&2, gl_VertexIndex&2)*2.0-1.0;
    gl_Position = vec4(p,0,1);
    uv = p*0.5 + 0.5;
    dir = v.fwd.xyz + v.right.xyz*p.x*v.right.w - v.up.xyz*p.y*v.up.w;
}
