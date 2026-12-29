#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
struct Part { vec4 p, ax, c; };   // position + size, stretch axis + turn, color
layout(std430, set = 0, binding = 9) readonly buffer Parts { Part Q[]; };
layout(location = 0) out vec2 vUv; layout(location = 1) flat out vec4 vC; layout(location = 2) out vec3 vW; layout(location = 3) flat out float vS;
void main() {
  Part q = Q[gl_InstanceIndex]; vec2 k = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1))[gl_VertexIndex]; vec3 V = normalize(U.cam.xyz - q.p.xyz), X, Y; float px = length(U.cam.xyz - q.p.xyz) * U.res.w * .7, s = max(q.p.w, px);
  if (dot(q.ax.xyz, q.ax.xyz) > 1e-10) { Y = q.ax.xyz; X = normalize(cross(Y, V)) * s; Y += normalize(Y) * s; } else { X = normalize(cross(vec3(0., 1., 0.), V)) * s; Y = cross(V, normalize(X)) * s; }
  vW = q.p.xyz + X * k.x + Y * k.y; vUv = k; vC = q.c; vC.a *= min(1., q.p.w * q.p.w / (s * s) * 1.6); vS = shadowAt(q.p.xyz, vec3(0., 1., 0.), vec2(0.), true); gl_Position = U.vp * vec4(vW, 1.);
}
