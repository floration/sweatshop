#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "common.glsl"
#include "planet.glsl"
// One square of the Earth, 1 to 1,000: 32 x 32 fields and a skirt around them, so that nothing shows between a fine one and a coarse one.
// r0: its middle, seen from the eye. tint: which side of the cube, where on it, half its size. All chosen in src/planet.h
struct Inst { vec4 r0, r1, r2, tint, misc; };
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
layout(location=0) out vec3 rel;  // in the world
layout(location=1) out vec3 off;  // on the ground, from the middle of the square
layout(location=2) flat out vec3 mid; // which lies there
const vec3 FA[6] = vec3[](vec3(1,0,0), vec3(-1,0,0), vec3(0,1,0), vec3(0,-1,0), vec3(0,0,1), vec3(0,0,-1));
const vec3 FB[6] = vec3[](vec3(0,1,0), vec3(0,1,0), vec3(0,0,1), vec3(0,0,1), vec3(1,0,0), vec3(1,0,0));
void main() {
    Inst k = I[gl_InstanceIndex];
    int f = int(k.tint.x + 0.5);
    ivec2 g = ivec2(gl_VertexIndex%35, gl_VertexIndex/35) - 1, c = clamp(g, ivec2(0), ivec2(32));
    vec3 B = FB[f], C = cross(FA[f], B), q0 = FA[f] + B*k.tint.y + C*k.tint.z;
    vec2 w = (vec2(c)/16.0 - 1.0)*k.tint.w;
    vec3 e = B*w.x + C*w.y, q = q0 + e;
    float l0 = length(q0), l = length(q);
    vec3 d0 = q0/l0, dd = e/l - q0*((2.0*dot(q0, e) + dot(e, e))/(l*l0*(l + l0))), d = normalize(d0 + dd); // so that small squares keep all their digits
    off = dd*ER;
    mid = d0*ER;
    vec3 at = k.r0.xyz + OVAL*off;
    float dist = max(length(at), 0.5), px = dist*v.misc.y;
    Land n = landAt(d, mid + off, px*22.0, px*4.0);
    at += OVAL*d*(n.h - (c == g ? 0.0 : k.tint.w*90.0 + 0.02));
    rel = toWorld(at)*v.globe.w;
    gl_Position = shiver(v.vp*vec4(rel, 1));
}
