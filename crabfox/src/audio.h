// audio.h - the sound effects are synthesised at startup; the music is two tracks made in REAPER (usbTypeF's
// instrument library, see README) and baked into the exe as 4-bit IMA ADPCM, 32 kHz stereo. waveOut, no libraries.
// If a track is missing from the build, the old live synthwave synth (music() below) stands in.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

// ---- a baked music loop. Format (written by tools\bake_music.ps1): "CFM1", rate, channels (2), frames, block frames,
// then blocks of: left predictor (i16), left index (u8), 0, right predictor (i16), right index (u8), 0, then one byte per
// frame (left nibble low, right nibble high). The whole loop is decoded to 16-bit at startup and played with interpolation.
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
static const u8 MUSIC_DEEP[] = {
#include "music_deep.inc"
};
static const u8 MUSIC_SUNSET[] = {
#include "music_sunset.inc"
};

enum Snd { S_LASER, S_HIT, S_BOOM, S_BIGBOOM, S_ESHOT, S_HURT, S_GRAZE, S_ROLL, S_DIVE, S_CLEAR, S_HEAL, S_UI, S_START, S_OVER, S_WARN, S_BLIP, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 8;   // ~93 ms queued: enough slack that a slow frame never starves the device
    volatile long underruns = 0; volatile bool recording = false; std::vector<short> rec;   // F9 records exactly what goes to the speakers
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, musicK, intensity, deep = 1;   // deep: 1 plays the underwater theme, 0 the sunset synthwave
    u32 r; Stream trDeep, trSun; float deepMix = 1;
    // the music synth
    double mt; int lastStep; float bassF, bassEnv, bassPh, bl1, bl2, kickEnv, kickPh, snEnv, hatEnv, hatOpen, arpF, arpEnv, arpPh, padPh[6], padLp, hp1;
    int chordNow;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    void synth() {
        r = 12345; float a = 0, b = 0, c = 0;
        c = 0; make(S_LASER, 0.16f, [&](float t) {   // a bright zap that drops in pitch
            float f = 2400 * expf(-t * 22) + 380; c += f / RATE; float sq = (c - floorf(c)) < .5f ? 1.0f : -1.0f; float tri = fabsf((c - floorf(c)) * 4 - 2) - 1;
            return (sq * .35f + tri * .65f) * expf(-t * 18) + n() * .08f * expf(-t * 60); });
        make(S_HIT, 0.07f, [&](float t) { return (sinf(2 * PI * 1600 * t) * .6f + n() * .5f) * expf(-t * 70); });
        a = b = 0; make(S_BOOM, 1.1f, [&](float t) {
            float x = n(); a += (x - a) * (0.25f * expf(-t * 3) + 0.03f); b += (a - b) * 0.08f;
            return a * expf(-t * 5) * 1.6f + b * expf(-t * 3) * 2.5f + sinf(2 * PI * (90 * expf(-t * 6) + 40) * t) * expf(-t * 7) * 1.2f; });
        a = b = 0; make(S_BIGBOOM, 2.8f, [&](float t) {
            float x = n(); a += (x - a) * (0.2f * expf(-t * 2) + 0.02f); b += (a - b) * 0.04f; float crackle = (rnd01(r) < 0.004f * expf(-t)) ? n() * 3 : 0;
            return a * expf(-t * 2.2f) * 1.5f + b * expf(-t * 1.2f) * 3.0f + sinf(2 * PI * (70 * expf(-t * 3) + 28) * t) * expf(-t * 2.5f) * 1.4f + crackle; });
        c = 0; make(S_ESHOT, 0.10f, [&](float t) { float f = 1100 - 4000 * t; c += f / RATE; return sinf(2 * PI * c) * expf(-t * 35); });
        a = b = 0; make(S_HURT, 0.7f, [&](float t) {
            float x = n(); a += (x - a) * 0.4f; c += (220 * expf(-t * 4) + 60) / RATE; float sq = (c - floorf(c)) < .5f ? 1.0f : -1.0f;
            return (x - a) * expf(-t * 14) * 1.2f + sq * .6f * expf(-t * 6) + a * expf(-t * 5); });
        make(S_GRAZE, 0.05f, [&](float t) { return sinf(2 * PI * 3200 * t) * expf(-t * 90); });
        a = b = 0; make(S_ROLL, 0.6f, [&](float t) {   // a whoosh that sweeps up then away
            float x = n(); float k = 0.02f + 0.25f * sinf(PI * t / 0.6f); a += (x - a) * k; b += (a - b) * k; return (a - b) * sinf(PI * t / 0.6f); });
        c = 0; make(S_DIVE, 0.6f, [&](float t) { float f = 300 + 1500 * t * t; c += f / RATE; float s = (c - floorf(c)) * 2 - 1; return s * .5f * smooth(0, .05f, t) * (1 - t / 0.6f) + sinf(2 * PI * c * .5f) * .3f; });
        make(S_CLEAR, 0.8f, [&](float t) { static const float F[4] = { 880, 1108.7f, 1318.5f, 1760 }; float v = 0; for (int i = 0; i < 4; i++) { float u = t - i * .07f; if (u > 0) v += sinf(2 * PI * F[i] * u) * expf(-u * 6); } return v; });
        make(S_HEAL, 0.9f, [&](float t) { static const float F[5] = { 523.3f, 659.3f, 784, 1046.5f, 1318.5f }; float v = 0; for (int i = 0; i < 5; i++) { float u = t - i * .09f; if (u > 0) v += (sinf(2 * PI * F[i] * u) + .3f * sinf(4 * PI * F[i] * u)) * expf(-u * 5); } return v; });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 660 * t) * expf(-t * 60); });
        c = 0; make(S_START, 1.0f, [&](float t) { float f = 200 + 1400 * t; c += f / RATE; return ((c - floorf(c)) * 2 - 1) * .5f * (1 - t) + sinf(2 * PI * c * 2) * .3f * (1 - t); });
        c = 0; make(S_OVER, 2.2f, [&](float t) { float f = 440 * expf(-t * 1.2f); c += f / RATE; float s = (c - floorf(c)) < .5f ? 1.0f : -1.0f; return s * .4f * expf(-t * 1.2f) + sinf(2 * PI * c * .5f) * .5f * expf(-t); });
        make(S_BLIP, 0.05f, [&](float t) { float s = fmodf(t * 520, 1.0f) < .5f ? 1.0f : -1.0f; return s * .6f * expf(-t * 40) + sinf(2 * PI * 1040 * t) * .3f * expf(-t * 60); });
        make(S_WARN, 1.2f, [&](float t) { float on = fmodf(t, .3f) < .18f ? 1.0f : 0.0f; float f = fmodf(t, .6f) < .3f ? 880.0f : 660.0f; return ((sinf(2 * PI * f * t) > 0) ? .5f : -.5f) * on; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); int nd = 0; for (int i = 0; i < BUFS; i++) if (hdr[i].dwFlags & WHDR_DONE) nd++; if (nd == BUFS) underruns++;   // every buffer had drained: the device ran dry
        for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    float music() {
        const double six = 60.0 / 140.0 / 4.0; mt += 1.0 / RATE; int step = (int)(mt / six);
        static const int ROOT[4] = { 45, 41, 36, 43 };   // A minor, F, C, G
        static const int THIRD[4] = { 3, 4, 4, 4 };
        static const int BASS[16] = { 0, 0, 12, 0, 0, 7, 0, 12, 0, 0, 12, 0, 10, 12, 7, 12 };
        if (step != lastStep) {
            lastStep = step; int s16 = step & 15, bar = step / 16; chordNow = bar & 3; int root = ROOT[chordNow];
            bassF = mtof((float)(root - 12 + BASS[s16])); bassEnv = 1;
            if ((s16 & 3) == 0) { kickEnv = 1; kickPh = 0; }
            if (s16 == 4 || s16 == 12) snEnv = 1;
            if ((s16 & 1) == 0) { hatEnv = (s16 & 3) == 2 ? 1.0f : .45f; hatOpen = (s16 & 3) == 2 ? 1.0f : 0.0f; }
            int arp[4] = { 0, THIRD[chordNow], 7, 12 }; int up = (bar / 4) & 1;
            if (intensity > .2f || up) { arpF = mtof((float)(root + 24 + arp[(s16 * 3 + (s16 >> 2)) & 3] + (s16 >= 8 && up ? 12 : 0))); arpEnv = 1; }
        }
        float sec = (float)(mt - step * six);
        bassPh += bassF / RATE; bassPh -= floorf(bassPh); float saw = bassPh * 2 - 1; bassEnv *= 0.99988f; float cut = 0.04f + 0.30f * expf(-sec * 14); bl1 += (saw - bl1) * cut; bl2 += (bl1 - bl2) * cut; float bass = bl2 * bassEnv;
        kickEnv *= 0.99955f; kickPh += (45 + 140 * kickEnv * kickEnv * kickEnv) / RATE; float kick = sinf(2 * PI * kickPh) * kickEnv * kickEnv * 1.4f;
        float x = n(); snEnv *= 0.99935f; float snare = (x * .8f + sinf(2 * PI * 190 * (float)mt) * .4f) * snEnv * snEnv;
        hp1 += (x - hp1) * .55f; hatEnv *= hatOpen > 0 ? 0.9996f : 0.9988f; float hat = (x - hp1) * hatEnv * .55f;
        arpPh += arpF / RATE; arpPh -= floorf(arpPh); arpEnv *= 0.99975f; float pul = arpPh < .3f ? 1.0f : -1.0f; float arp = (pul * .5f + sinf(2 * PI * arpPh) * .5f) * arpEnv * arpEnv * .5f;
        float pad = 0; int root = ROOT[chordNow]; int nt[3] = { root + 12, root + 12 + THIRD[chordNow], root + 19 };
        for (int i = 0; i < 3; i++) { float f = mtof((float)nt[i]); for (int k = 0; k < 2; k++) { float& ph = padPh[i * 2 + k]; ph += f * (k ? 1.005f : 0.995f) / RATE; ph -= floorf(ph); pad += ph * 2 - 1; } }
        padLp += (pad * .12f - padLp) * 0.02f;
        float drums = kick * .9f + snare * .45f + hat * .5f;
        return bass * .75f + drums * (.35f + .65f * intensity) + arp * (.25f + .45f * intensity) + padLp * .6f;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        float mk = musicK;
        for (int i = 0; i < N; i++) {
            deepMix += (deep - deepMix) * .00003f; float l = 0, rr = 0;
            if (mk > .001f && deepMix < .999f) {
                if (trSun.ok()) { float a, b; trSun.sample(a, b, RATE); l += a * (1 - deepMix); rr += b * (1 - deepMix); }
                else { float s = music() * (1 - deepMix); l += s; rr += s; } }
            if (mk > .001f && deepMix > .001f) {
                if (trDeep.ok()) { float a, b; trDeep.sample(a, b, RATE); l += a * deepMix; rr += b * deepMix; }
                else { float s = music() * deepMix; l += s; rr += s; } }
            m[i * 2] = l * mk * .30f; m[i * 2 + 1] = rr * mk * .30f; }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float xx = m[i] * vol; xx = xx / (1 + fabsf(xx) * 0.5f) * 1.2f; o[i] = (short)(clampf(xx, -1, 1) * 32000); }
        if (recording && rec.size() < (size_t)RATE * 2 * 300) rec.insert(rec.end(), o, o + N * 2);
    }
    // write what was recorded to a .wav next to the exe
    bool saveRecording(const char* path) {
        recording = false; Sleep(120); if (rec.empty()) return false; FILE* f = fopen(path, "wb"); if (!f) return false;
        u32 data = (u32)rec.size() * 2; auto w32 = [&](u32 x) { fwrite(&x, 4, 1, f); }; auto w16 = [&](u16 x) { fwrite(&x, 2, 1, f); };
        fwrite("RIFF", 1, 4, f); w32(36 + data); fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(2); w32(RATE); w32(RATE * 4); w16(4); w16(16); fwrite("data", 1, 4, f); w32(data); fwrite(rec.data(), 2, rec.size(), f); fclose(f);
        LOG("audio: recorded %.1f s to %s", rec.size() / 2.0 / RATE, path); rec.clear(); return true;
    }
    void init(float vol) {
        ok = false; volume = vol; quit = false; musicK = 0; intensity = 0; resetMusic();
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void resetMusic() {
        mt = 0; lastStep = -1; bassF = 55; bassEnv = 0; bassPh = bl1 = bl2 = 0; kickEnv = kickPh = snEnv = hatEnv = hatOpen = 0; arpF = 440; arpEnv = arpPh = 0; memset(padPh, 0, sizeof padPh); padLp = hp1 = 0; chordNow = 0;
        if (!trDeep.ok()) trDeep.load(MUSIC_DEEP, sizeof MUSIC_DEEP, "coral deep", .11f);
        if (!trSun.ok()) trSun.load(MUSIC_SUNSET, sizeof MUSIC_SUNSET, "sunset sea", .10f);
        trDeep.pos = trSun.pos = 0;
    }
    void shutdown() { if (!ok) return; LOG("audio: %ld underruns this session", underruns); quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    // pan -1 (left) .. 1 (right)
    void play(int id, float gain, float pan = 0, float rate = 1) { if (!ok) return; pan = clampf(pan, -1, 1); Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = gain * sqrtf(.5f * (1 - pan)) * 1.41f; v.r = gain * sqrtf(.5f * (1 + pan)) * 1.41f;
        EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs); }
};
