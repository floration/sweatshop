// voice.h - every instrument, synthesised one voice at a time. No samples anywhere.
// Knobs sit at 0.5 = "as the preset was made"; turning them bends the preset's own numbers up or down.
#pragma once
#include "model.h"

static const int SR = 48000, BL = 64;
static const float DT = 1.0f / SR;

struct SvfC { float a1, a2, a3, k; };
static inline SvfC svfc(float fc, float res) { float g = tanf(PI * clampf(fc, 15, SR * 0.44f) * DT), k = 2 - 1.94f * clampf(res, 0, 1); SvfC c; c.k = k; c.a1 = 1 / (1 + g * (g + k)); c.a2 = g * c.a1; c.a3 = g * c.a2; return c; }
struct Svf {
    float s1, s2, bp, lp;
    inline void run(float x, const SvfC& c) { float v3 = x - s2; bp = c.a1 * s1 + c.a2 * v3; lp = s2 + c.a2 * s1 + c.a3 * v3; s1 = 2 * bp - s1; s2 = 2 * lp - s2; }
    inline float hp(float x, const SvfC& c) const { return x - c.k * bp - lp; }
};
static inline float mtof(float m) { return 440.0f * exp2f((m - 69) / 12.0f); }
static inline float oct(float k, float range) { return exp2f((k - 0.5f) * 2 * range); }
static inline float bend01(float x, float k) { return k < 0.5f ? x * 2 * k : x + (1 - x) * (2 * k - 1); }

static inline float sat(float x) { x = clampf(x, -3, 3); const float q = x * x; return x * (27 + q) / (27 + 9 * q); }           // tanh, near enough
static inline float fsin(float ph) { const float u = 1 - 2 * ph, y = 4 * u * (1 - fabsf(u)); return y * (0.775f + 0.225f * fabsf(y)); }      // the sine of 0..1 turns
static inline float blep(float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }
static inline float osc(int w, float ph, float dt, float pw) {
    switch (w) {
    case 0: return 2 * ph - 1 - blep(ph, dt);
    case 1: { float q = ph + 1 - pw; if (q >= 1) q -= 1; return (ph < pw ? 1.0f : -1.0f) + blep(ph, dt) - blep(q, dt) - (2 * pw - 1); }
    case 2: return 1 - 4 * fabsf(ph - 0.5f);
    default: return sinf(TAU * ph);
    }
}

static const int NPART = 12;
struct PartTab { float ratio[NPART], amp[NPART], dec[NPART]; };
static const PartTab PARTS[12] = {
    { { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 }, { 1, 0.62f, 0.45f, 0.30f, 0.20f, 0.14f, 0.06f, 0.07f, 0.05f, 0.035f, 0.025f, 0.02f }, { 1, 0.75f, 0.6f, 0.5f, 0.42f, 0.35f, 0.3f, 0.26f, 0.22f, 0.2f, 0.18f, 0.16f } },
    { { 1, 3.93f, 9.24f, 16.3f }, { 1, 0.28f, 0.10f, 0.03f }, { 1, 0.35f, 0.14f, 0.08f } },
    { { 1, 5.42f, 11.8f, 2.0f }, { 1, 0.22f, 0.12f, 0.08f }, { 1, 0.22f, 0.10f, 0.6f } },
    { { 1, 3.98f, 10.7f, 2.0f }, { 1, 0.22f, 0.05f, 0.04f }, { 1, 0.4f, 0.12f, 0.6f } },
    { { 1, 2.76f, 5.40f, 8.93f }, { 1, 0.45f, 0.25f, 0.10f }, { 1, 0.6f, 0.35f, 0.2f } },
    { { 1, 2.0f, 3.01f, 4.05f, 5.2f, 6.3f }, { 1, 0.75f, 0.32f, 0.20f, 0.09f, 0.05f }, { 1, 0.85f, 0.5f, 0.4f, 0.3f, 0.2f } },
    { { 1, 2.0f, 2.99f, 4.17f, 5.43f, 6.79f, 8.21f, 0.5f }, { 0.9f, 1.0f, 0.65f, 0.55f, 0.40f, 0.25f, 0.15f, 0.25f }, { 0.9f, 0.8f, 0.6f, 0.5f, 0.38f, 0.28f, 0.2f, 1.1f } },
    { { 1, 1.48f, 1.98f, 2.41f, 2.93f, 3.44f, 4.17f, 4.86f, 5.71f, 6.6f, 7.9f, 9.3f }, { 1, 0.8f, 0.7f, 0.65f, 0.5f, 0.5f, 0.42f, 0.36f, 0.3f, 0.26f, 0.2f, 0.16f }, { 1, 0.8f, 0.72f, 0.6f, 0.55f, 0.5f, 0.42f, 0.36f, 0.3f, 0.26f, 0.2f, 0.16f } },
    // felt piano, the comb of a music box, wire, hollow wood
    { { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 }, { 1, 0.42f, 0.22f, 0.13f, 0.07f, 0.04f, 0.025f, 0.015f, 0.01f, 0.006f, 0.004f, 0.003f }, { 1, 0.7f, 0.55f, 0.45f, 0.35f, 0.28f, 0.22f, 0.18f, 0.15f, 0.12f, 0.1f, 0.09f } },
    { { 1, 2.0f, 3.0f, 6.27f, 8.2f, 11.5f, 17.55f }, { 1, 0.25f, 0.10f, 0.32f, 0.10f, 0.08f, 0.06f }, { 1, 0.7f, 0.5f, 0.35f, 0.25f, 0.2f, 0.12f } },
    { { 1, 2.003f, 3.01f, 4.02f, 5.43f, 6.8f, 9.1f }, { 1, 0.5f, 0.55f, 0.2f, 0.35f, 0.18f, 0.14f }, { 1, 0.6f, 0.45f, 0.4f, 0.3f, 0.22f, 0.15f } },
    { { 1, 2.1f, 3.4f, 5.8f, 7.9f }, { 1, 0.35f, 0.2f, 0.12f, 0.06f }, { 1, 0.4f, 0.25f, 0.15f, 0.1f } },
};

struct Voice {
    bool live, choke; int circ, bus, wait; u32 id; u16 inst; float vel, gl, gr, nt, target, gate, t; int stage; float env, chokeG; u32 rng;
    float ph[9], x[12]; Svf f[6]; float px[NPART], py[NPART], pc[NPART], ps[NPART], pd[NPART]; int np, ksW; float ksL;
    float var[6], ax[NPART * 2], ay[NPART * 2], ac[NPART * 2], as[NPART * 2], gp[6][6];        // for analog.h. var: how this one note differs from the last, -1..1
    float ks[2400];

    float noise() { return rnd01(rng) * 2 - 1; }
    void start(int inst_, float note, float vel_, float pan, float gate_, u32 seed) {
        memset(this, 0, offsetof(Voice, ks)); live = true; inst = (u16)inst_; nt = target = note; vel = vel_; gate = gate_; rng = seed | 1; chokeG = 1; np = -1;
        pan = clampf(pan, -1, 1); gl = sqrtf(0.5f * (1 - pan)) * 1.4142f; gr = sqrtf(0.5f * (1 + pan)) * 1.4142f;
        for (int i = 0; i < 9; i++) ph[i] = rnd01(rng);
        u32 own = seed * 2654435761u | 1; for (float& o : var) o = rnd01(own) * 2 - 1; const int kd = PRE[inst].kind;
        if (kd != K_ANA && kd != K_CHOIR && (kd != K_SUB || PRE[inst].q[5] < 2)) for (int i = 0; i < 9; i++) ph[i] = 0;
    }
    // amp envelope for the held kinds
    inline float adsr(float ai, float dk, float S, float rk) {
        if (t >= gate) { env -= env * rk; if (env < 2e-4f) live = false; }
        else if (stage == 0) { env += ai; if (env >= 1) { env = 1; stage = 1; } }
        else { env += (S - env) * dk; if (S < 0.001f && env < 2e-4f) live = false; }
        return env;
    }
    static float ek(float sec) { return 1 - expf(-DT / tmax(sec, 0.0005f)); }
    // the same with an analog curve: it aims past the top on the way up
    inline float aenv(float ak, float dk, float S, float rk) {
        if (t >= gate) { env -= env * rk; if (env < 2e-4f) live = false; }
        else if (stage == 0) { env += (1.35f - env) * ak; if (env >= 1) { env = 1; stage = 1; } }
        else { env += (S - env) * dk; if (S < 0.001f && env < 2e-4f) live = false; }
        return env;
    }
    // how far off pitch the note is right now, in cents: a fixed error, a slow drift and a faint flutter
    inline float wob(float amt) const { return amt * (2.4f * var[0] + 2.0f * sinf(TAU * (0.33f + 0.17f * var[1]) * t + 3 * var[2]) + 0.9f * sinf(TAU * (1.9f + 0.7f * var[3]) * t + 3 * var[4])); }
    // four poles with the feedback solved instead of delayed, saturating at the input like the transistor kind. two: tap it halfway
    static inline float ladder(float* s, float in_, float G, float kf, bool two) {
        const float g2 = G * G, S = (1 - G) * (g2 * G * s[0] + g2 * s[1] + G * s[2] + s[3]); float u = sat((in_ - kf * S) / (1 + kf * g2 * g2)), y2 = 0;
        for (int i = 0; i < 4; i++) { const float v = (u - s[i]) * G, y = v + s[i]; s[i] = y + v; u = y; if (i == 1) y2 = y; } return two ? y2 : u;
    }

    // adds n samples into L and R
    void render(float* L, float* R, int n, const Circle& c, float beat, float bps) {
        const Preset& p = PRE[inst]; const float* q = p.q; const float* k = c.k; const float lev = p.lev * LOOK.trim[inst] * vel; float bl[BL], br[BL]; bool st = false;
        if (c.glide > 0.01f && nt != target) { float g = c.glide * c.glide * 0.45f; nt += (target - nt) * (1 - expf(-n * DT * 5 / g)); if (fabsf(nt - target) < 0.01f) nt = target; } else nt = target;
        const float note = nt + (k[0] - 0.5f) * 48, hitTune = exp2f((note - 60) / 12), F = mtof(note);
        switch (p.kind) {
        case K_KICK: {
            float f0 = q[0] * hitTune, sw = q[1] * 2 * k[3], sp = q[2] * oct(k[6], 2), dec = p.d * oct(k[2], 2.5f), dr = tmax(0.6f, q[4] * oct(k[4], 2.5f)), nz = q[5] + tmax(0.0f, k[5] - 0.5f) * 1.2f, hold = tmax(0.0f, k[7] - 0.5f) * 0.6f, ng = k[5] < 0.5f ? k[5] * 2 : 1, ck = q[3] * 2 * k[1], norm = 1 / tanhf(dr);
            SvfC nc = svfc(2600 * sqrtf(hitTune), 0.1f);
            for (int i = 0; i < n; i++) {
                float f = f0 * exp2f(sw * expf(-t * sp)); ph[0] += f * DT; ph[0] -= floorf(ph[0]);
                float e = t < hold ? 1.0f : expf(-(t - hold) / dec), nn = noise(); Svf& s = this->f[0]; s.run(nn, nc);
                float y = tanhf(sinf(TAU * ph[0]) * e * dr) * norm + nn * ck * expf(-t * 900) * 0.8f + s.lp * nz * ng * expf(-t / tmax(q[6], 0.004f)) * 1.6f;
                bl[i] = y * tmin(1.0f, t * 3000); t += DT;
            }
            if (t > hold + dec * 9 + q[6] * 6 + 0.02f) live = false; } break;
        case K_SNARE: {
            float f0 = q[0] * hitTune, td = q[2] * oct(k[3], 2), dec = p.d * oct(k[2], 2.5f), tl = q[1] * 2 * k[1], nl = q[3] * 2 * k[6], gap = q[5] * oct(k[7], 1.5f), at = tmax(p.a, 0.0004f), hpS = q[6]; int nb = (int)q[4]; float t0 = gap * (nb - 1);
            SvfC nc = svfc(p.cut * oct(k[4], 2) * powf(hitTune, 0.6f), bend01(p.res, k[5]));
            for (int i = 0; i < n; i++) {
                float f = f0 * (1 + 0.6f * expf(-t * 70)); ph[0] += f * DT; ph[0] -= floorf(ph[0]); ph[1] += f * 1.78f * DT; ph[1] -= floorf(ph[1]);
                float nn = noise(); Svf& s = this->f[0]; s.run(nn, nc); float e = t < t0 ? expf(-fmodf(t, gap) * 260) * 0.75f : expf(-(t - t0) / dec);
                e *= tmin(1.0f, t / at); float band = s.bp * nc.k * 1.4f, y = (band * (1 - hpS) + s.hp(nn, nc) * hpS) * nl * e;
                y += (sinf(TAU * ph[0]) + 0.45f * sinf(TAU * ph[1])) * tl * 0.7f * expf(-t / td) * tmin(1.0f, t * 3000);
                bl[i] = tanhf(y * 1.3f); t += DT;
            }
            if (t > t0 + tmax(dec, tl > 0.01f ? td : 0) * 9 + at) live = false; } break;
        case K_HAT: {
            static const float HF[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
            float me = bend01(q[0], k[6]), dec = p.d * oct(k[2], 3), at = tmax(p.a * oct(k[1], 2) + tmax(0.0f, k[1] - 0.5f) * 0.1f, 0.0003f), wash = q[2] * 2 * k[7], bite = 2 * k[3]; SvfC nc = svfc(p.cut * oct(k[4], 1.3f) * powf(hitTune, 0.5f), bend01(p.res, k[5])), hc = svfc(p.cut * 0.62f * oct(k[4], 1.3f), 0.1f);
            for (int i = 0; i < n; i++) {
                float m = 0; for (int j = 0; j < 6; j++) { ph[j] += HF[j] * q[1] * 6.2f * hitTune * DT; ph[j] -= floorf(ph[j]); m += ph[j] < 0.5f ? 0.3f : -0.3f; }
                float x = m * me + noise() * (1 - me); f[0].run(x, nc); float y = f[0].bp * nc.k * 0.9f + f[0].hp(x, nc) * 0.7f; f[1].run(y, hc); y = f[1].hp(y, hc);
                float e = expf(-t / dec) * (1 - wash) + wash * expf(-t / (dec * 1.8f)); e = e * tmin(1.0f, t / at) + bite * 0.25f * expf(-t * 400) * (p.a > 0.01f ? 0 : 1);
                bl[i] = y * e * 1.5f; t += DT;
            }
            if (t > dec * (wash > 0 ? 15 : 9) + at) live = false; } break;
        case K_BLIP: {
            float f1 = q[0] * hitTune, f2 = q[1] * hitTune * oct(k[3], 0.5f), sq = bend01(q[3], k[6]), dec = p.d * oct(k[2], 3), nz = q[4] * 2 * k[1], bd = q[5] + (k[7] - 0.5f) * 4; SvfC nc = svfc(p.cut * oct(k[4], 2) * hitTune, bend01(p.res, k[5]));
            for (int i = 0; i < n; i++) {
                float b = exp2f(bd * expf(-t / dec * 1.5f)); ph[0] += f1 * b * DT; ph[0] -= floorf(ph[0]); ph[1] += f2 * b * DT; ph[1] -= floorf(ph[1]);
                float y = lerpf(sinf(TAU * ph[0]), osc(1, ph[0], tmin(0.4f, f1 * b * DT), 0.5f) * 0.6f, sq) + q[2] * lerpf(sinf(TAU * ph[1]), osc(1, ph[1], tmin(0.4f, f2 * b * DT), 0.5f) * 0.6f, sq) + noise() * nz;
                f[0].run(y, nc); bl[i] = (f[0].bp * nc.k * 1.3f + y * 0.25f) * (0.75f * expf(-t / dec) + 0.25f * expf(-t / dec * 5)) * tmin(1.0f, t * 4000); t += DT;
            }
            if (t > dec * 10) live = false; } break;
        case K_SWEEP: {
            bool held = q[4] > 0; float dur = held ? tmax(gate, 0.15f) : p.d * oct(k[2], 2), tail = p.r * oct(k[3], 3), rr = oct(k[7], 1.0f), nz = q[2] * (k[6] > 0.5f ? 2 - 2 * k[6] : 1), tn = k[6] < 0.5f ? q[3] * 2 * k[6] : q[3] + (k[6] - 0.5f); bool siren = q[2] == 0; float res = bend01(p.res, k[5]);
            SvfC nc = {}; for (int i = 0; i < n; i++) {
                float u = tmin(1.0f, t / dur), v = siren ? 0.5f - 0.5f * cosf(TAU * t * 1.6f * rr) : (q[1] > q[0] ? powf(u, 1.3f / rr) : powf(u, 0.6f / rr));
                float fr = q[0] * powf(q[1] / q[0], v) * hitTune; if ((i & 15) == 0) nc = svfc(fr * oct(k[4], 1.5f), res);
                ph[0] += tmin(fr * (siren ? 1 : 0.5f), 12000.0f) * DT; ph[0] -= floorf(ph[0]); float x = noise(); f[0].run(x, nc);
                float a = held && !siren ? 0.15f + 0.85f * u * u : held ? tmin(1.0f, t * 60) : (1 - u) * (1 - u); a *= tmin(1.0f, t * (k[1] > 0.5f ? 200 / (1 + 400 * (k[1] - 0.5f)) : 400)); if (t > dur) a *= expf(-(t - dur) / tail);
                bl[i] = (f[0].bp * nc.k * 2.0f * nz + (siren ? tanhf(2 * sinf(TAU * ph[0])) : sinf(TAU * ph[0])) * tn * 0.7f) * a; t += DT;
            }
            if (t > dur + (held ? tail * 9 : 0.01f)) live = false; } break;
        case K_SUB: {
            const float ai = DT / tmax(p.a * oct(k[1], 6), 0.0008f), dk = ek(p.d * oct(k[2], 3)), rk = ek(tmax(p.r * oct(k[3], 4), 0.004f)), res = bend01(p.res, k[5]);
            int w1 = (int)q[0], w2 = (int)q[1], uni = (int)q[5]; float mix2 = bend01(q[2], k[6]), pw = clampf(q[4] + (k[6] - 0.5f) * 0.8f, 0.06f, 0.94f), det = q[6] * oct(k[7], 1.6f) + tmax(0.0f, k[7] - 0.5f) * 14, lfoO = q[10] * oct(k[7], 1), track = powf(F / 220, 0.4f), sub = q[7];
            if (k[7] < 0.02f) det = 0; st = uni > 1; float dtU[7], gu = 1 / sqrtf((float)uni); int wu1 = w1;
            SvfC fc = {}, fc2 = {}; float inc = 0, inc2 = 0;
            for (int i = 0; i < n; i++) {
                if ((i & 15) == 0) {
                    float vib = q[9] * tmin(1.0f, t * 2.5f) * sinf(TAU * 5.3f * t), fb = F * exp2f(vib / 1200); inc = fb * DT; inc2 = tmin(0.45f, inc * exp2f(q[3] / 12 + (uni > 1 ? 0 : det / 1200)));
                    for (int u = 0; u < uni; u++) dtU[u] = tmin(0.45f, inc * exp2f(det * (uni > 1 ? (2.0f * u / (uni - 1) - 1) : -0.3f) / 1200));
                    float lf = q[11] < 0 ? -cosf(TAU * beat * -q[11]) : sinf(TAU * t * q[11] + 1), fe = expf(-t / (p.fd * oct(k[2], 2)));
                    float cf = p.cut * oct(k[4], 4) * track * exp2f(p.fe * fe * (0.45f + 0.55f * vel) + lfoO * lf); fc = svfc(cf, res); fc2 = svfc(cf * 1.1f, 0.25f);
                }
                float l = 0, r = 0;
                for (int u = 0; u < uni; u++) { ph[u] += dtU[u]; if (ph[u] >= 1) ph[u] -= 1; float y = osc(wu1, ph[u], dtU[u], pw); if (u & 1) { l += y; r += y * 0.35f; } else { r += y; l += y * 0.35f; } }
                if (uni > 1) { l *= gu * 1.1f; r *= gu * 1.1f; }
                else { l = l / 0.35f; if (mix2 > 0.001f) { ph[7] += inc2; if (ph[7] >= 1) ph[7] -= 1; l += osc(w2, ph[7], inc2, pw) * mix2; } l *= 0.7f; r = l; }
                if (sub > 0) { ph[8] += inc * 0.5f; if (ph[8] >= 1) ph[8] -= 1; float y = sinf(TAU * ph[8]) * sub; l += y; r += y; }
                if (q[8] > 0) { float y = noise() * q[8] * 1.5f; l += y; r += y; }
                f[0].run(l, fc); f[1].run(f[0].lp, fc2); float e = adsr(ai, dk, p.s, rk), g = e * (1 + res * 0.5f); bl[i] = tanhf(f[1].lp * g);
                if (uni > 1) { f[2].run(r, fc); f[3].run(f[2].lp, fc2); br[i] = tanhf(f[3].lp * g); }
                t += DT;
            } } break;
        case K_FM: {
            const float ai = DT / tmax(p.a * oct(k[1], 6), 0.0008f), dk = ek(p.d * oct(k[2], 3)), rk = ek(tmax(p.r * oct(k[3], 4), 0.004f));
            float r1 = q[0], r2 = q[3], i1 = q[1] * oct(k[4], 2) * 1.0f, i2 = q[4] * oct(k[4], 2), l2 = q[5] * 2 * k[6], fb = q[6] + tmax(0.0f, k[6] - 0.5f), idt = q[2] * oct(k[2], 2), vd = q[7] + tmax(0.0f, k[7] - 0.5f) * 80; if (k[7] < 0.5f) vd *= 2 * k[7];
            if (k[5] < 0.499f || k[5] > 0.501f) r1 = tmax(0.5f, floorf((r1 + (k[5] - 0.5f) * 12) * 2 + 0.5f) / 2);
            float hi = clampf(2500 / F, 0.25f, 1); i1 *= hi; i2 *= hi; float inc = F * DT;
            for (int i = 0; i < n; i++) {
                if ((i & 15) == 0 && vd > 0) inc = F * DT * exp2f(vd * tmin(1.0f, t * 3) * sinf(TAU * 5.1f * t) / 1200);
                ph[0] += inc; ph[0] -= floorf(ph[0]); ph[1] += inc * r1; ph[1] -= floorf(ph[1]); ph[2] += inc * r2; ph[2] -= floorf(ph[2]);
                float ie = q[9] + (1 - q[9]) * expf(-t / idt), m = sinf(TAU * ph[1] + x[0] * fb); x[0] = m; float y = sinf(TAU * ph[0] + i1 * ie * (0.4f + 0.6f * vel) * m);
                if (l2 > 0) y += l2 * sinf(TAU * ph[2] + i2 * m) * (q[3] > 5 ? expf(-t * 9) : 1);
                if (q[8] > 0) y *= 1 - q[8] * (0.5f + 0.5f * sinf(TAU * 4.6f * t));
                bl[i] = y * adsr(ai, dk, p.s, rk); t += DT;
            } } break;
        case K_KS: {
            const int N = 2400;
            if (np < 0) {
                np = 0; memset(ks, 0, sizeof ks); float soft = clampf(bend01(q[1], 1 - k[1]), 0, 0.97f), spot = 0.08f + 0.42f * k[6]; ksL = clampf(SR / tmax(F, 24.0f), 4, (float)N - 8); int len = (int)ksL + 1; float a = 0, mean = 0; std::vector<float> e(len);
                for (int i = 0; i < len; i++) { a += (noise() - a) * (1 - soft * 0.9f); e[i] = a; mean += a / len; }
                float pk = 1e-4f; int off = tmax(1, (int)(len * spot)); for (int i = 0; i < len; i++) { ks[i] = e[i] - e[(i + off) % len]; pk = tmax(pk, fabsf(ks[i])); } for (int i = 0; i < len; i++) ks[i] *= 0.8f / pk; ksW = len;
            }
            float br_ = bend01(q[0], k[4]), b = 0.5f * (1 - br_) + 0.02f, L0 = clampf(SR / tmax(F, 24.0f) - b, 3, (float)N - 4), ring = q[2] * oct(k[2], 2.5f), g = powf(0.001f, 1 / (ring * F)), rk = ek(tmax(p.r * oct(k[3], 4), 0.004f)); if (t == 0) env = 1;
            float dd = tmax(0.0f, k[7] - 0.5f) * 0.02f; SvfC bc = svfc(q[3] * 1.0f, 0.4f); float bodyL = q[4] * 2 * k[5];
            for (int i = 0; i < n; i++) {
                auto rd = [&](float d) { float rp = ksW - d; if (rp < 0) rp += N; int a = (int)rp; float fr = rp - a; if (a >= N) a -= N; int a1 = a + 1; if (a1 >= N) a1 = 0; return ks[a] + (ks[a1] - ks[a]) * fr; };
                float y = rd(L0); x[1] = y * (1 - b) + x[0] * b; x[0] = y; ks[ksW] = x[1] * g; float o = y; if (dd > 0) o = 0.6f * (y + rd(L0 * (1 - dd * (1 + 0.3f * sinf(TAU * 0.9f * t))))); if (++ksW >= N) ksW = 0;
                f[0].run(o, bc); o = o * 0.8f + f[0].bp * bodyL; if (t >= gate) { env -= env * rk; if (env < 2e-4f) live = false; } bl[i] = o * env; t += DT;
            }
            if (t > ring * 1.3f) live = false; } break;
        case K_MODAL: {
            const PartTab& T = PARTS[(int)q[0]]; float dec = p.d * oct(k[2], 2.5f) * powf(261 / F, 0.35f), rk = ek(tmax(p.r * oct(k[3], 4), 0.004f));
            if (np < 0) {
                np = 0; float str = (k[5] - 0.5f) * 0.6f; env = 1;
                for (int i = 0; i < NPART && T.ratio[i] > 0; i++) {
                    float r = T.ratio[i]; if (q[0] == 0) r = r * sqrtf(1 + 0.0004f * r * r); r = powf(r, 1 + str); float fr = F * r; if (fr > 17000) continue;
                    float w = TAU * fr * DT, a = T.amp[i] * powf(oct(k[4], 1.4f), (float)i * (i ? 1 : 0) * 0.6f + (i ? 0.6f : 0)) * (i ? 0.35f + 0.65f * vel : 1); if ((i & 1) && k[6] != 0.5f) a *= 2 * k[6];
                    px[np] = 0; py[np] = a; pc[np] = cosf(w); ps[np] = sinf(w); pd[np] = T.dec[i]; np++;
                }
                float s = 0; for (int i = 0; i < np; i++) s += py[i]; for (int i = 0; i < np; i++) py[i] *= 1.25f / tmax(s, 1.0f);
            }
            float dk[NPART]; for (int i = 0; i < np; i++) dk[i] = expf(-DT / (dec * pd[i])); float shim = (q[2] * 2 * k[7] + tmax(0.0f, k[7] - 0.5f) * 20) * 0.02f, sn = q[1] * 2 * k[1], atk = 1 / (0.0006f + 0.002f * (1 - k[1]));
            float sumE = 0;
            for (int i = 0; i < n; i++) {
                float y = 0; for (int j = 0; j < np; j++) { float a = px[j] * pc[j] + py[j] * ps[j], b = py[j] * pc[j] - px[j] * ps[j]; px[j] = a * dk[j]; py[j] = b * dk[j]; y += px[j]; }
                if (shim > 0) y *= 1 - tmin(0.8f, shim * 2) * (0.5f + 0.5f * sinf(TAU * 5.5f * t)); x[0] += (noise() - x[0]) * 0.35f; y = y * tmin(1.0f, t * atk) + x[0] * sn * expf(-t * 260);
                if (t >= gate) env -= env * rk; bl[i] = y * env; t += DT;
            }
            for (int j = 0; j < np; j++) sumE += px[j] * px[j] + py[j] * py[j]; if (sumE * env * env < 1e-8f && t > 0.05f) live = false; } break;
        case K_ORGAN: {
            static const float DR[9] = { 0.5f, 1.4983f, 1, 2, 2.9966f, 4, 5.0397f, 5.9932f, 8 };
            const float ai = DT / tmax(p.a * oct(k[1], 6), 0.001f), rk = ek(tmax(p.r * oct(k[3], 4), 0.004f)); float a[9], s = 0, rot = k[7] * 2, dirt = k[5] * 1.4f + 0.3f; for (int j = 0; j < 9; j++) { a[j] = q[j] * (j > 2 ? oct(k[4], 2) : 1) * ((j == 0 || j == 1) ? 2 * k[6] : 1); if (F * DR[j] > 16000) a[j] = 0; s += a[j]; } st = true;
            for (int i = 0; i < n; i++) {
                float y = 0; for (int j = 0; j < 9; j++) { ph[j] += F * DR[j] * DT; if (ph[j] >= 1) ph[j] -= 1; if (a[j] > 0) y += a[j] * sinf(TAU * ph[j]); }
                y = y * 1.6f / tmax(s, 1.0f) + noise() * q[9] * 2 * k[2] * expf(-t * 700); y = tanhf(y * dirt * 1.5f) / tanhf(dirt * 1.5f); float e = adsr(ai, 0, 1, rk), lf = sinf(TAU * beat / bps * 6.3f * 1.0f) * 0.28f * tmin(rot, 1.6f);
                bl[i] = y * e * (1 - 0.3f * rot * 0.5f + lf); br[i] = y * e * (1 - 0.3f * rot * 0.5f - lf); beat += bps * DT; t += DT;
            } } break;
        case K_VOX: {
            static const float FV[5][3] = { { 320, 800, 2240 }, { 460, 820, 2500 }, { 760, 1150, 2650 }, { 530, 1850, 2500 }, { 280, 2250, 2950 } };
            const float ai = DT / tmax(p.a * oct(k[1], 5), 0.002f), rk = ek(tmax(p.r * oct(k[3], 4), 0.01f)); float vo = clampf(q[0] * 2 * k[6] * 2, 0, 3.99f); int v0 = (int)vo; float vf = vo - v0, br_ = q[1] * oct(k[2], 2.5f), vd = q[2] * 2 * k[7], rs = 0.86f + 0.1f * k[5]; int nv = (int)q[3];
            SvfC fc[3]; for (int j = 0; j < 3; j++) fc[j] = svfc(tmax(lerpf(FV[v0][j], FV[v0 + 1][j], vf), j == 0 ? F * 0.95f : 0), rs); static const float FA[3] = { 1.0f, 0.55f, 0.22f }; float tone = oct(k[4], 1.2f);
            for (int i = 0; i < n; i++) {
                float s = 0; for (int j = 0; j < nv; j++) { float d = F * DT * (1 + (j - 1) * 0.0045f) * (1 + vd * 0.00058f * tmin(1.0f, t * 1.5f) * sinf(TAU * (4.9f + 0.4f * j) * t + j)); ph[j] += d; if (ph[j] >= 1) ph[j] -= 1; s += osc(0, ph[j], d, 0); }
                s = s * 0.4f + noise() * br_ * 1.6f; x[0] += (s - x[0]) * 0.35f; float y = 0; for (int j = 0; j < 3; j++) { f[j].run(x[0], fc[j]); y += f[j].bp * fc[j].k * 3.2f * FA[j] * (j ? tone : 1); }
                bl[i] = (y + x[0] * 0.05f) * adsr(ai, 0, 1, rk); t += DT;
            } } break;
        case K_808: {
            // a sine that falls onto its note, bent, driven and rounded off. It rings for its own decay, and a long node holds it up longer.
            // Width is a second copy a little out of step, of which only the part above 500 Hz is used, added left and taken away right
            const float sw = q[0] * 2 * k[1], sp = q[1] * oct(k[9], 2), dec = p.d * oct(k[2], 2.5f), hold = tmax(k[3] < 0.5f ? q[5] * 2 * k[3] : q[5] + (k[3] - 0.5f) * 1.6f, gate * 0.6f), dr = tmax(0.3f, q[3] * oct(k[5], 3)), sh = bend01(q[4], k[6]) * 1.1f, saw = tmin(1.0f, q[6] * 2 * k[6]);
            const float grit = (q[7] + tmax(0.0f, k[10] - 0.5f) * 1.2f) * (k[10] < 0.5f ? 2 * k[10] : 1), wd = bend01(q[8], k[7]) * 1.6f, drop = (q[9] + (k[11] - 0.5f) * 36) / 12, ck = q[2] * 2 * k[8], at = 1 / tmax(p.a, 0.0008f), key = powf(F / 55, 0.4f); const int dirt = (int)q[10];
            const SvfC fc = svfc(p.cut * oct(k[4], 4) * key, 0.25f + p.res), hc = svfc(620, 0.3f), cc = svfc(3000, 0.1f), dc = svfc(15, 0.3f); st = wd > 0.001f;
            const float norm = dirt == 0 ? 1 / tanhf(dr) : dirt == 1 ? tmax(1.0f, 1 / dr) : dirt == 2 ? (dr > 1.3f ? 1.0f : 1 / sinf(dr * 1.2f)) : 1 / (tanhf(tmax(dr - 0.5f, 0.05f)) + tanhf(0.5f));
            auto wave = [&](float phs, float inc, float e) {
                float a = TAU * phs, y = sinf(a + sh * sinf(a)); if (saw > 0) y += (osc(0, fract(phs + 0.5f), inc, 0) * 0.8f - y) * saw * 0.6f; y *= e * dr;
                return norm * (dirt == 0 ? tanhf(y) : dirt == 1 ? clampf(y, -1, 1) : dirt == 2 ? sinf(y * 1.2f) : tanhf(y + 0.5f) - tanhf(0.5f));
            };
            for (int i = 0; i < n; i++) {
                float inc = tmin(F * exp2f(sw * expf(-t * sp) - drop * tmin(1.0f, t * 0.8f)) * DT, 0.4f); ph[0] += inc; ph[0] -= floorf(ph[0]);
                float e = t < hold ? 1.0f : expf(-(t - hold) / dec), nn = noise(), y = wave(ph[0], inc, e); if (grit > 0) y += nn * grit * fabsf(y) * 0.45f;
                f[0].run(y, fc); f[1].run(nn, cc); float o = f[0].lp + f[1].lp * ck * expf(-t * 450) * 0.7f, sd = 0; if (dirt == 3) { f[4].run(o, dc); o = f[4].hp(o, dc); }
                if (st) { f[3].run(wave(fract(ph[0] + 0.11f + 0.35f * t), inc, e) * (1 + noise() * grit * 0.6f) - y, fc); f[2].run(f[3].lp, hc); sd = f[2].hp(f[3].lp, hc) * wd; }
                float g = tmin(1.0f, t * at); bl[i] = (o + sd) * g; br[i] = (o - sd) * g; t += DT;
            }
            if (t > hold + dec * (9 + logf(tmax(1.0f, dr)))) live = false; } break;
        case K_TKICK: {
            // two falls stacked: a slow one for the punch and a very fast one for the snap, plus a pinged click and a puff of noise
            const float f0 = q[0] * hitTune, sw = q[1] * 2 * k[1], sp = q[2] * oct(k[9], 2), sn = q[3] * 2 * k[6], dec = p.d * oct(k[2], 2.5f), hold = k[3] < 0.5f ? q[11] * 2 * k[3] : q[11] + (k[3] - 0.5f) * 0.5f, dr = tmax(0.5f, q[7] * oct(k[5], 3)), ck = q[4] * 2 * k[7], cw = tmin(q[5] * oct(k[8], 1.5f) * DT, 0.4f) * SR * TAU;
            const float nz = (q[9] + tmax(0.0f, k[10] - 0.5f) * 1.2f) * tmin(1.0f, 2 * k[10]), nd = q[10] * oct(k[11], 2.5f), at = 1 / tmax(p.a, 0.0003f); const int dirt = (int)q[8]; const float norm = dirt == 0 ? 1 / tanhf(dr) : dirt == 1 ? tmax(1.0f, 1 / dr) : dr > 1.3f ? 1.0f : 1 / sinf(dr * 1.2f);
            const SvfC lp = svfc(p.cut * oct(k[4], 3), 0.25f + p.res), nc = svfc(1400, 0.1f);
            for (int i = 0; i < n; i++) {
                ph[0] += tmin(f0 * exp2f(sw * expf(-t * sp) + sn * expf(-t * 340)) * DT, 0.4f); ph[0] -= floorf(ph[0]); float y = sinf(TAU * ph[0]) * (t < hold ? 1.0f : expf(-(t - hold) / dec)) * dr, nn = noise(); y = norm * (dirt == 0 ? tanhf(y) : dirt == 1 ? clampf(y, -1, 1) : sinf(y * 1.2f));
                f[1].run(nn, nc); float hn = f[1].hp(nn, nc), ce = expf(-t / q[6]); y += (hn * 0.35f + f[1].lp * 0.8f) * nz * expf(-t / nd) + (sinf(cw * t) * 0.75f + hn * 0.35f * ce) * ck * ce; f[0].run(y, lp); bl[i] = f[0].lp * tmin(1.0f, t * at); t += DT;
            }
            if (t > hold + dec * (9 + logf(tmax(1.0f, dr))) + nd * 9) live = false; } break;
        case K_TSNARE: {
            const float f0 = q[0] * hitTune, tl = q[1] * 2 * k[1], td = q[2] * oct(k[6], 2.5f), dec = p.d * oct(k[2], 2.5f), nl = q[3] * 2 * k[7], sn = q[4] * 2 * k[3], gap = q[6] * oct(k[10], 1.5f), t0 = gap * (q[5] - 1), cr = bend01(q[8], k[5]), dr = 1 + 9 * cr * cr, tail = q[10] + tmax(0.0f, k[9] - 0.5f) * 0.5f - tmax(0.0f, 0.5f - k[9]) * 2 * q[10], tld = p.fe * oct(k[9], 1), wd = bend01(q[11], k[11]), at = 1 / tmax(p.a, 0.0002f), hold = 1 + q[9] * q[9] * 22;
            const SvfC band = svfc(p.cut * oct(k[4], 2) * powf(hitTune, 0.6f), 0.15f + p.res * 0.85f), lc = svfc(q[7] * oct(k[8], 2.5f), 0.3f), sc = svfc(1500, 0.2f); st = wd > 0.001f; const float gn = (1 - 0.25f * cr) / tanhf(dr);
            for (int i = 0; i < n; i++) {
                ph[0] += f0 * (1 + 1.3f * expf(-t * 120)) * DT; ph[0] -= floorf(ph[0]); ph[1] += f0 * 1.62f * (1 + 0.6f * expf(-t * 160)) * DT; ph[1] -= floorf(ph[1]); float nn = noise();
                float e = (t < t0 ? expf(-fmodf(t, gap) / (gap * 0.35f)) * 0.8f : expf(-(t - t0) / dec)) + tail * expf(-t / tld), sx = expf(-t * 1100); f[0].run(nn, band); f[1].run(nn * 0.55f + f[0].bp * band.k * 1.1f, lc); float h = f[1].hp(nn * 0.55f + f[0].bp * band.k * 1.1f, lc);
                float y = h * (nl * e + sn * sx) + (sinf(TAU * ph[0]) + 0.4f * sinf(TAU * ph[1])) * tl * 0.62f * expf(-t / td) * tmin(1.0f, t * 4000); y = tanhf(y * dr) * gn;
                if (hold > 1.01f) { x[2] -= 1; if (x[2] <= 0) { x[2] += hold; x[3] = y; } y = x[3]; }
                float g = tmin(1.0f, t * at), sd = 0; if (st) { float m = noise(); f[2].run(m, sc); sd = f[2].hp(m, sc) * nl * e * wd * 0.45f; } bl[i] = (y + sd) * g; br[i] = (y - sd) * g; t += DT;
            }
            if (t > t0 + 9 * tmax(tmax(dec, tl > 0.001f ? td : 0), tail > 0.0005f ? tld : 0)) live = false; } break;
        case K_THAT: {
            static const float HF[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
            const float me = bend01(q[0], k[6]), rt = q[1] * hitTune, dec = p.d * oct(k[2], 3), ck = q[2] * 2 * k[3], spl = bend01(q[3], k[7]), sd_ = q[4] * oct(k[10], 2), cr = bend01(q[7], k[9]), hold = 1 + cr * cr * 9, wd = bend01(q[8], k[11]), at = 1 / tmax(p.a * oct(k[1], 2) + tmax(0.0f, k[1] - 0.5f) * 0.06f, 0.0002f); const int mk = (int)q[6];
            const SvfC band = svfc(p.cut * oct(k[4], 1.3f), bend01(p.res, k[5])), lc = svfc(q[5] * oct(k[8], 1.5f), 0.3f); st = wd > 0.001f;
            for (int i = 0; i < n; i++) {
                float m = 0, nn = noise(); if (mk == 0) for (int j = 0; j < 6; j++) { ph[j] += HF[j] * rt * 6.2f * DT; ph[j] -= floorf(ph[j]); m += ph[j] < 0.5f ? 0.3f : -0.3f; }
                else { ph[0] += (mk == 1 ? 5200 : 3170) * rt * DT; ph[0] -= floorf(ph[0]); ph[1] += (mk == 1 ? 7351 : 4730) * rt * DT; ph[1] -= floorf(ph[1]); ph[2] += 1871 * rt * DT; ph[2] -= floorf(ph[2]); m = mk == 1 ? sinf(TAU * ph[0] + 2.5f * sinf(TAU * ph[1]) + 1.2f * sinf(TAU * ph[2])) : (ph[0] < 0.5f ? 0.9f : -0.9f) * (ph[1] < 0.5f ? 1 : -1) * (ph[2] < 0.35f ? 1 : -0.6f); }
                float e = (expf(-t / dec) * (1 - spl) + spl * expf(-t / sd_)) * tmin(1.0f, t * at), s = (m * me + nn * (1 - me)) * e + (nn * 0.6f + 0.5f * sinf(TAU * 6200 * t)) * ck * 0.8f * expf(-t * 2200);
                f[0].run(s, band); s = f[0].bp * band.k * 1.2f + s * 0.55f; f[1].run(s, lc); s = f[1].hp(s, lc); f[2].run(s, lc); s = f[2].hp(s, lc);
                if (hold > 1.01f) { x[2] -= 1; if (x[2] <= 0) { x[2] += hold; x[3] = s; } s = x[3]; }
                float sd = 0; if (st) { float w = noise() * e; f[3].run(w, lc); sd = f[3].hp(w, lc) * wd * 0.35f; } bl[i] = (s + sd) * 1.3f; br[i] = (s - sd) * 1.3f; t += DT;
            }
            if (t > 9 * tmax(dec, spl > 0.0005f ? sd_ : 0) + 1 / at) live = false; } break;
        case K_FINGER: {
            const float dec = p.d * oct(k[2], 2.5f), gap = q[4] * oct(k[8], 2), l1 = 2 * k[1], ck = q[5] * 2 * k[3], air = q[6] * 2 * k[6] + tmax(0.0f, k[6] - 0.5f) * 0.3f, tail = q[7] * 2 * k[7] + tmax(0.0f, k[7] - 0.5f) * 0.4f, tld = q[8] * oct(k[9], 2), wd = bend01(q[9], k[11]), dr = q[10] * oct(k[10], 3), at = 1 / tmax(p.a, 0.0002f), norm = 1 / tanhf(tmax(dr, 0.3f)), re = bend01(p.res, k[5]); const int nb = tmax(1, (int)q[3]);
            const SvfC a = svfc(q[0] * hitTune, re), b = svfc(q[1] * hitTune * oct(k[4], 1.2f), re * 0.9f), hc = svfc(6500, 0.2f), lc = svfc(q[0] * hitTune * 0.6f, 0.3f); st = wd > 0.001f; const float gain = 1.6f + 1.8f * re;
            for (int i = 0; i < n; i++) {
                // the slide of the finger is a small burst or two, the slap on the palm is the last and loudest
                float nn = noise(), e = 0, es = 0; for (int j = 0; j < nb; j++) { float u = t - gap * j * (1 + 0.13f * (j & 1)); if (u >= 0) { float z = expf(-u / dec) * (j == nb - 1 ? 1.0f : 0.45f); e += z; es += j & 1 ? -z : z; } } e += tail * expf(-t / tld);
                float s = nn * e; f[0].run(s, a); f[1].run(s, b); f[2].run(s, hc); float y = (f[0].bp * a.k * l1 + f[1].bp * b.k * q[2]) * gain + f[2].hp(s, hc) * air + nn * ck * 0.5f * expf(-t * 2600); f[3].run(y, lc); y = tanhf(f[3].hp(y, lc) * dr) * norm;
                float sd = 0; if (st) { float w = noise() * (es + tail * expf(-t / tld)); f[4].run(w, a); sd = f[4].bp * a.k * gain * wd * 0.6f; } float g = tmin(1.0f, t * at); bl[i] = (y + sd) * g; br[i] = (y - sd) * g; t += DT;
            }
            if (t > gap * nb * 1.2f + 9 * tmax(dec, tail > 0.0005f ? tld : 0)) live = false; } break;
        case K_BELL: {
            // the 808 recipe is two squares a rough fifth apart through a bandpass. Everything else here is that recipe going wrong on purpose
            const float F1 = F * exp2f(q[0] / 12), r2 = q[1] * oct(k[3], 0.5f), sq = bend01(q[3], k[6]), dec = p.d * oct(k[2], 2.5f), pn = bend01(q[4], k[1]), fm = q[5] * 2 * k[7] + tmax(0.0f, k[7] - 0.5f) * 5, bd = q[7] + (k[8] - 0.5f) * 4, wob = (q[9] + tmax(0.0f, k[9] - 0.5f) * 200) * tmin(1.0f, 2 * k[9]) / 1200, dr = q[10] * oct(k[10], 3), wd = bend01(q[11], k[11]), norm = 1 / tanhf(tmax(dr, 0.3f)), rise = tmax(p.a, 0.0004f);
            const SvfC band = svfc(p.cut * oct(k[4], 2.5f) * powf(F / 554, 0.5f), bend01(p.res, k[5])); st = wd > 0.001f;
            for (int i = 0; i < n; i++) {
                float b = exp2f(bd * expf(-t * 16) + wob * sinf(TAU * 5.6f * t)), i1 = tmin(F1 * b * DT, 0.4f), i2 = tmin(i1 * r2, 0.4f), e = t < rise ? (p.a > 0.05f ? (t / rise) * (t / rise) : t / rise) : pn * expf(-(t - rise) * 75) + (1 - pn) * expf(-(t - rise) / dec), mod = 0, o[2] = { 0, 0 };
                if (fm > 0) { ph[4] += i1 * q[6]; ph[4] -= floorf(ph[4]); mod = fm * (0.3f + 0.7f * expf(-t / (dec * 0.6f))) * sinf(TAU * ph[4]) / TAU; }
                for (int c2 = 0; c2 < (st ? 2 : 1); c2++) { const float dt_ = c2 ? 1.0065f : 1; for (int j = 0; j < 2; j++) { float in_ = (j ? i2 : i1) * dt_, &P_ = ph[c2 * 2 + j]; P_ += in_; if (P_ >= 1) P_ -= 1; float z = fract(P_ + mod); o[c2] += lerpf(sinf(TAU * z), osc(1, z, tmin(in_, 0.4f), 0.5f) * 0.62f, sq) * (j ? q[2] : 1); } }
                const float k2 = 1 / (1 + q[2]); float s = o[0] * k2 * e + (q[8] > 0 ? noise() * q[8] * expf(-t * 500) : 0); s = tanhf(s * dr) * norm; f[0].run(s, band); s = f[0].bp * band.k * 1.25f + s * 0.28f;
                float sd = 0; if (st) { sd = tanhf(o[1] * k2 * e * dr) * norm - tanhf(o[0] * k2 * e * dr) * norm; f[1].run(sd, band); sd = (f[1].bp * band.k * 1.25f + sd * 0.28f) * 0.5f * wd; } bl[i] = s + sd; br[i] = s - sd; t += DT;
            }
            if (t > rise + dec * (9 + logf(tmax(1.0f, dr)))) live = false; } break;
#include "analog.h"
        }
        for (int i = 0; i < n; i++) { if (choke) { chokeG *= 0.990f; if (chokeG < 0.002f) live = false; } float g = lev * chokeG; L[i] += bl[i] * gl * g; R[i] += (st ? br[i] : bl[i]) * gr * g; }
        if (t > 60) live = false;
    }
};
