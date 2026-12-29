#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "sway.glsl"
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in uvec4 aD; layout(location = 3) in vec4 aC; layout(location = 4) in vec2 aT;
layout(location = 0) out vec3 vW; layout(location = 1) out vec3 vN; layout(location = 2) out vec3 vO; layout(location = 3) out vec3 vON; layout(location = 4) flat out uvec4 vD; layout(location = 5) out vec4 vC; layout(location = 6) out vec2 vT; layout(location = 7) flat out int vI;
invariant gl_Position;
void main() {
  Inst t = I[gl_InstanceIndex]; vec4 p = vec4(aP, 1.); vW = vec3(dot(t.r0, p), dot(t.r1, p), dot(t.r2, p)); vW += sway(vW, vec3(t.r0.w, t.r1.w, t.r2.w), float(aD.z) / 255.);
  vN = vec3(dot(t.r0.xyz, aN.xyz), dot(t.r1.xyz, aN.xyz), dot(t.r2.xyz, aN.xyz)); vO = aP; vON = aN.xyz; vD = aD; vC = vec4(aD.x == uint(M_GROUND) ? aC.rgb : toLin(aC.rgb), aC.a); vT = aT; vI = gl_InstanceIndex; gl_Position = U.vp * vec4(vW, 1.);
}
