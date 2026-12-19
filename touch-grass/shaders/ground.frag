#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lighting.glsl"
// Soil and thatch under the lawn: dark, so gaps between blades read as depth, not holes.
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec4 vCur;
layout(location = 2) in vec4 vPrev;
layout(location = 0) out vec4 outC;
layout(location = 1) out vec2 outVel;
void main() {
  vec2 p = vPos.xz;
  float n = fbm(p * 1.7) * 0.6 + fbm(p * 9.0) * 0.4;
  Surface s = surfaceDefault(mix(vec3(0.035, 0.03, 0.015), vec3(0.06, 0.075, 0.025), n), vec3(0.0, 1.0, 0.0));
  s.rough = 0.9; s.spec = 0.3;
  for (int i = 0; i < 8; i++) {
    vec4 pl = u.players[i];
    if (pl.w <= 0.0) continue;
    s.ao *= 1.0 - 0.6 * smoothstep(pl.w * 2.2, pl.w * 0.4, length(p - pl.xz)) * clamp(1.0 - pl.y / 2.0, 0.0, 1.0);
  }
  s.shadow = s.ao * 0.6;   // mostly under grass
  outC = vec4(shadeScene(s, vPos), 1.0);
  outVel = motionVector(vCur, vPrev);
}
