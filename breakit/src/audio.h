// audio.h - nothing is recorded. Every knock is a bank of ringing modes whose pitches come from the material's sound speed and the
// size of the piece, struck by a contact pulse whose length depends on how hard the hit was. Breaking adds a shower of tiny cracks.
// The mixer places each sound: distance, air, arrival time, ear-to-ear delay, and the echo off the building behind the lot.
#pragma once
#include "poly.h"
#include <windows.h>
#include <mmsystem.h>

struct Audio {
    static const int RATE = 48000, N = 480, BUFS = 5, MODES = 12, MAXV = 110, MAXN = 40;
    struct Voice {   // struck modes + cracks
        bool on; int n, delay, age, life; float a1[MODES], a2[MODES], g[MODES], y1[MODES], y2[MODES]; float pulse, plen, noise, ndec, nlp, nz, nhp, nh; float rate, rdec, ramp; float l, r, lp, zl, zr; int itd; float hist[64]; int hp; float loud; float drive;
    };
    struct Noise { bool on; int delay, age, life; float amp, atk, dec, f0, f1, q, z1, z2, l, r, lp, zl, boom, bph, bf0, bf1, bdec; };
    Voice v[MAXV]; Noise nv[MAXN]; std::mutex mx; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false, live = false; volatile float volume = .8f; u32 seed = 77; float mixMs = 0, peak = 0;
    vec3 ear, right, fwd; float wallD = 20;
    // continuous things, set by the game every frame
    volatile float sawTone = 2900;   // what the blade sings at: a disc screams, a chain growls
    volatile float grindRpm = 0, grindVol = 0, grindLoad = 0; float s_gr = 0, s_gv = 0, s_gl = 0, gp[4] = {}, gz[4] = {};   // the shredder
    volatile float sawRpm = 0, sawLoad = 0, tankRpm = 0, tankSpeed = 0, turret = 0, wind = .5f, indoor = 0, horn = 0; float hph[3] = {}, hz_ = 0, hg = 0; float s_saw = 0, s_load = 0, s_tank = 0, s_trk = 0, s_tur = 0, ph[12] = {}, fz[24] = {}; int bird = 48000, birdN = 0; float birdF = 0, birdT = 0, birdP = 0;
    std::vector<float> echo, dl[4]; int ep = 0, dp[4] = {}; float dz[4] = {}, ez = 0, hpz[2] = {}, hpx[2] = {}, lim = 1;

    float w() { return (rndu(seed) >> 8) * (2.f / 16777216.f) - 1; }
    float u(float a = 0, float b = 1) { return a + (b - a) * ((rndu(seed) >> 8) * (1.f / 16777216.f)); }
    void place(vec3 p, float ref, float& l, float& r, float& lp, int& delay, int& itd, float& d) {
        vec3 t = p - ear; d = len(t); float g = ref / (ref + d), pan = d > .05f ? clampf(dot(t, right) / d, -1, 1) * smooth(.1f, .8f, d) : 0; l = g * sqrtf(.5f - .42f * pan); r = g * sqrtf(.5f + .42f * pan); lp = clampf(1.05f - d * .013f, .12f, 1); if (d > .05f && dot(t, fwd) / d < -.2f) lp *= .72f; delay = (int)(d / 343 * RATE); itd = (int)(pan * 30);
    }
    Voice* grab(float loud) { Voice* b = 0; for (Voice& x : v) if (!x.on) { b = &x; break; } if (!b) { float q = loud; for (Voice& x : v) { float k = x.loud * expf(-(float)x.age / tmax(1, x.life) * 3); if (k < q) { q = k; b = &x; } } } if (b) { memset(b, 0, sizeof *b); b->on = true; b->loud = loud; } return b; }
    void mode(Voice& x, float f, float damp, float g) { if (x.n >= MODES || f > 19000 || f < 25) return; float tau = 1 / (PI * f * damp + 1.5f), r = expf(-1 / (tau * RATE)), w0 = TAU * f / RATE; int i = x.n++; x.a1[i] = 2 * r * cosf(w0); x.a2[i] = -r * r; x.g[i] = g * sinf(w0); x.life = tmax(x.life, (int)(tau * 7 * RATE)); }
    static float baseF(int m, float L) {
        switch (m) { case M_GLASS: case M_LIGHT: return 640 / (L + .075f); case M_CRT: return 420 / (L + .09f); case M_CERAMIC: return 470 / (L + .085f); case M_TERRA: return 230 / (L + .08f); case M_WOOD: case M_FLOOR: case M_SIDING: return 135 / (L + .13f); case M_LACQUER: return 125 / (L + .14f); case M_PLASTIC: case M_PCB: return 165 / (L + .13f); case M_MELON: return 60 / (L + .28f); case M_FRUIT: return 75 / (L + .22f); case M_IRON: return 380 / (L + .22f); case M_PAINT: return 190 / (L + .35f); case M_STEEL: return 430 / (L + .20f); case M_ALU: return 420 / (L + .13f); case M_BRICK: return 330 / (L + .16f); case M_CONCRETE: case M_ASPHALT: case M_BLOCK: return 230 / (L + .20f); case M_PLASTER: return 120 / (L + .25f); case M_SHINGLE: return 90 / (L + .2f); default: return 55 / (L + .3f); }
    }
    static float loudness(float E) { return .17f * powf(tmax(E, 1e-7f), .27f); }

    // One body knocking on something. E in joules, L its radius in metres, M mass of the other thing.
    void knock(int m, vec3 p, float E, float L, float bright = 1) {
        float amp = loudness(E); if (m == M_FABRIC || m == M_SOIL || m == M_LEAF || m == M_PAPER || m == M_GRASS) amp *= .45f; if (m == M_ASPHALT) amp *= .5f; std::lock_guard<std::mutex> g(mx); float l, r, lp, d; int de, itd; place(p, 2.2f, l, r, lp, de, itd, d); Voice* x = grab(amp * (l + r)); if (!x) return; x->l = l; x->r = r; x->lp = lp; x->delay = de; x->itd = itd;
        static const float RT[10] = { 1, 1.58f, 2.24f, 2.92f, 3.55f, 4.38f, 5.30f, 6.45f, 7.90f, 9.40f }; float f = baseF(m, L) * u(.88f, 1.14f), damp = MT[m].damp * u(.8f, 1.25f); bool hard = m == M_GLASS || m == M_CERAMIC || m == M_STEEL || m == M_ALU || m == M_IRON || m == M_CRT || m == M_LIGHT; int n = hard ? 10 : 7;
        float hit = clampf(.35f + .22f * log10f(tmax(E, 1e-5f) * 1e4f), .3f, 1.6f) * bright; for (int i = 0; i < n; i++) { float fi = f * RT[i] * u(.95f, 1.05f), roll = expf(-fi / (5200 * hit + 900)); mode(*x, fi, damp * (1 + .06f * i), amp * u(.35f, 1) * roll * (hard ? .55f : .85f)); }
        x->pulse = 1; x->plen = (hard ? .00012f : m == M_RUBBER || m == M_FABRIC ? .004f : .0006f) / hit * RATE; x->noise = amp * (hard ? .35f : .55f); x->ndec = expf(-1 / ((hard ? .0016f : .006f) * RATE)); x->nlp = hard ? .75f : clampf(.10f + .16f * hit, .05f, .5f); x->life = tmax(x->life, 2400);
        if (m == M_PAINT || m == M_STEEL) x->drive = clampf(amp * 1.4f, 0, 1.2f);
    }
    // Something giving way: an initial snap, then a run of small cracks that thins out.
    void crack(int m, vec3 p, float E, float size) {
        float amp = clampf(.30f * powf(tmax(E, .5f), .17f), .2f, 1.7f), sz = clampf(size, .02f, 2.5f); struct P { float lo, hi, damp, rate, tail, noise, nlp, nhp, ntau, thump, tf; int n; }; P q;
        switch (m) {
        case M_GLASS: case M_LIGHT: case M_PAPER: q = { 1900, 12500, .0013f, 1500, .07f + .16f * sz, .95f, .95f, .55f, .016f, .10f + .30f * sz, 210, 12 }; break; case M_CRT: q = { 1300, 9000, .0016f, 1100, .20f, 1.1f, .8f, .25f, .035f, 1.3f, 74, 12 }; break; case M_CERAMIC: q = { 1100, 8000, .0040f, 800, .06f + .10f * sz, .8f, .8f, .35f, .014f, .30f, 260, 11 }; break; case M_TERRA: q = { 480, 4200, .013f, 650, .07f, .9f, .5f, .15f, .02f, .5f, 170, 10 }; break;
        case M_WOOD: case M_FLOOR: case M_SIDING: case M_LACQUER: q = { 260, 3600, .020f, 230, .075f + .05f * sz, .85f, .42f, .10f, .014f, .6f, 135, 11 }; break; case M_PLASTIC: case M_PCB: q = { 500, 5200, .035f, 260, .06f, .8f, .6f, .22f, .010f, .35f, 190, 9 }; break;
        case M_MELON: q = { 130, 1500, .16f, 520, .05f, 1.2f, .30f, .02f, .035f, 1.5f, 105, 7 }; break; case M_FRUIT: q = { 220, 2800, .13f, 620, .045f, 1.1f, .42f, .06f, .024f, .8f, 150, 7 }; break; case M_IRON: q = { 520, 6800, .0045f, 160, .05f, .9f, .6f, .12f, .012f, 1.1f, 120, 12 }; break;
        case M_BRICK: q = { 420, 3400, .030f, 900, .10f, 1.0f, .30f, .06f, .035f, .9f, 92, 9 }; break; case M_CONCRETE: q = { 240, 2600, .032f, 900, .14f, 1.1f, .22f, .03f, .05f, 1.2f, 66, 9 }; break; default: q = { 200, 2000, .06f, 420, .09f, .8f, .18f, .03f, .045f, .8f, 95, 8 }; break; }
        std::lock_guard<std::mutex> g(mx); float l, r, lp, d; int de, itd; place(p, 3.2f, l, r, lp, de, itd, d); int layers = E > 400 ? 3 : 2; for (int k = 0; k < layers; k++) {
            Voice* x = grab(amp * 2); if (!x) return; x->l = l; x->r = r; x->lp = lp; x->delay = de + (int)(k * u(60, 700)); x->itd = itd; float k2 = powf(clampf(.22f / (sz + .08f), .35f, 1.5f), .5f); for (int i = 0; i < q.n; i++) { float t = (i + u()) / q.n, f = q.lo * powf(q.hi / q.lo, t) * k2; mode(*x, f, q.damp * u(.7f, 1.4f), amp * u(.3f, 1) * .30f * (1 - .45f * t)); }
            x->pulse = k ? .4f : 1; x->plen = 3; x->noise = k ? 0 : amp * q.noise * .7f; x->ndec = expf(-1 / (q.ntau * RATE)); x->nlp = q.nlp; x->nhp = q.nhp; x->rate = q.rate / RATE * (k ? .6f : 1); x->rdec = expf(-1 / (q.tail * (1 + k * .8f) * RATE)); x->ramp = .85f; x->life = tmax(x->life, (int)(q.tail * 8 * RATE));
        }
        if (q.thump > .2f) { Noise* n = grabN(); if (n) { n->l = l; n->r = r; n->lp = lp; n->delay = de; n->amp = amp * .22f; n->atk = .001f; n->dec = .05f + .05f * sz; n->f0 = 500; n->f1 = 120; n->q = .7f; n->boom = amp * q.thump * .5f; n->bf0 = q.tf * 1.6f; n->bf1 = q.tf * .8f; n->bdec = .06f + .04f * sz; n->life = RATE / 2; } }
    }
    void dent(int m, vec3 p, float E) {   // sheet metal crumpling: low dense modes driven into rattle
        float amp = clampf(.22f * powf(tmax(E, 1.f), .20f), .2f, 1.6f); std::lock_guard<std::mutex> g(mx); float l, r, lp, d; int de, itd; place(p, 3.4f, l, r, lp, de, itd, d);
        for (int k = 0; k < 2; k++) { Voice* x = grab(amp * 1.8f); if (!x) return; x->l = l; x->r = r; x->lp = lp; x->delay = de + k * (int)u(200, 1500); x->itd = itd; float f = (m == M_ALU ? 700 : m == M_STEEL ? 260 : 130) * u(.8f, 1.25f) * (k ? 1.9f : 1); for (int i = 0; i < 12; i++) mode(*x, f * (1 + i * .62f + u(0, .5f)), (m == M_STEEL ? .004f : .010f) * u(.6f, 1.5f), amp * u(.4f, 1) * .42f / (1 + i * .16f)); x->pulse = 1; x->plen = 22; x->noise = amp * .5f; x->ndec = expf(-1 / (.022f * RATE)); x->nlp = .30f; x->rate = 420.f / RATE; x->rdec = expf(-1 / (.055f * RATE)); x->ramp = .5f; x->drive = 1.1f; }
        Noise* n = grabN(); if (n) { n->l = l; n->r = r; n->lp = lp; n->delay = de; n->amp = amp * .14f; n->atk = .001f; n->dec = .08f; n->f0 = 900; n->f1 = 200; n->q = .8f; n->boom = amp * .5f; n->bf0 = 120; n->bf1 = 62; n->bdec = .09f; n->life = RATE / 2; }
    }
    Noise* grabN() { Noise* b = 0; int age = -1; for (Noise& x : nv) { if (!x.on) { b = &x; break; } if (x.age > age) { age = x.age; b = &x; } } if (b) { memset(b, 0, sizeof *b); b->on = true; } return b; }
    void puff(vec3 p, float ref, float amp, float atk, float dec, float f0, float f1, float q, float boom = 0, float bf0 = 0, float bf1 = 0, float bdec = .1f, float later = 0) { std::lock_guard<std::mutex> g(mx); Noise* n = grabN(); if (!n) return; float l, r, lp, d; int de, itd; place(p, ref, l, r, lp, de, itd, d); n->l = l; n->r = r; n->lp = lp; n->delay = de + (int)(later * RATE); n->amp = amp; n->atk = tmax(atk, .0004f); n->dec = dec; n->f0 = f0; n->f1 = f1; n->q = q; n->boom = boom; n->bf0 = bf0; n->bf1 = bf1; n->bdec = bdec; n->life = (int)((atk + tmax(dec, bdec) * 7) * RATE); }
    void whoosh(float speed, float weight) { puff(ear + fwd * .6f, 3, .10f * speed, .07f, .055f, 900 / weight, 320 / weight, 1.6f); }
    void slash() { vec3 p = ear + fwd * .6f; puff(p, 3, .11f, .045f, .040f, 3600, 1500, 3.2f); puff(p, 3, .07f, .055f, .050f, 1500, 600, 1.4f); }   // thin blade: a high, narrow whistle
    void sliced(vec3 p, float area, int m) { float a = clampf(.10f + area * 1.6f, .10f, .45f); bool wet = m == M_MELON || m == M_FRUIT; puff(p, 2.5f, a, .004f, .045f + a * .08f, wet ? 1500.f : 6200.f, wet ? 500.f : 1700.f, .9f, wet ? .35f : 0.f, 160, 80, .05f); if (wet) puff(p, 2.5f, a * .7f, .012f, .09f, 2600, 700, 2.5f, 0, 0, 0, .1f, .03f); }
    void bladeRing(vec3 p, float amp) { std::lock_guard<std::mutex> g(mx); Voice* x = grab(amp * 2); if (!x) return; float l, r, lp, d; int de, itd; place(p, 2.4f, l, r, lp, de, itd, d); x->l = l; x->r = r; x->lp = 1; x->delay = de; x->itd = itd; static const float K[9] = { 1, 2.76f, 5.40f, 8.93f, 11.2f, 13.34f, 15.1f, 18.6f, 21.3f }; float f = u(610, 680); for (int i = 0; i < 9; i++) mode(*x, f * K[i] * u(.99f, 1.01f), .0011f, amp * (i == 0 ? .25f : u(.5f, 1)) * .5f / (1 + i * .12f)); x->pulse = 1; x->plen = 3; x->noise = amp * .6f; x->ndec = expf(-1 / (.004f * RATE)); x->nlp = .9f; x->nhp = .3f; }   // free steel bar
    void shotgun(vec3 p) { puff(p, 5, 2.4f, .0004f, .018f, 9000, 1500, .5f, 1.9f, 180, 48, .07f); puff(p, 5, .9f, .002f, .16f, 1400, 240, .6f); std::lock_guard<std::mutex> g(mx); (void)0; }
    void pistol(vec3 p, float k) { puff(p, 5, 2.0f * k, .0004f, .012f, 9500, 2200, .5f, 1.4f * k, 260, 80, .045f); puff(p, 5, .7f * k, .002f, .05f + .07f * k, 1800, 300, .6f); }
    void jet(vec3 p) { puff(p, 45, 1.5f, 1.7f, .75f, 1500, 420, .6f, .5f, 70, 40, 1.6f); puff(p, 45, .5f, 1.9f, .45f, 5200, 1500, .7f); }
    void falling(vec3 p) { puff(p, 9, .30f, .55f, .30f, 2300, 800, 6); }
    void metalClick(vec3 p, float f, float amp, float later) { std::lock_guard<std::mutex> g(mx); Voice* x = grab(amp * 2); if (!x) return; float l, r, lp, d; int de, itd; place(p, 2, l, r, lp, de, itd, d); x->l = l; x->r = r; x->lp = lp; x->delay = de + (int)(later * RATE); x->itd = itd; for (int i = 0; i < 9; i++) mode(*x, f * (1 + i * .71f + u(0, .2f)), .012f, amp * u(.4f, 1) * .4f); x->pulse = 1; x->plen = 6; x->noise = amp * .5f; x->ndec = expf(-1 / (.008f * RATE)); x->nlp = .5f; x->life = tmax(x->life, 2400); }
    void boom(vec3 p, float k) { puff(p, 12 * k, 2.6f, .0005f, .035f, 7000, 900, .5f, 3.2f, 95, 27, .22f * k); puff(p, 12 * k, 1.5f, .004f, .42f * k, 900, 90, .6f, 1.4f, 44, 24, .5f * k, .012f); puff(p, 9 * k, .30f, .12f, .9f, 2600, 700, .5f, 0, 0, 0, .1f, .25f); }
    void note(vec3 p, int key, float amp) {   // a piano string: stiff-string partials
        std::lock_guard<std::mutex> g(mx); Voice* x = grab(amp); if (!x) return; float l, r, lp, d; int de, itd; place(p, 3, l, r, lp, de, itd, d); x->l = l; x->r = r; x->lp = lp; x->delay = de + (int)u(0, 900); x->itd = itd; float f = 27.5f * powf(2.f, key / 12.f); for (int i = 1; i <= MODES; i++) { float fi = f * i * sqrtf(1 + .0006f * i * i); mode(*x, fi * u(.9985f, 1.0015f), .55f / fi * .9f + .0004f, amp * .40f / powf((float)i, 1.05f)); } x->pulse = 1; x->plen = 40; x->noise = amp * .12f; x->ndec = expf(-1 / (.012f * RATE)); x->nlp = .12f; x->life = tmin(x->life, RATE * 4);
    }
    void tuned(vec3 p, float f, float amp, float ring, int kind) {   // a free bar (0), or the comb of a music box (1)
        std::lock_guard<std::mutex> g(mx); Voice* x = grab(amp); if (!x) return; float l, r, lp, d; int de, itd; place(p, 4, l, r, lp, de, itd, d); x->l = l; x->r = r; x->lp = lp; x->delay = de; x->itd = itd; static const float K[2][4] = { { 1, 4, 9.2f, 13.6f }, { 1, 2.02f, 6.27f, 10.4f } }; for (int i = 0; i < 4; i++) mode(*x, f * K[kind][i], ring / f * (1 + .4f * i), amp * (i == 0 ? .5f : .14f / i)); x->pulse = 1; x->plen = 10; x->noise = amp * (kind ? .05f : .25f); x->ndec = expf(-1 / (.004f * RATE)); x->nlp = .35f;
    }
    void step_(vec3 p, float k, int m) { float a = k * .05f; if (m == M_ASPHALT || m == M_CONCRETE) { puff(p, 2, a * 1.6f, .002f, .022f, 2400, 700, .7f, a * 1.4f, 120, 70, .03f); puff(p, 2, a, .012f, .03f, 5200, 2600, .8f, 0, 0, 0, .1f, .035f); } else if (m == M_GRASS) puff(p, 2, a * 2, .02f, .05f, 3000, 1500, .6f, a, 80, 50, .03f); else puff(p, 2, a, .002f, .03f, 900, 300, .8f, a * 4, 130, 80, .05f); }
    void cash(float amt) { std::lock_guard<std::mutex> g(mx); int n = clampi((int)(1 + log10f(tmax(1.f, amt))), 1, 4); for (int k = 0; k < n; k++) { Voice* x = grab(.3f); if (!x) return; x->l = x->r = .55f; x->lp = 1; x->delay = (int)(k * u(1400, 2600)); float f = u(3300, 4300); mode(*x, f, .0016f, .030f); mode(*x, f * 1.51f, .0018f, .024f); mode(*x, f * 2.27f, .002f, .016f); mode(*x, f * 2.9f, .002f, .010f); x->pulse = 1; x->plen = 4; x->life = tmax(x->life, 2000); } }
    void ui(float f, float amp = .05f) { std::lock_guard<std::mutex> g(mx); Voice* x = grab(.4f); if (!x) return; x->l = x->r = .7f; x->lp = .8f; mode(*x, f, .02f, amp); mode(*x, f * 2.76f, .02f, amp * .5f); mode(*x, f * 5.4f, .02f, amp * .3f); x->pulse = 1; x->plen = 8; x->life = 4800; }

    // ---------------------------------------------------------------- mixer
    int blown = 0; static bool bad(float f) { u32 b; memcpy(&b, &f, 4); return (b & 0x7fffffff) > 0x4b000000; }   // not a number, infinite or absurdly loud
    static float lpk(float f) { return 1 - expf(-TAU * f / RATE); }
    void mix(short* out) {
        static float L[N], Rr[N], S[N]; memset(L, 0, sizeof L); memset(Rr, 0, sizeof Rr); memset(S, 0, sizeof S); std::lock_guard<std::mutex> g(mx);
        for (Voice& x : v) {
            if (!x.on) continue; int n = x.n;
            for (int i = 0; i < N; i++) {
                if (x.delay > 0) { x.delay--; continue; } float e = 0; if (x.age < x.plen) e += x.pulse * sinf(PI * (x.age + .5f) / tmax(1.f, x.plen)) * (2.2f / tmax(1.f, sqrtf(x.plen))); if (x.rate > 1e-6f) { if (u() < x.rate) { float a = u(); e += x.ramp * a * a * (u() < .5f ? -1 : 1) * 1.6f; } x.rate *= x.rdec; }
                float nz = 0; if (x.noise > 1e-5f) { nz = w(); x.nz += (nz - x.nz) * x.nlp; nz = x.nz; x.nh += (nz - x.nh) * x.nhp; nz -= x.nh; nz *= x.noise; x.noise *= x.ndec; }
                float s = 0; for (int k = 0; k < n; k++) { float y = x.a1[k] * x.y1[k] + x.a2[k] * x.y2[k] + x.g[k] * e; x.y2[k] = x.y1[k]; x.y1[k] = y; s += y; } if (x.drive > 0) { float q = s * (1 + 5 * x.drive); s = s * .5f + .4f * (q / (1 + fabsf(q))) * clampf(fabsf(s) * 5, 0, 1); } s += nz;
                x.hist[x.hp] = s; int o = x.itd > 0 ? x.itd : -x.itd; float far_ = x.hist[(x.hp - o) & 63]; x.hp = (x.hp + 1) & 63; float a = x.itd > 0 ? far_ : s, b = x.itd > 0 ? s : far_; x.zl += (a * x.l - x.zl) * x.lp; x.zr += (b * x.r - x.zr) * x.lp; L[i] += x.zl; Rr[i] += x.zr; S[i] += (x.zl + x.zr) * .5f; x.age++;
            }
            if (x.age > x.life || bad(x.zl) || bad(x.zr)) x.on = false;
        }
        for (Noise& x : nv) {
            if (!x.on) continue; float f = 0, d = 1 / tmax(.3f, x.q); for (int i = 0; i < N; i++) {
                if (x.delay > 0) { x.delay--; continue; } float t = x.age / (float)RATE, en = t < x.atk ? t / x.atk : expf(-(t - x.atk) / x.dec); if ((x.age & 15) == 0 || f == 0) { float k = expf(-t / tmax(.001f, x.dec) * 1.2f); f = 2 * sinf(PI * tmin(.16f, (x.f1 + (x.f0 - x.f1) * k) / RATE)); }
                float hp = w() - x.z1 * tmin(d, 1.7f / tmax(f, .02f) - f * .5f) - x.z2; x.z1 += f * hp; x.z2 += f * x.z1; float s = (x.z2 + x.z1 * .6f) * x.amp * en; if (x.boom > 0) { float bf = x.bf1 + (x.bf0 - x.bf1) * expf(-t / (x.bdec * .35f)); x.bph += bf / RATE; float q = sinf(TAU * x.bph) * x.boom * expf(-t / x.bdec) * tmin(1.f, t * 900); s += q / (1 + .3f * fabsf(q)); }
                x.zl += (s - x.zl) * x.lp; L[i] += x.zl * x.l; Rr[i] += x.zl * x.r; S[i] += x.zl * (x.l + x.r) * .5f; x.age++;
            }
            if (x.age > x.life || bad(x.zl)) x.on = false;
        }
        for (int i = 0; i < N; i++) if (bad(L[i]) || bad(Rr[i]) || bad(S[i])) { L[i] = Rr[i] = S[i] = 0; blown++; }
        for (int i = 0; i < N; i++) {   // machines and the place itself
            float a = 0, st = 0; s_saw += (sawRpm - s_saw) * .0006f; s_load += (sawLoad - s_load) * .002f; s_tank += (tankRpm - s_tank) * .0003f; s_trk += (tankSpeed - s_trk) * .0008f; s_tur += (turret - s_tur) * .001f;
            if (s_saw > .01f) { float hz = 42 + 110 * s_saw - 26 * s_load; ph[0] += hz / RATE; if (ph[0] >= 1) { ph[0] -= 1; ph[5] = u(.8f, 1.2f); } float p = ph[0], fire = expf(-p * 9) * sinf(TAU * p * 3.1f) * ph[5]; float n = w(); fz[0] += (n - fz[0]) * .22f; float ex = fire * (1.f + .5f * fz[0]); fz[1] += (ex - fz[1]) * .30f; fz[2] += (fz[1] - fz[2]) * .03f; a += (fz[1] - fz[2]) * .55f * tmin(1.f, s_saw * 1.6f); if (s_load > .02f) { ph[1] += sawTone * (1 - .17f * s_load) / RATE; ph[2] += sawTone * 1.63f / RATE; fz[3] += (n - fz[3]) * .75f; float gr = (n - fz[3]) * 1.1f + .22f * sinf(TAU * ph[1]) + .12f * sinf(TAU * ph[2] + 2 * fz[0]); a += gr * s_load * .32f * (.7f + .5f * fz[0]); } }
            if (s_tank > .01f) { float hz = 20 + 34 * s_tank; ph[3] += hz / RATE; if (ph[3] >= 1) { ph[3] -= 1; ph[6] = u(.7f, 1.3f); } float p = ph[3], pl = 0; for (int k = 0; k < 3; k++) { float q = fmodf(p * 3 + k * .333f, 1.f); pl += expf(-q * 6) * sinf(TAU * q * 1.5f) * (k == 1 ? ph[6] : 1); } float n = w(); fz[4] += (pl + n * .3f - fz[4]) * .06f; fz[5] += (fz[4] - fz[5]) * .004f; ph[4] += (1700 + 900 * s_tank) / RATE; float tur = sinf(TAU * ph[4]) * .010f * s_tank; fz[6] += (n - fz[6]) * .15f; a += ((fz[4] - fz[5]) * .75f + tur + fz[6] * .02f) * tmin(1.f, s_tank * 2);
                float ts = fabsf(s_trk); if (ts > .02f) { ph[7] += ts * 7.2f / RATE; if (ph[7] >= 1) { ph[7] -= 1; fz[7] = u(.6f, 1.f); fz[8] = u(1500, 2300); } float c = expf(-ph[7] * 24) * fz[7]; ph[8] += fz[8] / RATE; ph[9] += (310 + 90 * ts) / RATE; fz[9] += (n - fz[9]) * .4f; a += (c * (sinf(TAU * ph[9]) * .28f + fz[9] * .30f) + sinf(TAU * ph[8]) * .020f * fz[7] * ph[7]) * tmin(1.f, ts * .5f); } }
            s_gr += (grindRpm - s_gr) * .0005f; s_gv += (grindVol - s_gv) * .0008f; s_gl += (grindLoad - s_gl) * .0012f;
            if (s_gr > .01f && s_gv > .003f) {   // a motor hum that sags under load, gear whine, and the teeth: a crunch every time one bites
                float r = s_gr * (1 - .16f * s_gl), n = w(); gp[0] += (38 + 22 * r) / RATE; gp[1] += (210 + 190 * r) / RATE; gp[2] += (3.f + 5.5f * r) / RATE; for (int q = 0; q < 2; q++) if (gp[q] >= 1) gp[q] -= 1; if (gp[2] >= 1) { gp[2] -= 1; gz[3] = u(.45f, 1.25f); }
                float hum = sinf(TAU * gp[0]) + .55f * sinf(TAU * gp[0] * 2 + .6f) + .3f * sinf(TAU * gp[0] * 3); gz[0] += (n - gz[0]) * .20f; gz[1] += (gz[0] - gz[1]) * .035f; float bite = expf(-gp[2] * 7) * gz[3];
                a += s_gv * tmin(1.f, s_gr * 1.5f) * (hum * (.045f + .05f * s_gl) + sinf(TAU * gp[1]) * .012f * (1 + s_gl) + (gz[0] - gz[1]) * (.025f + s_gl * bite * .85f) + sinf(TAU * gp[0] * 3) * s_gl * bite * .10f);
            }
            if (s_tur > .01f) { ph[10] += (420 + 160 * s_tur) / RATE; a += (sinf(TAU * ph[10]) * .025f + sinf(TAU * ph[10] * 2.02f) * .018f) * s_tur; }
            if (horn > .01f) { hph[0] += 415.f / RATE; hph[1] += 522.f / RATE; hph[2] += 1.35f / RATE; for (float& q : hph) if (q >= 1) q -= 1; float h = (hph[0] < .5f ? 1.f : -1.f) + (hph[1] < .5f ? 1.f : -1.f); hz_ += (h - hz_) * .22f; float gate = hph[2] < .5f ? 1.f : 0.f; hg += (gate - hg) * .003f; a += hz_ * hg * horn * .10f; }
            // wind, far traffic, a bird now and then
            float n = w(); fz[10] += (n - fz[10]) * .02f; fz[11] += (fz[10] - fz[11]) * .004f; fz[12] += (w() - fz[12]) * .00003f; float wi = (fz[10] - fz[11]) * (.10f + 7.f * fabsf(fz[12])) * .8f; fz[13] += (w() - fz[13]) * .007f; fz[14] += (fz[13] - fz[14]) * .02f; float road = fz[14] * .16f; float mu = 1 - .75f * indoor; st = (wi * wind + road) * mu;
            if (--bird <= 0) { if (birdN <= 0) { birdN = 2 + (int)u(0, 6); birdF = u(2600, 4600); birdP = u(-.8f, .8f); } birdT = 0; birdN--; bird = birdN ? (int)u(4000, 9000) : (int)u(120000, 520000); } if (birdT < .09f) { birdT += 1.f / RATE; ph[11] += (birdF * (1 + .22f * sinf(birdT * 70) - birdT * 2)) / RATE; float b = sinf(TAU * ph[11]) * sinf(PI * tmin(1.f, birdT / .09f)) * .007f * mu; L[i] += b * (1 - birdP); Rr[i] += b * (1 + birdP); S[i] += b * 2; }
            L[i] += a + st; Rr[i] += a + st * .9f + fz[10] * .006f * mu; S[i] += a * .5f;
        }
        int ed = clampi((int)(wallD * 2 / 343 * RATE), 600, (int)echo.size() - 1); static const int DL[4] = { 1777, 2371, 3163, 4243 };
        for (int i = 0; i < N; i++) {
            echo[ep] = S[i]; float e = echo[(ep - ed + (int)echo.size()) % echo.size()]; ep = (ep + 1) % (int)echo.size(); ez += (e - ez) * .28f; float t[4], sum = 0; for (int k = 0; k < 4; k++) { dz[k] += (dl[k][dp[k]] - dz[k]) * (.35f - .1f * indoor); t[k] = dz[k]; sum += t[k]; } float in = S[i] * (.16f + .16f * indoor) + ez * .3f, fb = .70f - .10f * indoor; for (int k = 0; k < 4; k++) { dl[k][dp[k]] = in + (t[k] - sum * .5f) * fb; dp[k] = (dp[k] + 1) % DL[k]; }
            float a = L[i] + ez * .26f + (t[0] + t[2]) * .30f, b = Rr[i] + ez * .22f + (t[1] + t[3]) * .30f; float ch[2] = { a, b }; for (int k = 0; k < 2; k++) { float y = ch[k] - hpx[k] + .9985f * hpz[k]; hpx[k] = ch[k]; hpz[k] = y; ch[k] = y * volume * 1.25f; }
            float pk = tmax(fabsf(ch[0]), fabsf(ch[1])), want = pk > .80f ? .80f / pk : 1; lim = want < lim ? want + (lim - want) * .25f : lim + (1 - lim) * .00006f; for (int k = 0; k < 2; k++) { float y = ch[k] * lim; y = y / powf(1 + fabsf(y * y * y * y), .25f); peak = tmax(peak, fabsf(y)); out[i * 2 + k] = (short)(clampf(y, -1, 1) * 32000); }
        }
    }
    void reset() { memset(v, 0, sizeof v); memset(nv, 0, sizeof nv); echo.assign(RATE, 0); static const int DL[4] = { 1777, 2371, 3163, 4243 }; for (int k = 0; k < 4; k++) dl[k].assign(DL[k], 0); ear = V(0, 1.7f, 0); right = V(1, 0, 0); fwd = V(0, 0, -1); ok = true; }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { QueryPerformanceCounter(&a); mix(buf[i]); QueryPerformanceCounter(&b); mixMs = lerpf(mixMs, (b.QuadPart - a.QuadPart) * 1000.f / f.QuadPart, .05f); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void init() {
        reset(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } live = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!live) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); live = false; }
};
static Audio A;
