// themescene.h - the still life behind every theme mockup: a small CPU ray tracer. Not part of the game.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <thread>
#include <atomic>
#include <algorithm>

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return { x, y, z }; }
static inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline V3 operator*(V3 a, V3 b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
static inline V3 operator*(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { return a * (1 / (len(a) + 1e-9f)); }
static inline float cl(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
static inline float sstep(float a, float b, float x) { float t = cl((x - a) / (b - a)); return t * t * (3 - 2 * t); }
static inline V3 refl(V3 d, V3 n) { return d - n * (2 * dot(d, n)); }
static inline float toLin(float c) { return c <= .04045f ? c / 12.92f : powf((c + .055f) / 1.055f, 2.4f); }
static inline float toS(float c) { c = cl(c); return c <= .0031308f ? c * 12.92f : 1.055f * powf(c, 1 / 2.4f) - .055f; }
static inline V3 hx(unsigned h) { return { ((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f }; }
static inline V3 hl(unsigned h) { V3 c = hx(h); return { toLin(c.x), toLin(c.y), toLin(c.z) }; }

static inline float h2(int x, int y) { unsigned n = (unsigned)x * 374761393u + (unsigned)y * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; return ((n ^ (n >> 16)) & 0xffffff) / 16777215.f; }
static float vn(float x, float y) { float fx = floorf(x), fy = floorf(y); int i = (int)fx, j = (int)fy; float u = x - fx, v = y - fy; u = u * u * u * (u * (u * 6 - 15) + 10); v = v * v * v * (v * (v * 6 - 15) + 10); return mixf(mixf(h2(i, j), h2(i + 1, j), u), mixf(h2(i, j + 1), h2(i + 1, j + 1), u), v); }
static float fbm(float x, float y, int o = 5) { float s = 0, a = .5f; for (int i = 0; i < o; i++) { s += a * vn(x, y); float t = x * 1.6f - y * 1.2f + 7.3f; y = x * 1.2f + y * 1.6f + 3.1f; x = t; a *= .5f; } return s; }
// thin branching veins, 0..1
static float vein1(float x, float y, int o) { float wx = fbm(x * .8f + 11, y * .8f, 4), wy = fbm(x * .8f, y * .8f + 31, 4); return fbm(x * .6f + wx * 1.7f, y * .6f + wy * 1.7f, o) - .48f; }
static float veins(float x, float y, float sharp) { // divided by the slope, so a vein stays a thin line where the noise is flat
    const float e = .012f; float r = 0; for (int k = 0; k < 2; k++) { float s = k ? 1.9f : 1, X = x * s + k * 40, Y = y * s; float a = vein1(X, Y, 5), gx = (vein1(X + e, Y, 5) - a) / e, gy = (vein1(X, Y + e, 5) - a) / e; float d = fabsf(a) / (sqrtf(gx * gx + gy * gy) + .10f) / s; float w = sstep(.38f, .62f, fbm(x * .9f + 5 + k * 9, y * .9f, 3)); r += (k ? .35f : 1.f) * w * (expf(-d * sharp * 3.2f) + .16f * expf(-d * sharp * .45f)); } return cl(r); }

enum { W_PLAIN, W_MARBLE, W_CANDLES, W_SILK, W_PAPER, W_RIBS, W_DRAPE, W_FAN, W_TILES, W_STONE, W_PLAY };
struct SceneDef {
    int stand, wall; bool dark; V3 wallTop, wallBot, floorC, standC, standC2, metal, gem; float key, sky; float floorGloss; V3 vein;
    float cx, cy, zoom;   // where on the 1600x900 screen the ring stands, and its size
};

struct Gem { std::vector<V3> n; std::vector<float> d; };
static Gem g_gem; static const float GR = .5f, GY = 1.59f;
static void gemPlane(float az, float ang, float r, float y, bool up) { az *= 3.14159265f / 180; ang *= 3.14159265f / 180; V3 n = v3(sinf(ang) * cosf(az), up ? cosf(ang) : -cosf(ang), sinf(ang) * sinf(az)); g_gem.n.push_back(n); g_gem.d.push_back(n.y * y + sinf(ang) * r); }
static void makeGem() {
    gemPlane(0, 0, 0, .317f, true);
    for (int i = 0; i < 8; i++) { gemPlane(i * 45.f, 34, 1, .02f, true); gemPlane(i * 45.f + 22.5f, 20, .53f, .317f, true); gemPlane(i * 45.f, 40.8f, 1, -.02f, false); }
    for (int i = 0; i < 16; i++) { gemPlane(i * 22.5f + 11.25f, 36.3f, 1, .02f, true); gemPlane(i * 22.5f + 11.25f, 41.8f, 1, -.02f, false); gemPlane(i * 22.5f + 11.25f, 90, 1, 0, true); }
}
// ray in the stone's own space (radius 1). inside: nearest way out, otherwise the way in
static bool gemHit(V3 o, V3 d, bool inside, float& t, V3& n) {
    float t0 = -1e9f, t1 = 1e9f; int i0 = -1, i1 = -1;
    for (size_t i = 0; i < g_gem.n.size(); i++) { float dn = dot(d, g_gem.n[i]), h = g_gem.d[i] - dot(o, g_gem.n[i]); if (fabsf(dn) < 1e-7f) { if (h < 0) return false; continue; } float s = h / dn; if (dn < 0) { if (s > t0) { t0 = s; i0 = (int)i; } } else if (s < t1) { t1 = s; i1 = (int)i; } }
    if (inside) { if (i1 < 0) return false; t = std::max(t1, 0.f); n = g_gem.n[i1]; return true; }
    if (i0 < 0 || t0 > t1 || t0 < 1e-4f) return false; t = t0; n = g_gem.n[i0]; return true;
}

struct Scene {
    SceneDef D; float top, cyR; float ca, sa; V3 key;
    static constexpr float YAW = .62f;
    void init(const SceneDef& d) {
        D = d; static const float TOP[11] = { 1.9f, 1.0f, .95f, .62f, .5f, 1.1f, .95f, .72f, .98f, 1.15f, 0 }; top = TOP[D.stand]; float sink = D.stand == 2 ? .34f : D.stand == 6 ? .30f : .012f; cyR = top + 1.07f - sink; ca = cosf(YAW); sa = sinf(YAW); key = norm(v3(-.55f, .95f, .55f));
    }
    V3 toRing(V3 p) const { p.y -= cyR; return { ca * p.x - sa * p.z, p.y, sa * p.x + ca * p.z }; }
    V3 dirRing(V3 p) const { return { ca * p.x - sa * p.z, p.y, sa * p.x + ca * p.z }; }
    V3 dirWorld(V3 p) const { return { ca * p.x + sa * p.z, p.y, -sa * p.x + ca * p.z }; }
    static float box(V3 p, float x, float y, float z, float r) { V3 q = v3(fabsf(p.x) - x + r, fabsf(p.y) - y + r, fabsf(p.z) - z + r); return len(v3(std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f))) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r; }
    static float cyl(V3 p, float R, float h, float r) { float a = sqrtf(p.x * p.x + p.z * p.z) - R + r, b = fabsf(p.y) - h + r; return sqrtf(std::max(a, 0.f) * std::max(a, 0.f) + std::max(b, 0.f) * std::max(b, 0.f)) + std::min(std::max(a, b), 0.f) - r; }
    static float ell(V3 p, float a, float b, float c) { V3 u = v3(p.x / a, p.y / b, p.z / c), w = v3(p.x / (a * a), p.y / (b * b), p.z / (c * c)); float k0 = len(u), k1 = len(w); return k1 < 1e-6f ? -b : k0 * (k0 - 1) / k1; }
    static float cap(V3 p, V3 a, V3 b, float r) { V3 pa = p - a, ba = b - a; float h = cl(dot(pa, ba) / dot(ba, ba)); return len(pa - ba * h) - r; }
    float ring(V3 p) const {
        V3 q = toRing(p); float far_ = len(q - v3(0, .35f, 0)) - 1.75f; if (far_ > .5f) return far_;
        float a = sqrtf(q.x * q.x + q.y * q.y) - 1, wz = mixf(.17f, .105f, sstep(-1, 1, q.y)); float u = std::max(fabsf(a) - .015f, 0.f), v = std::max(fabsf(q.z) - wz + .05f, 0.f); float d = sqrtf(u * u + v * v) - .055f;
        float X = fabsf(q.x), Z = fabsf(q.z); V3 s = v3(X, q.y, Z); const float k = .7071f;
        d = std::min(d, cap(s, v3(.10f, 1.03f, .10f), v3(.525f * k, GY, .525f * k), .034f)); d = std::min(d, cap(s, v3(.525f * k, GY, .525f * k), v3(.43f * k, GY + .075f, .43f * k), .036f));
        float g = sqrtf(q.x * q.x + q.z * q.z) - .37f; d = std::min(d, sqrtf(g * g + (q.y - (GY - .22f)) * (q.y - (GY - .22f))) - .024f); return d;
    }
    float stand(V3 p, int& part) const {
        part = 0; switch (D.stand) {
        case 0: { float a = ell(p - v3(.05f, .45f, 0), 1.55f, .45f, 1.2f), b = ell(p - v3(-.08f, 1.16f, 0), 1.12f, .34f, .95f), c = ell(p - v3(.03f, 1.66f, 0), .78f, .245f, .7f); float n = (fbm(p.x * 2 + 5, p.y * 3 + p.z * 2, 3) - .45f) * .05f; return std::min(a, std::min(b, c)) * .85f + n; }
        case 1: { float a = box(p - v3(.25f, .28f, -.1f), 1.75f, .28f, 1.2f, .03f), b = box(p - v3(0, .78f, 0), 1.1f, .22f, .85f, .03f); part = b < a; return std::min(a, b); }
        case 2: { V3 q = v3(fabsf(p.x), p.y - .45f, fabsf(p.z)); float o = std::max(std::max(q.x, q.z), (q.x + q.z) * .7071f) - 1.3f; float d = std::max(o, fabsf(q.y) - .45f); float in = std::max(o + .14f, -(p.y - .72f)); d = std::max(d, -in); float cu = ell(p - v3(0, .62f, 0), 1.35f, .36f, 1.35f); cu = std::max(cu, o + .12f); part = cu < d; return std::min(d, cu) * .8f - .015f; }
        case 3: { float d = cyl(p - v3(0, .31f, 0), 1.35f, .31f, .04f); static const float P[9][3] = { { -1.95f, .9f, .27f }, { -1.5f, 1.5f, .22f }, { 1.75f, 1.0f, .30f }, { 2.25f, .55f, .20f }, { 1.3f, 1.65f, .19f }, { -2.4f, .35f, .18f }, { -.95f, 1.95f, .17f }, { 2.0f, 1.65f, .24f }, { -2.15f, 1.55f, .16f } }; for (auto& b : P) { float e = len(p - v3(b[0], b[2], b[1])) - b[2]; if (e < d) { d = e; part = 1; } } return d; }
        case 4: { float d = box(p - v3(0, .25f, 0), 1.25f, .25f, .85f, .06f); float e = cap(p, v3(1.75f, .11f, 1.45f), v3(3.3f, .11f, .2f), .11f); V3 ax = norm(v3(1.55f, 0, -1.25f)); float t = dot(p - v3(1.75f, .11f, 1.45f), ax); if (t < .32f) { V3 r = p - v3(1.75f, .11f, 1.45f) - ax * t; float R = mixf(.012f, .11f, cl((t + .1f) / .42f)); e = std::max(len(r) - R, -(t + .1f)) * .8f; } if (e < d) { d = e; part = t < .02f ? 2 : t < .32f ? 3 : 1; } return d; }
        case 5: { float an = atan2f(p.z, p.x), rr = .035f * cosf(an * 48); float d = cyl(p - v3(0, .55f, 0), 1.15f + (p.y > .12f && p.y < .98f ? rr : 0), .55f, .03f); return d * .7f; }
        case 6: { V3 q = p - v3(0, .52f, 0); float e = powf(powf(fabsf(q.x) / 1.65f, 3.2f) + powf(fabsf(q.z) / 1.35f, 3.2f), 1 / 3.2f); float h = .5f * powf(std::max(0.f, 1 - e * e), .55f); float dip = .17f * expf(-(q.x * q.x + q.z * q.z) * 5); float d = std::max((fabsf(q.y) - h + (q.y > 0 ? dip : 0)) * .55f, (e - 1) * 1.0f); return d; }
        case 7: { float a = cyl(p - v3(0, .12f, 0), 1.75f, .12f, .015f), b = cyl(p - v3(0, .36f, 0), 1.35f, .12f, .015f), c = cyl(p - v3(0, .60f, 0), .95f, .12f, .015f); float d = std::min(a, std::min(b, c)); part = (fabsf(p.y - .20f) < .018f || fabsf(p.y - .44f) < .018f || fabsf(p.y - .68f) < .018f); return d; }
        case 8: { float r = sqrtf(p.x * p.x + p.z * p.z); float rim = .10f * sstep(1.05f, 1.6f, r); float d = cyl(v3(p.x, p.y - .92f - rim, p.z), 1.6f, .06f, .05f) * .85f; float R = mixf(.17f, .75f, powf(cl(1 - p.y / .55f), 2.2f)) + .35f * powf(cl((p.y - .55f) / .4f), 3); d = std::min(d, std::max(r - R, p.y - .92f) * .6f); return d; }
        case 9: { float a = box(p - v3(-.75f, .3f, -.25f), 1.5f, .3f, 1.1f, .05f), b = box(p - v3(.12f, .72f, 0), 1.05f, .43f, .8f, .05f); return std::min(a, b); }
        default: { V3 q = toBar(p); float r = sqrtf(q.x * q.x + q.y * q.y); float d = std::max(r - .90f, fabsf(q.z) - 1.27f) - .03f; float hw = mixf(.62f, .30f, cl((q.y + 1.45f) / 1.45f)); float leg = std::max(std::max(fabsf(q.x) - hw, q.y - .1f), fabsf(fabsf(q.z) - 1.38f) - .08f) * .9f - .03f; leg = std::min(leg, box(v3(q.x, q.y + 1.40f, q.z), .72f, .05f, 1.5f, .03f)); if (leg < d) { d = leg; part = 1; }
            float an = atan2f(q.y, q.x); for (int k = 0; k < 2; k++) { int N = k ? 26 : 18; float br = k ? .125f : .175f, R = .93f + br, z0 = k ? .72f : -.62f; float st = 6.2831853f / N; float id = floorf(an / st + .5f); float b = id * st; V3 c = v3(cosf(b) * R, sinf(b) * R, z0); float s; if (k) s = len(q - c) - br; else { V3 l = q - c; V3 u = v3(cosf(b), sinf(b), 0), t = v3(-sinf(b), cosf(b), 0); s = box(v3(dot(l, u), dot(l, t), l.z), .15f, .15f, .15f, .06f); } if (s < d) { d = s; part = 10 + 100 * k + (((int)id % N) + N) % N; } }
            float w = std::max(fabsf(r - .97f) - .045f, fabsf(q.z - .1f) - .30f) - .012f; if (w < d) { d = w; part = 5; } return d * .9f; }
        }
    }
    V3 toBar(V3 p) const { p.y -= 1.45f; const float c = .8253f, s = .5646f; return { c * p.x - s * p.z, p.y, s * p.x + c * p.z }; }
    float map(V3 p, int& id, int& part) const { float d = 1e9f; id = 0; part = 0; if (D.stand != 10) { d = ring(p); id = 1; } int q; float b = len(p - v3(0, .8f, 0)) - 3.3f; float s = b > .6f ? b : stand(p, q = 0); if (b > .6f) q = 0; if (s < d) { d = s; id = 2; part = q; } return d; }
    V3 normal(V3 p) const { int a, b; const float e = .0012f; V3 n = v3(0, 0, 0); static const V3 K[4] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } }; for (const V3& k : K) n = n + k * map(p + k * e, a, b); return norm(n); }
    bool march(V3 o, V3 d, float tmax, float& t, int& id, int& part) const { t = .004f; for (int i = 0; i < 160 && t < tmax; i++) { float h = map(o + d * t, id, part); if (h < .0007f * (1 + t * .15f)) return true; t += h; } return false; }
    float shadow(V3 p) const { float jit = h2((int)floorf(p.x * 4000), (int)floorf(p.z * 4000 + p.y * 9000)); float r = 1, t = .02f + .06f * jit; V3 gc = v3(0, cyR + GY, 0); for (int i = 0; i < 90 && t < 7; i++) { int a, b; V3 q = p + key * t; float h = map(q, a, b); if (D.stand != 10) h = std::min(h, len(q - gc) - .36f); r = std::min(r, 9 * h / t); if (r < .01f) return 0; t += cl(h * .6f, .02f, .15f) * (.75f + .5f * jit); } return cl(r); }
    float ao(V3 p, V3 n) const { float s = 0, w = 1; for (int i = 1; i <= 5; i++) { int a, b; float h = .09f * i; float d = std::min(map(p + n * h, a, b), p.y + n.y * h); s += (h - d) * w; w *= .72f; } return cl(1 - 1.25f * s, 0, 1); }
    // the studio: what metal and stones reflect
    V3 env(V3 d) const {
        float u = d.y * .5f + .5f; V3 c = mix(D.floorC * .55f, mix(D.wallBot, D.wallTop, u), sstep(.32f, .55f, u)); float b = D.dark ? .55f : .85f; c = c * b + v3(.02f, .02f, .02f);
        auto soft = [&](V3 dir, float sz, float e) { return e * sstep(1 - sz, 1 - sz * .55f, dot(d, norm(dir))); };
        float L = soft(v3(-.5f, .9f, .4f), .10f, 5.5f) + soft(v3(.9f, .35f, .45f), .035f, 5) + soft(v3(.1f, .8f, -.9f), .06f, 3.0f) + soft(v3(-.95f, .15f, .3f), .03f, 3) + soft(v3(.35f, .95f, .1f), .012f, 10) + soft(v3(-.1f, .55f, .95f), .012f, 7);
        for (int i = 0; i < 9; i++) { float a = i * .7f + .3f; L += soft(v3(cosf(a), .55f + .3f * sinf(i * 2.1f), sinf(a)), .0022f, 16); }
        if (!D.dark) { float flag = sstep(.90f, .95f, dot(d, norm(v3(.55f, .25f, .8f)))) + sstep(.92f, .96f, dot(d, norm(v3(-.7f, -.05f, .7f)))) + sstep(.93f, .97f, dot(d, norm(v3(.2f, .3f, -1)))); c = c * (1 - .85f * cl(flag)); }
        if (D.dark) { float w = .42f * powf(cl(dot(d, norm(v3(-.7f, .5f, .6f)))), 2.2f) + .30f * powf(cl(dot(d, norm(v3(.8f, .35f, .3f)))), 3) + .20f * powf(cl(dot(d, norm(v3(0, .3f, -1)))), 3) + .10f * powf(cl(-d.y), .8f); c = c + mix(v3(1, .95f, .88f), D.wallTop * (1 / (std::max(D.wallTop.x, std::max(D.wallTop.y, D.wallTop.z)) + .01f)), .22f) * w; }
        return c + v3(1, .97f, .92f) * L;
    }
    V3 gemColor(V3 o, V3 d) const { // in the stone's own space, on its surface
        float t; V3 n; if (!gemHit(o, d, false, t, n)) return v3(0, 0, 0); V3 p = o + d * t; float c0 = -dot(d, n), F = .17f + .83f * powf(1 - cl(c0), 5); V3 out = env(dirWorld(refl(d, n))) * F; float res[3]; static const float IOR[3] = { 2.385f, 2.42f, 2.475f };
        for (int k = 0; k < 3; k++) { float e = 1 / IOR[k], ci = c0, st = 1 - e * e * (1 - ci * ci); V3 r = norm(d * e + n * (e * ci - sqrtf(st))); V3 q = p; float w = 1 - F, sum = 0, path = 0; float ab = k == 0 ? D.gem.x : k == 1 ? D.gem.y : D.gem.z;
            for (int b = 0; b < 11 && w > .01f; b++) { float s; V3 m; if (!gemHit(q, r, true, s, m)) break; q = q + r * s; path += s; float ct = dot(r, m), s2 = IOR[k] * IOR[k] * (1 - ct * ct); if (s2 < 1) { float co = sqrtf(1 - s2), rs = (IOR[k] * ct - co) / (IOR[k] * ct + co), rp = (ct - IOR[k] * co) / (ct + IOR[k] * co), f = .5f * (rs * rs + rp * rp); V3 x = norm(r * IOR[k] - m * (IOR[k] * ct - co)); V3 E = env(dirWorld(x)); sum += w * (1 - f) * powf(ab, path) * (k == 0 ? E.x : k == 1 ? E.y : E.z); w *= f; } r = norm(r - m * (2 * ct)); q = q - m * 1e-4f; }
            res[k] = sum; }
        return out + v3(res[0], res[1], res[2]);
    }
    V3 playCol(int i) const { static const unsigned P[7] = { 0xFF7BA5, 0xFFC94D, 0x57D3B6, 0x6EA8FF, 0xB98BFF, 0xFF9460, 0xF7F2FF }; return hl(P[((i % 7) + 7) % 7]); }
    void standMat(V3 p, V3 n, int part, V3& c, float& gloss, float& sheen) const {
        c = D.standC; gloss = .05f; sheen = 0; switch (D.stand) {
        case 0: c = c * (.93f + .14f * fbm(p.x * 6, p.y * 6 + p.z * 5, 4)); gloss = .02f; break;
        case 1: { float v = veins(p.x * .8f + p.z * .5f + part * 5, p.y * .9f + p.z * .4f, 34); c = mix(c, D.vein, v * .75f); gloss = .10f; break; }
        case 2: if (part) c = D.standC2; sheen = 1; gloss = 0; break;
        case 3: if (part) { c = hl(0xF2E9DC); gloss = .16f; sheen = .25f; } else { float v = veins(p.x * .7f + 3, p.z * .8f + p.y, 40); c = mix(c, D.vein, v * .8f); gloss = .12f; } break;
        case 4: if (part == 1) { c = D.standC2; gloss = .10f; } else if (part == 2) c = v3(.02f, .02f, .025f); else if (part == 3) c = hl(0xE3C398); else { float r = sqrtf(p.y * p.y * 9 + (p.z + 2.2f) * (p.z + 2.2f)) + .25f * fbm(p.x * .8f, p.z * 3, 3); c = c * (.80f + .28f * (.5f + .5f * sinf(r * 34)) * (.7f + .3f * vn(p.x * 3, p.z * 40))); } break;
        case 5: gloss = .22f; sheen = .35f; break;
        case 6: sheen = 1; gloss = 0; break;
        case 7: if (part) { c = D.standC2; gloss = .5f; } else gloss = .12f; break;
        case 8: { float r = sqrtf(p.x * p.x + p.z * p.z); bool line = (fabsf(r - 1.50f) < .035f && n.y > .3f) || (fabsf(r - 1.38f) < .010f && n.y > .3f) || fabsf(p.y - .13f) < .02f; if (n.y > .3f && r > 1.0f && r < 1.33f && p.y > .8f) { float a = atan2f(p.z, p.x) * 9 / 3.14159f; float f = a - floorf(a) - .5f; float leaf = fabsf((r - 1.17f) - .075f * sinf(a * 3.14159f)); if (leaf < .012f || (fabsf(f) < .10f && fabsf(r - 1.17f) < .05f + .05f * cosf(f * 30))) line = true; } if (line) c = D.standC2; gloss = .13f; break; }
        case 9: { float b = fbm(p.x * 1.1f, p.y * 9 + fbm(p.x * 2, p.z * 2, 3) * 1.5f, 4); c = c * (.78f + .42f * b); float pit = vn(p.x * 15 + p.z * 15, p.y * 46); if (pit > .87f) c = c * .62f; gloss = .02f; break; }
        case 10: if (part == 0) c = D.standC; else if (part == 1) c = D.standC2; else if (part == 5) { V3 q = toBar(p); float a = atan2f(q.y, q.x) * 13, z = fabsf(q.z - .1f) * 13; int k = (int)floorf((a + z) * .5f + 100); c = playCol(k) * (.8f + .2f * sinf((a - z) * 6) * sinf((a + z) * 6)); } else { int i = part % 100 - 10; c = part >= 100 ? playCol(part) : (i % 3 == 0 ? hl(0xFBF6EC) : playCol(i)); gloss = .10f; } gloss = std::max(gloss, .06f); break;
        }
    }
    V3 wallCol(float u, float v) const { // u across (-1.78..1.78), v up (-1..1)
        V3 c = mix(D.wallBot, D.wallTop, sstep(-.7f, 1, v)); switch (D.wall) {
        case W_PLAIN: { float a = u * .8f + v * .55f; float w = sstep(.05f, .22f, a) * (1 - sstep(.62f, .85f, a)); float bar = sstep(.0f, .04f, fabsf(a - .42f) - .03f); c = c * (1 + .13f * w * bar); break; }
        case W_MARBLE: { float x = u * 1.15f + 3, y = v * 1.15f - 2; float k = veins(x, y, 46); c = c * (.80f + .4f * fbm(x * 1.5f, y * 1.5f)); c = mix(c, D.vein, k * .55f); break; }
        case W_CANDLES: { c = c * (.8f + .4f * fbm(u * 1.3f + 4, v * 1.3f)); static const float B[9][3] = { { -.92f, .30f, .12f }, { -.70f, .52f, .08f }, { .78f, .42f, .13f }, { 1.02f, .20f, .09f }, { .60f, .66f, .07f }, { -1.25f, .58f, .10f }, { 1.38f, .60f, .11f }, { -.46f, .18f, .06f }, { .52f, .14f, .055f } }; for (auto& b : B) { float r = sqrtf((u - b[0]) * (u - b[0]) + (v - b[1]) * (v - b[1])); c = c + hl(0xE8A553) * ((D.dark ? .24f : .13f) * (1 - sstep(b[2] * .86f, b[2], r)) + (D.dark ? .05f : .02f) * expf(-r * 6)); } break; }
        case W_SILK: { float w = fbm(u * .7f, v * .5f, 3) * 5; float a = u * 2.2f + v * 1.3f + w; float h = sinf(a) + .5f * sinf(a * 2.1f + 1.3f + v); float sl = cosf(a) + 1.05f * cosf(a * 2.1f + 1.3f + v); c = c * (1 + (D.dark ? .55f : .10f) * sl * .5f + (D.dark ? .15f : .03f) * h); float hi = powf(cl(.5f + .33f * sl), 7); c = c + D.vein * (hi * (D.dark ? .05f : .10f)); break; }
        case W_PAPER: { float x = (u + 1.7778f) * 450, y = (1 - v) * 450; auto ln = [](float p, float s, float w) { float f = fabsf(p / s - floorf(p / s + .5f)) * s; return 1 - sstep(w, w + 1, f); }; float g = std::max(ln(x, 20, .2f), ln(y, 20, .2f)) * .10f, G = std::max(ln(x, 100, .5f), ln(y, 100, .5f)) * .20f; c = c * (.97f + .06f * vn(x * .7f, y * .7f)); c = mix(c, D.vein, std::max(g, G)); break; }
        case W_RIBS: { float x = (u + 1.7778f) * 450 / 34; float f = x - floorf(x); float s = sinf(f * 3.14159f); float bend = (f - .5f); float glow = fbm((floorf(x) + bend * 5) * .17f, v * .7f + 3, 3); c = c * (.72f + .30f * s + .55f * glow * (D.dark ? 1.3f : .35f)); c = c + D.vein * (D.dark ? .10f : .22f) * powf(cl(1 - fabsf(f - .22f) * 9), 2); break; }
        case W_DRAPE: { float x = u + .05f * sinf(v * 2 + u * 3) + .10f * fbm(u * 2, v * .6f, 3); float a = x * 13; float s = .5f + .5f * sinf(a + 1.2f * sinf(a * .37f)); s = powf(s, 1.4f); c = D.dark ? c * (.55f + .75f * s) : mix(c * v3(.86f, .70f, .70f), c * 1.06f, s); break; }
        case W_FAN: { float vy = v + 1.15f, a = atan2f(vy, fabsf(u) + 1e-4f) / 3.14159f * 24; float r = sqrtf(u * u + vy * vy); float f = a - floorf(a); int k = (int)floorf(a); c = c * ((k & 1) ? 1.07f : .95f); float e = std::min(f, 1 - f) * r * 58; float cut = 1 - sstep(1.78f, 1.80f, r); c = mix(c, D.vein, (1 - sstep(.5f, 1.6f, e)) * .30f * cut); for (float R : { 1.32f, 1.36f, 1.79f }) c = mix(c, D.vein, (1 - sstep(.0012f, .0035f, fabsf(r - R))) * .55f); break; }
        case W_TILES: { float x = (u + 1.7778f) * 450 / 150, y = (1 - v) * 450 / 150; float fx = x - floorf(x), fy = y - floorf(y); float e = std::min(std::min(fx, 1 - fx), std::min(fy, 1 - fy)) * 150; float t = h2((int)floorf(x), (int)floorf(y)); c = c * (.975f + .05f * t); c = mix(c * .84f, c, sstep(.6f, 2.4f, e)); c = c * (1 + .05f * (1 - sstep(2, 7, e)));
            float cxx = std::min(fx, 1 - fx) * 150, cyy = std::min(fy, 1 - fy) * 150; float r = sqrtf(cxx * cxx + cyy * cyy), an = atan2f(cyy, cxx); float pet = 17 * (.45f + .55f * fabsf(cosf(an * 2))); float l = 1 - sstep(.6f, 1.6f, fabsf(r - pet)); l = std::max(l, 1 - sstep(.6f, 1.6f, fabsf(r - 25))); c = mix(c, D.vein, l * .30f * (1 - sstep(.70f, .74f, v))); break; }
        case W_STONE: { float b = fbm(u * 1.2f + 2, v * 9 + fbm(u * 1.6f, v * 2, 3) * 2.2f, 5); c = c * (.80f + .40f * b); float pit = vn(u * 21 + 3 * fbm(u * 9, v * 9, 3), v * 74 + 9 * fbm(u * 3, v * 3, 3)); c = c * (1 - .13f * sstep(.86f, .95f, pit) * (1 - sstep(.70f, .74f, v)) * sstep(.45f, .6f, fbm(u * 1.7f + 9, v * 3, 3))); break; }
        case W_PLAY: { float x = (u + 1.7778f) * 4.2f, y = v * 4.2f; float a = x + .16f * sinf(y * 3.1f); int k = (int)floorf(a); c = c * (k & 1 ? 1.0f : .93f); float gx = u * 9, gy = v * 9; int i = (int)floorf(gx), j = (int)floorf(gy); float px = gx - i - .25f - .5f * h2(i, j), py = gy - j - .25f - .5f * h2(j + 9, i); float r = sqrtf(px * px + py * py); if (h2(i + 5, j - 3) > .62f && j < 6) c = mix(c, playCol(i * 3 + j), (1 - sstep(.085f, .10f, r)) * .75f); break; }
        }
        return c;
    }
    V3 trace(V3 o, V3 d, int depth, float u, float v, float* cov, bool prim) const {
        float t; int id, part; bool hit = march(o, d, 30, t, id, part); if (!hit) t = 1e9f;
        if (D.stand != 10) { V3 go = (toRing(o) - v3(0, GY, 0)) * (1 / GR), gd = dirRing(d); float gt; V3 gn; if (gemHit(go, gd, false, gt, gn) && gt * GR < t) { if (cov) *cov = 1; return gemColor(go, gd); } }
        float tf = d.y < -1e-4f ? -o.y / d.y : 1e9f;
        if (tf < t) { V3 p = o + d * tf; float back = sstep(1.5f, 13, -p.z + fabsf(p.x) * .25f); V3 w; if (prim) w = wallCol(u, v); else { w = env(norm(v3(d.x, .02f, d.z))); back = sstep(1.2f, 9, sqrtf(p.x * p.x + p.z * p.z)); } if (back > .999f) return w; V3 c = D.floorC; V3 n = v3(0, 1, 0); float light = 1;
            if (D.wall == W_MARBLE) { float k = prim ? veins(p.x * .3f + 9, p.z * .3f, 26) : 0; c = mix(c * (.85f + .3f * fbm(p.x, p.z)), D.vein, k * .38f); } else if (D.wall == W_STONE) c = c * (.82f + .36f * fbm(p.x * .7f, p.z * 5, 4)); else if (D.wall == W_PAPER && prim) c = w; else if (D.wall == W_SILK) { float a = p.x * .8f + p.z * .5f + 3 * fbm(p.x * .3f, p.z * .3f, 3); light = 1 + (D.dark ? .40f : .07f) * (cosf(a) + .6f * cosf(a * 2.1f)); } else if (D.wall == W_DRAPE) c = c * (.9f + .2f * vn(p.x * 60, p.z * 60));
            float s = shadow(p + v3(0, .003f, 0)), a = ao(p, n); float k = (.52f * a + .48f * s) * light; c = c * mixf(1, k, D.dark ? .92f : .72f); float F = D.floorGloss * (.35f + .65f * powf(1 - cl(-d.y), 3)); if (F > .01f && depth < 1) { float rc = 0; V3 r = trace(p + v3(0, .004f, 0), refl(d, n), depth + 1, 0, 0, &rc, false); if (rc < .5f) r = mix(D.wallBot, D.wallTop, .4f); r = v3(std::min(r.x, 2.f), std::min(r.y, 2.f), std::min(r.z, 2.f)); c = c * (1 - F * .5f) + r * F; }
            return mix(c, w, back); }
        if (!hit) return prim ? wallCol(u, v) : env(d);
        if (cov) *cov = 1; V3 p = o + d * t, n = normal(p); V3 r = refl(d, n);
        if (id == 1) { V3 F = D.metal + (v3(1, 1, 1) - D.metal) * powf(1 - cl(-dot(d, n)), 5); V3 c = depth < 2 ? trace(p + n * .006f, r, depth + 1, 0, 0, nullptr, false) : env(r); c = v3(std::min(c.x, 3.f), std::min(c.y, 3.f), std::min(c.z, 3.f)); return c * F * mixf(.55f, 1, ao(p, n)); }
        V3 c; float gloss, sheen; standMat(p, n, part, c, gloss, sheen); float nl = cl(dot(n, key)), s = nl > 0 ? shadow(p + n * .01f) : 0, a = ao(p, n); V3 amb = mix(mix(D.floorC, v3(1, 1, 1), .35f), v3(1, 1, 1), n.y * .5f + .5f) * D.sky; V3 L = amb * a + v3(1, .96f, .90f) * (D.key * nl * s);
        float f = 1 - cl(-dot(d, n)); V3 out = c * L; if (sheen > 0) out = out + mix(c, v3(1, 1, 1), .18f) * (sheen * powf(f, 2.6f) * .75f * (.4f + .6f * a) * sstep(-.25f, .35f, n.y)); if (gloss > 0) { float F = gloss + (1 - gloss) * powf(f, 5) * .6f; V3 e = depth < 1 ? trace(p + n * .006f, r, depth + 1, 0, 0, nullptr, false) : env(r); e = v3(std::min(e.x, 3.f), std::min(e.y, 3.f), std::min(e.z, 3.f)); if (D.stand == 7 && part) out = c * e * 1.2f; else out = out + e * F * .7f; } return out;
    }
};

// Renders into linear-shoulder sRGB floats. cov: how much of a pixel is the still life (so big letters can stand behind it)
static void renderScene(const SceneDef& D, int W, int H, int ss, std::vector<V3>& img, std::vector<float>& cov) {
    Scene S; S.init(D); img.assign(W * H, v3(0, 0, 0)); cov.assign(W * H, 0); std::atomic<int> row(0);
    V3 eye = v3(0, 3.35f, 9.2f), at = v3(0, D.stand == 10 ? 1.45f : (S.cyR + 2.1f) * .5f, 0); V3 f = norm(at - eye), r = norm(cross(f, v3(0, 1, 0))), u = cross(r, f); float focal = 1.52f * D.zoom;
    auto job = [&]() { while (true) { int y = row++; if (y >= H) break; for (int x = 0; x < W; x++) { V3 c = v3(0, 0, 0); float cv = 0; for (int s = 0; s < ss * ss; s++) { float px = (x + (s % ss + .5f) / ss) * 1600.f / W, py = (y + (s / ss + .5f) / ss) * 900.f / H; float a = (px - D.cx) / 450, b = -(py - D.cy) / 450; V3 d = norm(f * focal + r * a + u * b); float k = 0; V3 q = S.trace(eye, d, 0, (px - 800) / 450, (450 - py) / 450, &k, true); auto sh = [](float v) { return toS(v < .7f ? v : .7f + .3f * (1 - expf(-(v - .7f) / .3f))); }; c = c + v3(sh(q.x), sh(q.y), sh(q.z)); cv += k; }
        float vx = (x + .5f) / W - .5f, vy = (y + .5f) / H - .5f; float vig = 1 - (D.dark ? .55f : .16f) * powf((vx * vx + vy * vy) * 2, 1.4f); c = c * (vig / (ss * ss)); float g = (h2(x * 3 + 1, y * 7 + 5) - .5f) / 170; img[y * W + x] = c + v3(g, g, g); cov[y * W + x] = cv / (ss * ss); } } };
    std::vector<std::thread> T; int n = std::min(10, std::max(1, (int)std::thread::hardware_concurrency() / 2)); for (int i = 0; i < n; i++) T.emplace_back(job); for (auto& t : T) t.join();
}
