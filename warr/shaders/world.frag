#version 450
layout(location = 0) in vec3 vN;
layout(location = 1) in vec4 vC;
layout(location = 2) in vec3 vW;
layout(location = 3) noperspective in vec3 vA;   // affine: the wobbly mapping of old hardware
layout(push_constant) uniform PC { mat4 vp; vec4 a; vec4 sun; vec4 fog; vec4 cam; } pc;
layout(location = 0) out vec4 outC;

float h21(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

// little procedural textures, 4 texels a metre on the battlefield, picked by the face's main axis
float texel(int t, vec3 P, vec3 n) {
    vec3 an = abs(n); bool top = an.y > max(an.x, an.z);
    vec2 uv = top ? P.xz : (an.x > an.z ? vec2(P.z, P.y) : vec2(P.x, P.y));
    vec2 q = floor(uv * 4.0); float r = h21(q), r2 = h21(floor(q / 4.0) + 7.0);
    if (t == 1) {          // grass: speckles and darker tufts
        return 0.92 + 0.1 * r + (r > 0.93 ? 0.1 : 0.0) - (r2 < 0.3 ? 0.06 : 0.0);
    } else if (t == 2) {   // dirt
        return 0.86 + 0.14 * r;
    } else if (t == 3) {   // stone blocks
        float row = floor(q.y / 2.0); float bx = q.x + (mod(row, 2.0) > 0.5 ? 2.0 : 0.0);
        bool joint = mod(q.y, 2.0) < 0.5 && r > 0.5 || mod(bx, 4.0) < 0.5;
        return joint ? 0.72 : 0.88 + 0.1 * h21(vec2(floor(bx / 4.0), row));
    } else if (t == 4) {   // wood planks
        vec2 w = top ? q.yx : q; bool gap = mod(w.x, 3.0) < 0.5; return gap ? 0.7 : 0.86 + 0.1 * h21(vec2(floor(w.x / 3.0), 1.0)) + 0.05 * r;
    } else if (t == 5) {   // leaves
        return r > 0.7 ? 1.14 : (r < 0.3 ? 0.8 : 0.96);
    } else if (t == 6) {   // cloth: a coarse weave
        return 0.92 + 0.08 * mod(q.x + q.y, 2.0);
    }
    return 1.0;
}

const float BAYER[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);

// The war table's map. n.x = ground height (metres), n.y = terrain kind, n.z = table style.
// Contour lines in ink, hatching for woods, ripples for water, all drawn on paper grain.
vec3 paper(vec3 c, vec3 P, float h, float kind, float style) {
    float sc = 100.0;                 // the map is 1:100 of the field
    vec2 uv = P.xz * sc;
    float grain = h21(floor(uv * 1.5)) * 0.06 + h21(floor(uv * 0.25)) * 0.05;
    vec3 ink = style > 2.5 ? vec3(0.4, 1.0, 0.9) : (style < 0.5 ? vec3(0.12, 0.08, 0.05) : vec3(0.22, 0.13, 0.08));
    if (style < 2.5) c *= 0.95 + grain;
    float hh = h / 2.0; float fw = max(fwidth(hh), 0.001);
    float d = abs(fract(hh + 0.5) - 0.5) / fw;
    float lineA = 1.0 - smoothstep(0.4, 1.2, d);
    bool major = mod(floor(hh + 0.5), 4.0) < 0.5;
    float k = lineA * (major ? 0.55 : 0.3);
    int kd = int(kind + 0.5);
    if (kd == 1) {   // woods: little tree circles
        vec2 g = fract(uv / 3.0) - 0.5; float rr = length(g);
        if (rr > 0.22 && rr < 0.34) k = max(k, 0.5);
    } else if (kd == 2 || kd == 3) {   // water
        float w = sin(uv.y * 1.6 + sin(uv.x * 0.6) * 1.5);
        if (w > 0.85) k = max(k, kd == 3 ? 0.2 : 0.35);
        ink = style > 2.5 ? vec3(0.2, 0.5, 1.0) : vec3(0.12, 0.25, 0.5);
    } else if (kd == 4) {   // marsh: short dashes
        vec2 g = fract(uv / vec2(2.5, 1.5)); if (g.y < 0.15 && g.x < 0.5) k = max(k, 0.45);
    } else if (kd == 8) {   // village: tiny blocks
        vec2 g = fract(uv / 2.0); if (g.x > 0.25 && g.x < 0.7 && g.y > 0.3 && g.y < 0.75) k = max(k, 0.7);
    } else if (kd == 6) {   // rock: cross-hatching
        if (fract((uv.x + uv.y) / 1.2) < 0.2 || fract((uv.x - uv.y) / 1.2) < 0.2) k = max(k, 0.45);
    } else if (kd == 10) {  // trench: zigzag
        if (abs(fract(uv.x / 2.0) - 0.5) * 2.0 - fract(uv.y / 2.0) < 0.15 && abs(abs(fract(uv.x / 2.0) - 0.5) * 2.0 - fract(uv.y / 2.0)) < 0.2) k = max(k, 0.6);
    }
    if (style > 2.5) return c + ink * k * 1.2;   // hologram: glowing lines on a dark plate
    return mix(c, ink, k);
}

void main() {
    float mode = pc.a.y;
    if (mode > 0.5 && mode < 1.5) { outC = vC; return; }   // UI: premultiplied already
    float dist = length(vW - pc.cam.xyz);
    float f = smoothstep(pc.a.z, pc.a.w, dist);
    if (mode > 1.5) { outC = vC * (1.0 - f); return; }    // glow
    vec3 n = normalize(vN);
    vec3 c = vC.rgb;
    float m = vC.a;
    if (m > 7.5) {
        c = paper(c, vA, vN.x, vN.y, vN.z);
        if (vN.z < 2.5) { c *= 0.82 + 0.18 * max(dot(vec3(0, 1, 0), pc.sun.xyz), 0.0); }
    } else if (m > 0.75) {
        int tex = int(m + 0.5) - 1;
        if (tex > 0) c *= texel(tex, vA, n);
        float d = max(dot(n, pc.sun.xyz), 0.0);
        float hemi = 0.5 + 0.5 * n.y;
        c *= 0.38 + 0.24 * hemi + 0.58 * d;
    } else if (m > 0.25) {
        float t = pc.a.x;
        float w1 = sin(vA.x * 0.35 + vA.z * 0.15 + t * 0.8);
        float w2 = sin(vA.z * 0.5 - vA.x * 0.1 - t * 1.1);
        float glint = step(0.9, w1 * w2);
        c = c * (0.92 + 0.08 * floor(w1 * 2.0 + 2.0) / 4.0) + vec3(0.5, 0.7, 0.75) * glint * 0.2;
    }
    c = mix(c, pc.fog.rgb, f);
    // 15-bit colour with an ordered dither
    ivec2 fc = ivec2(gl_FragCoord.xy) & 3; float th = BAYER[fc.y * 4 + fc.x] / 16.0 - 0.5;
    c = floor(c * 31.0 + th + 0.5) / 31.0;
    outC = vec4(c, 1.0);
}
