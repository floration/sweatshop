// audio.h - waveOut, mixed on its own thread. The engine is synthesised live from the rev counter (a train of firing
// pulses with an uneven V-engine lilt, filtered by load), plus tyre squeal, wind, gravel rumble and a rival's engine.
// Effects are synthesised at start-up; the music is a synthwave loop sequenced live from synthesised instruments.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_HIT, S_BUMP, S_UI, S_UI2, S_BEEP, S_GO, S_CASH, S_CHECK, S_SHIFT, S_NITRO, S_WIN, S_LOSE, S_FIND, S_SPLASH, S_POP, S_HORN, S_SIREN, S_THUNDER,
           I_KICK, I_SNARE, I_HAT, I_BASS, I_PAD, I_LEAD, S_COUNT };

struct EngineVoice { volatile float rpm, load, gain, pan, nitro; volatile int cyl; volatile bool limiter; float ph, lp1, lp2, hp, tph, cnt; };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, musicVol; u32 r;
    EngineVoice eng[2]; volatile float skidK, windK, rumbleK, musicK, sirenK, sirenPan, rainK; volatile bool musicOn;
    float nz1, nz2, sq, wl1, wl2, rb1, rb2, sirPh, sirT, sirK, rn1, rn2, drop; double musT, nextT; int stepN, songBar;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void synth() {
        r = 4242; float a = 0, b = 0, c = 0;
        a = b = 0; make(S_HIT, 0.7f, [&](float t) { float x = n(); a += (x - a) * 0.08f; b += (a - b) * 0.2f; float body = sinf(2 * PI * (70 - 30 * t) * t) * expf(-t * 9); float crunch = n() * expf(-t * 18) * 0.7f; float glass = (t > 0.03f ? n() * expf(-(t - 0.03f) * 25) * 0.25f * sinf(t * 9000) : 0); return body * 1.2f + a * expf(-t * 6) * 3 + crunch + glass; });
        a = 0; make(S_BUMP, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.12f; return sinf(2 * PI * 95 * t) * expf(-t * 25) + a * expf(-t * 30) * 2; });
        make(S_UI, 0.05f, [&](float t) { return sinf(2 * PI * 1200 * t) * expf(-t * 70); });
        make(S_UI2, 0.18f, [&](float t) { float f = t < 0.07f ? 880.0f : 1320.0f; return (sinf(2 * PI * f * t) + 0.3f * sinf(4 * PI * f * t)) * expf(-fmodf(t, 0.07f) * 20); });
        make(S_BEEP, 0.35f, [&](float t) { return (sinf(2 * PI * 660 * t) + 0.25f * sinf(2 * PI * 1320 * t)) * tmin(1.0f, t * 200) * expf(-t * 6); });
        make(S_GO, 0.9f, [&](float t) { return (sinf(2 * PI * 1320 * t) + 0.3f * sinf(2 * PI * 2640 * t) + 0.2f * sinf(2 * PI * 660 * t)) * tmin(1.0f, t * 200) * expf(-t * 2.5f); });
        make(S_CASH, 0.8f, [&](float t) { float s = 0; float NT[3] = { 84, 88, 91 }; for (int k = 0; k < 3; k++) { float u = t - k * 0.06f; if (u > 0) s += sinf(2 * PI * mtof(NT[k]) * u) * expf(-u * 5); } float u = t - 0.2f; if (u > 0) s += sinf(2 * PI * 3200 * u) * expf(-u * 9) * 0.4f * (sinf(u * 90) > 0 ? 1 : 0.4f); return s; });
        make(S_CHECK, 0.5f, [&](float t) { float u = t - 0.08f; return sinf(2 * PI * 1046 * t) * expf(-t * 8) * (t < 0.08f ? 1.0f : 0.4f) + (u > 0 ? sinf(2 * PI * 1568 * u) * expf(-u * 6) : 0); });
        a = 0; make(S_SHIFT, 0.12f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return a * expf(-t * 40) + sinf(2 * PI * 140 * t) * expf(-t * 50) * 0.6f; });
        a = b = 0; make(S_NITRO, 1.2f, [&](float t) { float x = n(); float f = 0.05f + 0.15f * expf(-t * 2); a += (x - a) * f; b += (a - b) * f; return (a - b) * 6 * tmin(1.0f, t * 20) * expf(-t * 1.5f); });
        make(S_WIN, 2.2f, [&](float t) { static const float NT[6] = { 72, 76, 79, 84, 79, 84 }; static const float AT[6] = { 0, 0.12f, 0.24f, 0.36f, 0.6f, 0.72f }; float s = 0;
            for (int k = 0; k < 6; k++) { float u = t - AT[k]; if (u < 0) continue; float f = mtof(NT[k]); float ph = fmodf(f * u, 1.0f); s += ((ph < 0.5f ? 1.0f : -1.0f) * 0.4f + sinf(2 * PI * f * u)) * expf(-u * (k == 5 ? 1.5f : 6)); } return s; });
        make(S_LOSE, 1.4f, [&](float t) { float f = t < 0.4f ? 392.0f : t < 0.8f ? 370.0f : 349.0f; float u = fmodf(t, 0.4f); return (sinf(2 * PI * f * t) + 0.3f * sinf(4 * PI * f * t)) * tmin(1.0f, u * 40) * expf(-u * 3); });
        make(S_FIND, 1.0f, [&](float t) { float s = 0; float NT[4] = { 79, 83, 86, 91 }; for (int k = 0; k < 4; k++) { float u = t - k * 0.07f; if (u > 0) s += (sinf(2 * PI * mtof(NT[k]) * u) + 0.4f * sinf(2 * PI * mtof(NT[k]) * 2 * u) * expf(-u * 8)) * expf(-u * 3.5f); } return s; });
        a = b = 0; make(S_SPLASH, 1.2f, [&](float t) { float x = n(); float cut = 0.4f * expf(-t * 4) + 0.03f; a += (x - a) * cut; b += (a - b) * 0.5f; return b * tmin(1.0f, t * 200) * expf(-t * 3) * 2; });
        a = 0; make(S_POP, 0.12f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (a * 2 + sinf(2 * PI * 80 * t)) * expf(-t * 45); });
        make(S_SIREN, 0.7f, [&](float t) { float f = 600 + 900 * smooth(0.0f, 0.35f, t) - 500 * smooth(0.35f, 0.7f, t); a += f / RATE; return (sinf(2 * PI * a) + 0.35f * sinf(4 * PI * a)) * tmin(1.0f, t * 60) * (1 - smooth(0.55f, 0.7f, t)); });
        a = b = c = 0; make(S_THUNDER, 4.0f, [&](float t) { float x = n(); a += (x - a) * 0.012f; b += (a - b) * 0.03f; float crack = t < 0.25f ? n() * expf(-t * 14) * 0.5f : 0; float roll = 0.6f + 0.4f * sinf(t * 7.3f) * sinf(t * 2.1f); return b * 18 * expf(-t * 0.9f) * roll * tmin(1.0f, t * 20) + crack; });
        a = 0; make(S_HORN, 0.6f, [&](float t) { float s = 0; float F[2] = { 415, 523 }; for (int k = 0; k < 2; k++) { float ph = fmodf(F[k] * t, 1.0f); s += (ph < 0.5f ? 1.0f : -1.0f); } return s * tmin(1.0f, t * 60) * (1 - smooth(0.5f, 0.6f, t)); });
        // instruments
        a = 0; make(I_KICK, 0.45f, [&](float t) { a += (42 + 140 * expf(-t * 28)) / RATE; return tanhf(sinf(2 * PI * a) * 2.2f) * expf(-t * 7); });
        a = b = 0; make(I_SNARE, 0.35f, [&](float t) { float x = n(); a += (x - a) * 0.6f; b += (a - b) * 0.1f; return (a - b) * expf(-t * 12) * 1.2f + sinf(2 * PI * 185 * t) * expf(-t * 25) * 0.6f; });
        a = 0; make(I_HAT, 0.08f, [&](float t) { float x = n(); a += (x - a) * 0.7f; return (x - a) * expf(-t * 50); });
        a = b = 0; make(I_BASS, 0.6f, [&](float t) { float f = 55; float ph = fmodf(f * t, 1.0f) * 2 - 1, ph2 = fmodf(f * 1.006f * t, 1.0f) * 2 - 1; float x = (ph + ph2) * 0.5f; float cut = 0.02f + 0.25f * expf(-t * 12); a += (x - a) * cut; b += (a - b) * cut; return b * tmin(1.0f, t * 300) * expf(-t * 2.5f) * 3; });
        a = b = c = 0; make(I_PAD, 3.0f, [&](float t) { float s = 0; float det[5] = { 0.993f, 0.997f, 1.0f, 1.004f, 1.009f }; for (int k = 0; k < 5; k++) s += fmodf(220.0f * det[k] * t + k * 0.21f, 1.0f) * 2 - 1; s *= 0.2f; a += (s - a) * 0.06f; b += (a - b) * 0.06f; return b * smooth(0, 0.5f, t) * (1 - smooth(2.2f, 3.0f, t)) * 2.5f; });
        a = 0; make(I_LEAD, 0.5f, [&](float t) { float f = 440; float sq = fmodf(f * t, 1.0f) < 0.5f ? 1.0f : -1.0f; float saw = fmodf(f * 1.003f * t, 1.0f) * 2 - 1; float x = sq * 0.5f + saw * 0.5f; a += (x - a) * (0.08f + 0.3f * expf(-t * 10)); return a * tmin(1.0f, t * 300) * expf(-t * 5); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    // ------------------------------------------------------------ the music: A minor synthwave, 112 bpm, Am F C G
    void note(int id, float midi, float base, float g, float delay, float pan = 0) { float k = g * musicVol * musicK; if (k < 0.002f) return; addLocked(id, k * sqrtf(0.5f * (1 - pan)) * 1.4f, k * sqrtf(0.5f * (1 + pan)) * 1.4f, mtof(midi) / base, delay); }
    void playStep(int st, float dly) {
        int bar = st / 16, s = st % 16, chord = (bar / 2) % 4, section = (bar / 8) % 4;
        static const int ROOT[4] = { 57, 53, 48, 55 }; static const int THIRD[4] = { 3, 4, 4, 4 };
        int rt = ROOT[chord];
        bool drums = section != 0 || bar % 8 >= 4, full = section >= 2;
        if (drums) { if (s % 4 == 0) note(I_KICK, 69, 440, 0.5f, dly); if (s == 4 || s == 12) note(I_SNARE, 69, 440, 0.3f, dly); if (s % 2 == 0) note(I_HAT, 69, 440, s % 4 == 2 ? 0.13f : 0.07f, dly, 0.3f); if (full && s % 2) note(I_HAT, 69, 440, 0.04f, dly, -0.3f); }
        if (s % 2 == 0) { int oct = (s % 4 == 2) ? 12 : 0; note(I_BASS, (float)(rt - 24 + oct), 55, 0.32f, dly); }
        if (s == 0 && bar % 2 == 0) { int ch[3] = { rt, rt + THIRD[chord], rt + 7 }; for (int k = 0; k < 3; k++) note(I_PAD, (float)(ch[k]), 220, 0.12f, dly + k * 0.01f, k == 0 ? -0.4f : k == 2 ? 0.4f : 0); }
        if (section >= 1) { static const int ARP[8] = { 0, 7, 12, 7, 3, 7, 12, 15 }; int deg = ARP[s % 8]; if (deg == 3) deg = THIRD[chord]; if (deg == 15) deg = 12 + THIRD[chord];
            if (section == 3 ? true : (s % 2 == 0)) note(I_LEAD, (float)(rt + 12 + deg), 440, section == 3 ? 0.07f : 0.05f, dly, s % 4 < 2 ? 0.35f : -0.35f); }
    }
    void sequence() {
        if (!musicOn) return; float step = 60.0f / 112.0f / 4.0f; double t0 = musT, t1 = musT + N / (double)RATE;
        while (nextT < t1) { float dly = (float)tmax(0.0, nextT - t0); playStep(stepN, dly); stepN = (stepN + 1) % (16 * 32); nextT += step; } musT = t1;
    }
    float engineSample(EngineVoice& e) {
        float rpm = e.rpm; if (rpm < 100 || e.gain < 0.001f) return 0; int cyl = tmax(2, (int)e.cyl);
        float f0 = rpm / 60.0f * cyl * 0.5f; e.ph += f0 / RATE; if (e.ph >= 1) { e.ph -= 1; e.cnt += 1; if (e.cnt >= cyl) e.cnt = 0; }
        float load = e.load; float k = 6 + 14 * load;
        float amp = 0.75f + 0.5f * hashf((int)e.cnt, cyl, 99) * (cyl >= 8 ? 1.0f : 0.4f);
        float pulse = expf(-e.ph * k) * amp - 1.0f / k;
        float sub = sinf(2 * PI * (e.ph + e.cnt) / (float)cyl * 2) * 0.25f;
        float x = pulse * 1.6f + sub + n() * 0.05f * (0.3f + load);
        float fc = clampf((300 + 2200 * load + rpm * 0.25f) / RATE * 2 * PI, 0.01f, 0.9f); e.lp1 += (x - e.lp1) * fc; e.lp2 += (e.lp1 - e.lp2) * fc;
        float y = tanhf(e.lp2 * (1.5f + load * 2.5f));
        if (e.nitro > 0.01f) { e.tph += (f0 * 9) / RATE; y += sinf(2 * PI * e.tph) * 0.08f * e.nitro + n() * 0.15f * e.nitro; }
        if (e.limiter && fmodf((float)e.cnt, 3) == 0) y *= 0.3f;
        return y * e.gain;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        EnterCriticalSection(&cs); sequence(); LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) {
            float e0 = engineSample(eng[0]), e1 = engineSample(eng[1]); float p1 = eng[1].pan;
            float x = n(); nz1 += (x - nz1) * 0.25f; nz2 += (nz1 - nz2) * 0.25f; sq += 2 * PI * (880 + 120 * sinf(nz1 * 3)) / RATE; if (sq > 2 * PI) sq -= 2 * PI;
            float skid = ((nz1 - nz2) * 2.5f + sinf(sq) * 0.35f) * skidK;
            wl1 += (x - wl1) * 0.02f; wl2 += (wl1 - wl2) * 0.05f; float wind = wl2 * 6 * windK;
            rb1 += (x - rb1) * 0.01f; rb2 += (rb1 - rb2) * 0.04f; float rumble = rb2 * 14 * rumbleK;
            // a police siren: the slow rise-and-fall wail, eased in and out
            sirK += (sirenK - sirK) * 0.0005f; float siren = 0;
            if (sirK > 0.001f) { sirT += 1.0f / RATE; float sw = 0.5f - 0.5f * cosf(2 * PI * sirT / 2.6f); sirPh += (680 + 560 * sw) / RATE; if (sirPh > 1) sirPh -= 1; siren = (sinf(2 * PI * sirPh) + 0.3f * sinf(4 * PI * sirPh) + 0.15f * sinf(6 * PI * sirPh)) * sirK; }
            // rain: a bright hiss with drops pattering in it
            float rain = 0; if (rainK > 0.001f) { rn1 += (x - rn1) * 0.6f; rn2 += (rn1 - rn2) * 0.08f; drop *= 0.992f; if (rnd01(r) < rainK * 0.0016f) drop = 0.6f + rnd01(r) * 0.6f; rain = ((rn1 - rn2) * 0.9f + drop * n() * 0.5f) * rainK; }
            float sp = sirenPan;
            float L = e0 + e1 * sqrtf(0.5f * (1 - p1)) * 1.2f + skid + wind + rumble + rain + siren * sqrtf(0.5f * (1 - sp)) * 1.4f, R = e0 + e1 * sqrtf(0.5f * (1 + p1)) * 1.2f + skid + wind * 0.9f + rumble + rain * 0.95f + siren * sqrtf(0.5f * (1 + sp)) * 1.4f;
            m[i * 2] = L * 0.6f; m[i * 2 + 1] = R * 0.6f;
        }
        EnterCriticalSection(&cs);
        for (size_t v = 0; v < voices.size();) {
            Voice& vo = voices[v]; const std::vector<float>& s = *vo.s; bool dead = false;
            for (int i = 0; i < N; i++) { if (vo.delay > 0) { vo.delay--; continue; } size_t ip = (size_t)vo.pos; if (ip + 1 >= s.size()) { dead = true; break; } float fr = (float)(vo.pos - ip); float x = s[ip] + (s[ip + 1] - s[ip]) * fr; m[i * 2] += x * vo.l; m[i * 2 + 1] += x * vo.r; vo.pos += vo.rate; }
            if (dead) { voices[v] = voices.back(); voices.pop_back(); } else v++;
        }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float y = m[i] * volume; y = y / (1 + fabsf(y) * 0.3f); o[i] = (short)clampf(y * 30000, -32767, 32767); }
    }
    void init(float vol, float mus) {
        ok = false; volume = vol; musicVol = mus; quit = false; musicK = 1; musicOn = true; skidK = windK = rumbleK = sirenK = sirenPan = rainK = 0; nz1 = nz2 = sq = wl1 = wl2 = rb1 = rb2 = sirPh = sirT = sirK = rn1 = rn2 = drop = 0; musT = 0; nextT = 0.1; stepN = 0; songBar = 0;
        memset(eng, 0, sizeof eng); eng[0].cyl = eng[1].cyl = 4;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void addLocked(int id, float l, float rr, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 64) voices.push_back(v); }
    void add(int id, float l, float rr, float rate, float delay) { if (!ok) return; EnterCriticalSection(&cs); addLocked(id, l, rr, rate, delay); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate, 0); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) {
        float d = len(rel), g = gain * 12.0f / (12.0f + d); if (g < 0.004f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.7f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate, 0);
    }
};
