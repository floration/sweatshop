// audio.h - every sound is synthesized at startup and mixed in its own thread (waveOut).
#pragma once
#include "base.h"
enum { S_WHOOSH, S_WHOOSH2, S_PUNCH, S_SMACK, S_CRACK, S_BOOM, S_STEP_, S_JUMP_, S_THUD, S_METAL, S_KO_, S_CLICK, S_GUST, S_STONE, S_LEAF, S_FLAME, S_COUNT };
struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 4; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; }; std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r;
    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); const size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.f, (m - i) / 400.f) * tmin(1.f, i / 10.f) / pk; }
    struct Res { float a = 0, b = 0; float go(float x, float f, float q) { float w = 2 * PI * f / RATE; a += w * (x - a * q - b); b += w * a; return a; } };
    void synth() {
        const float T = 2 * PI; auto thud = [&](float t, float f, float d) { return sinf(T * (f * t + f * .04f * (1 - expf(-t * 40)))) * expf(-t * d); };
        { Res q; make(S_WHOOSH, .16f, [&](float t) { const float u = t / .16f; return q.go(n(), 900 + 2400 * u, .7f) * powf(sinf(PI * u), 2); }); } { Res q; make(S_WHOOSH2, .30f, [&](float t) { const float u = t / .30f; return q.go(n(), 350 + 1100 * sinf(PI * u), .7f) * powf(sinf(PI * u), 2); }); }
        { Res q; make(S_PUNCH, .14f, [&](float t) { return thud(t, 150, 34) + .8f * q.go(n(), 1500, .6f) * expf(-t * 70); }); } { Res q; make(S_SMACK, .20f, [&](float t) { return thud(t, 105, 22) + 1.1f * q.go(n(), 2100, .5f) * expf(-t * 48); }); }
        { Res q; make(S_CRACK, .32f, [&](float t) { return thud(t, 74, 13) + 1.2f * q.go(n(), 1300, .5f) * expf(-t * 26) + .6f * n() * expf(-t * 110); }); } { Res q; make(S_BOOM, .7f, [&](float t) { return thud(t, 46, 6) + .6f * q.go(n(), 300, .6f) * expf(-t * 9); }); }
        { Res q; make(S_STEP_, .06f, [&](float t) { return q.go(n(), 700, .6f) * expf(-t * 90); }); } { Res q; make(S_JUMP_, .13f, [&](float t) { return q.go(n(), 500 + 5000 * t, .7f) * sinf(PI * t / .13f); }); } { Res q; make(S_THUD, .18f, [&](float t) { return thud(t, 82, 26) + .3f * q.go(n(), 500, .6f) * expf(-t * 40); }); }
        make(S_METAL, .22f, [&](float t) { return (sinf(T * 1830 * t) + .7f * sinf(T * 2710 * t) + .5f * sinf(T * 4230 * t)) * expf(-t * 24); }); { Res q; make(S_KO_, 1.1f, [&](float t) { return thud(t, 52, 4) + .9f * q.go(n(), 1800 * expf(-t * 3) + 120, .5f) * expf(-t * 4); }); } make(S_CLICK, .04f, [&](float t) { return thud(t, 900, 110); });
        { Res q; make(S_GUST, .28f, [&](float t) { const float u = t / .28f; return q.go(n(), 1400 + 900 * sinf(u * 22), .25f) * sinf(PI * u); }); } { Res q; float g = 0; make(S_STONE, .40f, [&](float t) { if (r.f() < .004f) g = 1; g *= .992f; return thud(t, 62, 10) + q.go(n() * (g + .15f), 480, .5f) * expf(-t * 7); }); }
        { Res q; float g = 0; make(S_LEAF, .24f, [&](float t) { if (r.f() < .008f) g = 1; g *= .985f; return q.go(n() * g, 3800, .6f) * sinf(PI * t / .24f); }); } { Res q; float g = .5f; make(S_FLAME, .42f, [&](float t) { g += (r.f() - g) * .01f; return q.go(n(), 420 + 700 * g, .5f) * g * sinf(PI * powf(t / .42f, .5f)); }); }
    }
    static DWORD WINAPI thread(LPVOID p) { Audio* a = (Audio*)p; while (!a->quit) { WaitForSingleObject(a->ev, 50); for (int i = 0; i < BUFS && !a->quit; i++) if (a->hdr[i].dwFlags & WHDR_DONE) { a->mix(a->buf[i]); a->hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(a->dev, &a->hdr[i], sizeof(WAVEHDR)); } } return 0; }
    void mix(short* o) {
        float m[N * 2] = {}; EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool end = false; for (int i = 0; i < N; i++) { const size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { end = true; break; } const float x = s[p] + (s[p + 1] - s[p]) * (float)(v.pos - p); m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (end) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { const float x = m[i]; o[i] = (short)(x / (1 + fabsf(x) * .6f) * 26000); }
    }
    void init() {
        InitializeCriticalSection(&cs); r.s = 4242; synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); memset(buf, 0, sizeof buf); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); waveOutClose(dev); ok = false; }
    void play(int id, float gain, float rate = 1, float pan = 0) { if (!ok) return; Voice v = { &snd[id], 0, rate * r.f(.94f, 1.06f), gain * tmin(1.f, 1 - pan), gain * tmin(1.f, 1 + pan) }; EnterCriticalSection(&cs); if (voices.size() < 32) voices.push_back(v); LeaveCriticalSection(&cs); }
};
