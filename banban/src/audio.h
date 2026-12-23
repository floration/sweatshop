// audio.h - plays the Dreamcast set's sounds and instruments. The songs are written out below and sequenced live.
#pragma once
#include "assets.h"
#include <mmsystem.h>

enum Snd { S_RING, S_DASH, S_HIT, S_CAN, S_BONUS, S_KICK, S_WHIP, S_DECIDE, S_SPIN, S_COUNT };
enum Ins { I_LEAD, I_TALK, I_BASS, I_PAD, I_PIANO, I_BELL, I_BRASS, I_STR, I_BD, I_SD, I_HH, I_CR, I_AGO, I_COUNT };

struct Song { int bpm, key; const char* scale; const char* chords; const char* kick, * snare, * hat, * perc; const char* bass; int keys; const char* comp; int lead; const char* a, * b; float swing; };
// scale: semitones. chords: one scale step a bar. bass: chord tones. comp: x plays the chord. lead phrases: 32 sixteenths of scale steps
static const Song SONGS[THEMES] = {
    { 124, 60, "024579b", "05340334", "x..x..x...x..x..", "....x.......x..x", "x.xxx.xxx.xxx.xx", "..x..x....x..x..", "0..0..2.0..o.21.", I_PIANO, "x..x..x...x.x...", I_LEAD, "4...6.7...4.2...4...6.7...9.8.7.", "b...9.7...6.7...4..5..6.7...4..." , 0.10f },
    { 104, 57, "0235789", "00530045", "x.....x.x.x.....", "....x.......x...", "x.x.x.x.x.x.x.xx", "...x..x....x....", "0.0...o.0.2.3.2.", I_TALK, "....x..x....x...", I_BRASS, "7.7...9.7...4...3.3...4.2...0...", "0...2...4...7.6.4...2.4.0......." , 0.22f },
    { 96, 55, "024579b", "03150341", "x.......x..x....", "....x.......x...", "x.x.x.x.x.x.x.x.", "................", "0...2...1...2.0.", I_PIANO, "x.....x...x.....", I_BELL, "2...4...8...7...4.......2.4.5...", "4...b...9...7...8.7.4...2......." , 0.16f },
    { 132, 62, "0235689", "00550034", "x...x...x...x...", "....x.......x...", "..x...x...x...xx", "x..x..x..x..x.x.", "..0.0.o...0.0.o3", I_PIANO, "..x..x....x..x..", I_LEAD, "0.2.4...7.6.4...2.4.6...4.......", "7.9.b...9.7.6...4.6.7..........." , 0.0f },
    { 112, 65, "024579b", "03450314", "x..x....x..x....", "....x.......x...", "x.xxx.xxx.xxx.xx", "x...x...x.x.x...", "0...o...2...o...", I_STR, "x.......x.......", I_BELL, "4.2.4.7.b...9...7.4.2.4.7.......", "5.4.5.9.b...a...9.7.5.4.2......." , 0.12f },
    { 118, 58, "0235789", "06350637", "x..x..x.x..x..x.", "....x.......x.x.", "xxx.xxx.xxx.xxx.", "..x...x...x..x..", "0.o.0.3.0.o.2.3.", I_TALK, "x..x....x..x..x.", I_STR, "0.......4.......3.......7.6.4...", "7.......9...7...6...4...2......." , 0.05f },
    { 108, 60, "024579a", "00330410", "x.....x...x.....", "....x.......x..x", "x..xx..xx..xx..x", "..x.....x.....x.", "0.1.2.1.3.2.1.o.", I_PIANO, "...x..x....x..x.", I_BRASS, "4..6..7.....6.4.2..4..6.........", "9..b..9.....7.6.4..2..0........." , 0.30f },
    { 100, 57, "023578b", "00550344", "x.....x...x.....", "....x.......x...", "x.x.xxx.x.x.xxx.", "......x.......x.", "0..0..1.0.o.2.1.", I_PIANO, "..x...x...x...x.", I_TALK, "0...2...3.2.0...6...5...4.......", "7...6.5.4...2...3.2.0...1.0....." , 0.25f },
    { 110, 62, "014578b", "00110010", "x..x..x...x.x...", "....x..x....x...", "x.xxx.xxx.xxx.xx", "x..x..x.x..x..x.", "0...0.2.0...o.1.", I_STR, "x.......x.......", I_BRASS, "4...5.4.3.4.....2...3.2.1.0.....", "7...8.7.6.7.5.4.5.4.3.2.1...0..." , 0.08f },
    { 126, 57, "023579a", "00550033", "x...x...x...x..x", "....x.......x...", "..x...x...x...x.", "...x......x.....", "0.0.o.0.0.0.o.2.", I_PIANO, "..x..x....x..x..", I_LEAD, "0...4...7...6.4.2.......4...2...", "7...9...b...9.7.6...4...2......." , 0.0f },
    { 116, 57, "023579a", "00330054", "x..x..x...x...x.", "....x..x....x...", "x.x.xxx.x.x.xxx.", "x.xx..x.x.xx..x.", "0..0..2.0..3..1.", I_PIANO, "..x...x..x....x.", I_TALK, "4...2.0.4...7...6.4.2...0.......", "7...9.7.6...4...2.4.6.7.4......." , 0.14f },
    { 88, 63, "024679b", "01540164", "x.......x.......", "............x...", "x...x.x.x...x.x.", "......x.........", "0.....2.1.....o.", I_STR, "x...............", I_BELL, "4.......6.......8...7...4.......", "9.......8...6...7.......4......." , 0.0f },
    { 138, 59, "023578a", "00550066", "x...x...x...x.x.", "....x.......x..x", "x.xxx.xxx.xxx.xx", "..x.....x.x.....", "0.000.0o0.000.32", I_STR, "x..x..x.........", I_LEAD, "0.0.4...3.2.0...0.0.5...4.2.4...", "7...7.8.9...7...6.5.4.6.7......." , 0.0f } };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Clip { std::vector<float> l, r; float rate; }; struct Voice { const Clip* c; double pos, inc; float l, r, env; int hold; bool music; int wait; };
    Clip snd[S_COUNT], ins[I_COUNT]; std::vector<Voice> v; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; volatile float volS = 0.8f, volM = 0.6f; volatile int want = 0; int song = 0; double tick = 0; int step = -1; float duck = 1;
    static void load(Clip& c, const char* name) {
        Blob b = resBlob(name); size_t i = 12; int ch = 1; c.rate = 44100; while (i + 8 <= b.n) { u32 n; memcpy(&n, b.p + i + 4, 4); if (!memcmp(b.p + i, "fmt ", 4)) { ch = b.p[i + 10]; u32 r; memcpy(&r, b.p + i + 12, 4); c.rate = (float)r; } if (!memcmp(b.p + i, "data", 4)) { n = (u32)tmin((size_t)n, b.n - i - 8); const short* s = (const short*)(b.p + i + 8); size_t f = n / 2 / ch; c.l.resize(f); c.r.resize(f); for (size_t k = 0; k < f; k++) { c.l[k] = s[k * ch] / 32768.0f; c.r[k] = s[k * ch + ch - 1] / 32768.0f; } } i += 8 + n + (n & 1); }
    }
    void note(int in, float midi, float g, float pan, float secs) { if (v.size() > 60) return; Voice q = { &ins[in], 0, ins[in].rate / RATE * pow(2.0, (midi - 60) / 12.0), g * (1 - pan * 0.5f), g * (1 + pan * 0.5f), 1, (int)(secs * RATE), true, tmax(0, tmin(N - 1, N - (int)tick)) }; v.push_back(q); }   // wait: starts mid-buffer, so the beat is exact
    static int hexv(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    static float deg(const Song& s, int d) { int n = 7, o = d / n; return (float)(s.key + hexv(s.scale[d % n]) + 12 * o); }
    void seq() {
        step = (step + 1) & 255; if (step % 16 == 0 && want != song) { song = want; step = 0; } const Song& s = SONGS[song]; int st = step & 15, bar = step >> 4; int root = s.chords[bar & 7] - '0'; float sec = 60.0f / s.bpm / 4;
        if (s.kick[st] == 'x') note(I_BD, 60, 0.75f, 0, 2); if (s.snare[st] == 'x') note(I_SD, 60, 0.50f, 0, 2); if (s.hat[st] == 'x') note(I_HH, 60, st % 4 == 2 ? 0.30f : 0.18f, 0.3f, 1); if (bar >= 4 && s.perc[st] == 'x') note(I_AGO, 60.0f + (st % 3) * 2, 0.14f, -0.5f, 1); if (step == 0 || step == 128) note(I_CR, 60, 0.28f, 0.2f, 3);
        char b = s.bass[st]; if (b != '.') { float m = b == 'o' ? deg(s, root) + 12 : deg(s, root + (b - '0') * 2); while (m > 72) m -= 12; note(I_BASS, m - 24, 0.52f, 0, sec * 1.8f); }
        if (s.comp[st] == 'x') for (int k = 0; k < 4; k++) { float m = deg(s, root + k * 2); while (m > 74) m -= 12; note(s.keys, m, 0.13f, k * 0.3f - 0.45f, sec * 1.6f); }
        if (st == 0) for (int k = 0; k < 3; k++) { float m = deg(s, root + k * 2); while (m > 72) m -= 12; note(I_PAD, m, 0.09f, k * 0.5f - 0.5f, sec * 15); }
        if ((bar & 15) >= 2) { int ph = (bar >> 1) & 3; const char* p = ph == 2 ? s.b : s.a; char c = p[step & 31]; if (c != '.') { int len_ = 1; while (len_ < 8 && (step & 31) + len_ < 32 && p[(step & 31) + len_] == '.') len_++; float m = deg(s, hexv(c)); if (m > 81) m -= 12; note(s.lead, m, 0.19f, -0.15f, sec * len_ * 0.85f); note(s.lead, m, 0.05f, 0.6f, sec * len_ * 0.85f); } }
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mix(short* o) {
        float m[N * 2] = {}; EnterCriticalSection(&cs); const Song& s = SONGS[song]; double per = RATE * 60.0 / s.bpm / 4; bool odd = (step & 1) == 0; double lim = per * (odd ? 1 + s.swing : 1 - s.swing); tick += N; if (step < 0 || tick >= lim) { tick = step < 0 ? 0 : tick - lim; seq(); } float ms = volM * volM * 1.5f, ss = volS * volS * 1.3f;
        for (size_t k = 0; k < v.size();) { Voice& q = v[k]; bool done = false; float a = q.music ? ms : ss; for (int i = 0; i < N; i++) { if (q.wait > 0) { q.wait--; continue; } size_t p = (size_t)q.pos; if (p + 1 >= q.c->l.size()) { done = true; break; } float f = (float)(q.pos - p); if (q.hold-- < 0) { q.env *= 0.9985f; if (q.env < 0.002f) { done = true; break; } } float g = a * q.env; m[i * 2] += (q.c->l[p] + (q.c->l[p + 1] - q.c->l[p]) * f) * q.l * g; m[i * 2 + 1] += (q.c->r[p] + (q.c->r[p + 1] - q.c->r[p]) * f) * q.r * g; q.pos += q.inc; } if (done) { v[k] = v.back(); v.pop_back(); } else k++; }
        LeaveCriticalSection(&cs); for (int i = 0; i < N * 2; i++) { float x = m[i] * 0.9f; x = x / (1 + fabsf(x) * 0.35f); o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        InitializeCriticalSection(&cs); char n[8]; for (int i = 0; i < S_COUNT; i++) { snprintf(n, sizeof n, "S%d", i); load(snd[i], n); } for (int i = 0; i < I_COUNT; i++) { snprintf(n, sizeof n, "I%d", i); load(ins[i], n); }
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g, float rate = 1) { if (!ok) return; Voice q = { &snd[id], 0, snd[id].rate / RATE * rate, g, g, 1, 1 << 30, false, 0 }; EnterCriticalSection(&cs); if (v.size() < 80) v.push_back(q); LeaveCriticalSection(&cs); }
    // a test render of every song, checked for silence and clipping
    bool test() { InitializeCriticalSection(&cs); char n[8]; for (const Song& s : SONGS) if (strlen(s.a) != 32 || strlen(s.b) != 32 || strlen(s.bass) != 16 || strlen(s.comp) != 16 || strlen(s.kick) != 16 || strlen(s.snare) != 16 || strlen(s.hat) != 16 || strlen(s.perc) != 16 || strlen(s.scale) != 7 || strlen(s.chords) != 8) return false; for (int i = 0; i < I_COUNT; i++) { snprintf(n, sizeof n, "I%d", i); load(ins[i], n); if (ins[i].l.empty()) return false; } for (int i = 0; i < S_COUNT; i++) { snprintf(n, sizeof n, "S%d", i); load(snd[i], n); if (snd[i].l.empty()) return false; } short o[N * 2]; for (int s = 0; s < THEMES; s++) { want = song = s; step = -1; v.clear(); int pk = 0; for (int i = 0; i < 800; i++) { mix(o); for (short x : o) pk = tmax(pk, abs((int)x)); } if (pk < 3000 || pk > 31900) return false; } return true; }
};
