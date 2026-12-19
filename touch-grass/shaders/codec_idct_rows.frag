#version 450
#extension GL_GOOGLE_include_directive : enable
#include "codec_common.glsl"
// Stage 11 decoder: inverse DCT along rows, plus the prediction = the decoded Y'CbCr frame (0..255, codec_bits).
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  int n = p.x & 7, bx = p.x - n;
  vec3 s = vec3(0.0);
  for (int k = 0; k < 8; k++) s += texelFetch(inColor, clampP(ivec2(bx + k, p.y)), 0).rgb * dctC(k) * dctCos(n, k);
  vec3 d = clamp(s + predict(p), 0.0, 255.0);
  outC = vec4(toLevels(d.x), toLevels(d.y), toLevels(d.z), abs(s.x));   // alpha: luma prediction error, for debug
}
