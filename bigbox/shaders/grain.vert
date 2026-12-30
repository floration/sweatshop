#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// grains are drawn one by one on top of the smooth stuff. Instance 0 is the shadows of the big ones, instance 1 the grains.
layout(location = 0) out vec2 q; layout(location = 1) flat out vec4 k; layout(location = 2) flat out vec4 s; layout(location = 3) flat out vec4 l;
void main() {
  P p = ps[gl_VertexIndex / 6]; const vec2 cs[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1)); q = cs[gl_VertexIndex % 6]; gl_Position = vec4(-9.0, -9.0, 0.0, 1.0); k = s = l = vec4(0.0); if (p.mat >= 512u) return; uint m = p.mat & 255u; int g = int(MM(m).x); if (g == 0) return;
  float a = p.ang, big = brad(m, p.seed), extra = p.age; vec2 r = vec2(0.40 + 0.18 * p.seed), at = p.x; l = ML(m);
  if (gl_InstanceIndex == 0) { if (big <= 0.0) return; at += vec2(1.5, -2.5); r = vec2(big * 1.5); a = 0.0; g = 99; }
  else if (g == 2) r = vec2(0.42 + 0.42 * h1(p.seed * 9.0));
  else if (g == 3) { vec4 h = mf[5 * NN + clamp(int(p.x.y + 0.5), 0, GH - 1) * GW + clamp(int(p.x.x + 0.5), 0, GW - 1)]; if (h.z > 0.03) a = atan(h.y, h.x) + (p.seed - 0.5) * 0.5 / (1.0 + 6.0 * h.z); r = vec2(1.15 + 0.7 * p.seed, 0.24); }
  else if (g == 5) extra = m == FLOUR ? p.pad : 0.0;
  else if (g == 6) { r = vec2(0.75 + 0.6 * p.seed); extra = length(p.v); }
  else if (g == 8) r = vec2(1.75, 0.62) * big;
  else if (g == 9) { extra = a * 1.7 + p.seed * 60.0; r = vec2(1.2, 1.2 * (0.25 + 0.75 * abs(cos(extra)))) * big; }
  else if (g == 13) { float e = p.age; r = vec2(2.2 + 3.4 * e) * (0.7 + 0.6 * p.seed); }
  else if (big > 0.0) r = vec2(big * (g == 12 ? 1.18 : 1.06));
  float c = cos(a), n = sin(a); vec2 d = q * r; vec2 x = at + vec2(c * d.x - n * d.y, n * d.x + c * d.y); vec2 px = U.view.xy + vec2(x.x / float(GW), 1.0 - x.y / float(GH)) * U.view.zw; gl_Position = vec4(px / U.res.xy * 2.0 - 1.0, 0.0, 1.0); k = vec4(p.K.rgb, a); s = vec4(p.seed, float(g), p.K.w, extra);
}
