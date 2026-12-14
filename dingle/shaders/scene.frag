#version 450
// The hollow. Terrain + bare trees are sphere-traced; props are analytic.
// The world is warped instead of bending rays: y += K * d^2 (d = horizontal distance from the camera).
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outc;

#define K (u.world.x)
#define DEPTH (u.world.y)
const float HUT_X = 14.0, HUT_Z = -88.0, HUT_HX = 2.6, HUT_HZ = 3.0;

// note: GLSL smoothstep is undefined for edge0 > edge1, so reversed ramps use smooth01
float smooth01(float a, float b, float v) { float t = clamp((v - a) / (b - a), 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }
float terrainRaw(vec2 p) {
    float r = length(p);
    float bowl = 1.0 - smooth01(30.0, 135.0, r);
    float h = -DEPTH * bowl;
    h += (vnoise(p / 23.0) - 0.5) * 3.2 + (vnoise(p / 7.1) - 0.5) * 0.7;
    float zs = 12.0 * sin(p.x / 37.0) - 6.0, dz = p.y - zs;
    float smask = smooth01(64.0, 46.0, r);
    h -= 1.3 * exp(-dz * dz / 5.0) * smask;
    return h;
}
float terrainH(vec2 p, float hutY) {
    float h = terrainRaw(p);
    float d = max(abs(p.x - HUT_X) - (HUT_HX + 1.0), abs(p.y - HUT_Z) - (HUT_HZ + 1.0));
    float m = smooth01(4.0, 0.0, d);
    return mix(h, hutY, m);
}
float treeDensity(vec2 p) {
    float r = length(p);
    float d = smooth01(62.0, 84.0, r) * 0.75;
    d *= 1.0 - smooth01(165.0, 195.0, r) * 0.8;
    d *= smooth01(0.25, 0.65, vnoise(p / 38.0)) * 1.3;
    if (abs(p.x) < 6.0 && p.y > 55.0) d = 0.0;
    if (abs(p.x - HUT_X) < 9.0 && abs(p.y - HUT_Z) < 9.0) d = 0.0;
    return d;
}
float sdCap(vec3 p, vec3 a, vec3 b, float ra, float rb) {
    vec3 pa = p - a, ba = b - a; float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h) - mix(ra, rb, h);
}
// bare winter tree in the cell containing p (p.y is height above ground)
float sdTree(vec3 q, float gh) {
    vec2 cell = floor(q.xz / 9.0); int ix = int(cell.x), iz = int(cell.y);
    float jx = hash2i(ix * 7 + 3, iz * 13 + 5), jz = hash2i(ix * 11 + 1, iz * 5 + 9), e = hash2i(ix * 3 + 17, iz * 19 + 2);
    // distance to the edge of this cell: never step further than that plus a margin, or a neighbour's trunk could be skipped
    vec2 lc = q.xz - (cell + 0.5) * 9.0;
    float edge = 4.5 - max(abs(lc.x), abs(lc.y)) + 1.2;
    vec2 c = (cell + 0.5 + (vec2(jx, jz) - 0.5) * 0.6) * 9.0;
    if (e >= treeDensity(c)) return edge;
    float r = 0.15 + 0.16 * jx, h = 5.0 + 7.0 * jz;
    vec3 p = vec3(q.x - c.x, q.y - gh, q.z - c.y);
    float bound = length(vec2(p.x, p.z)) - 2.9;
    if (bound > 1.0) return min(bound, edge);
    float lean = (hash2i(ix, iz * 3) - 0.5) * 0.8;
    vec3 top = vec3(lean, h, lean * 0.5);
    float d = sdCap(p, vec3(0, -0.5, 0), top, r, r * 0.25);
    for (int k = 0; k < 5; k++) {
        float a = hash2i(ix * 5 + k, iz * 7 - k) * 6.2832;
        float by = h * (0.35 + 0.12 * float(k));
        float L = 1.1 + 1.0 * hash2i(ix + k * 13, iz + 3);
        vec3 b0 = top * (by / h);
        vec3 b1 = b0 + vec3(cos(a) * L * 0.75, L * 0.75, sin(a) * L * 0.75);
        d = min(d, sdCap(p, b0, b1, r * 0.4, r * 0.08));
        vec3 b2 = b1 + vec3(cos(a + 1.1) * L * 0.4, L * 0.45, sin(a + 1.1) * L * 0.4);
        d = min(d, sdCap(p, mix(b0, b1, 0.6), b2, r * 0.15, r * 0.04));
    }
    return d;
}
float gHutY;
// returns distance; mat: 1 terrain 2 tree
float map(vec3 p, out int mat) {
    vec2 dd = p.xz - u.cam.xz; float bend = K * dot(dd, dd);
    vec3 q = vec3(p.x, p.y - bend, p.z);
    float gh = terrainH(q.xz, gHutY);
    float dt = (q.y - gh) * 0.55;
    float far = length(dd);
    float dtr = far < 260.0 ? sdTree(q, gh) : 1e9;   // beyond this, trees are sub-pixel noise
    float lip = 1.0 + 2.0 * K * length(dd);
    mat = dtr < dt ? 2 : 1;
    return min(dt, dtr) / lip;
}
float mapD(vec3 p) { int m; return map(p, m); }
vec3 calcNormal(vec3 p, float t) {
    float e = 0.004 * t + 0.01;
    vec2 k = vec2(1, -1);
    return normalize(k.xyy * mapD(p + k.xyy * e) + k.yyx * mapD(p + k.yyx * e) + k.yxy * mapD(p + k.yxy * e) + k.xxx * mapD(p + k.xxx * e));
}

// ---- analytic primitives ----
float iBox(vec3 ro, vec3 rd, vec3 c, vec3 h, out vec3 n) {
    vec3 o = ro - c; vec3 m = 1.0 / rd; vec3 k = abs(m) * h;
    vec3 t1 = -m * o - k, t2 = -m * o + k;
    float tN = max(max(t1.x, t1.y), t1.z), tF = min(min(t2.x, t2.y), t2.z);
    if (tN > tF || tF < 0.0) return -1.0;
    n = -sign(rd) * step(t1.yzx, t1.xyz) * step(t1.zxy, t1.xyz);
    return tN > 0.0 ? tN : -1.0;
}
float iSph(vec3 ro, vec3 rd, vec3 c, float r) {
    vec3 oc = ro - c; float b = dot(oc, rd), cc = dot(oc, oc) - r * r, h = b * b - cc;
    if (h < 0.0) return -1.0; return -b - sqrt(h);
}
float iEll(vec3 ro, vec3 rd, vec3 c, vec3 ra, out vec3 n) {
    vec3 ocn = (ro - c) / ra, rdn = rd / ra;
    float a = dot(rdn, rdn), b = dot(ocn, rdn), cc = dot(ocn, ocn), h = b * b - a * (cc - 1.0);
    if (h < 0.0) return -1.0;
    float t = (-b - sqrt(h)) / a;
    n = normalize((ro + rd * t - c) / (ra * ra));
    return t;
}
float iCyl(vec3 ro, vec3 rd, vec3 b, float h, float r, out vec3 n) { // vertical
    vec3 o = ro - b; float a = dot(rd.xz, rd.xz), bq = dot(o.xz, rd.xz), c = dot(o.xz, o.xz) - r * r, disc = bq * bq - a * c;
    if (disc < 0.0) return -1.0;
    float t = (-bq - sqrt(disc)) / a; float y = o.y + t * rd.y;
    if (t > 0.0 && y > 0.0 && y < h) { vec2 c2 = (o.xz + rd.xz * t) / r; n = vec3(c2.x, 0.0, c2.y); return t; }
    float tc = (h - o.y) / rd.y; vec2 pc = o.xz + rd.xz * tc;
    if (tc > 0.0 && dot(pc, pc) < r * r) { n = vec3(0, 1, 0); return tc; }
    return -1.0;
}
float iCap(vec3 ro, vec3 rd, vec3 pa, vec3 pb, float r, out vec3 n) {
    vec3 ba = pb - pa, oa = ro - pa;
    float baba = dot(ba, ba), bard = dot(ba, rd), baoa = dot(ba, oa), rdoa = dot(rd, oa), oaoa = dot(oa, oa);
    float a = baba - bard * bard, b = baba * rdoa - baoa * bard, c = baba * oaoa - baoa * baoa - r * r * baba, h = b * b - a * c;
    if (h < 0.0) return -1.0;
    float t = (-b - sqrt(h)) / a; float y = baoa + t * bard;
    if (y > 0.0 && y < baba) { vec3 p = ro + rd * t; n = normalize(p - pa - ba * (y / baba)); return t; }
    vec3 oc = (y <= 0.0) ? oa : ro - pb; b = dot(rd, oc); c = dot(oc, oc) - r * r; h = b * b - c;
    if (h > 0.0) { t = -b - sqrt(h); n = normalize(ro + rd * t - ((y <= 0.0) ? pa : pb)); return t; }
    return -1.0;
}

struct Hit { float t; vec3 n; int mat; vec3 lp; };
void take(inout Hit H, float t, vec3 n, int mat, vec3 lp) { if (t > 0.0 && t < H.t) { H.t = t; H.n = n; H.mat = mat; H.lp = lp; } }

void hollis(vec3 ro, vec3 rd, vec4 P, vec4 Q, inout Hit H) {
    vec3 o = ro - P.xyz;
    // bounding cylinder
    vec3 bn; if (iCyl(o, rd, vec3(0, -0.1, 0), 4.3, 0.9, bn) < 0.0 && length(o.xz) > 0.9) return;
    // Q.x body yaw, Q.y height of the chalk mark on the staff, Q.z head turn, floor(Q.w) variant (0 Hollis, 1 the observer, 2 the staff alone), fract(Q.w) head tilt
    int variant = int(floor(Q.w + 0.001)); float tilt = fract(Q.w) * 1.2;
    float ca = cos(Q.x), sa = sin(Q.x);
    mat2 R = mat2(ca, -sa, sa, ca);
    vec2 rxz = R * o.xz; vec3 lo = vec3(rxz.x, o.y, rxz.y);
    vec2 dxz = R * rd.xz; vec3 ld = vec3(dxz.x, rd.y, dxz.y);
    mat2 Ri = mat2(ca, sa, -sa, ca);
    Hit L; L.t = H.t; L.mat = 0; L.n = vec3(0, 1, 0); L.lp = vec3(0); vec3 n; float t;
    if (variant != 2) {
        int coat = variant == 1 ? 25 : 20;
        // legs below a long coat
        t = iCap(lo, ld, vec3(0.10, 0.07, 0.0), vec3(0.10, 0.62, 0.0), 0.072, n); take(L, t, n, 22, lo + ld * t);
        t = iCap(lo, ld, vec3(-0.10, 0.07, 0.0), vec3(-0.10, 0.62, 0.0), 0.072, n); take(L, t, n, 22, lo + ld * t);
        t = iEll(lo, ld, vec3(0.0, 0.80, -0.01), vec3(0.25, 0.47, 0.19), n); take(L, t, n, coat, lo + ld * t);
        t = iCap(lo, ld, vec3(0.0, 0.97, 0.0), vec3(0.0, 1.42, 0.0), 0.195, n); take(L, t, n, coat, lo + ld * t);
        t = iCap(lo, ld, vec3(-0.18, 1.45, 0.0), vec3(0.18, 1.45, 0.0), 0.08, n); take(L, t, n, coat, lo + ld * t);
        // the neck is a little too long
        t = iCap(lo, ld, vec3(0.0, 1.48, 0.0), vec3(0.0, 1.68, 0.01), 0.05, n); take(L, t, n, 21, lo + ld * t);
        if (variant == 0) {
            // right hand on the staff; the left arm hangs straight down, and the hand ends below the knee
            t = iCap(lo, ld, vec3(0.21, 1.43, 0.0), vec3(0.30, 1.12, 0.17), 0.06, n); take(L, t, n, coat, lo + ld * t);
            t = iCap(lo, ld, vec3(0.28, 1.12, 0.18), vec3(0.33, 1.15, 0.21), 0.047, n); take(L, t, n, 21, lo + ld * t);
            t = iCap(lo, ld, vec3(-0.22, 1.43, 0.0), vec3(-0.27, 0.64, 0.03), 0.06, n); take(L, t, n, coat, lo + ld * t);
            t = iCap(lo, ld, vec3(-0.27, 0.62, 0.03), vec3(-0.28, 0.46, 0.04), 0.043, n); take(L, t, n, 21, lo + ld * t);
        } else {
            // the observer, both hands on the instrument
            t = iCap(lo, ld, vec3(0.21, 1.43, 0.0), vec3(0.13, 1.30, 0.33), 0.06, n); take(L, t, n, coat, lo + ld * t);
            t = iCap(lo, ld, vec3(-0.21, 1.43, 0.0), vec3(-0.13, 1.30, 0.33), 0.06, n); take(L, t, n, coat, lo + ld * t);
        }
        // the head pivots at the top of the neck. It turns and tilts on its own, independent of the body.
        float ch = cos(Q.z), sh = sin(Q.z); mat2 Rh = mat2(ch, -sh, sh, ch);
        float ct = cos(tilt), st = sin(tilt); mat2 Rt = mat2(ct, -st, st, ct);
        vec3 ho = lo - vec3(0.0, 1.64, 0.0);
        vec2 a2 = Rh * ho.xz; ho = vec3(a2.x, ho.y, a2.y); a2 = Rt * ho.xy; ho = vec3(a2, ho.z);
        vec3 hd = ld; a2 = Rh * hd.xz; hd = vec3(a2.x, hd.y, a2.y); a2 = Rt * hd.xy; hd = vec3(a2, hd.z);
        Hit Hh; Hh.t = L.t; Hh.mat = 0; Hh.n = vec3(0, 1, 0); Hh.lp = vec3(0);
        vec3 e; t = iEll(ho, hd, vec3(0.0, 0.13, 0.0), vec3(0.105, 0.13, 0.115), e); take(Hh, t, e, variant == 1 ? 27 : 26, ho + hd * t);
        if (variant == 0) {
            t = iCyl(ho, hd, vec3(0.0, 0.215, 0.0), 0.025, 0.22, n); take(Hh, t, n, 22, ho + hd * t);
            t = iCyl(ho, hd, vec3(0.0, 0.215, 0.0), 0.14, 0.12, n); take(Hh, t, n, 22, ho + hd * t);
        }
        if (Hh.mat != 0 && Hh.t < L.t) {
            vec2 b2 = mat2(ct, st, -st, ct) * Hh.n.xy; vec3 nb = vec3(b2, Hh.n.z);
            b2 = mat2(ch, sh, -sh, ch) * nb.xz; nb = vec3(b2.x, nb.y, b2.y);
            L.t = Hh.t; L.mat = Hh.mat; L.n = nb; L.lp = Hh.lp;
        }
    }
    if (variant != 1) {
        // the staff: 3 m levelling staff, face toward the observer (+z local). lp.z carries the chalk mark's height.
        t = iBox(lo, ld, vec3(0.34, 1.5, 0.24), vec3(0.035, 1.5, 0.012), n);
        if (t > 0.0 && t < L.t) { vec3 q = lo + ld * t; L.t = t; L.n = n; L.mat = 23; L.lp = vec3(q.x, q.y, Q.y); }
    }
    if (L.mat != 0 && L.t < H.t) { H.t = L.t; H.mat = L.mat; H.lp = L.lp; vec2 nn = Ri * L.n.xz; H.n = normalize(vec3(nn.x, L.n.y, nn.y)); }
}

Hit props(vec3 ro, vec3 rd, float tmax) {
    Hit H; H.t = tmax; H.mat = 0; H.n = vec3(0, 1, 0); H.lp = vec3(0);
    int n = int(u.counts.x);
    for (int i = 0; i < n; i++) {
        vec4 P = u.prop[i], Q = u.prop2[i]; int ty = int(P.w); vec3 nn; float t;
        if (ty == 0) { // cairn: a heap of three rough stones
            t = iEll(ro, rd, P.xyz + vec3(0, 0.05, 0), vec3(0.78, 0.42, 0.70), nn); take(H, t, nn, 10, ro + rd * t - P.xyz);
            t = iEll(ro, rd, P.xyz + vec3(0.06, 0.48, -0.04), vec3(0.52, 0.27, 0.47), nn); take(H, t, nn, 10, ro + rd * t - P.xyz + 3.0);
            t = iEll(ro, rd, P.xyz + vec3(-0.03, 0.78, 0.02), vec3(0.32, 0.18, 0.30), nn); take(H, t, nn, 10, ro + rd * t - P.xyz + 7.0);
        }
        else if (ty == 1) {
            t = iCyl(ro, rd, P.xyz, Q.x, Q.y, nn); take(H, t, nn, 11, ro + rd * t - P.xyz);
            float fs = Q.y / 0.03;  // flag scales with the pole's visibility widening
            t = iBox(ro, rd, P.xyz + vec3(0.22 * fs, Q.x - 0.15 * fs, 0), vec3(0.2 * fs, 0.13 * fs, 0.01 + Q.y * 0.3), nn); take(H, t, nn, 19, ro + rd * t - P.xyz);
        }
        else if (ty == 2) { t = iCyl(ro, rd, P.xyz, Q.x, Q.y, nn); take(H, t, nn, 12, ro + rd * t - P.xyz); }
        else if (ty == 3) { t = iBox(ro, rd, P.xyz, Q.xyz, nn); take(H, t, nn, 13 + int(Q.w), ro + rd * t - P.xyz); }
        else if (ty == 7) { hollis(ro, rd, P, Q, H); }
        else if (ty == 8) {
            t = iCap(ro, rd, P.xyz + vec3(0.35, 0, 0.2), P.xyz + vec3(0, 1.3, 0), 0.025, nn); take(H, t, nn, 15, ro + rd * t - P.xyz);
            t = iCap(ro, rd, P.xyz + vec3(-0.35, 0, 0.2), P.xyz + vec3(0, 1.3, 0), 0.025, nn); take(H, t, nn, 15, ro + rd * t - P.xyz);
            t = iCap(ro, rd, P.xyz + vec3(0, 0, -0.4), P.xyz + vec3(0, 1.3, 0), 0.025, nn); take(H, t, nn, 15, ro + rd * t - P.xyz);
            t = iBox(ro, rd, P.xyz + vec3(0, 1.42, 0), vec3(0.09, 0.12, 0.07), nn); take(H, t, nn, 18, ro + rd * t - P.xyz);
            vec3 tel = vec3(sin(Q.x), 0.0, cos(Q.x));   // the telescope points along its yaw
            t = iCap(ro, rd, P.xyz + vec3(0, 1.5, 0) - tel * 0.12, P.xyz + vec3(0, 1.5, 0) + tel * 0.16, 0.035, nn); take(H, t, nn, 18, ro + rd * t - P.xyz);
        }
    }
    return H;
}
bool boxShadow(vec3 ro, vec3 rd) {
    int n = int(u.counts.x);
    for (int i = 0; i < n; i++) {
        vec4 P = u.prop[i], Q = u.prop2[i]; vec3 nn;
        if (int(P.w) == 3 && iBox(ro, rd, P.xyz, Q.xyz, nn) > 0.0) return true;
    }
    return false;
}
float softShadow(vec3 ro, vec3 rd) {
    float res = 1.0, t = 0.3;
    for (int i = 0; i < 28; i++) {
        float h = mapD(ro + rd * t);
        res = min(res, 10.0 * h / t);
        t += clamp(h, 0.2, 6.0);
        if (res < 0.02 || t > 80.0) break;
    }
    return clamp(res, 0.0, 1.0);
}

vec3 sunDir() { return normalize(u.sun.xyz); }
vec3 skyCol(vec3 rd) {
    float overcast = u.tint.w;
    vec3 zen = mix(vec3(0.24, 0.40, 0.70), vec3(0.66, 0.68, 0.70), overcast);
    vec3 hor = mix(vec3(0.74, 0.78, 0.82), vec3(0.80, 0.80, 0.79), overcast);
    float y = max(rd.y, 0.0);
    vec3 c = mix(hor, zen, pow(y, 0.6));
    float s = max(dot(rd, sunDir()), 0.0);
    c += vec3(1.0, 0.9, 0.75) * (pow(s, 900.0) * 6.0 * (1.0 - overcast * 0.9) + pow(s, 12.0) * 0.25 * (1.0 - overcast * 0.5));
    // high thin cloud
    if (rd.y > 0.0) {
        vec2 cp = rd.xz / (rd.y + 0.15) * 3.0 + u.cam.w * 0.01;
        float cl = vnoise(cp) * 0.6 + vnoise(cp * 2.7) * 0.4;
        c = mix(c, vec3(0.86, 0.86, 0.85), smoothstep(0.55, 0.95, cl) * (0.12 + overcast * 0.7) * smoothstep(0.0, 0.2, rd.y));
    }
    return c * u.world.w;
}

vec3 bark(vec3 p) { float n = vnoise(p.xz * 7.0 + p.y * 2.0) * 0.5 + vnoise(vec2(p.y * 9.0, p.x * 3.0)) * 0.5; return mix(vec3(0.20, 0.19, 0.17), vec3(0.36, 0.35, 0.30), n) * mix(vec3(1), vec3(0.85, 1.0, 0.8), smoothstep(0.6, 0.9, n)); }

vec3 shade(vec3 ro, vec3 rd, float t, vec3 n, int mat, vec3 lp) {
    vec3 p = ro + rd * t;
    vec2 dd = p.xz - u.cam.xz; vec3 q = vec3(p.x, p.y - K * dot(dd, dd), p.z);
    vec3 alb = vec3(0.5); float spec = 0.0; float rough = 1.0;
    bool water = false;
    float ao = 1.0;
    if (mat == 1) {
        float slope = 1.0 - n.y;
        float detailFade = exp(-t / 45.0);
        float n1 = vnoise(q.xz * 0.045), n2 = vnoise(q.xz * 0.21 + 7.0), n3 = vnoise(q.xz * 1.1 + 3.0), n4 = vnoise(q.xz * 4.3);
        vec3 paleGrass = vec3(0.60, 0.55, 0.40), deadBracken = vec3(0.42, 0.32, 0.22), heather = vec3(0.24, 0.21, 0.19), moss = vec3(0.30, 0.34, 0.20), earth = vec3(0.30, 0.26, 0.21), rock = vec3(0.45, 0.44, 0.42);
        alb = mix(moss, paleGrass, smooth01(0.3, 0.7, n2 * 0.7 + n3 * 0.3));
        alb = mix(alb, deadBracken, smooth01(0.55, 0.75, n1) * smooth01(0.05, 0.25, slope));
        alb = mix(alb, heather, smooth01(0.6, 0.8, n2 * 0.5 + n1 * 0.5) * 0.8);
        alb = mix(alb, earth, smooth01(0.3, 0.55, slope));
        alb = mix(alb, rock * (0.8 + 0.3 * n3), smooth01(0.45, 0.7, slope + (n3 - 0.5) * 0.3));
        alb *= 1.0 + (n4 - 0.5) * 0.3 * exp(-t / 18.0) + (n3 - 0.5) * 0.2 * detailFade;
        float zs = 12.0 * sin(q.x / 37.0) - 6.0; float dz = abs(q.z - zs); float smask = smooth01(64.0, 46.0, length(q.xz));
        if (smask > 0.6 && dz < 1.2 * smask) water = true;
        else alb = mix(alb, vec3(0.17, 0.15, 0.12), smooth01(2.8, 1.25, dz) * smask);
        // hut floor: flagstones
        if (abs(q.x - HUT_X) < HUT_HX && abs(q.z - HUT_Z) < HUT_HZ) { vec2 f = fract(q.xz * 1.4); alb = vec3(0.33, 0.31, 0.29) * (0.8 + 0.2 * smoothstep(0.0, 0.06, min(min(f.x, f.y), min(1.0 - f.x, 1.0 - f.y)))); }
        // hoar frost in small patches on the flats (day 1)
        alb = mix(alb, vec3(0.70, 0.72, 0.76), u.fx2.y * 0.4 * smooth01(0.85, 0.97, n.y) * smooth01(0.55, 0.85, vnoise(q.xz * 1.7 + 11.0)) * (0.6 + 0.4 * n4));
        // cavity occlusion from the heightfield
        float hc = terrainH(q.xz, gHutY);
        float avg = (terrainH(q.xz + vec2(3.0, 0.0), gHutY) + terrainH(q.xz - vec2(3.0, 0.0), gHutY) + terrainH(q.xz + vec2(0.0, 3.0), gHutY) + terrainH(q.xz - vec2(0.0, 3.0), gHutY)) * 0.25;
        ao = clamp(1.0 + (hc - avg) * 0.35, 0.55, 1.15);
        // contact occlusion under props so nothing looks pasted on
        int np = int(u.counts.x);
        for (int i = 0; i < np; i++) {
            vec4 P = u.prop[i], Q = u.prop2[i]; int ty = int(P.w);
            vec2 dv = p.xz - P.xz; float dh = length(dv);
            if (ty == 0) ao *= mix(0.35, 1.0, smooth01(0.55, 1.5, dh));
            else if (ty == 2) ao *= mix(0.6, 1.0, smooth01(0.02, 0.22, dh));
            else if (ty == 7 && Q.w < 1.99) {
                vec2 lf = vec2(cos(Q.x), sin(Q.x));    // his local x axis in world xz
                float f1 = length(dv - lf * 0.11), f2 = length(dv + lf * 0.11);
                ao *= mix(0.4, 1.0, smooth01(0.06, 0.45, min(f1, f2))) * mix(0.75, 1.0, smooth01(0.2, 0.8, dh));
            }
            else if (ty == 8) ao *= mix(0.6, 1.0, smooth01(0.1, 0.6, dh));
            else if (ty == 3 && Q.y > 1.0) { vec2 bd = abs(dv) - Q.xz; float db = length(max(bd, 0.0)); ao *= mix(0.5, 1.0, smooth01(0.0, 1.3, db)); }
        }
    } else if (mat == 2) alb = bark(q);
    else if (mat == 10) { float s = vnoise(lp.xz * 6.0 + lp.y * 5.0); alb = mix(vec3(0.36, 0.35, 0.33), vec3(0.56, 0.55, 0.52), s) * (0.75 + 0.3 * vnoise(lp.xy * 13.0 + lp.z * 7.0)); }
    else if (mat == 11) { alb = fract(lp.y * 2.0) < 0.5 ? vec3(0.75, 0.12, 0.08) : vec3(0.86, 0.85, 0.82); }
    else if (mat == 19) { alb = vec3(0.78, 0.15, 0.10); }
    else if (mat == 12) { alb = lp.y > 0.72 ? vec3(0.9, 0.9, 0.88) : vec3(0.52, 0.42, 0.30); }
    else if (mat == 13) { // rubble-stone wall: uneven courses, irregular joints, lichen
        float row = floor(lp.y * 3.6 + vnoise(lp.xz * 1.3) * 0.6);
        vec2 b = vec2(dot(lp.xz, vec2(1.0)) * (1.6 + hashf(vec2(row, 3.0)) * 1.2) + row * 0.37, lp.y * 3.6 + vnoise(lp.xz * 1.3) * 0.6);
        vec2 f = fract(b) + (vec2(vnoise(lp.xz * 9.0 + lp.y * 7.0), vnoise(lp.zy * 9.0)) - 0.5) * 0.07;
        float m = smoothstep(0.01, 0.06, min(min(f.x, f.y), min(1.0 - f.x, 1.0 - f.y))) * 0.75 + 0.25;
        vec3 stone = mix(vec3(0.30, 0.29, 0.27), vec3(0.47, 0.45, 0.41), hashf(floor(b))) * (0.8 + 0.3 * vnoise(lp.xz * 6.0 + lp.y * 4.0));
        stone = mix(stone, vec3(0.42, 0.44, 0.30), smoothstep(0.7, 0.9, vnoise(lp.xz * 2.0 + lp.y)) * 0.5);
        alb = mix(vec3(0.14, 0.13, 0.12), stone, m); }
    else if (mat == 24) { alb = vec3(0.30, 0.19, 0.11) * (0.85 + 0.15 * vnoise(lp.xz * 40.0)); }
    else if (mat == 14) { alb = vec3(0.22, 0.24, 0.20) * (0.8 + 0.3 * vnoise(lp.xz * 4.0)); }
    else if (mat == 15) { alb = vec3(0.34, 0.24, 0.16) * (0.85 + 0.15 * vnoise(vec2(lp.x * 2.0, lp.y * 30.0))); }
    else if (mat == 16) { alb = vec3(0.32, 0.30, 0.34) * (0.9 + 0.1 * sin(lp.x * 40.0)); }
    else if (mat == 17) { alb = vec3(0.80, 0.77, 0.66); }
    else if (mat == 18) { alb = vec3(0.12, 0.11, 0.10); spec = 0.6; }
    else if (mat == 20) { alb = vec3(0.17, 0.16, 0.15) * (0.9 + 0.1 * vnoise(lp.xy * 30.0)); }
    else if (mat == 21) { alb = vec3(0.55, 0.47, 0.41); }
    else if (mat == 22) { alb = vec3(0.10, 0.10, 0.09); }
    else if (mat == 23) { // levelling staff: white face, black E-graduations every 10 cm, red metre marks
        float y = lp.y; float cm = fract(y * 10.0); float side = lp.x - 0.34;
        alb = vec3(0.88, 0.87, 0.84);
        bool e = cm < 0.5 && (side < 0.0 || fract(y * 50.0) < 0.5);
        if (e) alb = (fract(y * 0.5) < 0.5) ? vec3(0.08) : vec3(0.6, 0.06, 0.04);
        // a fresh chalk line across the face at the observer's eye height
        if (lp.z > 0.05 && abs(y - lp.z) < 0.014) alb = vec3(0.93, 0.93, 0.90);
        if (lp.z > 0.05 && abs(y - lp.z) < 0.006) alb = vec3(0.75, 0.2, 0.05);
    }
    else if (mat == 25) { alb = vec3(0.30, 0.25, 0.19) * (0.85 + 0.15 * vnoise(lp.xy * 40.0 + lp.z * 20.0)); }
    else if (mat == 26 || mat == 27) {
        // the face is always in shadow, whatever the light does
        vec3 skin = vec3(0.50, 0.43, 0.38);
        if (mat == 26) alb = mix(skin, vec3(0.018, 0.016, 0.015), smooth01(-0.04, 0.05, lp.z) * smooth01(0.22, 0.17, lp.y));
        else {
            // the observer: dark hair behind; in front, a pale face with nothing on it
            float front = smooth01(-0.01, 0.05, lp.z) * smooth01(0.24, 0.19, lp.y);
            alb = mix(vec3(0.10, 0.075, 0.055), vec3(0.86, 0.83, 0.78), front);
        }
    }
    if (water) {
        vec3 wn = normalize(vec3((vnoise(vec2(q.x * 2.0 - u.cam.w * 1.7, q.z * 3.0)) - 0.5) * 0.3, 1.0, (vnoise(vec2(q.z * 2.5, q.x * 2.0 - u.cam.w * 1.3)) - 0.5) * 0.3));
        vec3 rf = reflect(rd, wn);
        float fres = 0.04 + 0.96 * pow(1.0 - max(dot(-rd, wn), 0.0), 5.0);
        // peaty upland water: dark, with a thin sky sheen
        vec3 col = mix(vec3(0.045, 0.035, 0.025), skyCol(rf) * 0.6, fres * 0.45 + 0.05);
        return col;
    }
    vec3 L = sunDir();
    float dif = max(dot(n, L), 0.0);
    float sh = 1.0;
    if (dif > 0.0 && u.fx2.z > 0.0) {
        vec3 sp = p + n * 0.05;
        if (boxShadow(sp, L)) sh = 0.0;
        else if (t < 160.0) sh = mix(1.0, softShadow(sp, L), u.fx2.z);
    }
    float inside = (abs(p.x - HUT_X) < HUT_HX - 0.3 && abs(p.z - HUT_Z) < HUT_HZ - 0.3 && q.y < gHutY + 2.5) ? 1.0 : 0.0;
    // the doorway (north) and a small east window let light in
    vec3 doorP = vec3(HUT_X, gHutY + 1.0, HUT_Z + HUT_HZ);
    vec3 toDoor = doorP - vec3(p.x, q.y, p.z);
    float doorLight = inside * (0.25 + 0.75 * max(dot(n, normalize(toDoor)), 0.0)) * clamp(1.4 - length(toDoor) / 5.0, 0.0, 1.0);
    if (inside > 0.0) sh = 0.0;
    float sunI = mix(1.5, 0.55, u.tint.w);
    vec3 sunC = vec3(1.0, 0.91, 0.78) * sunI;
    vec3 amb = mix(vec3(0.34, 0.42, 0.56), vec3(0.56, 0.57, 0.58), u.tint.w) * (0.5 + 0.5 * n.y) * ao;
    amb = mix(amb, vec3(0.32, 0.33, 0.34) * (0.5 + doorLight * 1.6), inside);
    vec3 col = alb * (sunC * dif * sh * mix(1.0, ao, 0.5) + amb) * u.world.w;
    if (spec > 0.0) col += sunC * pow(max(dot(reflect(rd, n), L), 0.0), 40.0) * spec * sh;
    return col;
}

void main() {
    vec2 ndc = uv * 2.0 - 1.0;
    vec3 ro = u.cam.xyz;
    vec3 rd = normalize(u.fwd.xyz + ndc.x * u.right.xyz * u.right.w - ndc.y * u.up.xyz * u.up.w);
    gHutY =terrainRaw(vec2(HUT_X, HUT_Z)) - 0.05;
    float tmax = 900.0;
    Hit H = props(ro, rd, tmax);
    // march the terrain/trees
    float t = 0.05; int mat = 0; bool hit = false; int i; float lastD = 1e9;
    for (i = 0; i < 240; i++) {
        vec3 p = ro + rd * t;
        int m; float d = map(p, m); lastD = d;
        if (d < 0.0015 * t + 0.002) { hit = true; mat = m; break; }   // also catches rays that slipped under a thin crest
        t += max(d, 0.0008 * t);
        if (t > H.t) break;
        if (K < 1e-6 && rd.y > 0.0 && p.y > 16.0) break;
    }
    // ran out of steps while creeping along the curved land overhead: it is land, not sky
    if (!hit && i >= 240 && t < H.t && lastD < 0.02 * t) { hit = true; mat = 1; }
    vec3 col; float tt;
    if (hit && t < H.t) { tt = t; vec3 n = calcNormal(ro + rd * t, t); col = shade(ro, rd, t, n, mat, vec3(0)); }
    else if (H.mat != 0) { tt = H.t; col = shade(ro, rd, H.t, H.n, H.mat, H.lp); }
    else { tt = 1e4; col = skyCol(rd); }
    // fog: aerial haze, thicker low in the hollow; rim white-out (fx2.w)
    vec3 fogC = skyCol(normalize(vec3(rd.x, max(rd.y, 0.02) * 0.3, rd.z))) * 1.0;
    float dens = u.world.z * (1.0 + u.fx2.w * 40.0);
    float fog = 1.0 - exp(-tt * dens);
    fog = max(fog, smooth01(380.0, 880.0, tt));   // the far land overhead dissolves into haze instead of aliasing
    if (tt > 9000.0) fog = u.fx2.w;
    col = mix(col, fogC, fog);
    outc = vec4(col, 1.0);
}
