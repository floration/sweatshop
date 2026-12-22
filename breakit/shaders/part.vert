#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
struct Part { vec4 p, ax, c, m; };   // position + size, stretch axis + spin, colour, (kind, life 0..1, seed, -)
layout(std430, set = 0, binding = 9) readonly buffer Parts { Part Q[]; };
layout(location = 0) out vec2 vUv; layout(location = 1) flat out vec4 vC; layout(location = 2) flat out vec4 vM; layout(location = 3) out vec3 vW; layout(location = 4) flat out vec3 vL;
void main() {
  Part q = Q[gl_InstanceIndex]; vec2 k = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1))[gl_VertexIndex]; vec3 V = normalize(U.cam.xyz - q.p.xyz), X, Y;
  if (dot(q.ax.xyz, q.ax.xyz) > 1e-10) { Y = q.ax.xyz; X = normalize(cross(Y, V)) * q.p.w; Y += normalize(Y) * q.p.w; }
  else { X = normalize(cross(vec3(0., 1., 0.), V)); Y = cross(V, X); float c = cos(q.ax.w), s = sin(q.ax.w); vec3 x = X * c + Y * s; Y = (Y * c - X * s) * q.p.w; X = x * q.p.w; }
  vW = q.p.xyz + X * k.x + Y * k.y; vUv = k; vC = q.c; vM = q.m; float sh = shadowAt(q.p.xyz + vec3(0., .05, 0.), vec3(0., 1., 0.), vec2(0.), true); vL = U.sun.w * vec3(1., .86, .66) * sh; gl_Position = U.vp * vec4(vW, 1.);
}
