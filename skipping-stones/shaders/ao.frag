#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Horizon-based ambient occlusion from the depth buffer, then (which = 1) a depth-aware blur.
layout(push_constant) uniform P { int which; } P_;
layout(location = 0) in vec2 vUv; layout(location = 0) out vec4 oC;
vec3 pos(vec2 uv) { float z = textureLod(tDepth, uv, 0.).r; vec4 p = U.ivp * vec4(uv * 2. - 1., max(z, 1e-6), 1.); return p.xyz / p.w; }
float lin(vec2 uv) { return U.mode.y / max(textureLod(tDepth, uv, 0.).r, 1e-6); }
void main() {
  float z = textureLod(tDepth, vUv, 0.).r;
  if (P_.which == 1) { float s = 0., w = 0., zc = lin(vUv); for (int y = -2; y <= 1; y++) for (int x = -2; x <= 1; x++) { vec2 uv = vUv + (vec2(x, y) + .5) * U.res.zw; float k = exp(-abs(lin(uv) - zc) / (zc * .012 + .003)); s += textureLod(tScene, uv, 0.).r * k; w += k; } oC = vec4(w > 0. ? s / w : 1.); return; }
  if (z <= 1e-6) { oC = vec4(1.); return; }
  vec2 e = U.res.zw; vec3 p = pos(vUv); float zl = lin(vUv); vec3 r1 = pos(vUv + vec2(e.x, 0.)) - p, l1 = p - pos(vUv - vec2(e.x, 0.)), u1 = pos(vUv + vec2(0., e.y)) - p, d1 = p - pos(vUv - vec2(0., e.y));
  vec3 dx = dot(r1, r1) < dot(l1, l1) ? r1 : l1, dy = dot(u1, u1) < dot(d1, d1) ? u1 : d1, N = normalize(cross(dy, dx)), V = normalize(U.cam.xyz - p); if (dot(N, V) < 0.) N = -N;
  float occ = 0.; const int DIR = 4, ST = 5; float R = min(.55, .12 + zl * .10), px = R * U.res.y / (zl * 1.2) ; px = min(px, U.res.y * .12); if (px < 2.) { oC = vec4(1.); return; } float j = ign(gl_FragCoord.xy), j2 = fract(j * 7.13 + .37);
  for (int i = 0; i < DIR; i++) { float a = (float(i) + j) * 2. * PI / float(DIR); vec2 dv = vec2(cos(a), sin(a)) * e * px; float h = .08; for (int k = 0; k < ST; k++) { float t = (float(k) + .25 + j2 * .75) / float(ST); t *= t; vec3 q = pos(vUv + dv * t) - p; float l = length(q), s = dot(q, N) / max(l, 1e-5), f = clamp(1. - l / R, 0., 1.); h = max(h, mix(.08, s, min(1., f * 1.6))); } occ += h - .08; }
  oC = vec4(clamp(1. - occ / float(DIR) * 1.35, 0., 1.));
}
