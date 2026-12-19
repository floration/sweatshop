#version 450
#extension GL_GOOGLE_include_directive : enable
#include "codec_common.glsl"
// Stage 11: forward 8-point DCT along each row of every 8x8 block. Pixel x in a block holds coefficient u = x % 8.
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  int k = p.x & 7, bx = p.x - k;
  vec3 s = vec3(0.0);
  for (int n = 0; n < 8; n++) s += texelFetch(inColor, clampP(ivec2(bx + n, p.y)), 0).rgb * dctCos(n, k);
  outC = vec4(s * dctC(k), 0.0);
}
