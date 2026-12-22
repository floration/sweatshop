#version 450
layout(location = 0) in vec3 vN;
layout(location = 1) in vec4 vC;
layout(location = 2) in vec3 vW;
layout(location = 3) noperspective in vec3 vA;   // affine: the wobbly texture mapping of old hardware
layout(push_constant) uniform PC { mat4 vp; vec4 a; vec4 sun; vec4 fog; vec4 cam; } pc;
layout(location = 0) out vec4 outC;

float h21(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

// little procedural textures, 16 texels to a tile, picked by the face's main axis
float texel(int t, vec3 P, vec3 n) {
    vec3 an = abs(n); bool top = an.y > max(an.x, an.z);
    vec2 uv = top ? P.xz : (an.x > an.z ? vec2(P.z, P.y) : vec2(P.x, P.y));
    vec2 q = floor(uv * 16.0); float r = h21(q), r2 = h21(floor(q / 4.0) + 7.0);
    if (t == 1) {   // grass: speckles and darker tufts
        return 0.9 + 0.12 * r + (r > 0.9 ? 0.12 : 0.0) - (r2 < 0.25 ? 0.07 : 0.0);
    } else if (t == 2) {   // dirt: noise in layers
        float s = h21(vec2(floor(P.y * 8.0), 3.0)); return 0.84 + 0.14 * r + 0.1 * (s - 0.5);
    } else if (t == 3) {   // stone: offset blocks with dark joints
        float row = floor(q.y / 4.0); float bx = q.x + (mod(row, 2.0) > 0.5 ? 4.0 : 0.0);
        bool joint = mod(q.y, 4.0) < 0.5 || mod(bx, 8.0) < 0.5;
        float blk = h21(vec2(floor(bx / 8.0), row));
        return joint ? 0.68 : 0.86 + 0.1 * blk + 0.08 * r;
    } else if (t == 4) {   // wood: planks with grain
        vec2 w = top ? q.yx : q; float plank = floor(w.x / 5.0); float pv = h21(vec2(plank, 1.0));
        bool gap = mod(w.x, 5.0) < 0.5; float grain = h21(vec2(w.x, floor(w.y / 3.0)));
        return gap ? 0.62 : 0.86 + 0.1 * pv + 0.07 * grain;
    } else if (t == 5) {   // leaves: blotches
        return r > 0.72 ? 1.16 : (r < 0.28 ? 0.78 : 0.95);
    }
    return 1.0;
}

const float BAYER[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);

void main() {
    float mode = pc.a.y;
    if (mode > 0.5 && mode < 1.5) { outC = vC; return; }   // UI: premultiplied already
    float dist = length(vW - pc.cam.xyz);
    float f = smoothstep(pc.a.z, pc.a.w, dist);
    if (mode > 1.5) { outC = vC * (1.0 - f); return; }    // glow
    vec3 n = normalize(vN);
    vec3 c = vC.rgb;
    float m = vC.a;
    if (m > 0.75) {
        int tex = int(m + 0.5) - 1;
        if (tex > 0) c *= texel(tex, vA, n);
        float d = max(dot(n, pc.sun.xyz), 0.0);
        float hemi = 0.5 + 0.5 * n.y;
        c *= (0.36 + 0.24 * hemi + 0.6 * d) * mix(vec3(0.5, 0.6, 1.0), vec3(1.0), pc.cam.w);   // dusk takes the red out first
    } else if (m > 0.25) {
        // sea: bands of light that drift, in hard steps
        float t = pc.a.x;
        float w1 = sin(vA.x * 0.9 + vA.z * 0.35 + t * 0.8);
        float w2 = sin(vA.z * 1.4 - vA.x * 0.25 - t * 1.1);
        float glint = step(0.9, w1 * w2);
        c = c * (0.92 + 0.08 * floor(w1 * 2.0 + 2.0) / 4.0) + vec3(0.5, 0.7, 0.75) * glint * 0.2;
    }
    c = mix(c, pc.fog.rgb, f);
    // 15-bit colour with an ordered dither
    ivec2 fc = ivec2(gl_FragCoord.xy) & 3; float th = BAYER[fc.y * 4 + fc.x] / 16.0 - 0.5;
    c = floor(c * 31.0 + th + 0.5) / 31.0;
    outC = vec4(c, 1.0);
}
