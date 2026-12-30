#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// every particle becomes a soft dot in the thickness, color and surface maps
layout(location = 0) out vec2 q; layout(location = 1) flat out vec4 k; layout(location = 2) flat out vec4 a; layout(location = 3) flat out vec4 b;
void main() {
  P p = ps[gl_VertexIndex / 6]; uint m = p.mat & 255u; const vec2 cs[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1)); q = cs[gl_VertexIndex % 6]; gl_Position = vec4(-9.0, -9.0, 0.0, 1.0); k = a = b = vec4(0.0);
  if (p.mat >= 512u) return; vec4 L = ML(m), M = MM(m); if (M.y <= 0.0) return; k = vec4(p.K.rgb, M.y); float t = clamp(p.K.w, 0.0, 1.0); vec3 col = p.K.rgb;
  if (m == 13u) k.rgb = mix(vec3(2.9, 3.1, 3.2), p.K.rgb, smoothstep(0.1, 0.7, t)); if (m == 12u) L.y += 0.22 * (1.0 - smoothstep(0.2, 0.5, t)); a = vec4(L.xyz, m == 13u ? t : 0.35 * smoothstep(0.75, 1.0, t)); b = vec4(p.z * M.w + 0.5 * (1.0 - M.w), L.w, M.x > 0.0 ? (m == FLOUR ? 1.0 - p.pad : 1.0) : 0.0, M.z); if (m == FLOUR) L.y = mix(L.y, 0.4, p.pad);
  float R = m == FROTH ? 2.2 : m == FLOUR ? mix(1.3, 1.8, p.pad) : M.x > 0.0 ? 1.3 : m == 8u ? 1.5 : 1.8; k.w *= 1.69 / (R * R); // liquids get wider dots, so they read as one skin
  vec2 x = p.x + q * R; gl_Position = vec4(x.x / float(GW) * 2.0 - 1.0, 1.0 - x.y / float(GH) * 2.0, 0.0, 1.0);
}
