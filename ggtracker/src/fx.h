// fx.h - the effects. A chain is four slots in a row; every circle has one, every node that wants effects gets one, and the
// song has one at the very end. Slots that need memory (delay, reverb, chorus...) take a buffer only while they're in use.
#pragma once
#include "filter.h"

static const int DLEN = 65536;                       // samples per side of a slot's buffer (1.36 s)
struct FxInst {
    u8 type; float* buf; int w; float s[40]; Svf f[4]; double ph; u32 rng;
    void reset(u8 t) {
        bool mem = t == FX_DELAY || t == FX_REVERB || t == FX_CHORUS || t == FX_FLANGER || t == FX_WIDE || t == FX_SHIFT || t == FX_TAPE;
        if (mem) { if (buf) memset(buf, 0, sizeof(float) * DLEN * 2); else buf = (float*)calloc(DLEN * 2, sizeof(float)); } else { free(buf); buf = 0; }
        type = t; w = 0; ph = 0; rng = 0x7357u; memset(s, 0, sizeof s); memset(f, 0, sizeof f);
    }
    inline float rd(int ch, float d) const { float p = w - d; if (p < 0) p += DLEN; int a = (int)p; float fr = p - a; a &= DLEN - 1; const float* b = buf + ch * DLEN; return b[a] + (b[(a + 1) & (DLEN - 1)] - b[a]) * fr; }
    inline void wr(float l, float r) { buf[w] = l; buf[DLEN + w] = r; w = (w + 1) & (DLEN - 1); }

    void run(const Fx& d, float* L, float* R, int n, double beat, float bps) {
        const float a = d.p[0] / 255.0f, b = d.p[1] / 255.0f, c = d.p[2] / 255.0f, sync = SYNC[syncIdx(d.p[0])], bi = bps * DT;
        if (d.type != type) reset(d.type);
        if (type != FX_NONE && (type == FX_DELAY || type >= FX_REVERB) && !buf && (type == FX_DELAY || type == FX_REVERB || type == FX_CHORUS || type == FX_FLANGER || type == FX_WIDE || type == FX_SHIFT || type == FX_TAPE)) return;
        switch (type) {
        case FX_DRIVE: {
            float pre = 1 + a * a * 45, post = 1 / powf(pre, 0.62f), lk = 1 - expf(-TAU * 700 * exp2f(b * 4.7f) * DT);
            for (int i = 0; i < n; i++) { float l = tanhf(L[i] * pre + 0.12f * a) * post, r = tanhf(R[i] * pre + 0.12f * a) * post; s[0] += (l - s[0]) * lk; s[1] += (r - s[1]) * lk; s[2] += (s[0] - s[2]) * 0.0015f; s[3] += (s[1] - s[3]) * 0.0015f; L[i] += (s[0] - s[2] - L[i]) * c; R[i] += (s[1] - s[3] - R[i]) * c; } } break;
        case FX_CRUSH: {
            float q = exp2f(11 - a * 10.5f), hold = 1 + b * b * 45;
            for (int i = 0; i < n; i++) { s[2] += 1; if (s[2] >= hold) { s[2] -= hold; s[0] = floorf(L[i] * q + 0.5f) / q; s[1] = floorf(R[i] * q + 0.5f) / q; } L[i] += (s[0] - L[i]) * c; R[i] += (s[1] - R[i]) * c; } } break;
        case FX_LP: case FX_HP: {
            s[0] += (a - s[0]) * (s[1] ? 0.35f : 1); s[1] = 1; float fc = 40 * exp2f(s[0] * 8.9f); SvfC k = svfc(fc, b * 0.97f), k2 = svfc(fc, 0.3f);
            for (int i = 0; i < n; i++) { float l = L[i], r = R[i]; f[0].run(l, k); f[1].run(r, k); if (type == FX_LP) { l = f[0].lp; r = f[1].lp; } else { l = f[0].hp(l, k); r = f[1].hp(r, k); } f[2].run(l, k2); f[3].run(r, k2); if (type == FX_LP) { l = f[2].lp; r = f[3].lp; } else { l = f[2].hp(l, k2); r = f[3].hp(r, k2); } l = tanhf(l); r = tanhf(r); L[i] += (l - L[i]) * c; R[i] += (r - R[i]) * c; } } break;
        case FX_WAH: {
            SvfC k = {}; for (int i = 0; i < n; i++) { if ((i & 15) == 0) k = svfc(260 * exp2f(b * 4.2f * (0.5f - 0.5f * cosf(TAU * (float)fmod((beat + i * bi) / sync, 1.0)))), 0.3f + c * 0.62f); f[0].run(L[i], k); f[1].run(R[i], k); L[i] = L[i] * 0.12f + f[0].bp * (0.7f + k.k * 0.6f); R[i] = R[i] * 0.12f + f[1].bp * (0.7f + k.k * 0.6f); } } break;
        case FX_DELAY: {
            float len = sync / bps * SR; while (len > DLEN - 8) len *= 0.5f; if (s[2] == 0) s[2] = len; float fb = b * 0.93f;
            for (int i = 0; i < n; i++) { s[2] += (len - s[2]) * 0.0006f; float l = rd(0, s[2]), r = rd(1, s[2]); s[0] += (l - s[0]) * 0.42f; s[1] += (r - s[1]) * 0.42f; wr((L[i] + R[i]) * 0.6f + s[1] * fb, s[0] * tmax(fb, 0.35f)); L[i] += l * c; R[i] += r * c; } } break;
        case FX_REVERB: {
            static const int CL[8] = { 1214, 1293, 1390, 1476, 1548, 1623, 1695, 1760 }, AL[4] = { 605, 480, 371, 245 }; float fb = 0.70f + 0.285f * a, dm = 0.05f + b * 0.7f;
            for (int i = 0; i < n; i++) {
                float in = (L[i] + R[i]) * 0.018f + 1e-18f, o[2];
                for (int ch = 0; ch < 2; ch++) {
                    float* B = buf + ch * DLEN, y = 0; for (int j = 0; j < 8; j++) { float* q = B + j * 2048; int len = CL[j] + ch * 25, p = w % len; float v = q[p]; float& lp = s[ch * 8 + j]; lp = v * (1 - dm) + lp * dm; q[p] = in + lp * fb; y += v; }
                    for (int j = 0; j < 4; j++) { float* q = B + 16384 + j * 1024; int len = AL[j] + ch * 25, p = w % len; float v = q[p]; q[p] = y + v * 0.5f; y = v - y; } o[ch] = y;
                }
                if (++w >= 1 << 30) w = 0; float dry = 1 - c * 0.55f; L[i] = L[i] * dry + o[0] * c * 3.4f; R[i] = R[i] * dry + o[1] * c * 3.4f;
            } } break;
        case FX_CHORUS: {
            float rate = 0.1f * exp2f(a * 5.6f), dp = b * 0.0065f * SR; for (int i = 0; i < n; i++) { ph += rate * DT; if (ph > 1) ph -= 1; wr(L[i], R[i]); float base = 0.011f * SR, p = (float)ph * TAU; float l = rd(0, base + dp * sinf(p)) + rd(1, base * 1.3f + dp * sinf(p + 2.1f)), r = rd(1, base + dp * sinf(p + PI)) + rd(0, base * 1.3f + dp * sinf(p + 5.2f)); L[i] = L[i] * (1 - c * 0.4f) + l * c * 0.75f; R[i] = R[i] * (1 - c * 0.4f) + r * c * 0.75f; } } break;
        case FX_FLANGER: {
            float rate = 0.05f * exp2f(a * 6), fb = c * 0.9f; for (int i = 0; i < n; i++) { ph += rate * DT; if (ph > 1) ph -= 1; float p = (float)ph * TAU, d0 = 14 + b * 260 * (0.5f + 0.5f * sinf(p)), d1 = 14 + b * 260 * (0.5f + 0.5f * sinf(p + 1.1f)), l = rd(0, d0), r = rd(1, d1); wr(L[i] + tanhf(l * fb), R[i] + tanhf(r * fb)); L[i] = (L[i] + l) * 0.65f; R[i] = (R[i] + r) * 0.65f; } } break;
        case FX_PHASER: {
            float rate = 0.05f * exp2f(a * 6.5f), k[2] = {}; for (int i = 0; i < n; i++) {
                ph += rate * DT; if (ph > 1) ph -= 1; if ((i & 15) == 0) for (int ch = 0; ch < 2; ch++) { float g = tanf(PI * 220 * exp2f(b * 4.6f * (0.5f + 0.5f * sinf((float)ph * TAU + ch * 0.9f))) * DT); k[ch] = (g - 1) / (g + 1); }
                for (int ch = 0; ch < 2; ch++) { float& x = ch ? R[i] : L[i]; float y = x + s[30 + ch] * 0.55f; for (int j = 0; j < 6; j++) { float* z = s + ch * 12 + j * 2; float o = k[ch] * y + z[0] - k[ch] * z[1]; z[0] = y; z[1] = o; y = o; } s[30 + ch] = tanhf(y); x += (y - x * 0.0f) * c * 0.9f; x *= 1 - c * 0.25f; }
            } } break;
        case FX_TREM: for (int i = 0; i < n; i++) { float p = (float)fmod((beat + i * bi) / sync, 1.0); L[i] *= 1 - b * (0.5f - 0.5f * cosf(TAU * p + PI)); R[i] *= 1 - b * (0.5f - 0.5f * cosf(TAU * p + PI + PI * c)); } break;
        case FX_RING: { float fr = 20 * exp2f(a * 7.6f); for (int i = 0; i < n; i++) { s[0] += 3.1f * DT; if (s[0] > 1) s[0] -= 1; ph += fr * (1 + b * 0.6f * sinf(TAU * s[0])) * DT; if (ph > 1) ph -= 1; float m = sinf(TAU * (float)ph) * 1.3f; L[i] += (L[i] * m - L[i]) * c; R[i] += (R[i] * m - R[i]) * c; } } break;
        case FX_GATE: for (int i = 0; i < n; i++) { float on = fmod((beat + i * bi) / sync, 1.0) < 0.05f + b * 0.9f ? 1.0f : 0.0f; if (ph == 0) { s[0] = on; ph = 1; } s[0] += (on - s[0]) * 0.02f; float g = 1 - c + c * s[0]; L[i] *= g; R[i] *= g; } break;
        case FX_PUMP: for (int i = 0; i < n; i++) { float p = (float)fmod((beat + i * bi) / sync, 1.0), g = 1 - b * powf(1 - p, 1 + c * 6); if (ph == 0) { s[0] = g; ph = 1; } s[0] += (g - s[0]) * 0.012f; L[i] *= s[0]; R[i] *= s[0]; } break;
        case FX_COMP: {
            float th = 0.5f * exp2f(-a * 5), rel = ek_(0.02f * exp2f(b * 5)), mk = powf(0.5f / th, 0.55f) * exp2f((c - 0.5f) * 3); for (int i = 0; i < n; i++) { float x = tmax(fabsf(L[i]), fabsf(R[i])); s[0] += (x - s[0]) * (x > s[0] ? 0.02f : rel); float g = s[0] > th ? powf(th / s[0], 0.8f) : 1; g *= mk; L[i] = tanhf(L[i] * g); R[i] = tanhf(R[i] * g); } } break;
        case FX_WIDE: { float dl = 1 + b * b * 0.024f * SR, wd = a * 2; for (int i = 0; i < n; i++) { wr(L[i], R[i]); float l = L[i], r = b > 0.01f ? rd(1, dl) : R[i], m = (l + r) * 0.5f, sd = (l - r) * 0.5f * wd; L[i] = m + sd; R[i] = m - sd; } } break;
        case FX_SHIFT: {
            float semi = floorf(a * 24 + 0.5f) - 12, ratio = exp2f(semi / 12), win = 900 + b * 4200; for (int i = 0; i < n; i++) { wr(L[i], R[i]); ph += (1 - ratio) / win; ph -= floor(ph); float p = (float)ph, p2 = fract(p + 0.5f), g = sinf(PI * p), g2 = sinf(PI * p2); g *= g; g2 *= g2; L[i] = L[i] * (1 - c) + (rd(0, 2 + p * win) * g + rd(0, 2 + p2 * win) * g2) * c; R[i] = R[i] * (1 - c) + (rd(1, 2 + p * win) * g + rd(1, 2 + p2 * win) * g2) * c; } } break;
        case FX_TAPE: {
            float lk = 1 - expf(-TAU * 16000 * exp2f(-b * 3.2f) * DT), dr = 1 + c * 5, po = 1 / powf(dr, 0.6f); for (int i = 0; i < n; i++) {
                ph += 0.6 * DT; if (ph > 1) ph -= 1; s[4] += 6.7f * DT; if (s[4] > 1) s[4] -= 1; wr(L[i], R[i]); float d = 500 + a * (260 * sinf(TAU * (float)ph) + 26 * sinf(TAU * s[4])), l = tanhf(rd(0, d) * dr) * po, r = tanhf(rd(1, d) * dr) * po;
                s[0] += (l - s[0]) * lk; s[1] += (r - s[1]) * lk; s[2] += ((rnd01(rng) * 2 - 1) - s[2]) * 0.3f; float h = s[2] * b * b * 0.012f * tmin(1.0f, s[5] * 60); s[5] += (tmax(fabsf(l), fabsf(r)) - s[5]) * 0.0003f; L[i] = s[0] + h; R[i] = s[1] + h; } } break;
        }
    }
    static float ek_(float sec) { return 1 - expf(-DT / sec); }
};

// effects that add something to the sound instead of changing it. Their own LP and HP work on what they add and leave the rest alone
static inline bool fxAdds(int t) { return t == FX_DELAY || t == FX_REVERB || t == FX_CHORUS; }
struct Chain {
    FxInst f[NFX]; FiltPair sf[NFX], end; int quiet;                  // a filter pair per slot, and the main one after all of them
    void init() { memset(this, 0, sizeof *this); quiet = 1 << 30; }
    void release() { for (int i = 0; i < NFX; i++) { free(f[i].buf); f[i].buf = 0; f[i].type = FX_NONE; sf[i].release(); } end.release(); }
    void restart(const Fx* d) { for (int i = 0; i < NFX; i++) { f[i].reset(d[i].type); sf[i].fresh(); } end.fresh(); quiet = 0; }
    // returns false when there's nothing to hear, so idle circles cost nothing
    bool run(const Fx* d, const Filt& flt, float* L, float* R, int n, double beat, float bps, bool fed) {
        if (fed) quiet = 0; else if (quiet > SR * 3) return false;
        for (int i = 0; i < NFX; i++) {
            if (!d[i].type) { if (f[i].type) f[i].run(d[i], L, R, n, beat, bps); sf[i].fresh(); continue; }
            if (!sf[i].busy(d[i].flt)) { f[i].run(d[i], L, R, n, beat, bps); sf[i].lp.used = sf[i].hp.used = true; continue; }
            const bool add = fxAdds(d[i].type); float dl[BL], dr[BL]; if (add) { memcpy(dl, L, n * sizeof(float)); memcpy(dr, R, n * sizeof(float)); } f[i].run(d[i], L, R, n, beat, bps);
            if (add) for (int k = 0; k < n; k++) { L[k] -= dl[k]; R[k] -= dr[k]; } sf[i].run(d[i].flt, L, R, n); if (add) for (int k = 0; k < n; k++) { L[k] += dl[k]; R[k] += dr[k]; }
        }
        end.run(flt, L, R, n);
        float pk = 0; for (int i = 0; i < n; i++) pk += fabsf(L[i]) + fabsf(R[i]);
        if (!(pk < 1e4f)) { for (int i = 0; i < NFX; i++) { f[i].reset(f[i].type); sf[i].wipe(); } end.wipe(); memset(L, 0, n * sizeof(float)); memset(R, 0, n * sizeof(float)); }
        if (!fed && pk < 2e-4f * n) quiet += n; else quiet = 0;
        return true;
    }
};

// folds the lows to the middle: what differs between left and right goes through a 48 dB highpass, what they share isn't touched
struct LowMono {
    Svf f[4];
    void run(float* L, float* R, int n) {
        static const SvfC k[4] = { svfc(590, 0.0198f), svfc(590, 0.1738f), svfc(590, 0.458f), svfc(590, 0.8298f) };
        for (int i = 0; i < n; i++) { float m = (L[i] + R[i]) * 0.5f, s = (L[i] - R[i]) * 0.5f; for (int j = 0; j < 4; j++) { f[j].run(s, k[j]); s = f[j].hp(s, k[j]); } L[i] = m + s; R[i] = m - s; }
    }
};
