// audio.h - everything you hear is made here from how much is moving: bubbles for liquid, squelch for sticky, patter for grains.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 4242;
    volatile float liquid = 0, sticky = 0, grains = 0, hum = 0, air = 0, fire = 0, vol = 0.8f; volatile float bang = 0; volatile long pops = 0; volatile float popF = 500;
    struct B { float f, t, d, a, p, pan, up; } b[40] = {}; float sl = 0, ss = 0, sg = 0, sh = 0, sa = 0, sf = 0, n1 = 0, n2 = 0, n3 = 0, n4 = 0, g = 0, sv = 0; double hp = 0; long seen = 0; float eL[9000] = {}, eR[9000] = {}; int ep = 0;
    void blip(float f, float d, float a, float up) { for (B& x : b) if (x.a <= 0) { x.f = f; x.t = 0; x.d = d; x.a = a; x.p = 0; x.up = up; x.pan = rnd01(r); return; } }
    void mix(short* o) {
        for (int i = 0; i < N; i++) {
            float k = 0.0012f; sl += (liquid - sl) * k; ss += (sticky - ss) * k; sg += (grains - sg) * k; sh += (hum - sh) * k; sa += (air - sa) * k; sf += (fire - sf) * k; sv += (vol - sv) * k;
            if (rnd01(r) * RATE < 170 * sl) blip(320 + 1500 * rnd01(r) * rnd01(r), 24 + 45 * rnd01(r), 0.035f + 0.05f * sl * rnd01(r), 5);      // bubbles closing
            if (rnd01(r) * RATE < 30 * ss) blip(85 + 260 * rnd01(r), 14 + 16 * rnd01(r), 0.07f + 0.09f * rnd01(r), rnd01(r) < 0.5f ? 9.0f : -3.0f); // squelch
            if (seen != pops) { seen = pops; blip(popF, 26, 0.24f, 3.5f); }
            float x = rnd01(r) * 2 - 1, L = 0, R = 0; n1 += (x - n1) * 0.09f; n2 += (n1 - n2) * 0.03f; n3 += (x - n3) * 0.45f; n4 += (x - n4) * 0.012f; float w = (n1 - n2) * 0.10f * sl; L += w; R += w;
            if (rnd01(r) * RATE < 2600 * sg) g = 0.25f + rnd01(r) * 0.75f; g *= 0.94f; w = (x - n3) * g * 0.16f * tmin(1.0f, sg * 2); L += w; R += w * 0.9f; w = n4 * sa * 1.1f + (n1 - n2) * sa * 0.18f; L += w; R += w; if (rnd01(r) * RATE < 14 * sf) g = 0.9f; w = n4 * sf * 0.7f; L += w; R += w;
            if (bang > 0.0005f) { w = (n4 * 5.0f + n2 * 1.6f + x * 0.05f) * bang; L += w; R += w; bang = bang * 0.99988f; } // powder going up
            if (sh > 0.001f) { hp += 1.0 / RATE; w = (sinf((float)fmod(hp * 60, 1.0) * 2 * PI) * 0.6f + sinf((float)fmod(hp * 120.4, 1.0) * 2 * PI) * 0.35f + sinf((float)fmod(hp * 180, 1.0) * 2 * PI) * 0.12f) * sh * 0.09f; L += w; R += w; }
            for (B& q : b) if (q.a > 0) { q.t += 1.0f / RATE; float f = q.f * (1 + q.up * q.t); q.p += tmax(30.0f, f) / RATE; q.p -= floorf(q.p); float e = expf(-q.t * q.d) * tmin(1.0f, q.t * 700); w = sinf(q.p * 2 * PI) * e * q.a; L += w * (1 - 0.7f * q.pan); R += w * (0.3f + 0.7f * q.pan); if (q.t * q.d > 7) q.a = 0; }
            float a = eL[ep], c = eR[(ep + 2311) % 9000]; eL[ep] = (L + c * 0.35f) * 0.6f; eR[ep] = (R + a * 0.35f) * 0.6f; ep = (ep + 1) % 9000; L += a * 0.25f; R += c * 0.25f; L *= sv * 1.5f; R *= sv * 1.5f; L /= 1 + fabsf(L); R /= 1 + fabsf(R); o[i * 2] = (short)(L * 30000); o[i * 2 + 1] = (short)(R * 30000);
        }
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void init() {
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void pop(float f) { popF = f; InterlockedIncrement(&pops); }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); waveOutClose(dev); ok = false; }
};
