// audio.h - everything you hear is synthesised: sound effects at startup, the music live in the mixer thread.
// The music (audio_music.h) has eight styles, one per kind of level. Picking things up plays notes from the
// tune's own key, so rolling is musical.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_POP, S_GULP, S_BOING, S_THUD, S_YELP, S_MOO, S_QUACK, S_MEOW, S_FANFARE, S_WHOOSH, S_TICK, S_PLINK, S_START, S_BABBLE, S_NEW, S_SPARKLE, S_SAD, S_DING, S_SPLAT,
    S_HONK, S_SQUISH, S_CLANG, S_BLUB, S_BEEP, S_CHEER, S_BARK, S_OINK, S_BAA, S_ROAR, S_ZAP, S_CRINKLE, S_SLURP, S_BOOP, S_COUNT };

// Chamberlin state-variable filter, used as a band-pass for vowel formants
struct SVF { float lo = 0, bp = 0; float run(float x, float fc, float q, float sr) { float f = 2 * sinf(PI * tmin(fc, sr * 0.16f) / sr); float hi = x - lo - q * bp; bp += f * hi; lo += f * bp; return bp; } };

static const float VOW[6][3] = { { 800, 1200, 2600 }, { 480, 850, 2500 }, { 340, 760, 2400 }, { 320, 2300, 3000 }, { 560, 1750, 2600 }, { 650, 1050, 2500 } };   // a o u i e "uh"

#include "audio_music.h"
#if 0   // the first, swing-only music engine, kept for reference
struct Music {
    static const int RATE = 44100;
    double beat = 0; int bar = -1; float bpm = 132;
    struct Ev { float t; int kind; int a; float b, c; };   // kind: 0 kick 1 clap 2 hat 3 shaker 4 bass 5 chord 6 lead 7 tamb 8 hey
    std::vector<Ev> ev; size_t evAt = 0; int form = 0, chorus = 0; u32 r = 777;
    // voices
    struct Pluck { float f, ph, env, dec, amp, slide, lp; int kind; float mph, idx; bool on; } pl[24];
    struct Hit { int kind; float t, amp, a, b, c; bool on; } hits[24];
    struct Lead { float f, tf, ph, env, gate, t, len, vib; int vow, prevVow; SVF f1, f2, f3; int inst; float glph[3], glenv; } ld;
    float bassF = 0, bassPh = 0, bassEnv = 0, bassLen = 0, bassT = 0, bassLp = 0, bassSl = 0;
    float n() { return rnd01(r) * 2 - 1; }
    int key = 0;   // each chorus moves to a new key
    float noteF(float semi) const { return 261.63f * powf(2.0f, (semi + 5 + key) / 12.0f); }   // starts in F
    // chords: root, quality (0 maj7, 1 m7, 2 dom7, 3 m6, 4 aug7)
    static void chordTones(int q, int* t) { static const int Q[5][4] = { {0,4,7,11},{0,3,7,10},{0,4,7,10},{0,3,7,9},{0,4,8,10} }; for (int i = 0; i < 4; i++) t[i] = Q[q][i]; }
    struct Ch { int root, q; };
    static const Ch* section(int s) {
        static const Ch A[8] = { {0,0},{9,1},{2,1},{7,2},{0,0},{9,2},{2,1},{7,2} };
        static const Ch B[8] = { {5,0},{5,3},{4,1},{9,2},{2,1},{7,2},{0,0},{7,4} };
        static const Ch I[8] = { {0,0},{9,1},{2,1},{7,2},{0,0},{0,0},{5,0},{7,2} };
        return s == 0 ? A : s == 1 ? B : I;
    }
    // melodies: per bar, up to 8 notes {eighth, semitone (C4 = 0), length in eighths}
    struct Nt { int e, s, l; };
    static const Nt* melody(int sec, int b, int& n) {
        static const Nt A[8][8] = {
            { {0,16,1},{1,19,1},{2,16,2},{5,12,1},{6,14,1},{7,16,1} },
            { {0,19,2},{2,21,1},{3,19,1},{4,16,3} },
            { {0,17,1},{1,17,1},{2,21,2},{4,17,1},{5,14,1},{6,12,1},{7,14,1} },
            { {0,11,1},{1,14,1},{2,19,1},{3,17,1},{4,14,1},{5,11,1},{6,7,2} },
            { {0,16,1},{1,19,1},{2,24,2},{4,23,1},{5,19,1},{6,16,2} },
            { {0,19,1},{1,16,1},{2,13,1},{3,16,1},{4,21,3} },
            { {0,17,2},{2,16,1},{3,14,1},{4,9,1},{5,12,1},{6,14,2} },
            { {0,17,1},{1,16,1},{2,14,1},{3,11,1},{4,12,3} } };
        static const int An[8] = { 6, 4, 7, 7, 6, 5, 6, 5 };
        static const Nt B[8][8] = {
            { {0,21,3},{3,19,1},{4,17,1},{5,21,1},{6,24,2} },
            { {0,20,3},{3,19,1},{4,17,1},{5,14,1},{6,17,2} },
            { {0,19,1},{1,23,1},{2,19,1},{3,16,1},{4,14,2},{6,16,2} },
            { {0,16,1},{1,19,1},{2,21,1},{3,25,1},{4,28,2} },
            { {0,26,1},{1,24,1},{2,21,1},{3,17,1},{4,21,2},{6,14,2} },
            { {0,23,1},{1,21,1},{2,19,1},{3,17,1},{4,14,1},{5,11,1},{6,14,1},{7,17,1} },
            { {0,16,4},{4,19,1},{5,16,1},{6,12,2} },
            { {0,14,1},{2,14,1},{4,14,1},{6,19,2} } };
        static const int Bn[8] = { 5, 5, 6, 5, 6, 8, 4, 4 };
        if (sec == 0) { n = An[b]; return A[b]; } if (sec == 1) { n = Bn[b]; return B[b]; } n = 0; return A[0];
    }
    static float swingT(float e) { float b = floorf(e / 2); return b + (fmodf(e, 2.0f) >= 1 ? 0.64f : 0.0f); }   // eighth index -> beat
    // song form: intro, then A A B A + a 4-bar breakdown, forever, the lead changing every chorus
    void genBar() {
        bar++; ev.clear(); evAt = 0;
        int sec, b; bool brk = false;
        if (bar < 8) { sec = 2; b = bar; }
        else { int k = (bar - 8) % 36; chorus = (bar - 8) / 36; if (k < 32) { int part = k / 8; sec = part == 2 ? 1 : 0; b = k % 8; } else { sec = 2; b = 4 + (k - 32); brk = true; } }
        { static const int KEYS[4] = { 0, 2, -3, 3 }; key = bar < 8 ? 0 : KEYS[chorus % 4]; }
        const Ch* S = section(sec); Ch ch = S[b];
        int nextRoot; { int k2 = b + 1; nextRoot = k2 < 8 ? S[k2].root : section(sec == 1 ? 0 : sec)[0].root; }
        bool intro = bar < 8;
        auto add = [&](float t, int kind, int a, float bb, float cc) { Ev e; e.t = t; e.kind = kind; e.a = a; e.b = bb; e.c = cc; ev.push_back(e); };
        // drums
        bool light = intro && bar < 4;
        add(0, 0, 0, 1, 0); add(2, 0, 0, 0.8f, 0); if (rnd01(r) < 0.4f && !light) add(2.64f, 0, 0, 0.55f, 0);
        if (!light) { add(1, 1, 0, 1, 0); add(3, 1, 0, 1, 0); }
        for (int e = 0; e < 8; e++) add(swingT((float)e), 2, 0, (e & 1) ? 0.55f : 0.9f, 0);
        if (!light) for (int s = 0; s < 16; s++) add(s / 4.0f + ((s & 1) ? 0.08f : 0), 3, 0, (s % 4 == 0) ? 0.8f : 0.4f, 0);
        if (!light) add(3.64f, 7, 0, 0.7f, 0);
        if (brk && (b == 5 || b == 7)) add(3.0f, 8, 0, 1, 0);
        // walking bass
        { int ct[4]; chordTones(ch.q, ct); int R = ch.root; if (R > 6) R -= 12;
          int notes[4] = { R, R + ct[2], R + ((bar & 1) ? 12 : ct[1]), nextRoot + ((nextRoot > R + 6) ? -12 : 0) + ((rnd01(r) < 0.5f) ? 1 : -1) };
          if (notes[3] > R + 14) notes[3] -= 12;
          for (int i = 0; i < 4; i++) add((float)i, 4, notes[i] - 24, 0.8f, i == 3 ? 0.4f : 0.75f);
          if (!light && rnd01(r) < 0.5f) add(1.64f, 4, notes[1] - 12 - 24 + 12, 0.45f, 0.3f); }
        // chord stabs (charleston-ish)
        if (!light) { int ct[4]; chordTones(ch.q, ct); float hitsAt[3] = { 0, 1.64f, 3.0f }; float lens[3] = { 0.9f, 0.3f, 0.5f };
            for (int h = 0; h < 3; h++) { if (h == 2 && (bar & 1)) continue; for (int i = 0; i < 4; i++) { int s = ch.root + ct[i]; while (s < -2) s += 12; while (s > 10) s -= 12; add(hitsAt[h], 5, s, lens[h], i * 0.004f); } } }
        // the lead
        if (!intro && !brk) { int n; const Nt* m = melody(sec, b, n); int inst = chorus % 4;
            for (int i = 0; i < n; i++) { float t0 = swingT((float)m[i].e), t1 = swingT((float)(m[i].e + m[i].l)); if (m[i].e + m[i].l >= 8) t1 = 4.0f + (m[i].e + m[i].l - 8) * 0.5f; add(t0, 6, m[i].s + (inst == 1 ? 0 : -12),(t1 - t0) * 0.92f, (float)inst); } }
        if (brk && b >= 6) { for (int i = 0; i < 4; i++) add(i * 1.0f + 0.0f, 6, 12 + (i == 3 ? 7 : 0), 0.3f, 3.0f); }
    }
    void trigger(const Ev& e) {
        if (e.kind <= 3 || e.kind == 7 || e.kind == 8) { for (int i = 0; i < 24; i++) if (!hits[i].on) { Hit& h = hits[i]; h.on = true; h.kind = e.kind; h.t = 0; h.amp = e.b; h.a = h.b = h.c = 0; return; } return; }
        if (e.kind == 4) { bassF = noteF((float)e.a); bassEnv = 1; bassLen = e.c * 60 / bpm; bassT = 0; bassSl = 1; return; }
        if (e.kind == 5) { for (int i = 0; i < 24; i++) if (!pl[i].on) { Pluck& p = pl[i]; p.on = true; p.f = noteF((float)e.a); p.ph = rnd01(r); p.mph = 0; p.env = 1; p.amp = 0.16f; p.dec = 1.0f / (e.b * 60 / bpm + 0.08f); p.idx = 1.6f; p.kind = 0; return; } return; }
        if (e.kind == 6) { ld.tf = noteF((float)e.a); if (ld.gate <= 0 && ld.env < 0.05f) ld.f = ld.tf * 0.94f; ld.gate = 1; ld.t = 0; ld.len = e.b * 60 / bpm; ld.prevVow = ld.vow; static const int seq[11] = { 0, 0, 2, 3, 0, 1, 4, 2, 0, 3, 5 }; ld.vow = seq[rnd32(r) % 11]; ld.inst = (int)e.c; ld.glenv = 1; return; }
    }
    void reset() { beat = 0; bar = -1; memset(pl, 0, sizeof pl); memset(hits, 0, sizeof hits); memset(&ld, 0, sizeof ld); genBar(); }
    // one stereo sample
    void sample(float& L, float& R) {
        const float dt = 1.0f / RATE; float spb = 60.0f / bpm;
        beat += dt / spb; if (beat >= 4.0) { beat -= 4.0; genBar(); }
        while (evAt < ev.size() && ev[evAt].t <= beat) trigger(ev[evAt++]);
        float l = 0, rr = 0;
        // drums
        for (int i = 0; i < 24; i++) { Hit& h = hits[i]; if (!h.on) continue; float t = h.t, x = 0;
            switch (h.kind) {
            case 0: { float f = 52 + 110 * expf(-t * 28); h.a += 2 * PI * f * dt; x = sinf(h.a) * expf(-t * 9) * 0.9f + n() * expf(-t * 300) * 0.2f; if (t > 0.4f) h.on = false; x *= h.amp; l += x; rr += x; break; }
            case 1: { float y = n(); h.a += (y - h.a) * 0.45f; h.b += (h.a - h.b) * 0.12f; float bp = h.a - h.b; float e = (t < 0.03f ? (0.6f + 0.4f * sinf(t * 2 * PI * 100)) : 1) * expf(-t * 18); x = bp * e * 0.9f; if (t > 0.3f) h.on = false; x *= h.amp; l += x * 0.9f; rr += x; break; }
            case 2: { float y = n(); h.a += (y - h.a) * 0.6f; x = (y - h.a) * expf(-t * 55) * 0.22f; if (t > 0.12f) h.on = false; x *= h.amp; l += x * 0.7f; rr += x; break; }
            case 3: { float y = n(); h.a += (y - h.a) * 0.5f; x = (y - h.a) * sinf(PI * tmin(1.0f, t / 0.06f)) * 0.06f; if (t > 0.06f) h.on = false; x *= h.amp; l += x; rr += x * 0.6f; break; }
            case 7: { float y = n(); h.a += (y - h.a) * 0.7f; float jing = sinf(2 * PI * 6300 * t) * sinf(2 * PI * 8100 * t); x = (y - h.a) * (0.5f + jing) * expf(-t * 14) * 0.15f; if (t > 0.3f) h.on = false; x *= h.amp; l += x * 1.1f; rr += x * 0.5f; break; }
            case 8: { // "hey!": a shouted crowd vowel
                float f0 = 190 + 25 * sinf(t * 30); h.a += f0 * dt; float saw = (h.a - floorf(h.a)) * 2 - 1; float e = tmin(1.0f, t * 60) * expf(-t * 7);
                static SVF a1, a2; x = (a1.run(saw, 560, 0.12f, (float)RATE) + a2.run(saw, 1800, 0.12f, (float)RATE) * 0.6f + n() * 0.1f) * e * 0.12f; if (t > 0.5f) h.on = false; x *= h.amp; l += x; rr += x; break; }
            }
            h.t += dt; }
        // bass: round pluck with a little upward slide into each note
        if (bassEnv > 0.0005f) { bassT += dt; bassSl *= 0.995f; float f = bassF * (1 - 0.03f * bassSl); bassPh += f * dt; bassPh -= floorf(bassPh);
            float sq = sinf(2 * PI * bassPh) + 0.25f * sinf(4 * PI * bassPh) + 0.12f * sinf(6 * PI * bassPh); float rel = bassT > bassLen ? expf(-(bassT - bassLen) * 40) : 1; bassEnv = expf(-bassT * 3.5f) * rel;
            float x = sq * bassEnv * 0.42f; bassLp += (x - bassLp) * 0.5f; l += bassLp; rr += bassLp; }
        // electric piano: two-operator FM, bell-ish attack
        for (int i = 0; i < 24; i++) { Pluck& p = pl[i]; if (!p.on) continue; p.ph += p.f * dt; p.mph += p.f * dt; if (p.ph > 1) p.ph -= 1; if (p.mph > 1) p.mph -= 1; p.env *= 1 - p.dec * dt * 2.2f; p.idx *= 0.9997f;
            float x = sinf(2 * PI * p.ph + p.idx * p.env * sinf(2 * PI * p.mph)) * p.env * p.amp; if (p.env < 0.002f) p.on = false; l += x * (0.8f + 0.15f * i / 24.0f); rr += x * (0.95f - 0.15f * i / 24.0f); }
        // lead
        { Lead& d = ld; d.t += dt; if (d.t > d.len) d.gate = 0; float target = d.gate > 0 ? 1.0f : 0.0f; d.env += (target - d.env) * (d.gate > 0 ? 0.004f : 0.0016f);
            d.f += (d.tf - d.f) * 0.0025f; float vib = d.t > 0.14f ? sinf(d.t * 2 * PI * 5.6f) * 0.012f * tmin(1.0f, (d.t - 0.14f) * 4) : 0; float f = d.f * (1 + vib);
            if (d.env > 0.0005f || d.glenv > 0.001f) {
                d.ph += f * dt; d.ph -= floorf(d.ph); float x = 0;
                if (d.inst == 0 || d.inst == 3) {   // scat voice: consonant onset glides the formants from low into the vowel
                    float saw = d.ph * 2 - 1; float on = tmin(1.0f, d.t / 0.045f); int v = d.vow; float f1 = lerpf(250, VOW[v][0], on), f2 = lerpf(700, VOW[v][1], on), f3 = VOW[v][2];
                    x = d.f1.run(saw, f1, 0.14f, (float)RATE) * 1.1f + d.f2.run(saw, f2, 0.12f, (float)RATE) * 0.7f + d.f3.run(saw, f3, 0.2f, (float)RATE) * 0.25f;
                    x *= d.env * 0.16f * (0.75f + 0.25f * on); if (d.inst == 3) x *= 0.9f;
                } else if (d.inst == 1) {           // whistle + glockenspiel an octave up
                    x = (sinf(2 * PI * d.ph) + n() * 0.04f) * d.env * 0.22f;
                    for (int k = 0; k < 3; k++) { static const float pr[3] = { 2, 5.52f, 10.8f }; d.glph[k] += f * pr[k] * dt; d.glph[k] -= floorf(d.glph[k]); }
                    d.glenv *= 0.99985f; x += (sinf(2 * PI * d.glph[0]) + 0.3f * sinf(2 * PI * d.glph[1]) * d.glenv + 0.1f * sinf(2 * PI * d.glph[2]) * d.glenv * d.glenv) * d.glenv * 0.12f;
                } else {                             // kazoo: buzzy saw through an "oo"
                    float saw = d.ph * 2 - 1; float buzz = saw + 0.35f * ((d.ph < 0.5f) ? 1 : -1) + n() * 0.15f;
                    x = (d.f1.run(buzz, 420, 0.1f, (float)RATE) * 1.2f + d.f2.run(buzz, 1100, 0.09f, (float)RATE) * 0.9f + d.f3.run(buzz, 2600, 0.15f, (float)RATE) * 0.4f) * d.env * 0.1f;
                }
                l += x * 0.9f; rr += x;
            } }
        L = l; R = rr;
    }
};
#endif

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; u32 r;
    volatile float sfxVol = 1, musVol = 0.8f, roll = 0, rollPitch = 1; float rl1 = 0, rl2 = 0, crk = 0, musGain = 0;
    Music mus; volatile int wantStyle = 0; volatile u32 wantSeed = 1;
    void setStyle(int s, u32 seed = 1) { wantSeed = seed; wantStyle = s; if (!ok) mus.setStyle(s, seed); }
    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    // a little voice: sawtooth through vowel formants with a pitch curve
    template<class P, class Vw> void voice(int id, float secs, P pitch, Vw vowel, float breath) {
        SVF a, b, c; float ph = 0; make(id, secs, [&](float t) { float f = pitch(t); ph += f / RATE; ph -= floorf(ph); float saw = ph * 2 - 1 + n() * breath; float v[3]; vowel(t, v);
            float e = tmin(1.0f, t * 40) * tmin(1.0f, (secs - t) * 12); return (a.run(saw, v[0], 0.13f, (float)RATE) + b.run(saw, v[1], 0.12f, (float)RATE) * 0.7f + c.run(saw, v[2], 0.2f, (float)RATE) * 0.25f) * e; });
    }
    void synth() {
        r = 4242; float a = 0, b = 0;
        make(S_POP, 0.16f, [&](float t) { float f = 520 * (1 + 1.4f * t / 0.16f); a += f / RATE; return (sinf(2 * PI * a) + 0.25f * sinf(4 * PI * a)) * expf(-t * 22) * tmin(1.0f, t * 400); }); a = 0;
        make(S_GULP, 0.32f, [&](float t) { float f = 140 + 260 * sinf(PI * tmin(1.0f, t / 0.25f)); a += f / RATE; float sq = sinf(2 * PI * a); return (sq + 0.4f * sinf(6 * PI * a) * expf(-t * 10)) * expf(-t * 8) * tmin(1.0f, t * 300); }); a = 0;
        make(S_BOING, 0.7f, [&](float t) { float f = 150 * (1 + 0.55f * sinf(2 * PI * 13 * t) * expf(-t * 4)) * (1 + t * 0.6f); a += f / RATE; return (sinf(2 * PI * a) + 0.3f * sinf(4 * PI * a)) * expf(-t * 4.5f) * tmin(1.0f, t * 300); }); a = 0;
        make(S_THUD, 0.45f, [&](float t) { b += (n() - b) * 0.08f; float f = 60 + 60 * expf(-t * 20); a += f / RATE; return sinf(2 * PI * a) * expf(-t * 9) + b * 3 * expf(-t * 25); }); a = b = 0;
        voice(S_YELP, 0.55f, [](float t) { return 380 + 520 * sinf(PI * tmin(1.0f, t / 0.5f) * 0.6f) + 30 * sinf(t * 70); }, [](float t, float* v) { v[0] = 330; v[1] = 2300; v[2] = 3000; (void)t; }, 0.05f);
        voice(S_MOO, 0.9f, [](float t) { return 120 - 25 * t + 4 * sinf(t * 30); }, [](float t, float* v) { float k = tmin(1.0f, t * 3); v[0] = lerpf(300, 600, k); v[1] = lerpf(650, 1000, k); v[2] = 2400; }, 0.08f);
        voice(S_QUACK, 0.22f, [](float t) { return 420 - 200 * t; }, [](float t, float* v) { v[0] = 700; v[1] = 1400 + 600 * t; v[2] = 2800; }, 0.4f);
        voice(S_MEOW, 0.5f, [](float t) { return 520 + 200 * sinf(PI * t / 0.5f); }, [](float t, float* v) { float k = t / 0.5f; v[0] = k < 0.3f ? 330 : lerpf(330, 800, (k - 0.3f) * 2); v[1] = k < 0.3f ? 2300 : lerpf(2300, 1100, tmin(1.0f, (k - 0.3f) * 1.5f)); v[2] = 2900; }, 0.05f);
        { const float notes[6] = { 0, 4, 7, 12, 7, 12 }; const float at[6] = { 0, 0.09f, 0.18f, 0.27f, 0.42f, 0.5f }; float ph[6] = {};
          make(S_FANFARE, 1.4f, [&](float t) { float x = 0; for (int i = 0; i < 6; i++) { float tt = t - at[i]; if (tt < 0) continue; float f = 523.25f * powf(2, (notes[i] + 5) / 12.0f); ph[i] += f / RATE; float sq = (ph[i] - floorf(ph[i])) < 0.5f ? 0.5f : -0.5f; x += (sinf(2 * PI * ph[i]) * 0.7f + sq * 0.25f + sinf(2 * PI * ph[i] * 2.76f) * 0.25f * expf(-tt * 9)) * expf(-tt * (i == 5 ? 2.5f : 7)) * tmin(1.0f, tt * 300); } return x; }); }
        make(S_WHOOSH, 0.5f, [&](float t) { float x = n(); float f = 0.03f + 0.3f * sinf(PI * t / 0.5f); a += (x - a) * f; b += (a - b) * f; return (a - b * 0.5f) * sinf(PI * t / 0.5f); }); a = b = 0;
        make(S_TICK, 0.05f, [&](float t) { return sinf(2 * PI * 1200 * t) * expf(-t * 90); });
        make(S_PLINK, 0.3f, [&](float t) { return (sinf(2 * PI * 1568 * t) + 0.4f * sinf(2 * PI * 1568 * 2.76f * t)) * expf(-t * 14); });
        // the Mayor's voice: a short nasal "wak" with a random vowel each time it is resampled
        voice(S_BABBLE, 0.11f, [](float t) { return 230 + 120 * sinf(t * 28); }, [](float t, float* v) { float k = tmin(1.0f, t * 25); v[0] = lerpf(300, 750, k); v[1] = lerpf(900, 1500, k); v[2] = 2700; }, 0.25f);
        { float ph[4] = {}; make(S_NEW, 0.9f, [&](float t) { float x = 0; static const float nn[4] = { 12, 16, 19, 24 }; for (int i = 0; i < 4; i++) { float tt = t - i * 0.06f; if (tt < 0) continue; float f = 523.25f * powf(2, (nn[i] + 5 - 12) / 12.0f); ph[i] += f / RATE; x += (sinf(2 * PI * ph[i]) + 0.4f * sinf(2 * PI * ph[i] * 2.76f) * expf(-tt * 8)) * expf(-tt * 4) * tmin(1.0f, tt * 400); } return x; }); }
        make(S_SPARKLE, 0.8f, [&](float t) { float x = 0; for (int i = 0; i < 6; i++) { float tt = t - i * 0.07f; if (tt < 0) continue; float f = 1800 + i * 330; x += sinf(2 * PI * f * tt) * expf(-tt * 9); } return x; });
        { float ph = 0; make(S_SAD, 1.6f, [&](float t) { int k = tmin(3, (int)(t / 0.35f)); float base[4] = { 0, -1, -2, -3 }; float f = 233.0f * powf(2, base[k] / 12.0f) * (1 + (k == 3 ? 0.03f * sinf(t * 35) : 0)); ph += f / RATE; float saw = (ph - floorf(ph)) * 2 - 1; float tt = t - k * 0.35f; float e = tmin(1.0f, tt * 30) * (k == 3 ? expf(-(tt) * 1.5f) : expf(-tt * 3)); a += (saw - a) * 0.12f; return a * e; }); a = 0; }
        make(S_DING, 0.6f, [&](float t) { return (sinf(2 * PI * 1318 * t) + 0.5f * sinf(2 * PI * 1975 * t)) * expf(-t * 6); });
        make(S_SPLAT, 0.25f, [&](float t) { b += (n() - b) * 0.15f; float f = 300 * expf(-t * 10); a += f / RATE; return b * expf(-t * 18) * 2 + sinf(2 * PI * a) * expf(-t * 12); }); a = b = 0;
        { float ph[3] = {}; make(S_START, 0.9f, [&](float t) { float x = 0; for (int i = 0; i < 3; i++) { float tt = t - i * 0.12f; if (tt < 0) continue; float f = 392.0f * powf(2, (i * 4 + 5) / 12.0f) ; ph[i] += f / RATE; x += sinf(2 * PI * ph[i]) * expf(-tt * 5) * tmin(1.0f, tt * 300); } return x; }); }
        // --- the second batch: animal noises, clangs and squelches
        voice(S_HONK, 0.35f, [](float t) { return 330 - 60 * t + 15 * sinf(t * 60); }, [](float t, float* v) { v[0] = 650; v[1] = 1200; v[2] = 2600; (void)t; }, 0.55f);
        make(S_SQUISH, 0.3f, [&](float t) { float f = 90 + 500 * t; a += f / RATE; b += (n() - b) * 0.3f; return (sinf(2 * PI * a + sinf(2 * PI * a * 3) * 2.5f) * 0.8f + b * 0.5f) * sinf(PI * t / 0.3f) * expf(-t * 4); }); a = b = 0;
        make(S_CLANG, 0.7f, [&](float t) { static const float pr[5] = { 1, 2.32f, 3.17f, 4.6f, 5.9f }; float x = 0; for (int i = 0; i < 5; i++) x += sinf(2 * PI * 420 * pr[i] * t) * expf(-t * (5 + i * 3)) / (1 + i * 0.6f); return x * tmin(1.0f, t * 800); });
        make(S_BLUB, 0.35f, [&](float t) { float x = 0; for (int i = 0; i < 3; i++) { float tt = t - i * 0.09f; if (tt < 0) continue; float f = 300 + i * 120 + 1400 * tt; x += sinf(2 * PI * f * tt) * expf(-tt * 25); } return x; });
        make(S_BEEP, 0.3f, [&](float t) { float f = t < 0.12f ? 880 : 1320; float sq = sinf(2 * PI * f * t) > 0 ? 1.0f : -1.0f; return sq * 0.5f * (t < 0.11f || t > 0.14f ? 1.0f : 0.0f) * expf(-t * 4); });
        make(S_CHEER, 1.1f, [&](float t) { b += (n() - b) * 0.25f; a += (b - a) * 0.08f; float sw = 0; for (int i = 0; i < 6; i++) sw += sinf(2 * PI * (500 + i * 170 + 60 * sinf(t * (7 + i))) * t) * 0.05f; return ((b - a) * 1.6f + sw) * sinf(PI * tmin(1.0f, t / 1.1f)) ; }); a = b = 0;
        voice(S_BARK, 0.2f, [](float t) { return 420 - 700 * t; }, [](float t, float* v) { v[0] = 800; v[1] = 1300; v[2] = 2500; (void)t; }, 0.6f);
        voice(S_OINK, 0.32f, [](float t) { return 150 + 50 * sinf(t * 25); }, [](float t, float* v) { v[0] = 500; v[1] = 900 + 300 * t; v[2] = 2200; }, 0.7f);
        voice(S_BAA, 0.6f, [](float t) { return 300 + 40 * sinf(t * 2 * PI * 9); }, [](float t, float* v) { v[0] = 750; v[1] = 1300; v[2] = 2600; (void)t; }, 0.15f);
        voice(S_ROAR, 0.9f, [](float t) { return 95 + 40 * sinf(PI * t / 0.9f) + 12 * sinf(t * 90); }, [](float t, float* v) { v[0] = 700; v[1] = 1100; v[2] = 2400; (void)t; }, 0.9f);
        make(S_ZAP, 0.4f, [&](float t) { float f = 1800 * expf(-t * 7) + 200; a += f / RATE; return ((a - floorf(a)) < 0.5f ? 0.5f : -0.5f) * expf(-t * 5); }); a = 0;
        make(S_CRINKLE, 0.3f, [&](float t) { b *= 0.97f; if (rnd01(r) < 0.004f) b = 0.4f + rnd01(r) * 0.6f; a += (n() - a) * 0.6f; return (n() - a) * b * sinf(PI * t / 0.3f); }); a = b = 0;
        make(S_SLURP, 0.5f, [&](float t) { float f = 180 + 300 * t + 80 * sinf(t * 60); a += f / RATE; b += (n() - b) * 0.2f; return (sinf(2 * PI * a) * 0.6f + b * 0.6f) * sinf(PI * t / 0.5f); }); a = b = 0;
        make(S_BOOP, 0.18f, [&](float t) { float f = 700 - 1500 * t; a += f / RATE; return sinf(2 * PI * a) * expf(-t * 14) * tmin(1.0f, t * 500); }); a = 0;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2];
        float mv = musVol, rl = roll, rp = rollPitch;
        { int ws = wantStyle; if (ws != mus.style || wantSeed != mus.seed) { mus.setStyle(ws, wantSeed); musGain = 0; } }
        for (int i = 0; i < N; i++) {
            musGain +=(mv - musGain) * 0.0005f; float L = 0, R = 0; mus.sample(L, R); m[i * 2] = L * musGain * 0.55f; m[i * 2 + 1] = R * musGain * 0.55f;
            if (rl > 0.001f) { float x = n(); rl1 += (x - rl1) * 0.02f * rp; rl2 += (rl1 - rl2) * 0.05f; crk *= 0.993f; if (rnd01(r) < 0.0012f * rl) crk = 0.3f + rnd01(r) * 0.7f; float s = (rl1 * 0.5f + (rl1 - rl2) * 0.3f) * rl * 0.35f + n() * crk * 0.04f * rl; m[i * 2] += s; m[i * 2 + 1] += s; }
        }
        EnterCriticalSection(&cs);
        float sv = sfxVol;
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l * sv; m[i * 2 + 1] += x * v.r * sv; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i] * 0.9f; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        ok = false; quit = false; InitializeCriticalSection(&cs); synth(); mus.reset();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain, float rate = 1, float pan = 0) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; pan = clampf(pan, -1, 1); v.l = gain * sqrtf(0.5f * (1 - pan)) * 1.41f; v.r = gain * sqrtf(0.5f * (1 + pan)) * 1.41f; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};
