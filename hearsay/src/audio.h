// audio.h - recorded sounds, measured ears, and the room itself.
//
//   sounds    cut from CC0 film foley recordings (tools/cuts.txt, src/samples.bin). Only the electronic things are
//             synthesised: the sonar, the dead tube's buzz, the alarm, the menu.
//   ears      microhrtf (../microhrtf): impulse responses measured on a real head (SADIE II), convolved per path.
//   echoes    every voice also arrives off the floor, the ceiling and up to four walls. The walls are the arena's own:
//             mirror the source in each wall it can see, check the bounce point is really wall and really visible, and
//             play that copy from its own direction, later and duller. Standing next to a wall sounds like it.
//   corners   sound walks the arena instead of going through walls (arena.h propagate).
//   the room  a sixteen-line feedback delay network, heard from four directions fixed to the room, not to your head. Its
//             level comes from the room's volume and decay (critical distance), so near things are dry and far things wet.
#pragma once
#include "arena.h"
#include "../microhrtf/nanohrtf.h"
#include <windows.h>
#include <mmsystem.h>
#include <functional>
#include <xmmintrin.h>

enum Snd { S_STEPC, S_STEPM, S_STEPW, S_STEPG, S_SHOT, S_RICO, S_WHIZ, S_DRY, S_SHELL, S_OPEN, S_CLOSE, S_TOSS, S_CLACK, S_SPLOSH, S_BREATH, S_THUD, S_FAN, S_DRIP, S_TICK, S_TOCK,
    S_PING, S_BUZZ, S_UI, S_BELL, S_WIN, S_LOSE, S_RING, S_ALARM, S_COUNT };
// clip name in samples.bin, and how loud its loudest 30 ms should be (so that game loudness means the same for every sound)
struct ClipDef { const char* name; float level; };
static const ClipDef CLIPS[S_PING] = { { "stepc", .25f }, { "stepm", .27f }, { "stepw", .26f }, { "stepg", .24f }, { "shot", .30f }, { "rico", .22f }, { "whiz", .22f }, { "dry", .17f }, { "shell", .18f }, { "open", .21f }, { "close", .22f }, { "toss", .30f },
    { "clack", .22f }, { "splosh", .30f }, { "breath", .26f }, { "thud", .37f }, { "fan", .10f }, { "drip", .15f }, { "tick", .16f }, { "tock", .16f } };

struct Audio {
    static const int RATE = 48000, N = 480, BUFS = 4, MAXV = 56, RING = 8192, NR = 6, PATHS = 1 + NR, FL = 16, AP = 5;
    typedef std::vector<float> Buf;
    struct Path { vec3 dir; float gain, delay, lp; };                              // where a copy comes from, how loud, how many samples late, how dull
    struct PathState { Path tg, cu; float z1, z2; bool on; nhSource ear; };
    struct Voice { bool used; int snd, var; double pos; float rate; bool loop, headRel, flat, fresh, ended; vec3 at; float loud, fcMax; int delay, tail; u32 id; float sendTg, sendCu, sendLp, zs; int w; float ring[RING]; PathState path[PATHS]; };

    std::vector<Buf> snd[S_COUNT]; Voice* voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok, offline; volatile float volume; u32 nextId, r; int lastVar[S_COUNT];
    // listener (game thread writes, under the lock)
    vec3 lp_, lr, lu, lf; const Arena* ar; const float* D;
    // master bus
    volatile float deafT; float deaf, mlpL, mlpR, tinPh, earGain;
    struct Fdn { Buf line[FL], ap[AP]; int at[FL], aat[AP]; float g[FL], z[FL], damp, level; nhSource ear[4]; } fdn;

    float n() { return rnd01(r) * 2 - 1; }
    static float loudest(const Buf& s) { const size_t W = 1440; double a = 0, b = 0; for (size_t i = 0; i < s.size(); i++) { a += s[i] * (double)s[i]; if (i >= W) a -= s[i - W] * (double)s[i - W]; b = tmax(b, a); } return (float)sqrt(b / W); }
    template<class F> void make(int id, float secs, F f, bool loop = false) {
        Buf s((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) { float e = loop ? 1 : tmin(1.0f, (m - i) / 300.0f) * tmin(1.0f, i / 24.0f); s[i] *= e / pk; } snd[id].push_back(s);
    }
    bool load() {
        HRSRC h = FindResourceA(0, "SAMPLES", (LPCSTR)RT_RCDATA); if (!h) return false; const u8* p = (const u8*)LockResource(LoadResource(0, h)); size_t left = SizeofResource(0, h); if (!p || left < 8 || memcmp(p, "HSND", 4)) return false;
        u32 cnt; memcpy(&cnt, p + 4, 4); p += 8; left -= 8;
        for (u32 i = 0; i < cnt; i++) {
            if (left < 20) return false; char nm[13] = {}; memcpy(nm, p, 12); u32 len, lo; memcpy(&len, p + 12, 4); memcpy(&lo, p + 16, 4); p += 20; left -= 20; if (left / 2 < len) return false;
            Buf s(len); for (u32 k = 0; k < len; k++) { short v; memcpy(&v, p + k * 2, 2); s[k] = v / 32767.0f; } p += len * 2; left -= len * 2; size_t l = strlen(nm); if (l && nm[l - 1] >= '0' && nm[l - 1] <= '9') nm[l - 1] = 0;
            for (int c = 0; c < S_PING; c++) if (!strcmp(nm, CLIPS[c].name)) { float g = CLIPS[c].level / tmax(loudest(s), 1e-4f); for (float& x : s) x *= g; snd[c].push_back(s); }
        }
        for (int c = 0; c < S_PING; c++) if (snd[c].empty()) return false; return true;
    }
    void synth() {
        r = 0xC0FFEEu; float a = 0;
        // Film recordings of guns are limited hard; what a shot has in the room and not on tape is the blast front. Put it back: a
        // Friedlander pulse (sharp rise, half a millisecond of pressure, a shallow suction after) and a few ms of torn air.
        for (Buf& s : snd[S_SHOT]) { float hp = 0; for (int i = 0; i < 1400 && i < (int)s.size(); i++) { float t = i / (float)RATE, x = n(); hp += (x - hp) * 0.25f; s[i] += 2.2f * (1 - t / 0.0006f) * expf(-t / 0.0006f) + (x - hp) * 0.9f * expf(-t / 0.005f); } }
        // A bullet faster than sound drags an N-wave: up, a straight fall, up again, about a quarter of a millisecond long.
        for (Buf& s : snd[S_WHIZ]) for (int i = 0; i < 14 && i < (int)s.size(); i++) s[i] += 1.8f * (1 - i / 6.5f);
        // A drop is a click and then the bubble it pulls under, ringing upwards. The tape has the click, the bubble is a formula.
        for (size_t v = 0; v < snd[S_DRIP].size(); v++) { Buf& s = snd[S_DRIP][v]; if (s.size() < 9600) s.resize(9600, 0.0f); float f0 = 780 + 170.0f * v; for (size_t i = 0; i < s.size(); i++) { float t = i / (float)RATE - 0.012f; s[i] *= 0.6f; if (t > 0) s[i] += 0.42f * sinf(2 * PI * (f0 * t + f0 * 1.6f * t * t)) * expf(-t * 34) * tmin(1.0f, t * 900); } }
        make(S_PING, 1.1f, [&](float t) { float ph = 1250 * t + 160 * t * t, env = tmin(1.0f, t * 300) * expf(-t * 4.2f) * (1 + 0.15f * sinf(2 * PI * 9 * t)); return (sinf(2 * PI * ph) + 0.35f * sinf(2 * PI * ph * 2.01f) + 0.12f * sinf(2 * PI * ph * 3.03f)) * env; });
        make(S_BUZZ, 1.0f, [&](float t) { float ph = t * 100, saw = (ph - floorf(ph)) * 2 - 1; a += (saw - a) * 0.3f; float crk = rnd01(r) < 0.0015f ? n() * 3 : 0; return a * (0.75f + 0.25f * sinf(2 * PI * 3 * t)) + sinf(2 * PI * 120 * t) * 0.3f + crk; }, true);
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 520 * t) * expf(-t * 60); });
        make(S_BELL, 2.5f, [&](float t) { static const float P[5] = { 1, 2.32f, 2.98f, 4.16f, 5.43f }; float s = 0; for (int i = 0; i < 5; i++) s += sinf(2 * PI * 220 * P[i] * t) * expf(-t * (1.2f + i * 0.9f)) / (1 + i * 0.5f); return s * tmin(1.0f, t * 400); });
        make(S_WIN, 1.6f, [&](float t) { float s = 0; static const float F[3] = { 261.6f, 329.6f, 392 }; for (int i = 0; i < 3; i++) { float ti = t - i * 0.09f; if (ti > 0) s += sinf(2 * PI * F[i] * ti) * expf(-ti * 2.5f); } return s; });
        make(S_LOSE, 1.8f, [&](float t) { float s = 0; static const float F[3] = { 220, 207.7f, 155.6f }; for (int i = 0; i < 3; i++) { float ti = t - i * 0.14f; if (ti > 0) s += sinf(2 * PI * F[i] * ti) * expf(-ti * 2.0f); } return s; });
        make(S_RING, 3.0f, [&](float t) { return sinf(2 * PI * 5800 * t) * tmin(1.0f, t * 20) * expf(-t * 1.3f); });
        make(S_ALARM, 0.9f, [&](float t) { float f = fmodf(t, 0.3f) < 0.15f ? 660.0f : 495.0f; return (sinf(2 * PI * f * t) + 0.3f * sinf(2 * PI * f * 3 * t)) * tmin(1.0f, t * 100) * (t < 0.85f ? 1.0f : 0.0f); });
    }

    // ---------------------------------------------------------------- the room's tail
    void fdnClear() { Fdn& f = fdn; for (int k = 0; k < FL; k++) { std::fill(f.line[k].begin(), f.line[k].end(), 0.0f); f.at[k] = 0; f.z[k] = 0; } for (int k = 0; k < AP; k++) { std::fill(f.ap[k].begin(), f.ap[k].end(), 0.0f); f.aat[k] = 0; } memset(f.ear, 0, sizeof f.ear); }
    inline void fdnTick(float x, float* o) {
        Fdn& f = fdn; float in = x;   // a chain of allpasses smears each sound into a wash before it reaches the lines, so no single line is heard as an echo
        for (int k = 0; k < AP; k++) { float& q = f.ap[k][f.aat[k]]; float y = q - 0.65f * in; q = in + 0.65f * y; in = y; if (++f.aat[k] >= (int)f.ap[k].size()) f.aat[k] = 0; }
        float y[FL]; for (int k = 0; k < FL; k++) { f.z[k] += (f.line[k][f.at[k]] * f.g[k] - f.z[k]) * f.damp; y[k] = f.z[k]; }
        for (int k = 0; k < 4; k++) o[k] = (y[k] - y[k + 4] + y[k + 8] - y[k + 12]) * f.level;
        for (int s = 1; s < FL; s <<= 1) for (int i = 0; i < FL; i += s * 2) for (int j = i; j < i + s; j++) { float a = y[j], b = y[j + s]; y[j] = a + b; y[j + s] = a - b; }
        // new sound goes in partway along each line, a different way along every one, so the tail is at full strength from the start
        static const int TAP[FL] = { 1, 7, 12, 4, 9, 2, 14, 5, 11, 0, 8, 15, 3, 13, 6, 10 };
        for (int k = 0; k < FL; k++) { int ln = (int)f.line[k].size(), a = f.at[k]; f.line[k][a] = y[k] * 0.25f; a += 1 + ln * TAP[k] / 16; if (a >= ln) a -= ln; f.line[k][a] += (k & 1) ? -in : in; if (++f.at[k] >= (int)f.line[k].size()) f.at[k] = 0; }
    }
    void setRoom(float rt60, float size, bool wet = true) {
        static const int L[FL] = { 367, 1031, 487, 1181, 607, 1327, 733, 1523, 839, 1693, 941, 1801, 1097, 1997, 1249, 2203 }, AL[AP] = { 113, 173, 229, 449, 613 }; EnterCriticalSection(&cs); Fdn& f = fdn; f.damp = 0.55f; f.level = 1;
        for (int k = 0; k < FL; k++) { f.line[k].assign((size_t)(L[k] * size), 0.0f); f.g[k] = powf(10.0f, -3.0f * f.line[k].size() / (RATE * rt60)); } for (int k = 0; k < AP; k++) f.ap[k].assign(AL[k], 0.0f); fdnClear();
        // level: at the critical distance the tail is as strong as the direct sound. rc = 0.057 sqrt(volume / rt60).
        double e = 0; float o[4]; for (int i = 0; i < (int)(rt60 * 0.6f * RATE); i++) { fdnTick(i == 0 ? 1.0f : 0.0f, o); for (int k = 0; k < 4; k++) e += o[k] * (double)o[k]; }
        float vol = ARENA * ARENA * CEIL * 0.75f, rc = 0.057f * sqrtf(vol / rt60); f.level = wet ? 0.8f / (rc * (float)sqrt(tmax(e, 1e-9))) : 0; fdnClear(); LeaveCriticalSection(&cs);
    }

    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    static float squash(float x) { x = x / (1 + fabsf(x) * 0.5f) * 1.2f; return clampf(x, -1, 1); }
    void run() { static float m[N * 2]; while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixBlock(m); float vol = volume; for (int k = 0; k < N * 2; k++) buf[i][k] = (short)(squash(m[k] * vol) * 32000); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    static void ear(nhSource* s, vec3 d, const float* mono, float* out) { static const nhListener L = { { 0, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 } }; nhVec3 p = { d.x, d.y, -d.z }; nh_binauralize_mix(L, s, p, 1.0f, mono, N, out); }   // d: x right, y up, z ahead
    // The next block of a voice's own sound, mono. Returns false once there is nothing left in it.
    bool pull(Voice& v, float* x) {
        const Buf& s = snd[v.snd][v.var]; size_t len_ = s.size();
        for (int i = 0; i < N; i++) { x[i] = 0; if (v.delay > 0) { v.delay--; continue; } if (v.ended) continue; size_t p = (size_t)v.pos; if (p >= len_) { if (!v.loop) { v.ended = true; continue; } v.pos -= (double)len_; p = (size_t)v.pos; }
            float fr = (float)(v.pos - p), b = p + 1 < len_ ? s[p + 1] : v.loop ? s[0] : 0; x[i] = s[p] + (b - s[p]) * fr; v.pos += v.rate; }
        return !v.ended;
    }
    // One path of a voice: read the ring where that copy is now, dull it, fade it to its new level, and give it to the ears.
    void playPath(Voice& v, PathState& p, int w0, float* world) {
        if (v.fresh) { p.cu = p.tg; p.on = p.tg.gain > 0; } Path to = p.tg;
        if (!p.on) { if (to.gain <= 0) return; p.on = true; p.cu = to; p.cu.gain = 0; p.z1 = p.z2 = 0; memset(&p.ear, 0, sizeof p.ear); }
        else if (to.gain <= 0 || fabsf(to.delay - p.cu.delay) > 60) { to = p.cu; to.gain = 0; }   // the wall it bounced off changed: fade out here, come back in at the new place next block
        float t[N], g = p.cu.gain, d = p.cu.delay, k = p.cu.lp, dg = (to.gain - g) / N, dd = (to.delay - d) / N, dk = (to.lp - k) / N;
        for (int i = 0; i < N; i++) { g += dg; d += dd; k += dk; float q = (float)(w0 + i) + RING - d; int j = (int)q; float fr = q - j, x = v.ring[j & (RING - 1)] * (1 - fr) + v.ring[(j + 1) & (RING - 1)] * fr; p.z1 += (x - p.z1) * k; p.z2 += (p.z1 - p.z2) * k; t[i] = p.z2 * g; }
        ear(&p.ear, to.dir, t, world); p.cu = to; if (to.gain <= 0) p.on = false;
    }
    // One block of stereo, interleaved, unclipped.
    void mixBlock(float* o) {
        _mm_setcsr(_mm_getcsr() | 0x8040);   // dying tails fade to exactly zero instead of to slow, tiny numbers
        float world[N * 2], ui[N * 2], rin[N], x[N]; memset(world, 0, sizeof world); memset(ui, 0, sizeof ui); memset(rin, 0, sizeof rin); EnterCriticalSection(&cs);
        for (int vi = 0; vi < MAXV; vi++) {
            Voice& v = voices[vi]; if (!v.used) continue; bool more = pull(v, x);
            if (v.flat) { for (int i = 0; i < N; i++) { ui[i * 2] += x[i] * v.loud; ui[i * 2 + 1] += x[i] * v.loud; } if (!more) v.used = false; continue; }
            int w0 = v.w; for (int i = 0; i < N; i++) v.ring[(w0 + i) & (RING - 1)] = x[i]; v.w = (w0 + N) & (RING - 1);
            if (v.fresh) v.sendCu = v.sendTg; float ds = (v.sendTg - v.sendCu) / N; for (int i = 0; i < N; i++) { v.sendCu += ds; v.zs += (x[i] - v.zs) * v.sendLp; rin[i] += v.zs * v.sendCu; }
            for (int k = 0; k < PATHS; k++) playPath(v, v.path[k], w0, world); v.fresh = false;
            if (!more && (v.tail -= N) <= 0) v.used = false;
        }
        float room[4][N]; for (int i = 0; i < N; i++) { float q[4]; fdnTick(rin[i], q); for (int k = 0; k < 4; k++) room[k][i] = q[k]; }
        static const vec3 RD[4] = { { .68f, .25f, .68f }, { -.68f, .25f, .68f }, { -.68f, .25f, -.68f }, { .68f, .25f, -.68f } }; for (int k = 0; k < 4; k++) ear(&fdn.ear[k], V(dot(RD[k], lr), dot(RD[k], lu), dot(RD[k], lf)), room[k], world);
        LeaveCriticalSection(&cs);
        // firing a gun next to your own head: everything goes dull and a whine sits on top
        float target = deafT; for (int i = 0; i < N; i++) {
            deaf += (target - deaf) * (target > deaf ? 0.02f : 0.00004f); float k = 1; if (deaf > 0.002f) { float fc = 18000 * powf(1 - deaf * 0.95f, 2.2f) + 350; k = 1 - expf(-2 * PI * fc / RATE); } float gl = (1 - 0.6f * deaf) * earGain;
            mlpL += (world[i * 2] - mlpL) * k; mlpR += (world[i * 2 + 1] - mlpR) * k; tinPh += 5800.0f / RATE; if (tinPh > 1) tinPh -= 1; float tin = sinf(2 * PI * tinPh) * 0.035f * deaf * deaf;
            o[i * 2] = mlpL * gl + tin + ui[i * 2]; o[i * 2 + 1] = mlpR * gl + tin * 0.9f + ui[i * 2 + 1];
        }
        deafT = deafT * 0.985f;
    }

    void init(float vol, bool dev_ = true) {
        ok = false; offline = !dev_; volume = vol; quit = false; nextId = 1; ar = 0; D = 0; lp_ = V(0, 1.6f, 0); lr = V(1, 0, 0); lu = V(0, 1, 0); lf = V(0, 0, -1); deaf = deafT = 0; mlpL = mlpR = tinPh = 0; voices = (Voice*)calloc(MAXV, sizeof(Voice)); for (int& l : lastVar) l = -1;
        if (!load()) fatal("the recordings are missing from this exe"); InitializeCriticalSection(&cs); synth(); setRoom(1.0f, 1.0f);
        {   // measured ears have their own overall gain: make a sound straight ahead come out as loud as it went in
            static nhSource s; memset(&s, 0, sizeof s); double in = 0, out = 0; float x[N], y[N * 2]; for (int b = 0; b < 20; b++) { memset(y, 0, sizeof y); for (float& q : x) { q = n(); in += q * q; } ear(&s, V(0, 0, 1), x, y); for (float q : y) out += q * q * 0.5; } earGain = (float)sqrt(in / tmax(out, 1e-9)); }
        LOG("audio: ears run on %s, gain %.2f", nh_instruction_set(), earGain); if (!dev_) return;
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on, %d Hz, %d-sample blocks", RATE, N);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    bool live() const { return ok || offline; }

    static float pole(float fc) { return 1 - expf(-2 * PI * tmin(fc, 20000.0f) / RATE); }
    // First bounces from src to the listener. out[0] floor, [1] ceiling, [2..5] walls towards +x -x +z -z. dir is world space
    // (towards the image), delay holds the image's distance, lp the corner frequency in Hz. gain 0 = no such bounce.
    void bounces(vec3 src, vec3 lis, Path* out) const {
        for (int k = 0; k < NR; k++) { out[k].gain = 0; out[k].delay = 0; out[k].dir = V(0, 1, 0); out[k].lp = 5000; } if (!ar || ar->wallAt(src.x, src.z) || ar->wallAt(lis.x, lis.z)) return;
        auto add = [&](int k, vec3 img, float refl, float fc) { float d = len(img - lis); if (out[k].gain > 0 && out[k].delay <= d) return; out[k].dir = img - lis; out[k].delay = d; out[k].gain = refl; out[k].lp = fc; };
        if (ar->sees(src, lis)) { float t = lis.y / tmax(lis.y + src.y, 1e-3f); int m = ar->matAt(mix(lis, src, t)); static const float FR[4] = { .72f, .80f, .85f, .55f }, FF[4] = { 6500, 9500, 9000, 4500 }; add(0, V(src.x, -src.y, src.z), FR[m], FF[m]); add(1, V(src.x, 2 * CEIL - src.y, src.z), .7f, 6000); }
        auto lands = [&](vec3 o, vec3 h) { vec3 d = h - o; float l = len2d(d), over = (l + 0.05f) / tmax(l, 1e-3f), t = ar->trace2(o.x, o.z, o.x + d.x * over, o.z + d.z * over) * (l + 0.05f); return fabsf(t - l) < 0.03f; };   // the straight line there stops at the bounce, not on a corner before it
        static const float DX[4] = { 1, -1, 0, 0 }, DZ[4] = { 0, 0, 1, -1 };
        for (int w = 0; w < 2; w++) for (int k = 0; k < 4; k++) {   // walls straight out from the source, and straight out from the listener
            vec3 o = w ? lis : src; float t = ar->trace2(o.x, o.z, o.x + DX[k] * ARENA, o.z + DZ[k] * ARENA); if (t >= 1) continue; bool ax = k < 2; float sg = ax ? DX[k] : DZ[k], c = (ax ? o.x : o.z) + sg * t * ARENA, s1 = (c - (ax ? src.x : src.z)) * sg, s2 = (c - (ax ? lis.x : lis.z)) * sg;
            if (s1 <= 0.01f || s2 <= 0.01f) continue; vec3 img = src; if (ax) img.x = 2 * c - src.x; else img.z = 2 * c - src.z; vec3 hit = mix(lis, img, s2 / (s1 + s2)), be = hit; if (ax) be.x = c + sg * 0.1f; else be.z = c + sg * 0.1f;
            if (ar->wallAt(be.x, be.z) && lands(lis, hit) && lands(src, hit)) add(2 + k, img, .72f, 5500); }
    }
    // Where a voice and its bounces should be right now. Called with the lock held. Returns how far the sound has to come.
    float params(Voice& v) {
        vec3 rel, via; float dist, occl = 0;
        if (v.headRel) { rel = v.at; dist = len(rel); via = lp_ + lr * rel.x + lu * rel.y + lf * rel.z; via.y = clampf(via.y, 0.02f, CEIL - 0.02f); }
        else { via = v.at; dist = len(v.at - lp_); if (ar && D) { Prop p = ar->propagate(lp_, D, v.at); via = p.via; dist = p.dist; occl = p.occl; } vec3 d = via - lp_; rel = V(dot(d, lr), dot(d, lu), dot(d, lf)); }
        float cap = v.fcMax > 0 ? v.fcMax : 20000, open = 1 - 0.55f * occl, fc = tmin(cap, 18000.0f / (1 + dist * 0.01f) * powf(0.05f, occl)); Path& d = v.path[0].tg; d.dir = len(rel) > 1e-3f ? rel : V(0, 0, 1); d.gain = v.loud / tmax(dist, 0.6f) * open; d.delay = 0; d.lp = pole(fc);
        Path b[NR]; bounces(via, lp_, b); float leg = len(via - lp_), extra = v.headRel ? 0 : tmax(0.0f, dist - leg);
        for (int k = 0; k < NR; k++) { Path& t = v.path[1 + k].tg; float late = (b[k].delay - leg) / 343.0f * RATE; if (b[k].gain <= 0 || late < 0 || late > RING - N * 2 - 4 || v.loud < 0.002f) { t.gain = 0; continue; } vec3 w = b[k].dir; t.dir = V(dot(w, lr), dot(w, lu), dot(w, lf)); t.delay = late; t.gain = v.loud * b[k].gain / tmax(b[k].delay + extra, 0.6f) * open; t.lp = pole(tmin(fc, b[k].lp)); }
        v.sendTg = v.loud / (1 + dist * 0.04f); v.sendLp = pole(tmin(cap, 9000.0f)); return dist;
    }
    // var < 0 picks a take at random, never the same one twice running. fcMax dulls the sound itself (a soft step has no click).
    u32 play(int s, vec3 at, float loud, bool headRel = false, float rate = 1, bool loop = false, bool flat = false, bool travel = true, int var = -1, float fcMax = 0) {
        if (!live() || loud < 1e-4f) return 0; EnterCriticalSection(&cs); int nv = (int)snd[s].size(); if (var < 0) { var = nv > 1 ? (int)(rnd32(r) % nv) : 0; if (var == lastVar[s]) var = (var + 1) % nv; } var %= nv; lastVar[s] = var;
        int q = -1; for (int i = 0; i < MAXV && q < 0; i++) if (!voices[i].used) q = i;
        if (q < 0) { float qg = flat ? 1e9f : loud / tmax(headRel ? len(at) : len(at - lp_), 0.6f); for (int i = 0; i < MAXV; i++) { float g = voices[i].flat || voices[i].loop ? 1e8f : voices[i].path[0].tg.gain; if (g < qg) { qg = g; q = i; } } if (q < 0) { LeaveCriticalSection(&cs); return 0; } }   // full: drop the quietest
        Voice& v = voices[q]; memset(&v, 0, sizeof v); v.snd = s; v.var = var; v.rate = rate; v.loop = loop; v.headRel = headRel; v.flat = flat; v.at = at; v.loud = loud; v.fcMax = fcMax; v.fresh = true; v.tail = RING;
        if (!flat) { float far_ = params(v); if (travel && !headRel) v.delay = (int)(far_ / 343.0f * RATE); } v.id = nextId++; v.used = true; u32 id = v.id; LeaveCriticalSection(&cs); return id;
    }
    void ui(int s, float g, float rate = 1) { play(s, V(0, 0, 0), g, false, rate, false, true); }
    void stop(u32 id) { EnterCriticalSection(&cs); for (int i = 0; i < MAXV; i++) if (voices[i].used && voices[i].id == id) voices[i].used = false; LeaveCriticalSection(&cs); }
    void stopAll() { EnterCriticalSection(&cs); for (int i = 0; i < MAXV; i++) voices[i].used = false; fdnClear(); deafT = 0; LeaveCriticalSection(&cs); }
    // The listener moved: re-place every voice. D is the walking-distance field from the listener's cell.
    void listen(vec3 pos, float yaw, float pitch, const Arena* a, const float* d) {
        EnterCriticalSection(&cs); lp_ = pos; lf = dirFrom(yaw, pitch); lr = rightOf(yaw); lu = cross(lr, lf); ar = a; D = d; for (int i = 0; i < MAXV; i++) if (voices[i].used && !voices[i].flat) params(voices[i]); LeaveCriticalSection(&cs);
    }
    void deafen(float amount) { if (amount > deafT) deafT = amount; }
};
