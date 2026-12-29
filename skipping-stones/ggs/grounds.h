// grounds.h - the height functions of the other projects, taken over number for number: the same hashes, the same octaves, the same
// constants. Each one is a plain function of a place and a seed, so it can be plugged into a node world like any other noise.
#pragma once
#include "base.h"
#include "brycegen.h"
#include <string>

namespace grounds {
// ---- the dialects of value noise found in the projects
enum { H_MIX, H_MUL, H_MULF, H_MUL16, H_DINGLE, H_MEE, H_XZ, H_SKI };
static inline float cellHash(int kind, int x, int y, u32 s) {
    u32 h;
    switch (kind) {
    case H_MIX: return (hash2(x, y, s) >> 8) * (1 / 16777216.0f);
    case H_MUL:
    case H_MULF:
    case H_MUL16:
        h = (u32)x * 374761393u + (u32)y * 668265263u + s * 2246822519u;
        h = (h ^ h >> 13) * 1274126177u;
        h ^= h >> 16;
        return kind == H_MUL ? (h >> 8) * (1 / 16777216.0f) : kind == H_MULF ? h * (1 / 4294967296.0f) : (h & 0xffff) / 65535.0f;
    case H_DINGLE:
        h = (u32)x * 374761393u + (u32)y * 668265263u;
        h = (h ^ h >> 13) * 1274126177u;
        h ^= h >> 16;
        return (h & 0xffffff) / 16777216.0f;
    case H_MEE:
        h = (u32)x * 374761393u + (u32)y * 668265263u + s * 2147483647u + 1013904223u;
        h = (h ^ h >> 13) * 1274126177u;
        h ^= h >> 16;
        return (h & 0xffffff) / 16777216.0f;
    case H_XZ: // the block games hash three numbers, with the height left at 0
        h = s ^ (u32)x * 0x27d4eb2du ^ (u32)y * 0x9E3779B1u;
        h ^= h >> 15;
        h *= 0x85ebca6bu;
        h ^= h >> 13;
        h *= 0xc2b2ae35u;
        h ^= h >> 16;
        return (h >> 8) * (1 / 16777216.0f);
    default: return (hash2(x, y, s) & 0xffffff) / 16777216.0f;
    }
}
static float vn(int kind, float x, float y, u32 s) {
    float fx = floorf(x), fy = floorf(y), u = x - fx, v = y - fy;
    int i = (int)fx, j = (int)fy;
    u = u * u * (3 - 2 * u);
    v = v * v * (3 - 2 * v);
    return lerpf(lerpf(cellHash(kind, i, j, s), cellHash(kind, i + 1, j, s), u), lerpf(cellHash(kind, i, j + 1, s), cellHash(kind, i + 1, j + 1, s), u), v);
}
static float fbm(int kind, float x, float y, u32 s, int oct, u32 salt, float ox = 0, float oy = 0) {
    float sum = 0, a = .5f, n = 0;
    for (int i = 0; i < oct; i++) {
        sum += vn(kind, x, y, s + i * salt) * a;
        n += a;
        a *= .5f;
        x = x * 2.03f + ox;
        y = y * 2.03f + oy;
    }
    return sum / n;
}
static float mix4(float x, float y, u32 s, int oct = 4) { return fbm(H_MIX, x, y, s, oct, 101); } // divers, pevil
static float flie4(float x, float y, u32 s, int oct) { return fbm(H_MIX, x, y, s, oct, 31, 7.1f, -3.7f); }
// awalk and carland: over doubles, with the smoother curve
static float vnD(double x, double y, u32 s) {
    double fx = floor(x), fy = floor(y);
    int i = (int)(long long)fx, j = (int)(long long)fy;
    float u = (float)(x - fx), v = (float)(y - fy);
    u = u * u * u * (u * (u * 6 - 15) + 10);
    v = v * v * v * (v * (v * 6 - 15) + 10);
    return lerpf(lerpf(cellHash(H_MIX, i, j, s), cellHash(H_MIX, i + 1, j, s), u), lerpf(cellHash(H_MIX, i, j + 1, s), cellHash(H_MIX, i + 1, j + 1, s), u), v);
}
static float fbmD(double x, double y, u32 s, int oct) {
    float sum = 0, a = .5f, n = 0;
    for (int i = 0; i < oct; i++) {
        sum += a * vnD(x, y, s + i * 1013);
        n += a;
        a *= .5f;
        x = x * 2.03 + 17.1;
        y = y * 2.03 - 9.7;
    }
    return sum / n;
}
static float ridgedD(double x, double y, u32 s, int oct) {
    float sum = 0, a = .5f, n = 0, w = 1;
    for (int i = 0; i < oct; i++) {
        float v = 1 - fabsf(vnD(x, y, s + i * 7919) * 2 - 1);
        v *= v;
        sum += a * v * w;
        w = clampf(v * 1.6f, 0, 1);
        n += a;
        a *= .5f;
        x = x * 2.1 + 3.3;
        y = y * 2.1 - 5.1;
    }
    return sum / n;
}

// ---- murk, and multiplayer64 after it: gradient noise that repeats every 512 m
static float murkNoise(float x, float y, int per, u32 sd) {
    auto fade = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); };
    auto grad = [](u32 h, float gx, float gy) {
        float a = (h & 0xffff) * (2 * PI / 65536.0f);
        return cosf(a) * gx + sinf(a) * gy;
    };
    int ix = (int)floorf(x), iy = (int)floorf(y), x0 = ((ix % per) + per) % per, y0 = ((iy % per) + per) % per, x1 = (x0 + 1) % per, y1 = (y0 + 1) % per;
    float fx = x - ix, fy = y - iy, u = fade(fx), v = fade(fy);
    return lerpf(lerpf(grad(hash2(x0, y0, sd), fx, fy), grad(hash2(x1, y0, sd), fx - 1, fy), u),
                 lerpf(grad(hash2(x0, y1, sd), fx, fy - 1), grad(hash2(x1, y1, sd), fx - 1, fy - 1), u), v) * 1.5f;
}
static float murk(float x, float z, u32 s, bool frost) {
    if (frost) s = s * 31u + 7u;
    float u = x / 512, v = z / 512, wu = u + .035f * murkNoise(u * 4, v * 4, 4, s + 11), wv = v + .035f * murkNoise(u * 4, v * 4, 4, s + 12);
    float h = murkNoise(wu * 4, wv * 4, 4, s + 1) * 19 + murkNoise(wu * 8, wv * 8, 8, s + 2) * 10 + murkNoise(u * 20, v * 20, 20, s + 3) * 2.2f;
    return h * (frost ? 1.2f : 1.0f) + murkNoise(u * 64, v * 64, 64, s + 4) * .35f;
}
static float murkHills(double x, double z, u32 s) { return murk((float)x, (float)z, s, false); }
static float murkFrost(double x, double z, u32 s) { return murk((float)x, (float)z, s, true); }

// ---- carpet: repeats every 384 m
static float carpetF(float x, float z, int P, u32 s, int oct = 4) {
    float sum = 0, a = .5f, n = 0;
    for (int i = 0; i < oct; i++) {
        float u = x / 384 * P, v = z / 384 * P, fx = floorf(u), fy = floorf(v), p = u - fx, q = v - fy;
        auto w = [&](int k) { return ((k % P) + P) % P; };
        int x0 = w((int)fx), y0 = w((int)fy), x1 = w((int)fx + 1), y1 = w((int)fy + 1);
        u32 sd = s + i * 1013;
        p = p * p * (3 - 2 * p);
        q = q * q * (3 - 2 * q);
        sum += a * lerpf(lerpf(cellHash(H_MUL, x0, y0, sd), cellHash(H_MUL, x1, y0, sd), p), lerpf(cellHash(H_MUL, x0, y1, sd), cellHash(H_MUL, x1, y1, sd), p), q);
        n += a;
        a *= .5f;
        P *= 2;
    }
    return sum / n;
}
static float carpetLand(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, r = 1 - fabsf(2 * carpetF(x, z, 5, s + 77, 3) - 1);
    return (carpetF(x, z, 3, s, 5) - .42f) * 70 + r * r * 18 - 4;
}
static float carpetCave(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz;
    auto ridge = [&](int P, u32 sd) { return 1 - fabsf(2 * carpetF(x, z, P, sd, 3) - 1); };
    float o = tmax(smooth(.44f, .56f, carpetF(x, z, 6, s + 5, 3)), tmax(smooth(.82f, .9f, ridge(4, s + 9)), smooth(.85f, .92f, ridge(5, s + 13))));
    float base = (carpetF(x, z, 3, s + 1, 3) - .5f) * 12, gap = o * (26 + 18 * carpetF(x, z, 8, s + 3, 2)), h = base + 1 - gap * .22f + (carpetF(x, z, 24, s + 4, 2) - .5f) * 2.5f * o;
    float lake = smooth(.54f, .62f, carpetF(x, z, 4, s + 41, 3)) * smooth(.3f, .7f, o), river = tmax(smooth(.93f, .97f, ridge(3, s + 57)), smooth(.95f, .98f, ridge(4, s + 63)));
    h = lerpf(h, tmin(h, -8.0f), lake);
    h = lerpf(h, tmin(h, -7.0f), river);
    return h + (1 - o) * 20; // the solid rock between the chambers, so the plan of the caves can be seen without their roof
}

// ---- coastr: six biomes over the same three noises
static float coastF(float x, float z, int oct, u32 s) {
    float sum = 0, a = 1, n = 0;
    for (int i = 0; i < oct; i++) {
        sum += (vn(H_MULF, x, z, s + i * 101) * 2 - 1) * a;
        n += a;
        a *= .5f;
        x = x * 2.03f + 17.1f;
        z = z * 2.03f - 9.3f;
    }
    return sum / n;
}
template <int B> static float coastr(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, base = coastF(x * .0021f, z * .0021f, 4, s), det = coastF(x * .012f, z * .012f, 3, s + 7), rid = 1 - fabsf(coastF(x * .0042f, z * .0042f, 3, s + 3));
    rid *= rid;
    auto st = [](float a, float b, float q) { return smooth(a, b, q); };
    if (B == 0) return 10 + 30 * base + 4 * det;
    if (B == 1) {
        float m = 14 + 34 * base + 18 * rid, f = floorf(m / 13);
        return f * 13 + st(.7f, 1, m / 13 - f) * 13 + 1.5f * det;
    }
    if (B == 2) return 16 + 40 * base + 75 * rid + 6 * det;
    if (B == 3) return 2 + floorf((base * .5f + .5f) * 5) * 9 + 1.5f * det;
    if (B == 4) return 6 + 38 * base + 50 * rid + 9 * det;
    return 14 + 36 * base + 6 * det;
}

// ---- dingle: a hollow with a stream through it
static float dingle(double dx, double dz, u32) {
    float x = (float)dx, z = (float)dz, r = sqrtf(x * x + z * z), dc = z - (12 * sinf(x / 37) - 6);
    return 26 - 26 * (1 - smooth(30, 135, r)) + (vn(H_DINGLE, x / 23, z / 23, 0) - .5f) * 3.2f + (vn(H_DINGLE, x / 7.1f, z / 7.1f, 0) - .5f) * .7f - 1.3f * expf(-dc * dc / 5) * smooth(64, 46, r);
}

// ---- divers: places to jump out of a plane over
static float diversFarm(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, h = 25 + 70 * mix4(x / 1400, z / 1400, s, 4) + 10 * mix4(x / 260, z / 260, s + 9, 3), d = fabsf(z - (520 * sinf(x / 1300) + 950 + 120 * sinf(x / 410)));
    return d < 140 ? lerpf(-8, h, smooth(28, 140, d)) : h;
}
static float diversMesa(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, n = mix4(x / 1100, z / 1100, s, 4), h = 30 + 25 * mix4(x / 420, z / 420, s + 3, 3) + smooth(.54f, .57f, n) * 210 + smooth(.66f, .685f, n) * 130;
    return h - smooth(.86f, .95f, 1 - fabsf(2 * mix4(x / 900 + 40, z / 900, s + 7, 3) - 1)) * 55;
}
static float diversIsles(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, h = (mix4(x / 1500, z / 1500, s, 5) - .53f) * 1100 + 14 * mix4(x / 200, z / 200, s + 5, 2), d = sqrtf(x * x + z * z);
    return tmax(-45.0f, tmax(h, lerpf(18, -40, smooth(260, 640, d)) + 6 * mix4(x / 90, z / 90, s + 2, 2)));
}
static float diversPeaks(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, rg = 0, a = 1, f = 1.0f / 1500, n = 0;
    for (int i = 0; i < 5; i++) {
        float r = 1 - fabsf(2 * vn(H_MIX, x * f, z * f, s + i * 31) - 1);
        rg += r * r * a;
        n += a;
        a *= .5f;
        f *= 2.1f;
    }
    rg /= n;
    return 650 + 1700 * rg * rg + 80 * mix4(x / 300, z / 300, s + 11, 2);
}
static float diversCity(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, h = 6 + 8 * mix4(x / 2200, z / 2200, s, 3), d = fabsf(x - (700 * sinf(z / 2100) + 1350));
    return d < 90 ? lerpf(-8, h, smooth(40, 90, d)) : h;
}

// ---- flie: a 40 km island
static float flie(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, r = sqrtf(x * x + z * z) + (flie4(x / 6000, z / 6000, s + 5, 3) - .5f) * 5000, land = 1 - smooth(12500, 16500, r);
    float sea = smooth(-5200, -7600, x + (flie4(z / 4000, 3.3f, s + 7, 4) - .5f) * 3600);
    float hb = 30 + 260 * powf(flie4(x / 5200, z / 5200, s + 11, 6), 1.6f) * 1.6f;
    float mt = 1 - smooth(1800, 8500, sqrtf((x - 10200) * (x - 10200) / 1.44f + (z - 5200) * (z - 5200))), rn = 1 - fabsf(2 * flie4(x / 2600, z / 2600, s + 21, 5) - 1);
    float h = lerpf(-60, hb + mt * (700 + 1700 * rn * rn) * mt, smooth(0, 1, land * (1 - sea)));
    float di = sqrtf((x + 12500) * (x + 12500) + (z - 3800) * (z - 3800)) + (flie4(x / 1500, z / 1500, s + 31, 3) - .5f) * 1200, isl = 1 - smooth(1500, 3400, di);
    h = tmax(h, lerpf(-60, 20 + 140 * flie4(x / 1400, z / 1400, s + 33, 4) * smooth(1800, 600, di), isl));
    float dl = sqrtf((x + 5300) * (x + 5300) + (z + 8900) * (z + 8900)) + (flie4(x / 900, z / 900, s + 41, 3) - .5f) * 500;
    return lerpf(h, tmin(h, 56.0f), 1 - smooth(500, 1500, dl));
}

// ---- johnjohn: the meat. The sea of blood stands at 25
static float meatN(float x, float z, u32 s) { return vn(H_XZ, x, z, s) * 2 - 1; }
static float meatF(float x, float z, int oct, u32 s) {
    float sum = 0, a = 1, n = 0;
    for (int i = 0; i < oct; i++) {
        sum += meatN(x, z, s + i * 1013) * a;
        n += a;
        a *= .5f;
        x *= 2.03f;
        z *= 2.03f;
    }
    return sum / n;
}
static float johnjohn(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, n1 = meatF(x * .0105f, z * .0105f, 4, s), n2 = meatN(x * .033f + 40, z * .033f - 17, s + 7), n3 = meatF(x * .003f, z * .003f, 2, s + 99), bulge = tmax(0.0f, n2);
    bulge = bulge * bulge * 16;
    float h = 29 + n1 * 13 + bulge + n3 * 9, t = meatF(x * .0032f + 11, z * .0032f - 7, 3, s + 500), u = meatF(x * .0032f - 40, z * .0032f + 23, 3, s + 600);
    float gut = smooth(.12f, .24f, t), bone = smooth(-.14f, -.26f, t), tum = smooth(.15f, .28f, u) * (1 - gut) * (1 - bone), lump = tmax(0.0f, meatN(x * .09f, z * .09f, s + 13)), hT = h + lump * lump * 9 + 2;
    h = lerpf(h, 24.5f + n1 * 5 + bulge * .25f, gut);
    h = lerpf(h, 31 + 11 * smooth(-.1f, .15f, n2) + n1 * 6, bone);
    return clampf(lerpf(h, hT, tum), 4, 66) - 25;
}

// ---- mee-channel: a wood with a trail through it
static float meeF(float x, float y, u32 s) {
    float a = .5f, r = 0;
    for (int i = 0; i < 4; i++) {
        r += a * vn(H_MEE, x, y, s + i);
        x *= 2.03f;
        y *= 2.03f;
        a *= .5f;
    }
    return r;
}
static float mee(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, tx = 13 * sinf(z * .021f) + 5 * sinf(z * .049f + 1);
    auto raw = [&](float q) { return (meeF(q * .013f + 9, z * .013f, s + 3) - .47f) * 17 + (meeF(q * .06f, z * .06f, s + 7) - .47f) * 1.6f; };
    float d = fabsf(x - tx), k = smooth(1.5f, 11, d);
    return lerpf(raw(tx) * .75f - .10f, raw(x), k);
}

// ---- mindfuck-sp: the island, from its drawn coastline
static float mindfuck(double dx, double dz, u32) {
    static const float C[][2] = { { 100, 395 }, { 150, 352 }, { 220, 345 }, { 300, 372 }, { 380, 385 }, { 450, 370 }, { 505, 335 }, { 540, 300 }, { 565, 262 }, { 582, 210 }, { 590, 150 }, { 592, 100 }, { 600, 80 }, { 625, 82 }, { 660, 100 },
                                  { 700, 130 }, { 735, 170 }, { 765, 215 }, { 770, 245 }, { 745, 265 }, { 715, 290 }, { 690, 320 }, { 688, 360 }, { 705, 400 }, { 735, 430 }, { 745, 455 }, { 720, 485 }, { 740, 530 }, { 770, 575 }, { 810, 605 },
                                  { 860, 625 }, { 900, 645 }, { 925, 690 }, { 950, 760 }, { 975, 830 }, { 985, 880 }, { 960, 915 }, { 905, 925 }, { 860, 890 }, { 825, 835 }, { 790, 780 }, { 750, 745 }, { 700, 725 }, { 640, 720 }, { 580, 700 },
                                  { 520, 690 }, { 465, 710 }, { 420, 750 }, { 370, 775 }, { 300, 800 }, { 240, 830 }, { 180, 850 }, { 125, 845 }, { 95, 800 }, { 90, 720 }, { 100, 640 }, { 115, 560 }, { 120, 500 }, { 110, 450 } };
    const int N = sizeof C / sizeof C[0];
    float x = (float)dx, z = (float)dz, best = 1e9f;
    auto wx = [](float p) { return (p - 540) * .5f; };
    auto wz = [](float p) { return (p - 520) * .5f; };
    auto seg = [&](float ax, float az, float bx, float bz) {
        float ex = bx - ax, ez = bz - az, t = clampf(((x - ax) * ex + (z - az) * ez) / tmax(ex * ex + ez * ez, 1e-6f), 0, 1), px = ax + ex * t - x, pz = az + ez * t - z;
        return px * px + pz * pz;
    };
    bool in = false;
    for (int i = 0, j = N - 1; i < N; j = i++) {
        float ax = wx(C[j][0]), az = wz(C[j][1]), bx = wx(C[i][0]), bz = wz(C[i][1]);
        if (((az > z) != (bz > z)) && (x < (bx - ax) * (z - az) / (bz - az) + ax)) in = !in;
        best = tmin(best, seg(ax, az, bx, bz));
    }
    auto f = [](float a, float b, u32 s) { // this one was never divided by its total
        float sum = 0, k = .5f, q = 1;
        for (int i = 0; i < 4; i++) {
            sum += k * vn(H_MIX, a * q, b * q, s + i * 77);
            k *= .5f;
            q *= 2.03f;
        }
        return sum;
    };
    float sd = (in ? sqrtf(best) : -sqrtf(best)) + (f(x * .04f, z * .04f, 1) - .5f) * 9;
    if (sd < 0) return -1.2f - clampf(-sd * .16f, 0, 10) + (f(x * .05f, z * .05f, 9) - .5f) * 1.5f;
    float h = .6f + lerpf(clampf(sd / 28, 0, 1) * 5, clampf(sd / 7, 0, 1) * 7, smooth(640, 740, z / .5f + 520));
    static const float H[7][4] = { { 470, 560, 13, 75 }, { 230, 560, 9, 55 }, { 600, 670, 6, 40 }, { 880, 820, 10, 38 }, { 650, 170, 5, 45 }, { 600, 300, 4, 30 }, { 330, 700, 5, 40 } };
    for (auto& q : H) {
        float ex = x - wx(q[0]), ez = z - wz(q[1]);
        h += q[2] * expf(-(ex * ex + ez * ez) / (q[3] * q[3])) * smooth(0, 14, sd);
    }
    h += (f(x * .03f, z * .03f, 3) - .5f) * 3 * smooth(0, 20, sd) + (f(x * .15f, z * .15f, 4) - .5f) * .8f;
    float beach = sqrtf(tmin(seg(wx(160), wz(352), wx(530), wz(318)), seg(wx(718), wz(480), wx(800), wz(605))));
    return lerpf(h, .35f + sd * .07f, (1 - smooth(14, 34, beach)) * (1 - smooth(10, 30, sd)));
}

// ---- pevil: hills with a pit in the middle and mountains round the outside
static float pevil(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz, h = mix4(x / 95 + 3.1f, z / 95 - 7.2f, 1234 + s, 4) * 26 - 11 + mix4(x / 23, z / 23, 777 + s, 3) * 3.5f, d = sqrtf(x * x + z * z);
    h += smooth(216, 254, tmax(fabsf(x), fabsf(z))) * 38;
    float mid = mix4(3.1f, -7.2f, 1234 + s, 4) * 26 - 11 + mix4(0, 0, 777 + s, 3) * 3.5f;
    h = lerpf(h, mid, smooth(40, 22, d));
    return h - smooth(16, 0, d) * 3.5f + smooth(10, 15, d) * smooth(22, 16, d) * 1.8f;
}

// ---- skiibal: a mountainside that never ends, falling to the south
static float skiibal(double dx, double dz, u32 seed) {
    float x = (float)dx, z = (float)dz;
    auto n2 = [&](float a, float b, u32 s) { return vn(H_SKI, a, b, s * 2654435761u ^ seed); };
    auto f2 = [&](float a, float b, u32 s, int oct) {
        float k = .5f, t = 0, n = 0;
        for (int i = 0; i < oct; i++) {
            n += n2(a, b, s + i * 101) * k;
            t += k;
            a *= 2.03f;
            b *= 2.03f;
            k *= .5f;
        }
        return n / t;
    };
    float o = (seed % 97) * .37f, w = smooth(0, 150, z);
    float px = 62 * sinf(z / 250 + o) - 62 * sinf(o) + 40 * sinf(z / 125 + 1.3f + o) - 40 * sinf(1.3f + o) + w * 16 * sinf(z / 70 + .4f + o * 2);
    float pc = -62 / (250.0f * 250) * sinf(z / 250 + o) - 40 / (125.0f * 125) * sinf(z / 125 + 1.3f + o) - w * 16 / (70.0f * 70) * sinf(z / 70 + .4f + o * 2);
    float q = x - px, a = fabsf(q), h = -.44f * z - 26 * n2(z / 240, 0, 11);
    h += a < 110 ? .0034f * q * q : .0034f * 110 * 110 + .0034f * 220 * 85 * (1 - expf(-(a - 110) / 85));
    if (a > 80) h += smooth(80, 230, a) * 46 * (n2(x / 95, z / 95, 61) - .5f);
    h += 7 * f2(x / 80, z / 80, 21, 2) - 30 * pc * 18 * tanhf(q / 18) + 16 * f2(x / 38, z / 38, 31, 3) * smooth(24, 70, a);
    return h + .35f * sinf(x * .36f) * sinf(z * .28f) * smooth(.55f, .72f, n2(z / 110, 0, 41)) * (1 - smooth(12, 22, a));
}

// ---- warr: battlefields, the same from both sides
static float warrV(float x, float z, u32 s) {
    float i = x / 2.5f, j = z / 2.5f;
    return .5f * (fbm(H_MIX, i * .045f, j * .045f, s, 5, 977) + fbm(H_MIX, (96 - i) * .045f, (96 - j) * .045f, s, 5, 977));
}
template <int K> static float warr(double dx, double dz, u32 s) {
    static const float AMP[6] = { 3.5f, 16, 6, 7, 26, 9 };
    float x = (float)dx, z = (float)dz, v = warrV(x, z, s);
    if (K == 1 || K == 4) v = v * v * 1.6f;
    float h = v * AMP[K];
    if (K == 2) {
        u32 r = s * 2654435761u + 7;
        if (!r) r = 1;
        float a = 18 + 10 * rnd01(r), k = 1 + (float)(int)(rnd01(r) * 2), d = fabsf(z - (120 + a * sinf(2 * PI * k * (x - 120) / 240)));
        if (d < 14) h -= 3.5f * (1 - d / 14);
    }
    return K == 5 ? h - AMP[5] * .32f : h;
}

// ---- satisfy: a plot of blocks with hills round it
static float satisfy(double x0, double z0, u32 s) {
    float x = floorf((float)x0) + 128, z = floorf((float)z0) + 128, a = (x - 128) / 128, b = (z - 128) / 128;
    float h = (meatN(x / 46, z / 46, s) * 3.2f + meatN(x / 17, z / 17, s + 5) * 1.1f) * smooth(.06f, .35f, sqrtf(a * a + b * b));
    return floorf(h + smooth(.66f, .98f, tmax(fabsf(a), fabsf(b))) * (13 + 9 * meatN(x / 24, z / 24, s + 9)));
}

// ---- realn: low bumps under the grass. The strongest biome's, 1.5 m
static float realn(double x, double z, u32 s) {
    float n = clampf((fbm(H_MUL, (float)x * .07f, (float)z * .07f, s ^ 0x51edu, 3, 1013, 17.1f, 9.7f) - .38f) * 2.4f, 0, 1);
    return 1.5f * n * n * (3 - 2 * n);
}

// ---- rts: 128 x 128 cells of deep water to rock. A cell is 4 m here
static float rtsF(float x, float y, u32 s) {
    float v = 0, a = .5f, t = 0;
    for (int o = 0; o < 4; o++) {
        v += vn(H_MUL16, x, y, s + o * 101) * a;
        t += a;
        x *= 2.03f;
        y *= 2.03f;
        a *= .5f;
    }
    return v / t;
}
static float rts(double dx, double dz, u32 s) {
    float x = (float)dx / 4, z = (float)dz / 4, h = rtsF(x / 34, z / 34, s), m = smooth(.52f, .68f, rtsF(x / 30, z / 30, s + 555));
    float e = tmax(-.3f, h - .35f) * 24, st = 3.2f, f = floorf(m * 14 / st), up = f * st + smooth(.62f, 1, m * 14 / st - f) * st;
    return e + up * smooth(.36f, .44f, h);
}

// ---- carland: a whole country, before its roads are cut in
static float carland(double x, double z, u32 s) {
    double wx = (fbmD(x / 2300, z / 2300, s + 14, 2) - .5) * 1700, wz = (fbmD(x / 2300 + 57.3, z / 2300 - 11.9, s + 15, 2) - .5) * 1700;
    auto map = [&](double size, int oct, u32 salt, double warp) { return fbmD((x + wx * warp) / size + salt * 3.17, (z + wz * warp) / size, s + salt, oct); };
    float home = (float)exp(-(x * x + z * z) / (2400.0 * 2400.0)), cont = map(9000, 4, 1, 1) + home * .4f, mount = smooth(.54f, .7f, map(6500, 4, 2, 1)) * (1 - home);
    float desert = smooth(.53f, .6f, map(8000, 3, 3, .8)) * smooth(.55f, .47f, map(5200, 3, 4, 1)) * (1 - mount);
    float h = lerpf(22 + 70 * (fbmD(x / 2800, z / 2800, s + 10, 3) - .5f) + mount * 320 * fbmD(x / 4500, z / 4500, s + 11, 3), -45, smooth(.37f, .31f, cont));
    float d = 32 * (fbmD(x / 420, z / 420, s + 20, 4) - .5f);
    if (mount > .001f) d += mount * mount * (300 * ridgedD(x / 1300, z / 1300, s + 21, 5) - 70);
    if (desert > .001f) {
        float f = fbmD(x / 1000, z / 1000, s + 22, 3), mesa = smooth(.585f, .6f, f) * 32 + smooth(.665f, .675f, f) * 24, dune = 3 * sinf((float)fmod(x * .021 + z * .013, 6.2831853)) * vnD(x / 200, z / 200, s + 23);
        d = lerpf(d, d * .35f + mesa + dune, desert);
    }
    return h + d;
}

// ---- awalk: what grows up beside its roads. The road here is one long bend to the south
enum { AW_DESERT, AW_FOREST, AW_MOUNTAIN, AW_COAST, AW_CANYON, AW_CITY, AW_LAVA, AW_SWAMP };
template <int R> static float awalk(double x, double z, u32 seed) {
    static const float UP[8] = { 40, 40, 40, 13, 40, 24, 17, 4 }, EASE[8] = { 34, 24, 22, 16, 14, 20, 18, 11 };
    float rx = 70 * sinf((float)z / 160) + 24 * sinf((float)z / 71 + 1), off = (float)x - rx, sl = 70.0f / 160 * cosf((float)z / 160) + 24.0f / 71 * cosf((float)z / 71 + 1), d = fabsf(off) / sqrtf(1 + sl * sl), side = clampf(off / 12, -1, 1), yi = UP[R];
    float n = fbmD(x / 210, z / 210, seed + 5, 4), n2 = fbmD(x / 60, z / 60, seed + 9, 3), h;
    if (R == AW_DESERT) {
        float m = vnD(x / 260, z / 260, seed + 21), mesa = smooth(.60f, .655f, m) * smooth(110, 200, d);
        h = yi - 3 + (n - .42f) * 34 * smooth(20, 200, d) + (n2 - .5f) * 5 + mesa * (38 + 34 * .5f) + smooth(.52f, .60f, m) * 9 * smooth(80, 160, d);
    } else if (R == AW_FOREST) h = yi + (n - .40f) * 95 * smooth(14, 260, d) + (n2 - .45f) * 9 * smooth(12, 40, d) + side * .10f * tmin(d, 90.0f);
    else if (R == AW_MOUNTAIN) {
        float k = clampf((vnD(x / 900, z / 900, seed + 33) - .5f) * 7, -1, 1), u = k * side * tmin(d, 420.0f), rg = ridgedD(x / 240, z / 240, seed + 3, 4);
        h = yi + (u > 0 ? u * .62f + rg * 95 * smooth(30, 260, d) : u * .50f + rg * 34 * smooth(60, 300, d)) + (n2 - .5f) * 12 * smooth(12, 50, d);
    } else if (R == AW_COAST) {
        float cl = 30 + 60 * vnD(x / 170, z / 170, seed + 41);
        h = yi + (n - .36f) * 120 * smooth(30, 330, d) + (n2 - .45f) * 8 * smooth(12, 40, d);
        if (side > 0) {
            float st = vnD(x / 34, z / 34, seed + 77);
            h = lerpf(yi + (n2 - .4f) * 7, -9, smooth(cl, cl + 34, d));
            if (d > cl + 45 && st > .80f) h += (st - .80f) * 120;
        }
    } else if (R == AW_CITY) h = yi + (n - .42f) * 14 * smooth(60, 320, d);
    else if (R == AW_LAVA) {
        h = yi + (n - .42f) * 62 * smooth(24, 260, d) + (n2 - .5f) * 10 * smooth(13, 45, d) + ridgedD(x / 300, z / 300, seed + 3, 4) * 75 * smooth(110, 420, d);
        h = lerpf(h, -7, smooth(.56f, .66f, vnD(x / 180, z / 180, seed + 61)) * smooth(26, 90, d));
    } else if (R == AW_SWAMP) {
        h = lerpf(yi, 1.3f + (n - .42f) * 10, smooth(18, 120, d)) + (n2 - .5f) * 2.2f * smooth(12, 40, d);
        h = lerpf(h, -1.8f, smooth(.44f, .55f, vnD(x / 85, z / 85, seed + 61)) * smooth(15, 34, d));
    } else {
        float w = 24 + 46 * vnD(x / 190, z / 190, seed + 51), q = smooth(w, w + 42, d) * (46 + 40 * n), f = floorf(q / 13);
        q = lerpf(q, f * 13 + 13 * smooth(.55f, 1, q / 13 - f), .85f);
        h = yi + q + (n2 - .5f) * 6 + (n - .5f) * 40 * smooth(120, 400, d);
    }
    return lerpf(yi - .75f, h, smooth(14.5f, 14.5f + EASE[R], d));
}

// ---- crabfox: the islands on its world map. Their radius is 30 there
enum { CF_JUNGLE, CF_DESERT, CF_SNOW, CF_CITY, CF_CLOUD, CF_SPACE };
template <int B> static float crabfox(double dx, double dz, u32 seed) {
    float x = (float)dx, z = (float)dz, a = atan2f(z, x), s = (float)(seed % 97), sd = (float)(seed % 31);
    float u = sqrtf(x * x + z * z) / (30 * (1 + .14f * sinf(3 * a + s) + .08f * sinf(5 * a + s * 1.7f) + .05f * sinf(8 * a + s * .3f)));
    if (u >= 1) return tmax(-6.0f, .25f - (u - 1) * (B == CF_CLOUD ? 25 : B == CF_SPACE ? 50 : 14));
    float in = 1 - u, beach = .25f + .5f * smooth(1, .82f, u);
    if (B == CF_JUNGLE) {
        float hills = beach + smooth(.8f, .45f, u) * (2.5f + 3.5f * powf(in, 1.3f) * (.75f + .35f * sinf(a * 4 + sd))), vc = clampf((.46f - u) / .37f, 0, 1), rib = fabsf(fmodf(a * 11 / (2 * PI) + 100, 1.0f) - .5f) * 2;
        return hills + 11.5f * powf(vc, 1.45f) + (rib - .5f) * 2.2f * vc * (1 - vc) * 3 + sinf(a * 5 + sd) * .9f * vc * (1 - vc) * 3 + sinf(a * 7 + sd) * .45f * vc * vc - 5.5f * smooth(.086f, .062f, u);
    }
    if (B == CF_DESERT) {
        float dune = sinf(u * 13 + a * 3 + sd) * .5f + .5f;
        return beach + smooth(.85f, .55f, u) * (1.2f + 1.4f * dune * dune) + smooth(.42f, .36f, u) * 3.5f * (.8f + .2f * sinf(a * 2 + sd));
    }
    if (B == CF_SNOW) return beach + smooth(.82f, .55f, u) * 1.5f + 17 * powf(tmax(0.0f, in - .15f), 2.0f) * (.85f + .25f * sinf(a * 5 + sd));
    if (B == CF_CITY) return beach + smooth(.86f, .78f, u) * 1.6f;
    if (B == CF_CLOUD) return beach + smooth(.95f, .6f, u) * (2.2f + 1.6f * (fabsf(sinf(a * 7 + sd)) * .6f + fabsf(sinf(u * 9 + a * 2)) * .5f) + 2 * in);
    float cr = sinf(u * 17 + a * 4 + sd);
    return beach + smooth(.85f, .55f, u) * (2.4f + 1.2f * in) - (cr > .75f ? (cr - .75f) * 5 : 0);
}

// ---- muskism: hills drawn from the side in layers. Its near layer runs across, one row behind the other
static float musk1(float x) {
    auto h = [](u32 q) {
        q ^= q >> 16;
        q *= 0x7feb352du;
        q ^= q >> 15;
        q *= 0x846ca68bu;
        q ^= q >> 16;
        return (q >> 8) / 16777216.0f;
    };
    float i = floorf(x), f = x - i;
    u32 a = (u32)(int)i;
    return lerpf(h(a * 0x9E3779B1u + 17u), h((a + 1u) * 0x9E3779B1u + 17u), f * f * (3 - 2 * f));
}
static float muskF(float x) { return musk1(x) * .55f + musk1(x * 2.13f + 5.2f) * .28f + musk1(x * 4.37f + 11.7f) * .17f; }
static float muskism(double dx, double dz, u32 s) {
    float x = (float)dx, z = (float)dz / 60, row = floorf(z), f = z - row;
    auto layer = [&](float r) {
        float X = x + r * 317.7f + (s % 1000) * 41.0f;
        return 12 + 22 * muskF(X / 140 + 13) + 6 * muskF(X / 35 + 2);
    };
    return lerpf(layer(row), layer(row + 1), f * f * (3 - 2 * f));
}

// ---- Bryce: a whole world, 40 km of it to go round in with east and south. The middle is where its first world starts you
static const int BRYCE_X = -43379, BRYCE_Z = 2028;
static float bryce(double x, double z, u32 s) {
    static thread_local brycegen::Gen g;
    g.seed = s;
    return g.height((float)(x + BRYCE_X), (float)(z + BRYCE_Z));
}

struct Ground {
    const char *id, *name, *project;
    float loops;  // meters after which it repeats by itself, or 0
    bool centered; // one place, around the middle of the tile
    u32 seed;     // the one the game uses
    float (*f)(double x, double z, u32 seed);
};
static const Ground ALL[] = {
    { "murk-hills", "murk, hills", "murk", 512, false, 1, murkHills },
    { "murk-frost", "murk, frost", "murk", 512, false, 1, murkFrost },
    { "carpet-land", "carpet, land and sea", "carpet", 384, false, 1, carpetLand },
    { "carpet-cave", "carpet, cave floor", "carpet", 384, false, 1, carpetCave },
    { "coastr-meadow", "coastr, meadow", "coastr", 0, false, 1, coastr<0> },
    { "coastr-desert", "coastr, desert", "coastr", 0, false, 1, coastr<1> },
    { "coastr-tundra", "coastr, tundra", "coastr", 0, false, 1, coastr<2> },
    { "coastr-neon", "coastr, neon", "coastr", 0, false, 1, coastr<3> },
    { "coastr-volcano", "coastr, volcano", "coastr", 0, false, 1, coastr<4> },
    { "coastr-autumn", "coastr, autumn", "coastr", 0, false, 1, coastr<5> },
    { "dingle", "dingle, the hollow", "dingle", 0, true, 0, dingle },
    { "divers-farm", "divers, farmland", "divers", 0, true, 1201, diversFarm },
    { "divers-mesa", "divers, mesas", "divers", 0, true, 7713, diversMesa },
    { "divers-isles", "divers, isles", "divers", 0, true, 5150, diversIsles },
    { "divers-peaks", "divers, peaks", "divers", 0, true, 3307, diversPeaks },
    { "divers-city", "divers, city plain", "divers", 0, true, 9091, diversCity },
    { "flie", "flie, the island", "flie", 0, true, 0, flie },
    { "johnjohn", "johnjohn, the meat", "johnjohn", 0, false, 1337, johnjohn },
    { "mee-channel", "mee-channel, the wood", "mee-channel", 0, true, 0, mee },
    { "mindfuck-sp", "mindfuck, the island", "mindfuck-sp", 0, true, 0, mindfuck },
    { "pevil", "pevil, the pit", "pevil", 0, true, 0, pevil },
    { "skiibal", "skiibal, the mountain", "skiibal", 0, true, 1, skiibal },
    { "warr-plains", "warr, plains", "warr", 0, false, 1, warr<0> },
    { "warr-hills", "warr, hills", "warr", 0, false, 1, warr<1> },
    { "warr-river", "warr, river", "warr", 0, false, 1, warr<2> },
    { "warr-forest", "warr, forest", "warr", 0, false, 1, warr<3> },
    { "warr-highlands", "warr, highlands", "warr", 0, false, 1, warr<4> },
    { "warr-lakes", "warr, lakes", "warr", 0, false, 1, warr<5> },
    { "satisfy", "satisfy, the plot", "satisfy", 0, true, 1, satisfy },
    { "realn", "realn, bumps", "realn", 0, false, 1, realn },
    { "rts", "rts, the map", "rts", 0, false, 1, rts },
    { "carland", "carland, the country", "carland", 0, true, 1, carland },
    { "awalk-desert", "awalk, desert", "awalk", 0, true, 1, awalk<AW_DESERT> },
    { "awalk-forest", "awalk, forest", "awalk", 0, true, 1, awalk<AW_FOREST> },
    { "awalk-mountain", "awalk, mountain", "awalk", 0, true, 1, awalk<AW_MOUNTAIN> },
    { "awalk-coast", "awalk, coast", "awalk", 0, true, 1, awalk<AW_COAST> },
    { "awalk-canyon", "awalk, canyon", "awalk", 0, true, 1, awalk<AW_CANYON> },
    { "awalk-city", "awalk, city", "awalk", 0, true, 1, awalk<AW_CITY> },
    { "awalk-lava", "awalk, lava", "awalk", 0, true, 1, awalk<AW_LAVA> },
    { "awalk-swamp", "awalk, swamp", "awalk", 0, true, 1, awalk<AW_SWAMP> },
    { "crabfox-jungle", "crabfox, jungle island", "crabfox", 0, true, 1, crabfox<CF_JUNGLE> },
    { "crabfox-desert", "crabfox, desert island", "crabfox", 0, true, 1, crabfox<CF_DESERT> },
    { "crabfox-snow", "crabfox, snow island", "crabfox", 0, true, 1, crabfox<CF_SNOW> },
    { "crabfox-city", "crabfox, city island", "crabfox", 0, true, 1, crabfox<CF_CITY> },
    { "crabfox-cloud", "crabfox, cloud island", "crabfox", 0, true, 1, crabfox<CF_CLOUD> },
    { "crabfox-space", "crabfox, space island", "crabfox", 0, true, 1, crabfox<CF_SPACE> },
    { "muskism", "muskism, near hills", "muskism", 0, false, 1, muskism },
    { "bryce", "bryce, its first world", "bryce", 0, true, 1, bryce }, // new ones go last: files remember the number
};
static const int N = sizeof ALL / sizeof ALL[0];
static int find(const std::string& id) {
    for (int i = 0; i < N; i++)
        if (id == ALL[i].id) return i;
    return 0;
}
} // namespace grounds
