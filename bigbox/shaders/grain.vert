#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// sand, glitter and iron filings are drawn one by one on top of the smooth stuff
layout(location = 0) out vec2 q; layout(location = 1) flat out vec4 k; layout(location = 2) flat out vec4 s;
void main() {
  P p = ps[gl_VertexIndex / 6]; const vec2 cs[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1)); q = cs[gl_VertexIndex % 6]; gl_Position = vec4(-9.0, -9.0, 0.0, 1.0); k = s = vec4(0.0); if (p.mat >= 512u) return; int g = int(MM(p.mat & 255u).x); if (g == 0) return;
  float a = p.ang; vec2 r = vec2(0.40 + 0.18 * p.seed); if (g == 2) r = vec2(0.42 + 0.42 * h1(p.seed * 9.0)); if (g == 3) { vec4 h = mf[5 * NN + clamp(int(p.x.y + 0.5), 0, GH - 1) * GW + clamp(int(p.x.x + 0.5), 0, GW - 1)]; if (h.z > 0.03) a = atan(h.y, h.x) + (p.seed - 0.5) * 0.5 / (1.0 + 6.0 * h.z); r = vec2(1.15 + 0.7 * p.seed, 0.24); }
  float c = cos(a), n = sin(a); vec2 d = q * r; vec2 x = p.x + vec2(c * d.x - n * d.y, n * d.x + c * d.y); vec2 px = U.view.xy + vec2(x.x / float(GW), 1.0 - x.y / float(GH)) * U.view.zw; gl_Position = vec4(px / U.res.xy * 2.0 - 1.0, 0.0, 1.0); k = vec4(p.K.rgb, a); s = vec4(p.seed, float(g), p.v);
}
