#version 450
// Modes (ext.x * 255):
//   0 unlit vertex colour      1 lit vertex colour        2 lit car texture * vertex colour
//   3 car glass (texture, glossy)  4 asphalt ground (procedural)  5 soft round particle (uv -1..1)
//   6 blob shadow (uv -1..1)   7 sky (unlit, no fog)       8 unlit, no fog (debug overlays)
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 sun; vec4 fog; vec4 sky; } pc;
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 nrm;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 col;
layout(location = 4) flat in vec4 ext;
layout(location = 0) out vec4 o;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float gridLine(vec2 p, float spacing, float width) {
    vec2 g = abs(fract(p / spacing + 0.5) - 0.5) * spacing;
    vec2 w = fwidth(p) * 0.75 + width;
    vec2 l = 1.0 - smoothstep(w * 0.5, w, g);
    return max(l.x, l.y);
}

void main() {
    int mode = int(ext.x * 255.0 + 0.5);
    vec3 skyCol = pc.sky.rgb;
    vec3 base = col.rgb; float a = col.a;
    if (mode == 7 || mode == 8) { o = vec4(base, a); return; }
    if (mode == 6) { float d = length(uv); o = vec4(0, 0, 0, a * pow(clamp(1.0 - d, 0.0, 1.0), 1.2)); return; }
    vec3 N = normalize(nrm);
    vec3 V = normalize(pc.cam.xyz - wp);
    float dist = length(pc.cam.xyz - wp);
    float spec = 0.0, gloss = 40.0, refl = 0.0;
    if (mode == 2 || mode == 3) { base *= texture(tex, uv).rgb; spec = 0.35; gloss = 50.0; refl = 0.08; }
    if (mode == 3) { spec = 0.9; gloss = 120.0; refl = 0.35; base *= 0.6; }
    if (mode == 4) {
        vec2 p = wp.xz;
        float n = vnoise(p * 3.1) * 0.5 + vnoise(p * 0.37) * 0.35 + hash(floor(p * 24.0)) * 0.15;
        float tile = hash(floor(p / 4.0)) * 0.05;
        base *= 0.86 + n * 0.22 + tile;
        float fade = clamp(1.0 - dist / 160.0, 0.0, 1.0);
        base = mix(base, base * 1.45 + 0.03, gridLine(p, 10.0, 0.06) * 0.5 * fade);
        base = mix(base, base * 1.18, gridLine(p, 2.0, 0.02) * 0.35 * fade * fade);
        spec = 0.05; gloss = 8.0;
    }
    if (mode == 5) {
        float d = length(uv);
        a *= smoothstep(1.0, 0.2, d);
        if (a < 0.003) discard;
        vec3 c = base * (0.75 + 0.35 * pc.sun.w);
        float f = 1.0 - exp(-dist * pc.fog.x);
        o = vec4(mix(c, skyCol, f), a); return;
    }
    vec3 c = base;
    if (mode != 0) {
        vec3 L = normalize(pc.sun.xyz);
        float ndl = max(dot(N, L), 0.0);
        vec3 amb = mix(vec3(0.20, 0.19, 0.17), skyCol * 0.85, N.y * 0.5 + 0.5);
        vec3 H = normalize(L + V);
        float s = pow(max(dot(N, H), 0.0), gloss) * spec * ndl;
        float fres = pow(1.0 - max(dot(N, V), 0.0), 4.0);
        c = base * (amb * 0.9 + vec3(1.0, 0.95, 0.86) * ndl * 1.05) + vec3(s) + skyCol * (refl + fres * refl * 2.0);
    }
    float f = 1.0 - exp(-dist * pc.fog.x);
    o = vec4(mix(c, skyCol, f), a);
}
