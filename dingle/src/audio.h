// audio.h - waveOut synth. A wind bed in the band wind actually lives in (body, tree whistle, grass hiss),
// a brook with bubbles, and granular foley: frost crunch, brass detents, graphite, paper, a wooden door.
// No music, no stingers, no samples. Voices go through a small room (indoors) and a slapback off the
// hollow's wall (outdoors). Everything is slewed per sample, so nothing clicks unless it is meant to.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>

enum Sfx { SFX_STEP, SFX_STEP_IN, SFX_CLICK, SFX_PENCIL, SFX_PAGE, SFX_THUD, SFX_LIFT, SFX_DOOR, SFX_CLOTH, SFX_BREATH, SFX_CROW, SFX_COUNT };
static const char* SFX_NAMES[SFX_COUNT] = { "step", "step_in", "click", "pencil", "page", "thud", "lift", "door", "cloth", "breath", "crow" };

// topology-preserving state variable filter (stable at any cutoff below Nyquist)
struct SVF {
    float a1 = 0, a2 = 0, a3 = 0, k = 1, ic1 = 0, ic2 = 0;
    void set(float fc, float Q, float rate = 44100.0f) {
        fc = clampf(fc, 10.0f, rate * 0.45f);
        float g = tanf(3.14159265f * fc / rate); k = 1.0f / Q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void run(float x, float& lp, float& bp, float& hp) {
        float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        if (fabsf(ic1) < 1e-20f) ic1 = 0; if (fabsf(ic2) < 1e-20f) ic2 = 0;   // no denormals
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
    float bp(float x) { float l, b, h; run(x, l, b, h); return b * k; }   // unity gain at centre
    float lp(float x) { float l, b, h; run(x, l, b, h); return l; }
    float hp(float x) { float l, b, h; run(x, l, b, h); return h; }
};
static inline float onePoleA(float fc, float rate = 44100.0f) { return 1.0f - expf(-2.0f * 3.14159265f * fc / rate); }

struct Audio {
    static const int RATE = 44100, BUF = 1024, NBUF = 4;
    HWAVEOUT wo = 0; WAVEHDR hdr[NBUF]; short data[NBUF][BUF * 2];
    HANDLE thread = 0, ev = 0; volatile bool quit = false;
    CRITICAL_SECTION cs;
    // set by the game
    volatile float windVol = 0.5f, streamVol = 0, streamPan = 0, master = 1, windGust = 0;
    volatile float indoor = 0;                  // 0 outside .. 1 inside the bothy
    volatile float slapGain = 0, slapDelay = 0.3f;   // echo off the hollow's wall
    volatile bool cut = false;                  // stop the world's sound now (15 ms ramp)

    struct Voice {
        int type; float t, vol, pan, pitch, muffle; uint32_t seed;
        SVF f1, f2; float s[6]; float p[6]; int n;
    };
    std::vector<Voice> voices, pending;
    uint32_t vseed = 0x9E3779B9u;               // voices have their own RNG; they never touch the game's
    uint32_t vr() { vseed ^= vseed << 13; vseed ^= vseed >> 17; vseed ^= vseed << 5; return vseed; }

    // bed state
    uint32_t ns = 22222;
    float nz() { ns ^= ns << 13; ns ^= ns >> 17; ns ^= ns << 5; return (ns & 0xffff) / 32768.0f - 1.0f; }
    float nu() { ns ^= ns << 13; ns ^= ns >> 17; ns ^= ns << 5; return (ns & 0xffffff) / 16777216.0f; }
    SVF bodyL, bodyR, whis[3], brookL, brookR;
    float hissL = 0, hissR = 0, floorL = 0, floorR = 0, inLPL = 0, inLPR = 0;
    float wv = 0, sv = 0, gust = 0.5f, gustT = 0.5f, gustTimer = 0, whF[3] = { 760, 1340, 1810 }, whDrift[3] = {};
    float burble = 0.5f, burbleT = 0.5f; int blk = 0;
    float panS = 0, masterS = 1, indoorS = 0, slapGS = 0, slapDS = 0.3f;
    int cutLeft = 0; float cutMul = 1;
    // brook bubbles: a few little resonant chirps
    struct Bubble { float t, f, df, amp, pan, ph; bool on; } bub[6] = {};
    // room (indoors): 4 damped combs + 2 allpasses, Schroeder style
    float comb[4][1500] = {}; int combLen[4] = { 838, 1014, 1279, 1367 }, combI[4] = {}; float combLP[4] = {};
    float ap[2][256] = {}; int apLen[2] = { 220, 75 }, apI[2] = {};
    // slapback line (1 s)
    float slapBuf[RATE] = {}; int slapI = 0; float slapLP = 0;

    void play(Sfx s, float vol = 1, float pan = 0, float pitch = 1) { playEx(s, vol, pan, pitch, 0); }
    // muffle: low-pass cutoff in Hz for sounds that are behind something, or behind you (0 = none)
    void playEx(Sfx s, float vol, float pan, float pitch, float muffle) {
        EnterCriticalSection(&cs);
        Voice v; memset(&v, 0, sizeof v); v.type = s; v.vol = vol; v.pan = pan; v.pitch = pitch; v.muffle = muffle; v.seed = vr() | 1;
        v.f1 = SVF(); v.f2 = SVF();
        pending.push_back(v);
        LeaveCriticalSection(&cs);
    }
    static DWORD WINAPI threadMain(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void initState() {
        InitializeCriticalSection(&cs);
        bodyL.set(400, 0.7f); bodyR.set(420, 0.7f);
        for (int i = 0; i < 3; i++) whis[i].set(whF[i], 22);
        brookL.set(1500, 0.9f); brookR.set(1650, 0.9f);
    }
    void init() {
        initState();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&wo, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { wo = 0; return; }
        for (int i = 0; i < NBUF; i++) {
            memset(&hdr[i], 0, sizeof hdr[i]); memset(data[i], 0, sizeof data[i]);
            hdr[i].lpData = (LPSTR)data[i]; hdr[i].dwBufferLength = sizeof data[i];
            waveOutPrepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutWrite(wo, &hdr[i], sizeof hdr[i]);
        }
        thread = CreateThread(0, 0, threadMain, this, 0, 0);
    }
    void shutdown() {
        if (!wo) return; quit = true; SetEvent(ev); WaitForSingleObject(thread, 1000);
        waveOutReset(wo); for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo);
    }

    // ---------- one-shots ----------
    static float r01(uint32_t& z) { z ^= z << 13; z ^= z >> 17; z ^= z << 5; return (z & 0xffffff) / 16777216.0f; }
    static float rs(uint32_t& z) { return r01(z) * 2 - 1; }
    // returns false when finished; writes a mono sample
    bool voice(Voice& v, float& out) {
        const float dt = 1.0f / RATE; float t = v.t, s = 0; bool alive = true; uint32_t& z = v.seed;
        float* S = v.s; float* P = v.p;
        if (v.n == 0) { // per-voice randomisation, once
            for (int i = 0; i < 6; i++) P[i] = r01(z);
            switch (v.type) {
            case SFX_STEP: v.f1.set(1500 + 2500 * P[0], 1.3f); v.f2.set(2400 + 1800 * P[1], 2.0f); break;
            case SFX_STEP_IN: v.f1.set(2600 + 1500 * P[0], 1.5f); break;
            case SFX_PENCIL: v.f1.set(2600 + 1200 * P[0], 0.9f); S[0] = 0.04f + 0.12f * P[1]; S[1] = 1; break;
            case SFX_PAGE: v.f1.set(2200, 0.7f); v.f2.set(420, 0.7f); break;
            case SFX_THUD: v.f1.set(900, 3.0f); v.f2.set(3200, 4.0f); break;
            case SFX_LIFT: v.f1.set(3400 + 600 * P[0], 5.0f); v.f2.set(800, 0.7f); break;
            case SFX_DOOR: v.f1.set(380 + 60 * P[0], 6.0f); v.f2.set(2100, 3.0f); break;
            case SFX_CLOTH: v.f1.set(900 + 300 * P[0], 0.6f); break;
            case SFX_BREATH: v.f1.set(650 + 200 * P[0], 0.8f); break;
            case SFX_CROW: v.f1.set(1150 + 150 * P[0], 2.2f); v.f2.set(2600, 3.0f); S[4] = (float)(2 + (int)(P[1] * 2.99f)); break;
            }
        }
        v.n++;
        float n = rs(z);
        switch (v.type) {
        case SFX_STEP: { // frost-stiff grass: a heel thump and a front-loaded spray of crackle grains
            float rate = 1100.0f * (0.7f + 0.6f * P[2]) * expf(-t / 0.035f);
            float imp = (r01(z) < rate * dt) ? (0.5f + 0.5f * r01(z)) * (r01(z) < 0.5f ? -1.0f : 1.0f) : 0.0f;
            float crack = v.f1.bp(imp * 3.0f) + 0.5f * v.f2.bp(imp * 2.0f);
            S[0] += (n - S[0]) * 0.042f;                                  // heel: noise under ~300 Hz
            float henv = t < 0.008f ? t / 0.008f : expf(-(t - 0.008f) / 0.04f);
            s = crack * 0.55f + S[0] * henv * 1.6f;
            alive = t < 0.2f; break; }
        case SFX_STEP_IN: { // boot on flagstones: a short body and a little grit
            float body = sinf(2 * PI * 120 * v.pitch * t) * expf(-t / 0.028f);
            float tick = n * expf(-t / 0.0025f);
            float rate = 300.0f * expf(-t / 0.03f);
            float imp = (r01(z) < rate * dt) ? rs(z) : 0.0f;
            s = body * 0.35f + v.f1.bp(tick * 0.6f + imp * 2.0f) * 0.6f;
            alive = t < 0.15f; break; }
        case SFX_CLICK: { // brass clamp: inharmonic partials, a tick, then a softer second detent
            auto det = [&](float tt, float g) -> float {
                if (tt < 0) return 0.0f;
                float j = 1 + 0.04f * (P[0] - 0.5f);
                return g * (0.5f * sinf(2 * PI * 3100 * j * v.pitch * tt) * expf(-tt / 0.02f) + 0.35f * sinf(2 * PI * 4900 * j * tt) * expf(-tt / 0.012f) +
                            0.25f * sinf(2 * PI * 7400 * j * tt) * expf(-tt / 0.008f));
            };
            float second = 0.025f + 0.015f * P[1];
            s = det(t, 1.0f) + det(t - second, 0.45f);
            s += n * (expf(-t / 0.0015f) * 0.5f + (t > second ? expf(-(t - second) / 0.0015f) * 0.25f : 0.0f));
            s *= 0.5f; alive = t < 0.11f; break; }
        case SFX_PENCIL: { // graphite: stick-slip impulses in irregular strokes and gaps
            float dur = 0.5f + 0.6f * P[3];
            S[0] -= dt; if (S[0] <= 0) { S[1] = 1 - S[1]; S[0] = S[1] > 0.5f ? 0.04f + 0.16f * r01(z) : 0.02f + 0.1f * r01(z); S[3] = 150 + 250 * r01(z); }
            S[2] += (((S[1] > 0.5f && t < dur) ? 1.0f : 0.0f) - S[2]) * 0.004f;
            float imp = (r01(z) < S[3] * dt) ? rs(z) : 0.0f;
            s = v.f1.bp(imp * 2.5f + n * 0.12f) * S[2] * 0.9f;
            alive = t < dur + 0.05f; break; }
        case SFX_PAGE: { // paper: crackle, a low flap, a soft landing
            float T = 0.15f * (0.75f + 0.5f * P[2]);
            float env = t < T ? sinf(PI * t / T) : 0.0f;
            float imp = (r01(z) < 700 * env * dt) ? rs(z) : 0.0f;
            float crk = v.f1.hp(imp * 1.5f + n * 0.05f * env);
            float fl = expf(-((t - T * 0.5f) * (t - T * 0.5f)) / (2 * 0.03f * 0.03f));
            float flap = v.f2.lp(n) * fl * 1.4f;
            float land = (t > T) ? v.f2.lp(n) * expf(-(t - T) / 0.012f) * 1.2f : 0.0f;
            s = (crk * 0.5f + flap + land) * 0.6f;
            alive = t < T + 0.08f; break; }
        case SFX_THUD: { // instrument set on turf: a muffled body, three tripod feet, a brass rattle
            S[0] += (n - S[0]) * 0.021f;                                  // ~150 Hz
            float body = S[0] * (t < 0.003f ? t / 0.003f : expf(-(t - 0.003f) / 0.06f)) * 3.0f;
            float taps = 0; const float tt[3] = { 0.0f, 0.016f + 0.01f * P[1], 0.038f + 0.015f * P[2] };
            for (int i = 0; i < 3; i++) if (t > tt[i]) taps += expf(-(t - tt[i]) / 0.004f) * (1.0f - 0.25f * i);
            float rat = (t > 0.008f && t < 0.02f) ? n : 0.0f;
            s = body + v.f1.bp(n * taps) * 0.7f + v.f2.bp(rat) * 0.3f;
            s *= 0.7f; alive = t < 0.3f; break; }
        case SFX_LIFT: { // picking it up: brass rattle and a cloth swish, no thump
            float sw = sinf(clampf(t / 0.3f, 0, 1) * PI);
            float imp = (t < 0.12f && r01(z) < 260 * dt) ? rs(z) : 0.0f;
            s = v.f1.bp(imp * 2.0f) * 0.5f + v.f2.lp(n) * sw * sw * 0.35f;
            alive = t < 0.32f; break; }
        case SFX_DOOR: { // wood creak (stick-slip at a wandering 20-60 Hz), then an iron latch
            float cr = 0;
            if (t < 0.42f) {
                float rate = 25 + 30 * (0.5f + 0.5f * sinf(t * 7.0f + P[2] * 6));
                S[0] += rate * dt; if (S[0] >= 1) { S[0] -= 1; cr = 0.7f + 0.3f * r01(z); }
            }
            float env = sinf(clampf(t / 0.42f, 0, 1) * PI);
            float creak = v.f1.bp(cr * 6.0f) * env;
            float latch = 0; const float lt[2] = { 0.5f, 0.532f };
            for (int i = 0; i < 2; i++) if (t > lt[i]) latch += expf(-(t - lt[i]) / 0.004f) * (i ? 0.6f : 1.0f);
            s = creak * 0.5f + v.f2.bp(n * latch) * 0.8f + (t > 0.5f ? sinf(2 * PI * 300 * (t - 0.5f)) * expf(-(t - 0.5f) / 0.01f) * 0.15f : 0.0f);
            alive = t < 0.65f; break; }
        case SFX_CLOTH: { float e = sinf(clampf(t / 0.5f, 0, 1) * PI); s = v.f1.lp(n) * e * e * 0.5f; alive = t < 0.5f; break; }
        case SFX_BREATH: { // in through the nose, out slower; very quiet
            float e = t < 1.1f ? sinf(PI * t / 1.1f) : (t > 1.35f && t < 3.0f ? sinf(PI * (t - 1.35f) / 1.65f) * 0.8f : 0.0f);
            s = v.f1.bp(n) * e * e * 0.5f; alive = t < 3.0f; break; }
        case SFX_CROW: { // a far crow: a few rough caws, already muffled by distance
            int caws = (int)S[4]; float per = 0.42f + 0.1f * P[3]; int ci = (int)(t / per); float ct = t - ci * per;
            float e = (ci < caws && ct < 0.27f) ? sinf(PI * ct / 0.27f) : 0.0f;
            float f0 = (360 + 40 * P[2]) * (1 + 0.06f * sinf(ct * 40)) * (1 - 0.15f * ct);
            S[0] += f0 * dt; if (S[0] > 1) S[0] -= 1;
            float saw = S[0] * 2 - 1 + n * 0.3f;
            s = (v.f1.bp(saw) + 0.4f * v.f2.bp(saw)) * e * 0.6f;
            alive = t < caws * per + 0.05f; break; }
        }
        if (v.muffle > 0) { S[5] += (s - S[5]) * onePoleA(v.muffle); s = S[5]; }
        // mix trims, set from the self-test's measured levels (steps peak ~-20 dBFS in play, breath ~-45 rms)
        static const float TRIM[SFX_COUNT] = { 0.36f, 0.4f, 0.5f, 0.45f, 0.6f, 0.8f, 1.0f, 1.0f, 0.8f, 0.4f, 0.5f };
        out = s * v.vol * TRIM[v.type];
        v.t += dt; return alive;
    }

    // ---------- the bed + mix ----------
    void mix(short* o, int frames) {
        EnterCriticalSection(&cs); for (auto& p : pending) voices.push_back(p); pending.clear(); LeaveCriticalSection(&cs);
        if (cut) { cut = false; cutLeft = (int)(0.015f * RATE); }
        for (int i = 0; i < frames; i++) {
            // control-rate updates
            if ((blk++ & 63) == 0) {
                gustTimer -= 64.0f / RATE;
                if (gustTimer <= 0) { gustTimer = 3 + 9 * nu(); gustT = 0.2f + 0.8f * nu(); }
                if (nu() < 0.02f) burbleT = 0.3f + 0.7f * nu();
                float fc = 250 + 350 * gust;
                bodyL.set(fc, 0.7f); bodyR.set(fc * 1.07f, 0.7f);
                for (int k = 0; k < 3; k++) { whDrift[k] += (nu() - 0.5f) * 0.004f; whDrift[k] *= 0.995f; whis[k].set(whF[k] * (1 + clampf(whDrift[k], -0.05f, 0.05f)), 22); }
                // a new bubble now and then
                if (nu() < 0.25f * sv) for (auto& b : bub) if (!b.on) { b.on = true; b.t = 0; b.f = 500 + 900 * nu(); b.df = 1500 + 2500 * nu(); b.amp = 0.3f + 0.7f * nu(); b.pan = nu() * 2 - 1; b.ph = 0; break; }
            }
            // slews: volumes ~2.5 s (the bed comes back slowly after a silence), pan/master ~20 ms
            gust += (gustT + windGust - gust) * (1.0f / (2.0f * RATE));
            burble += (burbleT - burble) * (1.0f / (0.12f * RATE));
            wv += (windVol - wv) * (1.0f / (2.5f * RATE)); sv += (streamVol - sv) * (1.0f / (2.5f * RATE));
            panS += (streamPan - panS) * 0.0011f; masterS += (master - masterS) * 0.0011f;
            indoorS += (indoor - indoorS) * (1.0f / (0.3f * RATE));
            slapGS += (slapGain - slapGS) * 0.0002f; slapDS += (slapDelay - slapDS) * 0.00002f;
            if (cutLeft > 0) { cutMul = (float)cutLeft / (0.015f * RATE); if (--cutLeft == 0) { wv = 0; sv = 0; cutMul = 1; } }
            // wind: band-passed body, tree whistle only in strong gusts, a little grass hiss
            float nL = nz(), nR = nz();
            float L = bodyL.bp(nL) * 1.6f, R = bodyR.bp(nR) * 1.6f;
            float wg = smooth01(0.6f, 0.95f, gust);
            if (wg > 0) { float w0 = whis[0].bp(nL), w1 = whis[1].bp(nR), w2 = whis[2].bp(nL * 0.5f + nR * 0.5f); L += (w0 * 0.9f + w2 * 0.4f) * wg * 0.5f; R += (w1 * 0.9f + w2 * 0.4f) * wg * 0.5f; }
            hissL += (nL - hissL) * 0.35f; hissR += (nR - hissR) * 0.35f;   // HP = x - LP(x)
            L += (nL - hissL) * 0.06f * (0.5f + gust); R += (nR - hissR) * 0.06f * (0.5f + gust);
            float g = wv * (0.55f + 0.6f * gust) * 0.63f; L *= g; R *= g;
            // brook: band-passed rush with burble, and small bubbles
            float bl = brookL.bp(nz()) * burble, br = brookR.bp(nz()) * burble;
            for (auto& b : bub) if (b.on) {
                float f = b.f + b.df * b.t; b.ph += f / RATE; if (b.ph > 1) b.ph -= 1;
                float e = sinf(clampf(b.t / 0.025f, 0, 1) * PI); float x = sinf(2 * PI * b.ph) * e * b.amp * 0.25f;
                bl += x * (1 - fmaxf(0, b.pan)); br += x * (1 + fminf(0, b.pan));
                b.t += 1.0f / RATE; if (b.t > 0.025f) b.on = false;
            }
            bl *= sv * 0.45f; br *= sv * 0.45f;
            L += bl * (1 - fmaxf(0, panS)); R += br * (1 + fminf(0, panS));
            L *= cutMul; R *= cutMul;
            // indoors the outside is behind a stone wall: low-pass it
            float ia = onePoleA(lerpf(18000, 600, indoorS));
            inLPL += (L - inLPL) * ia; inLPR += (R - inLPR) * ia; L = inLPL; R = inLPR;
            // the world's floor: never digital zero
            floorL += (nz() - floorL) * 0.13f; floorR += (nz() - floorR) * 0.13f;
            L += floorL * 0.008f; R += floorR * 0.008f;   // about -60 dBFS
            // voices
            float vm = 0, vl = 0, vrr = 0;
            for (size_t k = 0; k < voices.size();) {
                float x; if (voice(voices[k], x)) {
                    float p = voices[k].pan; vl += x * (1 - fmaxf(0, p)); vrr += x * (1 + fminf(0, p)); vm += x; k++;
                } else { voices[k] = voices.back(); voices.pop_back(); }
            }
            // room
            float wet = 0;
            if (indoorS > 0.01f) {
                float in = vm * 0.25f;
                for (int c = 0; c < 4; c++) {
                    float y = comb[c][combI[c]]; combLP[c] += (y - combLP[c]) * 0.35f;
                    comb[c][combI[c]] = in + combLP[c] * 0.45f; if (++combI[c] >= combLen[c]) combI[c] = 0; wet += y;
                }
                for (int a = 0; a < 2; a++) { float b = ap[a][apI[a]]; float y = -0.6f * wet + b; ap[a][apI[a]] = wet + 0.6f * y; if (++apI[a] >= apLen[a]) apI[a] = 0; wet = y; }
                wet *= indoorS * 0.5f;
            }
            // slapback off the wall of the hollow
            slapBuf[slapI] = vm; int d = (int)(clampf(slapDS, 0.02f, 0.95f) * RATE);
            float sl = slapBuf[(slapI - d + RATE) % RATE]; slapI = (slapI + 1) % RATE;
            slapLP += (sl - slapLP) * 0.19f;                               // ~1.5 kHz
            float slap = slapLP * slapGS * (1 - indoorS);
            L += vl + wet + slap * 0.8f; R += vrr + wet * 0.9f + slap;
            L *= masterS; R *= masterS;
            o[i * 2] = (short)clampf(L * 26000, -32767, 32767); o[i * 2 + 1] = (short)clampf(R * 26000, -32767, 32767);
        }
    }
    void run() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
        while (!quit) {
            WaitForSingleObject(ev, 50);
            for (int b = 0; b < NBUF; b++) {
                if (!(hdr[b].dwFlags & WHDR_DONE)) continue;
                mix(data[b], BUF);
                waveOutWrite(wo, &hdr[b], sizeof hdr[b]);
            }
        }
    }

    // ---------- self-test: render things offline and report levels ----------
    static float dbfs(double x) { return x > 1e-9 ? (float)(20 * log10(x)) : -180.0f; }
    void measure(FILE* f) {
        // each one-shot alone, dry
        for (int s = 0; s < SFX_COUNT; s++) {
            Voice v; memset(&v, 0, sizeof v); v.type = s; v.vol = 1; v.pitch = 1; v.seed = 12345 + s; v.f1 = SVF(); v.f2 = SVF();
            double pk = 0, sq = 0; int n = 0; float x;
            while (n < RATE * 4 && voice(v, x)) { float y = x * 26000.0f / 32768.0f; pk = fmax(pk, fabs(y)); sq += y * y; n++; }
            fprintf(f, "sfx %-8s len %.3f s  peak %6.1f dBFS  rms %6.1f dBFS\n", SFX_NAMES[s], n / (float)RATE, dbfs(pk), dbfs(sqrt(sq / fmax(1, n))));
        }
        // the bed at typical settings, 20 s each, plus a long-run check that the gusts still move after 10 minutes
        auto bed = [&](const char* name, float w, float st, float ind, int seconds) {
            windVol = w; streamVol = st; indoor = ind; wv = w; sv = st; indoorS = ind; master = 1; masterS = 1;
            std::vector<short> buf(BUF * 2); double sq = 0, pk = 0; long n = 0; float gmin = 9, gmax = -9;
            for (int b = 0; b < seconds * RATE / BUF; b++) {
                mix(buf.data(), BUF);
                for (int i = 0; i < BUF * 2; i++) { double y = buf[i] / 32768.0; sq += y * y; pk = fmax(pk, fabs(y)); n++; }
                gmin = fminf(gmin, gust); gmax = fmaxf(gmax, gust);
            }
            fprintf(f, "bed %-14s rms %6.1f dBFS  peak %6.1f dBFS  gust range %.2f..%.2f\n", name, dbfs(sqrt(sq / n)), dbfs(pk), gmin, gmax);
        };
        bed("wind 0.5", 0.5f, 0, 0, 20);
        bed("wind 0.14", 0.14f, 0, 0, 10);
        bed("stream 0.8", 0, 0.8f, 0, 10);
        bed("wind+stream", 0.5f, 0.8f, 0, 10);
        bed("indoors", 0.5f, 0.3f, 1, 10);
        bed("silence floor", 0, 0, 0, 5);
        bed("after 10 min", 0.5f, 0, 0, 600);
        // the cut: largest sample-to-sample jump across it
        windVol = 0.5f; wv = 0.5f; std::vector<short> buf(BUF * 2); mix(buf.data(), BUF);
        cut = true; windVol = 0; mix(buf.data(), BUF);
        int jump = 0; for (int i = 2; i < BUF * 2; i += 2) { int j = abs(buf[i] - buf[i - 2]); if (j > jump) jump = j; }
        fprintf(f, "cut: max step %d LSB, wv after %.4f\n", jump, wv);
    }
};
