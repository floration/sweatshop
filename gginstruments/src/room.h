// room.h - sound from every source to every microphone. Ten octave bands from 31 Hz to 16 kHz.
// Early part: mirror images of the source in a box of real materials, each with its own delay, wall losses, air loss, source
// directivity and microphone pickup. Late part: a diffuse field whose level and decay follow from volume, surface and absorption.
#pragma once
#include "dsp.h"

static const int NB = 10; static const float BF[NB] = { 31.5f, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };
static const int EARLY = 8192, TSTART = 1024;

struct Material { const char* name; float a[NB]; u32 col; int tex; };   // absorption coefficients; col and tex are for drawing
enum { TX_PLAIN, TX_PLANK, TX_CARPET, TX_BRICK, TX_WEDGE, TX_TILE, TX_CONCRETE, TX_CURTAIN, TX_PANEL, TX_GLASS };
static const Material MATERIALS[] = {
    { "Painted plaster", { .02f,.02f,.02f,.02f,.03f,.03f,.04f,.05f,.06f,.07f }, 0xd8d2c6, TX_PLAIN }, { "Drywall", { .20f,.26f,.29f,.10f,.05f,.04f,.07f,.09f,.10f,.11f }, 0xcfcabd, TX_PLAIN },
    { "Brick", { .02f,.02f,.03f,.03f,.03f,.04f,.05f,.07f,.08f,.10f }, 0x9c5a44, TX_BRICK }, { "Concrete", { .01f,.01f,.01f,.01f,.02f,.02f,.02f,.03f,.04f,.05f }, 0x8f8f8c, TX_CONCRETE },
    { "Hardwood", { .12f,.15f,.15f,.11f,.10f,.07f,.06f,.07f,.08f,.09f }, 0xa9713f, TX_PLANK }, { "Wood paneling", { .22f,.28f,.28f,.22f,.17f,.09f,.10f,.11f,.12f,.13f }, 0x8a5a34, TX_PANEL },
    { "Carpet", { .02f,.02f,.05f,.10f,.25f,.40f,.55f,.63f,.68f,.70f }, 0x5a5f78, TX_CARPET }, { "Heavy curtain", { .05f,.08f,.14f,.35f,.55f,.72f,.70f,.65f,.65f,.65f }, 0x6e2f39, TX_CURTAIN },
    { "Window glass", { .35f,.35f,.30f,.22f,.15f,.10f,.07f,.04f,.03f,.03f }, 0x9fc0c8, TX_GLASS }, { "Ceramic tile", { .01f,.01f,.01f,.01f,.01f,.01f,.02f,.02f,.03f,.04f }, 0xd4e0e0, TX_TILE },
    { "Acoustic foam", { .03f,.05f,.10f,.28f,.75f,.95f,.98f,.97f,.96f,.95f }, 0x3c3f46, TX_WEDGE }, { "Broadband trap", { .15f,.35f,.65f,.90f,.97f,.97f,.96f,.94f,.92f,.90f }, 0x47506a, TX_PANEL },
    { "Ceiling tile", { .40f,.55f,.65f,.62f,.68f,.85f,.85f,.72f,.65f,.60f }, 0xe2e0da, TX_TILE }, { "Audience seats", { .20f,.30f,.39f,.57f,.80f,.90f,.92f,.88f,.85f,.80f }, 0x6b2b30, TX_CARPET },
    { "Stone", { .01f,.01f,.01f,.01f,.015f,.02f,.02f,.03f,.04f,.05f }, 0xb3ab98, TX_BRICK }, { "Anechoic wedges", { .85f,.97f,.995f,.998f,.999f,.999f,.999f,.999f,.999f,.999f }, 0x4b4f5c, TX_WEDGE },
};
static const int NMAT = sizeof MATERIALS / sizeof MATERIALS[0];

struct Room { float w, h, d; int surf[6]; float clutter; };   // x, y, z sizes; floor, ceiling, left, right, back, front; clutter 0..1 is furniture and uneven surfaces
struct RoomPreset { const char* name; const char* about; Room r; };
static const RoomPreset ROOMS[] = {
    { "Anechoic chamber", "Wedges everywhere, no echo at all.", { 6, 4, 7, { 15, 15, 15, 15, 15, 15 }, 0 } },
    { "Tracking studio", "Wood floor, treated walls, tall ceiling.", { 7.2f, 3.6f, 9.0f, { 4, 11, 5, 11, 5, 0 }, 0.55f } },
    { "Dead booth", "Small and heavily treated.", { 3.2f, 2.5f, 3.8f, { 6, 10, 10, 11, 10, 11 }, 0.4f } },
    { "Bedroom", "Carpet, drywall, furniture.", { 3.9f, 2.45f, 4.6f, { 6, 0, 1, 1, 7, 8 }, 0.7f } },
    { "Living room", "Hardwood floor, one big window.", { 5.4f, 2.6f, 7.0f, { 4, 0, 1, 8, 1, 7 }, 0.65f } },
    { "Garage", "Concrete slab and bare walls.", { 6.0f, 2.8f, 6.6f, { 3, 1, 2, 2, 3, 1 }, 0.35f } },
    { "Tiled bathroom", "Hard, tiny, bright.", { 3.0f, 2.4f, 3.6f, { 9, 0, 9, 9, 9, 8 }, 0.2f } },
    { "Jazz club", "Low ceiling, brick, curtain behind the band.", { 9, 3.2f, 14, { 4, 12, 2, 2, 13, 7 }, 0.75f } },
    { "Concert hall", "Wood stage, seats, two seconds of tail.", { 22, 16, 40, { 4, 0, 5, 5, 13, 5 }, 0.6f } },
    { "Stone church", "Hard walls and a very long decay.", { 14, 15, 32, { 14, 14, 14, 14, 14, 14 }, 0.45f } },
};
static const int NROOM = sizeof ROOMS / sizeof ROOMS[0];

static float airLoss(int b) { static const float A[NB] = { .0f,.0f,.0001f,.0003f,.0006f,.0010f,.0019f,.0058f,.0203f,.075f }; return A[b]; }   // energy, per metre
struct RoomStats { float rt[NB], S, V, alpha[NB], mfp; float rt60() const { return 0.5f * (rt[4] + rt[5]); } };
static RoomStats roomStats(const Room& r) {
    RoomStats s; s.V = r.w * r.h * r.d; const float A[6] = { r.w * r.d, r.w * r.d, r.h * r.d, r.h * r.d, r.w * r.h, r.w * r.h }; s.S = 0; for (float a : A) s.S += a; s.mfp = 4 * s.V / s.S;
    static const float CL[NB] = { .02f,.03f,.05f,.08f,.10f,.12f,.13f,.14f,.15f,.16f }; for (int b = 0; b < NB; b++) { float a = 0; for (int i = 0; i < 6; i++) a += A[i] * MATERIALS[r.surf[i]].a[b]; a = tmin(0.9995f, a / s.S + r.clutter * CL[b]); s.alpha[b] = a; s.rt[b] = 0.161f * s.V / (-s.S * logf(1 - a) + 4 * airLoss(b) * s.V); } return s;
}

// ---- how sources beam. A source gets quieter behind (back, dB per band) and flat things are quiet edge-on (edge, 0..1).
struct Directivity { const char* name; float back[NB], edge[NB]; };
enum { DIR_OMNI, DIR_GUITAR, DIR_AMP, DIR_PIANO, DIR_MOUTH, DIR_CYMBAL, DIR_DRUM, DIR_BASSAMP, DIR_BELL };
static const Directivity DIRS[] = {
    { "omni", {}, {} }, { "guitar", { 0,0,1,3,6,9,12,14,16,18 }, {} }, { "amp", { 0,1,2,5,8,12,18,24,28,30 }, {} }, { "piano", { 0,0,1,2,4,5,7,9,11,13 }, {} },
    { "mouth", { 0,0,1,3,5,6,9,14,19,24 }, {} }, { "cymbal", { 0,0,0,0,1,1,1,2,2,2 }, { .8f,.8f,.75f,.7f,.6f,.5f,.4f,.35f,.3f,.3f } }, { "drum", { 0,0,1,1,2,3,5,7,8,9 }, { .1f,.1f,.15f,.2f,.2f,.2f,.15f,.1f,.1f,.1f } }, { "bass amp", { 0,1,3,6,10,14,20,25,28,30 }, {} }, { "bell", { 0,0,0,1,4,9,16,23,28,30 }, {} } };
static void dirGain(int type, float cs, float* g) { const Directivity& d = DIRS[type]; float k = (1 - cs) * 0.5f, ac = fabsf(cs); for (int b = 0; b < NB; b++) g[b] = expf(-0.11513f * d.back[b] * k * (2 - k)) * (1 - d.edge[b] * (1 - ac)); }

// ---- microphones ---------------------------------------------------------------------------------------------------------------
struct MicType { const char* name; const char* about; int pattern; float lowHz, lowOrder; float pk[4][3]; float hiHz, hiOrder, noise, offHF; };   // peaks: Hz, dB, octaves
static const char* PATTERNS[] = { "Omni", "Wide cardioid", "Cardioid", "Supercardioid", "Hypercardioid", "Figure 8" }; static const float PATA[] = { 1.0f, 0.70f, 0.50f, 0.37f, 0.25f, 0.0f };
static const MicType MICS[] = {
    { "Measurement omni", "Flat from 20 Hz to 20 kHz, equal from all sides.", 0, 8, 1, {}, 24000, 2, 20, 1 },
    { "Small condenser", "Slim cardioid. Fast and even; a touch of air.", 2, 45, 2, { { 9000, 2, 0.9f } }, 20000, 2, 14, 5 },
    { "Large condenser", "Warm low end, forward top. The vocal and room choice.", 2, 28, 2, { { 180, 1, 1.2f }, { 5200, 2, 0.8f }, { 11500, 4, 0.7f } }, 18000, 3, 7, 9 },
    { "Dynamic", "Stage and snare. Rolled-off lows, presence at 5 kHz.", 2, 130, 2, { { 300, 1, 1.0f }, { 5600, 6.5f, 0.75f }, { 10500, 3, 0.35f } }, 13000, 4, 20, 8 },
    { "Kick dynamic", "Big low bump, scooped middle, click at 4 kHz.", 3, 32, 2, { { 65, 5, 0.9f }, { 420, -7, 1.1f }, { 4200, 7, 0.6f }, { 9500, 3, 0.5f } }, 12500, 4, 22, 9 },
    { "Ribbon", "Figure 8. Smooth, dark top; hears front and back.", 5, 26, 2, { { 220, 1.5f, 1.4f }, { 4000, 0.5f, 0.6f }, { 9000, -3.5f, 0.9f } }, 14000, 4, 18, 2 },
    { "Short shotgun", "Tight supercardioid that rejects the sides.", 4, 60, 2, { { 6500, 3, 0.9f } }, 18000, 3, 13, 22 },
};
static const int NMIC = sizeof MICS / sizeof MICS[0];
static float micDb(int type, float f) { const MicType& m = MICS[type]; f = tmax(f, 5.0f); float d = -10 * log10f(1 + powf(m.lowHz / f, 2 * m.lowOrder)) - 10 * log10f(1 + powf(f / m.hiHz, 2 * m.hiOrder)); for (auto& p : m.pk) if (p[0] > 0) d += p[1] * expf(-sq(log2f(f / p[0]) / p[2])); return d; }
// pickup relative to on-axis at a distance: the pressure and velocity parts, the bass lift of close directional mics, treble lost off axis
static void micGain(int type, int pat, float cs, float r, float* g) { const float a = PATA[pat], re = r + 0.07f; for (int b = 0; b < NB; b++) { float px = sqrtf(1 + sq(AIR_CC / (TAU * BF[b] * re))), v = a + (1 - a) * cs * px; g[b] = v * expf(-0.11513f * MICS[type].offHF * smooth(1500, 14000, BF[b]) * (1 - cs) * 0.5f); } }

struct SrcDesc { vec3 pos, dir; int dirType; float size; }; struct MicDesc { vec3 pos, dir; int type, pat; };

// split-band recombination with one-pole crossovers: sums back to exactly the input when all bands are equal, and never rings early
static void joinBands(float (*B)[EARLY + 64], int n, float* out) { memcpy(out, B[NB - 1], n * 4); for (int k = 0; k < NB - 1; k++) { float a = 1 - expf(-TAU * BF[k] * 2.0f / SR), z = 0, y = 0; for (int i = 0; i < n; i++) { z += a * (B[k][i] - B[k + 1][i] - z); y += a * (z - y); out[i] += y; } } }

static void earlyIR(const Room& rm, const RoomStats& st, const SrcDesc& s, const MicDesc& m, std::vector<float>& out) {
    static thread_local std::vector<float> store; store.assign((size_t)NB * (EARLY + 64), 0); float (*B)[EARLY + 64] = (float (*)[EARLY + 64])store.data();
    const float maxR = (EARLY - 8) * AIR_CC / SR; const float L[3] = { rm.w, rm.h, rm.d }, sp[3] = { s.pos.x, s.pos.y, s.pos.z }, mp[3] = { m.pos.x, m.pos.y, m.pos.z }, sd[3] = { s.dir.x, s.dir.y, s.dir.z }; const int lo[3] = { 2, 0, 4 }, hi[3] = { 3, 1, 5 };
    const float scat = 0.06f + 0.34f * rm.clutter; float refl[6][64][NB]; for (int w = 0; w < 6; w++) for (int k = 0; k < 64; k++) for (int b = 0; b < NB; b++) refl[w][k][b] = powf(tmax(0.0f, 1 - tmin(0.9995f, MATERIALS[rm.surf[w]].a[b] + (st.alpha[b] > 0.9f ? 0 : rm.clutter * 0.03f * b * 0.5f))), 0.5f * k);
    // one axis at a time: every image coordinate, how often it met each wall, and which way the source now faces
    struct Ax { float d; int nl, nh; float sg; }; std::vector<Ax> ax[3]; for (int i = 0; i < 3; i++) { int N = tmin(31, (int)(maxR / (2 * L[i])) + 1); for (int n = -N; n <= N; n++) for (int p = 0; p < 2; p++) { Ax a = { (1 - 2 * p) * sp[i] + 2 * n * L[i] - mp[i], abs(n - p), abs(n), p ? -1.0f : 1.0f }; if (fabsf(a.d) < maxR) ax[i].push_back(a); } }
    float md[3] = { m.dir.x, m.dir.y, m.dir.z };
    for (auto& X : ax[0]) for (auto& Y : ax[1]) { float xy = X.d * X.d + Y.d * Y.d; if (xy > maxR * maxR) continue; for (auto& Z : ax[2]) {
        float r2 = xy + Z.d * Z.d; if (r2 > maxR * maxR) continue; int ord = X.nl + X.nh + Y.nl + Y.nh + Z.nl + Z.nh; float r = sqrtf(r2); if (ord) { u32 h = seedOf((u32)(X.nl * 64 + X.nh + (Y.nl * 64 + Y.nh) * 4096) + (u32)(X.sg > 0) * 77, (u32)(Z.nl * 64 + Z.nh) + (u32)(Y.sg > 0) * 5000 + (u32)(Z.sg > 0) * 9000); r *= 1 + 0.0025f * rm.clutter * rndS(h) * tmin(ord, 6); }   // walls are never quite flat
        int t = (int)(r * SR / AIR_CC + 0.5f); if (t >= EARLY) continue; float ir = 1 / tmax(r, 0.01f), base = 1 / sqrtf(r * r + s.size * s.size) * powf(1 - scat, 0.5f * ord), gs[NB], gm[NB]; if (base * refl[lo[0]][X.nl][4] * refl[hi[0]][X.nh][4] * refl[lo[1]][Y.nl][4] * refl[hi[1]][Y.nh][4] * refl[lo[2]][Z.nl][4] * refl[hi[2]][Z.nh][4] < 1e-5f && ord) continue;
        float cs = -(X.d * X.sg * sd[0] + Y.d * Y.sg * sd[1] + Z.d * Z.sg * sd[2]) * ir, cm = (X.d * md[0] + Y.d * md[1] + Z.d * md[2]) * ir; dirGain(s.dirType, clampf(cs, -1, 1), gs); micGain(m.type, m.pat, clampf(cm, -1, 1), r, gm); base *= t > EARLY * 3 / 4 ? 0.5f + 0.5f * cosf(PI * (t - EARLY * 0.75f) / (EARLY * 0.25f)) : 1;
        for (int b = 0; b < NB; b++) B[b][t] += base * gs[b] * gm[b] * expf(-0.5f * airLoss(b) * r) * refl[lo[0]][X.nl][b] * refl[hi[0]][X.nh][b] * refl[lo[1]][Y.nl][b] * refl[hi[1]][Y.nh][b] * refl[lo[2]][Z.nl][b] * refl[hi[2]][Z.nh][b];
    } }
    out.assign(EARLY, 0); joinBands(B, EARLY, out.data());
}
// the diffuse tail one microphone hears, starting TSTART samples in; includes only what the image part leaves out
static void tailIR(const Room& rm, const RoomStats& st, const MicDesc& m, u32 seed, std::vector<float>& out) {
    out.clear(); float mx = 0; for (int b = 1; b < NB; b++) mx = tmax(mx, st.rt[b]); if (mx < 0.06f) return; int n = (int)(tmin(6.0f, mx * 0.95f) * SR); if (n < EARLY + 2048) n = EARLY + 2048; float pat = 0; for (int i = 0; i < 64; i++) { float c = -1 + (i + 0.5f) / 32, a = PATA[m.pat]; pat += sq(a + (1 - a) * c) / 64; } pat = sqrtf(pat);
    out.assign(n, 0); const float lvl = sqrtf(4 * PI * AIR_CC / (st.V * SR)) * pat * 1.0f, scat = 0.06f + 0.34f * rm.clutter; std::vector<float> pv(n, 0.0f), cur(n); u32 rs = seedOf(seed, 9);
    // bands are built top down so the same crossover trick applies: out = noise9*env9 + sum lp_k(noise_k*env_k - noise_k+1*env_k+1), one shared noise
    std::vector<float> nz(n); for (auto& x : nz) x = rndG(rs);
    for (int b = NB - 1; b >= 0; b--) { float k = st.rt[b] > 0.02f ? expf(-6.9078f / (st.rt[b] * SR)) : 0, off = expf(-0.11513f * MICS[m.type].offHF * smooth(1500, 14000, BF[b]) * 0.5f), e = lvl * off; for (int i = 0; i < n; i++) { cur[i] = nz[i] * e; e *= k; } if (b == NB - 1) for (int i = 0; i < n; i++) out[i] += cur[i]; else { float a = 1 - expf(-TAU * BF[b] * 2.0f / SR), z = 0, y = 0; for (int i = 0; i < n; i++) { z += a * (cur[i] - pv[i] - z); y += a * (z - y); out[i] += y; } } pv.swap(cur); }
    for (int i = 0; i < n; i++) { float w = i < TSTART ? 0 : tmin(1.0f, (i - TSTART) / 512.0f); if (i < EARLY) { float spec = powf(1 - scat, i * AIR_CC / SR / st.mfp); if (i > EARLY * 3 / 4) spec *= sq(0.5f + 0.5f * cosf(PI * (i - EARLY * 0.75f) / (EARLY * 0.25f))); w *= sqrtf(1 - spec); } if (i > n - 2048) w *= (n - i) / 2048.0f; out[i] *= w; }
}

// ---- partitioned convolution
static const int BIN = 264, PARTS = EARLY / BLK, TB = 1024, TBIN = 1032;
struct EarlySpec { std::vector<float> re, im; int first = 0, last = 0; u32 key = 0; };
struct TailSpec { std::vector<float> re, im; int parts = 0; u32 key = 0; };
static EarlySpec* makeEarly(const std::vector<float>& h) {
    EarlySpec* e = new EarlySpec; e->re.assign(PARTS * BIN, 0); e->im.assign(PARTS * BIN, 0); e->first = PARTS; const FFT& f = fftOf(BLK * 2); std::vector<Cx> a(BLK * 2); float tot = 0; for (float x : h) tot += x * x;
    for (int p = 0; p < PARTS; p++) { float en = 0; for (int i = 0; i < BLK; i++) { a[i].r = h[p * BLK + i]; a[i].i = 0; en += sq(a[i].r); a[i + BLK].r = a[i + BLK].i = 0; } if (en < tot * 1e-11f) continue; e->first = tmin(e->first, p); e->last = p + 1; f.run(a.data(), false); for (int k = 0; k <= BLK; k++) { e->re[p * BIN + k] = a[k].r; e->im[p * BIN + k] = a[k].i; } } if (e->last == 0) e->first = 0; return e;
}
static TailSpec* makeTail(const std::vector<float>& h) {
    TailSpec* e = new TailSpec; if ((int)h.size() <= TSTART) return e; e->parts = ((int)h.size() - TSTART + TB - 1) / TB; e->re.assign((size_t)e->parts * TBIN, 0); e->im.assign((size_t)e->parts * TBIN, 0); const FFT& f = fftOf(TB * 2); std::vector<Cx> a(TB * 2);
    for (int p = 0; p < e->parts; p++) { for (int i = 0; i < TB * 2; i++) { size_t q = TSTART + (size_t)p * TB + i; a[i].r = i < TB && q < h.size() ? h[q] : 0; a[i].i = 0; } f.run(a.data(), false); for (int k = 0; k <= TB; k++) { e->re[(size_t)p * TBIN + k] = a[k].r; e->im[(size_t)p * TBIN + k] = a[k].i; } } return e;
}
static const std::vector<float>& micFir(int type) { static std::vector<float> f[16]; static std::atomic<int> lk(0); while (lk.exchange(1)) _mm_pause(); if (f[type].empty()) f[type] = minPhase([type](float hz) { return dbToLin(micDb(type, hz)); }, 1024, 4096); lk = 0; return f[type]; }
