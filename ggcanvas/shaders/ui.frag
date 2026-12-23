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
// reference picture, with the size of the copy to look at in the second number. A negative outline is a material (ui.h: M_...).
float rect(vec2 p, vec2 h, float r) { vec2 q = abs(p) - h + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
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
    const float S = pc.a.z; const vec2 px = gl_FragCoord.xy, h = vb.xy; const vec3 dusk = vec3(0.38, 0.27, 0.42); vec4 r = vec4(dusk, 0); float d = rect(vu, h, vb.z);
    if (mat == 1) return vec4(marble(px / S, px / pc.a.xy), 1);
    if (mat == 6) return vec4(granite(px / S, mix(vec3(0.955, 0.905, 0.890), vec3(0.905, 0.875, 0.930), px.x / pc.a.x)), 1);
    if (mat == 2) { // a slab lying on top of everything: its face, two sides, and a wide shadow
        const float t = min(6.0 * S, h.y * 0.25); float e = d; for (int i = 1; i <= 6; i++) e = min(e, rect(vu - t * float(i) / 6.0, h, vb.z)); r.a = 0.34 * exp(-max(rect(vu - vec2(8, 12) * S, h, vb.z + 6.0 * S), 0.0) / (9.0 * S));
        r = over(r, vu.y - h.y > vu.x - h.x ? mix(vec3(0.86, 0.73, 0.74), vec3(0.80, 0.70, 0.78), vu.x / h.x * 0.5 + 0.5) : mix(vec3(0.74, 0.67, 0.78), vec3(0.66, 0.60, 0.74), vu.y / h.y * 0.5 + 0.5), clamp(0.5 - e, 0.0, 1.0));
        return over(r, marble(vu / S + 300.0, 0.5 + vu / h * 0.5) + 0.03 * smoothstep(-2.0 * S, 0.0, d), clamp(0.5 - d, 0.0, 1.0));
    }
    if (mat == 3 || mat == 4) { // a block to press, standing out or pushed in
        const float t = min(mat == 3 ? 3.0 * S : 1.4 * S, h.y * 0.25); const vec2 o2 = vec2(t * 0.5), hf = h - o2; const float f = rect(vu + o2, hf, vb.z); float e = f; for (int i = 1; i <= 4; i++) e = min(e, rect(vu + o2 - t * float(i) / 4.0, hf, vb.z));
        r.a = (mat == 3 ? 0.26 : 0.14) * (1.0 - smoothstep(-1.0 * S, 4.0 * S, rect(vu - vec2(1.0, 1.8) * S, h, vb.z))); const vec2 q = vu + o2 - hf; r = over(r, vc.rgb * (q.y > q.x ? vec3(0.84, 0.73, 0.76) : vec3(0.70, 0.63, 0.76)), clamp(0.5 - e, 0.0, 1.0));
        vec3 c = vc.rgb * mix(vec3(1.03, 1.02, 1.01), vec3(0.965, 0.945, 0.965), vu.y / h.y * 0.5 + 0.5); c = mix(c, c * vec3(0.84, 0.78, 0.86), 0.45 * veins(px / S * 1.7 + 90.0)); c += (mat == 3 ? 0.035 : -0.05) * smoothstep(-1.6 * S, 0.0, f) * step(vu.x + vu.y, 0.0); return over(r, c, clamp(0.5 - f, 0.0, 1.0));
    }
    if (mat == 5) { // a hollow cut into the stone
        const float m = min(h.x, h.y), in_ = -rect(vu - vec2(0.8, 1.4) * S * min(1.0, m / (5.0 * S)), h, vb.z); vec3 c = m > 6.0 * S ? mix(vc.rgb, granite(px / S, vc.rgb), 0.45) : vc.rgb; c *= mix(vec3(0.80, 0.74, 0.82), vec3(1), smoothstep(-1.0 * S, min(6.0 * S, m), in_)); c += 0.05 * smoothstep(-1.5, 0.0, d) * step(0.0, vu.y);
        return over(vec4(1, 0.985, 0.97, 0.7 * clamp(1.0 - abs(d - 0.5), 0.0, 1.0) * step(0.0, vu.y)), c, clamp(0.5 - d, 0.0, 1.0));
    }
    // 7: a cube to take hold of; 8: the little palace. Four looks at each pixel keep their edges smooth.
    vec4 sum = vec4(0); for (int i = 0; i < 4; i++) { const vec2 p = vu + (vec2(i & 1, i >> 1) - 0.5) * 0.5; vec4 q = vec4(0); if (mat == 7) block(p, vec2(0, -0.48 * h.x), h.x * 0.92, h.x * 0.95, vc.rgb, q); else q = palace((p - vec2(0, h.y)) * 156.0 / (2.0 * h.y) + vec2(0, 25), vec3(0.985, 0.925, 0.895), vc.rgb); sum += vec4(q.rgb * q.a, q.a); }
    if (mat == 7) r.a = 0.30 * exp(-max(length(vu - vec2(1.5, 3.0) * S) - h.x * 0.7, 0.0) / (2.0 * S)); return sum.a > 0.0 ? over(r, sum.rgb / sum.a, sum.a / 4.0) : r;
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
