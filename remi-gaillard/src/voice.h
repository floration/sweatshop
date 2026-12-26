// voice.h - what the man with the book says, and Windows' own speech (SAPI, part of every Windows) saying it. The lines are spoken into
// memory once, on a thread of their own after the game has started, and then played like any other sound. Without a voice there is only the text.
#pragma once
#include "base.h"
#include <windows.h>
#include <objbase.h>
#include <sapi.h>

// need: 0 always fits, 1 he had his book, 2 he had his can, 3 his hands were empty already, 4 the ball is lying in his lap
struct Quip { const char* s; int need; bool finger; };
static const Quip QUIPS[] = {
    { "Fuck you!", 0, true }, { "Watch it, buddy!", 0, false }, { "Ow! What the hell, man?", 0, false }, { "Are you serious right now?", 0, false }, { "Do I look like a goal to you?", 0, false }, { "The goal is over there, genius!", 0, false }, { "Nice aim, dickhead.", 0, true }, { "Un. Fucking. Believable.", 0, false },
    { "I was reading that!", 1, false }, { "I lost my page, you prick!", 1, true }, { "It was just getting good!", 1, false }, { "You owe me a drink!", 2, false }, { "That was a fresh can, asshole!", 2, true }, { "Great. Now I'm sticky.", 2, false },
    { "Again? Really?", 3, false }, { "Piss off!", 3, true }, { "I have nothing left to spill!", 3, false }, { "Quit it!", 3, false }, { "Keep your damn ball!", 4, false }, { "Not a ball stand, pal.", 4, false } };
static const int NQUIPS = sizeof QUIPS / sizeof QUIPS[0];

struct Voices {
    static const int RATE = 44100; std::vector<float> line[NQUIPS]; char who[96] = ""; volatile LONG ready = 0; HANDLE th = 0;
    static ISpObjectToken* pick(const wchar_t* need) {
        ISpObjectTokenCategory* c = 0; IEnumSpObjectTokens* e = 0; ISpObjectToken* t = 0; if (FAILED(CoCreateInstance(__uuidof(SpObjectTokenCategory), 0, CLSCTX_ALL, __uuidof(ISpObjectTokenCategory), (void**)&c))) return 0;
        if (SUCCEEDED(c->SetId(SPCAT_VOICES, FALSE)) && SUCCEEDED(c->EnumTokens(need, 0, &e)) && e) { ULONG n = 0; if (e->Next(1, &t, &n) != S_OK) t = 0; e->Release(); } c->Release(); return t;
    }
    void make() {
        if (FAILED(CoInitializeEx(0, COINIT_MULTITHREADED))) return; ISpVoice* v = 0; static const GUID WFEX = { 0xC31ADBAE, 0x527F, 0x4ff5, { 0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C } };
        if (SUCCEEDED(CoCreateInstance(__uuidof(SpVoice), 0, CLSCTX_ALL, __uuidof(ISpVoice), (void**)&v)) && v) {
            const wchar_t* W[6] = { L"Language=409;Gender=Male", L"Language=809;Gender=Male", L"Language=409", L"Language=809", L"Gender=Male", L"" }; ISpObjectToken* t = 0; for (int i = 0; i < 6 && !t; i++) t = pick(W[i]);
            if (t) { LPWSTR s = 0; if (SUCCEEDED(t->GetStringValue(0, &s)) && s) { for (int i = 0; i < 95 && s[i]; i++) { who[i] = s[i] < 127 ? (char)s[i] : '?'; who[i + 1] = 0; } CoTaskMemFree(s); } v->SetVoice(t); t->Release(); }
            WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = RATE * 2; bool all = true; v->SetRate(2);
            for (int i = 0; i < NQUIPS; i++) { IStream* mem = 0; ISpStream* st = 0; if (FAILED(CreateStreamOnHGlobal(0, TRUE, &mem))) { all = false; break; }
                if (SUCCEEDED(CoCreateInstance(__uuidof(SpStream), 0, CLSCTX_ALL, __uuidof(ISpStream), (void**)&st)) && SUCCEEDED(st->SetBaseStream(mem, WFEX, &f)) && SUCCEEDED(v->SetOutput(st, TRUE))) {
                    std::wstring w = L"<pitch absmiddle=\"-3\">"; for (const char* c = QUIPS[i].s; *c; c++) w += (wchar_t)*c; w += L"</pitch>"; if (FAILED(v->Speak(w.c_str(), SPF_IS_XML, 0))) all = false; STATSTG ss = {}; HGLOBAL h = 0; mem->Stat(&ss, STATFLAG_NONAME); size_t n = (size_t)ss.cbSize.QuadPart / 2; if (SUCCEEDED(GetHGlobalFromStream(mem, &h)) && n) { const short* p = (const short*)GlobalLock(h); if (p) { polish(p, n, line[i]); GlobalUnlock(h); } }
                } else all = false; if (st) st->Release(); mem->Release(); }
            v->SetOutput(0, FALSE); v->Release(); if (all) InterlockedExchange(&ready, 1); }
        CoUninitialize();
    }
    // the silence at both ends comes off, and he gets louder than Windows would have him
    static void polish(const short* p, size_t n, std::vector<float>& o) {
        int pk = 1; for (size_t i = 0; i < n; i++) pk = tmax(pk, abs((int)p[i])); size_t a = 0, b = n; while (a < b && abs((int)p[a]) < pk / 60) a++; while (b > a && abs((int)p[b - 1]) < pk / 60) b--; o.resize(b - a); for (size_t i = a; i < b; i++) { float x = p[i] / (float)pk * 1.7f; o[i - a] = x / (1 + fabsf(x) * 0.55f) * tmin(1.0f, (b - i) / 400.0f); }
    }
    float secs(int i) const { return ready ? line[i].size() / (float)RATE : 0; }
    static DWORD WINAPI run(LPVOID p) { ((Voices*)p)->make(); return 0; }
    void start() { th = CreateThread(0, 0, run, this, 0, 0); if (th) SetThreadPriority(th, THREAD_PRIORITY_BELOW_NORMAL); }
    void stop() { if (th) WaitForSingleObject(th, 4000); }
};
