#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in vec4 aC; layout(location = 3) in vec4 aM; layout(location = 4) in vec2 aUV;
layout(location = 0) out vec3 vP; layout(location = 1) out vec3 vN; layout(location = 2) out vec4 vC; layout(location = 3) out vec3 vM; layout(location = 4) out vec2 vUV; layout(location = 5) flat out int vK; layout(location = 6) flat out int vS;
void main() { vP = aP; vS = int(aN.w * 32767. + .5); vN = aN.xyz; vC = vec4(aC.rgb * aC.rgb, aC.a); vM = aM.xyz; vK = int(aM.w * 255. + .5); vUV = aUV; gl_Position = u.vp * vec4(aP, 1); }
