// audio.h - every sound is synthesised at startup and mixed by hand into waveOut, with hangtown's live jungle (jungle.h)
// underneath. Beds that never stop: wind that follows your speed, and the hiss of skis on snow.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
#include <xmmintrin.h>
#include "jungle.h"

enum Snd { S_RIFLE, S_BOLT, S_MAGOUT, S_MAGIN, S_DRY, S_GIB, S_BONES, S_KILL, S_HEAD, S_THROW, S_SNOWHIT, S_HURT, S_WHIZ, S_JUMP, S_LAND,
    S_CRASH, S_TRICK, S_COMBO, S_BANK, S_DROP, S_TREE, S_UI, S_SCOPE, S_STREAK, S_PUFF, S_OVER, S_START, S_SPLAT,
    S_AK, S_RPG, S_BOOM, S_FLAME, S_SWING, S_CHOP, S_SWITCH, S_FLESH, S_IGNITE, S_SAW, S_SAWCUT, S_MINI, S_SPIN, S_SPECIAL, S_GRIND, S_ENGINE, S_ROTOR, S_GROWL, S_HOWL, S_RUMBLE, S_BLAZE, S_FALLING, S_HORN, S_BELL, S_ICE, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r, lp, zl; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th;
    volatile bool quit; bool ok; volatile float volume, musicVol, speed, carve, onGround; float w1, w2, w3, gust, sk1, sk2, skPh, cv1; u32 r; Jungle jungle;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); normalise(id);
    }
    void normalise(int id) { float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 400.0f); snd[id][i] *= e / pk; } }
    // mountain echoes: delayed, darker copies
    void echo(int id, float delay, float gain, float lp) {
        std::vector<float>& s = snd[id]; int d = (int)(delay * RATE); float z = 0; std::vector<float> src = s;
        for (size_t i = d; i < s.size(); i++) { z += (src[i - d] - z) * lp; s[i] += z * gain; } normalise(id);
    }
    void synth() {
        r = 99991; float a = 0, b = 0, c = 0, d = 0;
        // the rifle: a hard supersonic crack, a chest-hitting boom that drops in pitch, a long tail, then the valley answers twice
        make(S_RIFLE, 3.2f, [&](float t) {
            float x = n(); a += (x - a) * 0.6f; b += (x - b) * (0.03f + 0.25f * expf(-t * 12)); c += (x - c) * 0.010f;
            float crack = (x - a) * expf(-t * 170) * 2.4f, body = a * expf(-t * 45) * 1.3f + b * expf(-t * 8) * 2.4f;
            float boom = sinf(2 * PI * (40 * t + 10 * (1 - expf(-t * 24)))) * expf(-t * 8) * 2.0f, tail = c * expf(-t * 2.0f) * 4.2f;
            float v = crack + body + boom + tail; return v / (1 + fabsf(v) * 0.4f); });
        echo(S_RIFLE, 0.38f, 0.42f, 0.18f); echo(S_RIFLE, 0.91f, 0.25f, 0.08f); a = b = c = 0;
        auto click = [&](float t, float t0, float f, float dk) { t -= t0; return t < 0 ? 0.0f : (n() * 0.7f + sinf(2 * PI * f * t) * 0.6f + sinf(2 * PI * f * 2.76f * t) * 0.3f) * expf(-t * dk); };
        make(S_BOLT, 0.5f, [&](float t) { return click(t, 0, 1900, 90) + click(t, .10f, 1300, 70) + 0.08f * n() * (t > .12f && t < .28f ? 1 : 0) + click(t, .29f, 1500, 60) * 1.2f + click(t, .38f, 2300, 110); });
        make(S_MAGOUT, 0.3f, [&](float t) { return click(t, 0, 1700, 90) + click(t, .10f, 700, 50); });
        make(S_MAGIN, 0.4f, [&](float t) { return click(t, 0, 600, 60) + click(t, .14f, 1500, 70) * 1.3f + click(t, .26f, 2100, 90); });
        make(S_DRY, 0.08f, [&](float t) { return click(t, 0, 2600, 160); });
        // a body coming apart: a deep wet thump, a spray, and bones snapping in it
        make(S_GIB, 1.4f, [&](float t) {
            float x = n(); a += (x - a) * 0.22f; b += (x - b) * 0.05f; if (rnd01(r) < 0.012f * expf(-t * 7)) c = 0.6f + rnd01(r); c *= 0.985f;
            float thump = sinf(2 * PI * (50 * t + 16 * (1 - expf(-t * 28)))) * expf(-t * 7) * 2.2f;
            float wet = a * expf(-t * 9) * (1 + 0.9f * sinf(t * 240 + sinf(t * 37) * 4)) * 1.6f, gush = b * expf(-t * 3.2f) * 2.2f;
            float bone = (x - a) * c * 1.4f; float drip = (t > 0.25f && rnd01(r) < 0.002f) ? n() * 0.8f : 0;
            float v = thump + wet + gush + bone + drip; return tanhf(v * 1.3f); }); a = b = c = 0;
        make(S_BONES, 0.5f, [&](float t) { float x = n(); if (rnd01(r) < 0.004f) c = 0.5f + rnd01(r); c *= 0.97f; a += (x - a) * 0.5f; return (x - a) * c * 1.5f + click(t, 0, 900, 50) * 0.6f; }); a = c = 0;
        // the kill confirm: a distorted 808 drop that you feel more than hear
        make(S_KILL, 0.9f, [&](float t) { float s = sinf(2 * PI * (46 * t + 34 * (1 - expf(-t * 38)))) * expf(-t * 4.2f); float k = click(t, 0, 3200, 300) * 0.5f; return tanhf(s * 3.2f) * 0.9f + k; });
        make(S_HEAD, 0.7f, [&](float t) { static const float F[4] = { 1840, 2790, 4130, 5570 }, D[4] = { 9, 12, 18, 26 }; float v = 0; for (int i = 0; i < 4; i++) v += sinf(2 * PI * F[i] * t) * expf(-t * D[i]) * (0.5f - i * 0.1f); return v + click(t, 0, 2500, 120) * 0.8f; });
        make(S_THROW, 0.32f, [&](float t) { float x = n(), f = 0.05f + 0.35f * sinf(PI * t / 0.32f); a += (x - a) * f; b += (a - b) * 0.1f; return (a - b) * sinf(PI * t / 0.32f); }); a = b = 0;
        make(S_SNOWHIT, 0.35f, [&](float t) { float x = n(); a += (x - a) * 0.18f; b += (x - b) * 0.6f; return a * expf(-t * 22) * 2 + (x - b) * expf(-t * 60) * 0.5f + sinf(2 * PI * 85 * t) * expf(-t * 30); }); a = b = 0;
        make(S_HURT, 0.6f, [&](float t) { float x = n(); a += (x - a) * 0.2f; float ph = t * (150 - 40 * t), saw = (ph - floorf(ph)) * 2 - 1; b += (saw - b) * 0.12f;
            return a * expf(-t * 18) * 1.8f + sinf(2 * PI * (60 * t + 6 * (1 - expf(-t * 30)))) * expf(-t * 10) * 1.5f + b * expf(-t * 7) * 0.9f * tmin(1.0f, t * 40); }); a = b = 0;
        make(S_WHIZ, 0.45f, [&](float t) { float x = n(), f = 0.25f - t * 0.4f; a += f * (x - a - b * 0.25f); b += f * a; return a * sinf(PI * tmin(1.0f, t / 0.45f)) * 0.8f; }); a = b = 0;
        make(S_JUMP, 0.25f, [&](float t) { float x = n(); a += (x - a) * (0.4f - t); return click(t, 0, 1200, 80) + a * expf(-t * 20) * 0.8f + sinf(2 * PI * (300 + 600 * t) * t) * expf(-t * 25) * 0.3f; }); a = 0;
        make(S_LAND, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.15f; b += (x - b) * 0.5f; return a * expf(-t * 14) * 2 + (x - b) * expf(-t * 35) * 0.6f + sinf(2 * PI * (55 * t + 5 * (1 - expf(-t * 30)))) * expf(-t * 12) * 1.4f; }); a = b = 0;
        make(S_CRASH, 1.6f, [&](float t) { float x = n(); a += (x - a) * 0.12f; float hits = 0; static const float T[5] = { 0, .18f, .41f, .63f, .95f }; for (int i = 0; i < 5; i++) { float u = t - T[i]; if (u > 0) hits += sinf(2 * PI * 60 * u) * expf(-u * 14) * (1.2f - i * 0.18f); }
            return a * expf(-t * 2.5f) * 1.8f + hits * 1.6f; }); a = 0;
        auto bell = [&](float t, float t0, float f, float dk) { t -= t0; return t < 0 ? 0.0f : (sinf(2 * PI * f * t) + 0.4f * sinf(2 * PI * f * 2.01f * t) * expf(-t * 8) + 0.2f * sinf(2 * PI * f * 3.02f * t) * expf(-t * 14)) * expf(-t * dk) * tmin(1.0f, t * 400); };
        // the musical rewards are in C minor (the music is always minor); ui() moves them into the track's key
        make(S_TRICK, 0.8f, [&](float t) { return bell(t, 0, 1244.5f, 6) + bell(t, 0.07f, 1864.7f, 5); });
        make(S_COMBO, 0.16f, [&](float t) { float ph = 660 * t, sq = (ph - floorf(ph)) < 0.5f ? 1.0f : -1.0f; return sq * expf(-t * 22) * 0.6f + sinf(2 * PI * 1320 * t) * expf(-t * 30) * 0.5f; });
        make(S_BANK, 1.2f, [&](float t) { return bell(t, 0, 1046.5f, 5) + bell(t, .06f, 1244.5f, 5) + bell(t, .12f, 1568, 5) + bell(t, .18f, 2093, 4) * 1.2f + n() * 0.05f * expf(-t * 3) * tmin(1.0f, t * 5); });
        make(S_DROP, 0.7f, [&](float t) { float ph = (420 * t - 260 * t * t), saw = (ph - floorf(ph)) * 2 - 1; a += (saw - a) * 0.2f; return a * expf(-t * 3.5f) + n() * 0.1f * expf(-t * 6); }); a = 0;
        make(S_TREE, 0.5f, [&](float t) { return (sinf(2 * PI * 170 * t) * 0.8f + sinf(2 * PI * 263 * t) * 0.5f + sinf(2 * PI * 410 * t) * 0.3f) * expf(-t * 16) + click(t, 0, 900, 70); });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 880 * t) * expf(-t * 60); });
        make(S_SCOPE, 0.3f, [&](float t) { return sinf(2 * PI * (700 + 4200 * t) * t) * 0.25f * tmin(1.0f, t * 12) * expf(-t * 9) + click(t, 0, 3000, 180) * 0.7f; });
        make(S_STREAK, 0.7f, [&](float t) { return bell(t, 0, 784, 7) + bell(t, .05f, 932.3f, 7) + bell(t, .10f, 1174.7f, 7) + bell(t, .15f, 1568, 6) + bell(t, .20f, 1864.7f, 5); });
        make(S_PUFF, 0.4f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return (x - a) * expf(-t * 80) * 1.5f + a * expf(-t * 12) * 1.2f; }); a = 0;
        make(S_OVER, 3.0f, [&](float t) { a += (n() - a) * 0.02f; return (sinf(2 * PI * 55 * t) + 0.7f * sinf(2 * PI * 58.3f * t) + 0.4f * sinf(2 * PI * 82.4f * t)) * expf(-t * 1.2f) * tmin(1.0f, t * 60) + a * 3 * expf(-t * 1.5f); }); a = 0;
        make(S_START, 1.4f, [&](float t) { float x = n(); a += (x - a) * (0.01f + 0.2f * t); float rise = a * tmin(1.0f, t / 0.9f) * (t < 0.9f ? 1.0f : expf(-(t - 0.9f) * 12)); float u = t - 0.9f; float hit = u > 0 ? tanhf(sinf(2 * PI * (48 * u + 30 * (1 - expf(-u * 40)))) * 3) * expf(-u * 5) : 0; return rise * 1.2f + hit; }); a = 0;
        make(S_SPLAT, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.3f; b += (a - b) * 0.08f; return (a - b) * expf(-t * 18) * (1 + sinf(t * 400)) + sinf(2 * PI * 120 * t * (1 - t)) * expf(-t * 25) * 0.6f; }); a = b = 0; (void)d;
        // AK: a shorter, snappier crack with a punchy low end and one slap back off the trees
        make(S_AK, 0.9f, [&](float t) {
            float x = n(); a += (x - a) * 0.5f; b += (x - b) * (0.05f + 0.3f * expf(-t * 30));
            float crack = (x - a) * expf(-t * 260) * 2.2f, body = a * expf(-t * 70) * 1.2f + b * expf(-t * 18) * 1.8f;
            float boom = sinf(2 * PI * (70 * t + 8 * (1 - expf(-t * 40)))) * expf(-t * 22) * 1.8f + click(t, 0.012f, 1400, 120) * 0.5f;
            float v = crack + body + boom; return v / (1 + fabsf(v) * 0.5f); });
        echo(S_AK, 0.27f, 0.22f, 0.14f); a = b = 0;
        // RPG: the pop of the launch charge, then the motor hissing away
        make(S_RPG, 1.3f, [&](float t) {
            float x = n(); a += (x - a) * 0.35f; b += (x - b) * 0.06f;
            float pop = sinf(2 * PI * (55 * t + 14 * (1 - expf(-t * 30)))) * expf(-t * 13) * 2.2f + (x - a) * expf(-t * 120) * 1.6f;
            float hiss = (a - b) * expf(-t * 1.8f) * 1.3f * tmin(1.0f, t * 25) * (1 + 0.3f * sinf(t * 90)); return tanhf(pop + hiss + b * expf(-t * 5) * 2); });
        a = b = 0;
        // the explosion: a sub drop you feel, a tearing crack, a long rolling rumble with debris in it, and the valley answering
        make(S_BOOM, 3.2f, [&](float t) {
            float x = n(); a += (x - a) * (0.05f + 0.5f * expf(-t * 20)); b += (x - b) * 0.012f; if (rnd01(r) < 0.02f * expf(-t * 3)) c = 0.4f + rnd01(r); c *= 0.99f;
            float sub = sinf(2 * PI * (30 * t + 42 * (1 - expf(-t * 16)))) * expf(-t * 3.2f) * 2.8f, crack = a * expf(-t * 9) * 3, rumble = b * expf(-t * 1.3f) * 7, deb = (x - a) * c * 0.5f * expf(-t * 1.5f);
            return tanhf((sub + crack + rumble + deb) * 1.25f); });
        echo(S_BOOM, 0.45f, 0.35f, 0.1f); echo(S_BOOM, 1.1f, 0.2f, 0.05f); a = b = c = 0;
        // one grain of flamethrower roar; re-triggered while the trigger is held
        make(S_FLAME, 0.42f, [&](float t) { float x = n(); a += (x - a) * 0.07f; b += (x - b) * 0.4f; float env = sinf(PI * t / 0.42f); float cr = rnd01(r) < 0.012f ? n() * 1.5f : 0;
            return (a * 2.6f + (b - a) * 0.35f + cr * 0.4f) * env; }); a = b = 0;
        make(S_SWING, 0.32f, [&](float t) { float x = n(), f = 0.06f + 0.32f * sinf(PI * t / 0.32f); a += f * (x - a - b * 0.3f); b += f * a; return a * sinf(PI * t / 0.32f); }); a = b = 0;
        // axe into a man: a heavy thunk, a crunch and a wet tear
        make(S_CHOP, 0.7f, [&](float t) { float x = n(); a += (x - a) * 0.25f; float th = sinf(2 * PI * (65 * t + 22 * (1 - expf(-t * 35)))) * expf(-t * 10) * 2.2f;
            float crunch = (x - a) * expf(-t * 28) * 1.7f, wet = a * expf(-t * 11) * (1 + sinf(t * 300 + sinf(t * 40) * 3)) * 1.2f; return tanhf((th + crunch + wet) * 1.4f); }); a = 0;
        make(S_SWITCH, 0.2f, [&](float t) { return click(t, 0, 1500, 90) + click(t, 0.07f, 950, 70) * 0.8f; });
        make(S_FLESH, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return a * expf(-t * 30) * 2 + sinf(2 * PI * 140 * t) * expf(-t * 35) + click(t, 0, 2200, 200) * 0.6f; }); a = 0;
        make(S_IGNITE, 0.8f, [&](float t) { float x = n(); a += (x - a) * (0.02f + 0.15f * tmin(1.0f, t * 8)); return a * tmin(1.0f, t * 20) * expf(-t * 3.5f) * 3 + sinf(2 * PI * (50 + 30 * t) * t) * expf(-t * 6); }); a = 0;
        // chainsaw: one grain of a two-stroke engine (a buzzing pulse train with chain rattle), re-triggered and re-pitched by the revs
        make(S_SAW, 0.16f, [&](float t) { float x = n(); float ph = 62 * t; float pulse = (ph - floorf(ph)) < 0.28f ? 1.0f : -0.35f; a += (pulse - a) * 0.35f; b += (x - b) * 0.5f;
            float ph2 = 124 * t, saw = (ph2 - floorf(ph2)) * 2 - 1; float env = sinf(PI * t / 0.16f); return (a * 1.4f + saw * 0.45f + (x - b) * 0.25f) * env; }); a = b = 0;
        // the saw biting meat and bone: a grinding chatter
        make(S_SAWCUT, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.4f; float ch = sinf(2 * PI * 95 * t) > 0.2f ? 1.0f : -1.0f; float th = sinf(2 * PI * (60 * t + 18 * (1 - expf(-t * 30)))) * expf(-t * 9) * 1.8f;
            return tanhf((th + (x - a) * ch * expf(-t * 5) * 1.6f + a * expf(-t * 8) * (1 + sinf(t * 330)) * 1.2f) * 1.5f); }); a = 0;
        // minigun: a tight, short shot with a solid low thump (fired 25+ times a second)
        make(S_MINI, 0.22f, [&](float t) { float x = n(); a += (x - a) * 0.5f; b += (x - b) * 0.08f;
            float v = (x - a) * expf(-t * 320) * 2 + a * expf(-t * 90) * 1.1f + b * expf(-t * 30) * 1.5f + sinf(2 * PI * (85 * t + 6 * (1 - expf(-t * 60)))) * expf(-t * 35) * 2.0f; return v / (1 + fabsf(v) * 0.5f); }); a = b = 0;
        // the barrels spinning: a whining motor grain
        make(S_SPIN, 0.2f, [&](float t) { float x = n(); a += (x - a) * 0.08f; float env = sinf(PI * t / 0.2f); return (sinf(2 * PI * 410 * t) * 0.5f + sinf(2 * PI * 820 * t) * 0.2f + sinf(2 * PI * 205 * t) * 0.4f + a * 0.8f) * env; }); a = 0;
        // one grain of ski edge on a steel rail: ringing partials roughed up by noise, re-triggered while you slide
        make(S_GRIND, 0.26f, [&](float t) { float x = n(); a += (x - a) * 0.35f; b += (a - b) * 0.08f; float rough = 1 + 0.6f * a;
            return ((sinf(2 * PI * 1130 * t) * 0.30f + sinf(2 * PI * 1790 * t) * 0.22f + sinf(2 * PI * 2710 * t) * 0.12f) * rough + (a - b) * 0.9f + sinf(2 * PI * 210 * t) * 0.25f) * sinf(PI * t / 0.26f); }); a = b = 0;
        // grains of machines and mountain, re-triggered for as long as they're about. An engine: fat uneven pulses with a rattle on top
        make(S_ENGINE, 0.20f, [&](float t) { float x = n(), ph = 45 * t; ph -= floorf(ph); float pulse = (ph < 0.22f ? 1.0f : -0.28f) + 0.4f * sinf(2 * PI * 90 * t) + 0.25f * sinf(2 * PI * 135 * t); a += (pulse - a) * 0.22f; b += (x - b) * 0.3f; return (a * 1.5f + b * 0.35f) * sinf(PI * t / 0.20f); }); a = b = 0;
        // one beat of a rotor: a slap of air with a low thump in it
        make(S_ROTOR, 0.16f, [&](float t) { float x = n(); a += (x - a) * 0.12f; b += (x - b) * 0.02f; return (a * expf(-t * 34) * 1.5f + b * expf(-t * 14) * 3.0f + sinf(2 * PI * (62 * t + 3 * (1 - expf(-t * 60)))) * expf(-t * 20) * 1.2f) * tmin(1.0f, t * 300); }); a = b = 0;
        // a growl: a rough voice low in the throat, opening up and dropping
        make(S_GROWL, 0.95f, [&](float t) { float x = n(), env = tmin(1.0f, t * 9) * expf(-t * 2.4f), f = 92 - 34 * t + 5 * sinf(t * 47); c += f / RATE; float ph = c - floorf(c), saw = ph * 2 - 1, flut = 0.55f + 0.45f * sinf(2 * PI * 27 * t + 2 * sinf(t * 9)); a += (saw * flut + x * 0.45f * flut - a) * (0.06f + 0.16f * env); b += (a - b) * 0.02f; return tanhf((a - b) * env * 5); }); a = b = c = 0;
        // a howl: up, held with a waver, and falling away
        make(S_HOWL, 2.4f, [&](float t) { float f = 310 + 210 * tmin(1.0f, t * 2.4f) - (t > 1.5f ? 170 * (t - 1.5f) : 0) + 7 * sinf(t * 33); c += f / RATE; float w = sinf(2 * PI * c) + 0.35f * sinf(4 * PI * c) + 0.12f * sinf(6 * PI * c), env = tmin(1.0f, t * 5) * tmin(1.0f, (2.4f - t) * 1.6f); a += (n() - a) * 0.1f; return (w + a * 0.25f) * env; }); echo(S_HOWL, 0.42f, 0.35f, 0.12f); a = c = 0;
        // the ground itself: a second of deep rolling rumble with things knocking about in it
        make(S_RUMBLE, 1.2f, [&](float t) { float x = n(); a += (x - a) * 0.018f; b += (a - b) * 0.05f; if (rnd01(r) < 0.0006f) c = 0.6f + rnd01(r); c *= 0.9985f; d += (x - d) * 0.05f; float env = sinf(PI * t / 1.2f); return tanhf((b * 9 + d * c * 1.3f + sinf(2 * PI * 34 * t + 3 * a) * 0.35f) * 1.3f) * env; }); a = b = c = d = 0;
        // a forest on fire: a soft roar full of snapping sap
        make(S_BLAZE, 0.9f, [&](float t) { float x = n(); a += (x - a) * 0.045f; if (rnd01(r) < 0.0011f) c = 0.5f + rnd01(r); c *= 0.986f; b += (x - b) * 0.55f; return (a * 2.2f + (x - b) * c * 1.8f) * sinf(PI * t / 0.9f); }); a = b = c = 0;
        // something very hot coming down
        make(S_FALLING, 2.2f, [&](float t) { float x = n(), f = 0.03f + 0.10f * t; a += f * (x - a - b * 0.2f); b += f * a; c += (520 - 170 * t) / RATE; return (a * 1.3f + sinf(2 * PI * c) * 0.12f) * (t / 2.2f) * (t / 2.2f) * tmin(1.0f, (2.2f - t) * 20); }); a = b = c = 0;
        // a locomotive's horn: five pipes that don't quite agree, and the valley giving it back
        make(S_HORN, 2.6f, [&](float t) { static const float F[5] = { 311, 370, 415, 494, 622 }; float env = tmin(1.0f, t * 14) * (t < 1.3f ? 1.0f : expf(-(t - 1.3f) * 9)), v = 0; for (int i = 0; i < 5; i++) { float ph = F[i] * t * (1 + 0.0015f * i); ph -= floorf(ph); v += (ph * 2 - 1) * 0.3f + sinf(2 * PI * F[i] * t) * 0.5f; } a += (v + n() * 0.5f - a) * 0.28f; return a * env; }); echo(S_HORN, 0.55f, 0.35f, 0.12f); a = 0;
        // a crossing bell
        make(S_BELL, 0.6f, [&](float t) { return (sinf(2 * PI * 988 * t) + 0.6f * sinf(2 * PI * 2670 * t) * expf(-t * 9) + 0.35f * sinf(2 * PI * 5310 * t) * expf(-t * 25)) * expf(-t * 6) + click(t, 0, 3000, 200) * 0.6f; });
        // lake ice letting go: a crack, then the twang of it running away under the snow, falling in pitch
        make(S_ICE, 1.3f, [&](float t) { float x = n(); b += (x - b) * 0.5f; c += (380 + 2100 * expf(-t * 11)) / RATE; float tw = sinf(2 * PI * c) * expf(-t * 7) * 0.7f; if (rnd01(r) < 0.0012f) d = rnd01(r); d *= 0.985f; return (x - b) * expf(-t * 70) * 2.2f + tw + (x - b) * d * 0.7f * expf(-t * 3); }); b = c = d = 0;
        // a special kill: a huge reversed swell into a sub hit and a bright chord
        make(S_SPECIAL, 1.8f, [&](float t) { float x = n(); a += (x - a) * 0.05f; float u = t - 0.35f; float swell = t < 0.35f ? a * (t / 0.35f) * (t / 0.35f) * 3 : 0;
            float hit = u > 0 ? tanhf(sinf(2 * PI * (42 * u + 40 * (1 - expf(-u * 30)))) * 3) * expf(-u * 3) * 1.2f : 0;
            float ch = u > 0 ? (sinf(2 * PI * 523 * u) + sinf(2 * PI * 622.3f * u) + sinf(2 * PI * 784 * u) + sinf(2 * PI * 1046 * u) * 0.6f) * expf(-u * 2.2f) * 0.35f : 0; return swell + hit + ch; }); a = 0;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { _mm_setcsr(_mm_getcsr() | 0x8040);   /* flush denormals to zero on this thread: decaying filters never crawl */ while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    // three buses: the beds (wind, skis), the music, the sound effects. The music ducks under the effects, then everything goes
    // through one peak limiter (instant attack, ~150 ms release) instead of being squashed and clipped all the time
    float duckEnv = 0, limG = 1; volatile float duckAmt = 0.45f; volatile float cave = 0; float caveCur = 0, rv[4][7200] = {}, rvLp[4] = {}; unsigned rvAt = 0;   // cave: how deep in an ice cave you are, 0..1
    void mixInto(short* o) {
        static float bed[N * 2], mus[N * 2], fx[N * 2]; float sp = speed, cv = carve, og = onGround, mv = musicVol;
        for (int i = 0; i < N; i++) {
            float x = n(); gust += (n() * 0.5f + 0.5f - gust) * 0.00006f; float f = 0.004f + 0.03f * gust + 0.05f * sp; w1 += (x - w1) * f; w2 += (w1 - w2) * f * 1.6f; w3 += (x - w3) * 0.2f;
            float wind = w2 * (0.25f + 1.1f * sp) + (w3 - w1) * 0.012f * sp * sp;
            float y = n(); skPh += 1.0f / RATE; sk1 += (y - sk1) * (0.15f + 0.2f * sp); sk2 += (sk1 - sk2) * 0.04f; cv1 += (y - cv1) * 0.5f;
            float ski = ((sk1 - sk2) * 0.28f * sp * (0.85f + 0.15f * sinf(skPh * 11)) + (y - cv1) * 0.05f * cv) * og;
            float ml = 0, mr = 0; if (mv > 0) jungle.render(ml, mr);
            windCur += (windVol - windCur) * 0.0004f; float wv_ = windCur; bed[i * 2] = (wind * 0.55f + ski) * wv_; bed[i * 2 + 1] = (wind * 0.5f + ski) * wv_;
            mus[i * 2] = ml * mv; mus[i * 2 + 1] = mr * mv; fx[i * 2] = fx[i * 2 + 1] = 0;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int dd = tmin(v.delay, N); v.delay -= dd; i = dd; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; v.zl += (x - v.zl) * v.lp; fx[i * 2] += v.zl * v.l; fx[i * 2 + 1] += v.zl * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        // in an ice cave everything rings: four short echoes feeding back into themselves, a little darker each time round, swapped left and right
        { static const int D[4] = { 3547, 4421, 5717, 7103 }; const float to = cave; for (int i = 0; i < N; i++) { caveCur += (to - caveCur) * 0.0002f; const float x = (fx[i * 2] + fx[i * 2 + 1]) * 0.5f * caveCur; float o_[4], sum = 0; for (int q = 0; q < 4; q++) { o_[q] = rv[q][rvAt % D[q]]; rvLp[q] += (o_[q] - rvLp[q]) * 0.42f; sum += rvLp[q]; }
              for (int q = 0; q < 4; q++) rv[q][rvAt % D[q]] = x + (rvLp[q] - sum * 0.5f) * 0.80f; rvAt = (rvAt + 1) & 0x3fffffff; fx[i * 2] += (o_[0] + o_[2]) * 0.34f; fx[i * 2 + 1] += (o_[1] + o_[3]) * 0.34f; } }
        float vol = volume * 1.2f, da = duckAmt;   // (1.2: the old bus curve's make-up gain, kept so nothing got quieter)
        for (int i = 0; i < N; i++) {
            float fl = fx[i * 2], fr = fx[i * 2 + 1], e = tmax(fabsf(fl), fabsf(fr)); duckEnv += (e - duckEnv) * (e > duckEnv ? 0.01f : 0.00025f);
            float mg = 1 - da * tmin(1.0f, duckEnv * 0.9f);
            float l = (bed[i * 2] + mus[i * 2] * mg + fl) * vol, r = (bed[i * 2 + 1] + mus[i * 2 + 1] * mg + fr) * vol;
            float pk = tmax(fabsf(l), fabsf(r)), want = pk > 0.92f ? 0.92f / pk : 1.0f; if (want < limG) limG = want; else limG += (1 - limG) * 0.00015f;
            l *= limG; r *= limG; o[i * 2] = (short)(clampf(l, -1, 1) * 32000); o[i * 2 + 1] = (short)(clampf(r, -1, 1) * 32000);
        }
    }
    void init(float vol) {
        ok = false; volume = vol; musicVol = 0.55f; speed = carve = onGround = 0; w1 = w2 = w3 = sk1 = sk2 = skPh = cv1 = 0; gust = 0.4f; quit = false;
        InitializeCriticalSection(&cs); synth(); jungle.reset(); jungle.wantStyle = 4; jungle.wantSeed = 1234;
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    float sfxMul = 1; volatile float windVol = 1; float windCur = 0;   // windCur eases toward windVol on the audio thread (no clicks on pause)
    void add(int id, float l, float rr, float lp, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l * sfxMul; v.r = rr * sfxMul; v.lp = lp; v.zl = 0; v.delay = (int)(delay * RATE); EnterCriticalSection(&cs);
        // a full mixer doesn't throw the new sound away (that swallowed boss roars and stings under a minigun): the quietest
        // voice playing, weighted by how much of it is left, gives up its place - unless the new one is quieter still
        if (voices.size() < 64) voices.push_back(v);
        else { size_t qi = 0; float qv = 1e30f;
            for (size_t i = 0; i < voices.size(); i++) { const Voice& o = voices[i]; float left = o.s->empty() ? 0.0f : 1.0f - (float)(o.pos / o.s->size()); float w = (o.l + o.r) * (0.25f + 0.75f * clampf(left, 0, 1)); if (w < qv) { qv = w; qi = i; } }
            if (v.l + v.r > qv) voices[qi] = v; }
        LeaveCriticalSection(&cs); }
    // the musical rewards are written in C minor and played in whatever key the music is in right now
    float keyRate() const { int pc = ((int)jungle.curRoot % 12 + 12) % 12, s = pc > 6 ? pc - 12 : pc; return powf(2.0f, s / 12.0f); }
    void ui(int id, float g, float rate = 1) { if (id == S_SPECIAL || id == S_BANK || id == S_STREAK || id == S_TRICK) rate *= keyRate(); add(id, g, g, 1, rate, 0); }
    // rel: source relative to the listener, right: listener's right, ref: distance at which it has dropped to half
    void at(int id, vec3 rel, vec3 right, float gain, float ref, float rate = 1) {
        float dd = len(rel), g = gain * ref / (ref + dd); if (g < 0.004f) return; float pan = dd > 0.3f ? clampf(dot(rel, right) / dd, -1, 1) * 0.75f : 0;
        add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1.0f + dd * 0.012f), 0.08f, 1), rate, dd / 343.0f);
    }
};
