// files.h - read any sound file Windows can decode (wav directly; mp3, m4a, flac, wma through Media Foundation) and write wav.
#pragma once
#include "dsp.h"
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

struct Clip { std::vector<float> l, r; float rate = SR; size_t size() const { return l.size(); } std::vector<float> mono() const { std::vector<float> m(l.size()); for (size_t i = 0; i < m.size(); i++) m[i] = 0.5f * (l[i] + r[i]); return m; } };

static void resampleTo(Clip& c, float rate) {
    if (fabsf(c.rate - rate) < 0.5f || c.l.empty()) { c.rate = rate; return; } double st = c.rate / rate; size_t n = (size_t)(c.l.size() / st); float cut = tmin(1.0f, rate / c.rate) * 0.95f;
    for (std::vector<float>* v : { &c.l, &c.r }) { std::vector<float> o(n); const int H = 16; int N = (int)v->size(); int span = (int)ceilf(H / cut); for (size_t i = 0; i < n; i++) { double p = i * st; int b = (int)p; float s = 0; for (int k = b - span + 1; k <= b + span; k++) { if (k < 0 || k >= N) continue; float x = (float)(p - k); float w = 0.5f + 0.5f * cosf(PI * clampf(x / (span + 0.5f), -1, 1)); float a = PI * x * cut; s += (*v)[k] * w * (fabsf(a) < 1e-5f ? 1 : sinf(a) / a) * cut; } o[i] = s; } v->swap(o); } c.rate = rate;
}
static bool readWav(const char* path, Clip& c) {
    FILE* f = fopen(path, "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); std::vector<u8> d(tmax(n, 0L)); if (n < 44 || fread(d.data(), 1, n, f) != (size_t)n) { fclose(f); return false; } fclose(f);
    if (memcmp(&d[0], "RIFF", 4) || memcmp(&d[8], "WAVE", 4)) return false; int fmt = 0, ch = 0, bits = 0; u32 rate = 0; size_t p = 12;
    while (p + 8 <= d.size()) { u32 sz; memcpy(&sz, &d[p + 4], 4); const u8* q = d.data() + p + 8; size_t left = d.size() - p - 8; if (!memcmp(&d[p], "fmt ", 4) && sz >= 16 && left >= sz) { fmt = q[0] | q[1] << 8; ch = q[2] | q[3] << 8; memcpy(&rate, q + 4, 4); bits = q[14] | q[15] << 8; if (fmt == 0xFFFE && sz >= 26) fmt = q[24] | q[25] << 8; }
        else if (!memcmp(&d[p], "data", 4)) { if (!ch || !bits || !rate || (fmt != 1 && fmt != 3)) return false; size_t by = bits / 8, fr = tmin((size_t)sz, left) / (by * ch); if (by < 1 || by > 8) return false; c.l.resize(fr); c.r.resize(fr); c.rate = (float)rate; auto get = [&](size_t i, int k) -> float { const u8* s = q + (i * ch + k) * by; if (fmt == 3) { if (by == 4) { float x; memcpy(&x, s, 4); return x; } double x; memcpy(&x, s, 8); return (float)x; } if (by == 1) return (s[0] - 128) / 128.0f; if (by == 2) return (short)(s[0] | s[1] << 8) / 32768.0f; if (by == 3) return (int)((u32)s[0] << 8 | (u32)s[1] << 16 | (u32)s[2] << 24) / 2147483648.0f; int x; memcpy(&x, s, 4); return x / 2147483648.0f; };
            for (size_t i = 0; i < fr; i++) { c.l[i] = get(i, 0); c.r[i] = get(i, ch > 1 ? 1 : 0); } return fr > 0; }
        p += 8 + (size_t)sz + (sz & 1); }
    return false;
}
static bool readMF(const char* path, Clip& c) {
    typedef HRESULT(WINAPI* PStart)(ULONG, DWORD); typedef HRESULT(WINAPI* PType)(IMFMediaType**); typedef HRESULT(WINAPI* PRead)(LPCWSTR, IMFAttributes*, IMFSourceReader**); static HMODULE a = LoadLibraryA("mfplat.dll"), b = LoadLibraryA("mfreadwrite.dll"); if (!a || !b) return false;
    PStart st = (PStart)(void*)GetProcAddress(a, "MFStartup"); PType mk = (PType)(void*)GetProcAddress(a, "MFCreateMediaType"); PRead rd = (PRead)(void*)GetProcAddress(b, "MFCreateSourceReaderFromURL"); if (!st || !mk || !rd) return false; CoInitializeEx(0, COINIT_MULTITHREADED); if (FAILED(st(MF_VERSION, 1))) return false;
    // the few GUIDs needed, written out so no import library is required
    static const GUID gMajor = { 0x48eba18e,0xf8c9,0x4687,{0xbf,0x11,0x0a,0x74,0xc9,0xf9,0x6a,0x8f} }, gSub = { 0xf7e34c9a,0x42e8,0x4714,{0xb7,0x4b,0xcb,0x29,0xd7,0x2c,0x35,0xe5} }, gAudio = { 0x73647561,0x0000,0x0010,{0x80,0x00,0x00,0xaa,0x00,0x38,0x9b,0x71} }, gFloat = { 0x00000003,0x0000,0x0010,{0x80,0x00,0x00,0xaa,0x00,0x38,0x9b,0x71} }, gCh = { 0x37e48bf5,0x645e,0x4c5b,{0x89,0xde,0xad,0xa9,0xe2,0x9b,0x69,0x6a} }, gRate = { 0x5faeeae7,0x0290,0x4c31,{0x9e,0x8a,0xc5,0x34,0xf6,0x8d,0x9d,0xba} };
    wchar_t wp[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, path, -1, wp, MAX_PATH); IMFSourceReader* r = 0; if (FAILED(rd(wp, 0, &r))) return false; IMFMediaType* t = 0; bool ok = false; UINT32 ch = 0, rate = 0;
    if (SUCCEEDED(mk(&t))) { t->SetGUID(gMajor, gAudio); t->SetGUID(gSub, gFloat); ok = SUCCEEDED(r->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, t)); t->Release(); } if (ok) { IMFMediaType* o = 0; ok = SUCCEEDED(r->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &o)); if (ok) { o->GetUINT32(gCh, &ch); o->GetUINT32(gRate, &rate); o->Release(); } ok = ok && ch && rate; }
    while (ok) { DWORD fl = 0; IMFSample* s = 0; if (FAILED(r->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, 0, &fl, 0, &s))) break; if (s) { IMFMediaBuffer* m = 0; if (SUCCEEDED(s->ConvertToContiguousBuffer(&m))) { BYTE* d; DWORD n; if (SUCCEEDED(m->Lock(&d, 0, &n))) { const float* x = (const float*)d; size_t fr = n / 4 / ch; for (size_t i = 0; i < fr; i++) { c.l.push_back(x[i * ch]); c.r.push_back(x[i * ch + (ch > 1 ? 1 : 0)]); } m->Unlock(); } m->Release(); } s->Release(); } if (fl & MF_SOURCE_READERF_ENDOFSTREAM) break; }
    r->Release(); c.rate = (float)rate; return ok && !c.l.empty();
}
static bool loadClip(const char* path, Clip& c) { c = Clip(); if (!readWav(path, c)) { c = Clip(); if (!readMF(path, c)) return false; } resampleTo(c, (float)SR); return !c.l.empty(); }

struct WavOut {   // 24 bit
    FILE* f = 0; int ch = 2; u32 frames = 0;
    bool open(const char* p, int channels) { ch = channels; frames = 0; f = fopen(p, "wb"); if (!f) return false; u8 h[44] = {}; fwrite(h, 1, 44, f); return true; }
    void write(const float* const* x, int n) { if (!f) return; std::vector<u8> b((size_t)n * ch * 3); u8* o = b.data(); for (int i = 0; i < n; i++) for (int k = 0; k < ch; k++) { int v = (int)lrintf(clampf(x[k][i], -1, 0.9999998f) * 8388607.0f); *o++ = (u8)v; *o++ = (u8)(v >> 8); *o++ = (u8)(v >> 16); } fwrite(b.data(), 1, b.size(), f); frames += n; }
    void close() { if (!f) return; u8 h[44]; u32 d = frames * ch * 3; auto p4 = [&](int o, u32 v) { memcpy(h + o, &v, 4); }; auto p2 = [&](int o, u16 v) { memcpy(h + o, &v, 2); }; memcpy(h, "RIFF", 4); p4(4, d + 36); memcpy(h + 8, "WAVEfmt ", 8); p4(16, 16); p2(20, 1); p2(22, (u16)ch); p4(24, SR); p4(28, SR * ch * 3); p2(32, (u16)(ch * 3)); p2(34, 24); memcpy(h + 36, "data", 4); p4(40, d); fseek(f, 0, SEEK_SET); fwrite(h, 1, 44, f); fclose(f); f = 0; }
};
