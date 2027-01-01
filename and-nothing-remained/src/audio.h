// audio.h - every sound is synthesised at startup, kept at 22050 Hz and 8 bit (gunsound.h) and mixed by hand into waveOut.
// Sound travels at 343 m/s here: you see the tracer, then the crack reaches you, then the report.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_RIFLE, S_GLOCK, S_GLOCKS, S_MOSSBERG, S_MP5, S_MP5S, S_M24, S_COLT, S_PUMP, S_CRACK,   /* the ones with an S at the end: with a suppressor */ S_WHIZ, S_THUD, S_STONE, S_FLESH, S_STEP0, S_STEP1, S_STEP2, S_BOLT, S_MAGOUT, S_MAGIN, S_DRY, S_KILL, S_DEATH, S_UI, S_SCOPE, S_SPAWN,
    S_THUNDER, S_ZAP, S_CRACKLE, S_BUZZ, S_BOOM, S_HOOK, S_SIZZLE, S_WIRE, S_DASH, S_POP, S_THROW, S_CHING, S_PIP, S_TONE, S_SNOW, S_DOOR, S_SQUEAK, S_GROWL, S_BARK, S_YELP, S_ALARM, S_HATCH, S_GLITCH, S_ROAR, S_IMPACT, S_ITS, S_CLANG, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r, lp, zl; int delay, chan; float cut; };   // chan: only one voice at a time on each, 0 as many as you like. cut: 1, or on its way to 0 because another one took its place
    std::vector<float> snd[S_COUNT], raw[S_COUNT];   /* raw: as synthesized. snd: as kept and played, see gunsound.h */ std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume; float wind, w1, w2, w3, gust; u32 r; volatile float breath; float brPhase;
    volatile float fall = 0; float fl1 = 0, fl2 = 0, fl3 = 0;   // fall: the roar around the capsule on its way down
    volatile float muffle = 0;   // 0..1: how much roof is between you and the rain
    volatile float rain, ski, statik, windK; float rn1, rn2, sk1, sk2, crk, skPh;   // beds that run under everything: rain, skis on snow, static before a strike

    float n() { return rnd01(r) * 2 - 1; }
#include "gunsound.h"
    template<class F> void make(int id, float secs, F f) { raw[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < raw[id].size(); i++) raw[id][i] = f(i / (float)RATE); level(raw[id]); }
    void synth() {
        r = 99991; float a = 0, b = 0, c = 0;
        make(S_RIFLE, 2.4f, [&](float t) { float x = n(); a += (x - a) * 0.55f; b += (x - b) * (0.03f + 0.22f * expf(-t * 9)); c += (x - c) * 0.012f; return a * expf(-t * 55) * 1.5f + b * expf(-t * 7.5f) * 2.0f + c * expf(-t * 2.0f) * 3.4f + sinf(2 * PI * (38 * t + 5 * (1 - expf(-t * 30)))) * expf(-t * 11) * 0.9f; }); a = b = c = 0;
        { int k = 0; const GunTone* g = tones(k); for (int i = 0; i < k; i++) shotSound(g[i]); metal(); }
        make(S_CRACK, 0.35f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return (x - a) * expf(-t * 160) * 2.2f + a * expf(-t * 22) * 0.6f; }); a = b = 0;
        make(S_WHIZ, 0.4f, [&](float t) { float x = n(), f = 0.35f - t * 0.6f; a += f * (x - a - b * 0.25f); b += f * a; return (a * 0.6f + sinf(2 * PI * (1900 * t - 1800 * t * t)) * 0.12f) * sinf(PI * tmin(1.0f, t / 0.4f)); }); a = b = 0;
        make(S_THUD, 0.3f, [&](float t) { a += (n() - a) * 0.09f; return a * expf(-t * 24) * 3 + sinf(2 * PI * 70 * t) * expf(-t * 40); }); a = 0;
        make(S_STONE, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.4f; return (x - a) * expf(-t * 60) + sinf(2 * PI * (2600 * t - 900 * t * t)) * expf(-t * 11) * 0.3f; }); a = 0;
        make(S_FLESH, 0.3f, [&](float t) { a += (n() - a) * 0.16f; return a * expf(-t * 20) * 2 * (1 + 0.6f * sinf(t * 300)) + sinf(2 * PI * 95 * t * (1 - t)) * expf(-t * 26); });
        for (int k = 0; k < 3; k++) { a = b = 0; make(S_STEP0 + k, 0.22f, [&](float t) { float x = n(); a += (x - a) * (0.16f + k * 0.05f); b += (a - b) * 0.04f; return (a - b) * (expf(-t * 38) + 0.5f * expf(-fabsf(t - 0.07f - k * 0.01f) * 70)) + (n() * 0.1f) * expf(-t * 20); }); }
        auto click = [&](float t, float t0, float f, float d) { t -= t0; return t < 0 ? 0.0f : (n() * 0.7f + sinf(2 * PI * f * t) * 0.6f + sinf(2 * PI * f * 2.76f * t) * 0.3f) * expf(-t * d); };
        make(S_SCOPE, 0.35f, [&](float t) { return sinf(2 * PI * (900 + 5200 * t) * t) * 0.25f * tmin(1.0f, t * 12) * expf(-t * 9) + click(t, 0, 3000, 180) * 0.7f; });
        make(S_KILL, 0.9f, [&](float t) { return (sinf(2 * PI * 196 * t) + 0.6f * sinf(2 * PI * 293.7f * t) + 0.3f * sinf(2 * PI * 587 * t) * expf(-t * 6)) * expf(-t * 4.5f) * tmin(1.0f, t * 200); });
        make(S_DEATH, 2.6f, [&](float t) { a += (n() - a) * 0.02f; return (sinf(2 * PI * 55 * t) + 0.7f * sinf(2 * PI * 58.3f * t) + 0.4f * sinf(2 * PI * 110.5f * t)) * expf(-t * 1.5f) * tmin(1.0f, t * 60) + a * 3 * expf(-t * 2); });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 420 * t) * expf(-t * 60); }); make(S_SPAWN, 1.6f, [&](float t) { a += (n() - a) * (0.01f + 0.05f * t); return a * sinf(PI * t / 1.6f); });
        a = b = c = 0; make(S_THUNDER, 5.0f, [&](float t) { float x = n(); a += (x - a) * 0.012f; b += (a - b) * 0.05f; c += (x - c) * 0.2f; float roll = 0.55f + 0.45f * sinf(t * 7.3f + sinf(t * 2.1f) * 3) * sinf(t * 3.1f + 1); return b * 9 * roll * expf(-t * .75f) * tmin(1.0f, t * 6) + (x - c) * expf(-t * 18) * 0.5f + a * 2.5f * expf(-t * 4); });
        a = b = 0; make(S_ZAP, 0.9f, [&](float t) { float x = n(); a += (x - a) * 0.6f; b += (x - b) * 0.08f; return (x - a) * expf(-t * 25) * 1.5f + b * expf(-t * 6) * 2.4f + (rnd01(r) < 0.02f * expf(-t * 8) ? n() * 3 : 0); });
        a = 0; make(S_CRACKLE, 0.14f, [&](float t) { float x = n(); a *= 0.995f; if (rnd01(r) < 0.012f) a = 0.5f + rnd01(r); return x * a * (1 - t / 0.14f); });
        a = b = 0; make(S_BUZZ, 0.26f, [&](float t) { float ph = t * 212, saw = (ph - floorf(ph)) * 2 - 1, ph2 = t * 427.5f, s2 = (ph2 - floorf(ph2)) * 2 - 1; a += (saw * .6f + s2 * .4f - a) * 0.25f; return (a + n() * .08f) * tmin(1.0f, t * 120) * (0.85f + 0.15f * sinf(t * 2 * PI * 31)); });
        a = b = c = 0; make(S_BOOM, 2.6f, [&](float t) { float x = n(); a += (x - a) * (0.05f + 0.5f * expf(-t * 30)); b += (x - b) * 0.015f; return a * expf(-t * 5) * 2 + b * expf(-t * 1.6f) * 6 + sinf(2 * PI * (45 * t + 8 * (1 - expf(-t * 20)))) * expf(-t * 6) * 1.2f; });
        a = 0; make(S_HOOK, 0.4f, [&](float t) { float x = n(), f = 0.05f + 0.5f * t; a += (x - a) * f; return a * sinf(PI * tmin(1.0f, t / 0.25f)) * 0.8f + click(t, .25f, 2200, 70) * 1.2f; });
        a = b = 0; make(S_SIZZLE, 0.4f, [&](float t) { float x = n(); a += (x - a) * 0.7f; b *= 0.99f; if (rnd01(r) < 0.004f) b = 1; return (x - a) * (0.4f + b) * sinf(PI * t / 0.4f); });
        a = b = 0; make(S_DASH, 0.45f, [&](float t) { float x = n(), f = 0.04f + 0.4f * expf(-t * 9); a += (x - a) * f; b += (a - b) * 0.2f; return (a - b * .6f) * sinf(PI * tmin(1.0f, t / 0.45f)) * expf(-t * 4) * 1.4f + sinf(2 * PI * (90 - 40 * t) * t) * expf(-t * 18) * .5f; });
        a = b = 0; make(S_POP, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.75f; b += (x - b) * 0.12f; return (x - a * .3f) * expf(-t * 90) * 2.4f + b * expf(-t * 30) * 1.6f + sinf(2 * PI * (180 - 120 * t) * t) * expf(-t * 45) * .6f; });   // a balloon going: a sharp bang and a rubbery flap
        a = b = 0; make(S_THROW, 0.3f, [&](float t) { float x = n(), f = 0.05f + 0.5f * sinf(PI * tmin(1.0f, t / 0.18f)); a += (x - a) * f; b += (a - b) * 0.3f; return (a - b) * sinf(PI * tmin(1.0f, t / 0.3f)) * 1.3f; });   // a blade cutting the air
        make(S_CHING, 0.5f, [&](float t) { return (sinf(2 * PI * 2093 * t) * .5f + sinf(2 * PI * 2637 * t) * .35f + sinf(2 * PI * 3136 * t) * .3f * expf(-t * 4)) * expf(-t * 6) * tmin(1.0f, t * 300); });   // the gold one: a bright chime
        make(S_CLANG, 0.6f, [&](float t) { static const float F[6] = { 523, 847, 1391, 1979, 2893, 4130 }; float s = 0; for (int i = 0; i < 6; i++) s += sinf(2 * PI * F[i] * t + i * 1.7f) * (.42f - i * .05f) * expf(-t * (5 + i * 4.5f)); return s * .8f + n() * expf(-t * 160) * .9f; });   // a ball of steel on something hard: partials that don't fit together
        // the TV station: 1 kHz line-up tone through a small speaker (three short pips, then the long one), and an empty channel's hiss
        auto line = [&](float t) { return (sinf(2 * PI * 1000 * t) + .10f * sinf(2 * PI * 3000 * t) + .03f * sinf(2 * PI * 60 * t)) * tmin(1.0f, t * 500) * (1 + .02f * sinf(2 * PI * 6 * t)) + n() * .012f; };
        make(S_PIP, 0.11f, line); make(S_TONE, 0.60f, line); a = b = 0; make(S_SNOW, 0.34f, [&](float t) { float x = n(); a += (x - a) * 0.55f; b += (a - b) * 0.04f; return (a - b) * tmin(1.0f, t * 300); });
        a = b = c = 0; make(S_DOOR, 1.6f, [&](float t) { float creak = 0; if (t > .12f && t < 1.0f) { float f = 300 + 180 * sinf(t * 9); c += f / RATE; creak = ((c - floorf(c)) < .12f ? 1.0f : -.1f) * .35f * sinf(PI * (t - .12f) / .88f); } return click(t, 0, 1400, 60) + creak + click(t, 1.15f, 160, 10) * 1.6f; });   // ../mindfuck-sp's door
        a = b = c = 0; make(S_SQUEAK, 0.26f, [&](float t) {   // a rat: two short chirps, the second one higher, with a rasp in them
            const float q = t < .11f ? t / .11f : (t - .14f) / .12f; if (q < 0 || q > 1) return 0.0f; const float f = (t < .11f ? 2100 : 2500) + 1500 * sinf(PI * q) + 260 * sinf(t * 2 * PI * 95); c += f / RATE; float x = n(); a += (x - a) * .5f; const float s = sinf(2 * PI * c); return (s / (.35f + fabsf(s)) + .35f * sinf(4 * PI * c) + (x - a) * .5f) * powf(sinf(PI * q), .7f); });
        // the dogs: a rough buzz out of the throat, through two resonances of a mouth
        { float ph = 0, u1 = 0, u2 = 0, v1 = 0, v2 = 0, jit = 0; auto mouth = [&](float x, float f1, float f2) { const float r1 = .982f, r2 = .972f, y = x + 2 * r1 * cosf(2 * PI * f1 / RATE) * u1 - r1 * r1 * u2, z = x + 2 * r2 * cosf(2 * PI * f2 / RATE) * v1 - r2 * r2 * v2; u2 = u1; u1 = y; v2 = v1; v1 = z; return y * .05f + z * .06f; }; auto throat = [&](float f, float rough) { ph += f * (1 + jit) / RATE; if (ph >= 1) { ph -= 1; jit = n() * rough; } return (ph < .35f ? 1 - ph / .35f * 2.0f : -1.0f) + .5f; }; auto fresh = [&]() { ph = u1 = u2 = v1 = v2 = jit = 0; };
            make(S_GROWL, 1.0f, [&](float t) { const float e = sinf(PI * powf(t, .7f)), x = throat(66 + 20 * sinf(PI * t), .28f) * (.55f + .45f * sinf(t * 2 * PI * 27)) + n() * .35f * e; const float y = mouth(x, 430 + 160 * e, 1250) * e; return y / (.5f + fabsf(y)); }); fresh();
            make(S_BARK, 0.30f, [&](float t) { const float q = t / .30f, e = tmin(1.0f, t * 130) * expf(-tmax(0.0f, t - .09f) * 20), x = throat(190 + 210 * sinf(PI * tmin(1.0f, q * 1.7f)), .16f) * 1.2f + n() * (.45f + .8f * expf(-t * 60)); const float y = mouth(x, 640 + 260 * sinf(PI * tmin(1.0f, q * 1.6f)), 1650) * e; return y / (.35f + fabsf(y)) * tmin(1.0f, e * 3); }); fresh();
            make(S_YELP, 0.45f, [&](float t) { const float q = t / .45f, f = 620 + 900 * sinf(PI * powf(q, .6f)) * (1 - .35f * q); ph += f / RATE; const float s = sinf(2 * PI * ph) + .45f * sinf(4 * PI * ph + 1) + .25f * sinf(6 * PI * ph) + n() * .12f; return s / (.6f + fabsf(s)) * tmin(1.0f, t * 90) * powf(1 - q, .8f) * (.8f + .2f * sinf(t * 2 * PI * 43)); }); }
        a = b = 0; make(S_WIRE, 0.32f, [&](float t) { float x = n(); a += (x - a) * 0.5f; float f = 2900 + 600 * sinf(t * 40); return (x - a) * 0.6f * sinf(PI * t / 0.32f) + sinf(2 * PI * f * t) * 0.25f * expf(-t * 9) + click(t, 0, 3400, 90) * 0.5f; });
        // the capsule and "it"
        a = b = c = 0; make(S_ALARM, 1.1f, [&](float t) { const float q = fmodf(t, .55f), f = q < .28f ? 620.0f : 465.0f; c += f / RATE; const float s = c - floorf(c) < .5f ? 1.0f : -1.0f; a += (s - a) * .25f; return a * .6f * tmin(1.0f, tmin(q, .55f - q) * 200) * (.9f + n() * .05f); });
        a = b = c = 0; make(S_HATCH, 2.4f, [&](float t) { float x = n(); a += (x - a) * .5f; b += (x - b) * .03f; const float hiss = (x - a) * expf(-tmax(0.0f, t - .25f) * 2.6f) * (t < .05f ? t * 20 : 1) * .9f; c += (38 + 22 * t) / RATE; const float grind = t > .5f && t < 1.75f ? (sinf(2 * PI * c) > .2f ? .5f : -.4f) * (.5f + n() * .5f) * sinf(PI * (t - .5f) / 1.25f) * .8f + b * 1.5f : 0; return click(t, 0, 420, 30) * 1.2f + click(t, .12f, 300, 26) + hiss + grind + click(t, .45f, 190, 14) * 1.3f; });
        a = b = c = 0; make(S_GLITCH, .42f, [&](float t) { static float held = 0, f = 300; const int k = (int)(t * 46); static int was = -1; if (k != was) { was = k; f = 90 + 2600 * rnd01(r) * rnd01(r); held = rnd01(r) < .22f ? 0.0f : .35f + .65f * rnd01(r); } c += f / RATE; const float s = c - floorf(c) < .5f ? 1.0f : -1.0f; return (s * .45f + n() * .35f) * held * tmin(1.0f, (.42f - t) * 14); });
        a = b = c = 0; make(S_ROAR, 4.0f, [&](float t) { float x = n(); a += (x - a) * (.02f + .02f * sinf(PI * t / 4)); b += (a - b) * .2f; return (b * 5 + (a - b) * 2) * sinf(PI * t / 4) * (.8f + .2f * sinf(t * 2 * PI * 11)); });
        a = b = c = 0; make(S_IMPACT, 3.0f, [&](float t) { float x = n(); a += (x - a) * .18f; b += (x - b) * .02f; c += (52 * expf(-t * 1.4f) + 24) / RATE; const float ring = (sinf(2 * PI * 173 * t) * .5f + sinf(2 * PI * 291 * t) * .35f + sinf(2 * PI * 437 * t) * .25f) * expf(-t * 2.6f); return sinf(2 * PI * c) * expf(-t * 2.1f) * 1.5f + (x - b) * expf(-t * 26) * 1.6f + a * expf(-t * 4) * 2.0f + ring * .45f + b * expf(-t * 1.1f) * 3; });
        a = b = c = 0; make(S_ITS, .12f, [&](float t) { const float f = 118 + 46 * sinf(t * 2 * PI * 17); c += f / RATE; const float q = c - floorf(c); float s = (q < .28f ? 1.0f : -.35f) + .5f * sinf(2 * PI * (540 + 900 * t) * t) * (q < .5f ? 1.0f : .3f); a += (s - a) * .30f; b += (a - b) * .02f; return floorf((a - b) * 5 + .5f) / 5 * tmin(1.0f, t * 160) * tmin(1.0f, (.12f - t) * 60) + n() * .05f; });
    }
    void quietBeds() { rain = ski = statik = fall = 0; windK = 1; rn1 = rn2 = sk1 = sk2 = crk = skPh = 0; }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2]; float gstep = 0.00002f;
        for (int i = 0; i < N; i++) {   // the wind never stops
            float x = n(); gust += (n() * 0.5f + 0.5f - gust) * gstep * 3; float f = 0.006f + 0.02f * gust; w1 += (x - w1) * f; w2 += (w1 - w2) * f * 1.6f; w3 += (x - w3) * 0.05f; wind = w2 * 0.45f + (w3 - w1) * 0.003f;
            brPhase += breath > 0 ? 1.0f / RATE : 0; float br = breath > 0 ? x * 0.006f * breath * tmax(0.0f, sinf(brPhase * 4.5f)) : 0; float wk = windK; m[i * 2] = wind * 0.75f * wk + br; m[i * 2 + 1] = wind * 0.65f * wk + w1 * 0.03f + br;
            if (rain > 0) { float y = n(); const float dull = muffle; rn1 += (y - rn1) * (0.35f - 0.29f * dull); rn2 += (rn1 - rn2) * 0.02f; float d = rnd01(r) < 0.0009f ? n() * 0.6f * (1 - dull) : 0; m[i * 2] += ((rn1 - rn2) * 0.10f + d * 0.15f) * rain; m[i * 2 + 1] += ((rn1 - rn2) * 0.09f + n() * 0.004f * (1 - dull)) * rain; }
            if (ski > 0) { float y = n(); skPh += 1.0f / RATE; sk1 += (y - sk1) * 0.22f; sk2 += (sk1 - sk2) * 0.05f; float s = (sk1 - sk2) * 0.22f * ski * (0.8f + 0.2f * sinf(skPh * 9)); m[i * 2] += s; m[i * 2 + 1] += s; }
            if (fall > 0) { float y = n(); fl1 += (y - fl1) * .012f; fl2 += (y - fl2) * .0025f; fl3 += 1.0f / RATE; if (fl3 > 60) fl3 -= 60; const float s = (fl1 * 1.1f + fl2 * 2.6f) * (.75f + .25f * sinf(fl3 * 2 * PI * 13)) * fall; m[i * 2] += s + (y - fl1) * .006f * fall; m[i * 2 + 1] += s * .96f + n() * .006f * fall; }
            if (statik > 0) { crk *= 0.996f; if (rnd01(r) < 0.0025f * statik) crk = 0.4f + rnd01(r); float s = x * crk * 0.35f * statik; m[i * 2] += s; m[i * 2 + 1] += s * 0.9f; }
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p >= s.size() || v.cut <= 0) { done = true; break; } if (v.cut < 1) v.cut -= 1 / 90.0f; float x = s[p] * v.cut; v.zl += (x - v.zl) * v.lp; m[i * 2] += v.zl * v.l; m[i * 2 + 1] += v.zl * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.6f) * 1.25f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    bool offline = false;   // recording a video: no device, the recorder pulls the mix itself, frame by frame
    void init(float vol, bool off = false) {
        ok = false; volume = vol; wind = w1 = w2 = w3 = 0; gust = 0.4f; quit = false; breath = 0; brPhase = 0; quietBeds(); InitializeCriticalSection(&cs); synth(); keptAs = -1; encode(0); if (off) { offline = ok = true; LOG("audio: offline, for the recorder"); return; } WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; if (offline) { ok = false; return; } quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float lp, float rate, float delay, int chan = 0) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate * srate / RATE; v.l = l; v.r = rr; v.lp = lp; v.zl = 0; v.delay = (int)(delay * RATE); v.chan = chan; v.cut = 1; EnterCriticalSection(&cs); if (chan) for (auto& q : voices) if (q.chan == chan && q.cut >= 1) q.cut = .99f; if (voices.size() < 72) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, 1, rate, 0); }
    // rel: source relative to the listener, right: listener's right, ref: distance at which it has dropped to half
    void at(int id, vec3 rel, vec3 right, float gain, float ref, float rate = 1) {
        float d = len(rel), g = gain * ref / (ref + d); if (g < 0.004f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.75f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1.0f + d * 0.018f), 0.06f, 1), rate, d / 343.0f);
    }
};
