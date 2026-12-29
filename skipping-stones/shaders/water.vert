#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lake.glsl"
// A fan of rings around the eye, finer close by. No vertex buffer: 384 around, 240 outward.
layout(location = 0) out vec3 vW; layout(location = 1) out float vY;
void main() {
  const int NA = 384, NR = 240; int q = gl_VertexIndex / 6, k = gl_VertexIndex % 6; ivec2 o = ivec2[6](ivec2(0, 0), ivec2(1, 0), ivec2(1, 1), ivec2(0, 0), ivec2(1, 1), ivec2(0, 1))[k]; int a = q % NA + o.x, r = q / NA + o.y;
  float t = float(r) / float(NR), R = .05 + 9. * t + 1500. * pow(t, 6.), an = float(a % NA) / float(NA) * 2. * PI, st = max(R * 2. * PI / float(NA), (9. + 9000. * pow(t, 5.)) / float(NR)); vec2 p = U.cam.xz + vec2(cos(an), sin(an)) * R, s; float l, y = windWaves(p, st * 1.2, s, l); if (st < .09) y += rings(p, s);
  vW = vec3(p.x, y, p.y); vY = y; gl_Position = U.vp * vec4(vW, 1.);
}
