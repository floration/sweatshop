#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "inst.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 lp; layout(location=3) flat out vec4 c;
layout(location=4) flat out vec4 misc; layout(location=5) flat out vec4 fl; layout(location=6) flat out vec3 ln;
void main() {
    Inst k = I[gl_InstanceIndex]; vec3 s = scaleOf(k);
    rel = place(k, pos, s); vec3 q = nrm.xyz/(s*s); n = vec3(dot(k.r0.xyz,q), dot(k.r1.xyz,q), dot(k.r2.xyz,q));
    lp = pos*s; ln = nrm.xyz; c = vec4(col.a > 0.5 ? col.rgb : col.rgb*k.tint.rgb, k.tint.a); // alpha of the vertex: keeps its own color
    misc = k.misc; fl = vec4(nrm.w, s*0.5); gl_Position = v.vp*vec4(rel,1);
}
