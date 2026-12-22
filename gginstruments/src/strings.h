// strings.h - guitars, bass, piano and tine piano. Everything starts from lengths, diameters, tensions, densities and stiffnesses.
#pragma once
#include "dsp.h"
#include "materials.h"

enum { EV_ON, EV_OFF, EV_PEDAL, EV_PANIC, EV_CTL };
struct Ev { int at; int type; float a, b; };
static const int CHUNK = 64;

// One independently simulated piece: a drum, a cymbal, a whole guitar. Parts run in parallel and talk to the room through 1 or 2 outputs.
struct Part {
    int nout = 1; float out[2][BLK]; float env = 0; bool quiet = true; std::vector<Ev> q; u32 rs = 1; Mat mt;
    virtual ~Part() {} virtual void ev(const Ev& e) = 0; virtual bool chunk(float* const* o, int N) = 0;   // false when silent
    // the instrument's own radiation curve (materials.h), as a short filter behind everything it plays
    std::vector<float> fir, fh[2]; int fp = 0, ftail = 0;
    void radiate(const float* c) { bool any = false; for (int i = 0; i < NCV; i++) any |= c[i] != 0; if (!any) return; fir = minPhase([&](float f) { return dbToLin(curveAt(c, f)); }, FIRN, 4096); for (auto& h : fh) h.assign(FIRN * 2, 0); }
    static const int FIRN = 1024;
    void filter() {
        for (int j = 0; j < nout; j++) { float* h = fh[j].data(); int p = fp; for (int i = 0; i < BLK; i++) { p = (p - 1) & (FIRN - 1); h[p] = h[p + FIRN] = out[j][i]; const float *x = h + p, *t = fir.data(); __m256 a = _mm256_setzero_ps(), b = a, c = a, d = a; for (int k = 0; k < FIRN; k += 32) { a = _mm256_fmadd_ps(_mm256_loadu_ps(x + k), _mm256_loadu_ps(t + k), a); b = _mm256_fmadd_ps(_mm256_loadu_ps(x + k + 8), _mm256_loadu_ps(t + k + 8), b); c = _mm256_fmadd_ps(_mm256_loadu_ps(x + k + 16), _mm256_loadu_ps(t + k + 16), c); d = _mm256_fmadd_ps(_mm256_loadu_ps(x + k + 24), _mm256_loadu_ps(t + k + 24), d); } a = _mm256_add_ps(_mm256_add_ps(a, b), _mm256_add_ps(c, d)); __m128 q = _mm_add_ps(_mm256_castps256_ps128(a), _mm256_extractf128_ps(a, 1)); q = _mm_hadd_ps(q, q); q = _mm_hadd_ps(q, q); out[j][i] = _mm_cvtss_f32(q); } if (j == nout - 1) fp = p; }
    }
    void block() {
        memset(out, 0, sizeof out); size_t k = 0; bool any = false; for (int i = 0; i < BLK; i += CHUNK) { while (k < q.size() && q[k].at < i + CHUNK) ev(q[k++]); float* o[2] = { out[0] + i, out[1] + i }; any |= chunk(o, CHUNK); } q.clear(); if (!fir.empty()) { if (any) ftail = FIRN / BLK + 1; if (ftail > 0) { filter(); if (!any) ftail--; any = true; } } quiet = !any;
        float pk = 0; if (any) for (int j = 0; j < nout; j++) for (int i = 0; i < BLK; i++) { float a = fabsf(out[j][i]); if (!(a < 1e4f)) { out[j][i] = 0; a = 0; } pk = tmax(pk, a); } env = tmax(pk, env * 0.93f);
    }
};

// ---- strings -------------------------------------------------------------------------------------------------------------------
static const float E_STEEL = 2.0e11f, AIR_RHO = 1.204f, AIR_C = 343.0f, AIR_ETA = 1.82e-5f;
struct StrGeo { float L, T, mu, dc, dw, qte, qve, E = E_STEEL; };   // length, tension, mass per metre, core and outer diameter, internal losses, stiffness of the core
// air drag, bending loss inside the metal, and the frequency-independent friction between windings
static float strSigma(const StrGeo& g, float f) { float R = TAU * AIR_ETA + TAU * g.dw * sqrtf(PI * AIR_ETA * AIR_RHO * f), I = PI * powf(g.dc, 4) / 64; float q = R / (TAU * g.mu * f) + 4 * PI * PI * g.mu * g.E * I * g.qve * f * f / (g.T * g.T) + g.qte; return PI * f * q; }
static float strB(const StrGeo& g) { return PI * PI * PI * g.E * powf(g.dc, 4) / (64 * g.T * g.L * g.L); }
static Cx bankY(const Bank& b, int inp, float w) { Cx y = { 0, 0 }; for (int k = 0; k < b.n; k++) { if (!b.live(k)) continue; float g = b.in[inp][k] * SR, a = b.w[k] * b.w[k] - w * w, d = 2 * b.sig[k] * w, m = a * a + d * d; y.r += g * w * d / m; y.i += g * w * a / m; } return y; }   // unit-shape banks: in = phi^2/m

// Modes of one string in both planes. v: modes per plane. Loss into the bridge is T*Re(Y)/L, the pitch pull is -T*Im(Y)/L.
struct PluckStr {
    Bank b; StrGeo g; int N = 0; float f0 = 0, note = -1, open = 0, damp = 0, dampT = 0; bool on = false; int age = 0; std::vector<float> kn; float EAc = 0;
    int pull = 0, pullN = 1; float F0 = 0, pVel = 0, pBeta = 0.2f, pW = 0.002f, pAng = 0; float fret = 0; OnePole nz; float nzA = 0, sq = 0, sqF = 0; Biquad sqB;
    float stop = 0.25f, hi = 0;   // stop: what the fretting finger soaks up, in 1/s. hi: octaves above the middle string of the set
    // bodyY: admittance at the bridge or empty; pick weights are left to the caller through out[]
    template<class Y> void build(const StrGeo& open_, float fr, float nt, float fHz, int maxN, int ni, int no, Y bodyY, u32& rs) {
        std::vector<float> oc = b.c, os = b.s; int oN = N; g = open_; fret = fr; note = nt; g.L = open_.L * powf(2, -fr / 12); f0 = fHz; g.T = 4 * g.L * g.L * f0 * f0 * g.mu; float B = strB(g); N = 0; while (N < maxN && f0 * (N + 1) * sqrtf(1 + B * (N + 1) * (N + 1)) < 15000) N++; N = tmax(N, 4);
        int pn = (N + 7) & ~7; b.init(pn * 2, ni, no); kn.assign(b.n, 0); float split = 1 + 0.0004f * (1 + rnd01(rs)); EAc = g.E * PI * g.dc * g.dc / 4;
        for (int pol = 0; pol < 2; pol++) for (int i = 0; i < N; i++) { int k = pol * pn + i, h = i + 1; float f = f0 * h * sqrtf(1 + B * h * h) * (pol ? split : 1), s = strSigma(g, f) + (fr > 0 ? stop * (1 + f / 1500) : 0.05f); Cx y = bodyY(TAU * f); float c = pol ? 0.12f : 1; s += g.T * tmax(0.0f, y.r) / g.L * c; f -= g.T * clampf(y.i, -0.015f, 0.015f) / g.L * c / TAU; b.setMode(k, f, s); kn[k] = h * PI / g.L; }
        if (oN && (int)oc.size() == b.n) for (int k = 0; k < b.n; k++) { b.c[k] = oc[k] * 0.25f; b.s[k] = os[k] * 0.25f; }
    }
    int plane() const { return b.n / 2; }
    float modalMass() const { return g.mu * g.L * 0.5f; }
    void tension() { float e = 0; for (int k = 0; k < b.n; k++) { float x = kn[k] * b.s[k] / b.w[k]; e += x * x; } float dT = EAc * e * 0.25f, r = tmin(0.5f * dT / g.T, 0.03f); if (damp != dampT) { damp += (dampT - damp) * 0.25f; if (fabsf(damp - dampT) < 0.5f) damp = dampT; } b.retune(r, damp); }
    // the string is dragged aside by h metres at beta*L and let go
    float slip = 0;   // seconds the fingertip or pick takes to let the string go: a gentle pluck rolls off and leaves out the high modes
    void release() { damp = dampT = 0; float h = pVel, ca = cosf(pAng), sa = sinf(pAng); int pn = plane(); for (int i = 0; i < N; i++) { float n = i + 1.0f, x = 2 * h / (n * n * PI * PI * pBeta * (1 - pBeta)) * sinf(n * PI * pBeta) * expf(-::sq(n * PI * pW / g.L) * 0.5f - ::sq(b.w[i] * slip) * 0.5f); b.s[i] += b.w[i] * x * ca; b.s[pn + i] += b.w[pn + i] * x * sa; } b.act = b.n; }
    float pullForce(float h) const { return g.T * h / (g.L * (1 - pBeta) * pBeta) * (1 - pBeta); }
};

struct StrSpec { float note, T, dc, dw, E = E_STEEL; };
static const StrSpec NYL[6] = { { 40, 72, 0.70e-3f, 1.09e-3f, 4.0e9f }, { 45, 73, 0.60e-3f, 0.89e-3f, 4.0e9f }, { 50, 71, 0.52e-3f, 0.74e-3f, 4.0e9f }, { 55, 54, 1.02e-3f, 1.02e-3f, 5.0e9f }, { 59, 54, 0.82e-3f, 0.82e-3f, 5.0e9f }, { 64, 69, 0.71e-3f, 0.71e-3f, 5.0e9f } };   // nylon trebles, metal wound over nylon thread below
static const StrSpec UPR[4] = { { 28, 290, 1.60e-3f, 2.95e-3f, 2.5e10f }, { 33, 285, 1.35e-3f, 2.25e-3f, 2.5e10f }, { 38, 280, 1.10e-3f, 1.75e-3f, 2.5e10f }, { 43, 275, 0.95e-3f, 1.35e-3f, 2.5e10f } };   // rope core: far more bendable than solid steel
static const StrSpec BJO[5] = { { 50, 58, 0.28e-3f, 0.56e-3f }, { 55, 60, 0.41e-3f, 0.41e-3f }, { 59, 50, 0.30e-3f, 0.30e-3f }, { 62, 52, 0.254e-3f, 0.254e-3f }, { 67, 55, 0.23e-3f, 0.23e-3f } };
static const StrSpec ACO[6] = { { 40, 114, 0.46e-3f, 1.35e-3f }, { 45, 133, 0.41e-3f, 1.07e-3f }, { 50, 136, 0.36e-3f, 0.81e-3f }, { 55, 134, 0.28e-3f, 0.61e-3f }, { 59, 104, 0.406e-3f, 0.406e-3f }, { 64, 104, 0.305e-3f, 0.305e-3f } };
static const StrSpec ELE[6] = { { 40, 78, 0.40e-3f, 1.17e-3f }, { 45, 87, 0.38e-3f, 0.91e-3f }, { 50, 82, 0.35e-3f, 0.66e-3f }, { 55, 74, 0.43e-3f, 0.43e-3f }, { 59, 69, 0.33e-3f, 0.33e-3f }, { 64, 72, 0.254e-3f, 0.254e-3f } };
static const StrSpec BAS[4] = { { 28, 180, 0.90e-3f, 2.67e-3f }, { 33, 196, 0.75e-3f, 2.16e-3f }, { 38, 213, 0.62e-3f, 1.65e-3f }, { 43, 190, 0.50e-3f, 1.14e-3f } };

// shared left hand / right hand logic: which string and fret plays a note
struct Fretted : Part {
    std::vector<PluckStr> st; const StrSpec* sp = 0; int ns = 0, clock = 0; float scale = 0.648f; int frets = 22; std::vector<StrGeo> geo; std::vector<float> cents; bool strumDown = true;
    // x: the six STRUNG values (materials.h)
    float slipT = 2.0e-6f, slipHi = 0, follow = 1;
    void setup(const StrSpec* s, int n, float L, int fr, float qte, float qve, const float* x) { sp = s; ns = n; scale = L; frets = fr; st.resize(n); geo.resize(n); cents.resize(n); slipT = x[2]; slipHi = x[3]; follow = x[5]; const float mid = (s[0].note + s[n - 1].note) * 0.5f, qve0 = qve, qte0 = qte; for (int i = 0; i < n; i++) { st[i].stop = x[4]; const float h = st[i].hi = (s[i].note - mid) / 12; qve = qve0 * powf(2, x[0] * h); qte = qte0 * powf(2, x[1] * h); StrGeo& g = geo[i]; float f = noteHz(s[i].note); bool wound = s[i].dw > s[i].dc * 1.01f; g.L = L; g.T = s[i].T; g.mu = g.T / (4 * L * L * f * f); g.dc = s[i].dc; g.dw = s[i].dw; g.E = s[i].E; g.qte = qte * (wound ? 1 : 0.35f); g.qve = qve * (wound ? 1 : 0.6f); cents[i] = rndG(rs) * 1.3f; } }
    int pick(float n) {
        for (int i = 0; i < ns; i++) if (st[i].on && fabsf(st[i].note - n) < 0.01f) return i; int best = -1; float bs = 1e9f;
        for (int i = 0; i < ns; i++) { float fr = n - sp[i].note; if (fr < -0.01f || fr > frets) continue; float s = fr * 1.0f + (fr > 9 ? (fr - 9) * 2 : 0) + (st[i].on ? 60 - tmin(50.0f, (clock - st[i].age) * 0.004f) : 0); if (s < bs) { bs = s; best = i; } } return best;
    }
    virtual void rebuild(int i, float fret, float note) = 0;
    void ev(const Ev& e) override {
        if (e.type == EV_ON) { float n = e.a; while (n < sp[0].note) n += 12; while (n > sp[ns - 1].note + frets) n -= 12; int i = pick(n); if (i < 0) return; PluckStr& s = st[i]; float fr = n - sp[i].note;
            if (s.note != n) { bool slide = s.fret > 0 && fr > 0 && s.dampT < 100 && sp[i].dw > sp[i].dc * 1.01f; rebuild(i, fr, n); if (slide && rnd01(rs) < 0.35f) { s.sq = 0.35f * rnd01(rs); s.sqF = 1200 + 1600 * rnd01(rs); } }
            s.on = true; s.age = clock; s.dampT = 0; s.damp = 0; pluck(s, clampf(e.b, 0.02f, 1)); }
        else if (e.type == EV_OFF) { for (auto& s : st) if (s.on && fabsf(s.note - e.a) < 0.01f) { s.on = false; s.dampT = 38; s.age = clock; } }
        else if (e.type == EV_PANIC) { for (auto& s : st) { s.on = false; s.b.clear(); s.pull = 0; } }
    }
    float hMax = 0.0032f, beta0 = 0.18f, width = 0.0015f, noiseK = 1, slip0 = 1.2e-4f;
    void pluck(PluckStr& s, float v) {   // no two plucks land in the same place, at the same angle or with the same bite
        // velocity: pulled further, nearer the bridge, let go faster. At 0.7 everything sits where it was matched with the recordings
        s.slip = slip0 * tmax(0.0f, 0.7f - v) / 0.7f + slipT * powf(2, slipHi * s.hi) * (1.5f - 0.714f * v); s.pBeta = clampf((beta0 * (1.25f - 0.357f * v) * (1 + 0.02f * rndG(rs))) * powf(scale / s.g.L, follow), 0.03f, 0.48f); s.pW = width * (1.5f - 0.75f * v) * (1 + 0.12f * rndG(rs)); s.pAng = 0.45f + 0.18f * rndG(rs); s.pVel = hMax * 0.551f * (0.08f + 0.92f * powf(v / 0.7f, 1.8f)) * (1 + 0.05f * rndG(rs)) * tmin(1.0f, sqrtf(s.g.L / scale) * 1.05f);
        s.pullN = (int)(SR * lerpf(0.006f, 0.0025f, v)); s.pull = s.pullN; s.F0 = s.pullForce(s.pVel) * cosf(s.pAng); s.nzA = noiseK * s.F0 * 0.05f; s.b.act = s.b.n;
    }
    // returns the static pull and the scrape as force at the bridge; advances the pick
    void pickStep(PluckStr& s, float* extra, float* scrape, int N) {
        for (int i = 0; i < N; i++) { float x = 0, z = 0; if (s.pull > 0) { float t = 1 - s.pull / (float)s.pullN; x = s.F0 * t * t * (3 - 2 * t); if (--s.pull == 0) s.release(); } if (s.nzA > 1e-6f) { z = s.nz.hp(rndS(rs)) * s.nzA; s.nzA *= 0.9965f; } if (s.sq > 0.001f) { z += s.sqB.run(rndS(rs)) * s.sq * 0.4f; s.sq *= 0.9996f; } extra[i] = x; scrape[i] = z; }
        if (s.sq > 0.001f) { s.sqF *= 1.012f; s.sqB.bp(s.sqF, 6); }
    }
};

// zeros of the Bessel functions (drums.h): where circular skins put their modes
struct Zero { int m, n; float j; };
static const std::vector<Zero>& besselZeros();

// ---- acoustic guitar, nylon guitar, upright bass, banjo: strings push the bridge; the top, the back and the air inside move and
// radiate. The banjo has a stretched skin where the others have wood.
enum { BOX_STEEL, BOX_NYLON, BOX_UPRIGHT, BOX_BANJO };
struct BoxSpec { int mat; const StrSpec* st; int ns; float scale; int frets; float hMax, a, b, rho, top, back, backDrive, backRho, V, r, drop; int maxM; u32 seed; };
static const BoxSpec BOX[4] = {
    { AG_QTE, ACO, 6, 0.648f, 20, 0.0033f, 0.37f, 0.47f, 1.5f, 188, 228, 0.10f, 2.2f, 0.0145f, 0.050f, 0.86f, 11, 101 },
    { NG_QTE, NYL, 6, 0.650f, 19, 0.0038f, 0.36f, 0.48f, 1.3f, 205, 242, 0.12f, 2.0f, 0.0140f, 0.043f, 0.86f, 11, 102 },
    { UB_QTE, UPR, 4, 1.060f, 24, 0.0065f, 0.66f, 1.10f, 3.4f, 104, 138, 0.15f, 3.6f, 0.2000f, 0.100f, 1.12f, 15, 103 },
    { BJ_QTE, BJO, 5, 0.670f, 22, 0.0026f, 0.28f, 0.28f, 0.35f, 335, 0, 0, 0, 0.0055f, 0.045f, 0.80f, 0, 104 } };
struct Acoustic : Fretted {
    Bank body, echo; float xb[CHUNK] = {};   // echo: the same body moved only by the played strings, so the idle strings can answer it without a feedback loop
    float gain = 1, rest = 1, wasV = 0; int idle = 0; Biquad shp;   // rest: how firmly the hands lie on the strings that aren't playing
    Acoustic(u32 seed, const Mat& mm, int type = BOX_STEEL) {
        const BoxSpec& X = BOX[type]; rest = type == BOX_UPRIGHT ? 14.0f : 1.0f; slip0 = type == BOX_UPRIGHT ? 6.0e-4f : type == BOX_NYLON ? 1.6e-4f : 1.2e-4f; Mat m = mm; for (int i = 0; i <= AG_GAIN; i++) m[i] = mm[X.mat + i]; rs = seedOf(seed, X.seed); mt = m; setup(X.st, X.ns, X.scale, X.frets, m[AG_QTE], m[AG_QVE], &m.v[AG_QHI]); u32 me = rs; rs = seedOf(X.seed, 4242 + (u32)m[AG_BODY]);   /* the design is always the same; only small differences between copies come from the seed */ beta0 = m[AG_POS]; width = m[AG_WIDTH]; hMax = X.hMax; noiseK = m[AG_NOISE];
        struct Md { float f, q, g, rad; }; std::vector<Md> md; const float a = X.a, b = X.b, Dx = 180, Dy = 60, H = 60, rho = X.rho, S = a * b * 0.92f; auto F = [&](float m, float n) { return sqrtf(Dy * powf(m / a, 4) + 2 * H * sq(m * n / (a * b)) + Dx * powf(n / b, 4)); }; const float f11 = F(1, 1);
        const float Q = m[AG_BODYQ], tilt = m[AG_TILT];
        auto plate = [&](float base, float drive, float mass, int maxM, float radK) { for (int i = 1; i <= maxM; i++) for (int n = 1; n <= maxM; n++) { float f = base * powf(F((float)i, (float)n) / f11, 0.86f) * (1 + 0.025f * rndG(rs)); if (f > 9000) continue; float sh = sinf(i * PI * (0.53f + 0.008f * rndG(rs))) * sinf(n * PI * (0.36f + 0.01f * rndG(rs))) + 0.06f * rndG(rs);
            float eff = (i & 1 && n & 1) ? 0.30f / (i * n) + 0.05f : 0.03f; eff = tmin(1.0f, eff + 0.35f * powf(f / 5000, 1.3f)) * powf(f / 1000, tilt); Md x = { f, Q * (1 + 0.25f * rndG(rs)) * powf(f / 200, -0.18f), sh * sh * drive / mass * m[AG_COUPLE], AIR_RHO * AIR_C * sqrtf(eff * S * 0.25f / (4 * PI)) * (sh > 0 ? 1.0f : -1.0f) }; md.push_back(x); } };
        if (type == BOX_BANJO) { const float R = a / 2, Sk = PI * R * R; for (auto& z : besselZeros()) { if (z.j > 42) break; float f = X.top * powf(z.j / 2.405f, 1.02f) * (1 + 0.012f * rndG(rs)); if (f > 9500) continue; float n2 = sq((float)_jn(z.m + 1, z.j)) * (z.m ? 0.5f : 1), ph = (float)_jn(z.m, z.j * 0.38f), eff = tmin(1.0f, (z.m ? 0.06f : 0.45f) + 0.35f * powf(f / 5000, 1.3f)) * powf(f / 1000, tilt); Md x = { f, Q * (1 + 0.25f * rndG(rs)) * powf(f / 200, -0.18f), ph * ph / (rho * Sk * n2) * m[AG_COUPLE] * 0.25f, AIR_RHO * AIR_C * sqrtf(eff * Sk * n2 / (4 * PI)) * (ph > 0 ? 1.0f : -1.0f) }; md.push_back(x); } }
        else { plate(X.top, 1, rho * S / 4, X.maxM, 1); plate(X.back, X.backDrive, X.backRho * S / 4, X.maxM / 2 + 1, 0.6f); }
        // a body much smaller than the wave only pushes air to and fro around itself: low notes leave a small box weakly
        { const float ra = sqrtf(S / PI); for (auto& x : md) { float ka = TAU * x.f / AIR_C * ra; x.rad *= ka / sqrtf(1 + ka * ka); } }
        // the air in the box breathing through the soundhole, pushed down in pitch by the top it is coupled to; a bigger top is harder for it to move
        { float V = X.V, r = X.r, A = PI * r * r, l = 1.7f * r, fh = AIR_C / TAU * sqrtf(A / (V * l)); fh *= X.drop; Md x = { fh, type == BOX_UPRIGHT ? 8.0f : 18.0f, m[AG_COUPLE] / tmax(0.12f, rho * S * 1.1f), AIR_RHO * AIR_C * sqrtf(0.10f * S * 0.25f / (4 * PI)) * -2.2f * m[AG_AIR] }; md.push_back(x); }
        rs = me; for (auto& x : md) { x.f *= 1 + 0.002f * rndG(rs); x.rad *= dbToLin(0.4f * rndG(rs)); }
        body.init((int)md.size(), 1, 2); for (size_t k = 0; k < md.size(); k++) { body.setMode((int)k, md[k].f, PI * md[k].f / tmax(8.0f, md[k].q)); body.in[0][k] = md[k].g * TS; body.out[0][k] = md[k].rad / body.w[k];   /* sound follows the wood's acceleration: chunk() differentiates */ body.out[1][k] = 1.0f / body.w[k]; }
        echo = body; echo.nout = 1; echo.out[0] = body.out[1]; body.nout = 1; body.outVel[0] = true; for (int i = 0; i < ns; i++) rebuild(i, 0, sp[i].note); gain = m[AG_GAIN]; shp.hp(type == BOX_UPRIGHT ? 36.0f : 45.0f, 0.7f);
    }
    void rebuild(int i, float fr, float nt) override {
        PluckStr& s = st[i]; float hz = noteHz(nt) * powf(2, (cents[i] + (fr > 0 ? 1.2f * rndG(rs) : 0)) / 1200); s.build(geo[i], fr, nt, hz, ns == 4 ? 144 : 104, 2, 1, [&](float w) { return bankY(body, 0, w); }, rs); int pn = s.plane(); float m = s.modalMass(), Z = s.g.T;
        for (int k = 0; k < s.b.n; k++) { if (!s.b.live(k)) continue; bool ho = k >= pn; s.b.out[0][k] = Z * s.kn[k] / s.b.w[k] * (ho ? 0.25f : 1); s.b.in[0][k] = sinf(s.kn[k] * 0.12f) * TS / m; s.b.in[1][k] = ho ? 0 : Z * s.kn[k] * TS / m; }
    }
    bool chunk(float* const* o, int N) override {
        clock += N; float F[CHUNK] = {}, Fon[CHUNK] = {}, ex[CHUNK], sc[CHUNK], zero[CHUNK] = {}; bool live = false;
        for (auto& s : st) {
            bool held = s.pull > 0; pickStep(s, ex, sc, N); memset(ex, 0, sizeof ex); const float* f[2] = { sc, s.on ? zero : xb };
            if (held && s.pull == 0) for (int k = 0; k < body.n; k++) if (body.live(k)) body.s[k] += s.F0 * body.in[0][k] * SR / body.w[k] * expf(-sq(body.w[k] * s.slip) * 0.5f);
            // (above) the pull had already bent the top; letting go releases that too. Below: fingers and palm quieten what isn't played
            if (s.pull > 0) s.dampT = 250; else if (s.on) s.dampT = 0; else if (s.dampT == 0) s.dampT = rest; else if (s.dampT > rest * 1.5f && clock - s.age > SR / 2) { int i = (int)(&s - &st[0]); if (s.fret > 0) rebuild(i, 0, sp[i].note); s.dampT = rest; }
            s.tension(); float g[CHUNK] = {}; float* fo[1] = { g }; s.b.run(f, fo, N); for (int i = 0; i < N; i++) { g[i] += ex[i] + sc[i] * 0.8f; F[i] += g[i]; if (s.on || s.pull > 0) Fon[i] += g[i]; } if ((clock & 1023) < N) s.b.prune(1e-9f); live |= s.on || s.pull > 0;
        }
        const float *f[1] = { F }, *f2[1] = { Fon }; memset(xb, 0, sizeof xb); float p[CHUNK] = {}; float *bo[1] = { p }, *eo[1] = { xb }; body.run(f, bo, N); echo.run(f2, eo, N); float pk = 0; for (int i = 0; i < N; i++) { const float ac = (p[i] - wasV) * SR; wasV = p[i]; o[0][i] = shp.run(ac) * gain; pk = tmax(pk, fabsf(o[0][i])); } if (live || pk > 2e-7f) idle = 0; else idle++; return idle < 200;
    }
};

// ---- valve amplifier and loudspeaker ------------------------------------------------------------------------------------------
struct AmpSet { float drive = 0.3f, bass = 0.5f, mid = 0.5f, treble = 0.5f, vol = 0.5f; };
struct Amp {
    struct Tone { double b[4], a[4], z[3]; void set(double l, double m, double t) {   // the three-knob passive tone stack of a classic valve amp
        double R1 = 250e3, R2 = 1e6, R3 = 25e3, R4 = 56e3, C1 = 250e-12, C2 = 20e-9, C3 = 20e-9; double b1 = t * C1 * R1 + m * C3 * R3 + l * (C1 * R2 + C2 * R2) + (C1 * R3 + C2 * R3), b2 = t * (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + m * (C1 * C3 * R1 * R3 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + l * (C1 * C2 * R1 * R2 + C1 * C2 * R2 * R4 + C1 * C3 * R2 * R4) + l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3) + (C1 * C2 * R1 * R3 + C1 * C2 * R3 * R4 + C1 * C3 * R3 * R4);
        double q = C1 * C2 * C3, b3 = l * m * q * (R1 * R2 * R3 + R2 * R3 * R4) - m * m * q * (R1 * R3 * R3 + R3 * R3 * R4) + m * q * (R1 * R3 * R3 + R3 * R3 * R4) + t * q * R1 * R3 * R4 - t * m * q * R1 * R3 * R4 + t * l * q * R1 * R2 * R4; double a1 = (C1 * R1 + C1 * R3 + C2 * R3 + C2 * R4 + C3 * R4) + m * C3 * R3 + l * (C1 * R2 + C2 * R2);
        double a2 = m * (C1 * C3 * R1 * R3 - C2 * C3 * R3 * R4 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + l * (C1 * C2 * R2 * R4 + C1 * C2 * R1 * R2 + C1 * C3 * R2 * R4 + C2 * C3 * R2 * R4) + (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4 + C1 * C2 * R3 * R4 + C1 * C2 * R1 * R3 + C1 * C3 * R3 * R4 + C2 * C3 * R3 * R4);
        double a3 = l * m * q * (R1 * R2 * R3 + R2 * R3 * R4) - m * m * q * (R1 * R3 * R3 + R3 * R3 * R4) + m * q * (R3 * R3 * R4 + R1 * R3 * R3 - R1 * R3 * R4) + l * q * R1 * R2 * R4 + q * R1 * R3 * R4; double c = 2.0 * SR, c2 = c * c, c3 = c2 * c; double A[4] = { 1 + a1 * c + a2 * c2 + a3 * c3, 3 + a1 * c - a2 * c2 - 3 * a3 * c3, 3 - a1 * c - a2 * c2 + 3 * a3 * c3, 1 - a1 * c + a2 * c2 - a3 * c3 }, B[4] = { b1 * c + b2 * c2 + b3 * c3, b1 * c - b2 * c2 - 3 * b3 * c3, -b1 * c - b2 * c2 + 3 * b3 * c3, -b1 * c + b2 * c2 - b3 * c3 };
        for (int i = 0; i < 4; i++) { b[i] = B[i] / A[0]; a[i] = A[i] / A[0]; } }
        float run(float x) { double y = b[0] * x + z[0]; z[0] = b[1] * x - a[1] * y + z[1]; z[1] = b[2] * x - a[2] * y + z[2]; z[2] = b[3] * x - a[3] * y; return (float)y; } } tone = {};
    AmpSet set; Biquad up[2], dn[2]; OnePole cp1, cp2, cp3; float sag = 0, last = 0; std::vector<float> ir, hist; int hp = 0; bool bassAmp = false; u32 rs = 7; float hum = 0;
    void init(bool isBass, float low, float pres, float roll, u32 seed, u32 design) {
        bassAmp = isBass; rs = seedOf(seed, 303); for (int i = 0; i < 2; i++) { up[i].lp(15000 / 4.0f, i ? 1.31f : 0.54f); dn[i] = up[i]; } cp1.set(isBass ? 8.0f : 30.0f); cp2.set(isBass ? 8.0f : 40.0f); cp3.set(isBass ? 6.0f : 25.0f);
        // cabinet: sealed-box resonance, rising cone breakup, then the voice coil rolls off. Every cone breaks up a little differently.
        std::vector<float> rp(64); u32 r2 = rs, r3 = seedOf(design, 303); for (auto& x : rp) x = rndG(r3) + 0.2f * rndG(r2); const float fb = isBass ? 58.0f : 92.0f, Q = isBass ? 0.9f : 1.25f;
        ir = minPhase([&](float f) { f = tmax(f, 8.0f); float r = f / fb; float hp2 = r * r / sqrtf(sq(1 - r * r) + sq(r / Q)); float lg = log2f(f / 60), k = clampf(lg * 7, 0, 62.9f); int i = (int)k; float rip = lerpf(rp[i], rp[i + 1], k - i) * smooth(200, 1500, f) * (isBass ? 1.4f : 1.9f); float br = pres * expf(-sq(log2f(f / (isBass ? 1900.0f : 2700.0f)) / 0.62f)); float lw = low * expf(-sq(log2f(f / (fb * 1.5f)) / 1.0f)); float ro = 1 / sqrtf(1 + powf(f / roll, isBass ? 7.0f : 9.0f)); return hp2 * ro * dbToLin(rip + br + lw); }, 512); hist.assign(1024, 0); tone.set(0.5, 0.5, 0.5);
    }
    void apply(const AmpSet& s) { set = s; double l = exp((s.bass - 1) * 3.4); tone.set(l, s.mid, s.treble); }
    static float tri(float x) { return x > 0 ? x / (1 + 0.55f * x + 0.12f * x * x) * 1.0f : tanhf(x * 0.9f) / 0.9f; }   // grid conduction on one side, cutoff on the other
    void run(const float* x, float* o, int N) {
        float g1 = bassAmp ? 0.5f * powf(20, set.drive) : 1.1f * powf(60, set.drive), g2 = bassAmp ? 1.5f * powf(3, set.drive) : 2.2f * powf(12, set.drive); float mk = 1.0f / powf(tmax(0.6f, g1 * g2 * 0.35f), 0.62f);
        for (int i = 0; i < N; i++) {
            float in = x[i], y = 0; for (int k = 0; k < 4; k++) { float u = lerpf(last, in, (k + 1) * 0.25f); u = up[1].run(up[0].run(u)); float a = tri(u * g1 + 0.12f) - 0.119f; a = tri(-a * g2 * (1 - sag) - 0.10f) + 0.099f; y = dn[1].run(dn[0].run(a)); } last = in; y = cp1.hp(y); float t = tone.run(y) * 3.2f; float p = t * 2.0f * mk * (0.6f + set.vol) ; p = tanhf(p * 0.9f) / 0.9f; sag += (tmin(0.25f, fabsf(p) * 0.18f) - sag) * 0.0009f; p = cp3.hp(p);
            hum += 60 * TS; if (hum > 1) hum -= 1; p += (sinf(TAU * hum) * 0.3f + sinf(TAU * 2 * hum) * 0.5f + sinf(TAU * 3 * hum) * 0.15f) * 4e-5f + rndS(rs) * 5e-5f * (1 + set.drive * 3);
            hp = (hp - 1) & 511; hist[hp] = hist[hp + 512] = p; const float* h = &hist[hp]; __m256 s = _mm256_setzero_ps(); for (int k = 0; k < 512; k += 8) s = _mm256_fmadd_ps(_mm256_loadu_ps(h + k), _mm256_loadu_ps(&ir[k]), s); __m128 q = _mm_add_ps(_mm256_castps256_ps128(s), _mm256_extractf128_ps(s, 1)); q = _mm_hadd_ps(q, q); q = _mm_hadd_ps(q, q); o[i] += _mm_cvtss_f32(q);
        }
    }
};

// ---- electric guitar and bass: a magnet and coil watch the string at one spot; coil and cable form a resonant low-pass ------------
struct Electric : Fretted {
    bool bass; Amp amp; Biquad coil; float dead0 = 0.0006f, dcx = 0, gain = 1, pup = 0.06f, sens = 1; int idle = 0; AmpSet as;
    Electric(bool isBass, u32 seed, const Mat& m) : bass(isBass) {
        rs = seedOf(seed, isBass ? 202 : 201); mt = m; int o = isBass ? BG_QTE - EG_QTE : 0; setup(isBass ? BAS : ELE, isBass ? 4 : 6, isBass ? 0.864f : 0.648f, 22, m[EG_QTE + o], m[EG_QVE + o], &m.v[EG_QHI + o]); beta0 = m[EG_POS + o]; width = m[EG_WIDTH + o]; hMax = isBass ? 0.0045f : 0.0024f; pup = m[EG_PUP + o]; noiseK = isBass ? 0.15f : 0.5f; if (isBass) slip0 = 2.5e-4f;
        float Lc = isBass ? 5.0f : 3.4f, Cc = isBass ? 700e-12f : 560e-12f; coil.lp(1.0f / (TAU * sqrtf(Lc * Cc)), isBass ? 1.1f : 1.9f); amp.init(isBass, m[EG_LOW + o], m[EG_PRES + o], m[EG_ROLL + o], seed, isBass); gain = m[EG_GAIN + o]; as.drive = m[EG_DRIVE + o]; as.bass = m[EG_BASS + o]; as.mid = m[EG_MID + o]; as.treble = m[EG_TREB + o]; dead0 = m[EG_DEAD + o]; amp.apply(as); for (int i = 0; i < ns; i++) rebuild(i, 0, sp[i].note);
    }
    void rebuild(int i, float fr, float nt) override {
        PluckStr& s = st[i]; float hz = noteHz(nt) * powf(2, (cents[i] + (fr > 0 ? 1.2f * rndG(rs) : 0)) / 1200); u32 q = rs; float dead = dead0 * (1 + 0.8f * sinf(nt * 2.3f)); (void)q; s.build(geo[i], fr, nt, hz, bass ? 120 : 104, 1, 2, [&](float w) { Cx y = { dead / (1 + sq(w / 9000)), 0 }; return y; }, rs); int pn = s.plane(); float m = s.modalMass(), xp = pup * scale, ap = 0.009f;   // dead: a solid body still absorbs a little, unevenly along the neck
        s.b.outVel[1] = true; for (int k = 0; k < s.b.n; k++) { if (!s.b.live(k)) continue; float kk = s.kn[k], a = kk * ap, w = sinf(kk * xp) * (a < 0.01f ? 1 : sinf(a) / a) * (k >= pn ? 0.35f : 1); s.b.out[0][k] = w / s.b.w[k]; s.b.out[1][k] = w; s.b.in[0][k] = sinf(kk * 0.12f) * TS / m; }
    }
    void ev(const Ev& e) override { if (e.type == EV_CTL) { float* p[5] = { &as.drive, &as.bass, &as.mid, &as.treble, &as.vol }; int k = (int)e.a; if (k >= 0 && k < 5) { *p[k] = e.b; amp.apply(as); } return; } Fretted::ev(e); }
    bool chunk(float* const* o, int N) override {
        clock += N; float e[CHUNK] = {}, ex[CHUNK], sc[CHUNK]; bool live = false; const float a = 2 / (bass ? 0.0065f : 0.0045f);
        for (auto& s : st) { pickStep(s, ex, sc, N); if (s.pull > 0) s.dampT = 250; else if (s.on) s.dampT = 0; else if (s.dampT == 0) s.dampT = 38; s.tension(); const float* f[1] = { sc }; float x[CHUNK] = {}, v[CHUNK] = {}; float* fo[2] = { x, v }; s.b.run(f, fo, N); for (int i = 0; i < N; i++) { float u = clampf(x[i] * a, -0.7f, 0.7f); e[i] += v[i] * (1 + u + 0.75f * u * u); } if ((clock & 1023) < N) s.b.prune(1e-10f); live |= s.on || s.pull > 0; }
        for (int i = 0; i < N; i++) e[i] = coil.run(e[i]) * (bass ? 0.55f : 0.8f); float p[CHUNK] = {}; amp.run(e, p, N); float pk = 0; for (int i = 0; i < N; i++) { o[0][i] = p[i] * gain; pk = tmax(pk, fabsf(p[i])); } if (live || pk > 1e-3f) idle = 0; else idle++; return idle < 400;
    }
};

// ---- grand piano: felt hammers, one to three strings a note in two planes, dampers, and a ribbed spruce soundboard ----------------
struct Piano : Part {
    struct Vo { Bank b; int key = -1, hN = 0, hP = 0, age = 0, quietN = 0; bool down = false, act = false; float F[640]; float damp = 0; int zone = 0; float zf = 0; };
    static const int NV = 40; std::vector<Vo> vo; Bank board, symp; bool ped = false; int clock = 0, idle = 0; float kn[4] = {}, knA = 0, kv[CHUNK] = {}; OnePole kl, kh; float wasA = 0, wasB = 0, gain = 1, tension[88], tune[88][3]; std::vector<float> phi[4];
    static float ip(const float* k, const float* v, int n, float x) { if (x <= k[0]) return v[0]; for (int i = 1; i < n; i++) if (x <= k[i]) return lerpf(v[i - 1], v[i], (x - k[i - 1]) / (k[i] - k[i - 1])); return v[n - 1]; }
    static float lenOf(float k) { static const float K[8] = { 0, 19, 27, 39, 51, 63, 75, 87 }, L[8] = { 0.405f, 0.223f, 0.14f, -0.431f, -1.079f, -1.715f, -2.323f, -2.957f }; return expf(ip(K, L, 8, k)); }
    static float diaOf(float k) { static const float K[6] = { 0, 19, 20, 39, 63, 87 }, D[6] = { 1.55f, 1.10f, 1.10f, 1.00f, 0.88f, 0.78f }; return ip(K, D, 6, k) * 1e-3f; }
    StrGeo geo(int k) const { StrGeo g = {}; float f = noteHz(21.0f + k); g.L = lenOf((float)k); g.dc = diaOf((float)k); if (k < 20) { g.T = lerpf(1300, 850, k / 19.0f); g.mu = g.T / (4 * g.L * g.L * f * f); g.dw = sqrtf(4 * g.mu / (PI * 8400)); } else { g.mu = 7850 * PI * g.dc * g.dc / 4; g.T = 4 * g.L * g.L * f * f * g.mu; g.dw = g.dc; } return g; }
    Piano(u32 seed, const Mat& m) {
        rs = seedOf(seed, 404); mt = m; nout = 2; vo.resize(NV); gain = m[PN_GAIN]; kl.set(m[PN_KNF]); kh.set(45);
        for (int k = 0; k < 88; k++) { float st = k > 39 ? 25 * powf((k - 39) / 48.0f, 2.5f) : -15 * powf((39 - k) / 39.0f, 2.5f); float drift = rndG(rs) * 0.8f; for (int j = 0; j < 3; j++) tune[k][j] = st + drift + rndG(rs) * m[PN_MISTUNE]; }
        // soundboard modes: sparse and distinct at the bottom, a dense field above. Four bridge zones see different mode shapes.
        u32 me = rs; rs = seedOf(404, 4242 + (u32)m[PN_BODY]); std::vector<float> f; float x = 58; while (x < 9000 && f.size() < 400) { f.push_back(x * (1 + 0.006f * rndG(rs))); float dens = 0.058f / (1 + powf(x / 2600, 1.5f)); x += (0.45f + 1.1f * rnd01(rs)) / dens; }
        const float mass = 9.0f / 4, S = 1.45f; board.init((int)f.size(), 4, 2); for (auto& p : phi) p.assign(board.n, 0);
        for (size_t k = 0; k < f.size(); k++) { board.setMode((int)k, f[k] * (1 + 0.002f * rndG(me)), PI * f[k] / (m[PN_BOARDQ] * (1 + 0.2f * rndG(rs)) * powf(tmax(1.0f, f[k] / 800), -0.25f))); float eff = tmin(1.0f, sq(f[k] / m[PN_CORNER])) * (0.35f + 0.65f * smooth(500, 2500, f[k])) * powf(f[k] / 1000, m[PN_TILT]), r = AIR_RHO * AIR_C * sqrtf(eff * S * 0.25f / (4 * PI)), pn = rndS(rs) * 0.55f; float sg = rnd01(rs) < 0.5f ? 1.0f : -1.0f;
            float zs = 1; for (int z = 0; z < 4; z++) { if (rnd01(rs) < 0.30f * smooth(80, 500, f[k])) zs = -zs; float ph = zs * (0.35f + 0.65f * rnd01(rs)) * m[PN_COUPLE]; if (z == 0) ph *= smooth(20, 75, f[k]); phi[z][k] = ph; board.in[z][k] = ph * TS / mass; } board.outVel[0] = board.outVel[1] = true; board.out[0][k] = r * sg * (1 + pn); board.out[1][k] = r * (rnd01(rs) < smooth(500, 2500, f[k]) * 0.4f ? -sg : sg) * (1 - pn); }
        for (int j = 0; j < 2; j++) for (int k = 0; k < board.n; k++) board.out[j][k] /= board.w[k];   // sound follows the board's acceleration: chunk() differentiates
        // the other strings answer through the bridge while the dampers are up
        rs = me; symp.init(240, 1, 1); for (int i = 0; i < 240; i++) { int k = i / 4 + 4, h = i % 4 + 1; float hz = noteHz(21.0f + k) * h * powf(2, rndG(rs) * 1.5f / 1200); if (hz > 8000) continue; symp.setMode(i, hz, 0.9f + hz * 0.0012f); symp.in[0][i] = 0.9f * TS * 60; symp.out[0][i] = 0.5f * (rnd01(rs) < 0.5f ? 1.0f : -1.0f); } symp.retune(0, 40);
    }
    Cx boardY(int z, float w) const { Cx y = { 0, 0 }; const float mass = 9.0f / 4; for (int k = 0; k < board.n; k++) { if (!board.live(k)) continue; if (fabsf(board.w[k] - w) > 2600) continue; float g = phi[z][k] * phi[z][k] / mass, a = board.w[k] * board.w[k] - w * w, d = 2 * board.sig[k] * w, m = a * a + d * d; y.r += g * w * d / m; y.i += g * w * a / m; } return y; }
    float strikeAt(float kf) const { return clampf(mt[PN_STRK] * powf(2, mt[PN_SKHI] * (kf / 87 - 0.45f)) * (kf < 39 ? 0.12f : lerpf(0.12f, 0.065f, clampf((kf - 39) / 36, 0, 1))), 0.02f, 0.45f); }
    void build(Vo& v, int k) {
        StrGeo g = geo(k); v.key = k; int ns = k < 9 ? 1 : k < 20 ? 2 : 3; float f0 = noteHz(21.0f + k), B = strB(g), z = clampf(k / 87.0f * 3.6f - 0.3f, 0, 3); v.zone = tmin((int)z, 2); v.zf = z - v.zone; int zn = (int)(z + 0.5f); int N = 0; while (N < 88 && f0 * (N + 1) * sqrtf(1 + B * sq(N + 1.0f)) < 14500) N++; N = tmax(N, 2); v.b.init(N * (ns + 1), 1, 1);
        static const float KK[3] = { 15, 39, 75 }; float lb3 = log10f(6.25e-9f), kf = (float)k; const float Kb[3] = { log10f(7.5e-9f), lb3, log10f(4.0e-10f) }; float b3 = powf(10, ip(KK, Kb, 3, kf)) * mt[PN_B3] * expf(mt[PN_B3HI] * (k / 87.0f - 0.45f)), b1 = mt[PN_B1] * expf(mt[PN_SLOPE] * (k / 87.0f - 0.4f)), m = g.mu * g.L * 0.5f; float al = strikeAt(kf);
        for (int j = 0; j <= ns; j++) for (int i = 0; i < N; i++) { int q = j * N + i; float h = i + 1.0f; bool ho = j == ns; float f = f0 * h * sqrtf(1 + B * h * h) / sqrtf(1 + B) * powf(2, tune[k][ho ? 0 : j] / 1200), w = TAU * f; Cx y = boardY(zn, w); float c = ho ? 0.10f : 1.0f; float s = b1 + b3 * w * w + g.T * y.r / g.L * c; f -= g.T * clampf(y.i, -0.0012f, 0.0012f) / g.L * c / TAU; v.b.setMode(q, f, s); float ph = sinf(h * PI * al) * expf(-sq(h * PI * 0.004f / g.L) * 0.5f);
            v.b.in[0][q] = ph * TS / m * (ho ? 0.16f : 1 + 0.06f * rndG(rs)); v.b.out[0][q] = g.T * (h * PI / g.L) / w * (ho ? 0.35f * mt[PN_HOR] : 1); }
    }
    void ev(const Ev& e) override {
        if (e.type == EV_ON) {
            int k = (int)(e.a + 0.5f) - 21; while (k < 0) k += 12; while (k > 87) k -= 12; Vo* v = 0; for (auto& x : vo) if (x.act && x.key == k) v = &x; if (!v) { int old = 0x7fffffff; for (auto& x : vo) { if (!x.act) { v = &x; break; } int a = x.age + (x.down ? 1 << 28 : 0); if (a < old) { old = a; v = &x; } } build(*v, k); }
            v->act = true; v->down = true; v->age = clock; v->quietN = 0; v->b.act = v->b.n; v->b.retune(0, 0); v->damp = 0;
            // hammer: 9 g of felt-covered wood in the middle of the keyboard, stiffer and lighter towards the top; felt hardens as it compresses
            static const float KK[3] = { 15, 39, 75 }, Mh[3] = { 4.9e-3f, 2.97e-3f, 2.2e-3f }, Kh[3] = { 8.60f, 9.65f, 12.0f }, Ph[3] = { 2.3f, 2.5f, 3.0f }; float kf = (float)k, vel = clampf(e.b, 0.02f, 1); Tip t = { ip(KK, Mh, 3, kf) * mt[PN_HMASS], powf(10, ip(KK, Kh, 3, kf) + mt[PN_HHI] * (k / 87.0f - 0.45f)) * mt[PN_HARD] * powf(vel / 0.7f, 0.8f) * (1 + 0.08f * rndG(rs)), ip(KK, Ph, 3, kf), -0.10f }; float v0 = (0.35f + 5.2f * powf(vel, 1.7f)) * (1 + 0.02f * rndG(rs));
            StrGeo g = geo(k); float m = g.mu * g.L * 0.5f; int N = 0; std::vector<float> w, s, gg; float al = strikeAt(kf); float f0 = noteHz(21.0f + k), B = strB(g); while (N < 160 && f0 * (N + 1) < 40000) { float h = N + 1.0f; w.push_back(TAU * f0 * h * sqrtf(1 + B * h * h)); s.push_back(3); gg.push_back(sq(sinf(h * PI * al)) * expf(-sq(h * PI * 0.003f / g.L)) / m); N++; }
            v->hN = contactSolve(w.data(), s.data(), gg.data(), N, t, v0, v->F, 640, 4); v->hP = 0; knA = tmax(knA, mt[PN_KNOCK] * powf(2, mt[PN_KNHI] * (kf / 87 - 0.45f)) * v0 * 3.0f);
        } else if (e.type == EV_OFF) { for (auto& x : vo) if (x.act && x.key == (int)(e.a + 0.5f) - 21) x.down = false; }
        else if (e.type == EV_PEDAL) { ped = e.a > 0.5f; symp.retune(0, ped ? 0.0f : 40.0f); }
        else if (e.type == EV_PANIC) { for (auto& x : vo) { x.act = false; x.b.clear(); } ped = false; symp.retune(0, 40); }
    }
    bool chunk(float* const* o, int N) override {
        clock += N; float Z[4][CHUNK] = {}; bool live = false;
        for (auto& v : vo) {
            if (!v.act) continue; live = true; float d = (v.down || ped || v.key > 68) ? 0 : lerpf(9.0f, 34.0f, v.key / 68.0f); if (d != v.damp) { v.damp += (d - v.damp) * 0.12f; if (fabsf(d - v.damp) < 0.3f) v.damp = d; v.b.retune(0, v.damp); }
            float f[CHUNK] = {}, y[CHUNK] = {}; if (v.hP < v.hN) for (int i = 0; i < N && v.hP < v.hN; i++) f[i] = v.F[v.hP++]; const float* fi[1] = { f }; float* fo[1] = { y }; v.b.run(fi, fo, N); float pk = 0; for (int i = 0; i < N; i++) { Z[v.zone][i] += y[i] * (1 - v.zf); Z[v.zone + 1][i] += y[i] * v.zf; pk = tmax(pk, fabsf(y[i])); } if (pk < 2e-4f && v.hP >= v.hN) { if (++v.quietN > 40) { v.act = false; v.b.clear(); } } else v.quietN = 0;
        }
        if (knA > 1e-4f) for (int i = 0; i < N; i++) { float x = kh.hp(kl.lp(rndS(rs))) * knA; knA *= 0.9978f; Z[0][i] += x; Z[1][i] += x; Z[2][i] += x * 0.6f; }
        if (live || knA > 1e-4f) idle = 0; else idle++; if (idle > 700) return false; float a[CHUNK] = {}, b[CHUNK] = {}; { const float* si[1] = { kv }; float* so[1] = { Z[1] }; symp.run(si, so, N); }
        const float* f[4] = { Z[0], Z[1], Z[2], Z[3] }; float* bo[2] = { a, b }; board.run(f, bo, N); for (int i = 0; i < N; i++) { const float va = a[i], vb = b[i]; a[i] = (va - wasA) * SR; b[i] = (vb - wasB) * SR; wasA = va; wasB = vb; o[0][i] = a[i] * gain; o[1][i] = b[i] * gain; kv[i] = clampf((a[i] + b[i]) * 0.002f, -1, 1); } return true;
    }
};

// ---- tine piano: a rubber tip strikes a steel rod in front of a pickup; a heavy tuned bar keeps it ringing ------------------------
struct Tine : Part {
    struct Vo { float c[5], s[5], cr[5], sr[5], w[5], in[5]; int n = 0, key = -1, age = 0; bool down = false, act = false; float F[512]; int hN = 0, hP = 0; float dm = 1, off = 0, kd = 1, gap = 1; }; std::vector<Vo> vo; Amp amp; AmpSet as; int clock = 0, idle = 0; bool ped = false; float gain = 1, dc = 0; OnePole hpf; Biquad coil;
    Tine(u32 seed, const Mat& m) { rs = seedOf(seed, 505); mt = m; vo.resize(32); amp.init(false, m[RH_LOW], m[RH_PRES], m[RH_ROLL], seed + 9, 2); as.drive = 0.06f; as.bass = m[RH_BASS]; as.mid = m[RH_MID]; as.treble = m[RH_TREB]; amp.apply(as); gain = m[RH_GAIN]; hpf.set(20); coil.lp(5200, 0.9f); }
    void ev(const Ev& e) override {
        if (e.type == EV_CTL) { float* p[5] = { &as.drive, &as.bass, &as.mid, &as.treble, &as.vol }; int k = (int)e.a; if (k >= 0 && k < 5) { *p[k] = e.b; amp.apply(as); } }
        else if (e.type == EV_ON) {
            int k = clampi((int)(e.a + 0.5f), 28, 100); Vo* v = 0; for (auto& x : vo) if (x.act && x.key == k) v = &x; if (!v) { int old = 0x7fffffff; for (auto& x : vo) { if (!x.act) { v = &x; break; } if (x.age < old) { old = x.age; v = &x; } } memset(v->c, 0, sizeof v->c); memset(v->s, 0, sizeof v->s); }
            u32 ks = seedOf(k, 77); float f = noteHz((float)k) * powf(2, rndG(ks) * 1.5f / 1200), hi = (k - 28) / 72.0f; const float sr2 = mt[RH_R2] / 6.27f * powf(2, mt[RH_R2HI] * (hi - 0.35f)); const float R[5] = { 1, 6.27f * sr2, 17.55f * sr2, 1.0016f, 34.4f * sr2 };   /* the tuning spring slows the whole rod more than its overtones, by an amount that depends on where it sits */ const float od = mt[RH_ODEC], bl = clampf(mt[RH_BELL] * expf(mt[RH_BELLHI] * (hi - 0.35f)), 0.01f, 8.0f); const float D[5] = { mt[RH_DEC] * (0.9f + 1.5f * hi), (9 + 30 * hi) * od, (26 + 50 * hi) * od, mt[RH_DEC] * (0.45f + 2 * hi), 70 * od }; float m = lerpf(3.2e-3f, 0.6e-3f, sqrtf(hi)); const float ph[5] = { 0.55f, 0.75f * bl, 0.55f * bl, 0.30f, 0.3f * bl };
            float w[5], sg[5], g[5]; v->n = 0; for (int i = 0; i < 5; i++) { float ff = f * R[i] * (i == 1 || i == 2 ? 1 + 0.012f * rndG(ks) : 1); if (ff > SR * 0.42f) { v->cr[i] = v->sr[i] = 0; v->w[i] = 1; v->in[i] = 0; w[i] = TAU * ff; sg[i] = 100; g[i] = 0; continue; } v->w[i] = w[i] = TAU * ff; sg[i] = D[i]; float r = expf(-D[i] * TS); v->cr[i] = r * cosf(w[i] * TS); v->sr[i] = r * sinf(w[i] * TS); v->in[i] = ph[i] * TS / m; g[i] = ph[i] * ph[i] / m; }
            float vel = clampf(e.b, 0.02f, 1); Tip t = { 0.011f * (1 - 0.5f * hi), 2.2e6f * mt[RH_HARD] * powf(10, hi * 1.2f + mt[RH_HHI] * (hi - 0.35f)) * powf(vel / 0.7f, 0.6f), 1.9f, -0.2f }; v->hN = contactSolve(w, sg, g, 5, t, 0.15f + 1.5f * vel * vel, v->F, 512, 4); v->hP = 0; v->key = k; v->act = v->down = true; v->age = clock; v->dm = 1; v->off = mt[RH_OFF] * expf(mt[RH_OFFHI] * (hi - 0.35f)) * (1 + 0.15f * rndG(ks)); v->kd = 1.0f; v->gap = mt[RH_GAP] * expf(mt[RH_GAPHI] * (hi - 0.35f));   /* the short tines swing less, so a technician sets their pickups closer */
        } else if (e.type == EV_OFF) { for (auto& v : vo) if (v.act && v.key == (int)(e.a + 0.5f)) v.down = false; } else if (e.type == EV_PEDAL) ped = e.a > 0.5f; else if (e.type == EV_PANIC) { for (auto& v : vo) v.act = false; }
    }
    bool chunk(float* const* o, int N) override {
        clock += N; float e[CHUNK] = {}; bool live = false; for (auto& v : vo) { if (!v.act) continue; live = true; const float ig = 1 / v.gap; float dm = (v.down || ped) ? 1 : 0.9990f; float en = 0; for (int i = 0; i < N; i++) { float F = v.hP < v.hN ? v.F[v.hP++] : 0, x = 0, vl = 0; for (int k = 0; k < 5; k++) { float c = (v.c[k] + F * v.in[k]) * dm, s = v.s[k] * dm; v.c[k] = v.cr[k] * c - v.sr[k] * s; v.s[k] = v.cr[k] * s + v.sr[k] * c; vl += v.c[k]; x += v.s[k] / v.w[k]; }
            // the pole piece is a blunt wedge: flux falls off quickly on either side, so big swings bend the wave
            float u = (x + v.off) * ig, q = 1 + u * u; e[i] += -vl * 2 * u / (q * q) * 0.35f; en += vl * vl; } if (en < 1e-9f && v.hP >= v.hN) v.act = false; }
        const float pad = mt[RH_PAD]; for (int i = 0; i < N; i++) e[i] = coil.run(hpf.hp(e[i])) * pad; float p[CHUNK] = {}; amp.run(e, p, N); float pk = 0; for (int i = 0; i < N; i++) { o[0][i] = p[i] * gain / pad;   /* the pad leaves the amp room for hard notes */ pk = tmax(pk, fabsf(p[i])); } if (live || pk > 1e-3f) idle = 0; else idle++; return idle < 400;
    }
};
