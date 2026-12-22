#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Gem { vec4 r0, r1, r2, ab, info, ex, fx, c2, gl, sell, b0, b1, b2; };
layout(std430, set = 0, binding = 2) readonly buffer GB { Gem g[]; };
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in vec4 aC; layout(location = 3) in vec4 aM; layout(location = 4) in vec2 aUV;
layout(location = 0) out vec3 vO; layout(location = 1) flat out int vG; layout(location = 2) flat out int vF;
void main() { int i = int(aUV.x + .5); Gem q = g[i]; vO = aP; vG = i; vF = int(aUV.y + .5); vec3 s = aP * q.info.w; vec3 w = vec3(dot(q.r0.xyz, s) + q.r0.w, dot(q.r1.xyz, s) + q.r1.w, dot(q.r2.xyz, s) + q.r2.w); gl_Position = u.vp * vec4(w, 1); }
