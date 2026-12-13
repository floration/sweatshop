#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Skiibal's trees, cut out of flat cards that turn to face you. Four kinds, picked per tree from its seed:
//   spruce (most of them): narrow, many drooping layers with ragged needle edges, snow lying on each layer
//   fir: broader and denser, fewer layers, loaded with snow
//   pine: a tall bare reddish trunk with a few flat clumps of needles near the top
//   snag: a dead grey trunk with bare branches and a streak of snow down one side
// Chunky pixels on the card itself (finer than before), lit from one side, darker under each layer.
// uv.xy runs -1..1 across and bottom to top, uv.z is a per-tree seed, c.rgb a tint, c.a how much snow.
layout(location=0) in vec3 uv; layout(location=1) in vec4 c; layout(location=2) in vec3 r;
layout(location=0) out vec4 o;
float th3(int a, int b, int s) { return hash(ivec3(a, b, s)); }
void main() {
    const float RX = 28.0, RY = 72.0;
    int ix = int(floor(uv.x * RX * 0.5)), iy = int(floor((uv.y * 0.5 + 0.5) * RY));
    float px = (float(ix) + 0.5) / (RX * 0.5), pt = (float(iy) + 0.5) / RY, ax = abs(px), lit = px * 0.5 + 0.5;
    int sid = int(uv.z * 97.0 + 0.5); float pick = th3(sid, 11, 5);
    int sp = pick < 0.45 ? 0 : pick < 0.72 ? 1 : pick < 0.9 ? 2 : 3;
    float n = th3(ix + 64, iy, sid), n2 = th3(ix + 64, iy, sid + 300);
    vec3 snowC = vec3(0.80, 0.85, 0.92), col = vec3(0); float snowy = 0.0; bool hit = false;
    if (sp <= 1) {   // spruce / fir
        bool fir = sp == 1; float base = fir ? 0.05 : 0.07;
        if (pt < base + 0.05 && ax < 0.06) { hit = true; col = vec3(0.14, 0.10, 0.08) * (0.7 + 0.5 * lit); }
        float ft = (pt - base) / (1.0 - base);
        if (ft > 0.0 && ft < 1.0) {
            float L = fir ? 7.0 : 11.0 + floor(th3(sid, 2, 2) * 4.0), lf = ft * L, li = floor(lf), k = fract(lf);
            float env = pow(1.0 - ft, fir ? 0.95 : 0.85) * (fir ? 0.97 : 0.8) * (0.9 + 0.2 * th3(sid, 3, 3));
            float w = env * (fir ? (0.68 + 0.32 * (1.0 - k)) : (0.40 + 0.60 * pow(1.0 - k, 1.6)));
            w += (th3(int(li), px < 0.0 ? 0 : 1, sid + 7) - 0.5) * 0.2 * env + (n - 0.5) * 0.05;   // each layer, each side, its own length; needle fuzz
            if (ax < w && !(ax > w * 0.78 && n2 < 0.35)) {
                hit = true;
                float sh = 0.5 + 0.38 * lit + 0.22 * k - (k < 0.22 ? 0.22 : 0.0) - 0.12 * (1.0 - ax / max(w, 0.01));   // light from one side, shadow under the layer above, dark heart
                vec3 needle = mix(vec3(0.030, 0.068, 0.048), vec3(0.065, 0.125, 0.078), n) * c.rgb;
                float sn = (k > (fir ? 0.5 : 0.66) && n2 < (fir ? 0.95 : 0.85)) ? 1.0 : 0.0; sn = max(sn, step(0.94, ft));
                snowy = sn * c.a; col = mix(needle * sh, snowC * (0.75 + 0.3 * lit), snowy);
            }
        }
    } else if (sp == 2) {   // pine: bare trunk, flat clumps up top
        float tw = mix(0.065, 0.025, pt);
        if (pt < 0.88 && ax < tw) { hit = true; col = vec3(0.26, 0.14, 0.08) * (0.6 + 0.6 * (px / tw * 0.5 + 0.5)) * (0.8 + 0.35 * n); }
        for (int j = 0; j < 5; j++) {
            float cy = 0.52 + 0.095 * float(j) + (th3(sid, j, 21) - 0.5) * 0.05, cx = j == 4 ? 0.0 : (th3(sid, j, 22) - 0.5) * 0.9;
            float rx = 0.36 + 0.18 * th3(sid, j, 23) - 0.05 * float(j), ry = 0.045 + 0.025 * th3(sid, j, 24);
            if (abs(pt - cy + 0.012) < 0.009 && ((cx > 0.0 && px > 0.0 && px < cx) || (cx < 0.0 && px < 0.0 && px > cx)) && !hit) { hit = true; col = vec3(0.2, 0.11, 0.07); }   // the limb out to the clump
            vec2 d = vec2((px - cx) / rx, (pt - cy) / ry); float q = dot(d, d) + (n - 0.5) * 0.55;
            if (q < 1.0) { hit = true; float top = d.y; snowy = (top > 0.2 && n2 < 0.9 ? 1.0 : 0.0) * c.a; float sh = 0.5 + 0.35 * lit + 0.25 * clamp(d.y, 0.0, 1.0);
                col = mix(mix(vec3(0.04, 0.085, 0.05), vec3(0.07, 0.13, 0.07), n) * c.rgb * sh, snowC * (0.75 + 0.3 * lit), snowy); }
        }
    } else {   // a dead snag
        float tw = mix(0.055, 0.008, clamp(pt / 0.92, 0.0, 1.0));
        if (pt < 0.92 && ax < tw) { hit = true; col = vec3(0.24, 0.21, 0.18) * (0.6 + 0.6 * (px / tw * 0.5 + 0.5)) * (0.85 + 0.3 * n); snowy = (px < 0.0 && n < 0.35 ? 0.7 : 0.0) * c.a; col = mix(col, snowC, snowy); }
        for (int j = 0; j < 8; j++) {
            float y0 = 0.28 + 0.075 * float(j) + (th3(sid, j, 31) - 0.5) * 0.04, dir = (j % 2 == 0) ? 1.0 : -1.0, ln = (0.55 - 0.05 * float(j)) * (0.5 + 0.6 * th3(sid, j, 32)), rise = 0.05 + 0.08 * th3(sid, j, 33);
            float u = px * dir; if (u <= 0.0 || u > ln) continue; float yy = y0 + rise * (u / ln) - 0.02 * (u / ln) * (u / ln), bt = 0.006 + 0.008 * (1.0 - u / ln);
            if (abs(pt - yy) < bt) { hit = true; bool topS = pt > yy; col = topS && c.a > 0.3 ? snowC * 0.85 : vec3(0.22, 0.19, 0.16) * (0.75 + 0.3 * n); snowy = topS ? c.a : 0.0; }
        }
    }
    if (!hit) discard;
    float d = length(r);
    if (thermal()) { o = vec4(vec3(mix(0.13 + 0.03 * snowy, 0.10, fogAmt(r, 1.0))), 1); return; }
    col *= 1.0 + v.env.y * 0.8;
    o = vec4(mix(col, skyCol(r / d), fogAmt(r, 1.0)), 1);
}
