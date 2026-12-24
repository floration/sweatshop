// tex.glsl - the picture maps, and a smooth way to read them
layout(binding = 11) uniform sampler2D F0; layout(binding = 12) uniform sampler2D F1; layout(binding = 13) uniform sampler2D F2;
layout(binding = 14) uniform sampler2D BL; layout(binding = 15) uniform sampler2D HT; layout(binding = 16) uniform sampler2D SC; layout(binding = 17) uniform sampler2D FT;
vec4 bic(sampler2D s, vec2 uv, float lod) { // B-spline: four bilinear reads
  vec2 sz = vec2(textureSize(s, int(lod))), p = uv * sz - 0.5, f = fract(p), b = floor(p), f2 = f * f, f3 = f2 * f; vec2 w0 = (1.0 - f) * (1.0 - f) * (1.0 - f) / 6.0, w1 = (4.0 - 6.0 * f2 + 3.0 * f3) / 6.0, w3 = f3 / 6.0, w2 = 1.0 - w0 - w1 - w3;
  vec2 g0 = w0 + w1, g1 = w2 + w3, h0 = (b - 0.5 + w1 / g0) / sz, h1 = (b + 1.5 + w3 / g1) / sz;
  return g0.y * (g0.x * textureLod(s, vec2(h0.x, h0.y), lod) + g1.x * textureLod(s, vec2(h1.x, h0.y), lod)) + g1.y * (g0.x * textureLod(s, vec2(h0.x, h1.y), lod) + g1.x * textureLod(s, vec2(h1.x, h1.y), lod));
}
vec2 wuv(vec2 p) { return vec2(p.x / float(GW), 1.0 - p.y / float(GH)); }
