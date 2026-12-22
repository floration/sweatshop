// world.h - the optical bench: objects, their outlines as edges with smooth normals, and the 2D photon tracer.
// Every lamp sends out a fan or sheet of rays; each ray refracts (Snell + Fresnel), reflects, splits, scatters or is
// absorbed. Each traced segment becomes a 1px additive line, so caustics, focal points and rainbows simply appear.
// Probes (sensors, candle wicks, ice) measure the light crossing them: sum of energy x chord length / area.
#pragma once
#include "base.h"
#include "render.h"
#include <thread>

static const float BW = 32, BH = 18;   // the bench, in world units (y down)

enum Mat { MT_WALL, MT_GLASS, MT_FLINT, MT_WATER, MT_OIL, MT_SYRUP, MT_ICE, MT_MIRROR, MT_FROST, MT_FILTER, MT_SPLIT, MT_FLUOR, MT_SUGAR, MT_AIR, MT_COUNT };
static const char* matName[MT_COUNT] = { "WALL", "GLASS", "FLINT", "WATER", "OIL", "PRISM SYRUP", "ICE", "MIRROR", "FROSTED GLASS", "FILTER", "HALF-SILVER", "LUMINA CRYSTAL", "MIRAGE GLASS", "AIR" };
static inline bool dispersive(int m) { return m == MT_FLINT || m == MT_SYRUP; }
static inline bool dielectric(int m) { return m == MT_GLASS || m == MT_FLINT || m == MT_WATER || m == MT_OIL || m == MT_SYRUP || m == MT_ICE || m == MT_SUGAR || m == MT_AIR; }
// mirage glass: a graded index, thin at the top of the block (1.33) and dense at the bottom (1.33 + GRIN_DN)
static const float GRIN_N0 = 1.33f, GRIN_DN = 0.45f, GRIN_STEP = 0.07f;

static float matIor(int m, float lam) {
    float il = 1e6f / (lam * lam) - 3.3058f;   // 1/um^2, zero at 550nm
    switch (m) {
    case MT_GLASS: return 1.52f + 0.0045f * il;
    case MT_FLINT: return 1.63f + 0.034f * il;
    case MT_WATER: return 1.333f + 0.003f * il;
    case MT_OIL: return 1.48f + 0.004f * il;
    case MT_SYRUP: return 1.50f + 0.03f * il;
    case MT_ICE: return 1.31f + 0.003f * il;
    case MT_SUGAR: return GRIN_N0 + GRIN_DN * 0.5f;
    }
    return 1.0f;
}
static float matAbsorb(int m, float lam) {   // per world unit
    if (m == MT_OIL) return 0.05f + 0.6f * clampf((520 - lam) / 110, 0, 1);
    if (m == MT_WATER) return 0.012f + 0.05f * clampf((lam - 600) / 100, 0, 1);
    return 0;
}

// ---- spectrum: Bruton's wavelength->rgb, normalised so that the average over 400..700nm is exactly white
static c3 g_spec[301];
static void initSpectrum() {
    c3 sum = C(0, 0, 0);
    for (int i = 0; i <= 300; i++) {
        float l = 400.0f + i, r = 0, g = 0, b = 0;
        if (l < 440) { r = (440 - l) / 60; b = 1; } else if (l < 490) { g = (l - 440) / 50; b = 1; } else if (l < 510) { g = 1; b = (510 - l) / 20; }
        else if (l < 580) { r = (l - 510) / 70; g = 1; } else if (l < 645) { r = 1; g = (645 - l) / 65; } else r = 1;
        float f = l < 420 ? 0.45f + 0.55f * (l - 400) / 20 : (l > 680 ? 0.6f + 0.4f * (700 - l) / 20 : 1.0f);
        g_spec[i] = C(r * f, g * f, b * f); sum = sum + g_spec[i];
    }
    for (int i = 0; i <= 300; i++) { g_spec[i].r *= 301 / sum.r; g_spec[i].g *= 301 / sum.g; g_spec[i].b *= 301 / sum.b; }
}
static inline c3 specRGB(float lam) { int i = (int)(lam - 400 + 0.5f); return g_spec[i < 0 ? 0 : (i > 300 ? 300 : i)]; }

enum Kind { K_LAMP, K_SENSOR, K_LENS, K_PRISM, K_RECT, K_BALL, K_ARC, K_TANK, K_ICE, K_CANDLE, K_SHUTTER, K_FIBER, K_FLUOR, K_ROPE, K_SAND, K_GRIN };
enum Flags { F_MOVE = 1, F_ROT = 2, F_LEVEL = 4, F_SWAP = 8, F_STIR = 16, F_NOGOAL = 32, F_DARK = 64, F_SHIMMER = 128, F_TOGGLE = 256, F_HIDDEN = 512, F_LATCH = 1024, F_GENTLE = 2048, F_RELAY = 4096 };
enum LampType { L_BEAM, L_CONE, L_LASER };
enum Need { NEED_ANY, NEED_RED, NEED_GREEN, NEED_BLUE, NEED_YELLOW, NEED_MAGENTA, NEED_CYAN, NEED_WHITE, NEED_COUNT };
static const c3 needCol[NEED_COUNT] = { {1,1,1}, {1,0.12f,0.1f}, {0.15f,1,0.2f}, {0.2f,0.35f,1}, {1,0.9f,0.1f}, {1,0.15f,1}, {0.1f,1,1}, {1,1,1} };
static const char* needName[NEED_COUNT] = { "LIGHT", "RED", "GREEN", "BLUE", "YELLOW", "MAGENTA", "CYAN", "WHITE" };
static const c3 needPure[NEED_COUNT] = { {1,1,1}, {1,0,0}, {0,1,0}, {0,0,1}, {1,1,0}, {1,0,1}, {0,1,1}, {1,1,1} };
static bool colorOk(c3 m, int need) {
    if (!need) return true; c3 t = needPure[need]; float d = m.r * t.r + m.g * t.g + m.b * t.b, lm = sqrtf(m.r * m.r + m.g * m.g + m.b * m.b), lt = sqrtf(t.r * t.r + t.g * t.g + t.b * t.b);
    return d / (lm * lt + 1e-6f) >= (need == NEED_WHITE ? 0.96f : 0.88f);
}
// how brightly a lumina crystal glows for the light it swallowed this frame
static inline float glowTarget(float absorbed) { return absorbed * 8.0f < 2.5f ? absorbed * 8.0f : 2.5f; }
static const float FLUOR_EMIT = 0.35f;   // light given off per unit of glow

static const int WAVE_N = 97;

struct Obj {
    int kind = K_RECT, mat = MT_WALL, flags = 0;
    v2 pos = { 0, 0 }; float ang = 0;         // radians
    float a = 1, b = 1, c = 1;                 // shape parameters (see buildShape)
    v2 bmin = { 0, 0 }, bmax = { 0, 0 };       // where F_MOVE lets it go
    float amin = -1e9f, amax = 1e9f;           // rotation limits
    // lamp
    int lampType = L_BEAM; float bright = 1, spread = 0.5f, lam = 0; c3 tint = { 1, 1, 1 }; bool on = true;
    // sensor / probe
    int need = NEED_ANY; float thr = 1, pr = 0.4f; int probe = -1; c3 meas = { 0, 0, 0 }; float lux = 0, prevLux = 0, flick = 0; bool ok = false, latched = false; float okT = 0, glowT = 0;
    // filter band (nm)
    float lo = 400, hi = 700;
    // tank
    float level = 0, lmin = 0, lmax = 0, wind = 0; float wh[WAVE_N] = {}, wv[WAVE_N] = {}; int liquid = MT_WATER;
    // ice / candle / shutter
    float melt = 0, heat = 0, open = 0; bool lit = false; int link = -1; float meltRate = 0.12f, waterPerMelt = 2.5f;
    // fiber
    std::vector<v2> path;
    // eyes with a ceiling (F_GENTLE): lux must stay under thrHi
    float thrHi = 1e9f;
    // lumina crystal: swallows light bluer than absorbBelow and glows at emitLam
    float glow = 0, absorbed = 0, emitLam = 530, absorbBelow = 490;
    // rope: hangs object `hang`, which falls to fallTo when the rope burns. sand: melts into a glass ball of radius c
    int hang = -1; float fallTo = 0, vy = 0; bool falling = false, burnt = false;
    // relay mirror (F_RELAY + link): turns to flipAng while its eye sees light, back to baseAng when it doesn't
    float flipAng = 0, baseAng = 0;
    // sweeping lamp
    float sweepAmp = 0, sweepPer = 0;
    // runtime
    int e0 = 0, e1 = 0; v2 bb0 = { 0, 0 }, bb1 = { 0, 0 }; float hover = 0, pulse = 0;
};

struct Edge { v2 a, b, na, nb, fn; int obj; };
struct Probe { v2 c; float r; int obj; };
struct Job { v2 o, d; float e, lam; c3 tint; bool white; u32 id; int st[4]; int ns; };
struct View { float ox, oy, ppu, gain; bool lines; };
struct TraceOut { std::vector<LV> lines; std::vector<c3> probe; std::vector<float> absorb; long segs; };

static int g_maxThreads = 16;   // small benches use fewer: starting a thread costs more than tracing 300 photons

struct SV { v2 p; int g; };

static v2 xf(const Obj& o, v2 p) { return o.pos + rotv(p, o.ang); }
// a sand pile that has been heated long enough fuses into a glass ball resting where the pile was
static void meltSand(Obj& o) { o.kind = K_BALL; o.mat = MT_GLASS; o.a = o.c; o.pos.y -= o.c; o.bmin.y -= o.c; o.bmax.y -= o.c; o.heat = 0; o.lux = 0; o.glowT = 1; }

struct World {
    std::vector<Obj> objs; std::vector<Edge> edges; std::vector<Probe> probes; std::vector<Job> jobs;
    float raysPerUnit = 240, raysPerRad = 700;

    void addContour(int oi, const std::vector<SV>& c) {
        int n = (int)c.size(); if (n < 3) return; float area = 0;
        for (int i = 0; i < n; i++) { const v2& a = c[i].p; const v2& b = c[(i + 1) % n].p; area += a.x * b.y - b.x * a.y; }
        std::vector<v2> fn(n); for (int i = 0; i < n; i++) { v2 d = c[(i + 1) % n].p - c[i].p; fn[i] = norm(area > 0 ? P(d.y, -d.x) : P(-d.y, d.x)); }
        std::vector<v2> vn(n);
        for (int i = 0; i < n; i++) { int pi = (i + n - 1) % n, ni = (i + 1) % n; v2 s = P(0, 0); int g = c[i].g;
            if (g && c[pi].g == g) s += fn[pi]; if (g && c[ni].g == g) s += fn[i]; vn[i] = len(s) > 1e-6f ? norm(s) : fn[i]; }
        Obj& o = objs[oi];
        for (int i = 0; i < n; i++) { int j = (i + 1) % n; Edge e; e.a = c[i].p; e.b = c[j].p; e.fn = fn[i]; e.obj = oi;
            if (c[i].g && c[i].g == c[j].g) { e.na = vn[i]; e.nb = vn[j]; } else e.na = e.nb = fn[i];
            edges.push_back(e);
            o.bb0.x = tmin(o.bb0.x, tmin(e.a.x, e.b.x)); o.bb0.y = tmin(o.bb0.y, tmin(e.a.y, e.b.y)); o.bb1.x = tmax(o.bb1.x, tmax(e.a.x, e.b.x)); o.bb1.y = tmax(o.bb1.y, tmax(e.a.y, e.b.y)); }
    }
    // Outline of an object in world space (also used for drawing). Returns false when it has no body.
    bool shape(int oi, std::vector<std::vector<SV>>& out) const {
        const Obj& o = objs[oi]; out.clear(); std::vector<SV> c; auto add = [&](float x, float y, int g) { SV s; s.p = xf(o, P(x, y)); s.g = g; c.push_back(s); };
        switch (o.kind) {
        case K_LENS: {
            float h = o.a * 0.5f; const int N = 28;
            if (o.c > 0) { float T = o.b, s = tmax((T - 0.12f) * 0.5f, 0.02f), R = (h * h + s * s) / (2 * s), tm = asinf(clampf(h / R, -1, 1));
                for (int i = 0; i <= N; i++) { float t = -tm + 2 * tm * i / N; add(T / 2 - R + R * cosf(t), R * sinf(t), 1); }
                for (int i = 0; i <= N; i++) { float t = tm - 2 * tm * i / N; add(-T / 2 + R - R * cosf(t), R * sinf(t), 2); } }
            else { float tc = 0.16f, s = o.b, R = (h * h + s * s) / (2 * s), tm = asinf(clampf(h / R, -1, 1));
                for (int i = 0; i <= N; i++) { float t = -tm + 2 * tm * i / N; add(tc / 2 + R - R * cosf(t), R * sinf(t), 1); }
                for (int i = 0; i <= N; i++) { float t = tm - 2 * tm * i / N; add(-tc / 2 - R + R * cosf(t), R * sinf(t), 2); } }
            break; }
        case K_PRISM: { float r = o.a / sqrtf(3.0f); for (int i = 0; i < 3; i++) { float t = (-90 + 120 * i) * DEG; add(r * cosf(t), r * sinf(t), 0); } break; }
        case K_RECT: case K_SHUTTER: { float w = o.a * 0.5f, h = o.b * 0.5f, dx = o.kind == K_SHUTTER ? o.open * (o.a + 0.1f) : 0; if (o.kind == K_SHUTTER && o.open > 0.995f) return false;
            add(-w + dx, -h, 0); add(w + dx, -h, 0); add(w + dx, h, 0); add(-w + dx, h, 0); break; }
        case K_BALL: { const int N = 72; for (int i = 0; i < N; i++) { float t = 2 * PI * i / N; add(o.a * cosf(t), o.a * sinf(t), 1); } break; }
        case K_ARC: { const int N = 30; float R = o.a, t0 = o.b, th = 0.14f;
            for (int i = 0; i <= N; i++) { float t = -t0 + 2 * t0 * i / N; add(-R + R * cosf(t), R * sinf(t), 1); }
            for (int i = 0; i <= N; i++) { float t = t0 - 2 * t0 * i / N; add(-R + (R + th) * cosf(t), (R + th) * sinf(t), 2); }
            break; }
        case K_TANK: { if (o.level < 0.02f) return false; float w = o.a * 0.5f;
            add(-w, 0, 0); add(w, 0, 0);
            for (int i = WAVE_N - 1; i >= 0; i--) { float x = -w + o.a * i / (WAVE_N - 1); add(x, -tmax(0.02f, o.level + o.wh[i]), 1); }
            break; }
        case K_ICE: { if (o.melt > 0.995f) return false; float f = sqrtf(1 - o.melt), w = o.a * 0.5f * f, h = o.b * f; add(-w, -h, 0); add(w, -h, 0); add(w, 0, 0); add(-w, 0, 0); break; }
        case K_CANDLE: { add(-0.2f, -o.a, 0); add(0.2f, -o.a, 0); add(0.22f, 0, 0); add(-0.22f, 0, 0); break; }
        case K_FIBER: {
            if (o.path.size() < 2) return false; std::vector<v2> sp;
            for (size_t i = 0; i + 1 < o.path.size(); i++) { v2 p0 = o.path[i ? i - 1 : 0], p1 = o.path[i], p2 = o.path[i + 1], p3 = o.path[i + 2 < o.path.size() ? i + 2 : i + 1];
                for (int k = 0; k < 10; k++) { float t = k / 10.0f, t2 = t * t, t3 = t2 * t;
                    sp.push_back((p1 * 2 + (p2 - p0) * t + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * t2 + (p1 * 3 - p0 - p2 * 3 + p3) * t3) * 0.5f); } }
            sp.push_back(o.path.back()); int n = (int)sp.size(); std::vector<v2> nn(n);
            for (int i = 0; i < n; i++) { v2 d = norm(sp[i < n - 1 ? i + 1 : i] - sp[i > 0 ? i - 1 : i]); nn[i] = perp(d); }
            for (int i = 0; i < n; i++) { v2 q = sp[i] + nn[i] * o.b; add(q.x, q.y, (i == 0 || i == n - 1) ? 0 : 1); }
            for (int i = n - 1; i >= 0; i--) { v2 q = sp[i] - nn[i] * o.b; add(q.x, q.y, (i == 0 || i == n - 1) ? 0 : 2); }
            break; }
        case K_FLUOR: { for (int i = 0; i < 6; i++) { float t = (30 + 60 * i) * DEG; add(o.a * cosf(t), o.a * sinf(t), 0); } break; }
        case K_GRIN: { float w = o.a * 0.5f, h = o.b * 0.5f; add(-w, -h, 0); add(w, -h, 0); add(w, h, 0); add(-w, h, 0); break; }
        case K_SAND: { const int N = 16; for (int i = N; i >= 0; i--) { float x = -o.a + 2 * o.a * i / N; add(x, -o.b * 0.5f * (1 + cosf(PI * x / o.a)), 0); } break; }
        default: return false;
        }
        out.push_back(c); return true;
    }
    void build() {
        edges.clear(); probes.clear(); std::vector<std::vector<SV>> sh;
        for (int i = 0; i < (int)objs.size(); i++) {
            Obj& o = objs[i]; o.e0 = (int)edges.size(); o.bb0 = P(1e9f, 1e9f); o.bb1 = P(-1e9f, -1e9f); o.probe = -1;
            if (o.kind != K_LAMP && o.kind != K_SENSOR && shape(i, sh)) for (auto& c : sh) addContour(i, c);
            o.e1 = (int)edges.size();
            Probe p; p.obj = i; p.r = o.pr;
            if (o.kind == K_SENSOR) { p.c = o.pos; o.probe = (int)probes.size(); probes.push_back(p); }
            if (o.kind == K_CANDLE && !o.lit) { p.c = xf(o, P(0, -o.a - 0.2f)); p.r = 0.3f; o.probe = (int)probes.size(); probes.push_back(p); }
            if (o.kind == K_ICE && o.melt < 0.995f) { float f = sqrtf(1 - o.melt); p.c = xf(o, P(0, -o.b * f * 0.5f)); p.r = tmin(0.35f, tmin(o.a, o.b) * f * 0.45f + 0.05f); o.probe = (int)probes.size(); probes.push_back(p); }
            if (o.kind == K_ROPE && !o.burnt) { p.c = xf(o, P(0, o.a * 0.5f)); p.r = 0.3f; o.probe = (int)probes.size(); probes.push_back(p); }
            if (o.kind == K_SAND) { p.c = xf(o, P(0, -o.b - 0.28f)); p.r = 0.3f; o.probe = (int)probes.size(); probes.push_back(p); }
        }
        jobs.clear();
        for (int i = 0; i < (int)objs.size(); i++) {
            const Obj& o = objs[i]; bool candle = o.kind == K_CANDLE && o.lit, fl = o.kind == K_FLUOR && o.glow > 0.02f; if (!(o.kind == K_LAMP && o.on) && !candle && !fl) continue;
            int type = (candle || fl) ? L_CONE : o.lampType; float spread = (candle || fl) ? 2 * PI : o.spread, width = o.lampType == L_LASER ? 0.14f : o.a, br = candle ? 2.6f : (fl ? o.glow * FLUOR_EMIT : o.bright);
            v2 org = candle ? xf(o, P(0, -o.a - 0.5f)) : o.pos; float ang = (candle || fl) ? 0 : o.ang;
            int N = type == L_CONE ? (int)(spread * raysPerRad) : (type == L_LASER ? 160 : (int)(width * raysPerUnit)); N = tmax(8, tmin(N, 5000));
            if (fl) N = (int)clampf(o.glow * 700, 300, 1800);
            int st[4], ns = 0; stackAt(org, i, st, ns);
            for (int k = 0; k < N; k++) {
                Job j; float f = (k + 0.5f) / N; j.id = (u32)(i * 100003 + k);
                float g = fmodf(k * 0.6180339887f + i * 0.37f, 1.0f);
                if (type == L_CONE) { j.o = org; j.d = dirOf(ang + (f - 0.5f) * spread); j.e = br * spread / N; }
                else { v2 d = dirOf(ang); j.o = org + perp(d) * ((f - 0.5f) * width); j.d = d; j.e = br * width / N; }
                if (fl) { j.lam = o.emitLam + (g - 0.5f) * 16; j.white = false; j.tint = specRGB(j.lam); }
                else if (o.lam > 0 && !candle) { j.lam = o.lam; j.white = false; j.tint = specRGB(o.lam); }
                else { j.lam = candle ? 470 + 230 * sqrtf(g) : 400 + 300 * g; j.white = true; j.tint = candle ? C(1.0f, 0.72f, 0.42f) : o.tint; }
                for (int q = 0; q < 4; q++) j.st[q] = st[q]; j.ns = ns;
                jobs.push_back(j);
            }
        }
    }
    // Which refracting bodies contain point p (so lamps can sit under water). Bodies are listed in object order.
    void stackAt(v2 p, int self, int* st, int& ns) const {
        ns = 0;
        for (int oi = 0; oi < (int)objs.size() && ns < 4; oi++) {
            const Obj& o = objs[oi]; if (oi == self || o.e0 == o.e1) continue; int m = o.kind == K_TANK ? o.liquid : o.mat; if (!dielectric(m)) continue;
            if (p.x < o.bb0.x || p.x > o.bb1.x || p.y < o.bb0.y || p.y > o.bb1.y) continue;
            bool in = false;
            for (int k = o.e0; k < o.e1; k++) { const Edge& E = edges[k]; if ((E.a.y > p.y) != (E.b.y > p.y)) { float x = E.a.x + (p.y - E.a.y) / (E.b.y - E.a.y) * (E.b.x - E.a.x); if (x > p.x) in = !in; } }
            if (in) st[ns++] = oi;
        }
    }
    float grinN(const Obj& g, v2 p) const { v2 l = rotv(p - g.pos, -g.ang); return GRIN_N0 + GRIN_DN * clampf(l.y / g.b + 0.5f, 0, 1); }

    struct Hit { float t, u; int e; };
    Hit intersect(v2 p, v2 d, int skip) const {
        Hit h; h.e = -1; h.u = 0; float tx = d.x > 1e-9f ? (BW - p.x) / d.x : (d.x < -1e-9f ? -p.x / d.x : 1e9f), ty = d.y > 1e-9f ? (BH - p.y) / d.y : (d.y < -1e-9f ? -p.y / d.y : 1e9f);
        h.t = tmax(0.0f, tmin(tx, ty)); float ix = 1.0f / (fabsf(d.x) > 1e-12f ? d.x : 1e-12f), iy = 1.0f / (fabsf(d.y) > 1e-12f ? d.y : 1e-12f);
        for (size_t oi = 0; oi < objs.size(); oi++) {
            const Obj& o = objs[oi]; if (o.e0 == o.e1) continue;
            float t1 = (o.bb0.x - 1e-3f - p.x) * ix, t2 = (o.bb1.x + 1e-3f - p.x) * ix, t3 = (o.bb0.y - 1e-3f - p.y) * iy, t4 = (o.bb1.y + 1e-3f - p.y) * iy;
            float tn = tmax(tmin(t1, t2), tmin(t3, t4)), tf = tmin(tmax(t1, t2), tmax(t3, t4)); if (tf < 0 || tn > tf || tn > h.t) continue;
            for (int k = o.e0; k < o.e1; k++) {
                if (k == skip) continue; const Edge& E = edges[k]; v2 s = E.b - E.a; float den = cross(d, s); if (fabsf(den) < 1e-12f) continue;
                v2 ap = E.a - p; float t = cross(ap, s) / den; if (t <= 1e-5f || t >= h.t) continue; float u = cross(ap, d) / den; if (u < 0 || u > 1) continue;
                h.t = t; h.e = k; h.u = u;
            }
        }
        return h;
    }

    static inline v2 reflect(v2 d, v2 n) { return d - n * (2 * dot(d, n)); }

    // Traces one photon and every branch it spawns. onSeg(p0, p1, energy, rgb) is called for each straight piece.
    // onAbs(obj, energy) is called when a lumina crystal swallows a photon.
    template<class F, class G> void trace(const Job& j, F&& onSeg, G&& onAbs, int maxSegs = 110) const {
        struct PR { v2 p, d; float e; int st[4]; int ns; int last; bool white; };
        PR stk[12]; int sp = 0; PR r0; r0.p = j.o; r0.d = j.d; r0.e = j.e; r0.ns = j.ns; for (int q = 0; q < 4; q++) r0.st[q] = j.st[q]; r0.last = -1; r0.white = j.white; stk[sp++] = r0; int total = 0, marches = 0; float e0 = j.e;
        while (sp && total < maxSegs) {
            PR r = stk[--sp];
            while (total < maxSegs) {
                total++;
                Hit h = intersect(r.p, r.d, r.last);
                int med = r.ns ? r.st[r.ns - 1] : -1; float eEnd = r.e;
                if (med >= 0 && objs[med].kind == K_GRIN && h.t > GRIN_STEP && marches < 1500) {
                    // inside mirage glass the ray bends continuously toward the denser side: march in small steps
                    total--; marches++; const Obj& g = objs[med]; v2 np = r.p + r.d * GRIN_STEP;
                    onSeg(r.p, np, r.e, r.white ? j.tint : specRGB(j.lam));
                    v2 gy = rotv(P(0, GRIN_DN / g.b), g.ang); float n = grinN(g, np);
                    r.d = norm(r.d + (gy - r.d * dot(r.d, gy)) * (GRIN_STEP / n)); r.p = np; r.last = -1;
                    continue;
                }
                v2 end = r.p + r.d * h.t;
                if (med >= 0) { float al = matAbsorb(objs[med].kind == K_TANK ? objs[med].liquid : objs[med].mat, r.white ? 560.0f : j.lam); if (al > 0) eEnd = r.e * expf(-al * h.t); }
                c3 col = r.white ? j.tint : specRGB(j.lam); onSeg(r.p, end, (r.e + eEnd) * 0.5f, col);
                r.e = eEnd; if (h.e < 0) break;
                const Edge& E = edges[h.e]; const Obj& o = objs[E.obj]; int m = o.kind == K_TANK ? o.liquid : o.mat;
                v2 n = norm(lerpv(E.na, E.nb, h.u)); bool entering = dot(r.d, E.fn) < 0; if (dot(n, r.d) > 0) n = -n;
                r.p = end; r.last = h.e;
                if (m == MT_WALL) break;
                if (m == MT_MIRROR) { r.d = reflect(r.d, n); r.e *= 0.92f; }
                else if (m == MT_SPLIT) { if (entering) { if (sp < 12 && r.e * 0.5f > e0 * 0.03f) { PR q = r; q.d = reflect(r.d, n); q.e = r.e * 0.48f; stk[sp++] = q; } r.e *= 0.48f; } }
                else if (m == MT_FILTER) { if (entering) { if (r.white) { r.white = false; } float t = smooth(o.lo - 12, o.lo + 8, j.lam) * (1 - smooth(o.hi - 8, o.hi + 12, j.lam)); r.e *= 0.92f * t; } }
                else if (m == MT_FROST) { if (!entering) { float a = (hashf(j.id * 7919u + total * 104729u) + hashf(j.id * 31u + total * 7u + 17u) - 1.0f) * 0.9f; r.d = rotv(r.d, a); } }
                else if (m == MT_FLUOR) { if (entering) { r.white = false; if (j.lam < o.absorbBelow) { onAbs(E.obj, r.e); break; } r.e *= 0.95f; } }
                else {
                    if (r.white && (dispersive(m) || m == MT_OIL)) r.white = false;
                    float lam = r.white ? 550.0f : j.lam;
                    auto iorOf = [&](int idx) { if (idx < 0) return 1.0f; const Obj& q = objs[idx]; return q.kind == K_GRIN ? grinN(q, end) : matIor(q.kind == K_TANK ? q.liquid : q.mat, lam); };
                    float nIn = iorOf(E.obj), n1, n2; int below = -1;
                    if (entering) { n1 = iorOf(med); n2 = nIn; } else { for (int k = r.ns - 1; k >= 0; k--) if (r.st[k] != E.obj) { below = r.st[k]; break; } n1 = nIn; n2 = iorOf(below); }
                    float eta = n1 / n2, ci = clampf(-dot(n, r.d), 0, 1), k = 1 - eta * eta * (1 - ci * ci);
                    if (k < 0) r.d = norm(reflect(r.d, n));
                    else {
                        float ct = sqrtf(k), R0 = (n1 - n2) / (n1 + n2); R0 *= R0; float cc = 1 - (n1 <= n2 ? ci : ct), R = R0 + (1 - R0) * cc * cc * cc * cc * cc;
                        if (R * r.e > e0 * 0.1f && sp < 12) { PR q = r; q.d = norm(reflect(r.d, n)); q.e = r.e * R; stk[sp++] = q; }
                        r.e *= 1 - R; r.d = norm(r.d * eta + n * (eta * ci - ct));
                        if (entering) { if (r.ns < 4) r.st[r.ns++] = E.obj; }
                        else { int w = 0; for (int q = 0; q < r.ns; q++) if (r.st[q] != E.obj) r.st[w++] = r.st[q]; r.ns = w; }
                    }
                }
                if (r.e < e0 * 0.01f) break;
            }
        }
    }

    // Traces every job on all cores. Fills probe light (rgb per unit area) and, when v.lines, the photon lines in pixels.
    void traceAll(const View& v, std::vector<LV>* lines, std::vector<c3>& probeOut, long* segCount = 0, std::vector<float>* absorbOut = 0) const {
        int T = (int)std::thread::hardware_concurrency(); T = tmax(1, tmin(tmin(T, g_maxThreads), 1 + (int)jobs.size() / 300)); int np = (int)probes.size(), no = (int)objs.size();
        std::vector<TraceOut> outs(T);
        auto work = [&](int t) {
            TraceOut& O = outs[t]; O.probe.assign(np, C(0, 0, 0)); O.absorb.assign(no, 0.0f); O.segs = 0; if (v.lines) O.lines.reserve(jobs.size() / T * 6 + 64);
            for (size_t ji = t; ji < jobs.size(); ji += T) {
                const Job& j = jobs[ji];
                trace(j, [&](v2 a, v2 b, float e, c3 col) {
                    O.segs++; v2 d = b - a; float L = len(d); if (L < 1e-6f) return; v2 dn = d * (1 / L);
                    for (int k = 0; k < np; k++) { const Probe& pb = probes[k]; v2 f = a - pb.c; float B = dot(f, dn), Cc = dot(f, f) - pb.r * pb.r, disc = B * B - Cc; if (disc <= 0) continue;
                        float s = sqrtf(disc), t0 = tmax(0.0f, -B - s), t1 = tmin(L, -B + s); if (t1 > t0) O.probe[k] = O.probe[k] + col * (e * (t1 - t0)); }
                    if (v.lines) {
                        float x0 = v.ox + a.x * v.ppu, y0 = v.oy + a.y * v.ppu, x1 = v.ox + b.x * v.ppu, y1 = v.oy + b.y * v.ppu, dx = fabsf(x1 - x0), dy = fabsf(y1 - y0), mx = tmax(dx, dy); if (mx < 0.5f) return;
                        float k = v.gain * e * v.ppu * sqrtf(dx * dx + dy * dy) / mx; LV p0 = { x0, y0, col.r * k, col.g * k, col.b * k, 1 }, p1 = { x1, y1, col.r * k, col.g * k, col.b * k, 1 }; O.lines.push_back(p0); O.lines.push_back(p1);
                    }
                }, [&](int oi, float e) { O.absorb[oi] += e; });
            }
        };
        if (T == 1 || jobs.size() < 64) { outs.resize(1); work(0); }
        else { std::vector<std::thread> th; for (int t = 1; t < T; t++) th.push_back(std::thread(work, t)); work(0); for (auto& x : th) x.join(); }
        probeOut.assign(np, C(0, 0, 0)); long segs = 0; if (absorbOut) absorbOut->assign(no, 0.0f);
        for (auto& O : outs) { for (int k = 0; k < np; k++) probeOut[k] = probeOut[k] + O.probe[k]; if (absorbOut) for (int k = 0; k < no; k++) (*absorbOut)[k] += O.absorb[k]; segs += O.segs; if (lines && v.lines) lines->insert(lines->end(), O.lines.begin(), O.lines.end()); }
        for (int k = 0; k < np; k++) probeOut[k] = probeOut[k] * (1.0f / (PI * probes[k].r * probes[k].r));
        if (segCount) *segCount = segs;
    }

    // Follows a single ray (no branching beyond the strongest path) and returns its polyline. Used to place sensors.
    std::vector<v2> path(v2 o, v2 d, float lam) const {
        std::vector<v2> pts; pts.push_back(o); Job j; j.o = o; j.d = norm(d); j.e = 1; j.lam = lam; j.white = false; j.tint = C(1, 1, 1); j.id = 1; stackAt(o, -1, j.st, j.ns);
        bool first = true; v2 lastEnd = o;
        trace(j, [&](v2 a, v2 b, float e, c3) { if (!first) return; if (len(a - lastEnd) > 1e-3f) { first = false; return; } pts.push_back(b); lastEnd = b; }, [](int, float) {}, 400);
        return pts;
    }
};

static bool crossY(const std::vector<v2>& p, float y, v2& out) {
    for (size_t i = 0; i + 1 < p.size(); i++) { float a = p[i].y - y, b = p[i + 1].y - y; if ((a <= 0) != (b <= 0)) { float t = a / (a - b); out = lerpv(p[i], p[i + 1], t); return true; } }
    return false;
}
static bool crossX(const std::vector<v2>& p, float x, v2& out) {
    for (size_t i = 0; i + 1 < p.size(); i++) { float a = p[i].x - x, b = p[i + 1].x - x; if ((a <= 0) != (b <= 0)) { float t = a / (a - b); out = lerpv(p[i], p[i + 1], t); return true; } }
    return false;
}
static v2 alongPath(const std::vector<v2>& p, float dist) {
    for (size_t i = 0; i + 1 < p.size(); i++) { float L = len(p[i + 1] - p[i]); if (dist <= L) return lerpv(p[i], p[i + 1], dist / tmax(L, 1e-6f)); dist -= L; }
    return p.back();
}
