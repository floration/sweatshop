#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "tex.glsl"
// how far the stuff bulges toward the glass: a pillow at four sizes plus the folds it was poured with
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
float pil(float c) { return pow(clamp((c - 0.30) / 0.70, 0.0, 1.0), 0.62); }
void main() {
  vec4 a = bic(F0, uv, 0.0), c = bic(F2, uv, 0.0); float s = max(a.a, 1e-4); if (a.a < 1e-3) { o = vec4(0.0); return; }
  float c0 = bic(BL, uv, 0.0).a, c1 = bic(BL, uv, 1.0).a, c2 = bic(BL, uv, 2.0).a, c3 = bic(BL, uv, 3.0).a, c4 = bic(BL, uv, 4.0).a; float h = 0.5 * pil(c0) + 1.0 * pil(c1) + 2.0 * pil(c2) + 3.4 * pil(c3) + 5.0 * pil(c4); 
  // the skin: a wider average irons out bumps the size of one dot, while lone droplets keep their own outline. Grains stay crisp.
  float av = a.a * 0.2; for (int i = 0; i < 8; i++) { float t = 0.7854 * float(i); av += 0.1 * textureLod(F0, uv + vec2(cos(t), sin(t)) * 1.9 / vec2(GW, GH), 0.0).a; }
  float gr = clamp(c.z / s, 0.0, 1.0), lone = smoothstep(0.05, 0.13, a.a) * smoothstep(0.16, 0.05, c1), cov = mix(max(smoothstep(0.17, 0.26, av), lone), smoothstep(0.05, 0.13, a.a), gr);
  o = vec4((h + (c.x / s - 0.5) * 5.0 * pil(c1)) * cov, cov, h * cov, c.x / s);
}
