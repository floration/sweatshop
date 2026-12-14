// world.h - the scenery. A 2.5D side view: terrain layers sit at a depth Z behind the flight plane and shrink
// and move with real perspective as the camera zooms, so the horizon stays at eye level and mountains linger
// while the ground falls away. Five biomes follow the career along the road:
// Pretoria savanna -> Canada -> Silicon Valley -> Texas -> the Gulf. From orbit you see the Earth's curve.
#pragma once
#include "draw.h"
#include "data.h"

struct View {
    v2 cam; float scale, VW, VH, time; v2 shake;
    float D() const { return VH / scale * 1.2f; }
    float sL(float Z) const { float d = D(); return scale * d / (d + Z); }
    v2 toS(v2 w) const { return V2(VW * .5f + (w.x - cam.x) * scale + shake.x, VH * .5f - (w.y - cam.y) * scale + shake.y); }
    v2 toL(v2 w, float Z) const { float s = sL(Z), k = s / scale; return V2(VW * .5f + (w.x - cam.x) * s + shake.x * k, VH * .5f - (w.y - cam.y) * s + shake.y * k); }
    float lx(float sx, float Z) const { float s = sL(Z); return cam.x + (sx - VW * .5f - shake.x * s / scale) / s; }
};

static const float BEDGE[4] = { 250, 900, 3200, OCEAN_X };
static void biomeW(float x, float* w) {
    float t[4]; for (int i = 0; i < 4; i++) t[i] = smooth01((x - BEDGE[i]) / 160.0f + .5f);
    w[0] = 1 - t[0]; w[1] = t[0] - t[1]; w[2] = t[1] - t[2]; w[3] = t[2] - t[3]; w[4] = t[3];
}
static int biomeAt(float x) { int b = 0; for (int i = 0; i < 4; i++) if (x > BEDGE[i]) b = i + 1; return b; }
static const char* BIOME_NAME[5] = { "PRETORIA", "CANADA", "SILICON VALLEY", "TEXAS", "THE GULF" };

struct BPal { u32 c[6]; };   // far, mid, near, field, ground top, ground body
static const BPal BP[5] = {
    { { 0x9c8a96, 0xb39a62, 0x7f8a3e, 0xc6aa5c, 0xd6b25a, 0x8a6236 } },
    { { 0x7a8fb6, 0x3f6a5a, 0x2a5240, 0xdce6ef, 0xf2f6fa, 0x6a7a8a } },
    { { 0x8ea2c2, 0x6f84a2, 0x4c7c48, 0x7aa85a, 0x4c5058, 0x5a524a } },
    { { 0xc2896a, 0xcd8e5a, 0xb4874e, 0xd9ae76, 0xe4be86, 0xa87444 } },
    { { 0x86a8c8, 0x3a7aa8, 0x2f74a8, 0x2f7cb8, 0x3a90cc, 0x163a66 } },
};
static Col bcol(float x, int which) {
    float w[5]; biomeW(x, w); Col c = { 0, 0, 0, 1 };
    for (int i = 0; i < 5; i++) { if (w[i] <= 0) continue; Col k = hexc(BP[i].c[which]); c.r += k.r * w[i]; c.g += k.g * w[i]; c.b += k.b * w[i]; }
    return c;
}
static const Col HAZE = { .80f, .87f, .96f, 1 };

static float farH(float X) {
    float w[5]; biomeW(X, w); float n = fbm(X / 2600.0f), n2 = fbm(X / 800.0f + 3.1f);
    float m = 650 + 800 * n; float mesa = m > 950 ? 950 + (m - 950) * .08f : m * .85f;
    float hs[5] = { 350 + 700 * n + 150 * n2, 1100 + 2100 * n + 500 * n2, 600 + 1000 * n + 200 * n2, mesa + 40 * n2, 25 * n2 };
    float h = 0; for (int i = 0; i < 5; i++) h += hs[i] * w[i]; return h;
}
static float midH(float X) {
    float w[5]; biomeW(X, w); float n = fbm(X / 700.0f + 7), n2 = fbm(X / 170.0f + 1);
    float v = 150 + 300 * n; float mesa = v > 300 ? 300 + (v - 300) * .1f : v;
    float hs[5] = { 120 + 200 * n + 40 * n2, 260 + 420 * n + 80 * n2, 90 + 160 * n + 30 * n2, mesa + 10 * n2, 6 + 6 * n2 };
    float h = 0; for (int i = 0; i < 5; i++) h += hs[i] * w[i]; return h;
}
static float nearH(float X) {
    float w[5]; biomeW(X, w); float n = fbm(X / 140.0f + 13), n2 = fbm(X / 35.0f + 2);
    float hs[5] = { 14 + 16 * n + 6 * n2, 26 + 30 * n + 10 * n2, 10 + 14 * n + 5 * n2, 12 + 22 * n + 6 * n2, 1.5f + 1.5f * n2 };
    float h = 0; for (int i = 0; i < 5; i++) h += hs[i] * w[i]; return h;
}
static float fieldH(float X) { float w[5]; biomeW(X, w); return (2.5f + 2.5f * fbm(X / 60.0f)) * (1 - w[4]) + .4f * w[4]; }

// one depth layer: columns of terrain filled down to the bottom of the screen
static void drawLayer(Batch& b, const View& v, float Z, float (*hf)(float), int pal, float haze, float alpha, bool snow) {
    const float STEP = 6; float X0 = v.lx(-STEP, Z), h0 = hf(X0); v2 p0 = v.toL(V2(X0, h0), Z);
    float s = v.sL(Z);
    for (float sx = -STEP; sx < v.VW + STEP; sx += STEP) {
        float X1 = v.lx(sx + STEP, Z), h1 = hf(X1); v2 p1 = v.toL(V2(X1, h1), Z);
        if (p0.y < v.VH || p1.y < v.VH) {
            Col c = mixc(bcol(X0, pal), HAZE, haze); c.a = alpha; Col cb = shade(c, .78f); cb.a = alpha;
            b.quad4(p0, p1, V2(p1.x, v.VH + 2), V2(p0.x, v.VH + 2), c, c, cb, cb);
            if (snow) {
                float w[5]; biomeW(X0, w); float sn = sat((h0 - 1350) / 500) * (w[1] + .6f * w[2] + .3f * w[0]);
                if (sn > .02f) { float dep = (120 + 260 * sn) * s * (.7f + .6f * vnoise(X0 * .01f)); b.quad(p0, p1, p1 + V2(0, dep), p0 + V2(0, dep), C4(.95f, .97f, 1.0f, alpha * sat(sn * 2))); }
            }
        }
        X0 = X1; h0 = h1; p0 = p1;
    }
}

static void drawSkyline(Batch& b, const View& v, float Z, float haze, float alpha) {
    float s = v.sL(Z); const float SW = 38; float xa = v.lx(0, Z), xb = v.lx(v.VW, Z);
    if ((xb - xa) / SW > 600) return;
    for (int k = (int)floorf(xa / SW) - 1; k <= (int)floorf(xb / SW) + 1; k++) {
        float X = k * SW; float w[5]; biomeW(X, w); if (w[2] < .25f) continue;
        u32 h = hash32((u32)k * 7u + 3u); if (h01(h) > .8f * w[2]) continue;
        float bh = 40 + 230 * sq(h01(hash32(h))), bw = 16 + 18 * h01(hash32(h + 1)), gy = midH(X) * .55f;
        v2 a = v.toL(V2(X, gy + bh), Z), c = v.toL(V2(X + bw, gy - 10), Z);
        Col col = mixc(hexc(h & 1 ? 0x5a6c8e : 0x4e5f80), HAZE, haze); col.a = alpha;
        b.rect(a.x, a.y, c.x - a.x, c.y - a.y, col);
        if (bh > 160) b.line(V2((a.x + c.x) * .5f, a.y), V2((a.x + c.x) * .5f, a.y - 25 * s), tmax(1.0f, 1.2f * s), col);
        if (s * 6 > 2.5f) {
            Col wc = mixc(hexc(0xb8d4f0), HAZE, haze * .6f); wc.a = alpha * .55f; float ws = 3 * s;
            for (float yy = gy + 6; yy < gy + bh - 6; yy += 9) for (int i = 0; i < 2; i++) { v2 q = v.toL(V2(X + 3 + i * bw * .5f, yy), Z); if (hash3(k, (u32)yy, i) & 3) b.rect(q.x, q.y, bw * .3f * s, ws, wc); }
        }
    }
}

static void drawNearShapes(Batch& b, const View& v, float Z, float haze, float alpha) {
    float s = v.sL(Z); const float SW = 9; float xa = v.lx(0, Z), xb = v.lx(v.VW, Z);
    if ((xb - xa) / SW > 900 || s < .05f) return;
    for (int k = (int)floorf(xa / SW) - 2; k <= (int)floorf(xb / SW) + 2; k++) {
        u32 h = hash32((u32)k * 2654435761u + 5u); float X = k * SW + h01(h) * 5; float w[5]; biomeW(X, w);
        float r = h01(hash32(h + 1)), acc = 0; int bi = 4; for (int i = 0; i < 5; i++) { acc += w[i]; if (r <= acc) { bi = i; break; } }
        float base = nearH(X) - 3; Col c = mixc(shade(bcol(X, 2), .85f), HAZE, haze); c.a = alpha;
        auto P = [&](float lx, float ly) { return v.toL(V2(X + lx, base + ly), Z); };
        float t = h01(hash32(h + 2)), sz = .7f + .6f * h01(hash32(h + 3));
        if (bi == 0 && t < .3f) { b.line(P(0, 0), P(.5f, 8 * sz), tmax(1.0f, .8f * s), c); b.ellipse(P(.6f, 9 * sz), 5 * sz * s, 1.6f * sz * s, c); }
        else if (bi == 1 && t < .85f) { float hh = (14 + 12 * t) * sz; b.tri(P(-4 * sz, 0), P(4 * sz, 0), P(0, hh), c); b.tri(P(-3 * sz, hh * .4f), P(3 * sz, hh * .4f), P(0, hh * 1.15f), c); }
        else if (bi == 2 && t < .4f) { b.line(P(0, 0), P(0, 5 * sz), tmax(1.0f, .8f * s), c); b.circle(P(0, 8 * sz), 4.5f * sz * s, c); }
        else if (bi == 2 && t < .6f) { b.quad(P(-5, 0), P(5, 0), P(5, 6), P(-5, 6), c); b.tri(P(-6, 6), P(6, 6), P(0, 10), c); }
        else if (bi == 3 && t < .15f) { b.capsule(P(0, 0), P(0, 9 * sz), 1.6f * s, c); b.capsule(P(0, 4 * sz), P(2.2f, 6.5f * sz), 1.1f * s, c); b.capsule(P(0, 5 * sz), P(-2, 7.5f * sz), 1.1f * s, c); }
        else if (bi == 4 && t < .04f) { b.tri(P(0, 1), P(0, 9), P(5, 1), C4(.95f, .95f, .95f, alpha)); b.quad(P(-3, 0), P(5, 0), P(4, -1), P(-2, -1), c); }
    }
}

static void drawBgClouds(Batch& b, const View& v, float Z, float alpha) {
    float s = v.sL(Z); const float SW = 650; float xa = v.lx(0, Z), xb = v.lx(v.VW, Z);
    if ((xb - xa) / SW > 200) return;
    for (int k = (int)floorf(xa / SW) - 1; k <= (int)floorf(xb / SW) + 1; k++) {
        u32 h = hash32((u32)k * 92821u + 17u); if (h01(h) > .55f) continue;
        float X = k * SW + h01(hash32(h)) * 300, Y = 350 + 800 * h01(hash32(h + 1)), R = 60 + 90 * h01(hash32(h + 2));
        v2 c = v.toL(V2(X, Y), Z); float rp = R * s; if (b.off(c, rp * 3)) continue;
        for (int i = 0; i < 6; i++) { u32 q = hash32(h + 10 + i); v2 o = V2((h01(q) - .5f) * 3.0f * rp, (h01(hash32(q)) - .3f) * .5f * rp); b.circle(c + o + V2(0, rp * .15f), rp * (.5f + .35f * h01(hash32(q + 1))), C4(.80f, .85f, .93f, .8f * alpha)); }
        for (int i = 0; i < 6; i++) { u32 q = hash32(h + 10 + i); v2 o = V2((h01(q) - .5f) * 3.0f * rp, (h01(hash32(q)) - .3f) * .5f * rp); b.circle(c + o, rp * (.46f + .35f * h01(hash32(q + 1))), C4(.97f, .98f, 1.0f, .9f * alpha)); }
    }
}

// ---------------------------------------------------------------- props on the ground
enum { D_ACACIA, D_BUSH, D_ROCK, D_TERMITE, D_GIRAFFE, D_PINE, D_BIRCH, D_CABIN, D_MOOSE, D_SNOWMAN, D_PALM, D_LAMP, D_CAR, D_OFFICE, D_TREE, D_BILLBOARD,
       D_CACTUS, D_REDROCK, D_PUMPJACK, D_TUMBLEWEED, D_BUOY, D_DOLPHIN, D_FIN };
struct Decor { int type; float x, Z; u32 h; };
static bool decorAt(int k, Decor& d) {
    u32 h = hash32((u32)k * 2654435761u + 99u); float X = k * 13.0f + h01(hash32(h)) * 8;
    if (X > -30 && X < 22) return false;
    float w[5]; biomeW(X, w); float r = h01(hash32(h + 5)), acc = 0; int bi = 4; for (int i = 0; i < 5; i++) { acc += w[i]; if (r <= acc) { bi = i; break; } }
    static const float dens[5] = { .55f, .75f, .65f, .45f, .3f };
    if (h01(h) > dens[bi]) return false;
    float t = h01(hash32(h + 2)); int ty;
    if (bi == 0) ty = t < .42f ? D_ACACIA : t < .66f ? D_BUSH : t < .78f ? D_ROCK : t < .9f ? D_TERMITE : D_GIRAFFE;
    else if (bi == 1) ty = t < .58f ? D_PINE : t < .73f ? D_BIRCH : t < .81f ? D_ROCK : t < .88f ? D_CABIN : t < .95f ? D_MOOSE : D_SNOWMAN;
    else if (bi == 2) ty = t < .28f ? D_PALM : t < .46f ? D_LAMP : t < .66f ? D_CAR : t < .82f ? D_OFFICE : t < .93f ? D_TREE : D_BILLBOARD;
    else if (bi == 3) ty = t < .38f ? D_CACTUS : t < .55f ? D_REDROCK : t < .68f ? D_PUMPJACK : D_TUMBLEWEED;
    else ty = t < .4f ? D_BUOY : t < .7f ? D_DOLPHIN : D_FIN;
    static const float Zs[3] = { 0, 10, 26 };
    d.type = ty; d.x = X; d.h = h; d.Z = ty == D_OFFICE ? 34.0f : Zs[hash32(h + 7) % 3];
    return true;
}

static const char* OFFICE_SIGNS[] = { "ZIP2", "X.COM", "PAYPAL", "SOLARCITY", "NEURALINK", "OPEN TO WORK", "HQ", "THE BORING CO" };
static const char* BILLBOARDS[] = { "FULL SELF DRIVING - NEXT YEAR", "DOGE TO THE MOON", "HUMANS: BACKUP REQUIRED", "BUY A FLAMETHROWER" };

static void drawDecorItem(Batch& b, const View& v, const Decor& d, float time) {
    float s = v.sL(d.Z); if (s * 8 < 1.2f) return;
    v2 o = v.toL(V2(d.x, 0), d.Z); if (o.x < -60 * s - 40 || o.x > v.VW + 60 * s + 40 || o.y < -10) return;
    auto P = [&](float lx, float ly) { return V2(o.x + lx * s, o.y - ly * s); };
    float hz = d.Z / 160.0f; auto K = [&](u32 c) { return mixc(hexc(c), HAZE, hz); };
    float r1 = h01(hash32(d.h + 11)), r2 = h01(hash32(d.h + 12)); float sz = .75f + .5f * r1; float lw = tmax(1.0f, .35f * s);
    switch (d.type) {
    case D_ACACIA: { Col tr = K(0x5a3e26), lf = K(0x5c7a2a), lf2 = K(0x7d9a38);
        b.line(P(0, 0), P(.6f * sz, 4 * sz), .5f * s * sz, tr); b.line(P(.6f * sz, 4 * sz), P(2 * sz, 6 * sz), .35f * s * sz, tr); b.line(P(.6f * sz, 4 * sz), P(-1.2f * sz, 5.8f * sz), .3f * s * sz, tr);
        b.ellipse(P(.4f * sz, 6.6f * sz), 4.4f * sz * s, 1.1f * sz * s, lf); b.ellipse(P(.3f * sz, 6.9f * sz), 3.6f * sz * s, .7f * sz * s, lf2); } break;
    case D_BUSH: { Col a = K(0x6c7a34), c = K(0x8a9a44); b.circle(P(-.8f, .7f), 1.0f * s * sz, a); b.circle(P(.6f, .8f), 1.1f * s * sz, a); b.circle(P(0, 1.2f), 1.1f * s * sz, c); } break;
    case D_ROCK: { Col a = K(0x8a847a), c = K(0xa8a296); v2 p[7] = { P(0, .6f), P(-1.6f * sz, 0), P(-1.2f * sz, .9f * sz), P(-.2f * sz, 1.5f * sz), P(1.1f * sz, 1.1f * sz), P(1.6f * sz, 0), P(-1.6f * sz, 0) }; b.fan(p, 7, a); b.tri(P(-1.0f * sz, .9f * sz), P(-.2f * sz, 1.5f * sz), P(.4f * sz, 1.0f * sz), c); } break;
    case D_TERMITE: { Col a = K(0xb07a48); b.tri(P(-1.3f, 0), P(1.3f, 0), P(.1f, 3.4f * sz), a); b.tri(P(-.4f, 1.5f), P(.5f, 1.4f), P(-.1f, 4.0f * sz), shade(a, .9f)); } break;
    case D_GIRAFFE: { Col y = K(0xe0a848), sp = K(0x8a5a2a); float bob = sinf(time * 1.5f + r1 * 6) * .15f;
        for (int i = 0; i < 4; i++) b.line(P(-1.2f + i * .8f, 0), P(-1.0f + i * .65f, 2.6f), .25f * s, y);
        b.ellipse(P(0, 3.0f), 1.8f * s, .8f * s, y); b.line(P(1.2f, 3.2f), P(2.2f, 6.0f + bob), .45f * s, y); b.ellipse(P(2.5f, 6.1f + bob), .6f * s, .3f * s, y, -.3f);
        for (int i = 0; i < 5; i++) b.circle(P(-1.2f + i * .55f, 3.0f + (i % 2) * .3f), .22f * s, sp); b.line(P(-1.8f, 3.2f), P(-2.3f, 2.2f), .12f * s, y); } break;
    case D_PINE: { Col g1 = K(0x24503a), g2 = K(0x2e6448), sn = K(0xf4f8fc); float hh = (9 + 7 * r2) * sz;
        b.line(P(0, 0), P(0, 2), .5f * s, K(0x4a3020));
        for (int i = 0; i < 3; i++) { float y0 = 1.5f + i * hh * .25f, wd = (2.8f - i * .7f) * sz; b.tri(P(-wd, y0), P(wd, y0), P(0, y0 + hh * .45f), i % 2 ? g2 : g1); b.tri(P(-wd * .5f, y0 + hh * .22f), P(wd * .5f, y0 + hh * .22f), P(0, y0 + hh * .45f), sn); } } break;
    case D_BIRCH: { b.line(P(0, 0), P(0, 7 * sz), .4f * s, K(0xe8e4dc)); for (int i = 0; i < 4; i++) b.rect(P(-.2f, 1 + i * 1.4f).x, P(0, 1 + i * 1.4f).y, .4f * s, .15f * s, K(0x333333)); b.circle(P(0, 7.5f * sz), 2.2f * sz * s, K(0xc8b040)); b.circle(P(.6f, 8.3f * sz), 1.5f * sz * s, K(0xd8c050)); } break;
    case D_CABIN: { Col w = K(0x7a4a28), wd = K(0x5a3418); b.rect(P(-3, 3.2f).x, P(-3, 3.2f).y, 6 * s, 3.2f * s, w); for (int i = 0; i < 4; i++) b.rect(P(-3, .8f * i + .4f).x, P(-3, .8f * i + .4f).y, 6 * s, .12f * s, wd);
        b.tri(P(-3.6f, 3.2f), P(3.6f, 3.2f), P(0, 5.6f), K(0xeef2f6)); b.rect(P(1.8f, 6).x, P(1.8f, 6).y, .7f * s, 1.6f * s, K(0x6a6a6a)); b.rect(P(-.6f, 2).x, P(-.6f, 2).y, 1.2f * s, 1.0f * s, hdr(hexc(0xffc860), 1.6f));
        for (int i = 0; i < 4; i++) { float t = fmodf(time * .5f + i * .25f + r1, 1.0f); b.circle(P(2.1f + t * 1.5f, 6.2f + t * 3.5f), (.4f + t * .8f) * s, C4(.85f, .85f, .88f, .5f * (1 - t))); } } break;
    case D_MOOSE: { Col m = K(0x5a3a22); b.ellipse(P(0, 2.2f), 1.7f * s, .8f * s, m); for (int i = 0; i < 4; i++) b.line(P(-1.1f + i * .7f, 0), P(-1.0f + i * .65f, 1.8f), .28f * s, m);
        b.line(P(1.4f, 2.4f), P(2.2f, 2.9f), .5f * s, m); b.ellipse(P(2.6f, 2.7f), .6f * s, .35f * s, m, .4f); b.ellipse(P(2.2f, 3.6f), .9f * s, .3f * s, K(0xc8b08a), -.2f); } break;
    case D_SNOWMAN: { Col w = K(0xf4f8fc); b.circle(P(0, 1), 1.0f * s, w); b.circle(P(0, 2.4f), .7f * s, w); b.circle(P(0, 3.4f), .5f * s, w); b.tri(P(.4f, 3.4f), P(.4f, 3.3f), P(1.1f, 3.35f), K(0xff7a20)); b.rect(P(-.5f, 4.2f).x, P(-.5f, 4.2f).y, 1.0f * s, .4f * s, K(0x222222)); } break;
    case D_PALM: { Col tr = K(0x8a6a44), lf = K(0x2e8a3a); v2 last = P(0, 0); for (int i = 1; i <= 6; i++) { float t = i / 6.0f; v2 p = P(sinf(t * 1.4f) * 1.6f * sz, t * 9 * sz); b.line(last, p, .45f * s * (1.1f - t * .4f), tr); last = p; }
        float sway = sinf(time * 1.3f + r1 * 6) * .2f; for (int i = 0; i < 6; i++) { float a = -PI * .1f + i * PI / 5 + sway; v2 tip = last + V2(cosf(a) * 4 * s * sz, -sinf(a) * 2.2f * s * sz + 1.6f * s * sz); b.lineG(last, tip, .7f * s, lf, shade(lf, .7f)); } } break;
    case D_LAMP: { b.line(P(0, 0), P(0, 6), .22f * s, K(0x40444c)); b.line(P(0, 6), P(.9f, 6.3f), .18f * s, K(0x40444c)); b.circle(P(1.0f, 6.1f), .28f * s, hdr(hexc(0xfff0c0), 2.5f)); } break;
    case D_CAR: { static const u32 cc[5] = { 0xd02020, 0xf0f0f0, 0x202228, 0x2050c0, 0x909aa6 }; Col c = K(cc[d.h % 5]), gl = K(0x9ab8d0);
        v2 p[8] = { P(0, .9f), P(-2.3f, .4f), P(-2.3f, 1.0f), P(-1.2f, 1.2f), P(-.6f, 1.75f), P(.9f, 1.75f), P(2.3f, 1.0f), P(2.3f, .4f) }; b.fan(p, 8, c);
        b.quad(P(-.5f, 1.65f), P(.8f, 1.65f), P(1.6f, 1.15f), P(-1.0f, 1.15f), gl); b.circle(P(-1.4f, .4f), .42f * s, K(0x18181a)); b.circle(P(1.4f, .4f), .42f * s, K(0x18181a)); b.circle(P(2.25f, .8f), .12f * s, hdr(hexc(0xfff0c0), 1.8f)); } break;
    case D_OFFICE: { float hh = (14 + 18 * r2), ww = 10 + 6 * r1; Col w = K(r1 < .5f ? 0xdde2ea : 0x9aa8bc), gl = K(0x6a88b0);
        b.rect(P(-ww * .5f, hh).x, P(0, hh).y, ww * s, hh * s, w);
        for (float yy = 2; yy < hh - 1.5f; yy += 2.6f) b.rect(P(-ww * .5f + .8f, yy + 1.4f).x, P(0, yy + 1.4f).y, (ww - 1.6f) * s, 1.3f * s, gl);
        if (s > 1.2f) b.H(o.x, P(0, hh + 2.6f).y, 1.8f * s, OFFICE_SIGNS[d.h % 8], WHITE, 1); } break;
    case D_TREE: { b.line(P(0, 0), P(0, 3), .45f * s, K(0x5a3e26)); b.circle(P(0, 4.5f * sz), 2.4f * sz * s, K(0x3e7a3a)); b.circle(P(.8f, 5.3f * sz), 1.6f * sz * s, K(0x5a9a48)); } break;
    case D_BILLBOARD: { b.line(P(-3, 0), P(-3, 5), .3f * s, K(0x50545c)); b.line(P(3, 0), P(3, 5), .3f * s, K(0x50545c)); b.rect(P(-5, 8).x, P(0, 8).y, 10 * s, 3.4f * s, K(0x1a2438));
        if (s > 1.0f) b.P(o.x, P(0, 7.1f).y, .95f * s, BILLBOARDS[d.h % 4], hdr(hexc(0xffe070), 1.0f), 1); } break;
    case D_CACTUS: { Col c = K(0x4a8a4a), c2 = K(0x6aaa5a); float hh = (3.5f + 3 * r2) * sz; b.capsule(P(0, .3f), P(0, hh), .9f * s, c); b.capsule(P(.1f, .3f), P(.1f, hh), .3f * s, c2);
        b.capsule(P(0, hh * .45f), P(1.3f, hh * .55f), .55f * s, c); b.capsule(P(1.3f, hh * .55f), P(1.3f, hh * .8f), .55f * s, c); if (r1 > .4f) { b.capsule(P(0, hh * .6f), P(-1.1f, hh * .65f), .5f * s, c); b.capsule(P(-1.1f, hh * .65f), P(-1.1f, hh * .85f), .5f * s, c); } } break;
    case D_REDROCK: { Col a = K(0xb0603a), c = K(0xc8784a); b.quad(P(-2.5f * sz, 0), P(2.5f * sz, 0), P(1.8f * sz, 3.5f * sz), P(-1.6f * sz, 3.6f * sz), a); b.rect(P(-1.6f * sz, 3.6f * sz).x, P(0, 3.6f * sz).y, 3.4f * sz * s, .5f * s, c); } break;
    case D_PUMPJACK: { Col m = K(0x30343a), hd = K(0xd8a020); float a = sinf(time * 1.6f + r1 * 6) * .35f; v2 piv = P(0, 3.2f);
        b.line(P(-1.2f, 0), piv, .3f * s, m); b.line(P(1.2f, 0), piv, .3f * s, m); v2 e1 = piv + V2(cosf(a), sinf(a)) * (3.2f * s), e0 = piv - V2(cosf(a), sinf(a)) * (2.2f * s);
        b.line(e0, e1, .45f * s, m); b.ellipse(e1 + V2(.4f * s, 0), .7f * s, .9f * s, hd, a); b.line(e1 + V2(.6f * s, .4f * s), V2(e1.x + .6f * s, o.y), .1f * s, m); b.rect(P(-2.6f, 1.2f).x, P(0, 1.2f).y, 1.2f * s, 1.2f * s, m); } break;
    case D_TUMBLEWEED: { float t = fmodf(time * 7 + r1 * 40, 60.0f) - 30; float bounce = fabsf(sinf(time * 5 + r1 * 3)) * 1.2f; v2 c = P(t, .9f + bounce); Col tc = K(0xa8844a);
        for (int i = 0; i < 6; i++) { float a = time * 6 + i; b.ringE(c, .9f * s, .7f * s, tmax(.8f, .12f * s), tc, a); } } break;
    case D_BUOY: { float bob = sinf(time * 2 + r1 * 6) * .2f; b.rect(P(-.4f, 1.6f + bob).x, P(0, 1.6f + bob).y, .8f * s, 1.6f * s, K(0xd03030)); b.rect(P(-.4f, 1.0f + bob).x, P(0, 1.0f + bob).y, .8f * s, .3f * s, K(0xf0f0f0));
        if (fmodf(time + r1, 1.5f) < .3f) b.glow(P(0, 1.9f + bob), 1.2f * s, hdr(hexc(0xffe080), 2.0f)); } break;
    case D_DOLPHIN: { float t = fmodf(time * .6f + r1 * 5, 3.0f); if (t < 1.0f) { float a = PI * t; v2 c = P(-3 + t * 6, sinf(a) * 3); float ang = -cosf(a) * .8f; Col dc = K(0x5a7a9a);
            b.ellipse(c, 1.6f * s, .45f * s, dc, ang); b.tri(c + V2(cosf(ang), sinf(ang)) * (-1.5f * s), c + V2(cosf(ang + 2.4f), sinf(ang + 2.4f)) * (1.9f * s), c + V2(cosf(ang - 2.4f), sinf(ang - 2.4f)) * (1.9f * s), dc); } } break;
    case D_FIN: { float t = fmodf(time * 2 + r1 * 30, 30.0f) - 15; b.tri(P(t, 0), P(t + 1.2f, 0), P(t + .3f, 1.3f), K(0x4a5a6a)); } break;
    }
}

static void drawDecor(Batch& b, const View& v, float time, int pass) {   // pass 0: props behind the road, 1: on it
    float xa = v.lx(-200, 34), xb = v.lx(v.VW + 200, 34); if ((xb - xa) / 13 > 900) return;
    // depth bands, far to near: 3 = offices (Z 34), 2 = Z 26, 1 = Z 10, 0 = on the road (Z 0)
    int z0 = pass == 0 ? 3 : 0, z1 = pass == 0 ? 1 : 0;
    for (int zi = z0; zi >= z1; zi--) {
        for (int k = (int)floorf(xa / 13) - 2; k <= (int)floorf(xb / 13) + 2; k++) {
            Decor d; if (!decorAt(k, d)) continue;
            int dz = d.Z > 30 ? 3 : d.Z > 20 ? 2 : d.Z > 5 ? 1 : 0;
            if (dz == zi) drawDecorItem(b, v, d, time);
        }
    }
}

// ---------------------------------------------------------------- landmarks
static void drawSign(Batch& b, const View& v, float X, float Z, const char* top, const char* main, Col board) {
    float s = v.sL(Z); v2 o = v.toL(V2(X, 0), Z); if (o.x < -300 || o.x > v.VW + 300 || s < .3f) return;
    auto P = [&](float lx, float ly) { return V2(o.x + lx * s, o.y - ly * s); };
    b.line(P(-3, 0), P(-3, 4), .35f * s, hexc(0x5a4a3a)); b.line(P(3, 0), P(3, 4), .35f * s, hexc(0x5a4a3a));
    b.rrect(P(-5.5f, 7.4f).x, P(0, 7.4f).y, 11 * s, 3.6f * s, .4f * s, board); b.rrectLine(P(-5.5f, 7.4f).x, P(0, 7.4f).y, 11 * s, 3.6f * s, .4f * s, tmax(1.0f, .15f * s), hexc(0xffffff, .8f));
    b.P(o.x, P(0, 6.9f).y, .75f * s, top, hexc(0xffffff, .85f), 1); b.H(o.x, P(0, 5.7f).y, 1.25f * s, main, WHITE, 1);
}
static void drawHome(Batch& b, const View& v) {
    float Z = 6, s = v.sL(Z); v2 o = v.toL(V2(-42, 0), Z); if (o.x > v.VW + 30 * s || o.x < -30 * s) return;
    auto P = [&](float lx, float ly) { return V2(o.x + lx * s, o.y - ly * s); };
    b.rect(P(-8, 5).x, P(0, 5).y, 16 * s, 5 * s, hexc(0xe8dcc8)); b.tri(P(-9, 5), P(9, 5), P(0, 9), hexc(0x9a3a2a)); b.rect(P(-8, 5.2f).x, P(0, 5.2f).y, 16 * s, .3f * s, hexc(0x6a2a1a));
    b.rect(P(-6.5f, 3.6f).x, P(0, 3.6f).y, 2 * s, 1.6f * s, hexc(0x6a90b8)); b.rect(P(-3.5f, 2.4f).x, P(0, 2.4f).y, 1.4f * s, 2.4f * s, hexc(0x5a3a22));
    b.rect(P(9, 3.4f).x, P(0, 3.4f).y, 7 * s, 3.4f * s, hexc(0xddd0bc)); b.tri(P(8.5f, 3.4f), P(16.5f, 3.4f), P(12.5f, 5), hexc(0x8a3424));
    b.rect(P(9.8f, 2.8f).x, P(0, 2.8f).y, 5.4f * s, 2.8f * s, hexc(0xb0a690)); for (int i = 0; i < 5; i++) b.rect(P(9.8f, 2.8f - i * .55f).x, P(0, 2.8f - i * .55f).y, 5.4f * s, .08f * s, hexc(0x8a8070));
    b.line(P(18, 0), P(18, 1.3f), .15f * s, hexc(0x444444)); b.rect(P(17.4f, 1.8f).x, P(0, 1.8f).y, 1.2f * s, .6f * s, hexc(0x3050a0));
    if (s > 3) b.P(P(4, 0).x, P(0, 7.6f).y, .7f * s, "HOME", hexc(0xffffff, .9f), 1);
}
static void drawStarbase(Batch& b, const View& v, float time) {
    float Z = 70, s = v.sL(Z); v2 o = v.toL(V2(5600, 0), Z); if (o.x > v.VW + 60 * s || o.x < -60 * s || s < .02f) return;
    auto P = [&](float lx, float ly) { return V2(o.x + lx * s, o.y - ly * s); };
    Col st = hexc(0x50565e), ss = hexc(0xd4d8de), sd = hexc(0xa8aeb6); float lw = tmax(1.0f, .9f * s);
    b.line(P(-8, 0), P(-8, 146), lw * 1.5f, st); b.line(P(0, 0), P(0, 146), lw * 1.5f, st);
    for (float y = 0; y < 144; y += 8) { b.line(P(-8, y), P(0, y + 8), lw, st); b.line(P(0, y), P(-8, y + 8), lw, st); }
    b.line(P(0, 110), P(9, 112), lw * 2.4f, st); b.line(P(0, 104), P(9, 106), lw * 2.4f, st);
    b.rect(P(6, 122).x, P(0, 122).y, 9 * s, 120 * s, ss); b.rect(P(6, 122).x, P(0, 122).y, 2.2f * s, 120 * s, sd);
    b.tri(P(6, 122), P(15, 122), P(10.5f, 136), ss); b.rect(P(4.5f, 16).x, P(0, 16).y, 1.5f * s, 6 * s, sd); b.rect(P(15, 16).x, P(0, 16).y, 1.5f * s, 6 * s, sd);
    b.rect(P(-14, 4).x, P(0, 4).y, 32 * s, 4 * s, hexc(0x70767e));
    if (s > .25f) b.H(P(-4, 0).x, P(0, 160).y, 7 * s, "STARBASE", WHITE, 1);
    if (fmodf(time, 2.0f) < .2f) b.glow(P(-4, 147), 4 * s, hdr(hexc(0xff3020), 3.0f));
}
static void drawGiga(Batch& b, const View& v) {
    float Z = 90, s = v.sL(Z); v2 o = v.toL(V2(1900, 0), Z); if (o.x > v.VW + 320 * s || o.x < -320 * s || s < .02f) return;
    auto P = [&](float lx, float ly) { return V2(o.x + lx * s, o.y - ly * s); };
    b.rect(P(-150, 34).x, P(0, 34).y, 300 * s, 34 * s, hexc(0xeef0f4)); b.rect(P(-150, 34).x, P(0, 34).y, 300 * s, 3 * s, hexc(0xcc2222)); b.rect(P(-150, 16).x, P(0, 16).y, 300 * s, 6 * s, hexc(0x2a3242));
    for (int i = 0; i < 6; i++) b.rect(P(-140 + i * 50, 30).x, P(0, 30).y, 14 * s, 8 * s, hexc(0xb0c4dc));
    if (s > .15f) b.H(o.x, P(0, 29).y, 9 * s, "GIGAFACTORY", hexc(0x2a3242), 1, C4(-1, 0, 0, 0), C4(1, 1, 1, 1), .03f);
}

// ---------------------------------------------------------------- the road / ground strip
static void drawGround(Batch& b, const View& v, float time) {
    float gy = v.toS(V2(0, 0)).y; if (gy > v.VH + 2) return;
    float gs = tmax(5.0f, .6f * v.scale);
    for (float sx = 0; sx < v.VW; sx += 8) {
        float X = v.cam.x + (sx + 4 - v.VW * .5f) / v.scale; Col top = bcol(X, 4), body = bcol(X, 5);
        b.rect(sx, gy, 8.5f, gs, top); b.rectV(sx, gy + gs, 8.5f, tmax(0.0f, v.VH - gy - gs) + 2, body, shade(body, .55f));
    }
    float x0 = v.cam.x - v.VW * .5f / v.scale, x1 = v.cam.x + v.VW * .5f / v.scale;
    if (v.scale > 2.5f && (x1 - x0) < 1200) {
        for (float wx = floorf(x0 / 1.5f) * 1.5f; wx < x1; wx += 1.5f) {
            int bi = biomeAt(wx); v2 p = v.toS(V2(wx, 0)); u32 h = hash32((u32)(int)(wx * 2) + 77u); float r = h01(h);
            if (bi == 0 && r < .7f) { float hh = (.3f + .5f * h01(hash32(h))) * v.scale; b.tri(V2(p.x - 1.5f, p.y + 1), V2(p.x + 1.5f, p.y + 1), V2(p.x + (r - .35f) * 6, p.y - hh), hexc(0xb89a48)); }
            if (bi == 1 && r < .3f) b.ellipse(V2(p.x, p.y + gs * .4f), .5f * v.scale, .08f * v.scale, hexc(0xd0dce8));
            if (bi == 2 && fmodf(wx, 6.0f) < 1.5f && wx > BEDGE[1] + 80) b.rect(p.x, gy + gs * .45f, 3 * v.scale, tmax(1.5f, .1f * v.scale), hexc(0xf0e8c0));
            if (bi == 3 && r < .25f) b.arc(V2(p.x, gy + gs * 1.8f), .9f * v.scale, tmax(1.0f, .06f * v.scale), PI * 1.15f, PI * 1.85f, hexc(0xc89a60));
            if (bi == 4 && r < .5f) { float t = sinf(wx * .7f + time * 2.4f); if (t > .6f) b.rect(p.x, gy - 1, 1.5f * v.scale, tmax(1.5f, .12f * v.scale), hexc(0xe8f4ff, .8f)); }
        }
    }
}

// ---------------------------------------------------------------- space
static void drawEarth(Batch& b, const View& v, float alt, float time) {
    float t = smooth01((alt - 1800) / 4200); if (t <= 0) return;
    float a3 = tmax(alt, 3000.0f), R = v.VH * 3.2f * powf(3000.0f / a3, .62f), top = v.VH * (.6f + .34f * log10f(a3 / 3000.0f));
    if (top > v.VH + 20) return;
    v2 c = V2(v.VW * .5f, top + R);
    b.ringSoft(c, R * 1.003f, R * .035f + 12, C4(.45f * 1.8f, .72f * 1.8f, 1.0f * 2.2f, .7f * t));
    b.circleG(c, R, C4(.04f, .14f, .36f, t), C4(.2f, .48f, .86f, t));
    for (int i = 0; i < 16; i++) {
        u32 h = hash32(i * 31 + 5); float a = -PI * .5f + (h01(h) - .5f) * 1.6f + time * .004f, d = R * (.74f + .2f * h01(hash32(h))), rr = R * (.03f + .05f * h01(hash32(h + 1)));
        if (d + rr > R * .985f) d = R * .985f - rr;
        Col lc = mixc(hexc(0x4a8a3a), hexc(0xb89a5a), h01(hash32(h + 2))); lc.a = .9f * t; b.ellipse(c + dir(a) * d, rr * 1.8f, rr, lc, a + PI * .5f);
    }
    for (int i = 0; i < 22; i++) {
        u32 h = hash32(i * 57 + 9); float a = -PI * .5f + (h01(h) - .5f) * 1.7f + time * .006f, d = R * (.78f + .19f * h01(hash32(h))), rr = R * (.015f + .03f * h01(hash32(h + 1)));
        if (d + rr > R * .99f) d = R * .99f - rr;
        b.ellipse(c + dir(a) * d, rr * 2.6f, rr * .7f, C4(1, 1, 1, .55f * t), a + PI * .5f);
    }
    b.ring(c, R, tmax(1.5f, R * .002f), C4(.7f * 2, .85f * 2, 1.0f * 2.5f, .8f * t));
}

static void drawThrone(Batch& b, v2 c, float s, float time) {
    Col g = hdr(hexc(0xf2c240), 1.3f), gd = hexc(0xb8861b), red = hexc(0xa0142a);
    b.glow(c, s * 2.6f, hdr(hexc(0xffe9a0), .9f));
    for (int i = 0; i < 18; i++) { float a = time * .2f + i * PI / 9; b.tri(c, c + dir(a) * s * 3.4f, c + dir(a + .08f) * s * 3.4f, C4(1.4f, 1.2f, .7f, .16f)); }
    b.rect(c.x - s * .55f, c.y - s * 1.2f, s * 1.1f, s * 1.3f, gd); b.rect(c.x - s * .45f, c.y - s * 1.1f, s * .9f, s * 1.15f, red);
    b.tri(V2(c.x - s * .55f, c.y - s * 1.2f), V2(c.x + s * .55f, c.y - s * 1.2f), V2(c.x, c.y - s * 1.8f), g);
    b.glow(V2(c.x, c.y - s * 1.38f), s * .35f, hdr(hexc(0x40c0ff), 2.5f)); b.circle(V2(c.x, c.y - s * 1.38f), s * .11f, hdr(hexc(0x60d0ff), 2.0f));
    b.rect(c.x - s * .75f, c.y + s * .05f, s * 1.5f, s * .3f, g); b.rect(c.x - s * .6f, c.y - s * .05f, s * 1.2f, s * .14f, red);
    b.rect(c.x - s * .85f, c.y - s * .4f, s * .25f, s * .55f, g); b.rect(c.x + s * .6f, c.y - s * .4f, s * .25f, s * .55f, g);
    b.circle(V2(c.x - s * .72f, c.y - s * .42f), s * .1f, hdr(hexc(0xff3050), 1.8f)); b.circle(V2(c.x + s * .72f, c.y - s * .42f), s * .1f, hdr(hexc(0x30ff80), 1.8f));
    b.rect(c.x - s * .7f, c.y + s * .35f, s * .18f, s * .6f, gd); b.rect(c.x + s * .52f, c.y + s * .35f, s * .18f, s * .6f, gd);
    b.H(c.x, c.y - s * 1.0f, s * .5f, "X", g, 1);
}

static void drawBodies(Batch& b, const View& v, float camAlt, float time, bool immortal) {
    float ca = tmax(camAlt, 10.0f);
    for (int m = 10; m < NMILE; m++) {
        float H = MILES[m].need, d = logf(H) - logf(ca), y = v.VH * .5f - d * v.VH * 1.8f, R = v.VH * (m == 14 ? .22f : m == 13 ? .45f : m == 12 ? .38f : .3f);
        if (y - R * 2.5f > v.VH || y + R * 2.5f < 0) continue;
        float x = v.VW * (m == 10 ? .74f : m == 11 ? .26f : m == 12 ? .72f : m == 13 ? .35f : .5f); v2 c = V2(x, y); v2 L = dir(-.6f);   // light from the upper right
        if (m == 10) {
            b.glow(c, R * 1.5f, C4(.8f, .82f, .9f, .25f)); b.circleG(c + L * (R * .2f), R, hexc(0xd8dce4), hexc(0x8a8e98));
            for (int i = 0; i < 12; i++) { u32 h = hash32(i * 17 + 3); v2 o = V2(h01(h) * 2 - 1, h01(hash32(h)) * 2 - 1) * (R * .62f); float rr = R * (.05f + .1f * h01(hash32(h + 5))); b.circle(c + o, rr, hexc(0x9a9ea8)); b.circle(c + o + V2(rr * .15f, -rr * .15f), rr * .8f, hexc(0xb0b4bc)); }
            b.H(c.x, c.y - R * .1f, R * .35f, "X", C4(1, 1, 1, .3f), 1);
        }
        if (m == 11) {
            b.glow(c, R * 1.5f, C4(1.2f, .5f, .3f, .28f)); b.circleG(c + L * (R * .2f), R, hexc(0xe0703a), hexc(0x8a2e14));
            b.ellipse(c + V2(-R * .2f, R * .1f), R * .5f, R * .2f, hexc(0x9a3a1c), .4f); b.ellipse(c + V2(R * .3f, -R * .35f), R * .3f, R * .12f, hexc(0x9a3a1c), -.3f); b.ellipse(c + V2(0, -R * .86f), R * .32f, R * .1f, hexc(0xf6f0ea));
            for (int i = 0; i < 5; i++) { v2 dp = c + V2(-R * .3f + i * R * .12f, R * .35f); b.circle(dp, R * .03f, hdr(hexc(0xfff0c0), 2.5f)); }
        }
        if (m == 12) {
            b.glow(c, R * 1.4f, C4(1.1f, .8f, .5f, .22f)); b.circleG(c + L * (R * .2f), R, hexc(0xe8b07a), hexc(0x9a6030));
            for (int i = -4; i <= 4; i++) { float yy = i * R * .2f, hw = sqrtf(tmax(0.0f, R * R - yy * yy)) * .98f; if (i % 2) b.rect(c.x - hw, c.y + yy - R * .06f, hw * 2, R * .1f, hexc(0xb07040, .8f)); }
            b.ellipse(c + V2(R * .3f, R * .3f), R * .16f, R * .09f, hexc(0xb03020));
            b.ringE(c, R * 1.7f, R * .25f, R * .06f, hexc(0xd8c8a8, .5f), -.15f);
            b.H(c.x, c.y - R * .2f, R * .5f, "X", C4(1, 1, 1, .35f), 1);
        }
        if (m == 13) {
            b.glow(c, R * 1.3f, C4(.8f, .5f, 1.2f, .35f)); b.glow(c, R * .3f, hdr(hexc(0xfff0ff), 2.5f));
            for (int i = 0; i < 420; i++) { float t = i / 420.0f, arm = (i % 3) * 2 * PI / 3, a = t * 9 + arm + time * .05f, rr = R * t; u32 h = hash32(i); v2 o = dir(a) * rr + V2(h01(h) - .5f, h01(hash32(h)) - .5f) * (R * .12f);
                b.circle(c + V2(o.x, o.y * .5f), 1.2f + 2.2f * (1 - t), hdr(mixc(hexc(0xffffff), hexc(0xb060ff), t), 1.6f - t * .8f)); }
        }
        if (m == 14) { drawThrone(b, c, R, time); if (!immortal) b.H(c.x, c.y + R * 1.15f, 20, "MORTALS NOT ADMITTED", hexc(0xff5050), 1); }
    }
}

// everything behind the flight plane, in order
static void drawScenery(Batch& b, const View& v, float camAlt, float time, bool immortal) {
    drawBodies(b, v, camAlt, time, immortal);
    float earthT = smooth01((camAlt - 1800) / 4200);
    if (earthT < 1) {
        float a = 1;
        drawBgClouds(b, v, 1800, a);
        drawLayer(b, v, 9000, farH, 0, .55f, a, true);
        drawLayer(b, v, 2200, midH, 1, .32f, a, false); drawSkyline(b, v, 2200, .32f, a);
        drawLayer(b, v, 450, nearH, 2, .16f, a, false); drawNearShapes(b, v, 450, .16f, a);
        drawLayer(b, v, 110, fieldH, 3, .05f, a, false);
        drawGiga(b, v); drawStarbase(b, v, time);
        drawDecor(b, v, time, 0);
        drawHome(b, v);
        static const char* WN[4] = { "WELCOME TO CANADA", "SILICON VALLEY", "TEXAS", "THE GULF" }; static const char* WT[4] = { "1989", "1995", "2020", "THE SEA" };
        static const u32 WC[4] = { 0xb02020, 0x2a5aa0, 0x8a3a20, 0x1a5a8a };
        for (int i = 0; i < 4; i++) drawSign(b, v, BEDGE[i] + 18, 4, WT[i], WN[i], hexc(WC[i]));
        drawGround(b, v, time);
        drawDecor(b, v, time, 1);
    }
    drawEarth(b, v, camAlt, time);
}
