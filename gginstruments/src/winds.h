// winds.h - everything that is kept going by a player: violin and cello under a bow, saxophone, trumpet and flute under breath, and the
// tonewheel organ under a motor. Here the sound isn't started and left to ring: the bow, reed, lips or air jet feed back into the string
// or the air column at every sample, and the note exists only because that loop finds a rhythm.
#pragma once
#include "drums.h"

// One sample of a bank driven by a single force that depends on the bank itself. out[0] weighs velocities, out[1] displacements.
static inline void stepBank(Bank& b, float F, float& V, float& X) {
    const __m256 f = _mm256_set1_ps(F); __m256 v = _mm256_setzero_ps(), x = _mm256_setzero_ps();
    for (int k = 0; k < b.n; k += 8) { __m256 c = _mm256_fmadd_ps(f, _mm256_loadu_ps(&b.in[0][k]), _mm256_loadu_ps(&b.c[k])), s = _mm256_loadu_ps(&b.s[k]); const __m256 a = _mm256_loadu_ps(&b.cr[k]), d = _mm256_loadu_ps(&b.sr[k]); __m256 nc = _mm256_fmsub_ps(a, c, _mm256_mul_ps(d, s)); s = _mm256_fmadd_ps(a, s, _mm256_mul_ps(d, c)); _mm256_storeu_ps(&b.c[k], nc); _mm256_storeu_ps(&b.s[k], s); v = _mm256_fmadd_ps(nc, _mm256_loadu_ps(&b.out[0][k]), v); x = _mm256_fmadd_ps(s, _mm256_loadu_ps(&b.out[1][k]), x); }
    auto sum = [](__m256 a) { __m128 q = _mm_add_ps(_mm256_castps256_ps128(a), _mm256_extractf128_ps(a, 1)); q = _mm_hadd_ps(q, q); q = _mm_hadd_ps(q, q); return _mm_cvtss_f32(q); }; V = sum(v); X = sum(x);
}
// The player's ear: listens to the pitch that comes out and leans the note back into tune, as a real player does without thinking
struct Ear {
    double ph = 0; float ur = 0, ui = 0, zr = 0, zi = 0, last = 0, corr = 0, dc = 0, en = 0; int seen = 0;
    void reset() { ur = ui = zr = zi = en = 0; seen = 0; }
    void listen(const float* x, int N, float hz, float limit) {
        // a steady push isn't a note: take it out first, and only trust a pitch that stands clear of the noise
        const float bw = clampf(hz * 0.10f, 9, 40), a = 1 - expf(-TAU * bw * TS), ad = 1 - expf(-TAU * hz * 0.25f * TS); for (int i = 0; i < N; i++) { dc += ad * (x[i] - dc); const float y = x[i] - dc, c = cosf((float)ph), s = sinf((float)ph); ph += TAU * (double)hz * TS; if (ph > TAU) ph -= TAU; ur += a * (y * c - ur); ui -= a * (y * s + ui); zr += a * (ur - zr); zi += a * (ui - zi); en += a * (y * y - en); }
        float an = atan2f(zi, zr), d = an - last; last = an; while (d > PI) d -= TAU; while (d < -PI) d += TAU; if (2 * (zr * zr + zi * zi) < 0.04f * en + 1e-14f) { seen = 0; corr *= 0.999f; return; } if (++seen < 12) return; float err = clampf(d / (TAU * N * TS) / hz, -0.05f, 0.05f), dt = N * TS; corr = clampf(corr - err * dt * (seen * dt < 0.4f ? 22.0f : 6.0f), -limit, limit);
    }
};

// ---- violin and cello ------------------------------------------------------------------------------------------------------------
static const StrSpec VLN[4] = { { 55, 44, 0.30e-3f, 0.80e-3f, 3.0e10f }, { 62, 41, 0.28e-3f, 0.66e-3f, 3.0e10f }, { 69, 52, 0.26e-3f, 0.54e-3f, 3.0e10f }, { 76, 74, 0.26e-3f, 0.26e-3f } };
static const StrSpec VCL[4] = { { 36, 134, 0.55e-3f, 1.75e-3f, 4.0e10f }, { 43, 135, 0.50e-3f, 1.25e-3f, 4.0e10f }, { 50, 139, 0.45e-3f, 0.92e-3f, 4.0e10f }, { 57, 160, 0.40e-3f, 0.66e-3f, 4.0e10f } };
struct Bowed : Part {
    struct S { Bank b; StrGeo g; float note = -1, f0 = 0, gsum = 0, V = 0, X = 0, vb = 0, vT = 0, N0 = 0, fs = 0, bow = 0, bowT = 0, gate = 0, damp = 0, tm = 0, dir = 1; bool on = false, stick = true; int age = 0; float vs = 1; Ear ear; OnePole hair; }; S st[4]; StrGeo geo[4]; const StrSpec* sp; bool cello; int o; Bank body; float gain = 1; int clock = 0, idle = 0; Biquad shp;
    Bowed(bool isCello, u32 seed, const Mat& m) : cello(isCello) {
        rs = seedOf(seed, isCello ? 702 : 701); mt = m; o = isCello ? VC_LOSS - VN_LOSS : 0; sp = isCello ? VCL : VLN; const float L = isCello ? 0.690f : 0.328f; for (int i = 0; i < 4; i++) { StrGeo& g = geo[i]; float f = noteHz(sp[i].note); g.L = L; g.T = sp[i].T; g.mu = g.T / (4 * L * L * f * f); g.dc = sp[i].dc; g.dw = sp[i].dw; g.E = sp[i].E; g.qte = 1.2e-3f * m[VN_LOSS + o]; g.qve = 1.0e-2f * m[VN_LOSS + o]; } u32 me = rs; rs = seedOf(702 - !isCello, 4242 + (u32)m[VN_BODY + o]);   // one design; copies differ a little
        // the body: a few well-known low modes (air in the box, the plates bending together), then a crowd, lifted where the bridge itself resonates
        struct Q { float f, q, a, r; }; std::vector<Q> md; static const float LV[6][3] = { { 272, 0.55f, 1.3f }, { 405, 0.35f, 0.3f }, { 452, 1.0f, 0.9f }, { 540, 1.1f, 1.0f }, { 690, 0.5f, 0.4f }, { 820, 0.6f, 0.5f } }, LC[6][3] = { { 97, 0.55f, 1.3f }, { 146, 0.4f, 0.35f }, { 176, 1.0f, 0.9f }, { 206, 1.0f, 1.0f }, { 290, 0.6f, 0.5f }, { 345, 0.6f, 0.5f } }; const float hf = m[VN_HILLF + o], hg = m[VN_HILL + o], tl = m[VN_TILT + o], f1 = isCello ? 400.0f : 900.0f;
        for (int i = 0; i < 6; i++) { const float* l = isCello ? LC[i] : LV[i]; Q x = { l[0] * (1 + 0.012f * rndG(rs)), 0.75f, l[1], l[2] }; md.push_back(x); } for (float f = f1; f < 12000 && md.size() < 232; f += (isCello ? 24.0f : 48.0f) * (0.4f + 1.2f * rnd01(rs)) * (1 + f / 6000)) { Q x = { f, 1, 0.35f + 0.5f * rnd01(rs), 0.4f + 0.5f * rnd01(rs) }; md.push_back(x); }
        const float M = isCello ? 0.55f : 0.11f, S = isCello ? 0.30f : 0.050f; body.init((int)md.size(), 1, 2); body.nout = 1; body.outVel[0] = true;
        for (size_t k = 0; k < md.size(); k++) { const Q& x = md[k]; float h = (1 + hg * expf(-sq(log2f(x.f / hf) / 0.65f))) / (1 + powf(x.f / (hf * 2.1f), 2.6f)), q = m[VN_BODYQ + o] * x.q * (1 + 0.2f * rndG(rs)), a = x.a * sqrtf(h); body.setMode((int)k, x.f * (1 + 0.002f * rndG(me)), PI * x.f / tmax(5.0f, q)); body.in[0][k] = a * a * m[VN_COUPLE + o] / M * TS; body.out[0][k] = AIR_RHO * AIR_C * sqrtf(tmin(1.0f, sq(x.f / (isCello ? 260.0f : 600.0f)) + 0.08f) * S * 0.5f / (4 * PI)) * x.r * powf(x.f / 1000, tl) * (rnd01(rs) < 0.5f ? -1.0f : 1.0f); }
        rs = me; for (int i = 0; i < 4; i++) { build(i, sp[i].note); st[i].hair.set(900); } gain = m[VN_GAIN + o]; shp.hp(isCello ? 40.0f : 120.0f, 0.7f);
    }
    void build(int i, float nt) {
        S& s = st[i]; std::vector<float> oc = s.b.c, os = s.b.s; s.g = geo[i]; s.g.L = geo[i].L * powf(2, -(nt - sp[i].note) / 12); s.note = nt; { const float k = mt[VN_LOSS + o] * powf(2, mt[VN_LHI + o] * (nt - (cello ? 53.0f : 74.0f)) / 12); s.g.qte = 1.2e-3f * k; s.g.qve = 1.0e-2f * k; } s.f0 = noteHz(nt) * powf(2, rndG(rs) * 2.0f / 1200); s.g.T = 4 * s.g.L * s.g.L * s.f0 * s.f0 * s.g.mu; const float B = strB(s.g), m = s.g.mu * s.g.L * 0.5f; int N = 0; while (N < 112 && s.f0 * (N + 1) * sqrtf(1 + B * sq(N + 1.0f)) < 15500) N++; N = tmax(N, 6);
        s.b.init(N, 1, 2); s.gsum = 0; const float be = bowAt(s); for (int k = 0; k < N; k++) { float h = k + 1.0f, f = s.f0 * h * sqrtf(1 + B * h * h) / sqrtf(1 + B), w = TAU * f; Cx y = bankY(body, 0, w); float sg = strSigma(s.g, f) + s.g.T * tmax(0.0f, y.r) / s.g.L + (nt > sp[i].note + 0.5f ? 5.0f + f * 0.0015f : 0.8f); f -= s.g.T * clampf(y.i, -0.010f, 0.010f) / s.g.L / TAU; s.b.setMode(k, f, sg); }
        reach(s, be, m); if (oc.size() == s.b.c.size()) for (size_t k = 0; k < oc.size(); k++) { s.b.c[k] = oc[k] * 0.6f; s.b.s[k] = os[k] * 0.6f; } s.V = 0; for (int k = 0; k < s.b.n; k++) s.V += s.b.c[k] * s.b.out[0][k];
    }
    float bowAt(const S& s) const { return clampf(mt[VN_BETA + o] * powf((cello ? 0.690f : 0.328f) / s.g.L, mt[VN_BHI + o]), 0.03f, 0.25f); }
    void reach(S& s, float be, float m) { s.gsum = 0; for (int k = 0; k < s.b.n; k++) { if (!s.b.live(k)) { s.b.in[0][k] = s.b.out[0][k] = s.b.out[1][k] = 0; continue; } float h = k + 1.0f, ph = sinf(h * PI * be) * expf(-sq(h * PI * 0.0035f / s.g.L) * 0.5f); s.b.in[0][k] = ph * TS / m; s.b.out[0][k] = ph; s.b.out[1][k] = s.g.T * (h * PI / s.g.L) / s.b.w[k]; s.gsum += ph * ph * TS / m; } }
    void ev(const Ev& e) override {
        if (e.type == EV_PANIC) { for (S& s : st) { s.on = false; s.bowT = s.bow = 0; s.b.clear(); s.V = s.X = 0; } return; }
        if (e.type == EV_OFF) { for (S& s : st) if (s.on && fabsf(s.note - e.a) < 0.01f) { s.on = false; s.bowT = 0; s.age = clock; } return; } if (e.type != EV_ON) return; float n = e.a; while (n < sp[0].note) n += 12; while (n > sp[3].note + 24) n -= 12;
        int b = -1; float bs = 1e9f; for (int i = 0; i < 4; i++) { float f = n - sp[i].note; if (f < -0.01f || f > 25) continue; float c = f + (st[i].on ? 14 : 0); if (st[i].on && fabsf(st[i].note - n) < 0.01f) c = -1; if (c < bs) { bs = c; b = i; } } if (b < 0) return; int act = 0; for (S& s : st) act += s.on; if (act >= 2 && !st[b].on) { int old = -1; for (int i = 0; i < 4; i++) if (st[i].on && (old < 0 || st[i].age < st[old].age)) old = i; st[old].on = false; st[old].bowT = 0; }   // a bow reaches two strings at once, not three
        S& s = st[b]; const bool slur = s.on; if (s.note != n) build(b, n); float v = clampf(e.b, 0.05f, 1); s.on = true; s.age = clock; s.ear.reset(); if (!slur) { s.ear.corr = 0; s.dir = -s.dir; s.tm = 0; s.vb = 0; } /* velocity: a faster bow, nearer the bridge */ s.vs = (0.12f + 0.88f * v / 0.7f) * (1 + 0.04f * rndG(rs)); s.vT = (cello ? 0.30f : 0.34f) * 0.775f * s.vs; const float Z = sqrtf(s.g.T * s.g.mu), be = bowAt(s) * (1.30f - 0.43f * v) * (1 + 0.05f * rndG(rs)); reach(s, clampf(be, 0.04f, 0.25f), s.g.mu * s.g.L * 0.5f); s.N0 = 2 * Z * s.vT / (be * 0.5f) * mt[VN_FORCE + o] * (cello ? 1.0f : 0.75f + 0.357f * v); s.bowT = 1;
    }
    bool chunk(float* const* out, int N) override {
        clock += N; float F[CHUNK] = {}; bool live = false; const float up = 1 - expf(-N * TS / (mt[VN_ATT + o] * 0.45f)), dn = 1 - expf(-N * TS / 0.030f), ns = mt[VN_NOISE + o];
        for (S& s : st) {
            float e = 0; for (int k = 0; k < tmin(s.b.n, 24); k++) e += s.b.c[k] * s.b.c[k]; if (!s.on && s.bow < 1e-3f && e < 1e-9f) continue; live = true; s.tm += N * TS;
            // vibrato arrives late and wanders; long notes turn the bow round
            float vib = s.on ? smooth(0.25f, 0.8f, s.tm) * (cello ? 0.0050f : 0.0060f) * sinf(TAU * (cello ? 5.1f : 5.7f) * s.tm + 0.4f * sinf(TAU * 0.7f * s.tm)) : 0; s.b.retune(vib + s.ear.corr, s.on ? 0 : tmin(9.0f, s.b.damp + 0.6f)); s.bow += (s.bowT - s.bow) * (s.bowT > s.bow ? up * 1.6f : dn); float turn = 1; { float t = fmodf(s.tm, cello ? 3.1f : 2.6f); turn = s.tm > 1 && t < 0.06f ? fabsf(1 - t / 0.03f) : 1; if (s.tm > 1 && t >= 0.03f && t - N * TS < 0.03f) s.dir = -s.dir; } s.vb += (s.vT * s.bowT * turn - s.vb) * (turn < 1 ? 0.5f : up);
            // the speed that counts is halfway between before and after each push. Solving there exactly rings, so it's solved a little later and the
            // slow part of the error is taken back out; without that a steady pull looks like motion and the string never lets go
            const float th = 0.70f, g = s.gsum * th, back = s.gsum * (th - 0.5f), af = 1 - expf(-TAU * s.f0 * 0.7f * TS), vb = s.vb * s.dir, v0 = 0.045f * s.vs, ms = 0.80f, md = 0.30f; float y[CHUNK];
            for (int i = 0; i < N; i++) {
                float Nf = s.N0 * s.bow * (1 + ns * s.hair.lp(rndS(rs)) * 3.0f), a = vb - s.V + back * s.fs, sgn = a < 0 ? -1.0f : 1.0f, f = 0; a = fabsf(a);
                if (Nf > 1e-6f) { const float A = a - g * Nf * md, B = v0 - A, C = v0 * (g * Nf * (ms - md) - A), D = B * B - 4 * C; float r = D >= 0 ? 0.5f * (-B + sqrtf(D)) : -1; const bool canStick = a <= g * Nf * ms; if (canStick && (s.stick || r <= 0)) { f = a / g; s.stick = true; } else if (r > 0) { f = Nf * (md + (ms - md) * v0 / (v0 + r)); s.stick = false; } else { f = tmin(a / g, Nf * ms); s.stick = canStick; } f *= sgn; }   // rosin: grips while it's cold, slides once it melts
                s.fs += af * (f - s.fs); stepBank(s.b, f, s.V, s.X); y[i] = s.X; F[i] += s.X;
            }
            if (s.on) s.ear.listen(y, N, s.f0, 0.02f);
        }
        float p[CHUNK] = {}; const float* fi[1] = { F }; float* po[1] = { p }; body.run(fi, po, N); float pk = 0; for (int i = 0; i < N; i++) { out[0][i] = shp.run(p[i]) * gain; pk = tmax(pk, fabsf(out[0][i])); } if (live || pk > 2e-7f) idle = 0; else idle++; return idle < 200;
    }
};

// ---- saxophone, trumpet, flute: a valve or a jet at one end of an air column -----------------------------------------------------
enum { W_SAX, W_TRUMPET, W_FLUTE };
struct Wind : Part {
    int type, o; Bank bore; float S = 0, X = 0, G = 0, y = 0, yv = 0, blow = 0, want = 0, q0 = 0, tm = 0, f0 = 0, note = -1, vel = 0.7f, lipw = 0, gain = 1, sgn = 1, tng = 0; bool on = false; int clock = 0, idle = 1000, dp = 0; float dl[2048] = {}, st[128] = {}; int sp = 0; Ear ear; Biquad rad, top, mark; OnePole air, airh, rough; Mat m;
    Wind(int t, u32 seed, const Mat& mm) : type(t) { rs = seedOf(seed, 800 + t); m = mm; o = t == W_SAX ? 0 : t == W_TRUMPET ? TP_PRESS - SX_PRESS : FL_PRESS - SX_PRESS; gain = m[SX_GAIN + o]; rad.hp(m[SX_RAD + o], 0.6f); top.lp(m[SX_TOP + o], 0.65f); air.set(6500); airh.set(700); rough.set(60); build(t == W_FLUTE ? 72.0f : 62.0f); }
    float P(int i) const { return m[i + o]; }
    float up(int i) const { return powf(2, P(i) * (note - (type == W_SAX ? 63.0f : type == W_TRUMPET ? 68.0f : 77.0f)) / 12); }   // how something changes from low notes to high ones
    // velocity is how hard the player blows. The loop above runs in units of the pressure that just closes the reed or the lips, or of the jet's own
    // speed; a loud player raises that too, by gripping and opening more, and sc carries it into real pressure in the tube
    float vs = 0.7f, sc = 1; const float DYN[3] = { 18, 24, 20 };   // dB from silence to full
    void build(float n) {
        note = n; u32 ks = seedOf((u32)(n * 8), 31 + type); f0 = noteHz(n); std::vector<float> oc = bore.c, os = bore.s; float fp = f0; int h0 = 1;
        if (type == W_TRUMPET) { static const int H[9] = { 2, 3, 4, 5, 6, 8, 9, 10, 12 }; int bv = 99; for (int h : H) { int v = (int)floorf(46.2f + 12 * log2f((float)h) - n + 0.5f); if (v >= 0 && v < bv && v <= 6) { bv = v; h0 = h; } } if (bv == 99) h0 = 2; fp = f0 / h0; }   // valves lengthen the tube, the lips pick a resonance of it
        else if (n >= (type == W_SAX ? 65 : 74)) { h0 = 2; fp = f0 / 2; }   // register key, or a faster jet: the same tube, an octave up
        const float cut = P(SX_CUT), Q0 = P(SX_BOREQ); std::vector<float> fq, sg, F; for (int k = 1; k <= 40; k++) { float f = fp * k * (1 + 0.0018f * rndG(ks)); if (f > 11000) break; float q = Q0 * sqrtf(f / 300) / (1 + powf(f / cut, 2.2f)), a = 4 * fp; if (type == W_TRUMPET) { if (k == 1) f *= 0.7f; a *= 0.6f; q *= 1.3f; } else if (h0 == 2 && k == 1) { a *= 0.2f; q *= 0.25f; f *= 1.05f; } a *= 1 + P(SX_MPG) * expf(-sq(log2f(f / P(SX_MPF)) / 0.8f)); /* the mouthpiece lifts the resonances near its own */ fq.push_back(f); sg.push_back(PI * f / tmax(1.2f, q)); F.push_back(a); }
        bore.init((int)fq.size(), 1, 2); G = 0; for (size_t k = 0; k < fq.size(); k++) { bore.setMode((int)k, fq[k], sg[k]); if (!bore.live((int)k)) continue; bore.in[0][k] = F[k] * TS; bore.out[0][k] = 1; G += F[k] * TS * 0.5f; } if (oc.size() == bore.c.size()) for (size_t k = 0; k < oc.size(); k++) { bore.c[k] = oc[k] * 0.5f; bore.s[k] = os[k] * 0.5f; } S = 0; for (float c : bore.c) S += c;
        top.lp(clampf(P(SX_TOP) * up(SX_TOPHI), 500, 20000), 0.65f); mark.peak(700 * powf(4, rnd01(ks)), 1.2f, 3.0f * rndG(ks));   // no two fingerings vent alike
    }
    void ev(const Ev& e) override {
        if (e.type == EV_PANIC) { on = false; want = blow = tng = 0; bore.clear(); S = 0; memset(dl, 0, sizeof dl); return; } if (e.type == EV_OFF) { if (on && fabsf(note - e.a) < 0.01f) { on = false; want = 0; } return; } if (e.type != EV_ON) return;
        float lo = type == W_SAX ? 49.0f : type == W_TRUMPET ? 52.0f : 59.0f, hi = type == W_SAX ? 83.0f : type == W_TRUMPET ? 86.0f : 98.0f, n = e.a; while (n < lo) n += 12; while (n > hi) n -= 12; const bool slur = on && blow > 0.4f; if (n != note) build(n); vel = clampf(e.b, 0.02f, 1); if (!slur) { vs = vel; sc = dbToLin(DYN[type] * (vs - 0.7f)); } on = true; want = 1 * (1 + 0.02f * rndG(rs)); ear.reset(); idle = 0; if (!slur) { ear.corr = 0; tm = 0; blow *= 0.3f; tng = P(SX_TNG); }
    }
    bool chunk(float* const* out, int N) override {
        clock += N; if (idle > 300) return false; tm += N * TS; vs += (vel - vs) * 0.08f; const float sc1 = dbToLin(DYN[type] * (vs - 0.7f)), dsc = (sc1 - sc) / N; const float at = 1 - expf(-1.0f / (P(SX_ATT) * SR)), re = 1 - expf(-1.0f / (0.020f * SR)), vib = smooth(0.35f, 1.0f, tm) * (type == W_FLUTE ? 0.0030f : 0.0025f) * sinf(TAU * (type == W_FLUTE ? 5.3f : 5.0f) * tm); bore.retune(ear.corr + vib, on ? 0 : 6);
        const float br = tmin(0.6f, P(SX_BREATH) * up(SX_BRHI)), z = P(SX_ZETA) * up(SX_ZHI) * (type == W_SAX ? 0.45f + 0.786f * vs : 1.0f), /* a quiet player also pinches the reed's opening */ pr = P(SX_PRESS) * up(SX_PHI) * (type == W_TRUMPET ? 0.55f + 0.6f * vs : type == W_SAX ? (vs > 0.7f ? 0.86f + 0.2f * vs : 1 - 0.85f * (0.7f - vs)) : 0.6f + 0.57f * vs); float in[CHUNK], ns[CHUNK]; float pk = 0; const float tgd = expf(-1 / (P(SX_TGT) * SR));
        if (type != W_FLUTE) {
            const bool lip = type == W_TRUMPET; const float w = TAU * (lip ? f0 * P(SX_RES) * (1 + ear.corr) : P(SX_RES)), gr = (lip ? 1 / 7.0f : 0.70f) * P(SX_DMP) * up(SX_DMHI), rest = lip ? 0.25f : 1.0f; float w2 = w * w;
            for (int i = 0; i < N; i++) {
                blow += (want - blow) * (want > blow ? at : re); const float rg = rough.lp(rndS(rs)), g = pr * blow * (1 + tng) * (1 + 0.10f * rg), a = g - S, b = G * z * y; float r = 0.5f * (-b + sqrtf(b * b + 4 * fabsf(a))); const float x = a < 0 ? -r * r : r * r, noise = rndS(rs), u = z * y * (a < 0 ? -r : r) * (1 + br * 2 * noise);
                yv += TS * (w2 * ((lip ? rest + x : rest - x) - y) - gr * w * yv); y += TS * yv; if (y < 0) { y = 0; if (yv < 0) yv *= -0.1f; } if (y > 2.5f) { y = 2.5f; yv = 0; }
                tng *= tgd; float p = S + G * u; stepBank(bore, u, S, X); in[i] = p; ns[i] = noise * fabsf(u) * br;
            }
        } else {
            // the jet takes about half a period to cross the mouth hole, pushed sideways by the air rushing in and out of the tube, and blows
            // alternately inside and outside the edge. It spreads on the way, so quick wobbles arrive washed out.
            const float T = SR / (f0 * (1 + ear.corr)), tau = clampf(T * (0.5f * P(SX_RES) - 0.0606f), 1.0f, 2000.0f), J = pr, A = 0.10f, aj = 1 - expf(-TAU * 2.5f * f0 / (P(SX_DMP) * up(SX_DMHI)) * TS);
            for (int i = 0; i < N; i++) { blow += (want - blow) * (want > blow ? at : re); float d = tmin(tau / (0.7f + 0.3f * tmax(0.05f, blow)), 2000.0f); int k = (int)d; float fr = d - k, v = lerpf(dl[(dp - k) & 2047], dl[(dp - k - 1) & 2047], fr); q0 += aj * (v - q0); const float noise = airh.hp(air.lp(rndS(rs))), q = tanhf(-J * blow * (1 + (tng *= tgd)) * q0 + z * (1 + 0.1f * rough.lp(rndS(rs))) + br * 3 * noise) * blow; stepBank(bore, q * A, S, X); dl[++dp & 2047] = S - S * fabsf(S) * 0.02f; in[i] = S; ns[i] = noise * blow * br; }
        }
        ear.listen(in, N, f0, 0.075f); const float K = P(SX_STEEP) * up(SX_STHI) * powf(sc1, type == W_FLUTE ? 0.35f : type == W_TRUMPET ? 1.4f : 1.0f);
        for (int i = 0; i < N; i++) {   // loud waves steepen on their way down the tube: crests outrun troughs, and that is what makes brass sound like brass
            sc += dsc; st[++sp & 127] = in[i]; float d = clampf(50 - K * in[i], 2, 120); int k = (int)d; float fr = d - k, p = lerpf(st[(sp - k) & 127], st[(sp - k - 1) & 127], fr); float x = top.run(mark.run(rad.run(p)) + ns[i] * 0.5f); x *= gain * sc; out[0][i] = x; pk = tmax(pk, fabsf(x)); }
        if (on || blow > 1e-3f || pk > 1e-6f) idle = 0; else idle++; return true;
    }
};

// ---- drawbar organ: 91 steel wheels spin past magnets; nine bars mix them; the sound leaves through a turning horn ----------------
struct Organ : Part {
    static const int NW = 96; float c[NW], s[NW], cr[NW], sr[NW], g[NW] = {}, tg[NW] = {}, bars[9], lv[3] = { 1, 1, 1 }; struct Key { bool dn = false, use = false; int t = 0; u8 lag[9]; }; Key key[61]; Amp amp; AmpSet as; bool fast = false, stop_ = false; float ph1 = 0, ph2 = 0, sp1 = 0.8f, sp2 = 0.7f, gain = 1; float hb[256] = {}, lb[256] = {}; int hp = 0; Biquad xl[2], xh[2]; OnePole dull[2]; int idle = 1000, clock = 0; float pd = 1, pw = 1; OnePole pl;   // pd: the volume pedal. An organ key is only a switch, so how hard a note should be is played with the foot, as organists do
    Organ(u32 seed, const Mat& m) {
        rs = seedOf(seed, 901); mt = m; nout = 2; static const float A[12] = { 85, 71, 67, 105, 103, 84, 74, 98, 96, 88, 67, 108 }, B[12] = { 104, 82, 73, 108, 100, 77, 64, 80, 74, 64, 46, 70 };   // the real gear pairs: close to equal temperament, never exactly
        for (int i = 0; i < NW; i++) { c[i] = s[i] = cr[i] = sr[i] = 0; if (i >= 91) continue; int n = i % 12, oc = i / 12; float f = i < 84 ? 20 * 2.0f * (1 << oc) * A[n] / B[n] : 20 * 192.0f * A[(i - 84 + 5) % 12] / B[(i - 84 + 5) % 12], w = TAU * f * TS, a = rnd01(rs) * TAU; cr[i] = cosf(w); sr[i] = sinf(w); float lvl = (i < 12 ? 0.8f : 1) * (1 + 0.07f * rndG(rs)) / (1 + sq(f / 7000)); c[i] = cosf(a) * lvl; s[i] = sinf(a) * lvl; }
        for (int i = 0; i < 9; i++) bars[i] = m[OR_B16 + i]; amp.init(false, m[OR_LOW], m[OR_PRES], m[OR_ROLL], seed + 5, 3); as.drive = m[OR_DRIVE]; amp.apply(as); gain = m[OR_GAIN]; pl.set(180); for (int i = 0; i < 2; i++) { xl[i].lp(800, 0.707f); xh[i].hp(800, 0.707f); dull[i].set(5000); }
    }
    void ev(const Ev& e) override {
        if (e.type == EV_CTL) { int k = (int)e.a; if (k == 0) { as.drive = e.b; amp.apply(as); } else if (k >= 1 && k <= 3) lv[k - 1] = 2 * e.b; else if (k == 4) { fast = e.b > 0.5f; stop_ = e.b < 0.05f; } return; } if (e.type == EV_PANIC) { for (Key& k : key) k.dn = k.use = false; return; } if (e.type != EV_ON && e.type != EV_OFF) return;
        if (e.type == EV_ON) { pw = dbToLin(28 * (clampf(e.b, 0.02f, 1) - 0.7f)); bool any = false; for (const Key& q : key) any |= q.use; if (!any) pd = pw; } int n = (int)(e.a + 0.5f); while (n < 36) n += 12; while (n > 96) n -= 12; Key& k = key[n - 36]; k.dn = e.type == EV_ON; k.use = true; k.t = 0; const float sl = mt[OR_CLICK] * (e.type == EV_ON ? 1.6f - e.b : 1); for (u8& l : k.lag) l = (u8)clampf(rnd01(rs) * 5 * sl, 0, 40);   // nine contacts under each key, and they never close together
    }
    bool chunk(float* const* o, int N) override {
        clock += N; static const int OFF[9] = { -12, 7, 0, 12, 19, 24, 28, 31, 36 }; static const int GRP[9] = { 0, 0, 0, 1, 1, 1, 2, 2, 2 }; memset(tg, 0, sizeof tg); bool any = false; for (int k = 0; k < 61; k++) { Key& q = key[k]; if (!q.use) continue; bool all = true; for (int b = 0; b < 9; b++) { bool done = q.t >= q.lag[b]; all &= done; if (q.dn != done) continue; int w = k + 12 + OFF[b]; while (w < 0) w += 12; while (w > 90) w -= 12; tg[w] += bars[b] * lv[GRP[b]]; } q.t++; if (!q.dn && all) q.use = false; any = true; }
        if (any) { float sum = 0; for (float x : tg) sum += x; const float lk = mt[OR_LEAK] * tmin(sum, 6.0f); for (int i = 0; i < 91; i++) if (tg[i] > 0) { if (i) g[i - 1] = tmax(g[i - 1], lk); if (i < 90) g[i + 1] = tmax(g[i + 1], lk); if (i >= 24) g[i - 24] = tmax(g[i - 24], lk); } }   // wheels share compartments, so neighbours leak in
        float x[CHUNK]; bool live = any; for (float a : g) live |= a > 1e-5f; const __m256 sm = _mm256_set1_ps(0.10f); __m256 G[NW / 8], C[NW / 8], Sx[NW / 8], T[NW / 8]; for (int i = 0; i < NW / 8; i++) { G[i] = _mm256_loadu_ps(g + i * 8); C[i] = _mm256_loadu_ps(c + i * 8); Sx[i] = _mm256_loadu_ps(s + i * 8); T[i] = _mm256_loadu_ps(tg + i * 8); }
        for (int n = 0; n < N; n++) { __m256 y = _mm256_setzero_ps(); for (int i = 0; i < NW / 8; i++) { const __m256 a = _mm256_loadu_ps(cr + i * 8), b = _mm256_loadu_ps(sr + i * 8); __m256 nc = _mm256_fmsub_ps(a, C[i], _mm256_mul_ps(b, Sx[i])); Sx[i] = _mm256_fmadd_ps(a, Sx[i], _mm256_mul_ps(b, C[i])); C[i] = nc; G[i] = _mm256_fmadd_ps(sm, _mm256_sub_ps(T[i], G[i]), G[i]); y = _mm256_fmadd_ps(G[i], Sx[i], y); } __m128 q = _mm_add_ps(_mm256_castps256_ps128(y), _mm256_extractf128_ps(y, 1)); q = _mm_hadd_ps(q, q); q = _mm_hadd_ps(q, q); x[n] = _mm_cvtss_f32(q) * 0.10f; }
        for (int i = 0; i < NW / 8; i++) { _mm256_storeu_ps(g + i * 8, G[i]); _mm256_storeu_ps(c + i * 8, C[i]); _mm256_storeu_ps(s + i * 8, Sx[i]); } if ((clock & 65535) < N) for (int i = 0; i < 91; i++) { float l = sqrtf(c[i] * c[i] + s[i] * s[i]), f = acosf(clampf(cr[i], -1, 1)) / (TAU * TS), w = (i < 12 ? 0.8f : 1) / (1 + sq(f / 7000)); if (l > 0) { float k = clampf(w / l, 0.999f, 1.001f); if (fabsf(l - w) > w * 0.4f) { c[i] *= k; s[i] *= k; } } }
        for (int i = 0; i < N; i++) { pd += (pw - pd) * 0.0012f; const float lo = pl.lp(x[i]); x[i] = x[i] * pd + lo * 0.25f * tmax(0.0f, sqrtf(pd) - pd); }   // the pedal sits before the valves, so pushing it also makes them growl; closed, it keeps some of the bass
        float p[CHUNK] = {}; amp.run(x, p, N); float pk = 0; const float t1 = stop_ ? 0 : fast ? 6.7f : 0.8f, t2 = stop_ ? 0 : fast ? 5.8f : 0.67f; sp1 += (t1 - sp1) * N * TS / (fast ? 0.7f : 1.1f); sp2 += (t2 - sp2) * N * TS / 3.5f;   // the wooden drum is heavy and takes seconds to follow
        for (int i = 0; i < N; i++) {
            ph1 += sp1 * TS; if (ph1 >= 1) ph1 -= 1; ph2 += sp2 * TS; if (ph2 >= 1) ph2 -= 1; hp = (hp + 1) & 255; hb[hp] = xh[1].run(xh[0].run(p[i])); lb[hp] = xl[1].run(xl[0].run(p[i])); for (int k = 0; k < 2; k++) { float an = cosf(TAU * (ph1 - 0.25f - 0.5f * k)), a2 = cosf(TAU * (-ph2 + 0.25f + 0.5f * k)); float d = 40 - 26 * an; int q = (int)d; float h = lerpf(hb[(hp - q) & 255], hb[(hp - q - 1) & 255], d - q) * (0.72f + 0.28f * an), l = lb[(hp - 40) & 255] * (0.88f + 0.12f * a2); float hd = dull[k].lp(h); h = lerpf(hd, h, 0.5f + 0.5f * an); o[k][i] = (h + l) * 0.5f * gain; pk = tmax(pk, fabsf(h + l)); } }
        if (live || pk > 1e-3f) idle = 0; else idle++; return idle < 400;
    }
};
