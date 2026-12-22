#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(push_constant) uniform P { int which; } P_;   // -1: the camera, 0..2: a shadow cascade
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in uvec4 aD; layout(location = 3) in vec4 aC;
layout(location = 0) out vec2 vUv; layout(location = 1) flat out uint vF;
invariant gl_Position;
void main() {
  Inst t = I[gl_InstanceIndex]; vec4 p = vec4(aP, 1.);
  if ((aD.w & 2u) != 0u) { float w = U.cam.w; p.xyz += aN.w * .05 * vec3(sin(w * 1.7 + aP.x * 2.3 + t.r0.w), .4 * sin(w * 2.3 + aP.z * 3.1), cos(w * 1.3 + aP.y * 2.7 + t.r2.w)); }
  vec3 W = vec3(dot(t.r0, p), dot(t.r1, p), dot(t.r2, p)); vUv = aC.rg; vF = (aD.w & 2u) | (aD.y == 1u ? 4u : 0u); if (vF == 6u) vUv = aP.xy * 2. + aP.zz * 2.;
  gl_Position = P_.which < 0 ? U.vp * vec4(W, 1.) : U.sh[P_.which] * vec4(W, 1.);
}
