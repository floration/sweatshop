#version 450
#include "common.glsl"
layout(location = 0) in vec2 vP;
layout(location = 0) out vec4 o;
void main() {
    vec3 d = normalize(U.camF.xyz + U.camR.xyz * vP.x * U.camR.w - U.camU.xyz * vP.y * U.camU.w);
    float t = U.cam.w;
    vec3 c = mix(U.skyHor.rgb, U.skyTop.rgb, smoothstep(-0.05, 0.6, d.y));
    // stars
    if (U.skyTop.w > 0.0 && d.y > 0.0) {
        vec3 g = d * 170.0; vec3 id = floor(g); float h = h3(id);
        float thr = 1.0 - 0.012 * U.skyTop.w;
        if (h > thr) { vec3 f = fract(g) - 0.5; float s = smoothstep(0.35, 0.0, length(f)); c += vec3(s * (0.6 + 0.4 * sin(t * 3.0 + h * 90.0))) * smoothstep(0.0, 0.25, d.y); }
    }
    // clouds
    if (U.clouds.x > 0.0 && d.y > 0.0) {
        vec2 p = d.xz / (d.y + 0.15) * 1.4 + vec2(t * 0.015, t * 0.006);
        float n = n3(vec3(p, t * 0.01)) * 0.6 + n3(vec3(p * 2.3, 3.0)) * 0.3 + n3(vec3(p * 5.1, 7.0)) * 0.1;
        float cl = smoothstep(0.45, 0.75, n) * U.clouds.x * smoothstep(0.0, 0.2, d.y);
        c = mix(c, U.clouds.yzw * (0.6 + 0.4 * n), cl);
    }
    // moon / sun disc with a soft glow
    float m = dot(d, U.sun.xyz);
    c += U.sunCol.rgb * (smoothstep(0.9988, 0.9992, m) * 2.0 + pow(max(m, 0.0), 300.0) * 0.6 + pow(max(m, 0.0), 12.0) * 0.12) * U.skyHor.w;
    c = mix(c, U.fogCol.rgb, smoothstep(0.03, -0.2, d.y));
    o = vec4(c, 5000.0);
}
