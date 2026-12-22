// dsp.h - FFT, filters, the modal resonator bank every instrument is built from, and the contact solver for hammers and sticks.
#pragma once
#include "base.h"

static const int SR = 48000, BLK = 256;
static const float TS = 1.0f / 48000.0f, AIR_CC = 343.0f;

struct Cx { float r, i; };
struct FFT {
    int n = 0; std::vector<Cx> tw; std::vector<int> rev;
    void init(int N) { n = N; tw.resize(N / 2); rev.resize(N); for (int i = 0; i < N / 2; i++) { double a = -2.0 * M_PI * i / N; tw[i].r = (float)cos(a); tw[i].i = (float)sin(a); } int lg = 0; while ((1 << lg) < N) lg++; for (int i = 0; i < N; i++) { int r = 0; for (int k = 0; k < lg; k++) if (i >> k & 1) r |= 1 << (lg - 1 - k); rev[i] = r; } }
    void run(Cx* a, bool inv) const {
        for (int i = 0; i < n; i++) if (i < rev[i]) std::swap(a[i], a[rev[i]]);
        for (int L = 2; L <= n; L <<= 1) { int h = L / 2, st = n / L; for (int i = 0; i < n; i += L) for (int k = 0; k < h; k++) { Cx w = tw[k * st]; if (inv) w.i = -w.i; Cx &x = a[i + k], &y = a[i + k + h]; float tr = y.r * w.r - y.i * w.i, ti = y.r * w.i + y.i * w.r; y.r = x.r - tr; y.i = x.i - ti; x.r += tr; x.i += ti; } }
        if (inv) { float s = 1.0f / n; for (int i = 0; i < n; i++) { a[i].r *= s; a[i].i *= s; } }
    }
};
static const FFT& fftOf(int n) { static FFT t[24]; static std::atomic<int> lock(0); int lg = 0; while ((1 << lg) < n) lg++; if (t[lg].n != n) { while (lock.exchange(1)) _mm_pause(); if (t[lg].n != n) { FFT f; f.init(n); t[lg].tw = f.tw; t[lg].rev = f.rev; std::atomic_thread_fence(std::memory_order_seq_cst); t[lg].n = n; } lock = 0; } return t[lg]; }

// y += a * b over split complex arrays, n a multiple of 8
static inline void cmac(float* yr, float* yi, const float* ar, const float* ai, const float* br, const float* bi, int n) {
    for (int i = 0; i < n; i += 8) {
        __m256 a = _mm256_loadu_ps(ar + i), b = _mm256_loadu_ps(ai + i), c = _mm256_loadu_ps(br + i), d = _mm256_loadu_ps(bi + i), r = _mm256_loadu_ps(yr + i), m = _mm256_loadu_ps(yi + i);
        r = _mm256_fnmadd_ps(b, d, _mm256_fmadd_ps(a, c, r)); m = _mm256_fmadd_ps(b, c, _mm256_fmadd_ps(a, d, m)); _mm256_storeu_ps(yr + i, r); _mm256_storeu_ps(yi + i, m);
    }
}

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float run(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set(double B0, double B1, double B2, double A0, double A1, double A2) { b0 = (float)(B0 / A0); b1 = (float)(B1 / A0); b2 = (float)(B2 / A0); a1 = (float)(A1 / A0); a2 = (float)(A2 / A0); }
    static double w(float f) { return 2 * M_PI * tmin(f, SR * 0.49f) / SR; }
    void lp(float f, float q) { double w0 = w(f), c = cos(w0), a = sin(w0) / (2 * q); set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void hp(float f, float q) { double w0 = w(f), c = cos(w0), a = sin(w0) / (2 * q); set((1 + c) / 2, -1 - c, (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void bp(float f, float q) { double w0 = w(f), c = cos(w0), a = sin(w0) / (2 * q); set(a, 0, -a, 1 + a, -2 * c, 1 - a); }
    void peak(float f, float q, float db) { double A = pow(10, db / 40), w0 = w(f), c = cos(w0), a = sin(w0) / (2 * q); set(1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
    void shelf(float f, float db, bool high) { double A = pow(10, db / 40), w0 = w(f), c = cos(w0), s = sin(w0), a = s / 2 * sqrt(2.0), q = 2 * sqrt(A) * a; if (high) c = -c; double k = high ? -1 : 1; set(A * ((A + 1) - (A - 1) * c + q), k * 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - q), (A + 1) + (A - 1) * c + q, k * -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - q); }
};
struct OnePole { float a = 1, z = 0; void set(float hz) { a = 1 - expf(-TAU * hz / SR); } inline float lp(float x) { z += a * (x - z); return z; } inline float hp(float x) { return x - lp(x); } };

// ---- A bank of damped oscillators. Each mode keeps c = velocity and s = omega * displacement and is rotated once a sample,
// which is the exact solution of a damped oscillator, so pitch and decay stay correct at any frequency.
struct Bank {
    static const int MAXIN = 5, MAXOUT = 3;
    int n = 0, act = 0, nin = 0, nout = 0; std::vector<float> c, s, cr, sr, w, sig, in[MAXIN], out[MAXOUT]; bool outVel[MAXOUT] = {}; std::vector<float> cr0, sr0; float bend = 0, damp = 0;
    void init(int count, int ni, int no) { n = (count + 15) & ~15; act = n; nin = ni; nout = no; for (auto* v : { &c, &s, &cr, &sr, &w, &sig, &cr0, &sr0 }) v->assign(n, 0); w.assign(n, 1); for (int i = 0; i < ni; i++) in[i].assign(n, 0); for (int i = 0; i < no; i++) out[i].assign(n, 0); bend = damp = 0; }
    void setMode(int k, float hz, float sigma) { w[k] = TAU * hz; sig[k] = sigma; if (hz > SR * 0.46f || hz <= 0) { cr0[k] = sr0[k] = 0; w[k] = 1; } else { double r = exp(-(double)sigma / SR), a = 2 * M_PI * hz / SR; cr0[k] = (float)(r * cos(a)); sr0[k] = (float)(r * sin(a)); } cr[k] = cr0[k]; sr[k] = sr0[k]; }
    bool live(int k) const { return cr0[k] != 0 || sr0[k] != 0; }
    // retune every mode by a small ratio (string tension) and add damping (finger, damper, muffling), in 1/s
    void retune(float ratio, float extra) {
        if (fabsf(ratio - bend) < 1e-7f && extra == damp) return; bend = ratio; damp = extra; float g = expf(-extra * TS), e = clampf(ratio, -0.05f, 0.05f) * TS;
        for (int k = 0; k < n; k++) { float d = w[k] * e, m = g * (1 - 0.5f * d * d); cr[k] = (cr0[k] - d * sr0[k]) * m; sr[k] = (sr0[k] + d * cr0[k]) * m; }
    }
    void clear() { std::fill(c.begin(), c.end(), 0.0f); std::fill(s.begin(), s.end(), 0.0f); }
    float energy(int a, int b) const { float e = 0; for (int k = a; k < b; k++) e += c[k] * c[k] + s[k] * s[k]; return e; }
    // runs N samples with the inputs known in advance; adds to the outputs
    template<int NI, int NO> void runT(const float* const* f, float* const* o, int N) {
        __m256 acc[MAXOUT][BLK]; for (int j = 0; j < NO; j++) for (int i = 0; i < N; i++) acc[j][i] = _mm256_setzero_ps();
        for (int k = 0; k < act; k += 16) {
            __m256 c0 = _mm256_loadu_ps(&c[k]), c1 = _mm256_loadu_ps(&c[k + 8]), s0 = _mm256_loadu_ps(&s[k]), s1 = _mm256_loadu_ps(&s[k + 8]); const __m256 a0 = _mm256_loadu_ps(&cr[k]), a1 = _mm256_loadu_ps(&cr[k + 8]), b0 = _mm256_loadu_ps(&sr[k]), b1 = _mm256_loadu_ps(&sr[k + 8]);
            __m256 i0[MAXIN], i1[MAXIN], w0[MAXOUT], w1[MAXOUT]; for (int j = 0; j < NI; j++) { i0[j] = _mm256_loadu_ps(&in[j][k]); i1[j] = _mm256_loadu_ps(&in[j][k + 8]); } for (int j = 0; j < NO; j++) { w0[j] = _mm256_loadu_ps(&out[j][k]); w1[j] = _mm256_loadu_ps(&out[j][k + 8]); }
            for (int i = 0; i < N; i++) {
                for (int j = 0; j < NI; j++) { __m256 x = _mm256_broadcast_ss(f[j] + i); c0 = _mm256_fmadd_ps(x, i0[j], c0); c1 = _mm256_fmadd_ps(x, i1[j], c1); }
                __m256 n0 = _mm256_fmsub_ps(a0, c0, _mm256_mul_ps(b0, s0)), n1 = _mm256_fmsub_ps(a1, c1, _mm256_mul_ps(b1, s1)); s0 = _mm256_fmadd_ps(a0, s0, _mm256_mul_ps(b0, c0)); s1 = _mm256_fmadd_ps(a1, s1, _mm256_mul_ps(b1, c1)); c0 = n0; c1 = n1;
                for (int j = 0; j < NO; j++) acc[j][i] = _mm256_add_ps(acc[j][i], outVel[j] ? _mm256_fmadd_ps(w0[j], c0, _mm256_mul_ps(w1[j], c1)) : _mm256_fmadd_ps(w0[j], s0, _mm256_mul_ps(w1[j], s1)));
            }
            _mm256_storeu_ps(&c[k], c0); _mm256_storeu_ps(&c[k + 8], c1); _mm256_storeu_ps(&s[k], s0); _mm256_storeu_ps(&s[k + 8], s1);
        }
        for (int j = 0; j < NO; j++) for (int i = 0; i < N; i++) { __m256 a = acc[j][i]; __m128 q = _mm_add_ps(_mm256_castps256_ps128(a), _mm256_extractf128_ps(a, 1)); q = _mm_hadd_ps(q, q); q = _mm_hadd_ps(q, q); o[j][i] += _mm_cvtss_f32(q); }
    }
    void run(const float* const* f, float* const* o, int N) {
#define R_(a, b) if (nin == a && nout == b) { runT<a, b>(f, o, N); return; }
        R_(0, 1) R_(1, 1) R_(2, 1) R_(3, 1) R_(4, 1) R_(5, 1) R_(0, 2) R_(1, 2) R_(2, 2) R_(3, 2) R_(4, 2) R_(5, 2) R_(1, 3) R_(2, 3) R_(3, 3) R_(4, 3) R_(5, 3)
#undef R_
    }
    // drop the fastest modes once they have died away; anything that strikes the bank again sets act back to n
    void prune(float thr) { while (act > 0 && energy(act - 16, act) < thr) act -= 16; }
};

// ---- A bank that has to be stepped one sample at a time because contacts or nonlinear springs feed back into it.
// Up to P probe points; each has a mode shape phi, a displacement and a force.
struct ProbeBank {
    static const int P = 8; int n = 0, np = 0; std::vector<float> c, s, cr, sr, cr0, sr0, w, sig, rad, strike, pd[P], pi[P]; float bend = 0, damp = 0;
    void init(int count, int probes) { n = (count + 7) & ~7; np = probes; for (auto* v : { &c, &s, &cr, &sr, &cr0, &sr0, &w, &sig, &rad, &strike }) v->assign(n, 0); w.assign(n, 1); for (int p = 0; p < probes; p++) { pd[p].assign(n, 0); pi[p].assign(n, 0); } bend = damp = 0; }
    void setMode(int k, float hz, float sigma) { w[k] = TAU * hz; sig[k] = sigma; if (hz > SR * 0.46f || hz <= 0) { cr0[k] = sr0[k] = 0; w[k] = 1; } else { double r = exp(-(double)sigma / SR), a = 2 * M_PI * hz / SR; cr0[k] = (float)(r * cos(a)); sr0[k] = (float)(r * sin(a)); } cr[k] = cr0[k]; sr[k] = sr0[k]; }
    void retune(float ratio, float extra) { if (fabsf(ratio - bend) < 1e-7f && extra == damp) return; bend = ratio; damp = extra; float g = expf(-extra * TS), e = clampf(ratio, -0.08f, 0.08f) * TS; for (int k = 0; k < n; k++) { float d = w[k] * e, m = g * (1 - 0.5f * d * d); cr[k] = (cr0[k] - d * sr0[k]) * m; sr[k] = (sr0[k] + d * cr0[k]) * m; } }
    float energy() const { float e = 0; for (int k = 0; k < n; k++) e += c[k] * c[k] + s[k] * s[k]; return e; }
    void clear() { std::fill(c.begin(), c.end(), 0.0f); std::fill(s.begin(), s.end(), 0.0f); }
    // hit: force along the strike weights; F[p]: force at each probe; D[p] receives each probe's displacement. Returns the radiated sum.
    template<int NP> float stepT(float hit, const float* F, float* D) {
        const __m256 h = _mm256_set1_ps(hit); __m256 f[P], d[P], o = _mm256_setzero_ps(); for (int p = 0; p < NP; p++) { f[p] = _mm256_set1_ps(F[p]); d[p] = _mm256_setzero_ps(); }
        for (int k = 0; k < n; k += 8) {
            __m256 cc = _mm256_fmadd_ps(h, _mm256_loadu_ps(&strike[k]), _mm256_loadu_ps(&c[k])), ss = _mm256_loadu_ps(&s[k]); for (int p = 0; p < NP; p++) cc = _mm256_fmadd_ps(f[p], _mm256_loadu_ps(&pi[p][k]), cc);
            const __m256 a = _mm256_loadu_ps(&cr[k]), b = _mm256_loadu_ps(&sr[k]); __m256 nc = _mm256_fmsub_ps(a, cc, _mm256_mul_ps(b, ss)); ss = _mm256_fmadd_ps(a, ss, _mm256_mul_ps(b, cc)); _mm256_storeu_ps(&c[k], nc); _mm256_storeu_ps(&s[k], ss);
            o = _mm256_fmadd_ps(nc, _mm256_loadu_ps(&rad[k]), o); for (int p = 0; p < NP; p++) d[p] = _mm256_fmadd_ps(ss, _mm256_loadu_ps(&pd[p][k]), d[p]);
        }
        auto sum = [](__m256 a) { __m128 q = _mm_add_ps(_mm256_castps256_ps128(a), _mm256_extractf128_ps(a, 1)); q = _mm_hadd_ps(q, q); q = _mm_hadd_ps(q, q); return _mm_cvtss_f32(q); }; for (int p = 0; p < NP; p++) D[p] = sum(d[p]); return sum(o);
    }
    float step(float hit, const float* F, float* D) { switch (np) { case 0: return stepT<0>(hit, F, D); case 4: return stepT<4>(hit, F, D); case 6: return stepT<6>(hit, F, D); default: return stepT<8>(hit, F, D); } }
};

// ---- Something with mass M, tip stiffness K and exponent p hits a vibrating object at speed v0. The object is given by its modes:
// angular frequency w, decay sig and phi^2/m at the contact point. Both sides move, so the contact time, the bounces and the
// brightness all come out of the materials. F receives the force at 48 kHz; the return value is its length.
struct Tip { float M, K, p, loss; };
static thread_local int t_finer = 1;   // for checking: a blow worked out in finer steps has to sound the same, or it is the arithmetic that's being heard
static int contactSolve(const float* w, const float* sig, const float* g, int n, Tip t, float v0, float* F, int maxN, int os = 4) {
    os *= t_finer;
    static thread_local std::vector<float> c, s, cr, sr, gd, gw; const int given = n; n = (n + 7) & ~7; for (auto* v : { &c, &s, &cr, &sr, &gd, &gw }) v->assign(n, 0); const float dt = TS / os; const float wmax = 0.9f * PI / dt;
    for (int k = 0; k < given; k++) if (g[k] > 0 && w[k] < wmax) { float r = expf(-sig[k] * dt); cr[k] = r * cosf(w[k] * dt); sr[k] = r * sinf(w[k] * dt); gd[k] = g[k] * dt; gw[k] = 1.0f / w[k]; }
    float x = 0, v = v0, u = 0, pu = 0; int away = 0, last = 0; memset(F, 0, maxN * sizeof(float));
    for (int i = 0; i < maxN * os; i++) {
        float pen = x - u, f = 0; if (pen > 0) { float vr = v - (u - pu) / dt; f = t.K * powf(pen, t.p) * clampf(1 - t.loss * vr, 0.1f, 2.5f); f = tmin(f, t.M * (fabsf(v) + v0) / dt * 0.5f); away = 0; last = i / os; } else if (++away > os * 72 && v <= 0) break;
        F[i / os] += f / os; v -= f / t.M * dt; x += v * dt; pu = u; __m256 U = _mm256_setzero_ps(); const __m256 ff = _mm256_set1_ps(f);
        for (int k = 0; k < n; k += 8) { __m256 cc = _mm256_fmadd_ps(ff, _mm256_loadu_ps(&gd[k]), _mm256_loadu_ps(&c[k])), ss = _mm256_loadu_ps(&s[k]), a = _mm256_loadu_ps(&cr[k]), b = _mm256_loadu_ps(&sr[k]); __m256 nc = _mm256_fmsub_ps(a, cc, _mm256_mul_ps(b, ss)); ss = _mm256_fmadd_ps(a, ss, _mm256_mul_ps(b, cc)); _mm256_storeu_ps(&c[k], nc); _mm256_storeu_ps(&s[k], ss); U = _mm256_fmadd_ps(ss, _mm256_loadu_ps(&gw[k]), U); }
        __m128 q = _mm_add_ps(_mm256_castps256_ps128(U), _mm256_extractf128_ps(U, 1)); q = _mm_hadd_ps(q, q); q = _mm_hadd_ps(q, q); u = _mm_cvtss_f32(q);
    }
    return tmin(maxN, last + 2);
}

// ---- turn a magnitude curve into a causal minimum phase filter (via the cepstrum)
static std::vector<float> minPhase(const std::function<float(float)>& mag, int taps, int N = 2048) {
    std::vector<Cx> a(N); for (int i = 0; i <= N / 2; i++) { float m = logf(tmax(1e-5f, mag(i * (float)SR / N))); a[i].r = m; a[i].i = 0; if (i && i < N / 2) a[N - i] = a[i]; }
    const FFT& f = fftOf(N); f.run(a.data(), true); for (int i = 1; i < N / 2; i++) { a[i].r *= 2; a[i].i *= 2; } for (int i = N / 2 + 1; i < N; i++) a[i].r = a[i].i = 0; f.run(a.data(), false);
    for (int i = 0; i < N; i++) { float e = expf(a[i].r); float c = cosf(a[i].i) * e, s = sinf(a[i].i) * e; a[i].r = c; a[i].i = s; } f.run(a.data(), true); std::vector<float> h(taps); for (int i = 0; i < taps; i++) h[i] = a[i].r * (i > taps * 3 / 4 ? 0.5f + 0.5f * cosf(PI * (i - taps * 0.75f) / (taps * 0.25f)) : 1); return h;
}
static std::vector<float> fftConv(const std::vector<float>& a, const std::vector<float>& b, size_t outN) {
    size_t need = tmin(a.size() + b.size(), outN + b.size()); int N = 2; while ((size_t)N < need) N <<= 1; std::vector<Cx> A(N, Cx{ 0, 0 }); for (size_t i = 0; i < a.size() && i < outN; i++) A[i].r = a[i]; for (size_t i = 0; i < b.size(); i++) A[i].i = b[i];
    const FFT& f = fftOf(N); f.run(A.data(), false); std::vector<Cx> C(N); for (int k = 0; k < N; k++) { Cx x = A[k], y = A[(N - k) & (N - 1)]; Cx p = { 0.5f * (x.r + y.r), 0.5f * (x.i - y.i) }, q = { 0.5f * (x.i + y.i), -0.5f * (x.r - y.r) }; C[k].r = p.r * q.r - p.i * q.i; C[k].i = p.r * q.i + p.i * q.r; }
    f.run(C.data(), true); std::vector<float> o(outN, 0); for (size_t i = 0; i < outN && i < (size_t)N; i++) o[i] = C[i].r; return o;
}
