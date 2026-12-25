// audio.h - everything you hear is worked out here, no recordings. A small lounge band (vibraphone, bass, bongos, shaker, organ, theremin)
// plays a tune for each neighborhood; phrases are made up from the chords and repeated so they stick.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

#undef S_OK   // Windows has one too, for something else
enum Snd { S_STEP, S_WRAP, S_SLIDE, S_LAND, S_PUSH, S_BUMP, S_BELL, S_ON, S_OFF, S_UNDO, S_JUMP, S_PICK, S_OK, S_CARPET, S_LOST, S_RESET, S_TALK, S_TALK_MOM, S_TALK_BOSS, S_PHONE };
struct Song { int bpm, key; const char* roots; const char* minor; const char* bass; const char* bong; const char* vib; float swing; u32 seed; };
// roots: semitones over the key, one per bar. minor: which bars are minor. bass: r root, f fifth, o octave, t third
static const Song SONGS[12] = {   // one for each region of levels.h
    { 104, 53, "0092570", "0011010", "r...f...r..of...", "x..x..x.x..x.xx.", "x..x..x...x..x..", 0.20f, 11 }, { 84, 58, "0550733", "0110011", "r.......f.....o.", "x.....x...x.x...", "x.....x.....x...", 0.10f, 29 },
    { 122, 50, "0385030", "1001101", "r..r..f.r..r..o.", "x.xx.xx.x.xx.x.x", "..x..x..x..x..x.", 0.05f, 47 }, { 96, 55, "0495274", "0101110", "r...o...f...t...", "x..x....x..x..x.", "x.x...x.x.x...x.", 0.24f, 63 },
    { 112, 48, "0035800", "1111001", "r.r...f.r.r...t.", "xx.x.x..xx.x.x.x", "x...x..x....x..x", 0.14f, 85 }, { 90, 51, "0858103", "1000101", "r.....r.f.......", "x...x..x....x...", "x..x.....x..x...", 0.12f, 101 }, { 76, 53, "0072570", "0011010", "r.......f.......", "................", "x.....x...x.....", 0.0f, 7 },
    { 108, 55, "0545097", "0100010", "r...f.r.o...f...", "x...x.x.x...x.xx", "..x...x.x...x...", 0.22f, 131 }, { 116, 52, "0905250", "0101100", "r..o..f...r.f...", "x.x..xx.x.x..x..", "x...x.x...x...x.", 0.16f, 149 },
    { 80, 48, "0573050", "0001010", "r.........f...o.", "x.....x.....x...", "x...x.......x...", 0.06f, 173 }, { 100, 57, "0385700", "1000011", "r.f...r...t.f...", "x..xx...x..xx...", "x..x....x.x...x.", 0.18f, 191 },
    { 126, 53, "0257090", "0110010", "r.f.r.o.r.f.t.f.", "xx.x.xx.xx.x.xx.", "x.x..x..x.x..x..", 0.08f, 211 } };

struct Audio {
    enum { V_VIBE, V_BASS, V_ORGAN, V_THER, V_BONGO, V_SHAKE, V_BELL, V_THUD, V_WOOSH, V_PLUCK, V_BUZZ };
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { int k; float f, g, pan; int at, len, wait; double ph, ph2; float s1, s2, f2; bool music; u32 r; };
    std::vector<Voice> v; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; volatile float volS = 0.8f, volM = 0.6f, hum = 0; volatile int want = 6; int song = 6; double tick = 0; int step = -1; double humP = 0; float humV = 0; std::vector<float> dl, dr; int dp = 0; float lp1 = 0, lp2 = 0; float thF = 0; char mel[4][32];
    static float hz(float m) { return 440 * powf(2, (m - 69) / 12); }
    void add(int k, float f, float g, float pan, float secs, int wait, bool music, float f2 = 0) { if (v.size() > 70) return; Voice q = { k, f, g, pan, 0, (int)(secs * RATE), wait, 0, 0, 0, 0, f2 ? f2 : f, music, g_rng ^ (u32)(v.size() * 7919 + step) | 1 }; v.push_back(q); }
    static float chord(const Song& s, int bar, int tone) { const int r = s.roots[bar % 7] - '0', m = s.minor[bar % 7] - '0'; static const int T[2][5] = { { 0, 4, 7, 11, 14 }, { 0, 3, 7, 10, 14 } }; return (float)(s.key + r + T[m][tone % 5] + tone / 5 * 12); }
    void compose() { u32 r = SONGS[song].seed * 2654435761u; for (int p = 0; p < 4; p++) { int at = 2 + rnd32(r) % 3; for (int i = 0; i < 32; i++) { char& c = mel[p][i]; c = -1; const bool strong = i % 8 == 0; if (strong || (i % 2 == 0 && rnd01(r) < 0.42f) || rnd01(r) < 0.06f) { at += (int)(rnd32(r) % 5) - 2; at = at < 0 ? 1 : at > 7 ? 6 : at; c = (char)at; } if (i > 26 || (p % 2 == 0 && i > 13 && i < 17)) c = -1; } } }
    void seq() {
        step = (step + 1) % (7 * 16 * 8); if (step % 16 == 0 && want != song) { song = want; step = 0; } if (step == 0) compose(); const Song& s = SONGS[song]; const int st = step & 15, bar = step >> 4, form = bar / 7; const float sec = 60.0f / s.bpm / 4; const int w = tmax(0, tmin(N - 1, N - (int)tick)); u32 r = step * 7919u + 13;
        const char b = s.bass[st]; if (b != '.') { float m = b == 'f' ? chord(s, bar, 2) : b == 't' ? chord(s, bar, 1) : b == 'o' ? chord(s, bar, 0) + 12 : chord(s, bar, 0); add(V_BASS, hz(m - 12), 0.42f, 0, sec * 3.4f, w, true); }
        if (s.bong[st] == 'x' && form != 0) add(V_BONGO, st % 8 == 0 ? 190.0f : rnd32(r) % 3 ? 300.0f : 245.0f, st % 4 ? 0.10f : 0.17f, st % 2 ? 0.45f : -0.35f, 0.25f, w, true); if (song != 6 && form != 4) add(V_SHAKE, 0, st % 4 == 2 ? 0.055f : 0.022f, 0.3f, 0.07f, w, true);
        if (s.vib[st] == 'x') { const int n = 1 + (st == 0) * 2; for (int k = 0; k < n; k++) add(V_VIBE, hz(chord(s, bar, (k * 2 + st / 3 + bar) % 5) + 12), 0.12f, k * 0.4f - 0.4f + st * 0.03f, 1.8f, w, true); }
        if (st == 0 && form % 2) for (int k = 1; k < 4; k++) add(V_ORGAN, hz(chord(s, bar, k)), 0.030f, k * 0.5f - 1, sec * 15.5f, w, true);
        if (form >= 2 && form != 5) { const int p = (bar >> 1) & 3; const char* m = mel[p == 3 ? 1 : p == 2 && form % 2 ? 2 : p]; const int i = (bar & 1) * 16 + st; if (m[i] >= 0) { int l = 1; while (i + l < 32 && l < 12 && m[i + l] < 0) l++; const float f = hz(chord(s, bar, m[i]) + 12); const bool wail = form % 3 != 1; add(wail ? V_THER : V_VIBE, wail && thF > 0 ? thF : f, wail ? 0.075f : 0.16f, 0.1f, wail ? sec * l * 0.98f : 1.6f, w, true, f); thF = f; } }
    }
    static float noise(Voice& q) { return rnd01(q.r) * 2 - 1; }
    static float sample(Voice& q) {
        const float t = q.at / (float)RATE, T = q.len / (float)RATE, rel = clampf((T - t) * 60, 0, 1), dt = 1.0f / RATE, W = 2 * PI;
        switch (q.k) {
        case V_VIBE: q.ph += q.f * dt; return (sinf(W * (float)fmod(q.ph, 1)) * expf(-t * 2.4f) + 0.35f * sinf(W * (float)fmod(q.ph * 4, 1)) * expf(-t * 9) + 0.12f * sinf(W * (float)fmod(q.ph * 10, 1)) * expf(-t * 22)) * (0.82f + 0.18f * sinf(t * W * 5.2f)) * rel * tmin(1.0f, t * 700);
        case V_BASS: { q.ph += q.f * dt; const float x = (float)fmod(q.ph, 1); return (sinf(W * x) + 0.30f * sinf(2 * W * x) * expf(-t * 7) + 0.12f * sinf(3 * W * x) * expf(-t * 14)) * expf(-t * 2.6f) * rel * tmin(1.0f, t * 250); }
        case V_ORGAN: { q.ph += q.f * dt; const float x = (float)q.ph; return (sinf(W * fmodf(x, 1)) + 0.5f * sinf(W * fmodf(x * 2, 1)) + 0.25f * sinf(W * fmodf(x * 3.003f, 1))) * tmin(1.0f, t * 3) * clampf((T - t) * 4, 0, 1) * (0.9f + 0.1f * sinf(t * 38)); }
        case V_THER: { const float g = 1 - expf(-t * 22), f = q.f * powf(q.f2 / q.f, g) * (1 + 0.011f * sinf(t * W * 5.6f) * tmin(1.0f, t * 4)); q.ph += f * dt; const float x = (float)fmod(q.ph, 1); return (sinf(W * x) + 0.18f * sinf(2 * W * x) + 0.05f * sinf(3 * W * x)) * tmin(1.0f, t * 14) * clampf((T - t) * 16, 0, 1); }
        case V_BONGO: q.ph += q.f * (1 + 0.35f * expf(-t * 60)) * dt; return (sinf(W * (float)fmod(q.ph, 1)) * expf(-t * 22) + 0.25f * noise(q) * expf(-t * 160)) * rel;
        case V_SHAKE: { const float n = noise(q), h = n - q.s1; q.s1 = n; return h * 0.6f * expf(-t * 60) * tmin(1.0f, t * 300); }
        case V_BELL: q.ph += q.f * dt; return (sinf(W * (float)fmod(q.ph, 1)) * expf(-t * 2.2f) + 0.5f * sinf(W * (float)fmod(q.ph * 2.76, 1)) * expf(-t * 4) + 0.3f * sinf(W * (float)fmod(q.ph * 5.4, 1)) * expf(-t * 9)) * rel * tmin(1.0f, t * 900);
        case V_THUD: q.ph += q.f * (1 + 1.2f * expf(-t * 45)) * dt; q.s1 += (noise(q) - q.s1) * 0.12f; return (sinf(W * (float)fmod(q.ph, 1)) * expf(-t * 17) + q.s1 * 1.4f * expf(-t * 38)) * rel * tmin(1.0f, t * 900);
        case V_WOOSH: { const float e = sinf(PI * clampf(t / T, 0, 1)), c = 0.02f + 0.10f * e * q.f; q.s1 += (noise(q) - q.s1) * c; q.s2 += (q.s1 - q.s2) * c; return (q.s1 - q.s2) * 3 * e * e; }
        case V_PLUCK: q.ph += (q.f + (q.f2 - q.f) * clampf(t / T, 0, 1)) * dt; return (sinf(W * (float)fmod(q.ph, 1)) + 0.25f * sinf(W * (float)fmod(q.ph * 2, 1))) * expf(-t * 9 / tmax(0.2f, T)) * rel * tmin(1.0f, t * 500);
        case V_BUZZ: { q.ph += q.f * dt; const float x = (float)fmod(q.ph, 1); return (x < 0.5f ? 1.0f : -1.0f) * 0.4f * expf(-t * 22) * rel; } } return 0;
    }
    void mix(short* o) {
        float m[N * 2] = {}, sx[N * 2] = {}; EnterCriticalSection(&cs); const Song& s = SONGS[song]; const double per = RATE * 60.0 / s.bpm / 4; const bool even = (step & 1) == 0; const double lim = per * (even ? 1 + s.swing : 1 - s.swing); tick += N; if (step < 0 || tick >= lim) { tick = step < 0 ? 0 : tick - lim; seq(); }
        const float ms = volM * volM * 1.6f, ss = volS * volS * 1.2f; for (size_t k = 0; k < v.size();) { Voice& q = v[k]; bool done = false; const float a = (q.music ? ms : ss) * q.g, l = a * (1 - q.pan * 0.6f), r = a * (1 + q.pan * 0.6f); for (int i = 0; i < N; i++) { if (q.wait > 0) { q.wait--; continue; } if (q.at >= q.len) { done = true; break; } const float x = sample(q); q.at++; m[i * 2] += x * l; m[i * 2 + 1] += x * r; const float sd = q.k == V_BASS || q.k == V_THUD ? 0.05f : 0.32f; sx[i * 2] += x * l * sd; sx[i * 2 + 1] += x * r * sd; } if (done) { v[k] = v.back(); v.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        // the hum of a laser nearby, and an echo with long tails: it's a big, empty street
        const int D = (int)dl.size(); for (int i = 0; i < N; i++) { humV += (hum - humV) * 0.0004f; humP += 110.0 / RATE; const float hx = (float)fmod(humP, 1), hu = (sinf(2 * PI * hx) + 0.5f * sinf(4 * PI * hx) + 0.3f * sinf(14 * PI * hx)) * humV * ss * 0.035f; const int a = (dp + D - 11025) % D, b = (dp + D - 16537) % D, c = (dp + D - 7001) % D; const float el = dl[a] * 0.42f + dr[b] * 0.30f + dl[c] * 0.12f, er = dr[a] * 0.40f + dl[b] * 0.32f + dr[c] * 0.12f; lp1 += (el + sx[i * 2] - lp1) * 0.42f; lp2 += (er + sx[i * 2 + 1] - lp2) * 0.42f; dl[dp] = lp1; dr[dp] = lp2; dp = (dp + 1) % D; m[i * 2] += el + hu; m[i * 2 + 1] += er + hu; }
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * 0.4f); o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void setup() { InitializeCriticalSection(&cs); dl.assign(22050, 0); dr.assign(22050, 0); memset(mel, -1, sizeof mel); }
    void init() {
        setup(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g = 1, float len_ = 0.3f) {
        if (!ok) return; EnterCriticalSection(&cs); auto a = [&](int k, float f, float gain, float secs, float after = 0, float f2 = 0) { add(k, f, gain * g, 0, secs, (int)(after * RATE), false, f2); }; const float j = 1 + 0.06f * (rnd01(g_rng) - 0.5f);
        switch (id) { case S_STEP: a(V_THUD, 95 * j, 0.20f, 0.12f); break; case S_WRAP: a(V_THUD, 80 * j, 0.24f, 0.2f, 0.10f); a(V_WOOSH, 0.5f, 0.10f, 0.25f); break; case S_SLIDE: a(V_WOOSH, 1.0f, 0.40f, tmax(0.25f, len_)); break; case S_LAND: a(V_THUD, 70 * j, 0.42f, 0.25f); break; case S_PUSH: a(V_THUD, 130 * j, 0.34f, 0.2f); a(V_WOOSH, 0.35f, 0.25f, 0.16f); break; case S_BUMP: a(V_THUD, 60, 0.25f, 0.12f); break;
        case S_BELL: a(V_BELL, 988, 0.30f, 1.6f); a(V_BELL, 784, 0.34f, 2.4f, 0.38f); break; case S_ON: for (int i = 0; i < 4; i++) { static const float F[4] = { 523, 659, 784, 1047 }; a(V_BELL, F[i], 0.12f, 0.8f, i * 0.055f); } break; case S_OFF: for (int i = 0; i < 3; i++) { static const float F[3] = { 622, 494, 370 }; a(V_BELL, F[i], 0.09f, 0.5f, i * 0.06f); } break;
        case S_UNDO: a(V_PLUCK, 420, 0.14f, 0.12f, 0, 250); break; case S_JUMP: a(V_PLUCK, 160, 0.34f, 0.32f, 0, 520); break; case S_PICK: a(V_PLUCK, 700 * j, 0.10f, 0.07f); break; case S_OK: a(V_BELL, 659, 0.13f, 0.4f); a(V_BELL, 880, 0.13f, 0.5f, 0.07f); break; case S_CARPET: for (int i = 0; i < 9; i++) a(V_THUD, 110 + i * 9.0f, 0.20f, 0.12f, i * 0.085f); a(V_WOOSH, 0.8f, 0.35f, 0.9f); break; case S_LOST: a(V_PLUCK, 900, 0.20f, 1.4f, 0, 90); break; case S_RESET: a(V_WOOSH, 0.7f, 0.4f, 0.35f); a(V_PLUCK, 300, 0.14f, 0.2f, 0.05f, 500); break;
        case S_TALK: case S_TALK_MOM: case S_TALK_BOSS: { /* one syllable */ const float f = (id == S_TALK ? 270 : id == S_TALK_MOM ? 560 : 125) * (0.85f + 0.4f * rnd01(g_rng)); a(V_PLUCK, f, id == S_TALK_BOSS ? 0.24f : 0.13f, 0.085f, 0, f * (rnd01(g_rng) < 0.5f ? 0.8f : 1.25f)); break; }
        case S_PHONE: for (int i = 0; i < 10; i++) a(V_BELL, i & 1 ? 1320.0f : 1109.0f, 0.09f, 0.10f, i * 0.055f); break; }
        LeaveCriticalSection(&cs);
    }
    // renders a stretch of every song and checks that it is neither silent nor clipped
    bool test(std::string& why) { setup(); short o[N * 2]; for (int s = 0; s < 12; s++) { if (strlen(SONGS[s].roots) != 7 || strlen(SONGS[s].minor) != 7 || strlen(SONGS[s].bass) != 16 || strlen(SONGS[s].bong) != 16 || strlen(SONGS[s].vib) != 16) { why = "a song has the wrong length"; return false; } want = song = s; step = -1; v.clear(); int pk = 0; double sum = 0; for (int i = 0; i < 6000; i++) { mix(o); for (short x : o) { pk = tmax(pk, abs((int)x)); sum += (double)x * x; } } char b[80]; snprintf(b, sizeof b, "song %d: peak %d, loudness %.0f\n", s, pk, sqrt(sum / (6000.0 * N * 2))); why += b; if (pk < 2500 || pk > 31500) return false; } return true; }
};
