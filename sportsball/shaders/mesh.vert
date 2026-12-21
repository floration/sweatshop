#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// rows of a 3x4 matrix (scale included); tint; misc: material, glow, flash, per-instance random; ext: second colour
struct Inst { vec4 r0, r1, r2, tint, misc, ext; };
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 wn; layout(location=2) out vec3 lp; layout(location=3) out vec4 c;
layout(location=4) flat out vec4 tint; layout(location=5) flat out vec4 misc; layout(location=6) flat out vec4 ext;
void main() {
    Inst k = I[gl_InstanceIndex];
    rel = vec3(k.r0.w, k.r1.w, k.r2.w) - v.cam.xyz + vec3(dot(k.r0.xyz,pos), dot(k.r1.xyz,pos), dot(k.r2.xyz,pos));
    mat3 m = mat3(k.r0.xyz, k.r1.xyz, k.r2.xyz);   // rows, so m*v below is the transpose: use the explicit dot form
    wn = vec3(dot(k.r0.xyz,nrm.xyz), dot(k.r1.xyz,nrm.xyz), dot(k.r2.xyz,nrm.xyz));
    lp = pos; c = col; tint = k.tint; misc = k.misc; ext = k.ext;
    gl_Position = v.vp * vec4(rel, 1);
}
