#version 460
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
    vec4 h = S.ivp * vec4(uv * 2 - 1, 0.5, 1); vec3 d = normalize(h.xyz / h.w - S.cam.xyz); float up = clamp(d.y, 0, 1), s = max(dot(d, S.sunD.xyz), 0);
    vec3 zen = S.skyC.rgb * vec3(1.5, 1.9, 2.6), hor = S.fogC.rgb * 2.0; vec3 c = mix(hor, zen, pow(up, 0.55)); c += S.sunC.rgb * (0.10 * pow(s, 6) + 0.35 * pow(s, 60) + 9 * smoothstep(0.99955, 0.9998, s));
    if (d.y > 0.02) { vec2 q = d.xz / (d.y + 0.12) * 1.3 + S.cam.w * 0.004; float n = fbm(vec3(q * 1.7, 3)); float k = smoothstep(0.52, 0.80, n) * smoothstep(0.02, 0.25, d.y); c = mix(c, S.skyC.rgb * 2.4 + S.sunC.rgb * (0.16 + 0.25 * pow(s, 8)), k * 0.75); }
    o = vec4(c, 1);
}
