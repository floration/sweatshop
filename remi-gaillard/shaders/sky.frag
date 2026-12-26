#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 o;

void main() {
    vec3 d = normalize(U.camF.xyz + U.camR.xyz * (vNdc.x * U.camR.w) - U.camU.xyz * (vNdc.y * U.camU.w)); vec3 c = skyBase(d); float s = dot(d, U.sun.xyz);
    if (d.y > 0.015) {      // fair weather clouds on a flat layer, brighter on the sun's side
        vec2 p = d.xz / (d.y + 0.12) * 1.15 + U.cam.w * 0.004, w = vec2(fbm(p * 1.7), fbm(p * 1.7 + 40.0)) * 0.7;
        float a = fbm(p * 1.3 + w) * 0.72 + fbm(p * 5.0 + w) * 0.28, b = fbm((p + U.sun.xz * 0.16) * 1.3 + w) * 0.72 + a * 0.28, k = smoothstep(0.52, 0.70, a) * smoothstep(0.015, 0.16, d.y);
        c = mix(c, mix(vec3(0.62, 0.72, 0.86), vec3(1.75, 1.70, 1.60), clamp(0.62 + (a - b) * 3.0 - (a - 0.52) * 0.9, 0.0, 1.0)), k * 0.92);
    }
    c += U.sunCol.rgb * smoothstep(0.99955, 0.99975, s) * 8.0; c = mix(c, vec3(0.05, 0.09, 0.03), smoothstep(-0.005, -0.03, d.y)); o = vec4(screen(c), 1.0);
}
