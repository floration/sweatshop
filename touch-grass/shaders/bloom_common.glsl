// Stage 10 bloom: a mip chain of the scene light (each level half the size), then back up with a tent filter,
// summing every level. That approximates a lens/sensor point spread function with a long tail (light scattering in
// glass, coatings and the sensor stack). No threshold: everything scatters a little, bright things visibly so.
// Downsample: the 13-tap filter from "Next Generation Post Processing in Call of Duty: Advanced Warfare" (Jimenez
// 2014). The first level weights its 5 groups by 1 / (1 + luma) (Karis average), so a single hot pixel or a tiny
// specular can't flicker as a big blob: temporally stable bloom.
#include "post_common.glsl"
vec3 bt(vec2 uv) { return max(texture(inColor, uv).rgb, 0.0); }
float karis(vec3 c) { return 1.0 / (1.0 + luma(c)); }
vec3 downsample13(bool firstLevel) {
  vec2 t = 1.0 / vec2(textureSize(inColor, 0));
  vec3 a = bt(vUV + t * vec2(-2, -2)), b = bt(vUV + t * vec2(0, -2)), c = bt(vUV + t * vec2(2, -2));
  vec3 d = bt(vUV + t * vec2(-2, 0)), e = bt(vUV), f = bt(vUV + t * vec2(2, 0));
  vec3 g = bt(vUV + t * vec2(-2, 2)), h = bt(vUV + t * vec2(0, 2)), i = bt(vUV + t * vec2(2, 2));
  vec3 j = bt(vUV + t * vec2(-1, -1)), k = bt(vUV + t * vec2(1, -1)), l = bt(vUV + t * vec2(-1, 1)), m = bt(vUV + t * vec2(1, 1));
  vec3 g0 = (j + k + l + m) * 0.25, g1 = (a + b + d + e) * 0.25, g2 = (b + c + e + f) * 0.25, g3 = (d + e + g + h) * 0.25, g4 = (e + f + h + i) * 0.25;
  if (!firstLevel) return g0 * 0.5 + (g1 + g2 + g3 + g4) * 0.125;
  float w0 = karis(g0) * 0.5, w1 = karis(g1) * 0.125, w2 = karis(g2) * 0.125, w3 = karis(g3) * 0.125, w4 = karis(g4) * 0.125;
  return (g0 * w0 + g1 * w1 + g2 * w2 + g3 * w3 + g4 * w4) / (w0 + w1 + w2 + w3 + w4);
}
