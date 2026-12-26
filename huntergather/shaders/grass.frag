#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "turf.glsl"
layout(location = 0) in vec3 vP; layout(location = 1) flat in vec3 vRoot; layout(location = 2) in vec2 vUp; layout(location = 0) out vec4 o;
void main() {
    float lu, nz; vec3 g = turfAt(vRoot.xz, turf(vRoot.xz, 1.0 - island(vRoot), lu, nz)); if (isAt(VOLCANO)) g *= vec3(0.55, 0.62, 0.42);
    g *= mix(0.86, 1.42, vUp.x) * (0.92 + 0.16 * vUp.y); g += g.g * vec3(0.10, 0.06, -0.03) * vUp.x; vec3 n = vec3(0, 1, 0);      // lit like the ground below, or it would look pasted on
    g *= 1.0 - 0.28 * u.wx.z; o = vec4(tone(haze(lit(g, n, vP, 1.0, 0.0, 0.0, shadow(vP, n)), vP)), 1);
}
