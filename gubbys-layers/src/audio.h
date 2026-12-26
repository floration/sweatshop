// audio.h - every sound is made here: soft clay pops and squishes, and a small toy band (thumb piano, bass, shaker, whistle) that makes up its tune as it goes.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
enum Snd { S_CUT, S_BUY, S_CLICK, S_NO, S_LAYER, S_FIRE, S_POT, S_CHOMP, S_GULP, S_PLANET, S_STAR };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 5; enum Ty { PLUCK, BASS, WHISTLE, NOISE, POP, THUD, BELL };
    struct Voice { Ty ty; float f, amp, dec, pan; int wait; float slide; bool music; double ph; float t, lp, bp; };
    std::vector<Voice> v; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false, ready = false; volatile float volS = 0.7f, volM = 0.5f; volatile int mood = 0; int left = 0, step = 0; u32 rs = 77, ns = 9123; int mel = 4;
    void add(Ty ty, float f, float amp, float dec, float pan = 0, float wait = 0, float slide = 0, bool music = false) { if (v.size() > 90) return; Voice q = { ty, f, amp, dec, pan, (int)(wait * RATE), slide, music, 0, 0, 0, 0 }; v.push_back(q); }
    static float note(int d) { static const int S[5] = { 0, 2, 4, 7, 9 }; int o = d >= 0 ? d / 5 : -((4 - d) / 5); return 261.63f * powf(2, (S[d - o * 5] + o * 12) / 12.0f); }
    void play(int s, float g = 1, float r = 1) {
        if (!ready) return; EnterCriticalSection(&cs);
        switch (s) {
        case S_CUT: add(POP, 420 * r, 0.10f * g, 26, 0, 0, 900); add(NOISE, 2600 * r, 0.05f * g, 45); break; case S_BUY: add(POP, 300 * r, 0.30f * g, 15, 0, 0, 1300); add(PLUCK, 523 * r, 0.12f * g, 9, 0, 0.03f); break;
        case S_CLICK: add(POP, 520 * r, 0.20f * g, 32, 0, 0, 500); break; case S_NO: add(THUD, 130, 0.30f * g, 18); add(POP, 170, 0.14f * g, 20, 0, 0.06f, -300); break;
        case S_LAYER: add(THUD, 78, 0.9f * g, 6); add(NOISE, 700, 0.30f * g, 7); for (int i = 0; i < 5; i++) add(PLUCK, note(5 + i), 0.16f * g, 5, (i - 2) * 0.3f, 0.10f + i * 0.07f); break;
        case S_FIRE: add(NOISE, 420, 0.65f * g, 1.7f, 0, 0, 900); add(THUD, 60, 0.5f * g, 3); for (int i = 0; i < 9; i++) add(NOISE, 3200, 0.10f, 70, frnd(-0.6f, 0.6f), 0.15f + frnd(0, 0.9f)); break;
        case S_POT: add(BELL, 880 * r, 0.16f * g, 5); add(BELL, 1320 * r, 0.08f * g, 6, 0, 0.05f); break; case S_CHOMP: add(THUD, 95 * r, 0.9f * g, 11); add(NOISE, 1100 * r, 0.40f * g, 20); add(NOISE, 600, 0.22f * g, 12, 0, 0.07f); break;
        case S_GULP: add(POP, 190, 0.6f * g, 7, 0, 0, 420); add(THUD, 55, 0.6f * g, 5, 0, 0.12f); break; case S_PLANET: for (int i = 0; i < 9; i++) add(BELL, note(3 + i), 0.13f * g, 2.2f, (i % 3 - 1) * 0.5f, i * 0.09f); break;
        case S_STAR: for (int i = 0; i < 4; i++) add(BELL, note(8 + i * 2), 0.10f * g, 5, 0, i * 0.06f); break; }
        LeaveCriticalSection(&cs);
    }
    void seq() { // one eighth note
        static const int ROOT[4][8] = { { 0, 0, -1, -1, -2, -2, 1, 2 }, { 0, 0, -2, -2, 1, 1, -1, -1 }, { -1, -1, 0, 0, -2, -2, 2, 1 }, { 0, -1, -2, -1, 0, 1, 2, 1 } }; const int bar_ = step / 8, st = step % 8, root = ROOT[mood & 3][bar_ % 8]; const float sw = st & 1 ? 0.035f : 0; const bool thin = bar_ % 16 < 2;
        if (st == 0 || (st == 5 && !thin)) add(BASS, note(root - 5 + (st ? 2 : 0)) * 0.5f, 0.30f, 3.0f, 0, sw, 0, true); if (st % 2 == 0 || rnd01(rs) < 0.4f) add(PLUCK, note(root + (st * 3 + bar_) % 5), 0.085f, 5, st % 2 ? 0.45f : -0.45f, sw, 0, true); if (!thin) add(NOISE, 6500, st % 4 == 2 ? 0.035f : 0.016f, 55, 0.3f, sw, 0, true); if (!thin && st == 4) add(THUD, 150, 0.10f, 16, 0, 0, 0, true);
        if (bar_ % 8 >= 2 && rnd01(rs) < (st % 2 ? 0.28f : 0.58f)) { mel += (int)(rnd32(rs) >> 5) % 5 - 2; if (mel < 2) mel = 4; if (mel > 11) mel = 8; if (st == 0) mel = root + 5 + (int)(rnd32(rs) >> 4) % 3; const bool wh = bar_ % 16 >= 8; add(wh ? WHISTLE : PLUCK, note(mel) * (wh ? 1.0f : 2.0f), wh ? 0.075f : 0.11f, wh ? 4.5f : 6, 0.1f, sw, 0, true); } step++;
    }
    void mix(short* o) {
        float m[N * 2] = {}; EnterCriticalSection(&cs); if (left <= 0) { seq(); left += (int)(RATE * 60 / 92.0f / 2); } left -= N; const float ms = volM * volM * 1.6f, ss = volS * volS * 1.5f; const float D = 1.0f / RATE;
        for (size_t k = 0; k < v.size();) {
            Voice& q = v[k]; const float a = (q.music ? ms : ss) * q.amp; bool done = false;
            for (int i = 0; i < N; i++) {
                if (q.wait > 0) { q.wait--; continue; } const float e = expf(-q.t * q.dec) * tmin(1.0f, q.t * (q.ty == WHISTLE ? 25.0f : 700.0f)); if (q.t > 0.02f && e < 0.0008f) { done = true; break; } float s = 0; const float w = 6.2831853f * (float)q.ph; q.ph += (q.f + q.slide * q.t * (q.ty == POP ? expf(-q.t * 9) * 3 : 0)) * D; if (q.ph > 1000) q.ph -= 1000;
                switch (q.ty) { case PLUCK: s = sinf(w) + 0.35f * sinf(w * 3.01f) * expf(-q.t * 22) + 0.18f * sinf(w * 5.4f) * expf(-q.t * 60); break; case BASS: s = sinf(w) + 0.30f * sinf(w * 2) * expf(-q.t * 6); break; case WHISTLE: s = sinf(w + 0.06f * sinf(q.t * 34) * tmin(1.0f, q.t * 5) * 6) + 0.08f * sinf(w * 2); break; case POP: s = sinf(w); break; case THUD: s = sinf(w * (1 + 0.0f)) + 0.4f * sinf(w * 1.5f) * expf(-q.t * 40); break; case BELL: s = sinf(w) + 0.45f * sinf(w * 2.76f) * expf(-q.t * 7) + 0.2f * sinf(w * 5.4f) * expf(-q.t * 16); break;
                case NOISE: { float n = (float)(rnd32(ns) >> 8) / 8388608.0f - 1, c = clampf(6.2831853f * (q.f + q.slide * q.t) * D, 0.01f, 0.9f); q.lp += c * (n - q.lp - q.bp * 0.7f); q.bp += c * q.lp; s = q.lp * 1.6f; break; } }
                q.t += D; s *= e * a; m[i * 2] += s * (1 - q.pan * 0.6f); m[i * 2 + 1] += s * (1 + q.pan * 0.6f);
            }
            if (done) { v[k] = v.back(); v.pop_back(); } else k++;
        }
        LeaveCriticalSection(&cs); for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * 0.5f); o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void init() {
        InitializeCriticalSection(&cs); ready = true; WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); ready = false; return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    // plays a minute of music and every sound without a sound card. Returns false for silence, clipping or a broken number
    bool test(int& peak) { InitializeCriticalSection(&cs); ready = true; short o[N * 2]; peak = 0; double sum = 0; for (int i = 0; i < 5200; i++) { if (i % 60 == 0) play(i / 60 % 11); mix(o); for (short x : o) { peak = tmax(peak, abs((int)x)); sum += abs((int)x); } } return peak > 4000 && peak < 31500 && sum > 1e8; }
};
