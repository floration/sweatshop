#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
struct Inst { vec4 r0, r1, r2, tint, misc; };  // misc: material, flash, texel density, seed
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 lp; layout(location=3) flat out vec4 c; layout(location=4) flat out vec4 misc; layout(location=5) flat out vec4 fl; layout(location=6) flat out vec3 ln;
void main() {
    Inst k = I[gl_InstanceIndex]; vec3 s = vec3(length(vec3(k.r0.x,k.r1.x,k.r2.x)), length(vec3(k.r0.y,k.r1.y,k.r2.y)), length(vec3(k.r0.z,k.r1.z,k.r2.z)));
    vec3 d = vec3(k.r0.w,k.r1.w,k.r2.w) - v.cam.xyz; d.xz -= WORLD*floor(d.xz/WORLD + 0.5);
    rel = d + vec3(dot(k.r0.xyz,pos), dot(k.r1.xyz,pos), dot(k.r2.xyz,pos)); vec3 q = nrm.xyz/(s*s); n = vec3(dot(k.r0.xyz,q), dot(k.r1.xyz,q), dot(k.r2.xyz,q));
    lp = pos*s; ln = nrm.xyz; c = vec4(col.a > 0.5 ? col.rgb : col.rgb*k.tint.rgb, col.a); /* alpha: keeps its own colour */ misc = k.misc; fl = vec4(nrm.w, s*0.5); gl_Position = v.vp*vec4(rel,1);
}
