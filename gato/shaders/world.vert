#version 450
#extension GL_GOOGLE_include_directive : require
#define VERT
#include "common.glsl"
layout(location = 0) in vec3 pos; layout(location = 1) in vec3 nrm; layout(location = 2) in vec4 col; layout(location = 3) in uvec4 inf;
layout(location = 0) out vec3 P; layout(location = 1) out vec3 N; layout(location = 2) out vec3 C; layout(location = 3) flat out uvec2 M; layout(location = 4) flat out vec3 A;
void main() {
    P = pos; N = nrm; C = lin(col.rgb); M = inf.xy; vec2 o = vec2(inf.zw) / 127.5 - 1.; vec3 a = vec3(o, 1. - abs(o.x) - abs(o.y)); if (a.z < 0.) a.xy = (1. - abs(a.yx)) * vec2(a.x < 0. ? -1. : 1., a.y < 0. ? -1. : 1.); A = normalize(a);   // the way the grain runs
    gl_Position = (p.x < .5 ? V.vp : p.x < 1.5 ? V.svNear : p.x < 2.5 ? V.svFar : V.topM) * vec4(pos, 1);
}
