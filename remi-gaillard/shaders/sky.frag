#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 o;

void main() {
    vec3 d = normalize(U.camF.xyz + U.camR.xyz * (vNdc.x * U.camR.w) - U.camU.xyz * (vNdc.y * U.camU.w)); vec3 c = skyBase(d); float s = dot(d, U.sun.xyz);
    if (under() || hof()) {      // a closed grey ceiling, rain clouds hanging lower in it. Over the courtyard it is bright and torn open in one place
        vec2 p = d.xz / (max(d.y, 0.0) + 0.16) * 0.9 + U.cam.w * vec2(0.006, 0.003), w = vec2(fbm(p * 1.1 + 5.0), fbm(p * 1.1 + 60.0)) * 1.3; float a = fbm(p * 0.8 + w) * 0.62 + fbm(p * 2.6 + w * 1.6) * 0.26 + fbm(p * 7.0 + w) * 0.12, k = smoothstep(0.0, 0.22, d.y);
        if (under()) c = mix(c, mix(vec3(0.20, 0.225, 0.26), vec3(0.95, 0.98, 1.02), smoothstep(0.30, 0.68, a)), 0.85 * k);
        else { c = mix(vec3(1.35, 1.38, 1.42), mix(vec3(1.02, 1.07, 1.14), vec3(1.9, 1.88, 1.85), smoothstep(0.32, 0.62, a)), k); float gap = smoothstep(0.60, 0.72, fbm(p * 0.7 + 23.0) * 0.8 + a * 0.2 + 0.16 * max(dot(d, normalize(vec3(0.55, 0.5, -0.65))), 0.0)); c = mix(c, vec3(0.30, 0.52, 0.95), gap * k * 0.75); }
        c = mix(c, vec3(0.05, 0.08, 0.04), smoothstep(-0.005, -0.03, d.y)); o = vec4(screen(c), 1.0); return;
    }
    if (d.y > 0.015) {      // fair weather clouds on a flat layer, brighter on the sun's side
        vec2 p = d.xz / (d.y + 0.12) * 1.15 + U.cam.w * 0.004, w = vec2(fbm(p * 1.7), fbm(p * 1.7 + 40.0)) * 0.7;
        float a = fbm(p * 1.3 + w) * 0.72 + fbm(p * 5.0 + w) * 0.28, b = fbm((p + U.sun.xz * 0.16) * 1.3 + w) * 0.72 + a * 0.28, k = smoothstep(0.52, 0.70, a) * smoothstep(0.015, 0.16, d.y);
        c = mix(c, mix(vec3(0.62, 0.72, 0.86), vec3(1.75, 1.70, 1.60), clamp(0.62 + (a - b) * 3.0 - (a - 0.52) * 0.9, 0.0, 1.0)), k * 0.92);
    }
    c += U.sunCol.rgb * smoothstep(0.99955, 0.99975, s) * 8.0; c = mix(c, vec3(0.05, 0.09, 0.03), smoothstep(-0.005, -0.03, d.y)); o = vec4(screen(c), 1.0);
}
