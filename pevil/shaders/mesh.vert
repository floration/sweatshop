#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
struct Inst { vec4 r0, r1, r2, tint, misc; };   // rows of a 3x4 matrix; tint; misc: x glow, y wobble, z phase, w wet sheen
layout(std430, set=0, binding=1) readonly buffer Insts { Inst I[]; };
layout(location=0) in vec3 pos; layout(location=1) in vec3 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 wp; layout(location=1) out vec3 n; layout(location=2) out vec3 c; layout(location=3) flat out vec4 misc;
void main() {
    Inst k = I[gl_InstanceIndex];
    vec3 p = pos;
    if (k.misc.y > 0.0) { float w = sin(v.cam.w * 4.0 + k.misc.z + p.y * 7.0 + p.x * 5.0) * 0.6 + sin(v.cam.w * 2.3 + k.misc.z * 1.7 + p.z * 6.0) * 0.4; p += nrm * w * k.misc.y; }
    vec4 q = vec4(p, 1.0);
    wp = vec3(dot(k.r0, q), dot(k.r1, q), dot(k.r2, q));
    n = vec3(dot(k.r0.xyz, nrm), dot(k.r1.xyz, nrm), dot(k.r2.xyz, nrm));
    c = col.rgb * k.tint.rgb; misc = k.misc;
    gl_Position = v.vp * vec4(wp, 1.0);
}
