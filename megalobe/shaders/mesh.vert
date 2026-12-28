#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// cars, people, trees and everything else that is a model of its own. pc.m.x: which shadow map, -1 for the picture
layout(location = 0) in vec3 aP;
layout(location = 1) in vec4 aC; // color, and what it is
layout(location = 2) in vec4 aN;
layout(location = 0) out vec3 vRel;
layout(location = 1) out vec3 vN;
layout(location = 2) flat out vec4 vC;
layout(location = 3) flat out vec4 vT;
layout(location = 4) flat out vec4 vX;
vec3 turn(vec3 v, vec4 r, float yaw) { // roll, pitch, yaw. Its nose is at -z
    float c = cos(r.y), s = sin(r.y); v = vec3(v.x * c - v.y * s, v.x * s + v.y * c, v.z);
    c = cos(r.x); s = sin(r.x); v = vec3(v.x, v.y * c - v.z * s, v.y * s + v.z * c);
    c = cos(yaw); s = sin(yaw); return vec3(v.x * c - v.z * s, v.y, v.x * s + v.z * c);
}
void main() {
    Inst i = pc.inst.i[gl_InstanceIndex];
    vRel = i.p.xyz + turn(aP * i.r.z, i.r, i.p.w);
    vN = turn(aN.xyz, i.r, i.p.w);
    vC = aC; vT = i.t; vX = vec4(i.r.w, i.p.w, 0, 0);
    gl_Position = (pc.m.x < 0 ? FR.vp : FR.sm[int(pc.m.x)]) * vec4(vRel, 1);
}
