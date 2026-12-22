// audio.h - the live output: WASAPI (shared, event driven) fed from its own thread. The UI hands over a copy of the song
// whenever something changes. 80 ms are kept queued: the 50 ms waveOut queue this replaced broke up on goochie's PC.
#pragma once
#include "engine.h"
#include <mmdeviceapi.h>
#include <audioclient.h>

struct Audio {
    static const int FR = 480, QUEUE = 8, HIST = 32;       // 10 ms blocks, how many are kept waiting
    Engine* e; CRITICAL_SECTION cs; float tmp[FR * 2]; HANDLE th, tried; volatile bool quit, ok; Project *pend, *trash; std::vector<Cmd> q;
    struct H { u64 at; Pos p; float lv[MAXC + 1]; } hist[HIST]; u64 made; int queued; LARGE_INTEGER stamp, freq; float scope[FR], peak;
    // for the self test: times the device ran dry, blocks made, emptiest the queue got (samples), a hiccup to fake (ms), slowest block (ms)
    volatile LONG drops, blocks, least, stall; volatile double worst;

    void start(const Project& s) {
        InitializeCriticalSection(&cs); e = new Engine(); e->init(); e->P = s; pend = trash = 0; quit = ok = false; made = 0; queued = 0; drops = blocks = stall = 0; least = 1 << 20; worst = 0; memset(hist, 0, sizeof hist); memset(scope, 0, sizeof scope); peak = 0; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&stamp);
        tried = CreateEventA(0, TRUE, FALSE, 0); th = CreateThread(0, 0, thread, this, 0, 0); WaitForSingleObject(tried, 3000);
    }
    // opens the default device, and opens it again if it goes away (headphones pulled out, format changed)
    static DWORD WINAPI thread(LPVOID p) {
        Audio* a = (Audio*)p; CoInitializeEx(0, COINIT_MULTITHREADED); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); fastFloats();
        if (HMODULE av = LoadLibraryA("avrt.dll")) { typedef HANDLE(WINAPI * Fn)(LPCSTR, LPDWORD); DWORD ix = 0; if (Fn fn = (Fn)(void*)GetProcAddress(av, "AvSetMmThreadCharacteristicsA")) fn("Pro Audio", &ix); }
        while (!a->quit) { a->run(); a->ok = false; SetEvent(a->tried); for (int i = 0; i < 10 && !a->quit; i++) Sleep(50); } CoUninitialize(); return 0;
    }
    void run() {
        static const GUID cEnum = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } }, iEnum = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
        static const GUID iClient = { 0x1CB9AD4C, 0xDBFA, 0x4c32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } }, iRender = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };
        IMMDeviceEnumerator* en = 0; IMMDevice* d = 0; IAudioClient* c = 0; IAudioRenderClient* r = 0; HANDLE ev = CreateEventA(0, FALSE, FALSE, 0); UINT32 cap = 0, pad = 0;
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_IEEE_FLOAT; f.nChannels = 2; f.nSamplesPerSec = SR; f.wBitsPerSample = 32; f.nBlockAlign = 8; f.nAvgBytesPerSec = SR * 8;
        // flags: event driven, convert from 48 kHz float to whatever the device runs at, with the good resampler
        bool g = SUCCEEDED(CoCreateInstance(cEnum, 0, CLSCTX_ALL, iEnum, (void**)&en)) && SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &d)) && SUCCEEDED(d->Activate(iClient, CLSCTX_ALL, 0, (void**)&c))
            && SUCCEEDED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, 0x00040000 | 0x80000000 | 0x08000000, 1000000, 0, &f, 0)) && SUCCEEDED(c->SetEventHandle(ev)) && SUCCEEDED(c->GetBufferSize(&cap)) && SUCCEEDED(c->GetService(iRender, (void**)&r));
        if (g) {
            int want = tmin((int)cap, QUEUE * FR); g = fill(r, 0, want) && SUCCEEDED(c->Start()); if (g) { ok = true; SetEvent(tried); }
            while (g && !quit) { WaitForSingleObject(ev, 200); if (stall) { Sleep(stall); stall = 0; } if (FAILED(c->GetCurrentPadding(&pad))) break; if (!pad) drops = drops + 1; if ((LONG)pad < least) least = (LONG)pad; g = fill(r, (int)pad, want); }
            c->Stop();
        }
        if (r) r->Release(); if (c) c->Release(); if (d) d->Release(); if (en) en->Release(); CloseHandle(ev);
    }
    bool fill(IAudioRenderClient* r, int pad, int want) { for (; pad + FR <= want; pad += FR) { BYTE* o; if (FAILED(r->GetBuffer(FR, &o))) return false; block((float*)o, pad + FR); if (FAILED(r->ReleaseBuffer(FR, 0))) return false; } return true; }
    void apply() {
        std::vector<Cmd> l; Project* np; EnterCriticalSection(&cs); np = pend; pend = 0; l.swap(q); LeaveCriticalSection(&cs);
        if (np) { std::swap(e->P, *np); EnterCriticalSection(&cs); Project* o = trash; trash = np; LeaveCriticalSection(&cs); delete o; }        // the UI thread frees it, so this one needn't
        for (const Cmd& c : l) { if (c.type == CMD_PLAY) e->play(c.a != 0, c.b, c.c); else if (c.type == CMD_STOP) e->stop(); else if (c.type == CMD_QUEUE) e->queued = c.a; else e->preview(c); }
    }
    void block(float* out, int waiting) {
        LARGE_INTEGER ta, tb; QueryPerformanceCounter(&ta); apply(); Pos p = e->pos(); e->render(tmp, FR); float pk = 0; for (int k = 0; k < FR * 2; k++) { pk = tmax(pk, fabsf(tmp[k])); out[k] = clampf(tmp[k], -1, 1); }
        QueryPerformanceCounter(&tb); worst = tmax((double)worst, (tb.QuadPart - ta.QuadPart) * 1000.0 / freq.QuadPart); blocks = blocks + 1;
        EnterCriticalSection(&cs); H& h = hist[(made / FR) % HIST]; h.at = made; h.p = p; memcpy(h.lv, e->level, sizeof h.lv); made += FR; queued = waiting; for (int k = 0; k < FR; k++) scope[k] = (tmp[k * 2] + tmp[k * 2 + 1]) * 0.5f; peak = tmax(pk, peak * 0.93f); stamp = tb; LeaveCriticalSection(&cs);
    }
    void setProject(const Project& s) { if (!th) return; Project* n = new Project(s); EnterCriticalSection(&cs); Project *o = pend, *t = trash; pend = n; trash = 0; LeaveCriticalSection(&cs); delete o; delete t; }
    void send(const Cmd& c) { if (!ok) return; EnterCriticalSection(&cs); if (q.size() < 256) q.push_back(c); LeaveCriticalSection(&cs); }
    // where the music is as heard right now, not as rendered: what's still queued is taken off
    Pos where(float bpm, float* lv) {
        Pos p; memset(&p, 0, sizeof p); p.block = p.queued = -1; if (!ok) return p; LARGE_INTEGER now; EnterCriticalSection(&cs); QueryPerformanceCounter(&now);
        double at = (double)made - queued + tmin((double)queued, (double)(now.QuadPart - stamp.QuadPart) / freq.QuadPart * SR); int n = (int)tmin<u64>(HIST, made / FR); u64 last = made / FR; const H* h = 0; for (int i = 0; i < n; i++) { h = &hist[(last - 1 - i) % HIST]; if ((double)h->at <= at) break; }
        if (h) { p = h->p; if (p.playing) { double more = tmax(0.0, at - (double)h->at) * bpm / 60 * PPB / SR; p.tick += more; p.run += more; } memcpy(lv, h->lv, sizeof h->lv); p.queued = hist[(last - 1) % HIST].p.queued; } LeaveCriticalSection(&cs); return p;
    }
    void stop() { if (!th) return; quit = true; WaitForSingleObject(th, 3000); th = 0; ok = false; }
};
