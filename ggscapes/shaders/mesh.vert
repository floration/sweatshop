#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "surface.glsl"
struct Inst { vec4 r0, r1, r2, tint, misc; };  // misc: material, unused, texel density, seed
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
layout(location=0) in vec3 pos;
layout(location=1) in vec4 nrm;
layout(location=2) in vec4 col;
layout(location=0) out vec3 rel;
layout(location=1) out vec3 n;
layout(location=2) out vec3 lp;
layout(location=3) out vec4 c;         // the same all over a triangle, except where rust runs out
layout(location=4) flat out vec4 misc;
layout(location=5) flat out vec4 fl;   // glows, half size
layout(location=6) flat out vec3 ln;
layout(location=7) out vec3 tn;        // normal before bending
layout(location=8) out float ty;       // height before bending
layout(location=9) flat out float upright;
void main() {
    Inst k = I[gl_InstanceIndex];
    vec3 s = vec3(length(vec3(k.r0.x,k.r1.x,k.r2.x)), length(vec3(k.r0.y,k.r1.y,k.r2.y)), length(vec3(k.r0.z,k.r1.z,k.r2.z)));
    vec3 w = vec3(dot(k.r0,vec4(pos,1)), dot(k.r1,vec4(pos,1)), dot(k.r2,vec4(pos,1)));
    vec3 q = nrm.xyz/(s*s);
    tn = vec3(dot(k.r0.xyz,q), dot(k.r1.xyz,q), dot(k.r2.xyz,q));
    n = tn;
    ty = w.y;
    rel = bend(w, n) - v.cam.xyz;
    if (nrm.w < 0.0) // wires and thin bars: never narrower than a pixel, or they would fall apart into dots
        rel += normalize(n)*max(0.0, length(rel)*v.misc.y*0.67 + nrm.w*0.5*s.y);
    lp = pos*s;
    ln = nrm.xyz;
    c = vec4(col.rgb*mix(k.tint.rgb, vec3(1), step(0.5, col.a)), col.a);
    misc = k.misc;
    fl = vec4(nrm.w, s*0.5);
    upright = k.r1.y < 0.0 ? -1.0 : 1.0;
    gl_Position = v.vp*vec4(rel,1);
}
