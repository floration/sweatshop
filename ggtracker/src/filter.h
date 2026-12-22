// filter.h - the LP and HP sliders. The same pair sits on every node, every circle, every effect and the master, and both
// sides can use any of the curves in CURVE (model.h), from plain slopes to combs, vowels and sample-and-hold.
#pragma once
#include "voice.h"

// what the stored amount means in Hz. 0 is off, and more always takes more away
static inline float filtHz(int hp, float v) { return hp ? 20 * exp2f(v / 255 * 9.2f) : 18000 * exp2f(-v / 255 * 9.2f); }
static inline float softTop(float y) { float a = fabsf(y); return a < 0.9f ? y : (y > 0 ? 1 : -1) * (0.9f + 0.9f * tanhf((a - 0.9f) / 0.9f)); }

struct FiltInst {
    static const int BUF = 2048;
    float* buf; int w, type; bool live, used; float mix, cs, last; Svf f[2][4]; float s[2][24];
    static bool mem(int t) { return t == CV_COMBP || t == CV_COMBN || t == CV_COMBF || t == CV_METAL; }
    void clear(int t) {
        if (mem(t)) { if (buf) memset(buf, 0, sizeof(float) * BUF * 2); else buf = (float*)calloc(BUF * 2, sizeof(float)); }
        type = t; w = 0; memset(f, 0, sizeof f); memset(s, 0, sizeof s); if (t == CV_ALIAS) s[0][2] = s[1][2] = 1e6f;         // take the very first sample
    }
    void fresh() { live = used = false; }                // the next sound starts filtered, instead of fading into it
    void release() { free(buf); buf = 0; live = false; }
    inline float rd(int ch, int at, float d) const { float p = at - d; if (p < 0) p += BUF; int a = (int)p; float fr = p - a; a &= BUF - 1; const float* b = buf + ch * BUF; return b[a] + (b[(a + 1) & (BUF - 1)] - b[a]) * fr; }
    static inline float pass(Svf& v, float x, const SvfC& k, int hp) { v.run(x, k); return hp ? v.hp(x, k) : v.lp; }

    void run(int hp, u8 cut, u8 res, u8 ty, float* L, float* R, int n) {
        if (!cut && !live) { used = true; return; }
        if (cut && (!live || type != ty)) { clear(ty); cs = cut; mix = used ? 0.0f : 1.0f; live = true; }
        if (cut) last = cut; used = true; cs += (last - cs) * 0.35f;
        if (mem(type) && !buf) return;
        const float fc = clampf(filtHz(hp, cs), 20, 18000), r = res / 255.0f; float y[2][BL];
        for (int ch = 0; ch < 2; ch++) {
            const float* X = ch ? R : L; float *Y = y[ch], *z = s[ch]; Svf* v = f[ch];
            switch (type) {
            case CV_12: { SvfC k = svfc(fc, lerpf(0.302f, 0.97f, r)); for (int i = 0; i < n; i++) Y[i] = softTop(pass(v[0], X[i], k, hp)); } break;
            case CV_6: { float g = tanf(PI * fc * DT), G = g / (1 + g); SvfC k = svfc(fc, 0.3f + 0.6f * r); for (int i = 0; i < n; i++) { float x = X[i], d = (x - z[0]) * G, lp = d + z[0]; z[0] = lp + d; v[0].run(x, k); Y[i] = softTop((hp ? x - lp : lp) + v[0].bp * k.k * r * 1.6f); } } break;
            case CV_24: { SvfC a = svfc(fc, 0.078f), b = svfc(fc, lerpf(0.636f, 0.975f, r)); for (int i = 0; i < n; i++) Y[i] = softTop(pass(v[1], pass(v[0], X[i], a, hp), b, hp)); } break;
            case CV_48: { SvfC k[4] = { svfc(fc, 0.0198f), svfc(fc, 0.1738f), svfc(fc, 0.458f), svfc(fc, lerpf(0.8298f, 0.98f, r)) }; for (int i = 0; i < n; i++) { float x = X[i]; for (int j = 0; j < 4; j++) x = pass(v[j], x, k[j], hp); Y[i] = softTop(x); } } break;
            case CV_LADDER: { float G = 1 - expf(-TAU * tmin(fc, 14000.0f) * DT), fb = r * 3.9f; for (int i = 0; i < n; i++) { float u = tanhf(X[i] * (1 + fb * 0.45f) - fb * z[3]); z[0] += G * (u - z[0]); z[1] += G * (z[0] - z[1]); z[2] += G * (z[1] - z[2]); z[3] += G * (z[2] - z[3]); Y[i] = hp ? softTop(u - 4 * z[0] + 6 * z[1] - 4 * z[2] + z[3]) : z[3]; } } break;
            case CV_ACID: { float G = 1 - expf(-TAU * tmin(fc, 12000.0f) * DT), fb = 0.6f + r * 5.2f; for (int i = 0; i < n; i++) { float u = tanhf(X[i] * (1.8f + fb * 0.4f) - fb * z[3]); z[0] += G * (u - z[0]); z[1] += G * (tanhf(z[0] * 1.3f) - z[1]); z[2] += G * (z[1] - z[2]); z[3] += G * (z[2] - z[3]); Y[i] = hp ? softTop(u - 3 * z[0] + (3 * z[1] - z[2]) / 1.3f) * 0.8f : z[2]; } } break;
            case CV_SCREAM: { SvfC k = svfc(fc, 0.45f + 0.55f * r); for (int i = 0; i < n; i++) { float x = tanhf(X[i] * 2.2f), o = pass(v[0], x, k, hp); v[0].s1 = tanhf(v[0].s1 * 0.8f) / 0.8f; v[0].s2 = tanhf(v[0].s2 * 0.6f) / 0.6f; Y[i] = tanhf(o * 1.3f) * 0.85f; } } break;
            case CV_SHELF: { float g = tanf(PI * fc * DT), G = g / (1 + g), keep = 0.35f * (1 - r); for (int i = 0; i < n; i++) { float x = X[i], d = (x - z[0]) * G, lp = d + z[0]; z[0] = lp + d; Y[i] = hp ? (x - lp) + lp * keep : lp + (x - lp) * keep; } } break;
            case CV_BUMP: { SvfC a = svfc(fc, 0.078f), b = svfc(fc, 0.636f), q = svfc(fc * (hp ? 1.25f : 0.8f), 0.45f); float g = 0.7f + 2.0f * r; for (int i = 0; i < n; i++) { v[2].run(X[i], q); Y[i] = softTop(pass(v[1], pass(v[0], X[i], a, hp), b, hp) + v[2].bp * q.k * g); } } break;
            case CV_TWIN: { SvfC a = svfc(fc, 0.3f), b = svfc(fc, 0.8f + 0.18f * r), c = svfc(fc * (hp ? 0.4f : 2.5f), 0.8f + 0.18f * r); float g = 1.0f + 2.0f * r; for (int i = 0; i < n; i++) { float x = X[i]; v[1].run(x, b); v[2].run(x, c); Y[i] = softTop(pass(v[0], x, a, hp) + (v[1].bp * b.k + v[2].bp * c.k) * g); } } break;
            case CV_NOTCH: { SvfC a = svfc(fc, 0.85f * (1 - r)), b = svfc(fc * (hp ? 0.3f : 3.5f), 0.3f); for (int i = 0; i < n; i++) { v[0].run(X[i], a); Y[i] = pass(v[1], X[i] - v[0].bp * a.k, b, hp); } } break;
            case CV_BAND: { SvfC a = svfc(fc, 0.35f + 0.6f * r), b = svfc(fc, 0.3f); for (int i = 0; i < n; i++) { v[0].run(X[i], a); Y[i] = softTop(pass(v[1], v[0].bp * a.k, b, hp) * 1.8f); } } break;
            case CV_PHASE: { float g = tanf(PI * tmin(fc, 16000.0f) * DT), k = (g - 1) / (g + 1), fb = r * 0.8f; SvfC b = svfc(fc * (hp ? 0.2f : 6), 0.3f); for (int i = 0; i < n; i++) { float x = X[i], o = x * (1 - fb) + z[20] * fb; for (int j = 0; j < 6; j++) { float* q = z + 4 + j * 2; float e = k * o + q[0] - k * q[1]; q[0] = o; q[1] = e; o = e; } z[20] = o; Y[i] = pass(v[0], (x + o) * 0.5f, b, hp); } } break;
            case CV_VOWEL: {
                static const float FV[6][3] = { { 320, 800, 2240 }, { 460, 820, 2500 }, { 760, 1150, 2650 }, { 530, 1850, 2500 }, { 280, 2250, 2950 }, { 280, 2250, 2950 } };
                float p = clampf(log2f(fc / 60) / 8.0f * 4, 0, 4); int a = (int)p; SvfC k[3], lo = svfc(200, 0.3f); for (int j = 0; j < 3; j++) k[j] = svfc(lerpf(FV[a][j], FV[a + 1][j], p - a), 0.80f + 0.17f * r); static const float A[3] = { 2.0f, 1.6f, 1.1f };
                for (int i = 0; i < n; i++) { float o = 0; for (int j = 0; j < 3; j++) { v[j].run(X[i], k[j]); o += v[j].bp * k[j].k * A[j]; } if (!hp) { v[3].run(X[i], lo); o += v[3].lp * 0.8f; } Y[i] = softTop(o); } } break;
            case CV_COMBP: case CV_COMBN: case CV_METAL: {
                bool neg = type == CV_COMBN, metal = type == CV_METAL; float D = clampf(SR / fc * (neg ? 0.5f : 1.0f) - 1, 1.5f, BUF - 4.0f), g = 0.55f + 0.43f * r, damp = hp ? 0.85f : 0.55f, gi = neg ? -g : g, lk = 1 - expf(-TAU * fc * 0.3f * DT); if (z[0] == 0) z[0] = D; SvfC b = svfc(fc * (hp ? 0.7f : 8), 0.3f); int at = w;
                for (int i = 0; i < n; i++) {
                    z[0] += (D - z[0]) * 0.002f; float x = X[i], o = rd(ch, at, z[0]); z[1] += (o - z[1]) * damp; o = z[1]; if (metal) for (int j = 0; j < 5; j++) { float e = z[4 + j] - 0.62f * o; z[4 + j] = o + 0.62f * e; o = e; }
                    float e = x * (1 - g) + o * gi; buf[ch * BUF + at] = e; at = (at + 1) & (BUF - 1); if (neg && !hp) { z[3] += (x - z[3]) * lk; e = e * 1.3f + z[3] * 0.75f; } Y[i] = softTop(pass(v[0], e, b, hp) * 1.3f);
                } } break;
            case CV_COMBF: { float D = clampf(SR / fc * 0.5f, 1.5f, BUF - 4.0f), dp = (0.5f + 0.5f * r) * (hp ? -1 : 1), g = 1 / (1 + fabsf(dp)); if (z[0] == 0) z[0] = D; int at = w; for (int i = 0; i < n; i++) { z[0] += (D - z[0]) * 0.002f; float x = X[i]; buf[ch * BUF + at] = x; Y[i] = (x + dp * rd(ch, at, z[0])) * g; at = (at + 1) & (BUF - 1); } } break;
            case CV_ALIAS: { float hold = tmax(1.0f, SR / (2 * fc)), G = 1 - expf(-TAU * fc * DT); for (int i = 0; i < n; i++) { z[2] += 1; if (z[2] >= hold) { z[2] -= hold; if (z[2] >= hold) z[2] = 0; z[0] = X[i]; } z[1] += (z[0] - z[1]) * G; float o = lerpf(z[1], z[0], r); Y[i] = hp ? X[i] - o : o; } } break;
            case CV_FOLD: { SvfC k = svfc(fc, 0.5f); float g = 1.2f + 5 * r; for (int i = 0; i < n; i++) Y[i] = sinf(pass(v[0], X[i], k, hp) * g) * 0.83f; } break;
            default: for (int i = 0; i < n; i++) Y[i] = X[i];
            }
        }
        if (mem(type)) w = (w + n) & (BUF - 1); const float want = cut ? 1.0f : 0.0f;
        for (int i = 0; i < n; i++) { mix += clampf(want - mix, -0.004f, 0.004f); L[i] += (y[0][i] - L[i]) * mix; R[i] += (y[1][i] - R[i]) * mix; }
        if (!cut && mix <= 0) live = false;
    }
};
struct FiltPair {
    FiltInst lp, hp;
    bool busy(const Filt& d) const { return filtOn(d) || lp.live || hp.live; }
    void run(const Filt& d, float* L, float* R, int n) { hp.run(1, d.cut[1], d.res[1], d.type[1], L, R, n); lp.run(0, d.cut[0], d.res[0], d.type[0], L, R, n); }
    void fresh() { lp.fresh(); hp.fresh(); }
    void wipe() { lp.clear(lp.type); hp.clear(hp.type); }
    void release() { lp.release(); hp.release(); }
};

// how loud each of n frequencies from 20 Hz to 20 kHz comes out, in dB. For the little graph, and for the self test
static inline float plotHz(int i, int n) { return 20 * powf(1000.0f, i / (n - 1.0f)); }
static void filtCurve(const Filt& d, float* db, int n) {
    static const int N = 4096; std::vector<float> a(N, 0.0f), b(N, 0.0f); FiltPair p; memset(&p, 0, sizeof p); Filt q = d; a[0] = b[0] = 0.1f; for (int k = 0; k < 2; k++) if (q.type[k] == CV_ALIAS) q.cut[k] = 0;
    for (int i = 0; i < N; i += BL) p.run(q, &a[i], &b[i], BL); p.release();
    for (int i = 0; i < n; i++) {
        float hz = plotHz(i, n), w = TAU * hz * DT; double c = cos(w), s = sin(w), x = 1, y = 0, re = 0, im = 0; for (int k = 0; k < N; k++) { re += a[k] * x; im += a[k] * y; double t = x * c - y * s; y = x * s + y * c; x = t; }
        float m = (float)sqrt(re * re + im * im) * 10;
        for (int k = 0; k < 2; k++) if (d.type[k] == CV_ALIAS && d.cut[k]) { float t = PI * hz / (2 * filtHz(k, d.cut[k])), g = t < 0.01f ? 1 : fabsf(sinf(t) / t); m *= k ? 1 - g : g; }      // sample-and-hold has no impulse response, but its slope is known
        db[i] = 20 * log10f(tmax(m, 1e-5f));
    }
}
