// synth.h - the song model, the sequencer and every instrument, all synthesised live (no samples).
// Beads never hold absolute notes: a bead's value is a step up the current chord (root, third, fifth, seventh, octave...),
// so every ring follows the "path" (chord progression) and nothing can sound wrong. Drums use the value as how hard they hit.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum { I_KICK, I_CLAP, I_HAT, I_BASS, I_KEYS, I_BELL, I_PAD, I_PLUCK, I_COUNT };
static const char* INAME[I_COUNT] = { "KICK", "CLAP", "HAT", "BASS", "KEYS", "BELL", "PAD", "PLUCK" };
static inline bool isDrum(int i) { return i <= I_HAT; }
static const int MAXTR = 6, STEPS = 16;
static const u32 SONG_MAGIC = 0x314D4747u;

struct Track { int inst, muted; float vol, tone; u8 on[STEPS], val[STEPS]; int lastVal; };
struct Song { u32 magic; int ntr; Track tr[MAXTR]; int bpm, key, path; float swing, warm, space, master; };

struct PathDef { const char* name; int scale; int roots[4]; bool sev; };
static const int SCALES[4][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 2, 4, 6, 7, 9, 11 } };
static const PathDef PATHS[6] = {
    { "DAWN", 0, { 0, 4, 5, 3 }, false },
    { "DRIFT", 0, { 0, 5, 3, 4 }, true },
    { "DUSK", 1, { 0, 5, 2, 6 }, false },
    { "NIGHT", 1, { 0, 3, 5, 4 }, true },
    { "BLOOM", 3, { 0, 1, 0, 1 }, true },
    { "HAZE", 2, { 0, 3, 0, 3 }, true },
};
static const int OFFS[12] = { 0, 2, 4, 6, 7, 9, 11, 13, 14, 16, 18, 20 };
static const int IBASE[I_COUNT] = { 0, 0, 0, 36, 60, 72, 48, 60 };
static const float REVSEND[I_COUNT] = { 0.06f, 0.5f, 0.22f, 0.04f, 0.55f, 0.85f, 0.9f, 0.6f };
static const float DLYSEND[I_COUNT] = { 0.0f, 0.12f, 0.08f, 0.0f, 0.22f, 0.45f, 0.1f, 0.4f };
static const float IPAN[I_COUNT] = { 0.0f, 0.08f, 0.3f, 0.0f, -0.25f, 0.3f, 0.0f, -0.35f };
static const char* NOTENAME[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

static int scaleNote(int scale, int deg) { int o = deg >= 0 ? deg / 7 : -((-deg + 6) / 7); int d = deg - o * 7; return SCALES[scale][d] + 12 * o; }
static int keyShift(int key) { return key >= 6 ? key - 12 : key; }
static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
static int noteFor(const Song& s, int inst, int bar, int val) {
    const PathDef& P = PATHS[s.path]; int rd = P.roots[bar & 3];
    return IBASE[inst] + keyShift(s.key) + scaleNote(P.scale, rd + OFFS[val < 0 ? 0 : val > 11 ? 11 : val]);
}
static std::string chordName(const Song& s, int bar) {
    const PathDef& P = PATHS[s.path]; int rd = P.roots[bar & 3], sc = P.scale;
    int r = scaleNote(sc, rd), th = scaleNote(sc, rd + 2) - r, fi = scaleNote(sc, rd + 4) - r, se = scaleNote(sc, rd + 6) - r;
    std::string n = NOTENAME[((r + s.key) % 12 + 12) % 12];
    bool minor = th == 3, dim = fi == 6;
    if (dim) n += "DIM"; else if (minor) n += "m";
    if (P.sev && !dim) n += se == 11 ? "MAJ7" : "7";
    return n;
}

struct Voice {
    int live, inst; float f, vel, pan, tone, t, gate, rs, ds, gl, gr; float ph0, ph1, ph2, a, b, c, d; int ksLen, ksIdx; float ks[1024];
};

struct PreviewEv { int inst, val; float vol, tone; };

struct Engine {
    enum { RATE = 44100, NV = 64, DLMAX = 88200 };
    struct Comb { float buf[1700]; int len, i; float f; };
    struct AP { float buf[600]; int len, i; };
    Song song; int playing, step, bar, posStep, posBar, stopAtBar; double cnt, curDur;
    Voice v[NV]; u32 rs; float duck, lpL1, lpL2, lpR1, lpR2, dlp;
    float dL[DLMAX], dR[DLMAX]; int dw;
    Comb cL[8], cR[8]; AP aL[4], aR[4];

    void init() {
        static const int CL[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, AL[4] = { 556, 441, 341, 225 };
        for (int i = 0; i < 8; i++) { cL[i].len = CL[i]; cR[i].len = CL[i] + 23; }
        for (int i = 0; i < 4; i++) { aL[i].len = AL[i]; aR[i].len = AL[i] + 23; }
        rs = 0x1234567u; stopAtBar = -1; curDur = 1;
    }
    float noise() { return rnd01(rs) * 2 - 1; }
    double baseStep() const { return RATE * 60.0 / tmax(song.bpm, 30) / 4.0; }
    void start() { playing = 1; step = 0; bar = 0; cnt = 0; posStep = 0; posBar = 0; }

    void noteOn(int inst, float midi, float vel, float pan, float tone, float gate) {
        int k = -1; float oldest = -1;
        for (int i = 0; i < NV; i++) { if (!v[i].live) { k = i; break; } if (v[i].t > oldest) { oldest = v[i].t; k = i; } }
        Voice& o = v[k]; memset(&o, 0, offsetof(Voice, ks));
        o.live = 1; o.inst = inst; o.f = mtof(midi); o.vel = vel; o.pan = clampf(pan, -1, 1); o.tone = tone; o.gate = gate;
        o.rs = REVSEND[inst]; o.ds = DLYSEND[inst]; o.gl = sqrtf(0.5f * (1 - o.pan)); o.gr = sqrtf(0.5f * (1 + o.pan));
        if (inst == I_PLUCK) {
            o.ksLen = (int)clampf(RATE / o.f - 0.5f, 2, 1023); float p = 0, k2 = 0.2f + 0.75f * tone;
            for (int i = 0; i < o.ksLen; i++) { p += (noise() - p) * k2; o.ks[i] = p; }
        }
        if (inst == I_KICK) duck = 1;
    }

    int gapSteps(const Track& T, int s) { for (int k = 1; k <= STEPS; k++) if (T.on[(s + k) % STEPS]) return k; return STEPS; }

    void playTrack(const Track& T, int idx, int s, int b, float extraVol) {
        float sec = (float)(baseStep() / RATE); float vol = T.vol * extraVol; int inst = T.inst, val = T.val[s];
        float pan = IPAN[inst] + ((idx % 3) - 1) * 0.06f;
        if (isDrum(inst)) { noteOn(inst, 60, vol * (0.3f + 0.2f * clampf((float)val, 1, 4)), pan, T.tone, 0); return; }
        int g = gapSteps(T, s);
        if (inst == I_PAD) {
            float gate = tmin(g, 16) * sec * 0.98f;
            for (int k = 0; k < 4; k++) { if (k == 3 && !PATHS[song.path].sev) continue; noteOn(inst, (float)noteFor(song, inst, b, val + k), vol * 0.28f, pan + (k - 1.5f) * 0.3f, T.tone, gate); }
            return;
        }
        int cap = inst == I_BASS ? 4 : inst == I_KEYS ? 4 : inst == I_PLUCK ? 3 : 6;
        float gate = tmin(g, cap) * sec * 0.9f;
        noteOn(inst, (float)noteFor(song, inst, b, val), vol * 0.8f, pan, T.tone, gate);
    }

    void doStep(int s) {
        if (stopAtBar >= 0 && bar >= stopAtBar) { playing = 0; return; }
        posStep = s; posBar = bar;
        for (int i = 0; i < song.ntr && i < MAXTR; i++) { const Track& T = song.tr[i]; if (T.muted || !T.on[s]) continue; playTrack(T, i, s, bar, 1); }
    }

    void preview(const PreviewEv& e) {
        Track T; memset(&T, 0, sizeof T); T.inst = e.inst; T.vol = e.vol; T.tone = e.tone; T.on[0] = 1; T.val[0] = (u8)e.val; T.on[2] = 1;
        playTrack(T, 1, 0, playing ? posBar : 0, 0.8f);
    }

    float runVoice(Voice& o) {
        const float dt = 1.0f / RATE; float t = o.t, s = 0;
        switch (o.inst) {
        case I_KICK: {
            o.ph0 += (44 + 150 * expf(-t * 30)) * dt; o.ph0 -= floorf(o.ph0);
            float env = expf(-t * (4.5f + (1 - o.tone) * 9));
            s = sinf(2 * PI * o.ph0) * env * 1.3f + noise() * expf(-t * 500) * 0.25f; s = tanhf(s * 1.5f);
            if (t > 1.5f) o.live = 0; } break;
        case I_CLAP: {
            float x = noise(); o.a += (x - o.a) * 0.5f; o.b += (o.a - o.b) * 0.09f; float bp = o.a - o.b;
            float e = t < 0.036f ? expf(-fmodf(t, 0.012f) * 220) : 0.0f;
            if (t > 0.024f) e += expf(-(t - 0.024f) * (24 - 14 * o.tone));
            s = bp * e * 1.8f; if (t > 1.0f) o.live = 0; } break;
        case I_HAT: {
            float x = noise(); o.a += (x - o.a) * 0.4f; float hp = x - o.a; o.b += (hp - o.b) * 0.7f;
            s = o.b * expf(-t * (80 - 62 * o.tone)) * 0.8f; if (t > 1.2f) o.live = 0; } break;
        case I_BASS: {
            o.ph0 += o.f * dt; o.ph0 -= floorf(o.ph0); float saw = 2 * o.ph0 - 1, sub = sinf(2 * PI * o.ph0);
            float x = saw * 0.45f + sub * 0.8f;
            float fc = 90 + (250 + 2200 * o.tone) * expf(-t * 10) + 120 * o.tone; float g = 1 - expf(-2 * PI * fc * dt);
            o.a += (x - o.a) * g; o.b += (o.a - o.b) * g;
            float env = tmin(1.0f, t * 400) * (0.55f + 0.45f * expf(-t * 3));
            if (t > o.gate) env *= expf(-(t - o.gate) * 30); if (t > o.gate + 0.3f) o.live = 0;
            s = o.b * env * 1.1f; } break;
        case I_KEYS: {
            o.ph0 += o.f * dt; o.ph0 -= floorf(o.ph0); o.ph1 += o.f * 7.0f * dt; o.ph1 -= floorf(o.ph1);
            float idx = (0.4f + 1.8f * o.tone) * expf(-t * 4) + 0.15f;
            s = sinf(2 * PI * o.ph0 + idx * sinf(2 * PI * o.ph0)) + 0.12f * sinf(2 * PI * o.ph1) * expf(-t * 14);
            float env = tmin(1.0f, t * 500) * expf(-t * 1.1f);
            if (t > o.gate) env *= expf(-(t - o.gate) * 7); if (t > o.gate + 1.2f) o.live = 0;
            s *= env * 0.55f; } break;
        case I_BELL: {
            o.ph0 += o.f * dt; o.ph0 -= floorf(o.ph0); o.ph1 += o.f * 3.5f * dt; o.ph1 -= floorf(o.ph1); o.ph2 += o.f * 2.0f * dt; o.ph2 -= floorf(o.ph2);
            float idx = (1.0f + 2.5f * o.tone) * expf(-t * 2.5f);
            s = sinf(2 * PI * o.ph0 + idx * sinf(2 * PI * o.ph1)) * expf(-t * 1.4f) + 0.25f * sinf(2 * PI * o.ph2) * expf(-t * 3);
            s *= tmin(1.0f, t * 600) * 0.5f; if (t > o.gate) s *= expf(-(t - o.gate) * 2); if (t > o.gate + 3 || t > 6) o.live = 0; } break;
        case I_PAD: {
            o.ph0 += o.f * 1.004f * dt; o.ph0 -= floorf(o.ph0); o.ph1 += o.f * 0.996f * dt; o.ph1 -= floorf(o.ph1); o.ph2 += o.f * 0.5f * dt; o.ph2 -= floorf(o.ph2);
            float x = (2 * o.ph0 - 1 + 2 * o.ph1 - 1) * 0.35f + (1 - 4 * fabsf(o.ph2 - 0.5f)) * 0.3f;
            float fc = 400 + 2600 * o.tone * (0.75f + 0.25f * sinf(t * 0.9f)); float g = 1 - expf(-2 * PI * fc * dt);
            o.a += (x - o.a) * g; o.b += (o.a - o.b) * g;
            float at = tmin(1.0f, t / 0.45f); float env = at * at;
            if (t > o.gate) env *= expf(-(t - o.gate) * 2.2f); if (t > o.gate + 3) o.live = 0;
            s = o.b * env * 0.6f; } break;
        case I_PLUCK: {
            int nx = o.ksIdx + 1; if (nx >= o.ksLen) nx = 0;
            float y = o.ks[o.ksIdx]; o.ks[o.ksIdx] = (o.ks[o.ksIdx] + o.ks[nx]) * 0.5f * (0.993f + 0.0065f * o.tone); o.ksIdx = nx;
            float env = t > o.gate ? expf(-(t - o.gate) * 12) : 1.0f; if (t > o.gate + 0.6f || t > 4) o.live = 0;
            s = y * env * 1.3f; } break;
        }
        o.t += dt; return s * o.vel;
    }

    void render(float* out, int n) {
        const float duckK = expf(-7.0f / RATE);
        int dlen = (int)tmin(baseStep() * 3, (double)DLMAX - 1);
        float warm = clampf(song.warm, 0, 1), space = clampf(song.space, 0, 1);
        float fc = 500 * powf(36.0f, warm); float lg = 1 - expf(-2 * PI * fc / RATE);
        float fb = 0.78f + 0.18f * space, dmp = 0.35f, wet = space * 2.4f, dwet = 0.15f + 0.45f * space, master = clampf(song.master, 0, 1) * 0.9f;
        for (int i = 0; i < n; i++) {
            if (playing) {
                if (cnt <= 0) {
                    int s = step; doStep(s);
                    double sw = clampf(song.swing, 0, 1) * 0.33, b = baseStep(); curDur = b * ((s & 1) ? (1 - sw) : (1 + sw));
                    cnt += curDur; step++; if (step >= STEPS) { step = 0; bar++; }
                }
                cnt -= 1;
            }
            float dl = 0, dr = 0, ml = 0, mr = 0, rin = 0, din = 0;
            for (int k = 0; k < NV; k++) {
                Voice& o = v[k]; if (!o.live) continue;
                float s = runVoice(o); float gl = o.gl, gr = o.gr;
                if (o.inst == I_KEYS) { float tr = 0.3f * sinf(o.t * 2 * PI * 3.5f); gl *= 1 + tr; gr *= 1 - tr; }
                if (isDrum(o.inst)) { dl += s * gl; dr += s * gr; } else { ml += s * gl; mr += s * gr; }
                rin += s * o.rs; din += s * o.ds;
            }
            duck *= duckK; float mg = 1 - 0.38f * duck;
            float L = dl + ml * mg, R = dr + mr * mg; din *= mg; rin *= 0.6f + 0.4f * mg;
            int rp = dw - dlen; if (rp < 0) rp += DLMAX;
            float oL = dL[rp], oR = dR[rp];
            dlp += (oR - dlp) * 0.4f;
            dL[dw] = din + dlp * 0.55f; dR[dw] = oL; if (++dw >= DLMAX) dw = 0;
            L += oL * dwet; R += oR * dwet; rin += (oL + oR) * 0.15f;
            float in = rin * 0.015f, rl = 0, rr = 0;
            for (int c = 0; c < 8; c++) {
                Comb& a = cL[c]; float y = a.buf[a.i]; a.f = y * (1 - dmp) + a.f * dmp; a.buf[a.i] = in + a.f * fb; if (++a.i >= a.len) a.i = 0; rl += y;
                Comb& b = cR[c]; float z = b.buf[b.i]; b.f = z * (1 - dmp) + b.f * dmp; b.buf[b.i] = in + b.f * fb; if (++b.i >= b.len) b.i = 0; rr += z;
            }
            for (int c = 0; c < 4; c++) {
                AP& a = aL[c]; float y = a.buf[a.i]; float o1 = -rl + y; a.buf[a.i] = rl + y * 0.5f; if (++a.i >= a.len) a.i = 0; rl = o1;
                AP& b = aR[c]; float z = b.buf[b.i]; float o2 = -rr + z; b.buf[b.i] = rr + z * 0.5f; if (++b.i >= b.len) b.i = 0; rr = o2;
            }
            L += rl * wet; R += rr * wet;
            lpL1 += (L - lpL1) * lg; lpL2 += (lpL1 - lpL2) * lg; lpR1 += (R - lpR1) * lg; lpR2 += (lpR1 - lpR2) * lg;
            out[i * 2] = tanhf(lpL2 * master); out[i * 2 + 1] = tanhf(lpR2 * master);
        }
    }
    float playPos() const { double f = curDur > 0 ? 1 - cnt / curDur : 0; return posStep + (float)clampf((float)f, 0, 1); }
};

// The live output: a waveOut stream fed from a thread. The UI hands over a copy of the song every frame.
struct Audio {
    static const int FR = 512, NB = 4;
    Engine* e; CRITICAL_SECTION cs; HWAVEOUT wo; WAVEHDR hdr[NB]; short buf[NB][FR * 2]; float tmp[FR * 2]; HANDLE ev, th; volatile bool quit; bool ok;
    Song pend; int wantPlay; PreviewEv q[32]; int nq;
    float pubPos; int pubBar, pubPlaying; LARGE_INTEGER pubStamp, freq; double pubStepSec; int next;

    void start(const Song& s) {
        InitializeCriticalSection(&cs); e = new Engine(); e->init(); e->song = s; pend = s; wantPlay = -1; nq = 0; quit = false; ok = false; next = 0;
        pubPos = 0; pubBar = 0; pubPlaying = 0; pubStepSec = 0.1; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&pubStamp);
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = Engine::RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = Engine::RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&wo, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
        ok = true;
        for (int i = 0; i < NB; i++) { memset(&hdr[i], 0, sizeof hdr[i]); hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader(wo, &hdr[i], sizeof hdr[i]); fill(i); }
        th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 20); while (!quit && (hdr[next].dwFlags & WHDR_DONE)) { fill(next); next = (next + 1) % NB; } } }
    void fill(int i) {
        PreviewEv lq[32]; int ln = 0;
        EnterCriticalSection(&cs);
        e->song = pend;
        if (wantPlay == 1 && !e->playing) e->start(); else if (wantPlay == 0) e->playing = 0;
        wantPlay = -1; ln = nq; memcpy(lq, q, sizeof(PreviewEv) * nq); nq = 0;
        LeaveCriticalSection(&cs);
        for (int k = 0; k < ln; k++) e->preview(lq[k]);
        e->render(tmp, FR);
        for (int k = 0; k < FR * 2; k++) buf[i][k] = (short)(clampf(tmp[k], -1, 1) * 32000);
        EnterCriticalSection(&cs);
        pubPos = e->playPos(); pubBar = e->posBar; pubPlaying = e->playing; pubStepSec = e->curDur / Engine::RATE; QueryPerformanceCounter(&pubStamp);
        LeaveCriticalSection(&cs);
        hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(wo, &hdr[i], sizeof hdr[i]);
    }
    void setSong(const Song& s) { if (!ok) return; EnterCriticalSection(&cs); pend = s; LeaveCriticalSection(&cs); }
    void setPlay(bool p) { if (!ok) return; EnterCriticalSection(&cs); wantPlay = p ? 1 : 0; LeaveCriticalSection(&cs); }
    void preview(int inst, int val, float vol, float tone) {
        if (!ok) return; EnterCriticalSection(&cs); if (nq < 32) { PreviewEv& p = q[nq++]; p.inst = inst; p.val = val; p.vol = vol; p.tone = tone; } LeaveCriticalSection(&cs);
    }
    // where the playhead is as heard: extrapolated from the last buffer and pushed back by the output latency
    void where(float& pos, int& bar, bool& playing) {
        if (!ok) { pos = 0; bar = 0; playing = false; return; }
        EnterCriticalSection(&cs); float p = pubPos; int b = pubBar; playing = pubPlaying != 0; LARGE_INTEGER st = pubStamp; double ss = pubStepSec; LeaveCriticalSection(&cs);
        LARGE_INTEGER now; QueryPerformanceCounter(&now); double el = (double)(now.QuadPart - st.QuadPart) / freq.QuadPart;
        double lat = (double)(NB * FR) / Engine::RATE;
        double fp = p + tmin(el, 0.05) / tmax(ss, 1e-3) - lat / tmax(ss, 1e-3);
        while (fp < 0) { fp += STEPS; b--; } while (fp >= STEPS) { fp -= STEPS; b++; }
        pos = (float)fp; bar = b < 0 ? 0 : b;
    }
    void stop() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(wo); for (int i = 0; i < NB; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo); }
};

// Renders two trips round the path (8 bars) plus the echo tail to a 16-bit stereo WAV.
static bool bounceWav(const Song& s, const char* path) {
    Engine* e = new Engine(); e->init(); e->song = s; e->start(); e->stopAtBar = 8;
    std::vector<short> pcm; float tmp[1024 * 2]; int tail = -1;
    for (int guard = 0; guard < 20000; guard++) {
        e->render(tmp, 1024);
        for (int k = 0; k < 2048; k++) pcm.push_back((short)(clampf(tmp[k], -1, 1) * 32000));
        if (!e->playing && tail < 0) tail = Engine::RATE * 4;
        if (tail >= 0) { tail -= 1024; if (tail <= 0) break; }
    }
    delete e;
    FILE* f = fopen(path, "wb"); if (!f) return false;
    u32 data = (u32)(pcm.size() * 2), riff = 36 + data, sr = Engine::RATE, br = Engine::RATE * 4, fmtLen = 16; u16 pcmTag = 1, ch = 2, ba = 4, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmtLen, 4, 1, f); fwrite(&pcmTag, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    fwrite(pcm.data(), 2, pcm.size(), f); fclose(f); return true;
}
