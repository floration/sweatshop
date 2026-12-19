#version 450
#extension GL_GOOGLE_include_directive : enable
#include "codec_common.glsl"
// Stage 11 decoder output: chroma upsampled from its subsampled grid (bilinear between the chroma sample centres,
// as a player does), a deblocking filter on the 8x8 luma edges (smooths a step across a block edge if it is small
// enough to be a quantisation artefact rather than real detail), then Y'CbCr -> RGB. This is also what the next
// frame predicts from; the debug views are a separate pass (codec_view.frag) so they don't leak into it.
vec2 chromaSample(ivec2 b, ivec2 cs) {   // the chroma of subsampling block b
  vec2 s = vec2(0.0);
  for (int j = 0; j < cs.y; j++) for (int i = 0; i < cs.x; i++) s += texelFetch(inColor, clampP(b * cs + ivec2(i, j)), 0).yz;
  return s / float(cs.x * cs.y);
}
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy), cs = chromaBlock();
  vec4 d = texelFetch(inColor, p, 0);
  float y = d.x;
  // deblocking: across a vertical / horizontal 8x8 edge next to this pixel
  float thr = 2.5 * u.cod0.x * 16.0 * u.cod1.y;
  int bx = p.x & 7, by = p.y & 7;
  if (u.cod1.y > 0.0 && (bx == 0 || bx == 7)) {
    float o = texelFetch(inColor, clampP(p + ivec2(bx == 0 ? -1 : 1, 0)), 0).x;
    if (abs(o - y) < thr) y = mix(y, (y + o) * 0.5, 0.5 * u.cod1.y);
  }
  if (u.cod1.y > 0.0 && (by == 0 || by == 7)) {
    float o = texelFetch(inColor, clampP(p + ivec2(0, by == 0 ? -1 : 1)), 0).x;
    if (abs(o - y) < thr) y = mix(y, (y + o) * 0.5, 0.5 * u.cod1.y);
  }
  vec2 ch = d.yz;
  if (cs != ivec2(1)) {
    vec2 f = (vec2(p) + 0.5) / vec2(cs) - 0.5;
    ivec2 b0 = ivec2(floor(f));
    vec2 t = f - vec2(b0);
    ivec2 nb = (texSize() + cs - 1) / cs - 1;
    vec2 c00 = chromaSample(clamp(b0, ivec2(0), nb), cs), c10 = chromaSample(clamp(b0 + ivec2(1, 0), ivec2(0), nb), cs);
    vec2 c01 = chromaSample(clamp(b0 + ivec2(0, 1), ivec2(0), nb), cs), c11 = chromaSample(clamp(b0 + ivec2(1, 1), ivec2(0), nb), cs);
    ch = mix(mix(c00, c10, t.x), mix(c01, c11, t.x), t.y);
  }
  outC = vec4(yccToRgb(vec3(y, ch)), 1.0);
}
