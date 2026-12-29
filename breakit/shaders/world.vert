#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in uvec4 aD; layout(location = 3) in vec4 aC;
layout(location = 0) out vec3 vW; layout(location = 1) out vec3 vN; layout(location = 2) out vec3 vO; layout(location = 3) out vec3 vON; layout(location = 4) flat out uvec4 vD; layout(location = 5) out vec4 vC; layout(location = 6) out float vWear; layout(location = 7) flat out int vI;
invariant gl_Position;
void main() {
  Inst t = I[gl_InstanceIndex]; vec4 p = vec4(aP, 1.);
  if ((aD.w & 2u) != 0u) { float w = U.cam.w; p.xyz += aN.w * .05 * vec3(sin(w * 1.7 + aP.x * 2.3 + t.r0.w), .4 * sin(w * 2.3 + aP.z * 3.1), cos(w * 1.3 + aP.y * 2.7 + t.r2.w)); }
  vW = vec3(dot(t.r0, p), dot(t.r1, p), dot(t.r2, p)); vN = vec3(dot(t.r0.xyz, aN.xyz), dot(t.r1.xyz, aN.xyz), dot(t.r2.xyz, aN.xyz)); vO = aP; vON = aN.xyz; vD = aD; vC = vec4(toLin(aC.rgb), aC.a); vWear = max((aD.w & 2u) != 0u ? 0. : aN.w, (int(t.x.z) & 12) != 0 ? 0. : t.x.w);   // flag 4: x.w is heat instead, flag 8: frost
  if (t.x.y > .5) { vD.x = uint(t.x.y - .5); vC = unpackUnorm4x8(floatBitsToUint(t.x.x)); vC.rgb = toLin(vC.rgb); vD.w |= 1u; }
  vI = gl_InstanceIndex; gl_Position = U.vp * vec4(vW, 1.);
}
