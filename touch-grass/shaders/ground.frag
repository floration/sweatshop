#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Soil and thatch under the lawn: dark, so gaps between blades read as depth, not holes.
layout(location = 0) in vec3 vPos;
layout(location = 0) out vec4 outC;
void main() {
  vec2 p = vPos.xz;
  float n = fbm(p * 1.7) * 0.6 + fbm(p * 9.0) * 0.4;
  vec3 soil = mix(vec3(0.035, 0.03, 0.015), vec3(0.06, 0.075, 0.025), n);
  float ao = 1.0;
  for (int i = 0; i < 8; i++) {
    vec4 pl = u.players[i];
    if (pl.w <= 0.0) continue;
    ao *= 1.0 - 0.6 * smoothstep(pl.w * 2.2, pl.w * 0.4, length(p - pl.xz)) * clamp(1.0 - pl.y / 2.0, 0.0, 1.0);
  }
  vec3 sun = u.sunCol.rgb * u.sunDir.w;
  vec3 c = soil * (sun * max(u.sunDir.y, 0.0) * 0.6 + ZENITH * u.sunCol.w) * ao;
  c = applyFog(c, vPos);
  outC = vec4(tonemap(c), 1.0);
}
