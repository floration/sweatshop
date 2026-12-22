// leads.h - one solo instrument per level, each modelled from scratch and each written for in its own way.
// Everything here is maths: sines, saws, filtered noise and one plucked-string loop. No recordings.
#pragma once
#include "base.h"

enum LeadId { L_EPIANO, L_ACCORDION, L_FLUTE, L_PIPES, L_ACID, L_HORN, L_HARP, L_ORGAN, L_HOOVER, L_CHOIR, L_COUNT };

struct LeadNote {
    bool on, chord, slide;
    signed char deg;
    unsigned char len;
    float vel;
}; // deg: scale steps above the current chord's root

struct Leads {
    static const int SR = 44100, NV = 18, KS = 1400;
    LeadNote pat[64]; // a four-bar phrase
    struct Voice {
        bool on;
        float f, to, vel, pan;
        int age, gate;
        float p[6], a, b, c, d;
        int len, at;
    } v[NV];
    float ks[NV][KS];
    int next;
    u32 r;
    float lfo;
    float rn() { return rnd01(r); }
    float nz() { return rnd01(r) * 2 - 1; }
    void silence() {
        memset((void*)v, 0, sizeof v);
        memset(ks, 0, sizeof ks);
        memset(fm, 0, sizeof fm);
        next = 0;
        lfo = 0;
        r = 12345;
    }

    // ---------------------------------------------------------------- writing
    void put(int at, int deg, int len, float vel, bool chord = false, bool slide = false) {
        if (at < 0 || at > 63) return;
        LeadNote& n = pat[at];
        n.on = true;
        n.deg = (signed char)deg;
        n.len = (unsigned char)len;
        n.vel = vel;
        n.chord = chord;
        n.slide = slide;
    }
    int walk(int d, int lo, int hi, bool strong) {
        int s = (int)(rnd32(r) % 5) - 2;
        d += s ? s : 1;
        if (strong && (d & 1)) d += rn() < .5f ? 1 : -1;
        while (d < lo) d += 2;
        while (d > hi) d -= 2;
        return d;
    }
    void write(int id, u32 seed) {
        r = seed * 747796405u ^ 0x51ed270bu;
        if (!r) r = 9;
        for (int i = 0; i < 4; i++) rnd32(r);
        memset((void*)pat, 0, sizeof pat);
        if (id == L_EPIANO) { // lazy off-beat chords, with a little answer in the right hand
            static const int C[3][6] = { { 0, 6, 11, 16, 23, 27 }, { 0, 3, 10, 16, 22, 26 }, { 2, 8, 11, 18, 22, 28 } };
            const int* c = C[rnd32(r) % 3];
            for (int h = 0; h < 2; h++) {
                for (int i = 0; i < 6; i++) put(h * 32 + c[i], 0, i % 3 == 0 ? 5 : 2, .55f + .3f * (i % 3 == 0), true);
                int d = 7 + 2 * (rnd32(r) % 3);
                for (int s = 12; s < 32; s += 16)
                    for (int k = 0; k < 4; k++)
                        if (!pat[h * 32 + s + k].on && rn() < .75f) {
                            d = walk(d, 6, 13, k == 0);
                            put(h * 32 + s + k, d, 2, .7f);
                        }
            }
        } else if (id == L_ACCORDION) { // three-three-two, mostly by step, in thirds
            int d = 4;
            static const int T[6] = { 3, 3, 2, 3, 3, 2 };
            for (int h = 0; h < 2; h++) {
                int s = 0;
                for (int i = 0; s < 30; i++) {
                    int l = T[i % 6];
                    if (rn() < .16f && i) {
                        s += l;
                        continue;
                    }
                    if (l == 3 && rn() < .30f) {
                        put(h * 32 + s, d, 1, .8f);
                        d = walk(d, 2, 10, false);
                        put(h * 32 + s + 1, d, 2, .75f);
                    } else
                        put(h * 32 + s, d, l, .85f);
                    s += l;
                    d = walk(d, 2, 10, (s & 7) == 0);
                }
            }
            put(56, 4, 7, .9f);
        } else if (id == L_FLUTE) { // long breaths, small turns, plenty of silence
            int d = 4 + 2 * (rnd32(r) % 2), s = 0;
            while (s < 60) {
                int l = rn() < .45f ? 8 : rn() < .6f ? 6 : 4;
                if (rn() < .28f) {
                    put(s, d + 1, 1, .6f);
                    put(s + 1, d, l - 1, .85f, false, true);
                } else
                    put(s, d, l, .85f, false, rn() < .5f);
                s += l;
                if (rn() < .30f) s += 4;
                d = walk(d, 1, 10, (s & 7) == 0);
            }
        } else if (id == L_PIPES) { // somebody hitting the plant with a hammer, in time
            static const int P[3][3] = { { 0, 4, 7 }, { 0, 2, 7 }, { 0, 4, 9 } };
            const int* q = P[rnd32(r) % 3];
            static const int H[3][7] = { { 0, 3, 6, 8, 11, 14, 15 }, { 0, 3, 6, 10, 12, 13, 14 }, { 2, 3, 6, 8, 11, 12, 14 } };
            const int* h = H[rnd32(r) % 3];
            for (int b = 0; b < 4; b++)
                for (int i = 0; i < 7; i++)
                    if (i == 0 || rn() < .85f) put(b * 16 + h[i], q[(i + (b == 3 ? i : 0)) % 3], 2, i % 3 == 0 ? 1.0f : .55f);
        } else if (id == L_ACID) { // one bar of sixteenths, round and round, with slides and accents
            static const int D[8] = { 0, 0, 0, 7, 2, 4, 7, 6 };
            int dg[16], on[16];
            float ve[16];
            bool sl[16];
            for (int s = 0; s < 16; s++) {
                dg[s] = D[rnd32(r) % 8];
                on[s] = s == 0 || rn() < .76f;
                ve[s] = rn() < .32f ? 1.0f : .55f;
                sl[s] = rn() < .28f;
            }
            for (int b = 0; b < 4; b++)
                for (int s = 0; s < 16; s++)
                    if (on[s])
                        put(b * 16 + s, b == 3 && s > 11 ? dg[s] + 7 : dg[s], sl[(s + 1) & 15] ? 2 : 1, ve[s], false, sl[s]);
        } else if (id == L_HORN) { // a call, and the same call again from further off
            int a = rn() < .5f ? 4 : 3, b = rn() < .5f ? 2 : 5;
            put(0, 0, 10, 1, false);
            put(10, a, 5, .9f, false, true);
            put(16, b, 13, 1, false, true);
            put(32, 0, 6, .9f);
            put(38, a, 8, .95f, false, true);
            put(48, 7, 4, .9f);
            put(52, a, 11, 1, false, true);
        } else if (id == L_HARP) { // broken chords, up like water and down like rain
            static const int A[8] = { 0, 2, 4, 7, 9, 11, 14, 16 };
            int sh = rnd32(r) % 3;
            for (int b = 0; b < 4; b++)
                for (int s = 0; s < 16; s++) {
                    if (s > 11 && b % 2 == 1 && rn() < .5f) continue;
                    int i = sh == 0 ? (s < 8 ? s : 15 - s) : sh == 1 ? (s * 3) % 8 : (s & 7) ^ (s & 8 ? 7 : 0);
                    if (rn() < .10f) continue;
                    put(b * 16 + s, A[i], 4, .5f + .35f * ((s & 3) == 0) + .1f * rn());
                }
        } else if (id == L_ORGAN) { // held chords under a figure that keeps coming back to the same note
            int up = rnd32(r) % 2;
            for (int b = 0; b < 4; b++) {
                put(b * 16, 0, b % 2 ? 15 : 15, .8f, true);
                int d = up ? 2 : 9;
                for (int s = 2; s < 16; s++) {
                    if (b == 3 && s > 11) break;
                    if (s & 1)
                        put(b * 16 + s, 7, 1, .6f);
                    else {
                        put(b * 16 + s, d, 1, .8f);
                        d += up ? 1 : -1;
                        if (d == 7) d += up ? 1 : -1;
                    }
                }
            }
        } else if (id == L_CHOIR) { // long held chords, and one voice above them that moves only when it has to
            for (int b = 0; b < 2; b++) put(b * 32, 0, 30, .75f, true);
            int d = 7 + 2 * (rnd32(r) % 2);
            for (int s = 0; s < 64; s += 8) {
                if (rn() < .2f) continue;
                put(s + 2, d, rn() < .5f ? 12 : 6, .8f, false, true);
                d = walk(d, 5, 11, (s & 31) == 0);
            }
        } else { // hoover: few notes, all of them rude
            static const int H[3][6] = { { 0, 3, 6, 12, 16, 22 }, { 0, 4, 10, 12, 19, 22 }, { 0, 6, 8, 14, 16, 26 } };
            const int* h = H[rnd32(r) % 3];
            static const int D[6] = { 0, 0, 2, -1, 0, 3 };
            for (int k = 0; k < 2; k++)
                for (int i = 0; i < 6; i++)
                    put(k * 32 + h[i], D[(i + k * (rnd32(r) % 2) * 2) % 6], i == 5 ? 5 : 3, i == 0 || i == 5 ? 1.0f : .8f, false,
                        i == 3);
        }
    }

    // ---------------------------------------------------------------- playing
    static bool mono(int id) { return id == L_FLUTE || id == L_ACID || id == L_HORN || id == L_HOOVER; }
    // three vowel resonances per voice, "ah" drifting to "oh" as the note holds
    struct Formant {
        float lo, bp;
    };
    Formant fm[NV][3];
    void play(int id, float f, float vel, int gate, bool slide, float pan) {
        if (mono(id)) {
            Voice& q = v[0];
            if (q.on && slide && q.age < q.gate + 2500) {
                q.to = f;
                q.gate = q.age + gate;
                q.vel = vel;
                if (id == L_ACID) q.d = tmax(q.d, .55f * vel);
                return;
            }
            float keep[6], a = q.a, b = q.b, c = q.c;
            memcpy(keep, q.p, sizeof keep);
            bool was = q.on;
            memset((void*)&q, 0, sizeof q);
            if (was) {
                memcpy(q.p, keep, sizeof keep);
                q.a = a;
                q.b = b;
                q.c = c;
            }
            q.on = true;
            q.f = q.to = f;
            q.vel = vel;
            q.gate = gate;
            q.d = 1;
            return;
        }
        int k = next;
        for (int i = 0; i < NV; i++)
            if (!v[(next + i) % NV].on) {
                k = (next + i) % NV;
                break;
            }
        next = (k + 1) % NV;
        Voice& q = v[k];
        memset((void*)&q, 0, sizeof q);
        memset(fm[k], 0, sizeof fm[k]);
        q.on = true;
        q.f = q.to = f;
        q.vel = vel;
        q.gate = gate;
        q.pan = pan;
        for (int i = 0; i < 6; i++) q.p[i] = rn();
        if (id == L_HARP) {
            q.len = (int)clampf(SR / f + .48f, 8, KS - 2);
            q.c = f * (q.len - .48f) / SR;
            float lp = 0, dc = 0;
            for (int i = 0; i < q.len; i++) {
                lp += (nz() - lp) * (.25f + .5f * vel);
                ks[k][i] = lp;
                dc += lp;
            }
            dc /= q.len;
            for (int i = 0; i < q.len; i++) ks[k][i] -= dc;
        }
    }
    static float saw(float p, float dt) {
        float x = 2 * p - 1;
        if (p < dt) {
            float t = p / dt;
            x -= t + t - t * t - 1;
        } else if (p > 1 - dt) {
            float t = (p - 1) / dt;
            x -= t * t + t + t + 1;
        }
        return x;
    } // band-limited at the corner
    static float adv(float& p, float f) {
        p += f / SR;
        p -= floorf(p);
        return p;
    }
    static float S(float p) {
        p -= floorf(p + .5f);
        float y = p * (8 - 16 * fabsf(p));
        return y + .225f * (y * fabsf(y) - y);
    } // a sine, near enough, for a fraction of the price

    void render(int id, float threat, float& L, float& R) {
        L = R = 0;
        lfo += 1.0f / SR;
        for (int k = 0; k < NV; k++) {
            Voice& q = v[k];
            if (!q.on) continue;
            float t = q.age / (float)SR, g = q.gate / (float)SR, off = tmax(0.0f, t - g), x = 0, pan = q.pan;
            q.age++;
            switch (id) {
            case L_EPIANO: {
                float b = adv(q.p[0], q.f), n = adv(q.p[1], tmin(q.f * 14, 15000.0f)),
                      e = tmin(1.0f, t * 350) * expf(-t * 1.7f) * expf(-off * 12);
                x = S(b + (.17f + .16f * q.vel) * expf(-t * 4) * S(b)) + .16f * q.vel * S(n) * expf(-t * 20);
                x *= e * q.vel;
                pan = .55f * sinf(lfo * 2 * PI * 4.7f);
                if (e < .0006f && t > .05f) q.on = false;
                break;
            }
            case L_ACCORDION: {
                float e = tmin(1.0f, t * 26) * expf(-off * 22), o = 0;
                static const float D[3] = { .9955f, 1, 1.0060f };
                for (int i = 0; i < 3; i++) {
                    float f = q.f * D[i], d = f / SR, p = adv(q.p[i], f), w = p + .32f;
                    w -= floorf(w);
                    o += saw(p, d) - saw(w, d);
                }
                float lo = adv(q.p[3], q.f * .5f), w = lo + .4f;
                w -= floorf(w);
                o += .7f * (saw(lo, q.f * .5f / SR) - saw(w, q.f * .5f / SR));
                q.a += (o - q.a) * .30f;
                q.b += (q.a - q.b) * .02f;
                x = (q.a - q.b) * .30f * e * q.vel * (1 + .13f * sinf(lfo * 2 * PI * 5.3f));
                if (off > .3f) q.on = false;
                break;
            }
            case L_FLUTE: {
                q.f += (q.to - q.f) * .0016f;
                float f = q.f * (1 + .0065f * smooth(.18f, .55f, t) * sinf(lfo * 2 * PI * 5.1f)), p = adv(q.p[0], f);
                q.c += ((off > 0 ? 0.0f : 1.0f) - q.c) * (off > 0 ? .0004f : .0005f);
                float n = nz(), w = 2 * sinf(PI * tmin(f * 2, 7000.0f) / SR);
                q.a += w * q.b;
                q.b += w * (n - q.a - q.b * .35f);
                float br = q.b * (.075f + .30f * expf(-t * 26));
                x = (S(p) + .30f * S(p * 2) + .09f * S(p * 3) + br) * q.c * q.vel * (1 + .10f * sinf(lfo * 2 * PI * 5.1f + 1));
                if (off > .6f) q.on = false;
                break;
            }
            case L_PIPES: {
                static const float M[4] = { 1, 2.756f, 5.404f, 8.933f }, A[4] = { .8f, .62f, .42f, .22f },
                                   K[4] = { 4.5f, 7, 12, 24 };
                for (int i = 0; i < 4; i++) {
                    float f = q.f * M[i];
                    if (f < 15000) x += S(adv(q.p[i], f)) * A[i] * expf(-t * K[i]);
                }
                x += .35f * S(adv(q.p[4], q.f * 1.007f)) * expf(-t * 5);
                q.a += (nz() - q.a) * .5f;
                x += q.a * expf(-t * 170) * 1.1f;
                x *= q.vel * tmin(1.0f, t * 3000) * tmin(1.0f, (1.3f - t) * 5);
                if (t >= 1.3f) q.on = false;
                break;
            }
            case L_ACID: {
                q.f += (q.to - q.f) * .0022f;
                float o = saw(adv(q.p[0], q.f), q.f / SR);
                q.d *= .99978f;
                q.c += ((off > 0 ? 0.0f : 1.0f) - q.c) * (off > 0 ? .004f : .02f);
                float ac = smooth(.6f, 1, q.vel),
                      cut = (210 + 520 * threat + 260 * (1 + sinf(lfo * .55f))) * powf(2, q.d * (2.0f + 1.5f * ac)),
                      w = 2 * sinf(PI * tmin(cut, 6500.0f) / SR), res = .16f - .05f * ac;
                for (int i = 0; i < 2; i++) {
                    q.a += w * .5f * q.b;
                    q.b += w * .5f * (o - q.a - q.b * res);
                    q.b = clampf(q.b, -4, 4);
                }
                x = tanhf(q.a * 1.7f) * q.c * (.6f + .4f * ac);
                if (off > .25f) q.on = false;
                break;
            }
            case L_HORN: {
                q.f += (q.to - q.f) * .0007f;
                float f = q.f * (1 - .07f * expf(-t * 13)) * (1 + .004f * sinf(lfo * 2 * PI * 4.4f) * smooth(.3f, .8f, t));
                q.c += ((off > 0 ? 0.0f : 1.0f) - q.c) * (off > 0 ? .00028f : .00030f);
                float o = saw(adv(q.p[0], f), f / SR) + saw(adv(q.p[1], f * 1.005f), f * 1.005f / SR) +
                          .6f * saw(adv(q.p[2], f * 1.4983f), f * 1.4983f / SR),
                      w = clampf(2 * PI * f * (1.0f + 6.5f * q.c * q.c * q.vel) / SR, 0, .7f);
                q.a += (o - q.a) * w;
                q.b += (q.a - q.b) * w;
                x = tanhf(q.b * 1.1f) * q.c * (1 + .12f * sinf(lfo * 2 * PI * 23));
                if (off > .8f) q.on = false;
                break;
            }
            case L_HARP: {
                float* s = ks[k];
                q.d += q.c;
                while (q.d >= 1) {
                    q.d -= 1;
                    int n = (q.at + 1) % q.len;
                    float y = s[q.at];
                    s[q.at] = (y * .52f + s[n] * .48f) * .9975f;
                    q.at = n;
                    q.a = q.b;
                    q.b = y;
                }
                x = (q.a + (q.b - q.a) * q.d) * 2.4f * q.vel * expf(-off * 2.2f) * tmin(1.0f, (1.5f - t) * 4);
                if (t >= 1.5f) q.on = false;
                break;
            } // the string runs slightly slow or fast so whole-sample loops still land in tune
            case L_ORGAN: {
                static const float M[6] = { .5f, 1, 1.5f, 2, 3, 4 }, A[6] = { .55f, 1, .30f, .70f, .34f, .40f };
                float e = tmin(1.0f, t * 70) * expf(-off * 16), tr = 1 + .0016f * sinf(lfo * 2 * PI * 5.8f);
                for (int i = 0; i < 6; i++) x += S(adv(q.p[i], q.f * M[i] * tr)) * A[i];
                x += .16f * S(q.p[1] * 6);
                q.a += (nz() - q.a) * .4f;
                x += q.a * .5f * expf(-t * 45);
                x *= .42f * e * q.vel;
                if (off > .45f) q.on = false;
                break;
            }
            case L_CHOIR: {
                q.f += (q.to - q.f) * .0015f;
                float e = smooth(0, .35f, t) * expf(-off * 5),
                      vib = 1 + .006f * sinf(lfo * 2 * PI * (5.2f + q.p[5]) + q.p[4] * 6) * smooth(.2f, .8f, t), src = 0;
                for (int i = 0; i < 3; i++) {
                    float f = q.f * vib * (1 + (i - 1) * .004f);
                    src += saw(adv(q.p[i], f), f / SR);
                }
                float vow = smooth(0, 3, t);
                static const float F1[2] = { 730, 520 }, F2[2] = { 1090, 880 }, F3[2] = { 2440, 2300 };
                float fr[3] = { lerpf(F1[0], F1[1], vow), lerpf(F2[0], F2[1], vow), lerpf(F3[0], F3[1], vow) },
                      gn[3] = { 1, .55f, .22f };
                for (int i = 0; i < 3; i++) {
                    Formant& z = fm[k][i];
                    float w = 2 * sinf(PI * fr[i] / SR);
                    z.lo += w * z.bp;
                    z.bp += w * (src - z.lo - z.bp * .12f);
                    z.bp = clampf(z.bp, -30, 30);
                    x += z.bp * gn[i];
                }
                x *= .085f * e * q.vel;
                if (off > .25f) q.on = false;
                break;
            }
            default: {
                q.f += (q.to - q.f) * .0012f;
                q.c += ((off > 0 ? 0.0f : 1.0f) - q.c) * (off > 0 ? .0006f : .008f);
                float f = q.f * (1 - .40f * expf(-t * 20)) * (off > 0 ? expf(-off * 3.5f) : 1), e = q.c,
                      pw = .5f + .32f * sinf(lfo * 2 * PI * 3.1f), l = 0, rr = 0;
                float p = adv(q.p[0], f), w = p + pw;
                w -= floorf(w);
                float mid = saw(p, f / SR) - saw(w, f / SR) + .9f * saw(adv(q.p[1], f * .5f), f * .5f / SR);
                l = mid + saw(adv(q.p[2], f * 1.013f), f * 1.013f / SR);
                rr = mid + saw(adv(q.p[3], f * .987f), f * .987f / SR);
                q.a += (l - q.a) * .34f;
                q.b += (rr - q.b) * .34f;
                L += tanhf(q.a * .6f) * e * q.vel;
                R += tanhf(q.b * .6f) * e * q.vel;
                if (off > .5f) q.on = false;
                continue;
            }
            }
            L += x * (1 - .7f * pan);
            R += x * (1 + .7f * pan);
        }
    }
};
