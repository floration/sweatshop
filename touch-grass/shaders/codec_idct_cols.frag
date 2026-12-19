#version 450
#extension GL_GOOGLE_include_directive : enable
#include "codec_common.glsl"
// Stage 11 decoder: inverse DCT along columns.
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  int n = p.y & 7, by = p.y - n;
  vec3 s = vec3(0.0);
  for (int k = 0; k < 8; k++) s += texelFetch(inColor, clampP(ivec2(p.x, by + k)), 0).rgb * dctC(k) * dctCos(n, k);
  outC = vec4(s, 0.0);
}
