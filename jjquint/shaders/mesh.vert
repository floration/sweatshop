#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Gouraud: light and fog are worked out per vertex, like the hardware of the day did it.
struct Inst { vec4 r0, r1, r2, tint, misc, ext; };   // rows of a 3x4 matrix (scale included); misc: material, glow, flash, phase; ext: local size
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 lit; layout(location=1) out vec3 lp; layout(location=2) out vec3 nl; layout(location=3) out vec4 fog; layout(location=4) flat out vec4 c; layout(location=5) flat out vec4 misc; layout(location=6) flat out vec4 ext;
void main() {
    Inst k = I[gl_InstanceIndex];
    vec3 rel = vec3(k.r0.w, k.r1.w, k.r2.w) - v.cam.xyz + vec3(dot(k.r0.xyz,pos), dot(k.r1.xyz,pos), dot(k.r2.xyz,pos));
    vec3 n = normalize(vec3(dot(k.r0.xyz,nrm.xyz), dot(k.r1.xyz,nrm.xyz), dot(k.r2.xyz,nrm.xyz)));
    lit = light(rel, n); lp = pos * k.ext.xyz; nl = nrm.xyz; c = vec4(col.rgb * k.tint.rgb, nrm.w); misc = k.misc; ext = vec4(k.ext.xyz, rel.y + v.cam.y);
    fog = vec4(fogCol(normalize(rel)), fogAmt(rel)); gl_Position = v.vp * vec4(rel, 1);
}
