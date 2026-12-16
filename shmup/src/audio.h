// audio.h - the music is two rock tracks made in REAPER from usbTypeF's instrument library (see README), baked into
// the exe as 4-bit IMA ADPCM, 32 kHz stereo, and crossfaded: "Dust Devil" on the trail, "High Noon" for the bosses.
// The sound effects (six-gun, ricochets, dynamite) are synthesised at startup. waveOut, no libraries.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

// ---- a baked music loop. Format (tools\bake_music.ps1): "CFM1", rate, channels (2), frames, block frames, then blocks
// of: left predictor (i16), left index (u8), 0, right predictor (i16), right index (u8), 0, then one byte per frame.
struct Stream {
    std::vector<short> pcm; u32 rate = 0, frames = 0; double pos = 0; float gain = 1;
    bool ok() const { return frames > 0; }
    void load(const u8* b, size_t n, const char* name, float targetRms) {
        auto rd = [&](size_t o) { return (u32)b[o] | ((u32)b[o + 1] << 8) | ((u32)b[o + 2] << 16) | ((u32)b[o + 3] << 24); };
        if (n < 20 || memcmp(b, "CFM1", 4) != 0) { LOG("music %s: not baked into this build", name); return; }
        rate = rd(4); u32 ch = rd(8), fr = rd(12), bf = rd(16); if (ch != 2 || !bf) return;
        static const int STEP[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
        static const int IDX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
        pcm.resize((size_t)fr * 2); size_t o = 20; double sq = 0;
        for (u32 f0 = 0; f0 < fr; f0 += bf) {
            if (o + 8 > n) break;
            int pred[2], ix[2];
            for (int c = 0; c < 2; c++) { pred[c] = (short)(b[o] | (b[o + 1] << 8)); ix[c] = tmin(88, (int)b[o + 2]); o += 4; }
            u32 cnt = tmin(bf, fr - f0);
            for (u32 i = 0; i < cnt && o < n; i++, o++) for (int c = 0; c < 2; c++) {
                int code = c ? (b[o] >> 4) : (b[o] & 15), st = STEP[ix[c]], d = st >> 3;
                if (code & 4) d += st; if (code & 2) d += st >> 1; if (code & 1) d += st >> 2;
                pred[c] = tmax(-32768, tmin(32767, pred[c] + ((code & 8) ? -d : d))); ix[c] = tmax(0, tmin(88, ix[c] + IDX[code & 7]));
                pcm[(size_t)(f0 + i) * 2 + c] = (short)pred[c]; sq += (double)pred[c] * pred[c];
            }
        }
        frames = fr; float rms = (float)sqrt(sq / tmax(1.0, (double)fr * 2)) / 32768.0f;
        gain = rms > 1e-5f ? targetRms / rms : 1;
        LOG("music %s: %.1f s, %u Hz, rms %.3f, gain %.2f", name, fr / (double)rate, rate, rms, gain);
    }
    void sample(float& L, float& R, int outRate) {
        size_t i = (size_t)pos, j = i + 1 >= frames ? 0 : i + 1; float f = (float)(pos - i), k = gain / 32768.0f;
        L = (pcm[i * 2] + (pcm[j * 2] - pcm[i * 2]) * f) * k; R = (pcm[i * 2 + 1] + (pcm[j * 2 + 1] - pcm[i * 2 + 1]) * f) * k;
        pos += (double)rate / outRate; if (pos >= frames) pos -= frames;
    }
};
static const u8 MUSIC_DUST[] = {
#include "music_dust.inc"
};
static const u8 MUSIC_NOON[] = {
#include "music_noon.inc"
};

enum Snd { S_SHOT, S_HIT, S_ESHOT, S_EBIG, S_BOOM, S_BIGBOOM, S_GRAZE, S_ITEM, S_POWER, S_DYNAMITE, S_DEATH, S_CARD, S_EXTEND, S_BELL, S_UI, S_SELECT, S_RICOCHET, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 8;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok;
    volatile float volume = .8f, musicK = 0, want = 0;   // want: 0 the trail theme, 1 the boss theme
    volatile long underruns = 0; u32 r = 12345; Stream trDust, trNoon; float mixK = 0; float lastPlay[S_COUNT];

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
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); int nd = 0; for (int i = 0; i < BUFS; i++) if (hdr[i].dwFlags & WHDR_DONE) nd++; if (nd == BUFS) underruns++;
        for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2]; float mk = musicK;
        for (int i = 0; i < N; i++) {
            mixK += (want - mixK) * .00006f; float l = 0, rr = 0;
            if (mk > .001f && mixK < .999f && trDust.ok()) { float a, b; trDust.sample(a, b, RATE); l += a * (1 - mixK); rr += b * (1 - mixK); }
            if (mk > .001f && mixK > .001f && trNoon.ok()) { float a, b; trNoon.sample(a, b, RATE); l += a * mixK; rr += b * mixK; }
            m[i * 2] = l * mk * .34f; m[i * 2 + 1] = rr * mk * .34f;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float xx = m[i] * vol; xx = xx / (1 + fabsf(xx) * 0.5f) * 1.2f; o[i] = (short)(clampf(xx, -1, 1) * 32000); }
    }
    void init(float vol) {
        ok = false; volume = vol; quit = false; musicK = 0; memset(lastPlay, 0, sizeof lastPlay);
        trDust.load(MUSIC_DUST, sizeof MUSIC_DUST, "dust devil", .12f); trNoon.load(MUSIC_NOON, sizeof MUSIC_NOON, "high noon", .12f);
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void restartMusic(int which) { EnterCriticalSection(&cs); if (which == 0) trDust.pos = 0; else trNoon.pos = 0; LeaveCriticalSection(&cs); }
    void shutdown() { if (!ok) return; LOG("audio: %ld underruns this session", underruns); quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    // pan -1 (left) .. 1 (right). The same sound can't stack up more than once every 'gap' seconds.
    void play(int id, float gain, float pan = 0, float rate = 1, float now = -1, float gap = 0) {
        if (!ok) return; if (now >= 0) { if (now - lastPlay[id] < gap && now >= lastPlay[id]) return; lastPlay[id] = now; }
        pan = clampf(pan, -1, 1); Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = gain * sqrtf(.5f * (1 - pan)) * 1.41f; v.r = gain * sqrtf(.5f * (1 + pan)) * 1.41f;
        EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};
