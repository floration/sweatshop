#version 450
#extension GL_GOOGLE_include_directive : enable
#include "codec_common.glsl"
// Stage 11: forward DCT along columns, then quantisation. Coefficient (u, v) is divided by the table entry x the
// frame's quantiser scale and rounded; what's kept is the dequantised value (what the decoder will see).
void main() {
  ivec2 p = ivec2(gl_FragCoord.xy);
  int v = p.y & 7, by = p.y - v, uu = p.x & 7;
  vec3 s = vec3(0.0);
  for (int n = 0; n < 8; n++) s += texelFetch(inColor, clampP(ivec2(p.x, by + n)), 0).rgb * dctCos(n, v);
  s *= dctC(v);
  int i = v * 8 + uu;
  vec3 q = vec3(QL[i], QC[i], QC[i]) * u.cod0.x;
  float dz = u.cod0.z > 0.5 ? 0.5 : 0.32;   // P frames: a dead zone around zero
  vec3 a = floor(abs(s) / q + dz);
  outC = vec4(sign(s) * a * q, 0.0);
}
