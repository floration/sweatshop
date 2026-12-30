#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "sway.glsl"
layout(push_constant) uniform P { int which; } P_;   // -1: the camera, 0..2: a shadow cascade
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in uvec4 aD; layout(location = 3) in vec4 aC; layout(location = 4) in vec2 aT;
layout(location = 0) out vec2 vT; layout(location = 1) flat out uint vM;
invariant gl_Position;
void main() {
  Inst t = I[gl_InstanceIndex]; vec4 p = vec4(aP, 1.); vec3 vW = vec3(dot(t.r0, p), dot(t.r1, p), dot(t.r2, p)); vW += sway(vW, vec3(t.r0.w, t.r1.w, t.r2.w), float(aD.z) / 255.); vT = aT; vM = aD.x == uint(M_BEAST) && (aD.y & 15u) == 4u ? 255u : aD.x;
  gl_Position = P_.which < 0 ? U.vp * vec4(vW, 1.) : U.sh[P_.which] * vec4(vW, 1.);
}
