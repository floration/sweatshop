#version 460
#extension GL_GOOGLE_include_directive : enable
#include "stone.glsl"
layout(binding = 9) uniform sampler2D font;
layout(binding = 20) uniform sampler2D pic;
layout(binding = 21) uniform sampler2D room; // the 3D view of the scene, drawn when vb.x is -3
layout(binding = 25) uniform sampler2D shot; // the capture preview, -4
layout(location = 0) in vec2 vu; layout(location = 1) in vec4 vc; layout(location = 2) flat in vec4 vb;
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 a; } pc; // size of the screen, size of the interface
// vb: half width, half height, corner radius, outline width. A negative half width means a glyph, or, below -1.5, the
// reference picture, with the size of the copy to look at in the second number. A negative outline is a material (ui.h: M_...),
// and those have square corners and no outlines: what stands out throws a shadow, and what is pushed in has one inside.
float rect(vec2 p, vec2 h, float r) { vec2 q = abs(p) - h + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
// The shadow of a rectangle, blurred. 0 to 1.
float soft(vec2 p, vec2 h, float blur) { const vec2 f = 0.5 * (tanh(0.85 * (p + h) / blur) - tanh(0.85 * (p - h) / blur)); return f.x * f.y; }
// Veins that wander, some sharp and most of them soft. 0 to 1.
float veins(vec2 p) {
    const vec2 w = vec2(sFbm(p * 0.006), sFbm(p * 0.006 + 40.0)) - 0.5; p += w * 170.0; const float a = abs(sFbm(p * vec2(0.0042, 0.0075)) - 0.5), b = abs(sFbm(p * vec2(0.013, 0.008) + 70.0) - 0.5);
    return 0.75 * exp(-a * 34.0) * smoothstep(0.30, 0.62, sNoise(p * 0.008 + 5.0)) + 0.35 * exp(-b * 46.0);
}
vec3 marble(vec2 p, vec2 at) {
    // cream above, blush in the middle, lilac below, and clouds of the same colors in the stone
    const float k = clamp(at.y + (sFbm(p * 0.0045 + 20.0) - 0.5) * 0.75, 0.0, 1.0); vec3 c = mix(mix(vec3(0.977, 0.951, 0.918), vec3(0.965, 0.906, 0.886), smoothstep(0.0, 0.5, k)), vec3(0.895, 0.865, 0.930), smoothstep(0.42, 1.0, k));
    const float v = veins(p); return mix(c, mix(vec3(0.80, 0.70, 0.76), vec3(0.72, 0.72, 0.82), sNoise(p * 0.006)), 0.42 * v) + 0.018 * (sNoise(p * 0.02) - 0.5);
}
// Granite: soft crystals of three colors in a pale ground
vec3 granite(vec2 p, vec3 c) {
    const float a = sNoise(p * 0.45), b = sNoise(p * 0.30 + 31.0), d = sNoise(p * 0.55 + 77.0); c += 0.05 * (sFbm(p * 0.012) - 0.5);
    c = mix(c, c * vec3(0.96, 0.86, 0.87), 0.40 * smoothstep(0.50, 0.95, a)); c = mix(c, c * vec3(0.85, 0.85, 0.93), 0.40 * smoothstep(0.55, 0.95, b)); return mix(c, vec3(1.0, 0.985, 0.97), 0.40 * smoothstep(0.55, 0.95, d));
}
vec4 over(vec4 under, vec3 c, float a) { const float t = a + under.a * (1.0 - a); return vec4(t > 0.0 ? (c * a + under.rgb * under.a * (1.0 - a)) / t : c, t); }
vec4 stone(int mat) {
    const float S = pc.a.z; const vec2 px = gl_FragCoord.xy, h = vb.xy; const vec3 dusk = vec3(0.34, 0.23, 0.40); vec4 r = vec4(dusk, 0); const float d = rect(vu, h, 0.0), face = clamp(0.5 - d, 0.0, 1.0);
    if (mat == 1) return vec4(marble(px / S, px / pc.a.xy), 1);
    if (mat == 6) return vec4(granite(px / S, mix(vec3(0.955, 0.905, 0.890), vec3(0.905, 0.875, 0.930), px.x / pc.a.x)), 1);
    if (mat == 7) return vec4(vc.rgb, 0.60 * soft(vu - vec2(0.0, 1.5) * S, h, vb.z) * clamp(d + 0.5, 0.0, 1.0)); // only a shadow, in any color, around something else
    if (mat == 2) { // a slab floating above everything, with a wide shadow and a close one
        r.a = 1.0 - (1.0 - 0.38 * soft(vu - vec2(0, 14) * S, h, 17.0 * S)) * (1.0 - 0.26 * soft(vu - vec2(0, 2) * S, h, 4.0 * S)); return over(r, marble(vu / S + 300.0, 0.5 + vu / h * 0.5), face);
    }
    vec3 c = vc.rgb;
    if (mat == 5) { if (min(h.x, h.y) > 6.0 * S) c = mix(c, granite(px / S, c), 0.45); } // a hollow
    else c = mix(c, c * vec3(0.84, 0.78, 0.86), 0.45 * veins(px / S * 1.7 + 90.0)) * mix(vec3(1.02, 1.015, 1.01), vec3(0.975, 0.96, 0.975), vu.y / h.y * 0.5 + 0.5); // 3: a plate to press, 4: the same pushed in
    if (mat == 3) r.a = 1.0 - (1.0 - 0.34 * soft(vu - vec2(0.6, 2.4) * S, h, 2.9 * S)) * (1.0 - 0.22 * soft(vu - vec2(0.2, 0.7) * S, h, 1.0 * S));
    else { const float b = min(3.0 * S, 0.45 * min(h.x, h.y)); c *= mix(vec3(1), mat == 4 ? vec3(0.66, 0.52, 0.60) : vec3(0.68, 0.60, 0.72), clamp(1.0 - soft(vu - vec2(0.35, 0.6) * b, h + 0.35 * b, b), 0.0, 1.0)); }
    return over(r, c, face);
}
void main() {
    if (vb.x < -3.5) { o = vec4(textureLod(shot, vu, 0.0).rgb, vc.a); return; }
    if (vb.x < -2.5) { o = vec4(textureLod(room, vu, 0.0).rgb, vc.a); return; }
    if (vb.x < -1.5) { o = vec4(textureLod(pic, vu, vb.y).rgb, vc.a); return; }
    if (vb.x < 0.0) { o = vec4(vc.rgb, vc.a * textureLod(font, vu, 0.0).r); return; }
    if (vb.w < -0.5) { o = stone(int(0.5 - vb.w)); o.rgb += grain(gl_FragCoord.xy); o.a *= vc.a; return; }
    float d = rect(vu, vb.xy, vb.z);
    if (vb.w > 0.0) d = abs(d + vb.w * 0.5) - vb.w * 0.5;
    o = vec4(vc.rgb, vc.a * clamp(0.5 - d, 0.0, 1.0));
}
