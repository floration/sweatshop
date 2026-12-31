#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
struct Inst { vec4 r0, r1, r2, tint, misc; };  // rows of a 3x4 matrix; tint.a heat; misc: barrel heat, eyes on, texel density, sway
layout(std430,set=0,binding=2) readonly buffer Insts { Inst I[]; };
layout(location=0) in vec3 pos; layout(location=1) in vec4 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 rel; layout(location=1) out vec3 n; layout(location=2) out vec3 lp; layout(location=3) out vec4 c; layout(location=4) flat out vec4 misc; layout(location=5) flat out vec2 fl;
void main() {
    Inst k = I[gl_InstanceIndex]; vec4 p = vec4(pos, 1);
    vec3 d = vec3(k.r0.w, k.r1.w, k.r2.w) - v.cam.xyz; if (v.sun.w < 0.5) d.xz -= WORLD * floor(d.xz/WORLD + 0.5);  // nearest copy on the torus. Without fog there's more than one copy, and the CPU says where each of them is
    d = shear(d);
    rel = d + vec3(dot(k.r0.xyz,pos), dot(k.r1.xyz,pos), dot(k.r2.xyz,pos));
    if (k.misc.w > 0.0) { float s = pos.y*pos.y*0.02*k.misc.w; rel.x += s*sin(v.cam.w*1.3 + d.x + v.cam.x); rel.z += s*sin(v.cam.w*1.7 + d.z + v.cam.z);
        float wk = floor(v.air.w/8.0)/20.0, wy = v.air.w - floor(v.air.w/8.0)*8.0; rel.xz += vec2(sin(wy), -cos(wy))*(s*wk*0.9); }   // leaning the way the wind blows
    n = vec3(dot(k.r0.xyz,nrm.xyz), dot(k.r1.xyz,nrm.xyz), dot(k.r2.xyz,nrm.xyz)); lp = pos - nrm.xyz*0.004;
    bool own = k.misc.w < -21.5 && !(nrm.w > 0.05 && nrm.w < 0.12) && !(nrm.w > 0.5 && k.misc.x > 0.5);   // what stands around inside: only its painted parts take the color, and the lit parts of a lamp
    c = vec4(col.rgb*(own ? vec3(1.0) : k.tint.rgb), col.a); misc = k.misc; fl = vec2(nrm.w, k.tint.a); gl_Position = proj(rel);
}
