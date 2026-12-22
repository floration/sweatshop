// Tileset painter. Every tile is first drawn as (colour ramp, tone, height), then each console turns that into
// real colours under its own limits: palettes, dithering, texture size, light maps.
#pragma once
#include "common.h"
#include "themes.h"

enum Ramp { R_NONE, R_LINE, R_GROUND, R_CAP, R_WALL, R_ACCENT, R_LIQUID, R_SKY, R_WOOD, R_METAL, R_GOLD, R_LEAF, NRAMP };

struct Theme {
    string name, matA, matB, cap; vector<string> decor; C3 col[6]; int con, idx, seed; bool night;
};
static Theme parseTheme(const string& rec, int c, int i) {
    Theme t; auto f = split(rec, '|');
    t.name = f[0]; t.matA = f[1]; t.matB = f[2]; t.cap = f[3]; t.decor = split(f[4], ',');
    auto h = words(f[5]); for (int k = 0; k < 6; k++) t.col[k] = hexc((u32)strtoul(h[k].c_str(), 0, 16));
    t.con = c; t.idx = i; t.seed = c * 100 + i * 7 + 1; t.night = luma(t.col[5]) < .3f;
    return t;
}
static Theme getTheme(int c, int i) { return parseTheme(THEMES[c][i], c, i); }
static C3 rampBase(const Theme& t, int r) {
    switch (r) {
    case R_GROUND: return t.col[0]; case R_CAP: return t.col[1]; case R_WALL: return t.col[2];
    case R_ACCENT: return t.col[3]; case R_LIQUID: return t.col[4]; case R_SKY: return t.col[5];
    case R_WOOD: return mix3(hexc(0x9c6838), t.col[0], .2f);
    case R_METAL: return mix3(hexc(0x8890a0), t.col[2], .3f);
    case R_GOLD: return hexc(0xf0b828);
    case R_LEAF: { C3 c = t.col[1]; return c.g > c.r && c.g > c.b ? c : mix3(hexc(0x48a040), c, .35f); }
    }
    return { 0, 0, 0 };
}

// ---------------------------------------------------------------- materials (repeat over u,v 0..1)
static float cellBevel(float fx, float fy, float cw, float ch, float lw, float& h) {
    if (fx < lw || fy < lw) { h = 0; return -1; }                 // the joint
    float t = 0; h = 1;
    float e = std::min(std::min(fx - lw, cw - fx), std::min(fy - lw, ch - fy));
    h = sat(.35f + e / (lw * 1.5f + 1e-6f));
    if (fy < 2 * lw) t += .2f; else if (fy > ch - lw) t -= .17f;
    if (fx < 2 * lw) t += .09f; else if (fx > cw - lw) t -= .1f;
    return t;
}
// returns tone 0..1. hi: enough pixels for fine detail
static float material(const string& m, float u, float v, float px, int sd, float& h, bool hi) {
    u = fract(u); v = fract(v); h = .5f;
    float lw = std::max(px, .024f);
    auto rect = [&](int nx, int ny, bool stagger, float joint, float vary) {
        int row = (int)(v * ny); float uu = fract(u + (stagger && (row & 1) ? .5f / nx : 0)); int c = (int)(uu * nx);
        float b = cellBevel(uu - (float)c / nx, v - (float)row / ny, 1.f / nx, 1.f / ny, lw, h);
        if (b < -.5f) return joint;
        return .5f + b + vary * (rnd(c, row, sd) - .5f);
    };
    if (m == "brick") return rect(2, 4, true, .1f, .2f);
    if (m == "block") {
        int row = (int)(v * 2); float split1 = row ? .375f : .625f, x0 = u < split1 ? 0 : split1, w = u < split1 ? split1 : 1 - split1;
        float b = cellBevel(u - x0, v - row * .5f, w, .5f, lw, h);
        if (b < -.5f) return .1f;
        float chip = pfbm(u, v, 4, 3, sd); if (chip > .66f) { h -= .2f; b -= .15f; }
        return .52f + b + .12f * (rnd((int)(x0 * 9), row, sd) - .5f);
    }
    if (m == "tile") {
        int c = (int)(u * 2) + (int)(v * 2) * 2; float b = cellBevel(fract(u * 2) / 2, fract(v * 2) / 2, .5f, .5f, lw, h);
        if (b < -.5f) return .22f;
        return (c == 0 || c == 3 ? .64f : .44f) + b * .7f;
    }
    if (m == "panel") {
        float b = cellBevel(u, v, 1, 1, lw, h); if (b < -.5f) return .08f;
        float t = .55f + b * 1.1f, mx = std::min(u - lw, 1 - u), my = std::min(v - lw, 1 - v);
        float rx = fabsf(mx - 2.4f * lw), ry = fabsf(my - 2.4f * lw);
        if (rx < lw * .9f && ry < lw * .9f) { t += rx < .5f * lw || ry < .5f * lw ? .25f : -.2f; h = 1.3f; }
        else if (fabsf(v - .5f) < lw * .5f) { t -= .22f; h = .6f; }
        else if (v > .5f && v < .5f + lw * 1.5f) t += .1f;
        return t;
    }
    if (m == "plank") {
        int row = (int)(v * 4); float fy = v - row / 4.f, off = rnd(row, 3, sd), uu = fract(u + floorf(off * 8) / 8);
        float b = cellBevel(uu, fy, 1, .25f, lw, h); if (b < -.5f) return .1f;
        float g = pnoise(u, v, 32, sd) * .3f + pnoise(u, v * 6, 6, sd + row) * .7f;
        if (!hi) g = rnd((int)(u * 8), row, sd) < .22f && fy > .1f && fy < .19f ? 0.f : .6f;
        h -= g * .15f;
        return .42f + b * .9f + .18f * g + .12f * (rnd(row, 1, sd) - .5f);
    }
    if (m == "girder") {
        float b = cellBevel(u, v, 1, 1, lw, h);
        if (v < 3 * lw || v > 1 - 3 * lw) return b < -.5f ? .12f : .68f + b * .5f;
        float d = std::min(fabsf(u - v), fabsf(u - (1 - v)));
        if (d < 1.6f * lw) { h = .9f; return u - v > 0 ? .62f : .5f; }
        h = .1f; return .16f;
    }
    if (m == "corrugated") {
        float s = sinf(fract(u * 4) * 6.2832f), t = .5f + .26f * s; h = .5f + .5f * cosf(fract(u * 4) * 6.2832f);
        if (v < lw) t = .15f; else if (v < 2 * lw) t += .15f;
        return t;
    }
    if (m == "pipe") {
        int i = (int)(u * 2); float x = fract(u * 2); float s = sinf(x * 3.1416f); h = s;
        float t = .16f + .6f * powf(sat(1 - fabsf(x - .36f) * 1.7f), 1.2f);
        float jy = fract(v + i * .5f);
        if (jy < 4 * lw) { t += .14f; h += .25f; if (jy < lw || jy > 3 * lw) t -= .3f; }
        return x < px * 2 || x > 1 - px * 2 ? .08f : t;
    }
    if (m == "tech" || m == "grid") {
        if (m == "grid") {
            float d = std::min(fract(u * 2) / 2, fract(v * 2) / 2);
            h = d < lw ? 1.f : .3f; return d < lw ? .95f : d < 2 * lw ? .42f : .14f + .1f * v;
        }
        int gx = (int)(u * 8), gy = (int)(v * 8); float fx = fract(u * 8), fy = fract(v * 8), w = std::max(px * 4, .16f);
        bool hz = rnd(gx, gy, sd) < .45f, vt = rnd(gx, gy, sd + 5) < .4f; float b = cellBevel(fract(u * 2) / 2, fract(v * 2) / 2, .5f, .5f, lw, h);
        if (b < -.5f) return .08f;
        if (hz && vt && fabsf(fx - .5f) < w * 1.4f && fabsf(fy - .5f) < w * 1.4f) { h = 1.2f; return .95f; }
        if ((hz && fabsf(fy - .5f) < w * .8f) || (vt && fabsf(fx - .5f) < w * .8f)) { h = 1.f; return .72f; }
        h = .7f; return .34f + b * .5f;
    }
    if (m == "hex") {
        float x = u * 2, y = v * 2, best = 9, sec = 9; int id = 0;
        for (int j = -1; j <= 3; j++) for (int i = -1; i <= 3; i++) {
            float cx = i + ((j & 1) ? .5f : 0.f), cy = (float)j; float dx = fabsf(x - cx), dy = fabsf(y - cy);
            float d = std::max(dx, dx * .5f + dy * .75f); if (d < best) { sec = best; best = d; id = imod(i, 2) + imod(j, 2) * 2; } else sec = std::min(sec, d);
        }
        float e = sec - best; if (e < lw * 2.2f) { h = 0; return .12f; }
        h = sat(.4f + e * 2); return .44f + .14f * rnd(id, 2, sd) + (e < lw * 6 ? .16f * (fract(y + .5f) < .5f ? 1 : -1) * (hi ? 1.f : .8f) : 0);
    }
    if (m == "dirt") {
        float n = pfbm(u, v, 4, 3, sd); Vor p = pvor(u, v, 4, sd + 9, 1.f);
        float t = .42f + .3f * (n - .5f); h = n;
        if (p.id > .55f && p.d1 < .27f) { h = 1.1f - p.d1; t = .66f + (p.dy + p.dx) * .8f; }
        else if (rnd((int)(u * 16), (int)(v * 16), sd) > .93f) t -= .2f;
        return t;
    }
    if (m == "rock") {
        Vor p = pvor(u, v, 3, sd, .9f); float e = p.d2 - p.d1; h = sat(e * 1.6f) * .8f + .2f * p.id;
        if (e < std::max(px * 3.2f, .06f)) return .1f;
        return sat(.42f + (p.dx * .35f + p.dy * .55f) + .25f * (p.id - .5f));
    }
    if (m == "cobble") {
        Vor p = pvor(u, v, 4, sd, .55f); float e = p.d2 - p.d1; h = sat(e * 1.9f);
        if (e < std::max(px * 4.2f, .11f)) return .1f;
        return sat(.48f + p.dx * .45f + p.dy * .75f + .2f * (p.id - .5f));
    }
    if (m == "crystal") {
        Vor p = pvor(u, v, 3, sd, 1.f); float e = p.d2 - p.d1; float s = fract(p.id * 7) - .5f;
        h = p.id; if (e < px * 1.6f) return .98f;
        return sat(.2f + .55f * p.id + (p.dx * s + p.dy * .5f) * .7f);
    }
    if (m == "ice") {
        float s = fract(u + v); int k = (int)(s * 4); float t = .56f + .1f * rnd(k, 1, sd); h = .7f;
        float d = fabsf(fract(u - v * 1.f + .2f) - .5f);
        if (d < px * 1.1f && fract(u * 2 + v) < .4f) { t = 1.f; h = .5f; }
        if (v < lw || u < lw) { t -= .26f; h = .4f; }
        if (fabsf(s - .35f) < .07f) t += .2f;
        return t;
    }
    if (m == "sand") {
        float w = v * 3 + .22f * sinf(u * 6.2832f) + .1f * sinf(u * 12.566f + 1); float f = fract(w); h = .5f + .3f * sinf(f * 6.2832f);
        float t = .55f + (f < .3f ? .14f : f > .82f ? -.17f : 0);
        if (rnd((int)(u / px), (int)(v / px), sd) > .95f) t -= .14f;
        return t;
    }
    if (m == "scale" || m == "leaf") {
        int n = 4; float y = v * n; int best = -1; float t = .1f; h = 0;
        for (int k = 1; k >= 0 && best < 0; k--) {           // lower rows sit under upper ones
            int r = (int)floorf(y) - k; float x = u * n + ((imod(r, 2)) ? .5f : 0); int c = (int)floorf(x);
            float dx = x - c - .5f, dy = y - r;
            float rad = m == "scale" ? sqrtf(dx * dx + (dy - .5f) * (dy - .5f) * .55f) : fabsf(dx) * 1.05f + std::max(0.f, dy - .5f) * .55f;
            if (dy >= 0 && dy < 1.45f && rad < .5f) {
                best = 1; float j = rnd(imod(c, n), imod(r, n), sd) - .5f; h = 1 - rad;
                t = .52f + .22f * j + (dy < .55f && k ? 0.f : 0.f) + (.5f - dy * .4f) * .35f;
                if (rad > .5f - std::max(px * n * .8f, .06f)) t = .16f;
                else if (m == "leaf" && fabsf(dx) < px * n * .5f) t += .18f;
            }
        }
        return t;
    }
    if (m == "cloud") {
        Vor p = pvor(u, v, 2, sd, .7f); h = 1 - p.d1; return sat(.92f - p.d1 * .5f + p.dy * .32f + p.dx * .15f);
    }
    if (m == "candy") {
        float s = fract(u * 2 + v * 2); h = .5f + .4f * sinf(s * 6.2832f);
        float e = fabsf(s - .5f); return s < .5f ? (e > .44f ? 1.f : .85f) : (e > .44f ? .3f : .45f);
    }
    if (m == "bone") {
        // skulls packed in a wall
        int row = (int)(v * 2); float uu = fract(u + row * .25f); int c = (int)(uu * 2); float x = fract(uu * 2) - .5f, y = fract(v * 2) - .5f;
        float d = sqrtf(x * x + (y + .08f) * (y + .08f) * 1.25f); h = 0; float w = px * 2; (void)c;
        if (d > .43f && !(fabsf(x) < .22f && y > 0 && y < .44f)) return .1f;
        h = 1 - d; float ex = fabsf(x) - .17f, ey = y - .02f;
        if (ex * ex + ey * ey < .0121f + w * w * .15f) { h = .1f; return .06f; }
        if (y > .3f && fract(x * 8 + .5f) < .35f) { h = .3f; return .2f; }
        if (fabsf(x) < w * .6f && y > .1f && y < .2f) return .12f;
        return .72f - x * .3f - y * .45f;
    }
    if (m == "concrete") {
        float n = pfbm(u, v, 3, 4, sd); h = .6f + .15f * n; float t = .54f + .22f * (n - .5f);
        if (v < lw * .8f) { t = .24f; h = .2f; } else if (v < lw * 1.7f) t += .1f;
        float fx = fabsf(fract(u * 2) - .5f), fy = fabsf(v - .25f); if (fy > .25f) fy = fabsf(v - .75f);
        if (fx < lw * 1.6f && fy < lw * .8f) { t = .26f; h = .1f; }
        return t;
    }
    if (m == "damask") {
        float x = fabsf(fract(u * 2 + (v >= .5f ? .5f : 0)) - .5f) * 2, y = fabsf(fract(v * 2) - .5f) * 2;
        float a = x + y, petal = fabsf(sinf(atan2f(y, x + 1e-4f) * 2)) * .55f, r = sqrtf(x * x + y * y); h = .5f;
        if (r < petal + .14f) { h = .6f; return .72f; }
        if (fabsf(a - .93f) < std::max(px * 3.f, .07f)) return .6f;
        return .38f;
    }
    if (m == "flesh") {
        float w = pfbm(u, v, 3, 3, sd) - .5f; Vor p = pvor(u + w * .2f, v + w * .2f, 3, sd, .9f); float e = p.d2 - p.d1;
        h = sat(e * 1.4f + .2f); float t = .3f + .45f * sat(e) + w * .4f; if (e < .09f) t = .13f;
        if (p.d1 < .1f) t += .3f;
        return t;
    }
    return .5f;
}

// ---------------------------------------------------------------- a drawing surface of ramp/tone/height
struct Tile {
    int R; vector<u8> r; vector<float> t, h, em;
    Tile(int n) : R(n), r(n * n, 0), t(n * n, .5f), h(n * n, .5f), em(n * n, 0.f) {}
    void set(int x, int y, int ramp, float tone) { if (x >= 0 && y >= 0 && x < R && y < R) { r[y * R + x] = (u8)ramp; t[y * R + x] = tone; } }
    int ramp(int x, int y) const { return x >= 0 && y >= 0 && x < R && y < R ? r[y * R + x] : 0; }
    float& tone(int x, int y) { return t[y * R + x]; }
};

// ================================================================ 2D sets: 16 x 12 tiles of 16 px
static vector<int>& blobMasks() {
    // bits: N1 NE2 E4 SE8 S16 SW32 W64 NW128, corners only count when both sides next to them are solid
    static vector<int> v = [] { std::set<int> s; for (int m = 0; m < 256; m++) {
        int k = m; if (!((k & 1) && (k & 4))) k &= ~2; if (!((k & 4) && (k & 16))) k &= ~8;
        if (!((k & 16) && (k & 64))) k &= ~32; if (!((k & 64) && (k & 1))) k &= ~128; s.insert(k); }
        return vector<int>(s.begin(), s.end()); }();
    return v;
}
static int blobIndex(int m) {
    if (!((m & 1) && (m & 4))) m &= ~2; if (!((m & 4) && (m & 16))) m &= ~8;
    if (!((m & 16) && (m & 64))) m &= ~32; if (!((m & 64) && (m & 1))) m &= ~128;
    auto& v = blobMasks(); return (int)(std::lower_bound(v.begin(), v.end(), m) - v.begin());
}
static int capDepth(const string& cap, int x, int sd) {
    static const int grass[16] = { 5,4,6,4,5,7,5,4,4,6,5,4,7,5,4,6 }, snow[16] = { 5,6,6,5,4,4,5,7,7,6,5,4,4,4,5,5 },
        moss[16] = { 3,4,4,6,6,4,3,3,5,7,5,4,3,4,4,3 }, slime[16] = { 4,4,5,8,9,8,5,4,4,4,6,7,6,4,4,4 }, ember[16] = { 2,3,5,3,2,2,4,6,4,2,3,2,2,4,3,2 },
        frost[16] = { 4,5,6,7,7,6,5,4,4,5,6,7,7,6,5,4 };
    x = (x + (sd & 7) * 0) & 15;
    if (cap == "grass") return grass[x]; if (cap == "snow") return snow[x]; if (cap == "moss") return moss[x];
    if (cap == "slime") return slime[x]; if (cap == "ember") return ember[x]; if (cap == "frosting") return frost[x];
    if (cap == "sand") return 3 + (x > 4 && x < 11); return 4;
}
static void terrain(Tile& T, const Theme& th, int mask, bool B, int variant) {
    bool N = mask & 1, E = mask & 4, S = mask & 16, W = mask & 64;
    const string& mat = B ? th.matB : th.matA; string cap = B ? "none" : th.cap; int base = B ? R_WALL : R_GROUND;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
        float h; float t = material(mat, (x + .5f) / 16, (y + .5f) / 16, 1 / 16.f, th.seed + (B ? 31 : 0) + variant * 57, h, false);
        int dN = N ? 99 : y, dS = S ? 99 : 15 - y, dW = W ? 99 : x, dE = E ? 99 : 15 - x;
        auto corner = [](int a, int b) { return a + b < 3; };
        if ((!N && !W && corner(x, y)) || (!N && !E && corner(15 - x, y)) || (!S && !W && corner(x, 15 - y)) || (!S && !E && corner(15 - x, 15 - y))) {
            int s = 99; if (!N && !W) s = std::min(s, x + y); if (!N && !E) s = std::min(s, 15 - x + y);
            if (!S && !W) s = std::min(s, x + 15 - y); if (!S && !E) s = std::min(s, 30 - x - y);
            if (s < 2) continue;
            T.set(x, y, R_LINE, 1); continue;
        }
        int d = std::min(std::min(dN, dS), std::min(dW, dE)); bool lit = std::min(dN, dW) <= std::min(dS, dE);
        auto cc = [&](bool a, bool b, int bit, int cx, int cy, bool l) { if (a && b && !(mask & bit)) { int q = std::max(cx, cy); if (q < d) { d = q; lit = l; } } };
        cc(N, E, 2, 15 - x, y, true); cc(E, S, 8, 15 - x, 15 - y, false); cc(S, W, 32, x, 15 - y, false); cc(N, W, 128, x, y, true);
        int rmp = base;
        if (B) t = mixf(t, .5f, .1f);
        if (d == 0) { T.set(x, y, R_LINE, 1); continue; }
        if (d == 1) t = lit ? std::max(t, .5f) + .22f : t - .22f; else if (d == 2 && !lit) t -= .1f;
        if (!N && cap != "none") {
            int cd = capDepth(cap, x, th.seed);
            if (y <= cd) {
                rmp = R_CAP; float k = (float)y / cd; t = .82f - .45f * k;
                if (cap == "grass") { if (y >= cd - 1) t = .28f; else if (((x * 7 + y * 3) & 7) == 0) t += .2f; }
                else if (cap == "rim") { t = y == 1 ? .95f : y == 4 ? .15f : .6f; if (y == 2 && (x & 7) == 3) t = .2f; }
                else if (cap == "tile") { t = y == 1 ? .9f : y == 4 ? .15f : .55f; if ((x & 7) == 0) t = .2f; }
                else if (cap == "ember") { t = .95f - .5f * k; }
                else if (cap == "slime" || cap == "frosting") { t = y == cd ? .25f : y == 1 ? .8f : .58f; if ((x & 7) == 2 && y == 2) t = 1; }
                else if (cap == "snow") t = y == cd ? .35f : .9f - .15f * k;
            } else if (y == cd + 1) { t = std::min(t, .2f); }
            else if (y == cd + 2) t -= .1f;
        }
        T.set(x, y, rmp, sat(t));
    }
}

// Small props as pixel drawings. m = left half only, mirrored. '#' outline, 1-5 first ramp dark to light, a-e second ramp.
struct Art { const char* name; int r1, r2; bool mirror; const char* rows[16]; };
static const Art ARTS[] = {
{ "crate", R_WOOD, R_METAL, true, { "########","#d554444","#5b33333","#5322222","#434#####","#43#2444","#43#4244","#43#4424","#43#4442","#43#4444","#43#4444","#434#####","#4322222","#3b22222","#d222111","########" } },
{ "barrel", R_WOOD, R_METAL, true, { "...#####","..#33444","..#22222",".#eedddd",".#cccbbb",".#444333","#4443332","#4433332","#4433332","#4433332",".#443322",".#eedddd",".#cccbbb","..#33222","..#22211","...#####" } },
{ "chest", R_WOOD, R_GOLD, true, { "........","........","..######",".#444444","#4d33333","#4d33333","#3d22222","#ccccccc","#bbbbb##","#######e","#3d333#d","#3d333##","#2d22222","#2d22222","#1c11111","########" } },
{ "chest open", R_WOOD, R_GOLD, true, { "..######",".#333333","#2c22222","#2c11111","########","#.......","#b.d.e.d","#bdedede","#edededd","########","#3d333#d","#3d333##","#2d22222","#2d22222","#1c11111","########" } },
{ "sign", R_WOOD, R_WOOD, true, { "........","........","########","#5444444","#4333333","#43#####","#4333333","#43#####","#4333333","#3222222","########","......#3","......#3","......#2","......#2","......##" } },
{ "torch 1", R_ACCENT, R_WOOD, false, { ".......#........","......#4#.......","......#4#.#.....",".....#44##4#....","....#4454#4#....","....#4555#4#....","....#355554#....","....#345554#....",".....#3444#.....","....########....","....#edccb#.....",".....#dcb#......","......#cb#......","......#cb#......","......#b#.......",".......#........" } },
{ "torch 2", R_ACCENT, R_WOOD, false, { "........#.......",".......#4#......","....#.#44#......","...#4##44#......","...#4#4544#.....","...#4#5554#.....","....#455554#....","....#345554#....",".....#3444#.....","....########....","....#edccb#.....",".....#dcb#......","......#cb#......","......#cb#......","......#b#.......",".......#........" } },
{ "ladder", R_WOOD, R_WOOD, true, { ".#4#....",".#4#....",".#4#####",".#443333",".#4#####",".#3#....",".#4#....",".#4#....",".#4#....",".#4#....",".#4#####",".#443333",".#4#####",".#3#....",".#4#....",".#4#...." } },
{ "coin 1", R_GOLD, R_GOLD, true, { "........","........",".....###","...##444","...#4553","..#45433","..#453#5","..#443#4","..#443#4","..#443#3","..#34333","...#3332","...##222",".....###","........","........" } },
{ "coin 2", R_GOLD, R_GOLD, true, { "........","........","......##",".....#45",".....#45",".....#4#",".....#4#",".....#4#",".....#4#",".....#3#",".....#3#",".....#33",".....#22","......##","........","........" } },
{ "gem", R_ACCENT, R_ACCENT, false, { "................","................","....########....","...#55444433#...","..#5545443332#..",".#555444433322#.",".##############.",".#554#4443#322#.","..#54#4443#32#..","...#54#44#32#...","....#5#43#2#....",".....#5432#.....","......#42#......",".......##.......","................","................" } },
{ "heart", R_ACCENT, R_ACCENT, false, { "................","................","...###....###...","..#444#..#444#..",".#45544##44443#.",".#455544444433#.",".#455444444433#.",".#444444444332#.","..#4444443332#..","...#44443332#...","....#443332#....",".....#4332#.....","......#32#......",".......##.......","................","................" } },
{ "key", R_GOLD, R_GOLD, false, { "................","................","................","...####.........","..#4554#........",".#45##44#.......",".#4#..#4########",".#4#..#544444443#",".#4#..#333333332","..#4##43####3#3#",".. #3332#..#3#3#","...####....#####","................","................","................","................" } },
{ "potion", R_ACCENT, R_WOOD, true, { "........",".....###",".....#ec",".....#cb",".....###","......#5","......#5",".....#5.","....#5..","...#5...","..#54444","..#54433","..#44333","..#33322","...#2222","....####" } },
{ "pot", R_GROUND, R_GROUND, true, { "........","........","....####","...#4433","...#2222","....####","...#4433","..#45433",".#454333",".#444333",".#443332",".#443322","..#33222","..#32222","...#2221","....####" } },
{ "skull", R_SKY + 100, R_SKY, true, { "........","....####","..##5555",".#555555",".#555555","#5555555","#55###55","#5####55","#5####55","#45###5#",".#444444","..##4444","...#4#4#","...#4#4#","...#3#3#","....####" } },
{ "door top", R_WOOD, R_METAL, true, { "...#####",".##dcccc",".#dc####","#dc#4444","#dc#4333","#c#43333","#c#4333#","#c#433#5","#c#433#5","#c#433#5","#c#433##","#c#43333","#c#33333","#c#eeddd","#c#ccbbb","#c#43333" } },
{ "door bottom", R_WOOD, R_METAL, false, { "#c#43333333332#b","#c#43333333332#b","#c#4333333##32#b","#c#433333#ed#2#b","#c#433333#cb#2#b","#c#4333333##32#b","#c#43333333332#b","#c#43333333332#b","#c#eedddddccbb#b","#c#ccbbbbbbbba#b","#c#43333333332#b","#c#33333333322#b","#c#33333333322#b","#c#22222222221#b","################","#cccccbbbbbbbaa#" } },
{ "bush", R_LEAF, R_ACCENT, false, { "................","................","................","................","......####......","....##4544##....","..##445443343#..",".#4544334332#...",".#454433323433#.","#44433e3334432#.","#4543332233e322#","#e44332223332221","#33333e2222e3221","#232222222222211",".#1221112211121#","..#############." } },
{ "tuft", R_LEAF, R_LEAF, false, { "................","................","................","................","................","................","................","......#.........","..#..#5#...#....",".#5#.#5#..#4#...",".#54##4#.#54#...","..#54#4##54#.#..","..#443444#3#4#..","...#43343#34#...","...#33233232#...","....########...." } },
{ "flower", R_ACCENT, R_LEAF, true, { "........","........",".....###","...##44#","..#554#4","..#54#55","..#44#55","...#33#4","....###3","......##","......#d","..###.#d",".#edd##d","..#ccd#c","...##ccb","......##" } },
{ "mushroom", R_ACCENT, R_SKY + 100, true, { "........","........",".....###","...##444","..#4e444",".#4eee44",".#4eee33","#444e333","#43333ee","#33333ee","#22222#e",".####ddd","...#eedd","...#eddc","...#ddcc","....####" } },
{ "rock", R_GROUND, R_CAP, false, { "................","................","................","................","................","......####......","....##5444##....","...#554443433#..","..#5544333#332#.",".#554433#332222#",".#5443333#32222#","#544333332#2221#","#4433332322#221#","#33322222211111#",".#2221111111111#","..#############." } },
{ "fence", R_WOOD, R_WOOD, true, { "........","........","...#....","..#5#...",".#543#..",".#43#...",".#43####",".#434444",".#432222",".#43####",".#43####",".#434444",".#432222",".#43####",".#42#...",".####..." } },
{ "lantern", R_METAL, R_ACCENT, true, { ".......#","......#4",".....#4#","....####","...#4433","..######","..#4#dee","..#4#dee","..#3#dee","..#3#dee","..#3#cdd","..#3#ccd","..######","...#3222","....####","........" } },
{ "flag", R_ACCENT, R_METAL, false, { "..##............",".#ed#...........",".#dc######......","..#d#54444##....","..#d#4443444##..","..#d#444334444#.","..#d#33333333#..","..#d#333322##...","..#d#2222#......","..#d#####.......","..#d#...........","..#d#...........","..#c#...........","..#c#...........",".#dcb#..........",".#####.........." } },
{ "switch", R_ACCENT, R_METAL, true, { "........","........","........","........","........","........","........","........","....####","...#5544","..#54443","..#43332",".#######","#eeddddd","#cccbbbb","########" } },
{ "spring", R_ACCENT, R_METAL, true, { "........","........","........","........","########","#5544444","#4333333","########","...#ed##","....##dc","...##cb#","...#ed##","....##dc","########","#cccbbbb","########" } },
{ "bomb", R_METAL, R_ACCENT, false, { "..........#.#...","...........e....",".........##.e...","........#4#.....",".......#3#......",".....#####......","....#2211##.....","...#255211##....","..#25542111#....","..#25421111#....","..#22211111#....","..#11111111#....","...#111111#.....","....#1111#......",".....####.......","................" } },
{ "star", R_GOLD, R_GOLD, true, { ".......#","......#5","......#5",".....#54",".....#44","#####444","#5555444",".#444444","..#44#44","...#4#44","...#4433","..#44333","..#43322",".#432##2",".#32#..#",".###...." } },
{ "arrow sign", R_WOOD, R_ACCENT, false, { "................","................","..########......",".#55444444##....",".#4333e3333##...",".#4333ee3333##..",".#4eeeeee3333##.",".#4eeeeeee3332#.",".#4eeeeee3332#..",".#3222ee222##...",".#2222e222##....","..########......",".....#32#.......",".....#32#.......",".....#21#.......",".....####......." } },
};
static const int NARTS = sizeof(ARTS) / sizeof(ARTS[0]);
static void drawArt(Tile& T, const char* name) {
    for (int i = 0; i < NARTS; i++) if (!strcmp(ARTS[i].name, name)) {
        const Art& a = ARTS[i];
        for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
            int n = (int)strlen(a.rows[y]), k = a.mirror && x > 7 ? 15 - x : x; char c = k < n ? a.rows[y][k] : '.';
            bool right = a.mirror && x > 7; float dim = right ? -.12f : 0;
            static const float tn[5] = { .08f, .28f, .5f, .74f, .97f };
            auto put = [&](int r, float t) { if (r > 100) { r = R_METAL; t = .35f + t * .65f; T.set(x, y, 50, t); } else T.set(x, y, r, sat(t + dim)); };
            if (c == '#') T.set(x, y, R_LINE, 0);
            else if (c >= '1' && c <= '5') put(a.r1, tn[c - '1']);
            else if (c >= 'a' && c <= 'e') put(a.r2, tn[c - 'a']);
        }
        return;
    }
    fail(string("no art ") + name);
}

// 32 x 32 scenery
static void decor(Tile& T, const string& k, const Theme& th) {
    int sd = th.seed;
    auto ball = [&](float cx, float cy, float rx, float ry, int rmp, float lo = .1f, float hi = .95f, bool tex = false) {
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
            float a = (x + .5f - cx) / rx, b = (y + .5f - cy) / ry, d = a * a + b * b; if (d > 1) continue;
            float z = sqrtf(1 - d), l = sat(-.45f * a - .6f * b + .62f * z); if (tex && rnd(x / 2, y / 2, sd) > .72f) l -= .18f;
            T.set(x, y, rmp, mixf(lo, hi, sat(l)));
        }
    };
    auto box = [&](int x0, int y0, int x1, int y1, int rmp, float hi = .85f, float lo = .2f) {
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) T.set(x, y, rmp, mixf(hi, lo, (float)(x - x0) / std::max(1, x1 - x0)));
    };
    if (k == "roundtree") { box(14, 18, 18, 31, R_WOOD, .7f, .2f); box(12, 30, 20, 31, R_WOOD, .7f, .2f); ball(9, 14, 8, 7, R_LEAF, .1f, .85f, true); ball(23, 14, 8, 7, R_LEAF, .05f, .75f, true); ball(16, 9, 10, 8.5f, R_LEAF, .15f, 1.f, true); }
    else if (k == "pine") {
        box(14, 26, 17, 31, R_WOOD, .7f, .2f);
        for (int s = 0; s < 3; s++) for (int y = 0; y < 12; y++) { int hw = 2 + s * 2 + y * (8 + s) / 12, yy = 1 + s * 8 + y; for (int x = 16 - hw; x < 16 + hw; x++) { if (y == 11 && ((x + s) % 3 == 0)) continue; float t = .75f - (float)(x - 16 + hw) / (2 * hw) * .55f - (y < 3 && s ? .25f : 0); if ((x * 5 + y * 3) % 7 == 0) t += .15f; T.set(x, yy, R_LEAF, sat(t)); } }
        if (th.cap == "snow") for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) if (T.ramp(x, y) == R_LEAF && (T.ramp(x, y - 1) == 0 || T.ramp(x, y - 2) == 0)) T.set(x, y, R_CAP, .95f);
    }
    else if (k == "palm") {
        for (int y = 10; y < 32; y++) { int cx = 14 + (int)(3.5f * sinf((y - 10) * .09f)); for (int x = 0; x < 4; x++) T.set(cx + x, y, R_WOOD, (y % 3 == 0 ? .25f : .8f) - x * .13f); }
        for (int f = 0; f < 7; f++) { float a = -3.0f + f * .48f; for (float s = 0; s < 14; s += .4f) { float x = 16 + cosf(a) * s, y = 9 + sinf(a) * s * .55f + s * s * .055f; for (int w = 0; w < (s < 10 ? 3 : 2); w++) T.set((int)x, (int)y + w, R_LEAF, w == 0 ? .9f : w == 1 ? .55f : .22f); } }
        ball(14, 11, 2, 2, R_WOOD); ball(19, 12, 2, 2, R_WOOD);
    }
    else if (k == "deadtree") {
        std::function<void(float, float, float, float, int)> br = [&](float x, float y, float a, float l, int d) {
            for (float s = 0; s < l; s += .5f) { float px = x + cosf(a) * s, py = y + sinf(a) * s; int w = d == 0 ? 4 : d == 1 ? 2 : 1; for (int i = 0; i < w; i++) T.set((int)px + i - w / 2, (int)py, R_WOOD, .65f - i * .13f); }
            if (d < 3) { float ex = x + cosf(a) * l, ey = y + sinf(a) * l; br(ex, ey, a - .55f - .2f * rnd(d, 1, sd), l * .66f, d + 1); br(ex, ey, a + .5f + .3f * rnd(d, 2, sd), l * .6f, d + 1); }
        };
        br(16, 31, -1.57f, 13, 0); box(12, 30, 20, 31, R_WOOD, .6f, .1f);
    }
    else if (k == "mushroom") { box(12, 14, 19, 31, 50, .95f, .4f); ball(16, 13, 14, 11, R_ACCENT, .15f, .9f); for (int y = 15; y < 32; y++) for (int x = 0; x < 32; x++) if (T.ramp(x, y) == R_ACCENT) T.set(x, y, (x > 11 && x < 20) ? 50 : 0, .3f); ball(10, 8, 3, 2.4f, 50, .6f, 1); ball(20, 6, 2.6f, 2, 50, .6f, 1); ball(24, 11, 2, 1.8f, 50, .5f, .9f); ball(16, 12, 2, 1.6f, 50, .5f, 1); }
    else if (k == "crystal") {
        auto shard = [&](int cx, int by, int hh, int w, float lean) { for (int y = 0; y < hh; y++) { float f = (float)y / hh; int hw = f > .7f ? (int)(w * (1 - f) / .3f + .5f) : w; int ox = cx + (int)(lean * y); for (int x = -hw; x <= hw; x++) T.set(ox + x, by - y, R_ACCENT, x < -hw / 3 ? .95f : x < hw / 3 + 1 ? .6f : .25f); } };
        shard(9, 31, 17, 3, -.25f); shard(24, 31, 15, 3, .3f); shard(16, 31, 30, 4, 0); shard(21, 31, 9, 2, .1f);
    }
    else if (k == "pillar") { for (int y = 6; y < 28; y++) for (int x = 9; x < 23; x++) { float t = .85f - (x - 9) / 14.f * .65f; if ((x - 9) % 4 == 3) t -= .2f; T.set(x, y, R_WALL, sat(t)); } box(6, 1, 25, 3, R_WALL, 1, .4f); box(7, 4, 24, 5, R_WALL, .5f, .15f); box(7, 27, 24, 28, R_WALL, .9f, .3f); box(5, 29, 26, 31, R_WALL, .7f, .2f); }
    else if (k == "lamp") { box(15, 11, 17, 29, R_METAL, .8f, .2f); box(12, 29, 20, 31, R_METAL, .8f, .2f); box(11, 2, 21, 10, R_ACCENT, 1, .7f); box(9, 1, 23, 2, R_METAL, .8f, .3f); box(12, 10, 20, 11, R_METAL, .8f, .3f); box(14, 0, 18, 0, R_METAL); for (int y = 3; y < 10; y++) T.set(16, y, R_LINE, 0); }
    else if (k == "cactus") { auto col = [&](int x0, int y0, int x1, int y1) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { if ((y == y0) && (x == x0 || x == x1)) continue; float t = .85f - (x - x0) / (float)(x1 - x0) * .6f; if ((x - x0) % 3 == 2) t -= .2f; T.set(x, y, R_LEAF, sat(t)); } }; col(4, 11, 8, 21); col(4, 18, 13, 22); col(24, 7, 28, 18); col(18, 15, 28, 19); col(12, 2, 20, 31); ball(16, 2, 2.5f, 2, R_ACCENT); }
    else if (k == "machine") { box(3, 9, 28, 31, R_METAL, .75f, .3f); box(3, 9, 28, 10, R_METAL, 1, .6f); box(6, 13, 17, 21, R_LINE); for (int y = 14; y < 21; y++) for (int x = 7; x < 17; x++) T.set(x, y, R_ACCENT, (y & 1) ? .75f : (x * 3 + y) % 5 == 0 ? 1.f : .3f); ball(23, 16, 3, 3, R_ACCENT); box(20, 21, 26, 22, R_LINE); box(6, 25, 26, 26, R_LINE); box(6, 28, 26, 29, R_LINE); box(7, 2, 11, 8, R_METAL, .8f, .3f); box(20, 4, 24, 8, R_METAL, .8f, .3f); box(6, 1, 12, 2, R_METAL); }
    else if (k == "tomb") { for (int y = 4; y < 29; y++) for (int x = 7; x < 25; x++) { float a = (x + .5f - 16) / 9, b = (y + .5f - 13) / 9; if (y < 13 && a * a + b * b > 1) continue; T.set(x, y, R_METAL, sat(.8f - (x - 7) / 18.f * .5f - (rnd(x / 2, y / 2, sd) > .85f ? .2f : 0))); } box(15, 9, 17, 20, R_LINE); box(12, 12, 20, 14, R_LINE); box(4, 28, 27, 31, R_GROUND, .7f, .2f); }
    else if (k == "statue") { box(6, 26, 25, 31, R_WALL, .8f, .25f); box(8, 24, 23, 25, R_WALL, 1, .4f); ball(16, 18, 7, 9, 50, .15f, .85f); ball(16, 7, 5, 5.5f, 50, .2f, .95f); ball(7, 16, 3, 6, 50, .2f, .8f); ball(25, 16, 3, 6, 50, .1f, .6f); for (int s = -1; s <= 1; s += 2) { T.set(16 + s * 2, 7, R_LINE, 0); T.set(16 + s * 2 - (s < 0), 7, R_LINE, 0); } box(14, 10, 17, 10, R_LINE); }
    else fail("no decor " + k);
    // outline: turn the outer pixels of the shape dark
    vector<u8> c = T.r; for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        if (!c[y * 32 + x]) continue; auto e = [&](int a, int b) { return a >= 0 && b >= 0 && a < 32 && b < 32 && !c[b * 32 + a]; };
        if (e(x - 1, y) || e(x + 1, y) || e(x, y - 1) || e(x, y + 1)) if (!(k == "deadtree" && !e(x, y + 1) && !e(x + 1, y))) T.set(x, y, R_LINE, 0);
    }
}

static float wave1(int x, int f) { return sinf((x + f * 4) * 6.2832f / 16) * 1.3f + sinf((x * 2 - f * 4) * 6.2832f / 16) * .6f; }
static void special(Tile& T, const Theme& th, int row, int col) {
    auto mat = [&](const string& m, int x, int y, int s) { float h; return material(m, (x + .5f) / 16, (y + .5f) / 16, 1 / 16.f, th.seed + s, h, false); };
    auto each = [&](const std::function<void(int, int)>& f) { for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) f(x, y); };
    if (row == 6) {
        if (col < 4) each([&](int x, int y) {                                      // one-way platforms
            if (y > 7) { if (y < 11 && (col == 0 ? x == 4 || x == 5 : col == 2 ? x == 10 || x == 11 : 0)) T.set(x, y, R_LINE, 0); return; }
            bool le = (col == 0 || col == 3) && x == 0, re = (col == 2 || col == 3) && x == 15;
            if (y == 0 || y == 7 || le || re) T.set(x, y, R_LINE, 0); else T.set(x, y, y < 3 ? R_CAP : R_WOOD, y == 1 ? .95f : y == 2 ? .5f : y == 6 ? .2f : (x & 7) == 7 ? .15f : .6f); });
        else if (col < 10) each([&](int x, int y) {                                // slopes
            int s; switch (col) { case 4: s = 15 - x; break; case 5: s = x; break; case 6: s = 15 - x / 2; break; case 7: s = 7 - x / 2; break; case 8: s = x / 2; break; default: s = 8 + x / 2; }
            int d = y - s; if (d < 0) return; if (d == 0) T.set(x, y, R_LINE, 0); else if (d < 5 && th.cap != "none") T.set(x, y, R_CAP, d == 4 ? .25f : .85f - d * .12f); else T.set(x, y, R_GROUND, d == 5 ? .2f : mat(th.matA, x, y, 0)); });
        else if (col < 12) { terrain(T, th, 255, false, col - 9);
            if (col == 11) for (int i = 0; i < 9; i++) { int x = 4 + i, y = 7 + (int)(2 * sinf(i * .9f)); T.set(x, y, R_LINE, 0); T.set(x, y - 1, 50, .8f); if (i % 3 == 1) { T.set(x, y - 2, 50, .6f); T.set(x, y - 3, 50, .8f); } } }
        else if (col < 16) each([&](int x, int y) {                                // breakable, bonus, used, hazard
            int d = std::min(std::min(x, y), std::min(15 - x, 15 - y)); if (d == 0) { if ((x == 0 || x == 15) && (y == 0 || y == 15)) return; T.set(x, y, R_LINE, 0); return; }
            bool lit = std::min(x, y) <= std::min(15 - x, 15 - y); float e = d == 1 ? (lit ? .95f : .2f) : .55f;
            if (col == 12) { bool cr = (y == 7 + ((x * 5) % 3) && x > 2 && x < 13) || (x == 8 + (y % 3) && y > 7) || (x == 5 - (y & 1) && y < 7); T.set(x, y, cr ? R_LINE : R_GROUND, cr ? 0 : e); }
            else if (col == 13) { static const char* q[8] = { ".####.","##..##","....##","...##.","..##..","......","..##..","..##.." }; bool in = x >= 5 && x < 11 && y >= 4 && y < 12 && q[y - 4][x - 5] == '#'; bool rv = (x == 2 || x == 13) && (y == 2 || y == 13); T.set(x, y, in || rv ? R_LINE : R_GOLD, in ? 0 : d == 1 ? e : .62f); }
            else if (col == 14) T.set(x, y, R_METAL, d == 1 ? e * .8f : ((x == 3 || x == 12) && (y == 3 || y == 12)) ? .1f : .38f);
            else T.set(x, y, R_GOLD, ((x + y) & 7) < 4 ? .75f : -1.f), ((x + y) & 7) < 4 ? (void)0 : T.set(x, y, R_LINE, 0); });
    }
    else if (row == 7) each([&](int x, int y) {
        float t = mat(th.matB, x, y, 31 + (col < 4 ? col * 13 : 0)); t = .12f + t * .5f; int r = R_WALL;           // background: darker, less contrast
        if (mono4(th.con)) t = th.night ? t * .7f : .35f + t * .6f;
        float m = mono4(th.con) && !th.night ? .3f : 0;
        if (col == 1 && ((x * 7 + y * 5) % 23 == 0)) t -= .2f;
        if (col == 2) { if (abs(x - 8 + (y * 3 % 5) - 2) < 1 && y > 2 && y < 13) t = .05f; }
        if (col == 3 && x > 3 && x < 12 && y > 3 && y < 12) t = (x == 4 || y == 4) ? .1f : (x == 11 || y == 11) ? .6f : t - .12f;
        if (col == 4) { float a = (x - 7.5f) / 5.5f; int top = 3 + (int)(4 - 4 * sqrtf(std::max(0.f, 1 - a * a))); if (x > 1 && x < 14 && y >= top && y < 14) { bool fr = x == 2 || x == 13 || y == top || y == 13 || x == 7 || y == 8; r = fr ? R_LINE : R_SKY; t = fr ? 0 : .55f + (x + y < 13 ? .25f : 0); if (!fr && th.night) r = R_ACCENT; } }
        if (col == 5) { if (x > 2 && x < 13 && y > 2) { t = x == 3 || y == 3 ? .02f : .1f; r = R_WALL; if (y > 12) { t = .7f; } } }
        if (col >= 6 && col <= 8) { int lo = 3, hi = 12; if ((col == 6 && y < 5) || (col == 8 && y > 10)) lo = 1, hi = 14; if (x >= lo && x <= hi) { t = x == lo || x == hi ? .02f : .92f - (x - lo) / (float)(hi - lo) * .6f; if (lo == 3 && (x == 6 || x == 9)) t -= .22f; if ((col == 6 && (y == 0 || y == 4)) || (col == 8 && (y == 15 || y == 11))) t = .05f; } }
        if (col == 9 && y > 2 && y < 11) { r = R_WOOD; t = y == 3 || y == 10 ? .02f : y == 4 ? .85f : .55f; if (x % 8 == 5) t = .3f; }
        if (col == 10 || col == 11) { int xx = col == 10 ? 15 - x : x; float d = sqrtf(xx * xx + (15.f - y) * (15 - y)); if (d < 12) { r = R_WALL; t = .04f; } else if (d < 15) t = d < 13 || d > 14 ? .1f : .75f; }
        if (col == 12) { r = 0; int k = y & 7; if (k < 5) { if (x == 6 || x == 9 || ((k == 0 || k == 4) && x > 6 && x < 9)) r = R_METAL, t = x == 6 ? .85f : .4f; } else if (x == 7 || x == 8) r = R_METAL, t = .3f; if (r) t += m * 0; }
        if (col == 13 || col == 14) { int a = col == 13 ? y : x, b = col == 13 ? x : y; r = 0; int lo = b < 3 || b > 12 ? 2 : 4, hi = 15 - lo; if (a >= lo && a <= hi) { r = R_METAL; t = a == lo || a == hi ? 0.f : a == lo + 2 ? 1.f : a < 8 ? .7f : .35f; if (a == lo || a == hi || b == 3 || b == 12) r = R_LINE; } }
        if (col == 15) { bool bar = x % 4 < 2 || y == 2 || y == 13; r = bar ? R_METAL : R_LINE; t = x % 4 == 0 ? .85f : .4f; if (y == 0 || y == 15) r = R_LINE; }
        T.set(x, y, r, sat(t)); });
    else if (row == 8) each([&](int x, int y) {
        if (col < 4) { float s = 4 + wave1(x, col); int d = (int)floorf(y - s); if (d < 0) return; T.set(x, y, R_LIQUID, d == 0 ? 1.f : d == 1 ? .8f : .52f - .02f * d + ((x + col * 4 + y * 5) % 13 == 0 ? .25f : 0)); }
        else if (col < 8) { int f = col - 4; Vor p = pvor((x + .5f + 2 * sinf((y + f * 4) * 6.2832f / 16)) / 16, (y + .5f) / 16, 3, th.seed, .8f); T.set(x, y, R_LIQUID, p.d2 - p.d1 < .1f ? .62f : .36f); }
        else if (col < 12) { int f = col - 8; float n = rnd(x, (imod(y - f * 4, 16)) / 5, 3); float t = .3f + .5f * n; if (((x * 5) & 7) == 0) t += .2f; T.set(x, y, R_LIQUID, sat(t)); }
        else { int a = x, b = y; if (col == 13) b = 15 - y; if (col == 14) { a = y; b = x; } if (col == 15) { a = y; b = 15 - x; }
            int k = a & 7, hw = b / 4, c = k - 3; if (b > 13) { T.set(x, y, R_LINE, 0); return; } if (c >= -hw && c <= hw + 1) { bool e = c == -hw || c == hw + 1; T.set(x, y, e ? R_LINE : R_METAL, c < 0 ? .95f : c < 1 ? .7f : .35f); } } });
    else if (row == 11 && col >= 11 && col <= 13) each([&](int x, int y) {            // cloud left, middle, right
        int X = x + (col - 11) * 16; float best = -1, l = 0; static const float b[6][3] = { { 9,10,6 },{ 18,7,6.8f },{ 28,8,7 },{ 38,10,6 },{ 23,11,6 },{ 33,11,5 } };
        for (auto& c : b) { float dx = (X + .5f - c[0]) / c[2], dy = (y + .5f - c[1]) / c[2], d = 1 - dx * dx - dy * dy; if (d > best) { best = d; l = -.4f * dx - .8f * dy; } }
        if (best <= 0 || y > 14) return; bool edge = best < .22f; if (th.con == SNES || th.con == DS || th.con == GEN || th.con == GBA) edge = false; T.set(x, y, edge ? R_LINE : 50, sat(.82f + l * .4f)); });
    else if (row == 11 && col == 14) each([&](int x, int y) { int k = x & 7, len = (x < 8 ? 14 : 9); float hw = 3.6f * (1 - (float)y / len); float c = k - 3.5f; if (y < len && fabsf(c) < hw) T.set(x, y, fabsf(c) > hw - 1 ? R_LINE : R_GROUND, c < 0 ? .8f : .35f); });
    else if (row == 11 && col == 15) each([&](int x, int y) { int c = 7 + (int)lroundf(1.6f * sinf(y * 6.2832f / 16)); if (x == c || x == c + 1) T.set(x, y, R_LEAF, x == c ? .7f : .25f); bool l = (y & 7) == 2 || (y & 7) == 3; if (l && x > c + 1 && x < c + 5 && y < 8) T.set(x, y, R_LEAF, (y & 1) ? .4f : .85f); if (l && x < c && x > c - 4 && y >= 8) T.set(x, y, R_LEAF, (y & 1) ? .4f : .85f); });
    else {
        static const char* r9[16] = { "crate","barrel","chest","chest open","sign","torch 1","torch 2","ladder","coin 1","coin 2","gem","heart","key","potion","pot","skull" };
        static const char* r10[9] = { "bush","tuft","flower","mushroom","rock","fence","lantern","flag","switch" };
        static const char* r11[4] = { "spring","bomb","star","arrow sign" };
        if (row == 9) drawArt(T, r9[col]); else if (col == 0) drawArt(T, row == 10 ? "door top" : "door bottom");
        else if (row == 10 && col >= 7) drawArt(T, r10[col - 7]); else if (row == 11 && col >= 7) drawArt(T, r11[col - 7]);
    }
}

// ---------------------------------------------------------------- ramps to colours
static const u32 NESPAL[64] = {
0x626262,0x001FB2,0x2404C8,0x5200B2,0x730076,0x800024,0x730B00,0x522800,0x244400,0x005700,0x005C00,0x005324,0x003C76,0,0,0,
0xABABAB,0x0D57FF,0x4B30FF,0x8A13FF,0xBC08D6,0xD21269,0xC72E00,0x9D5400,0x607B00,0x209800,0x00A300,0x009942,0x007DB4,0,0,0,
0xFFFFFF,0x53AEFF,0x9085FF,0xD365FF,0xFF57FF,0xFF5DCF,0xFF7757,0xFA9E00,0xBDC700,0x7AE700,0x43F611,0x26EF7E,0x2CD5F6,0x4E4E4E,0,0,
0xFFFFFF,0xB6E1FF,0xCED1FF,0xE9C3FF,0xFFBCFF,0xFFBDF4,0xFFC6C3,0xFFD59A,0xE9E681,0xCEF481,0xB6FB9A,0xA9FAC3,0xA9F0F4,0xB8B8B8,0,0 };
static const u32 GBPAL[4] = { 0x0c2b1c, 0x2f6b3e, 0x87b43c, 0xd8ea98 };
static const u32 VBPAL[4] = { 0x000000, 0x5a0000, 0xa80000, 0xff0000 };
static const u32* shades(int c) { return c == VB ? VBPAL : GBPAL; }
static int shadeNearest(int c, u32 col) { int b = 0; float bd = 9; for (int i = 0; i < 4; i++) { float d = fabsf(luma(unpack(shades(c)[i])) - luma(unpack(col))); if (d < bd) { bd = d; b = i; } } return b; }
// the Atari's 128 colors: 16 hues around the TV color wheel, 8 brightnesses each
static const vector<u32>& tiaPal() {
    static const vector<u32> v = [] { vector<u32> r; for (int h = 0; h < 16; h++) for (int l = 0; l < 8; l++) { float a = (-45 + (h - 1) * 25.7f) * .0174533f, s = h ? .2f : 0, y = h ? .16f + l * .105f : l * .134f, I = cosf(a) * s, Q = sinf(a) * s; r.push_back(pack({ y + .956f * I + .621f * Q, y - .272f * I - .647f * Q, y - 1.106f * I + 1.703f * Q }) & 0xffffff); } return r; }(); return v;
}
static u32 tiaSnap(C3 c) { u32 b = 0; float bd = 1e9f; for (u32 q : tiaPal()) { C3 p = unpack(q); float dr = p.r - c.r, dg = p.g - c.g, db = p.b - c.b, d = dr * dr * .9f + dg * dg * 1.4f + db * db * .7f; if (d < bd) { bd = d; b = q; } } return b; }
static u32 levels(C3 c, float n) { auto q = [&](float v) { return floorf(sat(v) * n + .5f) / n; }; return pack({ q(c.r), q(c.g), q(c.b) }); }
static int nesNearest(C3 c, bool noBlack = false) {
    int b = 0; float bd = 1e9f; for (int i = 0; i < 64; i++) { if (noBlack && !NESPAL[i]) continue; C3 p = unpack(NESPAL[i]); float dr = p.r - c.r, dg = p.g - c.g, db = p.b - c.b, d = dr * dr * .9f + dg * dg * 1.4f + db * db * .7f; if (d < bd) { bd = d; b = i; } } return b;
}
static C3 smoothRamp(C3 b, float t, float con, bool shift) {
    C3 dk = b * .2f, lt = mix3(b, { 1, 1, 1 }, .62f);
    if (shift) { dk = mix3(b * .22f, C3{ .10f, .05f, .26f }, .45f); lt = mix3(lt, C3{ 1, .97f, .72f }, .4f); }
    t = sat(.5f + (t - .5f) * con); return t < .5f ? mix3(dk, b, t * 2) : mix3(b, lt, (t - .5f) * 2);
}
static float quantT(float t, int n, float dith, int x, int y) { return sat(floorf(sat(t) * n * .9999f + bayer(x, y) * dith + (dith ? 0 : 0)) / (n - 1)); }

// The 16 colors of the first PC color cards: blue, green, red and a brightness bit, with brown where dark yellow would be
static const u32 PC16[16] = { 0x000000,0x0000AA,0x00AA00,0x00AAAA,0xAA0000,0xAA00AA,0xAA5500,0xAAAAAA,0x555555,0x5555FF,0x55FF55,0x55FFFF,0xFF5555,0xFF55FF,0xFFFF55,0xFFFFFF };
static float pcDist(C3 c, u32 q) { C3 p = unpack(q); float dr = p.r - c.r, dg = p.g - c.g, db = p.b - c.b; return dr * dr * .9f + dg * dg * 1.4f + db * db * .7f; }
static int pcNearest(C3 c) { int b = 0; for (int i = 1; i < 16; i++) if (pcDist(c, PC16[i]) < pcDist(c, PC16[b])) b = i; return b; }
// CGA shows one free background color and one of six fixed trios. The theme's sky picks the first, its other colors vote for the trio
struct CgaSet { u32 c[4]; }; static const u8 CGATRIO[6][3] = { { 2,4,6 },{ 10,12,14 },{ 3,5,7 },{ 11,13,15 },{ 3,4,7 },{ 11,12,15 } };
static CgaSet cgaSet(const Theme& th) {
    static thread_local C3 key[6]; static thread_local CgaSet last; static thread_local bool have = false; if (have && !memcmp(key, th.col, sizeof(key))) return last;
    auto& trio = CGATRIO; int best = 0; float bd = 1e9f;
    for (int s = 0; s < 6; s++) { float d = 0; for (int i = 0; i < 5; i++) { float m = 9; for (int k : trio[s]) m = std::min(m, pcDist(th.col[i], PC16[k])); d += m; } if (d < bd) { bd = d; best = s; } }
    last.c[0] = PC16[pcNearest(th.col[5])]; for (int i = 0; i < 3; i++) last.c[i + 1] = PC16[trio[best][i]]; memcpy(key, th.col, sizeof(key)); have = true; return last;
}

static u32 color2D(const Theme& th, int r, float t, int x, int y) {
    C3 b = r == 50 ? hexc(0xe8e4e0) : rampBase(th, r); float chk = (x + y) & 1 ? .5f : -.5f;
    switch (th.con) {
    case PCC: {
        CgaSet s = cgaSet(th); if (r == R_SKY) return 0xFF000000 | s.c[0]; int dk = 0, lt = 0, m = 1; for (int i = 1; i < 4; i++) { if (luma(unpack(s.c[i])) < luma(unpack(s.c[dk]))) dk = i; if (luma(unpack(s.c[i])) > luma(unpack(s.c[lt]))) lt = i; if (pcDist(b, s.c[i]) < pcDist(b, s.c[m])) m = i; }
        if (r == R_LINE) return 0xFF000000 | s.c[dk]; float v = t + chk * .15f, lo = m == lt ? .42f : .34f; return 0xFF000000 | s.c[v < lo ? dk : v < .72f ? m : lt]; }
    case PCE: {
        if (r == R_LINE) return 0xFF000000; int m = pcNearest(b); if (!m && r != R_SKY) m = 8; int dk = m == 8 || m == 0 ? 0 : m == 7 || m == 15 ? 8 : m > 8 ? m - 8 : 0, lt = m == 0 ? 0 : m == 8 ? 7 : m > 7 ? 15 : m + 8; if (m == 15) m = 7;
        float v = t + (luma(b) - luma(unpack(PC16[m]))) * .5f + (r == R_SKY ? bayer(x, y) * .3f : chk * .15f); return 0xFF000000 | PC16[v < .34f ? dk : v < .7f ? m : lt]; }
    case PCV: return levels(r == R_LINE ? mix3(b, hexc(0x140e12), .9f) : smoothRamp(b, quantT(t + (r == R_SKY ? 0 : (rnd(x, y, r) - .5f) * .07f), 12, .8f, x, y), 1.1f, true), 63);
    case A26: if (r == R_LINE) return 0xFF000000; return 0xFF000000 | tiaSnap(smoothRamp(b, r == R_SKY ? quantT(t, 8, 0, x, y) : t < .36f ? .3f : t < .74f ? .52f : .8f, 1, false));
    case SMS: if (r == R_LINE) return 0xFF000000; return levels(satur(smoothRamp(b, quantT(t, 5, 0, x, y), 1.15f, false), 1.2f), 3);
    case GEN: return levels(r == R_LINE ? hexc(0x181020) : satur(smoothRamp(b, quantT(t, 6, .6f, x, y), 1.15f, true), 1.15f), 7);
    case GB: case VB: {
        int s; if (r == R_LINE) s = th.night && t > .5f ? 2 : 0;        // a light rim, or dark ground would vanish into a dark sky
        else {
            float d = t + bayer(x, y) * .16f; int lo = 0, hi = 3; bool n = th.night;
            if (r == R_GROUND) { lo = n ? 1 : 1; hi = 2; if (d > .85f) hi = 3; if (d < .2f) lo = 0; }
            else if (r == R_CAP || r == R_GOLD || r == R_ACCENT || r == 50) { lo = 1; hi = 3; }
            else if (r == R_WALL) { lo = 0; hi = n ? 2 : 3; } else if (r == R_LIQUID) { lo = 1; hi = 3; } else if (r == R_SKY) { lo = n ? 0 : 2; hi = 3; }
            s = lo + (int)(sat(d) * (hi - lo + 1) * .999f);
        }
        return 0xFF000000 | shades(th.con)[std::min(3, std::max(0, s))]; }
    case NES: {
        if (r == R_LINE) return 0xFF000000;
        int m = nesNearest(satur(b, 1.25f), true), hue = m & 15, row = m >> 4; if (row == 0) row = 1; if (row > 2) row = 2;
        if (r == R_WALL) row = std::max(1, row - 0);
        int s = t + bayer(x, y) * .1f < .33f ? 0 : t < .72f ? 1 : 2; int rr = row - 1 + s;
        return 0xFF000000 | NESPAL[std::min(3, rr) * 16 + hue]; }
    case ARCADE: {
        if (r == R_LINE) return 0xFF000000;
        C3 c = smoothRamp(b, quantT(t, 5, 0, x, y), 1.25f, false); if (r == R_SKY && th.night) c = b * (.5f + t); c = satur(c, 1.15f);
        auto q = [](float v) { return floorf(sat(v) * 15 + .5f) / 15; }; return pack({ q(c.r), q(c.g), q(c.b) }); }
    default: {
        C3 c; if (r == R_LINE) c = th.con == DS || th.con == GBA ? mix3(rampBase(th, R_WALL) * .3f, hexc(0x201828), .4f) : hexc(0x181020);
        else c = smoothRamp(b, th.con == SNES ? quantT(t, 8, .9f, x, y) : quantT(t, 6, 0, x, y), 1.05f, true);
        if (th.con == DS) c = satur(c, 1.12f); if (th.con == GBA && r != R_LINE) c = mix3(satur(c, 1.2f), { 1,1,1 }, .1f);      // washed out for a dim screen
        auto q = [](float v) { return floorf(sat(v) * 31 + .5f) / 31; }; return pack({ q(c.r), q(c.g), q(c.b) }); }
    }
}
// Hold every 16x16 tile to the console's colours-per-tile limit (counting transparency on NES/GB as a fourth colour)
static void limitTile(Img& im, int x0, int y0, int maxc) {
    for (;;) {                                                            // merge the rarest colour into its nearest neighbour until it fits
        std::map<u32, int> n; for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { u32 c = im.get(x0 + x, y0 + y); if (c >> 24) n[c]++; }
        if ((int)n.size() <= maxc) return;
        u32 a = 0; int least = 1 << 30; for (auto& k : n) if (k.second < least && k.first != 0xFF000000) { least = k.second; a = k.first; }
        u32 b = 0; float bd = 1e9f; C3 ca = unpack(a); for (auto& k : n) if (k.first != a) { C3 c = unpack(k.first); float d = fabsf(luma(c) - luma(ca)) * 1.5f + fabsf(c.r - ca.r) + fabsf(c.g - ca.g) + fabsf(c.b - ca.b); if (d < bd) { bd = d; b = k.first; } }
        for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) if (im.get(x0 + x, y0 + y) == a) im.at(x0 + x, y0 + y) = b;
    }
}
static Img tileset2D(const Theme& th) {
    Img im(256, 192);
    auto put = [&](Tile& T, int px, int py) {
        for (int y = 0; y < T.R; y++) for (int x = 0; x < T.R; x++) { int r = T.r[y * T.R + x]; if (r) im.at(px + x, py + y) = color2D(th, r, T.t[y * T.R + x], x, y); }
    };
    for (int row = 0; row < 12; row++) for (int col = 0; col < 16; col++) {
        if (row >= 10 && col >= 1 && col <= 6) { if (row == 10 && (col & 1)) { Tile T(32); decor(T, th.decor[(col - 1) / 2], th); put(T, col * 16, row * 16); } continue; }
        Tile T(16); int i = (row % 3) * 16 + col;
        if (row < 6) terrain(T, th, i < 47 ? blobMasks()[i] : 255, row >= 3, i < 47 ? 0 : 1);
        else special(T, th, row, col);
        put(T, col * 16, row * 16);
    }
    if (th.con == A26) for (int y = 0; y < 192; y++) for (int tx = 0; tx < 256; tx += 16) {      // double-wide pixels, one color a line besides black
        for (int x = tx; x < tx + 16; x += 2) { u32 a = im.get(x, y), b = im.get(x + 1, y); if (!(a >> 24) || (a == 0xFF000000 && x % 4 && b >> 24)) a = b; im.at(x, y) = im.at(x + 1, y) = a; }
        std::map<u32, int> n; for (int x = tx; x < tx + 16; x++) { u32 c = im.get(x, y); if (c >> 24 && c != 0xFF000000) n[c]++; } u32 top = 0; int most = 0; for (auto& k : n) if (k.second > most) { most = k.second; top = k.first; }
        for (int x = tx; x < tx + 16; x++) { u32& c = im.at(x, y); if (c >> 24 && c != 0xFF000000 && c != top) c = luma(unpack(c)) < luma(unpack(top)) * .62f ? 0xFF000000 : top; }
    }
    int lim = th.con == NES || th.con == PCC || mono4(th.con) ? 4 : th.con == PCE ? 16 : th.con == PCV ? 256 : th.con == A26 ? 32 : 15;
    for (int y = 0; y < 192; y += 16) for (int x = 0; x < 256; x += 16) limitTile(im, x, y, lim);
    return im;
}

// A mock level put together from the finished sheet, at the console's own resolution
static const char* LEVEL[18] = {
"....................",
"..o.o.o.....123.....",
".BBBBBB.............",
".BwwwwB......o.o....",
".BwWwwB..[--]....T..",
".BwwwwBH............",
".BBBBBBH....g.....U.",
".......H...BBB...AAA",
"..o....H...B?B..AAAA",
"wwWw...H..o.o..AAAAA",
"wwwwtc.H.......AAAAA",
"AAAAAAAA.[-]..../AAA",
".AAAAAA.........AAAA",
"......V....?.F..AAAA",
"DpqS..sbT.k.fn/AAAAA",
"AAAAA^^AAAA~~~~AAAAA",
"AAAAAAAAAAA====AAAAA",
"AAAAAAAAAAAAAAAAAAAA" };
static string defaultLevel() { string s; for (auto r : LEVEL) s += r; return s; }
// lv: 20 x 18 letters. full: the whole level instead of one screen of the console
static Img scene2D(const Theme& th, const Img& sheet, const string& lv = defaultLevel(), bool full = false) {
    int W, H, y0; if (full) { W = 20; H = 18; y0 = 0; } else switch (th.con) { case ARCADE: W = 14; H = 18; y0 = 0; break; case GB: W = 10; H = 9; y0 = 9; break; case NES: W = 16; H = 15; y0 = 3; break; case SNES: W = 16; H = 14; y0 = 4; break; case A26: W = 10; H = 12; y0 = 6; break; case GEN: case VB: W = 20; H = 14; y0 = 4; break; case GBA: W = 15; H = 10; y0 = 8; break; case PCC: case PCE: case PCV: W = 20; H = 12; y0 = 6; break; default: W = 16; H = 12; y0 = 6; }
    Img im(W * 16, H * 16);
    for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) {
        float t = .5f; if (th.con == SNES || th.con == GEN || th.con == PCE || th.con == PCV) t = .3f + .45f * y / im.h; if (th.con == DS || th.con == ARCADE || th.con == GBA || th.con == SMS) t = .42f + .35f * floorf(y / 24.f) * 24 / im.h; if (th.con == A26) t = .3f + .5f * floorf(y / 16.f) * 16 / im.h;
        if (mono4(th.con)) im.at(x, y) = 0xFF000000 | shades(th.con)[th.night ? 0 : 3]; else if (th.con == NES) im.at(x, y) = 0xFF000000 | NESPAL[nesNearest(th.col[5])]; else im.at(x, y) = color2D(th, R_SKY, t, x, y);
        if (th.night && rnd(th.con == A26 ? x / 2 : x, y, 77) > .9965f) im.at(x, y) = th.con >= PCC && th.con <= PCV ? color2D(th, 50, .8f, x, y) : mono4(th.con) ? 0xFF000000 | shades(th.con)[2] : th.con == A26 ? 0xFF000000 | tiaPal()[6] : th.con == SMS || th.con == GEN ? levels(hexc(0xd8d8f8), th.con == SMS ? 3.f : 7.f) : pack(hexc(0xd8d8f8));
    }
    auto cell = [&](int x, int y) { if (x < 0) x = 0; if (x > 19) x = 19; if (y > 17) return 'A'; if (y < 0) return '.'; return lv[y * 20 + x]; };
    auto put = [&](int col, int row, int x, int y, int w = 1, int h = 1) { Img t(w * 16, h * 16); for (int j = 0; j < t.h; j++) for (int i = 0; i < t.w; i++) t.at(i, j) = sheet.get(col * 16 + i, row * 16 + j); blit(im, t, x * 16, (y - y0) * 16); };
    for (int y = 0; y < 18; y++) for (int x = 0; x < W + 1; x++) {
        char c = cell(x, y); if (strchr("wWtc", c) && c != '.') { put(c == 'W' ? 4 : (x * 7 + y * 3) % 5 == 0 ? 1 + (x & 1) : 0, 7, x, y); }
        if (c == 'A' || c == 'B') { auto s = [&](int dx, int dy) { char k = cell(x + dx, y + dy); return k == c || (c == 'A' && (k == '/' || k == '=' || k == '^')) ? 1 : 0; };
            int m = s(0, -1) | s(1, -1) * 2 | s(1, 0) * 4 | s(1, 1) * 8 | s(0, 1) * 16 | s(-1, 1) * 32 | s(-1, 0) * 64 | s(-1, -1) * 128; int i = blobIndex(m); if (m == 255 && rnd(x, y, 5) > .8f) i = 47; put(i % 16, (c == 'B' ? 3 : 0) + i / 16, x, y); }
        switch (c) {
        case '~': put(x & 3, 8, x, y); break; case '=': put(4 + (x & 3), 8, x, y); break; case '^': put(12, 8, x, y); break;
        case 'P': put(3, 6, x, y); break; case 'G': put(11, 9, x, y); break; case 'X': put(12, 6, x, y); break; case 'L': put(9, 11, x, y); break; case 'E': put(8, 11, x, y); break; case 'R': put(11, 10, x, y); break; case 'N': put(12, 10, x, y); break;
        case '[': put(0, 6, x, y); break; case '-': put(1, 6, x, y); break; case ']': put(2, 6, x, y); break; case '/': put(4, 6, x, y); break;
        case 'H': put(7, 9, x, y); break; case 'o': put(8, 9, x, y); break; case '?': put(13, 6, x, y); break; case 'g': put(10, 9, x, y); break;
        case 't': put(5, 9, x, y); break; case 'c': put(0, 9, x, y); break; case 'b': put(1, 9, x, y); break; case 's': put(15, 9, x, y); break; case 'k': put(2, 9, x, y); break;
        case 'p': put(14, 9, x, y); break; case 'q': put(4, 9, x, y); break; case 'n': put(8, 10, x, y); break; case 'f': put(9, 10, x, y); break;
        case 'S': put(7, 10, x, y); break; case 'V': put(12, 9, x, y); break; case '1': case '2': case '3': put(11 + c - '1', 11, x, y); break;
        case 'D': put(0, 10, x, y - 1, 1, 2); break;
        case 'T': put(1, 10, x, y - 1, 2, 2); break; case 'U': put(3, 10, x, y - 1, 2, 2); break; case 'F': put(5, 10, x, y, 2, 2); break; }
    }
    return im;
}

// ================================================================ 3D sets: 8 x 4 textures
static const char* TEX_NAMES[32] = { "floor a","floor a worn","floor b","floor b worn","floor edge trim","floor grate","ceiling","ceiling light",
"wall","wall worn","wall base","wall top","wall window","wall pipes","pillar","wall overgrown",
"trim strips","door","crate","barrel side","metal plate","poster","fence (alpha)","hazard stripes",
"natural ground","bare ground","ground transition","liquid 1","liquid 2","foliage (alpha)","light panel (emissive)","decal (alpha)" };
struct TexStyle { int size, colors; float detail, grime, contrast, light, soft; bool shift; };
static TexStyle texStyle(int c) {
    switch (c) {
    case N64: return { 32, 0, .10f, .05f, .85f, .10f, 1, true };
    case PS1: return { 64, 16, .35f, .30f, 1.05f, .16f, 0, true };
    case PSX: return { 64, 16, .55f, .85f, 1.0f, .18f, 0, false };
    case PS2: return { 128, 256, .40f, .40f, .85f, .22f, 0, false };
    case DC: return { 128, 0, .18f, .08f, 1.05f, .22f, 0, true };
    case SAT: return { 64, 16, .25f, .12f, 1.1f, .14f, 0, true };
    case GCN: return { 128, 0, .14f, .04f, .95f, .22f, 0, true };
    case XBX: return { 128, 0, .45f, .30f, 1.1f, .26f, 0, false };
    case PS4: return { 256, 0, .45f, .35f, .95f, .14f, 0, false };
    case XB1: return { 256, 0, .38f, .24f, 1.05f, .16f, 0, false };
    case NSW: return { 128, 0, .03f, .0f, .9f, .10f, 0, true };
    case PS5: return { 256, 0, .50f, .20f, .9f, .08f, 0, false };
    case XSX: return { 256, 0, .50f, .34f, 1.1f, .10f, 0, false };
    case SW2: return { 256, 0, .10f, .03f, .95f, .08f, 0, true };
    case PCD: return { 64, 256, .45f, .35f, 1.05f, .16f, 0, false };
    case PCW: return { 128, 0, .45f, .36f, 1.05f, .20f, 0, false };
    case PCU: return { 256, 0, .50f, .24f, .95f, .08f, 0, false };
    case WII: return { 128, 0, .05f, .0f, .62f, .16f, 0, false };
    default: return { 256, 0, .50f, .50f, .9f, .22f, 0, false };
    }
}
struct TexSet { int size; Img albedo, normal, gloss; vector<float> em; };

static void tex3D(Tile& T, const Theme& th, int id, const TexStyle& st) {
    int R = T.R; float px = std::max(1.f / st.size, 1.f / 96); int s0 = th.seed; const string &A = th.matA, &B = th.matB;
    string ceil = B == "leaf" || B == "flesh" ? B : B == "panel" || B == "tech" || B == "hex" ? "panel" : B == "plank" ? "plank" : "concrete";
    for (int y = 0; y < R; y++) for (int x = 0; x < R; x++) {
        float u = (x + .5f) / R, v = (y + .5f) / R, h = .5f, t = .5f, em = 0; int r = R_GROUND;
        auto M = [&](const string& m, int rmp, int s, float k = 1, float uu = -9, float vv = -9) { float hh; float tt = material(m, (uu < -5 ? u : uu) * k, (vv < -5 ? v : vv) * k, px * k, s0 + s, hh, true); r = rmp; h = hh; t = tt; };
        auto cracks = [&](float amt) { float w = pfbm(u, v, 4, 3, s0 + 77) - .5f; Vor p = pvor(u + w * .3f, v + w * .3f, 2, s0 + 78, 1.f); float e = p.d2 - p.d1; if (e < .035f * amt && pnoise(u, v, 3, s0 + 5) > .35f) { t = .08f; h = -.4f; } float b = pfbm(u, v, 3, 3, s0 + 12); t -= sat(b - .5f) * .7f * amt; };
        auto bevelBand = [&](float a, float b, int rmp, float tone) { if (v < a || v >= b) return; float e = std::min(v - a, b - v), lw = std::max(px, .02f); r = rmp; t = tone; h = 1.4f; if (v - a < lw) t += .28f; else if (b - v < lw) t -= .3f; if (e < lw * .5f) h = .9f; };
        switch (id) {
        case 0: M(A, R_GROUND, 0); break;
        case 1: M(A, R_GROUND, 3); cracks(1); break;
        case 2: M(B, R_WALL, 31); t = t * .85f; break;
        case 3: M(B, R_WALL, 33); t *= .85f; cracks(1); break;
        case 4: M(A, R_GROUND, 0); bevelBand(0, .2f, R_METAL, .5f); if (v < .2f && fract(u * 4) < px * 4) t = .15f; break;
        case 5: { float a = fabsf(fract(u * 4) - .5f), b = fabsf(fract(v * 8) - .5f); r = R_METAL; bool hole = a < .34f && b < .28f; h = hole ? 0.f : 1.f; t = hole ? .02f : .55f + (b > .4f ? .12f : 0); break; }
        case 6: M(ceil, R_WALL, 41); t = .1f + t * .6f; break;
        case 7: { M(ceil, R_WALL, 41); t = .1f + t * .6f; float a = std::max(fabsf(u - .5f), fabsf(v - .5f) * 1.6f); if (a < .33f) { r = R_METAL; t = .35f; h = 1; } if (a < .28f) { r = R_ACCENT; t = .93f - a * .5f; em = 1; h = .8f; if (fract(v * 8) < .12f) t = .6f; } break; }
        case 8: M(B, R_WALL, 31); break;
        case 9: M(B, R_WALL, 31); cracks(1.2f); break;
        case 10: M(B, R_WALL, 31); if (v > .60f && v < .7f) t -= .1f; bevelBand(.70f, .78f, R_METAL, .6f); bevelBand(.78f, 1.01f, R_METAL, .42f); break;
        case 11: M(B, R_WALL, 31); bevelBand(0, .12f, R_METAL, .62f); bevelBand(.12f, .24f, R_METAL, .42f); if (v > .24f && v < .34f) t -= .22f * (1 - (v - .24f) / .1f); break;
        case 12: { M(B, R_WALL, 31); float a = std::max(fabsf(u - .5f) / .34f, fabsf(v - .5f) / .38f); if (a < 1) { r = R_METAL; t = u + v < 1 ? .72f : .38f; h = 1.5f; } if (a < .82f) { bool bar = fabsf(u - .5f) < .025f || fabsf(v - .5f) < .025f; r = bar ? R_METAL : th.night ? R_ACCENT : R_SKY; t = bar ? .5f : .5f + (fabsf(fract((u + v) * 1.5f) - .5f) < .1f ? .3f : 0) + .15f * (1 - v); h = bar ? 1.2f : .3f; if (!bar) em = th.night ? .7f : .4f; } break; }
        case 13: { M(B, R_WALL, 31); t *= .8f; for (int i = 0; i < 2; i++) { float c = i ? .68f : .3f, w = i ? .09f : .14f, d = (u - c) / w; bool fl = fabsf(v - (i ? .3f : .7f)) < .05f; if (fl) d /= 1.25f; if (fabsf(d) < 1) { r = i ? R_ACCENT : R_METAL; float z = sqrtf(1 - d * d); h = 1 + z * (fl ? 1.4f : 1.f); t = .15f + .7f * sat(z * .7f - d * .45f); if (i) t *= .75f; if (fabsf(fabsf(v - (i ? .3f : .7f)) - .05f) < px) t = .1f; } else if (fabsf(d) < 1.35f && d > 0) t -= .2f; } break; }
        case 14: { r = R_WALL; float f = fract(u * 4), z = sinf(f * 3.1416f); h = z; t = .2f + .5f * sat(z * .8f + (.5f - f) * .6f); if (f < px * 5 || f > 1 - px * 5) t = .12f; float hh; t += .2f * (material(B, u, v, px, s0, hh, true) - .5f); break; }
        case 15: { M(B, R_WALL, 31); float d = .25f + .4f * pfbm(u, 0.31f, 6, 2, s0 + 4) + .15f * pnoise(u, .7f, 16, s0); Vor p = pvor(u, v, 8, s0 + 6, .9f); if (v < d + .08f - p.d1 * .22f) { r = R_CAP; t = .5f + p.dy * .5f + p.dx * .25f + .2f * (p.id - .5f); if (p.d1 > .55f) t = .12f; h = 1.5f - p.d1; } else if (v < d + .12f) t -= .2f; break; }
        case 16: { r = R_METAL; t = .5f; static const float b[6] = { 0, .1f, .3f, .5f, .62f, .8f }; static const int rr[6] = { R_METAL, R_ACCENT, R_WALL, R_METAL, R_GROUND, R_METAL }; for (int i = 0; i < 6; i++) bevelBand(b[i], i < 5 ? b[i + 1] : 1.01f, rr[i], i == 1 ? .5f : .45f + .05f * i); if (v > .32f && v < .48f && fabsf(fract(u * 8) - .5f) < .2f && fabsf(v - .4f) < .035f) { t = .1f; h = .2f; } if (v > .64f && v < .78f && fract(u * 4 + v * 4) < .5f) t += .14f; break; }
        case 17: { bool metal = B == "panel" || B == "tech" || B == "hex" || B == "corrugated" || B == "pipe" || th.matA == "panel"; float a = std::max(fabsf(u - .5f) / .5f, (1 - v) > .93f ? 1.f : 0.f); r = R_METAL; t = .4f; h = 1.4f; if (a < .86f) { float hh; t = metal ? .42f : material("plank", v, u, px, s0, hh, true) * .9f; r = metal ? R_METAL : R_WOOD; h = .6f; for (int i = 0; i < 2; i++) { float cy = i ? .74f : .32f; float q = std::max(fabsf(u - .5f) / .3f, fabsf(v - cy) / .15f); if (q < 1) { t += q > .85f ? (u + v < .5f + cy ? -.25f : .25f) : -.06f; h = q > .85f ? .5f : .3f; } } if (metal && fabsf(v - .53f) < .025f) { r = R_ACCENT; t = .7f; em = .6f; } } else if (fabsf(a - .86f) < .04f) t = .08f; else if (u < .5f) t = .62f; if (a < .8f && (u - .82f) * (u - .82f) + (v - .55f) * (v - .55f) < .0022f) { r = R_GOLD; t = u + v < 1.36f ? .95f : .4f; h = 1.7f; } break; }
        case 18: { float hh; float e = std::min(std::min(u, v), std::min(1 - u, 1 - v)); float d = std::min(fabsf(u - v), 1.f); bool fr = e < .13f, dg = d < .1f; r = R_WOOD; if (fr) { bool hz = std::min(v, 1 - v) < std::min(u, 1 - u); t = hz ? material("plank", u, v * .25f + .06f, px, s0 + 2, hh, true) : material("plank", v, u * .25f + .06f, px, s0 + 2, hh, true); t = .5f + (t - .5f) * .5f + (u + v < 1 ? .14f : -.12f); h = 1.4f; if (e < px) t = .12f; } else if (dg) { t = .55f + (d > .08f ? -.3f : 0); h = 1.1f; } else { t = material("plank", v, u, px, s0, hh, true) * .75f; h = .4f; if (e < .16f || d < .13f) t -= .2f; } float cx = std::min(u, 1 - u) - .065f, cy = std::min(v, 1 - v) - .065f; if (cx * cx + cy * cy < .0007f) { r = R_METAL; t = cx + cy < 0 ? .9f : .35f; h = 1.8f; } break; }
        case 19: { r = R_ACCENT; h = .5f; t = .42f + .1f * sinf(u * 6.2832f); for (float c : { .06f, .36f, .66f, .95f }) { float d = fabsf(v - c); if (d < .035f) { t += v < c ? .22f : -.2f; h = 1; } } if (v > .42f && v < .6f && u > .2f && u < .8f) { r = 50; t = .7f; if (fabsf(u - .5f) < .5f * (v - .43f) && v > .45f && v < .57f) { r = R_LINE; t = 0; } } break; }
        case 20: M("panel", R_METAL, 9, 1); break;
        case 21: { M(B, R_WALL, 31); if (u > .14f && u < .86f && v > .08f && v < .92f) { float a = (u - .14f) / .72f, b = (v - .08f) / .84f; r = 50; t = .62f; h = 1; if (b < .58f && b > .06f && a > .07f && a < .93f) { float dx = a - .5f, dy = b - .34f, q = sqrtf(dx * dx + dy * dy); r = R_ACCENT; t = q < .2f ? .85f : .3f + .25f * (fract(atan2f(dy, dx) * 12 / 6.2832f) < .5f); if (q < .2f) { int gx = (int)(fabsf(dx) * 22), gy = (int)((dy + .2f) * 11); if (rnd(gx, gy, s0) > .5f && q < .16f) t = .1f; } } else if (b > .64f && b < .9f) { int ln = (int)((b - .64f) * 12); float f = fract((b - .64f) * 12); if (f > .3f && a > .1f && a < .9f - .2f * rnd(ln, 3, s0) && rnd((int)(a * 16), ln, s0) > .2f) t = .12f; } } else if (u > .1f && u < .9f && v > .05f && v < .96f) t -= .12f; break; }
        case 22: { float a = std::min(fabsf(fract((u + v) * 5) - .5f), fabsf(fract((u - v) * 5) - .5f)); r = 0; h = 0; if (a < .11f) { r = R_METAL; t = a < .05f ? .7f : .35f; h = 1; } if (v < .06f || (v > .94f)) { r = R_METAL; t = v < .03f || (v > .94f && v < .97f) ? .8f : .35f; h = 1.4f; } break; }
        case 23: { bool k = fract(u * 2 + v * 2) < .5f; r = k ? R_GOLD : R_LINE; t = k ? .55f : .1f; h = .8f; float n = pfbm(u, v, 6, 3, s0); if (n > .62f) { r = R_METAL; t = .4f; h = .6f; } break; }
        case 24: case 26: { float n = pfbm(u, v, 5, 4, s0 + 8); Vor p = pvor(u, v, 10, s0 + 3, 1.f); r = R_CAP; t = .45f + (n - .5f) * .7f + p.dy * .25f + (p.id > .8f ? .14f : 0); h = n; if (id == 26) { float e = .5f + .28f * (pfbm(u, .2f, 4, 3, s0 + 1) - .5f) + .1f * (p.d1 - .5f); if (v > e) { M("dirt", R_GROUND, 6); if (v < e + .05f) t -= .25f; } else { h += 1; if (v > e - .03f) t += .15f; } } break; }
        case 25: M("dirt", R_GROUND, 6); break;
        case 27: case 28: { float a = id == 28 ? .5f : 0; float w = sinf((v + a) * 6.2832f) * .05f, z = cosf((u + a) * 6.2832f) * .05f; Vor p = pvor(u + w, v + z, 3, s0, .8f); float e = p.d2 - p.d1; r = R_LIQUID; t = .34f + .16f * pfbm(u + w, v, 3, 2, s0) + .55f * powf(sat(1 - e * 2.6f), 3); h = .4f + .3f * e; em = luma(th.col[4]) > .3f && th.col[4].r > th.col[4].b * 1.8f ? .9f : 0.f; break; }
        case 29: { r = 0; h = 0; for (int i = 0; i < 22; i++) { float cx = rnd(i, 1, s0) * .7f + .15f, a = (rnd(i, 2, s0) - .5f) * 1.6f, L = .5f + .45f * rnd(i, 3, s0); float q = (1 - v) / L; if (q > 1) continue; float mx = cx + a * q * q * .32f, w = .055f * (1 - q) * (.4f + q * 2) + .006f; if (fabsf(u - mx) < w) { r = R_LEAF; t = .25f + .5f * q + (u < mx ? .15f : -.05f) - .1f * rnd(i, 4, s0); h = (float)i / 22; } } break; }
        case 30: { float a = std::max(fabsf(u - .5f), fabsf(v - .5f)); r = R_METAL; t = a > .47f ? .2f : .6f; h = 1; if (a < .4f) { r = R_ACCENT; h = .6f; em = 1; float g = fabsf(fract(v * 3) - .5f); t = .98f - g * .5f; if (g > .46f) t = .3f; } break; }
        case 31: { r = 0; float dx = u - .5f, dy = v - .5f, q = sqrtf(dx * dx + dy * dy), an = atan2f(dy, dx); float rr = .22f + .2f * pfbm(fract(an / 6.2832f + .5f), .5f, 7, 3, s0); if (q < rr) { r = th.con == PSX || th.con == PS2 || th.con == PS3 ? R_LINE : R_ACCENT; if (th.con == PSX) r = R_LIQUID; t = .25f + .25f * (q / rr); } for (int i = 0; i < 14 && !r; i++) { float a = i * .449f + rnd(i, 1, s0), d = .34f + .13f * rnd(i, 2, s0), k = .012f + .02f * rnd(i, 3, s0); if (powf(dx - cosf(a) * d, 2) + powf(dy - sinf(a) * d, 2) < k * k) { r = R_LINE; if (th.con == PSX) r = R_LIQUID; else if (!is2D(th.con) && (th.con == N64 || th.con == DC || th.con == WII || th.con == PS1 || th.con == SAT || th.con == GCN || modern(th.con))) r = R_ACCENT; t = .35f; } } break; }
        }
        int i = y * R + x; T.r[i] = (u8)r; T.t[i] = t; T.h[i] = h; T.em[i] = em;
    }
}

static C3 material3Dcolor(const Theme& th, const TexStyle& st, int r, float t) {
    C3 b = r == 50 ? hexc(th.con == PSX ? 0xb0a888 : 0xe4e0d8) : r == R_LINE ? hexc(0x18161a) : rampBase(th, r);
    if (r == R_GOLD && (th.con == XBX || (pbr(th.con) && th.con != SW2) || th.con == PS2 || th.con == PS3 || th.con == PSX)) b = hexc(0xb08c30);
    if (r == R_WOOD && (th.con == PSX || th.con == PS3)) b = mix3(b, hexc(0x54402c), .55f);
    if (r == R_WOOD && th.con == WII) b = mix3(b, hexc(0xe8c08c), .6f);
    if (r == R_METAL && th.con == WII) b = mix3(b, hexc(0xf0f4f8), .6f);
    C3 c = smoothRamp(b, sat(t), st.contrast, st.shift);
    if (th.con == WII) c = mix3(c, b, .25f);
    return c;
}

static void reduceColors(Img& im, int x0, int y0, int R, int K, float dith, int bits) {
    // k-means palette per texture, then ordered dither into it, colours held to 15 bit
    vector<C3> px; vector<int> pos; for (int y = 0; y < R; y++) for (int x = 0; x < R; x++) { u32 c = im.get(x0 + x, y0 + y); if (c >> 24) { px.push_back(unpack(c)); pos.push_back(y * R + x); } }
    if (px.empty()) return; auto s = px; std::sort(s.begin(), s.end(), [](C3 a, C3 b) { return luma(a) < luma(b); });
    vector<C3> p(K); for (int i = 0; i < K; i++) p[i] = s[(size_t)((i + .5f) / K * s.size())];
    auto near = [&](C3 c) { int b = 0; float bd = 1e9f; for (int i = 0; i < K; i++) { float a = c.r - p[i].r, g = c.g - p[i].g, d = c.b - p[i].b, q = a * a + g * g * 1.5f + d * d; if (q < bd) { bd = q; b = i; } } return b; };
    size_t step = std::max<size_t>(1, px.size() / 2048);
    for (int it = 0; it < 8; it++) { vector<C3> a(K, C3{ 0,0,0 }); vector<int> n(K); for (size_t i = 0; i < px.size(); i += step) { int b = near(px[i]); a[b] = a[b] + px[i]; n[b]++; } for (int i = 0; i < K; i++) if (n[i]) p[i] = a[i] * (1.f / n[i]); else p[i] = px[(i * 7919u) % px.size()]; }
    float m = (float)((1 << bits) - 1); for (auto& c : p) c = { floorf(c.r * m + .5f) / m, floorf(c.g * m + .5f) / m, floorf(c.b * m + .5f) / m };
    for (size_t i = 0; i < px.size(); i++) { int x = pos[i] % R, y = pos[i] / R; float d = bayer(x, y) * dith; im.at(x0 + x, y0 + y) = pack(p[near({ px[i].r + d, px[i].g + d, px[i].b + d })]); }
}

// The 256 colors a DOS game loads for a level: 20 steps, black to pale, of each of the theme's 11 materials, and 36 grays.
// Distance darkens a color by walking down its row, so textures and rooms never leave this set.
struct DosPal {
    vector<u32> p; vector<int> lut;
    DosPal(const Theme& th) : lut(32768, -1) { static const int rs[11] = { R_GROUND, R_CAP, R_WALL, R_ACCENT, R_LIQUID, R_SKY, R_WOOD, R_METAL, R_GOLD, R_LEAF, 50 }; for (int r : rs) { C3 b = r == 50 ? hexc(0xe4e0d8) : rampBase(th, r); for (int i = 0; i < 20; i++) { float k = i / 19.f; p.push_back(levels(k < .62f ? b * (k / .62f) : mix3(b, C3{ 1,1,.92f }, (k - .62f) / .38f * .62f), 63)); } } for (int i = 0; i < 36; i++) { float k = i / 35.f; p.push_back(levels({ k,k,k }, 63)); } }
    u32 get(C3 c) { auto k5 = [](float f) { return (int)(sat(f) * 31 + .5f); }; int k = k5(c.r) << 10 | k5(c.g) << 5 | k5(c.b); if (lut[k] < 0) { C3 t{ (k >> 10) / 31.f, ((k >> 5) & 31) / 31.f, (k & 31) / 31.f }; float bd = 1e9f; for (int i = 0; i < (int)p.size(); i++) { float d = pcDist(t, p[i]); if (d < bd) { bd = d; lut[k] = i; } } } return p[lut[k]]; }
};

static TexSet tileset3D(const Theme& th) {
    TexStyle st = texStyle(th.con); int R = st.size; TexSet s; s.size = R; bool ps3 = hasMaps(th.con);
    s.albedo = Img(R * 8, R * 4); s.em.assign((size_t)R * 8 * R * 4, 0); if (ps3) { s.normal = Img(R * 8, R * 4); s.gloss = Img(R * 8, R * 4); }
    int ss = th.con == N64 ? 2 : 1;                          // N64 textures are drawn larger and shrunk, for soft shapes
    pfor(32, [&](int id) {
        Tile T(R * ss); TexStyle s2 = st; s2.size = R * ss; tex3D(T, th, id, s2); int n = T.R, ox = (id % 8) * R, oy = (id / 8) * R; bool cut = id == 22 || id == 29 || id == 31;
        vector<C3> col(n * n); vector<float> nx(n * n), ny(n * n);
        float hs = n / 64.f;
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            int i = y * n + x; auto H = [&](int a, int b) { return T.h[imod(b, n) * n + imod(a, n)]; };
            float u = (x + .5f) / n, v = (y + .5f) / n; int k = std::max(1, n / 128);
            float dx = (H(x + k, y) - H(x - k, y)) * hs, dy = (H(x, y + k) - H(x, y - k)) * hs; nx[i] = -dx; ny[i] = -dy;
            float t = T.t[i]; if (T.em[i] < .5f) {
                float fine = pfbm(u, v, 8, n >= 128 ? 4 : 3, th.seed + id) - .5f; t += fine * st.detail * .9f;
                t += clampf(-dx * .6f - dy * .8f, -1, 1) * st.light;
                float g = pfbm(u, v, 2, 4, th.seed + 200 + id); t -= sat(g - .42f) * st.grime * .9f;
                if (id >= 8 && id <= 15 && st.grime > .3f) t -= st.grime * .16f * sstep(.35f, .65f, pnoise(u, .5f, 10, th.seed + 3)) * (1 - v * .3f);   // streaks
            }
            int r = T.r[i]; C3 c = material3Dcolor(th, st, r ? r : R_LINE, t);
            if (th.con == PSX && T.em[i] < .5f) { float g = pfbm(u, v, 3, 3, th.seed + 300 + id); c = mix3(c, C3{ .19f, .11f, .055f }, sat(g - .45f) * 1.3f); }
            if (th.con == PS2) c = mix3(c, c * C3{ 1.04f, 1.f, .9f }, .7f);
            if (th.con == PS3 && T.em[i] < .5f) c = satur(c, .92f);
            if (th.con == DC || th.con == GCN || th.con == NSW || th.con == SW2) c = satur(c, 1.12f);
            col[i] = c;
        }
        for (int y = 0; y < R; y++) for (int x = 0; x < R; x++) {
            C3 c{ 0,0,0 }; float a = 0, em = 0; for (int j = 0; j < ss; j++) for (int i = 0; i < ss; i++) { int k = (y * ss + j) * n + x * ss + i; float w = T.r[k] || !cut ? 1.f : 0.f; c = c + col[k] * w; a += w; em += T.em[k]; }
            if (a > 0) c = c * (1 / a); a /= ss * ss; em /= ss * ss; bool on = !cut || a >= .5f;
            if (th.con == N64) { float d = bayer(x, y) / 31; auto q = [&](float v) { return floorf(sat(v + d * .5f) * 31 + .5f) / 31; }; c = { q(c.r), q(c.g), q(c.b) }; }
            s.albedo.at(ox + x, oy + y) = on ? pack(c) : 0; s.em[(size_t)(oy + y) * R * 8 + ox + x] = em;
            if (ps3) {
                int k = y * n + x; float fx = nx[k] * 1.1f, fy = ny[k] * 1.1f, l = 1 / sqrtf(fx * fx + fy * fy + 1); auto q = [](float v) { return floorf(v * 63 + .5f) / 63; };
                s.normal.at(ox + x, oy + y) = pack({ q(fx * l * .5f + .5f), q(-fy * l * .5f + .5f), q(l * .5f + .5f) });
                if (pbr(th.con)) {                               // red: how open to light, green: roughness, blue: metal or not
                    auto in = [&](const string& m, std::initializer_list<const char*> l) { for (auto q : l) if (m == q) return true; return false; };
                    int r = T.r[k], rad = std::max(1, n / 40); float avg = 0; for (int a = 0; a < 8; a++) { static const int dx[8] = { 1,1,0,-1,-1,-1,0,1 }, dy[8] = { 0,1,1,1,0,-1,-1,-1 }; avg += T.h[imod(y + dy[a] * rad, n) * n + imod(x + dx[a] * rad, n)] / 8; }
                    const string& m = r == R_GROUND ? th.matA : th.matB; bool body = r == R_GROUND || r == R_WALL, metal = r == R_METAL || r == R_GOLD || (body && in(m, { "panel","girder","corrugated","pipe" })), slick = body && in(m, { "tile","ice","crystal","tech","hex","grid","candy" });
                    float g = metal ? .66f : r == R_LIQUID ? 1.f : slick ? .62f : r == R_ACCENT ? .5f : r == R_WOOD ? .32f : r == R_CAP || r == R_LEAF ? .14f : .24f; g *= .7f + .5f * sat(T.t[k]); auto q31 = [](float v) { return floorf(sat(v) * 31 + .5f) / 31; };
                    s.gloss.at(ox + x, oy + y) = pack({ q31(1 - .75f * sat((avg - T.h[k]) * 1.1f)), q31(1 - g), metal ? 1.f : 0.f }); continue;
                }
                int r = T.r[k]; float g = r == R_METAL || r == R_GOLD ? .62f : r == R_LIQUID ? .95f : r == R_WOOD ? .3f : r == R_CAP || r == R_LEAF ? .14f : .22f; g *= .6f + .7f * T.t[k]; g = floorf(sat(g) * 31 + .5f) / 31; s.gloss.at(ox + x, oy + y) = pack({ g,g,g });
            }
        }
        if (st.colors == 16) reduceColors(s.albedo, ox, oy, R, 16, th.con == PSX ? .05f : .075f, 5);
    });
    if (th.con == PCD) { DosPal d(th); for (u32& c : s.albedo.p) if (c >> 24) c = d.get(unpack(c)); }
    return s;
}

// ---------------------------------------------------------------- a room rendered with the set, the way the console would show it
struct V3 { float x, y, z; };
struct RayHit { float t, u, v; int id; V3 n, tu, tv; };
struct Surf { C3 c, base; V3 p, n; float em, gl, metal; };
static float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
struct RoomCam { float x = .35f, y = 1.65f, z = .1f, yaw = -.05f, pitch = -.07f; };
static Img scene3D(const Theme& th, const TexSet& s, const RoomCam& cam = RoomCam(), int div = 1) {
    int W = 320, H = 240; if (th.con == PS2) { W = 512; H = 448; } if (th.con == DC || th.con == WII || th.con == GCN || th.con == XBX || th.con == PCW) { W = 640; H = 480; } if (wide(th.con)) { W = 1280; H = 720; } W /= div; H /= div;
    Img im(W, H); vector<C3> hdr((size_t)W * H); int R = s.size, SW = R * 8; bool nearest = crisp(th.con), lofi = clut16(th.con) || th.con == N64;
    struct Box { V3 a, b; int side, top; bool cut; };
    vector<Box> bx = {
        { { -1.6f,0,5.2f },{ -.6f,1,6.2f },18,18,false }, { { -1.4f,1,5.4f },{ -.7f,1.7f,6.1f },18,18,false }, { { -2.55f,0,3.7f },{ -1.65f,.9f,4.6f },18,18,false },
        { { 1.75f,0,7.2f },{ 2.45f,1,7.9f },19,20,false }, { { 1.95f,0,3.6f },{ 2.6f,1,4.25f },19,20,false },
        { { -3,0,2.7f },{ -2.5f,4,3.3f },14,14,false }, { { 2.5f,0,2.7f },{ 3,4,3.3f },14,14,false }, { { -3,0,6.7f },{ -2.5f,4,7.3f },14,14,false }, { { 2.5f,0,5.7f },{ 3,4,6.3f },14,14,false }, { { -3,0,10.7f },{ -2.5f,4,11.3f },14,14,false }, { { 2.5f,0,9.7f },{ 3,4,10.3f },14,14,false },
        { { -3,3.6f,2.7f },{ 3,4,3.3f },16,16,false }, { { -3,3.6f,8.7f },{ 3,4,9.3f },16,16,false },
        { { 2.98f,0,8 },{ 2.99f,1,9 },29,29,true }, { { -1.2f,0,8.0f },{ .8f,1,8.02f },22,22,true } };
    V3 eye{ cam.x, cam.y, cam.z }; float yaw = cam.yaw, pitch = cam.pitch, fov = .82f;
    auto texel = [&](int id, int tx, int ty) { tx = imod(tx, R); ty = imod(ty, R); return std::make_pair((id % 8) * R + tx, (id / 8) * R + ty); };
    auto sample = [&](const Img& t, int id, float u, float v, float& alpha) {
        u = fract(u) * R; v = fract(v) * R;
        if (nearest) { auto p = texel(id, (int)u, (int)v); u32 c = t.get(p.first, p.second); alpha = (float)(c >> 24) / 255; return unpack(c); }
        u -= .5f; v -= .5f; int x = (int)floorf(u), y = (int)floorf(v); float fx = u - x, fy = v - y; auto g = [&](int a, int b) { auto p = texel(id, x + a, y + b); u32 c = t.get(p.first, p.second); return std::make_pair(unpack(c), (float)(c >> 24) / 255); };
        auto a = g(0, 0), b = g(1, 0), c = g(0, 1), d = g(1, 1); alpha = mixf(mixf(a.second, b.second, fx), mixf(c.second, d.second, fx), fy);
        if (th.con == N64) { if (fx + fy < 1) return a.first + (b.first + a.first * -1) * fx + (c.first + a.first * -1) * fy; return d.first + (c.first + d.first * -1) * (1 - fx) + (b.first + d.first * -1) * (1 - fy); }
        return mix3(mix3(a.first, b.first, fx), mix3(c.first, d.first, fx), fy);
    };
    C3 acc = th.col[3], sky = th.col[5]; float dark = th.con == PSX ? .95f : th.con == PS3 ? .8f : th.con == XBX ? .7f : th.con == PS4 ? .62f : th.con == XB1 ? .72f : th.con == PS5 ? .66f : th.con == XSX ? .42f : th.con == SW2 ? .95f : th.con == NSW ? 1.15f : th.con == PCW ? .5f : th.con == PCU ? .6f : 1.f; C3 amb = mix3(C3{ .42f,.42f,.46f }, sky, .3f) * (th.con == WII ? 1.2f : th.con == N64 || th.con == DC || th.con == SAT || th.con == GCN ? 1.25f : dark);
    vector<V3> lamps = { { .5f, 3.7f, 4.5f }, { .5f, 3.7f, 8.5f }, { .5f, 3.7f, 1.5f } }; C3 lc = mix3(C3{ 1,.95f,.85f }, acc, th.con == PCW ? .5f : .28f) * (th.con == PSX ? 1.5f : th.con == PCW ? 1.9f : th.con == WII ? .6f : 1.1f);
    float fogD = th.con == PCD ? 0.f : th.con == PCW ? .03f : th.con == PSX ? .085f : th.con == N64 ? .045f : th.con == PS1 ? .05f : th.con == PS3 ? .045f : th.con == PS2 ? .04f : th.con == SAT ? .035f : th.con == XBX ? .03f : .015f; C3 fog = th.con == PSX ? mix3(sky, C3{ .1f,.1f,.09f }, .3f) : mix3(sky, amb, .3f) * .8f;
    bool mod = modern(th.con), pb = pbr(th.con), rt = raytraced(th.con);
    auto trace = [&](V3 eye, V3 d) {
        float best = 1e9f, u = 0, v = 0; int id = 0; V3 n{ 0,1,0 }, tu{ 1,0,0 }, tv{ 0,0,1 };
        auto hit = [&](float t, int tex, float a, float b, V3 nn, V3 uu, V3 vv) { if (t > 0 && t < best) { best = t; id = tex; u = a; v = b; n = nn; tu = uu; tv = vv; } };
        { float t = -eye.y / d.y; if (t > 0) { float X = eye.x + d.x * t, Z = eye.z + d.z * t; int cx = (int)floorf(X), cz = (int)floorf(Z); int tex = cx == -3 ? 24 : cx == -2 ? 26 : cx == 0 ? 2 : cx == 2 && cz > 3 && cz < 7 ? 27 : rnd(cx, cz, 4) > .75f ? 1 : 0; if (cz == 6 && cx == 0) tex = 5; if (cz == 9) tex = 23; float a = X, b = -Z; if (tex == 26) { a = Z; b = fract(X); } hit(t, tex, a, b, { 0,1,0 }, { 1,0,0 }, { 0,0,-1 }); } }
        { float t = (4 - eye.y) / d.y; if (t > 0) { float X = eye.x + d.x * t, Z = eye.z + d.z * t; int cx = (int)floorf(X), cz = (int)floorf(Z); hit(t, cx == 0 && (cz % 4 == 0) ? 7 : 6, X, Z, { 0,-1,0 }, { 1,0,0 }, { 0,0,1 }); } }
        for (int sd = -1; sd <= 1; sd += 2) { float t = (sd * 3 - eye.x) / d.x; if (t > 0) { float Y = eye.y + d.y * t, Z = eye.z + d.z * t; int cy = (int)floorf(Y), cz = (int)floorf(Z); int tex = cy <= 0 ? 10 : cy >= 3 ? 11 : 8; if (cy == 2 && cz % 4 == 1) tex = 12; if (cy == 1 && cz % 4 == 1 && sd < 0) tex = 21; if (sd > 0 && cy < 3 && cy > 0 && cz % 4 == 0) tex = 13; if (cy == 2 && cz % 4 == 0 && sd < 0) tex = 15; if (cy == 1 && cz % 4 == 3) tex = 9; hit(t, tex, sd > 0 ? -Z : Z, -Y, { (float)-sd,0,0 }, { 0,0,(float)-sd }, { 0,-1,0 }); } }
        { float t = (12 - eye.z) / d.z; if (t > 0) { float X = eye.x + d.x * t, Y = eye.y + d.y * t; int cx = (int)floorf(X), cy = (int)floorf(Y); int tex = cy <= 0 ? 10 : cy >= 3 ? 11 : 8; float a = X, b = -Y; if (X > -1 && X < 1 && Y < 2.5f) { tex = 17; a = (X + 1) / 2; b = 1 - Y / 2.5f; b = clampf(b, 0, .999f); } else if (cy == 1 && (cx == -2 || cx == 1)) tex = 30; else if (cy == 2 && (cx == -3 || cx == 2)) tex = 15; hit(t, tex, a, b, { 0,0,-1 }, { 1,0,0 }, { 0,-1,0 }); } }
        if (d.z < 0) { float t = (-.6f - eye.z) / d.z, X = eye.x + d.x * t, Y = eye.y + d.y * t; int cy = (int)floorf(Y); hit(t, cy <= 0 ? 10 : cy >= 3 ? 11 : 8, -X, -Y, { 0,0,1 }, { -1,0,0 }, { 0,-1,0 }); }      // the wall behind the start
        for (auto& b : bx) {
            float t0 = -1e9f, t1 = 1e9f; int ax = 0; float o[3] = { eye.x,eye.y,eye.z }, dd[3] = { d.x,d.y,d.z }, lo[3] = { b.a.x,b.a.y,b.a.z }, hi[3] = { b.b.x,b.b.y,b.b.z };
            for (int k = 0; k < 3; k++) { float i = 1 / (dd[k] == 0 ? 1e-6f : dd[k]), a = (lo[k] - o[k]) * i, c = (hi[k] - o[k]) * i; if (a > c) std::swap(a, c); if (a > t0) { t0 = a; ax = k; } t1 = std::min(t1, c); }
            if (t0 > t1 || t0 <= 0 || t0 >= best) continue; V3 p{ eye.x + d.x * t0, eye.y + d.y * t0, eye.z + d.z * t0 }; float a, c; V3 nn, uu, vv; float sz = b.side == 18 || b.side == 19 ? 1 / (b.b.x - b.a.x) : 1;
            if (ax == 0) { a = p.z - b.a.z; c = b.b.y - p.y; nn = { d.x > 0 ? -1.f : 1.f,0,0 }; uu = { 0,0,1 }; vv = { 0,-1,0 }; } else if (ax == 1) { a = p.x - b.a.x; c = p.z - b.a.z; nn = { 0,d.y > 0 ? -1.f : 1.f,0 }; uu = { 1,0,0 }; vv = { 0,0,1 }; } else { a = p.x - b.a.x; c = b.b.y - p.y; nn = { 0,0,d.z > 0 ? -1.f : 1.f }; uu = { 1,0,0 }; vv = { 0,-1,0 }; }
            a *= sz; c *= sz; if (b.side == 14) a *= 2; if (b.side == 16) c /= .4f; if (b.side == 19 && ax != 1) c = (b.b.y - p.y);
            if (b.cut) { float al; sample(s.albedo, b.side, a, clampf(c, .001f, .999f), al); if (al < .5f) continue; }
            hit(t0, ax == 1 ? b.top : b.side, a, b.cut ? clampf(c, .001f, .999f) : c, nn, uu, vv);
        }
        return RayHit{ best, u, v, id, n, tu, tv };
    };
    // is there anything solid between two points? The room itself is convex, so only the boxes can be in the way
    auto blocked = [&](V3 p, V3 q) {
        float o[3] = { p.x,p.y,p.z }, e[3] = { q.x - p.x,q.y - p.y,q.z - p.z };
        for (auto& b : bx) { if (b.cut) continue; float t0 = 0, t1 = 1, lo[3] = { b.a.x,b.a.y,b.a.z }, hi[3] = { b.b.x,b.b.y,b.b.z }; for (int k = 0; k < 3; k++) { float i = 1 / (fabsf(e[k]) < 1e-6f ? 1e-6f : e[k]), a = (lo[k] - o[k]) * i, c = (hi[k] - o[k]) * i; if (a > c) std::swap(a, c); t0 = std::max(t0, a); t1 = std::min(t1, c); } if (t0 < t1) return true; }
        return false;
    };
    // Windows 98 light maps: shadows worked out on a quarter-meter grid laid over each surface, then smoothed between its points
    auto mapped = [&](V3 p, V3 n, V3 l) {
        const float g = .25f; bool nx = fabsf(n.x) > .5f, ny = fabsf(n.y) > .5f; float a = (nx ? p.z : p.x) / g, b = (ny ? p.z : p.y) / g, a0 = floorf(a), b0 = floorf(b), v = 0; l.y = 3.55f;
        for (int k = 0; k < 4; k++) { float A = a0 + (k & 1), B = b0 + (k >> 1), w = (1 - fabsf(a - A)) * (1 - fabsf(b - B)); V3 q = nx ? V3{ p.x, B * g, A * g } : ny ? V3{ A * g, p.y, B * g } : V3{ A * g, B * g, p.z }; q = { q.x + n.x * .03f, q.y + n.y * .03f, q.z + n.z * .03f }; if (!blocked(q, l)) v += w; }
        return v;
    };
    // Gaming PC: light that has bounced, stored for six directions at points a meter apart through the room
    const int GX = 7, GY = 5, GZ = 13; vector<C3> probe; auto bounced = [&](V3 p, V3 n) {
        float x = clampf(p.x + 3, 0, 5.999f), y = clampf(p.y, 0, 3.999f), z = clampf(p.z, 0, 11.999f); int X = (int)x, Y = (int)y, Z = (int)z; x -= X; y -= Y; z -= Z; C3 r{ 0,0,0 }; float nn[3] = { n.x,n.y,n.z };
        for (int k = 0; k < 8; k++) { float w = (k & 1 ? x : 1 - x) * (k & 2 ? y : 1 - y) * (k & 4 ? z : 1 - z); const C3* q = &probe[(size_t)(((Z + (k >> 2)) * GY + Y + ((k >> 1) & 1)) * GX + X + (k & 1)) * 6]; for (int j = 0; j < 3; j++) r = r + q[j * 2 + (nn[j] < 0)] * (w * nn[j] * nn[j]); } return r;
    };
    auto shade = [&](V3 eye, V3 d, const RayHit& rh, int sx, int sy) {
        float best = rh.t, u = rh.u, v = rh.v; int id = rh.id; V3 n = rh.n, tu = rh.tu, tv = rh.tv;
        V3 p{ eye.x + d.x * best, eye.y + d.y * best, eye.z + d.z * best }; float al; C3 c = sample(s.albedo, id, u, v, al); float spec = 0;
        auto tp = texel(id, (int)(fract(u) * R), (int)(fract(v) * R)); float em = s.em[(size_t)tp.second * SW + tp.first];
        if (th.con == PCD) {                                       // no lamps: each strip of floor has one brightness, and everything fades with distance in 16 steps
            float l = 1.15f; if (em < .5f) { float cz = floorf(p.z) + .5f, near1 = 9; for (auto& q : lamps) near1 = std::min(near1, fabsf(cz - q.z)); l = near1 < .9f ? 1.12f : near1 < 1.6f ? .88f : .7f; if (fabsf(n.x) > .5f) l -= .09f; if (n.y < -.5f) l *= .85f; l = floorf(clampf(l - best * .05f, .06f, 1.15f) * 16 + .5f) / 16; }
            c = c * l; return Surf{ c, c, p, n, em, 0, 0 };
        }
        if (hasMaps(th.con)) { float q; C3 nm = sample(s.normal, id, u, v, q); float a = nm.r * 2 - 1, b = -(nm.g * 2 - 1); V3 m{ n.x + tu.x * a + tv.x * b, n.y + tu.y * a + tv.y * b, n.z + tu.z * a + tv.z * b }; float l = 1 / sqrtf(m.x * m.x + m.y * m.y + m.z * m.z); n = { m.x * l, m.y * l, m.z * l }; }
        V3 lp = p; if (lofi) { float g = .5f; lp = { roundf(p.x / g) * g * .5f + p.x * .5f, roundf(p.y / g) * g * .5f + p.y * .5f, p.z }; }
        float gl = .15f, metal = 0, open = 1; if (hasMaps(th.con)) { float q; C3 o = sample(s.gloss, id, u, v, q); gl = o.r; if (pb) { open = o.r; gl = 1 - o.g; metal = o.b; } }
        if (rt && rh.n.y > .5f && p.y < .01f && id != 24 && id != 27) {      // puddles on two of them, a polished floor on the third
            float w = th.con == SW2 ? .55f : sstep(th.con == XSX ? .44f : .52f, th.con == XSX ? .56f : .62f, pfbm(fract(p.x / 7), fract(p.z / 7), 4, 3, th.seed + 900)); gl = mixf(gl, .97f, w); if (th.con != SW2) c = c * (1 - .35f * w);
            n = { n.x * (1 - w * .93f), mixf(n.y, 1, w), n.z * (1 - w * .93f) }; float l = 1 / sqrtf(dot3(n, n)); n = { n.x * l, n.y * l, n.z * l };
        }
        C3 base = c;
        C3 L = th.con == PCU ? amb * .10f + (probe.empty() ? C3{ 0,0,0 } : bounced(p, n) * 1.1f) : amb * (.72f + .28f * n.y); int li = 0; for (auto& l : lamps) { V3 q{ l.x - lp.x, l.y - lp.y, l.z - lp.z }; li++;
            if (mod) {
                float r2 = dot3(q, q), r = sqrtf(r2), k = std::max(0.f, dot3(q, n) / r * .92f + .08f) * 3.f / (1 + r2 * .5f); if (k < .004f) continue; V3 from{ p.x + rh.n.x * .012f, p.y + rh.n.y * .012f, p.z + rh.n.z * .012f }; float vis = 0; int N = rt ? 3 : 1;
                for (int i = 0; i < N; i++) { V3 to = l; to.y = 3.55f; if (rt) { float a = (i + rnd(sx, sy, li)) * 6.2832f / N, e = .32f * sqrtf(rnd(sx, sy, li * 5 + i)); to.x += cosf(a) * e; to.z += sinf(a) * e; } if (!blocked(from, to)) vis += 1.f / N; }
                k *= vis; L = L + lc * k; if (pb) { V3 h{ q.x / r - d.x, q.y / r - d.y, q.z / r - d.z }; float nh = std::max(0.f, dot3(h, n) / sqrtf(dot3(h, h))); spec += vis * powf(nh, 6 + gl * gl * 220) * gl * (.8f + gl * 3) / (1 + r2 * .25f); } continue;
            } float r2 = q.x * q.x + q.y * q.y + q.z * q.z, r = sqrtf(r2), k = std::max(0.f, (q.x * n.x + q.y * n.y + q.z * n.z) / r * .85f + .15f) * 2.6f / (1 + r2 * .55f); if (th.con == PCW) k *= mapped(p, rh.n, l); L = L + lc * k; if (hasMaps(th.con) || th.con == DC || th.con == WII || th.con == GCN) { V3 h{ q.x / r - d.x, q.y / r - d.y, q.z / r - d.z }; float hl = 1 / sqrtf(h.x * h.x + h.y * h.y + h.z * h.z), nh = std::max(0.f, (h.x * n.x + h.y * n.y + h.z * n.z) * hl); spec += powf(nh, 8 + gl * 60) * gl * 3.2f / (1 + r2 * .3f); } }
        float ao = 1; auto occ = [&](float dist) { ao *= .62f + .38f * sat(dist / .7f); }; if (fabsf(n.x) < .5f) occ(3 - fabsf(p.x)); if (fabsf(n.y) < .5f) { occ(p.y); occ(4 - p.y); } if (fabsf(n.z) < .5f) occ(12 - p.z);
        if (fabsf(n.y) > .5f && p.y < .1f) for (auto& b : bx) if (!b.cut && b.a.y < .1f) { float dx = std::max(0.f, std::max(b.a.x - p.x, p.x - b.b.x)), dz = std::max(0.f, std::max(b.a.z - p.z, p.z - b.b.z)); ao *= .5f + .5f * sat(sqrtf(dx * dx + dz * dz) / .35f); }
        if (th.con == NSW) { float l = luma(L), x = l * 2.6f, q = (floorf(x) + sstep(0, .1f, fract(x))) / 2.6f; L = L * (std::min(1.f, q + .12f) / std::max(.01f, l)); ao = .55f + .45f * ao; }      // cel shading: light in steps
        c = c * mix3(L * (ao * open * (1 + .25f * metal)), C3{ 1.25f,1.25f,1.25f }, em) + mix3(C3{ 1,1,1 }, base * 1.6f, metal) * lc * spec;
        return Surf{ c, base, p, n, em, gl, metal };
    };
    if (th.con == PCU) for (int pass = 0; pass < 2; pass++) {              // two rounds, so light can turn two corners
        const int N = 64; vector<C3> next((size_t)GX * GY * GZ * 6); pfor(GX * GY * GZ, [&](int i) {
            V3 o{ clampf(i % GX - 3.f, -2.9f, 2.9f), clampf((float)(i / GX % GY), .1f, 3.9f), clampf((float)(i / GX / GY), .1f, 11.9f) }; float sum[6] = {}; C3* q = &next[(size_t)i * 6];
            for (int k = 0; k < N; k++) { float y = 1 - (k + .5f) * 2 / N, r = sqrtf(1 - y * y), a = k * 2.399963f + rnd(i, pass, 71) * 6.2832f; float dv[3] = { cosf(a) * r + 1e-5f, y, sinf(a) * r + 1e-5f }; V3 d{ dv[0],dv[1],dv[2] }; C3 c = shade(o, d, trace(o, d), i, k).c; c = { std::min(c.r, 2.5f), std::min(c.g, 2.5f), std::min(c.b, 2.5f) }; for (int j = 0; j < 3; j++) { int f = j * 2 + (dv[j] < 0); float w = fabsf(dv[j]); q[f] = q[f] + c * w; sum[f] += w; } }
            for (int f = 0; f < 6; f++) if (sum[f] > 0) q[f] = q[f] * (1 / sum[f]); }); probe = next;
    }
    bool seen[3] = {}; if (th.con == PCW) for (int i = 0; i < 3; i++) seen[i] = !blocked(eye, { lamps[i].x, 3.55f, lamps[i].z });
    vector<float> ink(th.con == NSW ? hdr.size() : 0); vector<u8> side(ink.size());
    pfor(H, [&](int py) { for (int px = 0; px < W; px++) {
        float sx = ((px + .5f) / W * 2 - 1) * fov * (wide(th.con) ? 1.3333f : 1.f) * 1.0f, sy = (1 - (py + .5f) / H * 2) * fov * .75f;
        V3 d{ sx, sy + pitch, 1 }; d = { d.x * cosf(yaw) + d.z * sinf(yaw), d.y, -d.x * sinf(yaw) + d.z * cosf(yaw) }; float dl = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z); d = { d.x / dl, d.y / dl, d.z / dl };
        RayHit rh = trace(eye, d); Surf q = shade(eye, d, rh, px, py); C3 c = q.c; float best = rh.t;
        if (pb && q.em < .5f) {
            float dn = dot3(d, q.n), f0 = q.metal > .5f ? .55f : .05f, am = std::min(.85f, (f0 + (1 - f0) * powf(sat(1 + dn), 5)) * sstep(.12f, .8f, q.gl) * (q.metal > .5f ? .8f : 2.4f));
            if (am > .012f) {
                V3 r{ d.x - 2 * dn * q.n.x, d.y - 2 * dn * q.n.y, d.z - 2 * dn * q.n.z }; C3 rc;
                if (rt) { float j = (1 - q.gl) * .22f; r = { r.x + (rnd(px, py, 41) - .5f) * j, r.y + (rnd(px, py, 42) - .5f) * j, r.z + (rnd(px, py, 43) - .5f) * j }; float s = dot3(r, rh.n); if (s < .02f) { r = { r.x + rh.n.x * (.02f - s), r.y + rh.n.y * (.02f - s), r.z + rh.n.z * (.02f - s) }; } float l = 1 / sqrtf(dot3(r, r)); r = { r.x * l, r.y * l, r.z * l };
                    V3 o{ q.p.x + rh.n.x * .012f, q.p.y + rh.n.y * .012f, q.p.z + rh.n.z * .012f }; rc = shade(o, r, trace(o, r), px, py).c; }
                else rc = mix3(amb * .45f, lc, sstep(.55f, .98f, r.y) * .8f);                    // the older two only guess at the room around them
                c = c * (1 - am) + rc * mix3(C3{ 1,1,1 }, q.base * 1.5f, q.metal) * am;
            }
        }
        float f = 1 - expf(-best * fogD); f *= 1 - q.em * .6f; c = mix3(c, fog, f);
        if (pb) { float den = th.con == XSX ? .030f : th.con == PS5 ? .022f : th.con == PS4 ? .018f : .008f; for (auto& l : lamps) { V3 a{ l.x - eye.x, l.y - .25f - eye.y, l.z - eye.z }; float m = dot3(a, d), h = sqrtf(std::max(.05f, dot3(a, a) - m * m)); c = c + lc * (den * (atanf((best - m) / h) + atanf(m / h)) / h); } }      // light hanging in the air
        for (int i = 0; i < 3; i++) if (seen[i]) { V3 a{ lamps[i].x - eye.x, 3.8f - eye.y, lamps[i].z - eye.z }; float m = dot3(a, d); if (m < .3f) continue; float h = sqrtf(std::max(0.f, dot3(a, a) - m * m)) / (.35f + .09f * m), k = std::max(0.f, 1 - h); c = c + mix3(lc, C3{ 1.6f,1.6f,1.6f }, k * k * .6f) * (k * k * .42f); }      // a flare sprite on every lamp in view
        if (ink.size()) { ink[(size_t)py * W + px] = best; side[(size_t)py * W + px] = (u8)(rh.n.x > .5f ? 1 : rh.n.x < -.5f ? 2 : rh.n.y > .5f ? 3 : rh.n.y < -.5f ? 4 : 5); }
        hdr[(size_t)py * W + px] = c;
    } });
    if (ink.size()) { int o = std::max(1, 2 / div); pfor(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x, a = (size_t)y * W + std::min(W - 1, x + o), b = (size_t)std::min(H - 1, y + o) * W + x; float z = ink[i]; auto e = [&](size_t j) { return side[i] != side[j] || fabsf(ink[j] - z) > .07f * z + .06f; }; if (e(a) || e(b)) hdr[i] = hdr[i] * .22f; } }); }
    if (pb || th.con == PS3 || th.con == WII || th.con == PS2 || th.con == XBX) { // bloom
        int r = W / 64; vector<C3> b(hdr.size()), t(hdr.size()); float th0 = th.con == WII ? .85f : .72f; for (size_t i = 0; i < b.size(); i++) { float l = std::max(0.f, luma(hdr[i]) - th0); b[i] = hdr[i] * (l / (luma(hdr[i]) + .001f)); }
        for (int pass = 0; pass < 2; pass++) { for (int y = 0; y < H; y++) { C3 a{ 0,0,0 }; for (int x = -r; x < W; x++) { if (x + r < W) a = a + b[y * W + x + r]; if (x - r - 1 >= 0) a = a + b[y * W + x - r - 1] * -1; if (x >= 0) t[y * W + x] = a * (1.f / (2 * r + 1)); } } for (int x = 0; x < W; x++) { C3 a{ 0,0,0 }; for (int y = -r; y < H; y++) { if (y + r < H) a = a + t[(y + r) * W + x]; if (y - r - 1 >= 0) a = a + t[(y - r - 1) * W + x] * -1; if (y >= 0) b[y * W + x] = a * (1.f / (2 * r + 1)); } } }
        for (size_t i = 0; i < b.size(); i++) hdr[i] = hdr[i] + b[i] * (th.con == PS3 ? 1.4f : pb ? .65f : .9f);
    }
    if (th.con == PCD) { DosPal dp(th); for (size_t i = 0; i < hdr.size(); i++) im.p[i] = dp.get(hdr[i]); return im; }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        C3 c = hdr[(size_t)y * W + x]; if (th.con == PCW) { float dd = bayer(x, y); auto q = [&](float v, float n) { return floorf(sat(v + dd / n) * n + .5f) / n; }; c = satur(c, 1.1f); im.at(x, y) = pack({ q(c.r, 31), q(c.g, 63), q(c.b, 31) }); continue; }      // 16-bit color, dithered by the 3D card
        auto tm = [&](float v) { return th.con == PS3 ? v * 1.35f / (1 + v * .55f) : v; }; c = { tm(c.r), tm(c.g), tm(c.b) };
        if (pb) {                                                // film curve, then each console's favorite color grade
            float gain = th.con == XSX ? 1.55f : 1.45f, k = th.con == XSX ? .55f : th.con == XB1 ? .45f : th.con == SW2 ? .15f : .3f; auto fm = [&](float v) { v = sat(v * gain / (1 + v * .52f)); return mixf(v, v * v * (3 - 2 * v), k); }; c = { fm(c.r), fm(c.g), fm(c.b) };
            float l = luma(c), dx = (x - W / 2.f) / W, dy = (y - H / 2.f) / H, vg = 1 - (dx * dx + dy * dy) * (th.con == SW2 ? .15f : .55f);
            if (th.con == PS4) c = c * mix3(C3{ .88f,1.02f,1.10f }, C3{ 1.07f,1.f,.90f }, sstep(.1f, .7f, l)); if (th.con == PS5) c = c * C3{ .98f,1.f,1.04f }; if (th.con == XSX || th.con == SW2 || th.con == XB1) c = satur(c, 1.12f); c = c * vg;
        }
        if (th.con == PSX) { float n = (rnd(x, y, 9) - .5f) * .05f, dx = (x - W / 2.f) / W, dy = (y - H / 2.f) / H; float vg = 1 - (dx * dx + dy * dy) * 1.1f; c = { c.r * vg + n, c.g * vg + n, c.b * vg + n }; }
        if (lofi) { float dd = bayer(x, y) / 31; auto q = [&](float v) { return floorf(sat(v + dd) * 31 + .5f) / 31; }; c = { q(c.r), q(c.g), q(c.b) }; }
        im.at(x, y) = pack(c);
    }
    return im;
}
