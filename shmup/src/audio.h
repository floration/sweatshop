// audio.h - the soundtrack is twelve pieces made in REAPER from usbTypeF's instrument library (see README), carried in
// the exe as AAC resources and decoded on a background thread with Windows' Media Foundation (mfdecode.h). Tracks
// crossfade into each other. The sound effects (six-gun, ricochets, dynamite) are synthesised at startup. waveOut.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
#include "mfdecode.h"

enum Mus { MU_TITLE, MU_DUST, MU_NOON, MU_STORE, MU_BITTER, MU_MINE, MU_THUNDER, MU_SUNDOWN, MU_HELL, MU_DEVIL, MU_SUNSET, MU_PALE, MU_COUNT };
static const char* MUS_TAG[MU_COUNT] = { "title", "dust", "noon", "store", "bitter", "mine", "thunder", "sundown", "hell", "devil", "sunset", "pale" };
static const char* MUS_NAME[MU_COUNT] = { "DEVIL'S GULCH", "DUST DEVIL", "HIGH NOON", "MA CALLAHAN'S GENERAL STORE", "BITTERWELL AFTER DARK", "SILVER CREEK RUNAWAY",
    "THUNDERHEAD", "SUNDOWN SHOWDOWN", "HELLFIRE MESA", "THE DEVIL'S DUE", "RIDE INTO THE SUNSET", "THE PALE RIDER" };
static const char* MUS_NOTE[MU_COUNT] = {
    "THE TITLE THEME. A WHISTLE ON THE WIND, THEN THE WHOLE POSSE RIDES IN.",
    "STAGE 1. GALLOPING GUITARS FOR THE TUMBLEWEED TRAIL.",
    "THE FIRST DUEL. THE CLOCK TOWER STRIKES, THE TRUMPETS ANSWER.",
    "THE STORE. A PIANO, A BANJO AND A HARMONICA ON THE PORCH.",
    "STAGE 2. A MUSIC BOX, A CHURCH ORGAN AND A SHUFFLE FROM THE GRAVEYARD.",
    "STAGE 3. AN ORE CART ON RUSTY RAILS AND A HARMONICA IN THE DARK.",
    "STAGE 4. TAIKO THUNDER AND FRENCH HORNS ACROSS THE PLAINS.",
    "THE MIDDLE DUELS. FASTER, MEANER, AND STILL WHISTLING.",
    "STAGE 5. THE ORGAN, THE CHOIR AND THE BLAST BEATS OF THE MESA.",
    "THE FINAL DUEL. THE TITLE THEME, PLAYED BY THE DEVIL'S OWN BAND.",
    "THE STORY AND THE ENDING. A SLOW RIDE HOME ON A STEEL-STRING GUITAR.",
    "THE EXTRA DUEL. SURF GUITAR FROM THE OTHER SIDE OF THE GRAVE." };

// one decoded loop
struct Track { std::vector<short> pcm; u32 rate = 44100, frames = 0; volatile long ready = 0; bool tried = false; float gain = .6f; };

enum Snd { S_SHOT, S_HIT, S_ESHOT, S_EBIG, S_BOOM, S_BIGBOOM, S_GRAZE, S_ITEM, S_POWER, S_DYNAMITE, S_DEATH, S_CARD, S_EXTEND, S_BELL, S_UI, S_SELECT, S_RICOCHET,
           S_CASH, S_PICKUP, S_THUNDER, S_SHIELD, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 8;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th, dth = 0; volatile bool quit; bool ok;
    volatile float volume = .8f, musicK = 0;
    volatile long underruns = 0; u32 r = 12345; float lastPlay[S_COUNT];
    Track tr[MU_COUNT]; volatile int cur = -1; int prev = -1; double posCur = 0, posPrev = 0; float fadeK = 1, prevK = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    void synth() {
        float a = 0, b = 0, c = 0;
        a = b = 0; make(S_SHOT, 0.09f, [&](float t) {   // the six-gun: a crack of filtered noise with a thump under it
            float x = n(); a += (x - a) * .6f; return (x - a) * expf(-t * 70) * .8f + sinf(2 * PI * 140 * t) * expf(-t * 50) * .6f; });
        make(S_HIT, 0.05f, [&](float t) { return (sinf(2 * PI * 2100 * t) * .5f + n() * .5f) * expf(-t * 90); });
        c = 0; make(S_ESHOT, 0.12f, [&](float t) { float f = 900 - 3000 * t; c += f / RATE; return (sinf(2 * PI * c) + .3f * sinf(4 * PI * c)) * expf(-t * 30); });
        a = 0; make(S_EBIG, 0.35f, [&](float t) { float x = n(); a += (x - a) * .15f; return a * expf(-t * 9) * 3 + sinf(2 * PI * (220 * expf(-t * 8) + 60) * t) * expf(-t * 10); });
        a = b = 0; make(S_BOOM, 0.9f, [&](float t) {
            float x = n(); a += (x - a) * (0.25f * expf(-t * 3) + 0.03f); b += (a - b) * 0.08f;
            return a * expf(-t * 6) * 1.6f + b * expf(-t * 3) * 2.5f + sinf(2 * PI * (90 * expf(-t * 6) + 40) * t) * expf(-t * 7) * 1.2f; });
        a = b = 0; make(S_BIGBOOM, 2.6f, [&](float t) {
            float x = n(); a += (x - a) * (0.2f * expf(-t * 2) + 0.02f); b += (a - b) * 0.04f; float crackle = (rnd01(r) < 0.006f * expf(-t)) ? n() * 3 : 0;
            return a * expf(-t * 2.2f) * 1.5f + b * expf(-t * 1.2f) * 3.0f + sinf(2 * PI * (70 * expf(-t * 3) + 28) * t) * expf(-t * 2.5f) * 1.4f + crackle; });
        make(S_GRAZE, 0.04f, [&](float t) { return n() * expf(-t * 120) * .6f + sinf(2 * PI * 4200 * t) * expf(-t * 100) * .4f; });
        make(S_ITEM, 0.06f, [&](float t) { return sinf(2 * PI * (1800 + 3000 * t) * t) * expf(-t * 50); });
        make(S_POWER, 0.5f, [&](float t) { static const float F[4] = { 523.3f, 659.3f, 784, 1046.5f }; float v = 0; for (int i = 0; i < 4; i++) { float u = t - i * .05f; if (u > 0) v += ((fmodf(u * F[i], 1.0f) < .5f) ? .5f : -.5f) * expf(-u * 9); } return v; });
        a = b = 0; make(S_DYNAMITE, 3.0f, [&](float t) {   // a fizzing fuse, then the blast
            float x = n(); if (t < .35f) return x * .25f * (sinf(t * 300) > 0 ? 1.0f : .4f);
            float u = t - .35f; a += (x - a) * (0.3f * expf(-u * 2) + 0.02f); b += (a - b) * 0.05f;
            return a * expf(-u * 2.5f) * 2 + b * expf(-u * 1.0f) * 3 + sinf(2 * PI * (60 * expf(-u * 3) + 30) * u) * expf(-u * 2) * 1.5f; });
        a = 0; c = 0; make(S_DEATH, 1.4f, [&](float t) {   // a ricochet whine falling into a thud
            c += (2600 * expf(-t * 2.5f) + 200) / RATE; float x = n(); a += (x - a) * .1f;
            return sinf(2 * PI * c) * expf(-t * 2.5f) * .7f + a * expf(-t * 4) * 2 + sinf(2 * PI * 55 * t) * expf(-t * 5) * .8f; });
        a = 0; make(S_CARD, 1.6f, [&](float t) {   // a whip crack, then a tolling bell
            float x = n(); float crack = x * expf(-t * 80) * (t < .04f ? 1.0f : 0.0f);
            float u = t - .05f; float bell = 0; if (u > 0) { static const float P[4] = { 1, 2.76f, 5.4f, 8.9f }; for (int i = 0; i < 4; i++) bell += sinf(2 * PI * 330 * P[i] * u) * expf(-u * (1.5f + i * 1.8f)) / (1 + i); }
            return crack * 1.5f + bell * .8f; });
        make(S_EXTEND, 1.0f, [&](float t) { static const float F[5] = { 784, 988, 1175, 1568, 1976 }; float v = 0; for (int i = 0; i < 5; i++) { float u = t - i * .08f; if (u > 0) v += (sinf(2 * PI * F[i] * u) + .3f * sinf(4 * PI * F[i] * u)) * expf(-u * 5); } return v; });
        make(S_BELL, 2.0f, [&](float t) { static const float P[4] = { 1, 2.76f, 5.4f, 8.9f }; float v = 0; for (int i = 0; i < 4; i++) v += sinf(2 * PI * 196 * P[i] * t) * expf(-t * (1.0f + i * 1.5f)) / (1 + i); return v; });
        make(S_UI, 0.05f, [&](float t) { return sinf(2 * PI * 880 * t) * expf(-t * 70); });
        a = 0; make(S_SELECT, 0.25f, [&](float t) { float x = n(); a += (x - a) * .5f; return (x - a) * expf(-t * 60) + sinf(2 * PI * 660 * t) * expf(-t * 18) * .6f + sinf(2 * PI * 990 * t) * expf(-t * 22) * .4f; });
        c = 0; make(S_RICOCHET, 0.5f, [&](float t) { c += (3200 * expf(-t * 4) + 600) / RATE; return sinf(2 * PI * c) * expf(-t * 7) + n() * expf(-t * 60) * .5f; });
        make(S_CASH, 0.7f, [&](float t) {   // the till: a bell ding and a drawer
            float v = 0; static const float P[3] = { 1, 2.4f, 4.1f }; float u = t - .05f;
            if (u > 0) for (int i = 0; i < 3; i++) v += sinf(2 * PI * 1320 * P[i] * u) * expf(-u * (4 + i * 3)) / (1 + i);
            return v + n() * expf(-t * 40) * .4f * (t < .08f ? 1.0f : 0.0f); });
        make(S_PICKUP, 0.45f, [&](float t) { static const float F[3] = { 659.3f, 880, 1318.5f }; float v = 0; for (int i = 0; i < 3; i++) { float u = t - i * .06f; if (u > 0) v += (sinf(2 * PI * F[i] * u) + .25f * sinf(6 * PI * F[i] * u)) * expf(-u * 7); } return v; });
        a = b = 0; make(S_THUNDER, 2.4f, [&](float t) {   // a lightning crack rolling away into thunder
            float x = n(); a += (x - a) * (t < .05f ? .9f : .05f); b += (a - b) * .03f;
            return x * expf(-t * 40) * 1.2f + a * expf(-t * 1.6f) * 2 + b * expf(-t * .9f) * 3 * (.7f + .3f * sinf(t * 23)); });
        make(S_SHIELD, 0.6f, [&](float t) { return (sinf(2 * PI * 1567 * t) * .6f + sinf(2 * PI * 2349 * t) * .4f) * expf(-t * 6) + n() * expf(-t * 50) * .5f; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); int nd = 0; for (int i = 0; i < BUFS; i++) if (hdr[i].dwFlags & WHDR_DONE) nd++; if (nd == BUFS) underruns++;
        for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    // ---- the soundtrack: decoded in the background, the track you need first
    static DWORD WINAPI decThread(LPVOID p) { ((Audio*)p)->decodeAll(); return 0; }
    void decodeAll() {
        CoInitializeEx(0, COINIT_MULTITHREADED);
        while (!quit) {
            int pick = -1, c = cur;
            if (c >= 0 && !tr[c].tried) pick = c; else for (int i = 0; i < MU_COUNT; i++) if (!tr[i].tried) { pick = i; break; }
            if (pick < 0) break;
            decodeTrack(pick);
        }
        CoUninitialize();
    }
    void decodeTrack(int i) {
        Track& t = tr[i]; t.tried = true;
        HRSRC rs = FindResourceA(0, MAKEINTRESOURCEA(200 + i), MAKEINTRESOURCEA(10));
        if (!rs) { LOG("music %s: not baked into this build", MUS_TAG[i]); return; }
        const u8* b = (const u8*)LockResource(LoadResource(0, rs)); size_t n = SizeofResource(0, rs);
        auto rd = [&](size_t o) { u32 v; memcpy(&v, b + o, 4); return v; };
        if (!b || n < 24 || memcmp(b, "DGM1", 4)) { LOG("music %s: bad data", MUS_TAG[i]); return; }
        u32 rate = rd(4), loop = rd(8), pre = rd(12), fpn = rd(16); size_t o = 20 + (size_t)fpn * 2;
        if (o + 4 > n) return;
        u32 an = rd(o); o += 4; if (o + an > n) return;
        std::vector<short> fp(fpn); memcpy(fp.data(), b + 20, (size_t)fpn * 2);
        std::vector<short> pcm; unsigned drate = 0; double t0 = GetTickCount64() / 1000.0;
        if (!mfDecode(b + o, an, pcm, drate)) { LOG("music %s: Media Foundation can't decode it (no media features on this Windows?)", MUS_TAG[i]); return; }
        if (drate != rate) { LOG("music %s: decoded at %u Hz, expected %u", MUS_TAG[i], drate, rate); }
        float corr = 0; long at = mfAlign(pcm, (long)pre, fp.data(), (int)fpn, &corr);
        if ((size_t)(at + loop) * 2 > pcm.size()) { LOG("music %s: decoded too short", MUS_TAG[i]); return; }
        t.pcm.assign(pcm.begin() + (size_t)at * 2, pcm.begin() + (size_t)(at + loop) * 2); t.rate = drate; t.frames = loop;
        double sq = 0; for (size_t k = 0; k < t.pcm.size(); k += 7) sq += (double)t.pcm[k] * t.pcm[k];
        float rms = (float)sqrt(sq / tmax(1.0, t.pcm.size() / 7.0)) / 32768.0f;
        LOG("music %s: %.1f s loop, %u Hz, lead-in %ld (expected %u, match %.3f), rms %.3f, %.2f s to decode", MUS_TAG[i], loop / (double)drate, drate, at, pre, corr, rms, GetTickCount64() / 1000.0 - t0);
        MemoryBarrier(); t.ready = 1;
    }
    // switch to a track (crossfading), or -1 for silence. The same track keeps playing unless 'restart'.
    void music(int id, bool restart = false) {
        if (!ok) { cur = id; return; }
        EnterCriticalSection(&cs);
        if (id != cur) { if (cur >= 0 && fadeK > .05f) { prev = cur; posPrev = posCur; prevK = fadeK; } cur = id; posCur = 0; fadeK = 0; }
        else if (restart) { posCur = 0; fadeK = 0; }
        LeaveCriticalSection(&cs);
    }
    bool sampleTrack(int id, double& pos, float& L, float& R) {
        if (id < 0) return false; Track& t = tr[id]; if (!t.ready || !t.frames) return false;
        size_t i = (size_t)pos, j = i + 1 >= t.frames ? 0 : i + 1; float f = (float)(pos - i), k = t.gain / 32768.0f;
        L = (t.pcm[i * 2] + (t.pcm[j * 2] - t.pcm[i * 2]) * f) * k; R = (t.pcm[i * 2 + 1] + (t.pcm[j * 2 + 1] - t.pcm[i * 2 + 1]) * f) * k;
        pos += (double)t.rate / RATE; if (pos >= t.frames) pos -= t.frames; return true;
    }
    void mixInto(short* o) {
        static float m[N * 2]; float mk = musicK;
        EnterCriticalSection(&cs);
        for (int i = 0; i < N; i++) {
            float l = 0, rr = 0, a, b;
            if (sampleTrack(cur, posCur, a, b)) { fadeK = tmin(1.0f, fadeK + 1.0f / (RATE * .6f)); l += a * fadeK; rr += b * fadeK; }
            if (prev >= 0) { prevK -= 1.0f / (RATE * .9f); if (prevK <= 0) { prev = -1; prevK = 0; } else if (sampleTrack(prev, posPrev, a, b)) { l += a * prevK; rr += b * prevK; } }
            m[i * 2] = l * mk * .34f; m[i * 2 + 1] = rr * mk * .34f;
        }
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float xx = m[i] * vol; xx = xx / (1 + fabsf(xx) * 0.5f) * 1.2f; o[i] = (short)(clampf(xx, -1, 1) * 32000); }
    }
    void init(float vol) {
        ok = false; volume = vol; quit = false; musicK = 0; memset(lastPlay, 0, sizeof lastPlay);
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
        dth = CreateThread(0, 0, decThread, this, 0, 0);
    }
    void waitDecoded(int ms) { if (dth) WaitForSingleObject(dth, ms); }
    void shutdown() {
        quit = true; if (dth) { WaitForSingleObject(dth, 4000); dth = 0; }
        if (!ok) return; LOG("audio: %ld underruns this session", underruns); SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    // pan -1 (left) .. 1 (right). The same sound can't stack up more than once every 'gap' seconds.
    void play(int id, float gain, float pan = 0, float rate = 1, float now = -1, float gap = 0) {
        if (!ok) return; if (now >= 0) { if (now - lastPlay[id] < gap && now >= lastPlay[id]) return; lastPlay[id] = now; }
        pan = clampf(pan, -1, 1); Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = gain * sqrtf(.5f * (1 - pan)) * 1.41f; v.r = gain * sqrtf(.5f * (1 + pan)) * 1.41f;
        EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};
