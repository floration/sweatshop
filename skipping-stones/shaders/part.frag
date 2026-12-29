#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Drops: they light up at the side away from the sun and are clear elsewhere.
layout(location = 0) in vec2 vUv; layout(location = 1) flat in vec4 vC; layout(location = 2) in vec3 vW; layout(location = 3) flat in float vS; layout(location = 0) out vec4 oC;
void main() {
  float r = length(vUv); if (r > 1.) discard; vec3 V = normalize(U.cam.xyz - vW), X = normalize(cross(vec3(0., 1., 0.), V)), Y = cross(V, X), N = normalize(X * vUv.x + Y * vUv.y + V * sqrt(max(0., 1. - r * r))); vec3 sun = U.sunCol.rgb * U.sun.w * vS;
  float F = .04 + .5 * pow(1. - max(dot(N, V), 0.), 3.); vec3 c = envSpec(refract(-V, N, .75), .3) * .75 + envSpec(reflect(-V, N), .1) * F + sun * (.10 + .5 * pow(max(dot(-V, U.sun.xyz), 0.), 5.)) + sun * pow(max(dot(N, normalize(V + U.sun.xyz)), 0.), 60.) * .8; float a = vC.a * smoothstep(1., .5, r); oC = vec4(haze(c * vC.rgb, vW) * a, a * .75);
}
