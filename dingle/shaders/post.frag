#version 450
// upscale + grade + grain + vignette + theodolite scope + UI (field book / HUD)
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outc;
layout(binding = 1) uniform sampler2D sceneTex;
layout(binding = 2) uniform sampler2D uiTex;

vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

void main() {
    vec2 res = u.res.zw;
    float aspect = res.x / res.y;
    float scope = u.fx.x;
    vec3 c = texture(sceneTex, uv).rgb;
    vec2 cp = (uv - 0.5) * vec2(aspect, 1.0);
    if (scope > 0.0) {
        // slight chromatic fringe inside the glass
        float r = length(cp);
        vec2 dir = cp / max(r, 1e-4);
        float ab = r * r * 0.012 * scope;
        c.r = texture(sceneTex, uv + dir * ab).r; c.b = texture(sceneTex, uv - dir * ab).b;
    }
    // grade: cold, slightly desaturated, lifted blacks
    c = aces(c * 1.05);
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, 0.88) * u.tint.rgb;
    c = c * 0.97 + 0.015;
    // vignette
    float v = 1.0 - dot(cp, cp) * 0.35;
    c *= v;
    if (scope > 0.0) {
        float r = length(cp);
        float R = 0.43;
        float ring = smoothstep(R, R - 0.008, r);
        float inner = smoothstep(R - 0.002, R - 0.06, r);
        vec3 sc = c * mix(0.55, 1.0, inner);
        // reticle: fine cross, stadia hairs, and a broken centre
        vec2 px = cp * res.y;
        float lw = 0.8;
        float cross = 0.0;
        if (abs(px.x) < lw && abs(px.y) > 6.0) cross = 1.0;
        if (abs(px.y) < lw && abs(px.x) > 6.0) cross = 1.0;
        float st = 0.06 * res.y;
        if (abs(abs(px.y) - st) < lw && abs(px.x) < 0.03 * res.y) cross = 1.0;
        sc = mix(sc, vec3(0.02), cross * 0.85);
        float sb = smoothstep(0.0, 0.6, scope);
        c = mix(c, mix(vec3(0.0), sc, ring), sb);
    }
    // grain
    float g = hashf(uv * res + vec2(fract(u.cam.w * 7.0) * 131.0, fract(u.cam.w * 3.0) * 71.0)) - 0.5;
    c += g * u.fx.w * (0.6 + 0.4 * (1.0 - l));
    // fades
    c = mix(c, vec3(0.93, 0.93, 0.92), u.fx.z);
    c = mix(c, vec3(0.0), u.fx.y);
    // UI
    vec4 ui = texture(uiTex, uv);
    c = mix(c, ui.rgb, ui.a * u.fx2.x);
    outc = vec4(c, 1.0);
}
