// synth.h - the song model, the sequencer and every instrument, all synthesised live (no samples).
// Beads never hold absolute notes: a bead's value is a step up the current chord (root, third, fifth, seventh, octave...),
// so every ring follows the "path" (chord progression) and nothing can sound wrong. Drums use the value as how hard they hit.
// A song has four "moments" (A-D): separate bead layouts for the same rings. With CHAIN on, the player moves to the next
// moment that has beads each time the path comes back round.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <xmmintrin.h>
#ifdef _MSC_VER
#pragma comment(lib, "ole32.lib")
#endif

enum { I_KICK, I_CLAP, I_HAT, I_BASS, I_KEYS, I_BELL, I_PAD, I_PLUCK, I_VOX, I_SHAKER, I_COUNT };
static const char* INAME[I_COUNT] = { "KICK", "CLAP", "HAT", "BASS", "KEYS", "BELL", "PAD", "PLUCK", "VOX", "SHAKER" };
static inline bool isDrum(int i) { return i <= I_HAT || i == I_SHAKER; }
static const int MAXTR = 6, STEPS = 16, MOMENTS = 4, SKY = 64, NPATH = 7;
static const u32 SONG_MAGIC = 0x344D4747u;

// len: how many steps the ring has (16 is one bar; 12, 7, 5... make it drift against the others for polyrhythms).
// Beads past len are kept (they come back if the ring grows again) but never play.
struct Track { int inst, muted; float vol, tone, loose; u8 on[MOMENTS][STEPS], val[MOMENTS][STEPS]; int lastVal, paint, len; };
// grow: the song slowly reshapes itself while it plays. mine*: the hand-made seventh path. sky*: a recorded loop of the
// sky ball (one value per step, one trip round the path) that plays back when skyOn is set.
struct Song {
    u32 magic; int ntr; Track tr[MAXTR]; int bpm, key, path; float swing, warm, space, master, dust; int moment, chain;
    int grow, mine[4], mineScale, mineSev, skyOn; float skyW[SKY], skyS[SKY];
};
static const int RING_LENS[8] = { 16, 12, 8, 6, 15, 7, 5, 3 };
static inline int trackLen(const Track& T) { return T.len >= 2 && T.len <= STEPS ? T.len : STEPS; }

static bool momentUsed(const Song& s, int m) { for (int i = 0; i < s.ntr; i++) for (int k = 0; k < trackLen(s.tr[i]); k++) if (s.tr[i].on[m][k]) return true; return false; }
static int momentsUsed(const Song& s) { int n = 0; for (int m = 0; m < MOMENTS; m++) n += momentUsed(s, m); return n; }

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
static const char* SCALENAME[4] = { "SUNNY", "MOODY", "SOFT", "FLOAT" };
static PathDef pathOf(const Song& s) {
    if (s.path < 6) return PATHS[s.path < 0 ? 0 : s.path];
    PathDef p = { "MINE", s.mineScale & 3, { s.mine[0] % 7, s.mine[1] % 7, s.mine[2] % 7, s.mine[3] % 7 }, s.mineSev != 0 }; return p;
}
static const int OFFS[12] = { 0, 2, 4, 6, 7, 9, 11, 13, 14, 16, 18, 20 };
static const int IBASE[I_COUNT] = { 0, 0, 0, 36, 60, 72, 48, 60, 60, 0 };
static const float REVSEND[I_COUNT] = { 0.06f, 0.5f, 0.22f, 0.04f, 0.55f, 0.85f, 0.9f, 0.6f, 0.8f, 0.3f };
static const float DLYSEND[I_COUNT] = { 0.0f, 0.12f, 0.08f, 0.0f, 0.22f, 0.45f, 0.1f, 0.4f, 0.3f, 0.1f };
static const float IPAN[I_COUNT] = { 0.0f, 0.08f, 0.3f, 0.0f, -0.25f, 0.3f, 0.0f, -0.35f, 0.2f, -0.3f };
static const char* NOTENAME[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

static int scaleNote(int scale, int deg) { int o = deg >= 0 ? deg / 7 : -((-deg + 6) / 7); int d = deg - o * 7; return SCALES[scale][d] + 12 * o; }
static int keyShift(int key) { return key >= 6 ? key - 12 : key; }
static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
static int noteFor(const Song& s, int inst, int bar, int val) {
    const PathDef P = pathOf(s); int rd = P.roots[bar & 3];
    return IBASE[inst] + keyShift(s.key) + scaleNote(P.scale, rd + OFFS[val < 0 ? 0 : val > 11 ? 11 : val]);
}
static std::string chordName(const Song& s, int bar) {
    const PathDef P = pathOf(s); int rd = P.roots[bar & 3], sc = P.scale;
    int r = scaleNote(sc, rd), th = scaleNote(sc, rd + 2) - r, fi = scaleNote(sc, rd + 4) - r, se = scaleNote(sc, rd + 6) - r;
    std::string n = NOTENAME[((r + s.key) % 12 + 12) % 12];
    bool minor = th == 3, dim = fi == 6;
    if (dim) n += "DIM"; else if (minor) n += "m";
    if (P.sev && !dim) n += se == 11 ? "MAJ7" : "7";
    return n;
}

struct Voice {
    int live, inst, wait; float f, vel, pan, tone, t, gate, rs, ds, gl, gr; float ph0, ph1, ph2, a, b, c, d, e, f2, g, h; int ksLen, ksIdx; float ks[1024];
};

struct PreviewEv { int inst, val; float vol, tone; };
// every note the sequencer plays, for the MIDI file a bounce writes next to the WAV
struct MidiNote { double at, len; int track, inst, note, vel; };
static const int GM_DRUM[I_COUNT] = { 36, 39, 42, 0, 0, 0, 0, 0, 0, 70 };
static const int GM_PROG[I_COUNT] = { 0, 0, 0, 38, 4, 14, 89, 46, 52, 0 };

// the sky loop at a point in the song (step counted from the start, with a fraction)
static void skyAt(const Song& s, double step, float& warm, float& space) {
    if (step < 0) step = 0; double w = fmod(step, (double)SKY); int a = (int)w, b = (a + 1) % SKY; float f = (float)(w - a);
    warm = lerpf(s.skyW[a], s.skyW[b], f); space = lerpf(s.skyS[a], s.skyS[b], f);
}

struct Engine {
    enum { RATE = 44100, NV = 72, DLMAX = 88200, WOW = 2048 };
    struct Comb { float buf[1700]; int len, i; float f; };
    struct AP { float buf[600]; int len, i; };
    Song song; int playing, step, bar, posStep, posBar, stopAtBar, moment, posMoment; double cnt, curDur, clock; std::vector<MidiNote>* log;
    Voice v[NV]; u32 rs; float duck, lpL1, lpL2, lpR1, lpR2, dlp;
    float dL[DLMAX], dR[DLMAX]; int dw;
    Comb cL[8], cR[8]; AP aL[4], aR[4];
    float wL[WOW], wR[WOW]; int ww; double wowPh, flutPh; float crackle, crackLp, hissLp;

    void init() {
        static const int CL[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, AL[4] = { 556, 441, 341, 225 };
        for (int i = 0; i < 8; i++) { cL[i].len = CL[i]; cR[i].len = CL[i] + 23; }
        for (int i = 0; i < 4; i++) { aL[i].len = AL[i]; aR[i].len = AL[i] + 23; }
        rs = 0x1234567u; stopAtBar = -1; curDur = 1; clock = 0; log = 0;
    }
    float noise() { return rnd01(rs) * 2 - 1; }
    float rnd() { return rnd01(rs); }
    double baseStep() const { return RATE * 60.0 / tmax(song.bpm, 30) / 4.0; }
    void start() { playing = 1; step = 0; bar = 0; cnt = 0; posStep = 0; posBar = 0; posMoment = moment; }

    void noteOn(int inst, float midi, float vel, float pan, float tone, float gate, int wait = 0) {
        int k = -1; float oldest = -1;
        for (int i = 0; i < NV; i++) { if (!v[i].live) { k = i; break; } if (v[i].t > oldest) { oldest = v[i].t; k = i; } }
        Voice& o = v[k]; memset(&o, 0, offsetof(Voice, ks));
        o.live = 1; o.inst = inst; o.wait = wait; o.f = mtof(midi); o.vel = vel; o.pan = clampf(pan, -1, 1); o.tone = tone; o.gate = gate;
        o.rs = REVSEND[inst]; o.ds = DLYSEND[inst]; o.gl = sqrtf(0.5f * (1 - o.pan)); o.gr = sqrtf(0.5f * (1 + o.pan));
        if (inst == I_PLUCK) {
            o.ksLen = (int)clampf(RATE / o.f - 0.5f, 2, 1023); float p = 0, k2 = 0.2f + 0.75f * tone;
            for (int i = 0; i < o.ksLen; i++) { p += (noise() - p) * k2; o.ks[i] = p; }
        }
    }

    int gapSteps(const Track& T, int m, int s) { int L = trackLen(T); for (int k = 1; k <= L; k++) if (T.on[m][(s + k) % L]) return k; return L; }
    void emit(int idx, int inst, int note, float vel, float gateSec, int wait) {
        if (!log || idx < 0) return; MidiNote n; n.at = clock + wait; n.len = tmax(gateSec, 0.06f) * RATE; n.track = idx; n.inst = inst; n.note = note;
        n.vel = (int)clampf(vel * 127, 1, 127); log->push_back(n);
    }

    // loose > 0 lets the player wander: skip the odd bead, slip a note to a neighbouring chord tone, push timing and velocity
    void playTrack(const Track& T, int idx, int m, int s, int b, float extraVol, bool loose) {
        float sec = (float)(baseStep() / RATE); float vol = T.vol * extraVol; int inst = T.inst, val = T.val[m][s];
        float pan = IPAN[inst] + ((idx % 3) - 1) * 0.06f; int wait = 0; float L = loose ? clampf(T.loose, 0, 1) : 0;
        if (L > 0) {
            bool anchor = isDrum(inst) && s % 4 == 0 && val >= 3;
            if (!anchor && rnd() < L * 0.3f) return;
            vol *= 1 - L * 0.45f * rnd();
            wait = (int)(rnd() * L * 0.018f * RATE);
            if (!isDrum(inst) && inst != I_PAD && rnd() < L * 0.35f) { float r = rnd(); val = r < 0.4f ? val + 1 : r < 0.8f ? val - 1 : val + 4; if (val < 0) val = 0; if (val > 9) val = 9; }
        }
        if (isDrum(inst)) {
            if (inst == I_KICK) duck = 1;
            float v = vol * (0.3f + 0.2f * clampf((float)val, 1, 4)); emit(idx, inst, GM_DRUM[inst], v / 1.1f, 0.1f, wait);
            noteOn(inst, 60, v, pan, T.tone, 0, wait); return;
        }
        int g = gapSteps(T, m, s);
        if (inst == I_PAD || inst == I_VOX) {
            float gate = tmin(g, 16) * sec * 0.98f; int n = inst == I_VOX ? 3 : 4;
            for (int k = 0; k < n; k++) {
                if (k == 3 && !pathOf(song).sev) continue;
                emit(idx, inst, noteFor(song, inst, b, val + k), vol * 0.8f, gate, wait + k * (inst == I_VOX ? 900 : 0));
                noteOn(inst, (float)noteFor(song, inst, b, val + k), vol * (inst == I_VOX ? 0.26f : 0.28f), pan + (k - 1.5f) * 0.3f, T.tone, gate, wait + k * (inst == I_VOX ? 900 : 0));
            }
            return;
        }
        int cap = inst == I_BASS ? 4 : inst == I_KEYS ? 4 : inst == I_PLUCK ? 3 : 6;
        float gate = tmin(g, cap) * sec * 0.9f;
        emit(idx, inst, noteFor(song, inst, b, val), vol * 0.9f, gate, wait);
        noteOn(inst, (float)noteFor(song, inst, b, val), vol * 0.8f, pan, T.tone, gate, wait);
    }

    void advanceMoment() {
        for (int k = 1; k <= MOMENTS; k++) { int m = (moment + k) % MOMENTS; if (momentUsed(song, m)) { moment = m; return; } }
    }
    void doStep(int s) {
        if (stopAtBar >= 0 && bar >= stopAtBar) { playing = 0; return; }
        if (s == 0 && bar > 0 && (bar & 3) == 0 && song.chain) advanceMoment();
        posStep = s; posBar = bar; posMoment = moment;
        // every ring counts its own steps: a 7-step ring comes round again after 7, drifting against the 16s
        long long tick = (long long)bar * STEPS + s;
        for (int i = 0; i < song.ntr && i < MAXTR; i++) {
            const Track& T = song.tr[i]; int ts = (int)(tick % trackLen(T));
            if (T.muted || !T.on[moment][ts]) continue; playTrack(T, i, moment, ts, bar, 1, true);
        }
    }

    void preview(const PreviewEv& e) {
        Track T; memset(&T, 0, sizeof T); T.len = STEPS; T.inst = e.inst; T.vol = e.vol; T.tone = e.tone; T.on[0][0] = 1; T.val[0][0] = (u8)e.val; T.on[0][2] = 1;
        if (e.inst == I_PAD || e.inst == I_VOX) T.on[0][2] = 0, T.on[0][6] = 1;
        std::vector<MidiNote>* keep = log; log = 0; playTrack(T, 1, 0, 0, playing ? posBar : 0, 0.8f, false); log = keep;
    }

    static float reso(float& y, float& yv, float x, float F) { float w = 2 * PI * F / RATE, q = 0.07f; yv += (x - y) * w * w - yv * q * 2 * w; y += yv; return y; }

    float runVoice(Voice& o) {
        if (o.wait > 0) { o.wait--; return 0; }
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
        case I_SHAKER: {
            float x = noise(); o.a += (x - o.a) * 0.55f; float hp = x - o.a; o.b += (hp - o.b) * 0.5f;
            float env = tmin(1.0f, t * 90) * expf(-t * (42 - 26 * o.tone));
            s = o.b * env * 0.75f; if (t > 0.7f) o.live = 0; } break;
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
        case I_VOX: {
            // a breathy choir voice: a buzzy source through three moving formants, "oo" when dark, "ah" when bright
            float vib = 1 + 0.007f * sinf(2 * PI * 5.2f * t) * tmin(1.0f, t * 1.5f);
            o.ph0 += o.f * vib * dt; o.ph0 -= floorf(o.ph0);
            float src = (2 * o.ph0 - 1) * 0.7f + noise() * 0.12f;
            float k = clampf(o.tone + 0.15f * sinf(t * 0.7f), 0, 1);
            float F1 = lerpf(320, 760, k), F2 = lerpf(800, 1150, k), F3 = lerpf(2300, 2600, k);
            float y = reso(o.a, o.b, src, F1) * 0.5f + reso(o.c, o.d, src, F2) * 0.3f + reso(o.e, o.f2, src, F3) * 0.12f;
            float at = tmin(1.0f, t / 0.25f); float env = at * at;
            if (t > o.gate) env *= expf(-(t - o.gate) * 2.5f); if (t > o.gate + 2.5f) o.live = 0;
            s = y * env * 0.35f; } break;
        }
        o.t += dt; return s * o.vel;
    }

    void render(float* out, int n) {
        const float duckK = expf(-7.0f / RATE);
        int dlen = (int)tmin(baseStep() * 3, (double)DLMAX - 1);
        float warm = song.warm, space = song.space, dust = clampf(song.dust, 0, 1);
        if (song.skyOn == 1 && playing) skyAt(song, (double)posBar * STEPS + playPos(), warm, space);
        warm = clampf(warm, 0, 1); space = clampf(space, 0, 1);
        float fc = 500 * powf(36.0f, warm) * (1 - 0.45f * dust); float lg = 1 - expf(-2 * PI * fc / RATE);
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
            clock += 1;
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
            // dust: tape wow and flutter through a short wobbling delay, vinyl crackle and hiss, a little more drive
            wL[ww] = L; wR[ww] = R;
            wowPh += 0.55 / RATE; flutPh += 6.3 / RATE; if (wowPh > 1) wowPh -= 1; if (flutPh > 1) flutPh -= 1;
            float d = 240 + dust * (70 * sinf(2 * PI * (float)wowPh) + 12 * sinf(2 * PI * (float)flutPh));
            float rpos = ww - d; if (rpos < 0) rpos += WOW; int i0 = (int)rpos; float fr = rpos - i0; int i1 = (i0 + 1) % WOW;
            L = wL[i0] + (wL[i1] - wL[i0]) * fr; R = wR[i0] + (wR[i1] - wR[i0]) * fr; if (++ww >= WOW) ww = 0;
            if (dust > 0) {
                if (rnd() < dust * 40.0f / RATE) crackle = (rnd() * 0.8f + 0.2f) * (rnd() < 0.5f ? -1 : 1);
                crackLp += (crackle - crackLp) * 0.6f; crackle *= 0.55f;
                hissLp += (noise() - hissLp) * 0.3f;
                float k = crackLp * dust * 0.35f + hissLp * dust * 0.012f; L += k; R += k;
            }
            float drive = 1 + dust * 1.2f;
            lpL1 += (L - lpL1) * lg; lpL2 += (lpL1 - lpL2) * lg; lpR1 += (R - lpR1) * lg; lpR2 += (lpR1 - lpR2) * lg;
            out[i * 2] = tanhf(lpL2 * master * drive) / sqrtf(drive); out[i * 2 + 1] = tanhf(lpR2 * master * drive) / sqrtf(drive);
        }
    }
    float playPos() const { double f = curDur > 0 ? 1 - cnt / curDur : 0; return posStep + (float)clampf((float)f, 0, 1); }
};

// Turns tiny decaying values (reverb and filter tails fading out) into zero. Without this the CPU slows to a crawl on
// "denormal" floats once the music goes quiet, which can make the sound stutter.
static inline void flushDenormals() { _mm_setcsr(_mm_getcsr() | 0x8040); }

#ifndef AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
#define AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM 0x80000000
#endif
#ifndef AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY
#define AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY 0x08000000
#endif
// the COM ids WASAPI needs, spelled out so nothing extra has to be linked
static const GUID GG_CLSID_MMDeviceEnumerator = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
static const GUID GG_IID_IMMDeviceEnumerator = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
static const GUID GG_IID_IAudioClient = { 0x1CB9AD4C, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } };
static const GUID GG_IID_IAudioRenderClient = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };

// The live output, fed from its own thread. It uses WASAPI (Windows' own low-latency path, about 20-30 ms) and falls
// back to the older waveOut if that won't open. If the device goes away (headphones pulled) it reopens on the new one.
// The UI hands over a copy of the song every frame.
struct Audio {
    static const int FR = 512, NB = 4, CHUNK = 1024;
    Engine* e; CRITICAL_SECTION cs; HANDLE ev, th, ready; volatile bool quit; bool ok; int backend; // 1 WASAPI, 2 waveOut
    // WASAPI
    IMMDeviceEnumerator* en; IMMDevice* dev; IAudioClient* ac; IAudioRenderClient* rc; UINT32 bufFrames; double devLat;
    // waveOut
    HWAVEOUT wo; WAVEHDR hdr[NB]; short buf[NB][FR * 2]; int next;
    float tmp[CHUNK * 2];
    Song pend; int wantPlay, wantMoment; PreviewEv q[32]; int nq;
    float pubPos; int pubBar, pubPlaying, pubMoment; LARGE_INTEGER pubStamp, freq; double pubStepSec, pubLat;
    float scope[FR]; int scopeW; float level;

    void start(const Song& s) {
        InitializeCriticalSection(&cs); e = new Engine(); e->init(); e->song = s; e->moment = s.moment; pend = s; wantPlay = -1; wantMoment = -1; nq = 0; quit = false; ok = false;
        pubPos = 0; pubBar = 0; pubPlaying = 0; pubMoment = s.moment; pubStepSec = 0.1; pubLat = 0.05; level = 0; scopeW = 0; memset(scope, 0, sizeof scope);
        en = 0; dev = 0; ac = 0; rc = 0; wo = 0; backend = 0;
        QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&pubStamp);
        ev = CreateEventA(0, FALSE, FALSE, 0); ready = CreateEventA(0, TRUE, FALSE, 0);
        th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
        WaitForSingleObject(ready, 4000);
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }

    bool openWasapi() {
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_IEEE_FLOAT; f.nChannels = 2; f.nSamplesPerSec = Engine::RATE; f.wBitsPerSample = 32; f.nBlockAlign = 8; f.nAvgBytesPerSec = Engine::RATE * 8;
        if (FAILED(CoCreateInstance(GG_CLSID_MMDeviceEnumerator, 0, CLSCTX_ALL, GG_IID_IMMDeviceEnumerator, (void**)&en))) return false;
        if (FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev))) return false;
        if (FAILED(dev->Activate(GG_IID_IAudioClient, CLSCTX_ALL, 0, (void**)&ac))) return false;
        DWORD fl = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
        if (FAILED(ac->Initialize(AUDCLNT_SHAREMODE_SHARED, fl, 200000, 0, &f, 0))) return false; // ask for a 20 ms buffer
        if (FAILED(ac->SetEventHandle(ev)) || FAILED(ac->GetBufferSize(&bufFrames)) || FAILED(ac->GetService(GG_IID_IAudioRenderClient, (void**)&rc))) return false;
        REFERENCE_TIME lat = 0; ac->GetStreamLatency(&lat); devLat = lat / 1e7;
        if (!pumpWasapi() || FAILED(ac->Start())) return false;
        backend = 1; return true;
    }
    bool pumpWasapi() {
        UINT32 pad = 0; if (FAILED(ac->GetCurrentPadding(&pad))) return false;
        int avail = (int)bufFrames - (int)pad;
        while (avail > 0) {
            int n = tmin(avail, (int)CHUNK); BYTE* d = 0;
            if (FAILED(rc->GetBuffer(n, &d))) return false;
            produce(tmp, n, (pad + n) / (double)Engine::RATE + devLat);
            memcpy(d, tmp, n * 8);
            if (FAILED(rc->ReleaseBuffer(n, 0))) return false;
            avail -= n; pad += n;
        }
        return true;
    }
    void closeWasapi() {
        if (ac) ac->Stop();
        if (rc) rc->Release(); if (ac) ac->Release(); if (dev) dev->Release(); if (en) en->Release();
        rc = 0; ac = 0; dev = 0; en = 0;
    }
    bool openWaveOut() {
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = Engine::RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = Engine::RATE * 4;
        if (waveOutOpen(&wo, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { wo = 0; return false; }
        next = 0;
        for (int i = 0; i < NB; i++) { memset(&hdr[i], 0, sizeof hdr[i]); hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader(wo, &hdr[i], sizeof hdr[i]); fillWaveOut(i); }
        backend = 2; return true;
    }
    void fillWaveOut(int i) {
        produce(tmp, FR, (double)(NB * FR) / Engine::RATE);
        for (int k = 0; k < FR * 2; k++) buf[i][k] = (short)(clampf(tmp[k], -1, 1) * 32000);
        hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(wo, &hdr[i], sizeof hdr[i]);
    }
    void closeWaveOut() {
        if (!wo) return; waveOutReset(wo); for (int i = 0; i < NB; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo); wo = 0;
    }
    bool open() { if (openWasapi()) return true; closeWasapi(); return openWaveOut(); }
    void close() { closeWasapi(); closeWaveOut(); backend = 0; }

    void run() {
        flushDenormals();
        CoInitializeEx(0, COINIT_MULTITHREADED);
        ok = open(); SetEvent(ready);
        while (!quit) {
            if (!backend) { Sleep(500); if (!quit && open()) ok = true; continue; }
            WaitForSingleObject(ev, 50); if (quit) break;
            bool good = true;
            if (backend == 1) good = pumpWasapi();
            else while (!quit && (hdr[next].dwFlags & WHDR_DONE)) { fillWaveOut(next); next = (next + 1) % NB; }
            if (!good) { close(); Sleep(200); open(); } // the device changed or vanished: start again on whatever is there now
        }
        close(); CoUninitialize();
    }
    // render n frames of float stereo into out; lat is how long until the first of them is heard
    void produce(float* out, int n, double lat) {
        PreviewEv lq[32]; int ln = 0;
        EnterCriticalSection(&cs);
        e->song = pend;
        if (wantMoment >= 0) { e->moment = e->posMoment = wantMoment; wantMoment = -1; }
        if (wantPlay == 1 && !e->playing) e->start(); else if (wantPlay == 0) e->playing = 0;
        wantPlay = -1; ln = nq; memcpy(lq, q, sizeof(PreviewEv) * nq); nq = 0;
        LeaveCriticalSection(&cs);
        for (int k = 0; k < ln; k++) e->preview(lq[k]);
        e->render(out, n);
        float sum = 0;
        for (int k = 0; k < n * 2; k++) out[k] = clampf(out[k], -1, 1);
        EnterCriticalSection(&cs);
        for (int k = 0; k < n; k++) { float m = (out[k * 2] + out[k * 2 + 1]) * 0.5f; scope[scopeW] = m; scopeW = (scopeW + 1) % FR; sum += m * m; }
        level = sqrtf(sum / tmax(n, 1));
        pubPos = e->playPos(); pubBar = e->posBar; pubPlaying = e->playing; pubMoment = e->playing ? e->posMoment : e->moment; pubStepSec = e->curDur / Engine::RATE; pubLat = lat;
        QueryPerformanceCounter(&pubStamp);
        LeaveCriticalSection(&cs);
    }
    void setSong(const Song& s) { if (!ok) return; EnterCriticalSection(&cs); pend = s; LeaveCriticalSection(&cs); }
    void setPlay(bool p) { if (!ok) return; EnterCriticalSection(&cs); wantPlay = p ? 1 : 0; LeaveCriticalSection(&cs); }
    void setMoment(int m) { if (!ok) return; EnterCriticalSection(&cs); wantMoment = m; pubMoment = m; LeaveCriticalSection(&cs); }
    void preview(int inst, int val, float vol, float tone) {
        if (!ok) return; EnterCriticalSection(&cs); if (nq < 32) { PreviewEv& p = q[nq++]; p.inst = inst; p.val = val; p.vol = vol; p.tone = tone; } LeaveCriticalSection(&cs);
    }
    void readScope(float* out, int n, float& lv) {
        if (!ok) { memset(out, 0, n * sizeof(float)); lv = 0; return; }
        EnterCriticalSection(&cs); for (int k = 0; k < n; k++) out[k] = scope[(scopeW + k * FR / n) % FR]; lv = level; LeaveCriticalSection(&cs);
    }
    // where the playhead is as heard: extrapolated from the last buffer and pushed back by the output latency
    void where(float& pos, int& bar, bool& playing, int& moment) {
        if (!ok) { pos = 0; bar = 0; playing = false; moment = 0; return; }
        EnterCriticalSection(&cs); float p = pubPos; int b = pubBar; playing = pubPlaying != 0; moment = pubMoment; LARGE_INTEGER st = pubStamp; double ss = pubStepSec, lat = pubLat; LeaveCriticalSection(&cs);
        LARGE_INTEGER now; QueryPerformanceCounter(&now); double el = (double)(now.QuadPart - st.QuadPart) / freq.QuadPart;
        double fp = p + tmin(el, 0.05) / tmax(ss, 1e-3) - lat / tmax(ss, 1e-3);
        while (fp < 0) { fp += STEPS; b--; } while (fp >= STEPS) { fp -= STEPS; b++; }
        pos = (float)fp; bar = b < 0 ? 0 : b;
    }
    void stop() { if (!th) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 2000); }
};

// A bounce runs on its own thread so the show can play while it works. It's slowed down to last a few seconds
// (the song plays "fast forward" on the stage) and reports where it's got to.
struct BounceJob {
    Song song; char path[MAX_PATH]; HANDLE th; volatile LONG done, ok; volatile float progress, head, ff; volatile int bar, moment, playing; double minSec, songSec;
};
static int bounceBars(const Song& s) { return (s.chain && momentsUsed(s) > 1) ? 4 * momentsUsed(s) : 8; }

// Renders the song to a 16-bit stereo WAV: with CHAIN on, one trip round the path for every moment that has beads,
// otherwise two trips of the current moment. Plus the echo tail.
// A Standard MIDI File of what the bounce played: one track per ring (drums on channel 10 with General MIDI drum notes,
// the rest with a General MIDI sound close to the ring's), so the song can carry on in a proper DAW.
static void midiVar(std::vector<u8>& d, u32 v) { u8 b[5]; int n = 0; b[n++] = v & 0x7F; while (v >>= 7) b[n++] = 0x80 | (v & 0x7F); while (n) d.push_back(b[--n]); }
static void midiMeta(std::vector<u8>& d, u32 dt, u8 type, const void* p, int n) { midiVar(d, dt); d.push_back(0xFF); d.push_back(type); midiVar(d, n); d.insert(d.end(), (const u8*)p, (const u8*)p + n); }
static void midiChunk(FILE* f, const char* id, const std::vector<u8>& d) { u32 n = (u32)d.size(); u8 b[4] = { (u8)(n >> 24), (u8)(n >> 16), (u8)(n >> 8), (u8)n }; fwrite(id, 1, 4, f); fwrite(b, 1, 4, f); fwrite(d.data(), 1, d.size(), f); }
static bool writeMidi(const char* path, const Song& s, const std::vector<MidiNote>& notes) {
    const int PPQ = 480; double spq = Engine::RATE * 60.0 / tmax(s.bpm, 30); // samples per quarter note
    FILE* f = fopen(path, "wb"); if (!f) return false;
    int ntr = s.ntr; u8 hd[6] = { 0, 1, 0, (u8)(ntr + 1), PPQ >> 8, PPQ & 0xFF };
    fwrite("MThd\0\0\0\6", 1, 8, f); fwrite(hd, 1, 6, f);
    std::vector<u8> d; u32 us = (u32)(60000000.0 / tmax(s.bpm, 30)); u8 tempo[3] = { (u8)(us >> 16), (u8)(us >> 8), (u8)us }, ts[4] = { 4, 2, 24, 8 };
    midiMeta(d, 0, 0x03, "ggmusic", 7); midiMeta(d, 0, 0x51, tempo, 3); midiMeta(d, 0, 0x58, ts, 4); midiMeta(d, 0, 0x2F, 0, 0);
    midiChunk(f, "MTrk", d);
    for (int t = 0; t < ntr; t++) {
        int inst = s.tr[t].inst, ch = isDrum(inst) ? 9 : (t < 9 ? t : t + 1);
        struct Ev { u32 at; int on, note, vel; }; std::vector<Ev> ev;
        for (const MidiNote& n : notes) if (n.track == t) {
            u32 a = (u32)(n.at / spq * PPQ + 0.5), b = (u32)((n.at + n.len) / spq * PPQ + 0.5); if (b <= a) b = a + 1;
            Ev x = { a, 1, n.note, n.vel }, y = { b, 0, n.note, 0 }; ev.push_back(x); ev.push_back(y);
        }
        std::stable_sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) { return x.at != y.at ? x.at < y.at : x.on < y.on; });
        d.clear(); midiMeta(d, 0, 0x03, INAME[inst], (int)strlen(INAME[inst]));
        if (!isDrum(inst)) { midiVar(d, 0); d.push_back((u8)(0xC0 | ch)); d.push_back((u8)GM_PROG[inst]); }
        u32 last = 0;
        for (const Ev& x : ev) { midiVar(d, x.at - last); last = x.at; d.push_back((u8)((x.on ? 0x90 : 0x80) | ch)); d.push_back((u8)(x.note & 0x7F)); d.push_back((u8)(x.on ? x.vel : 64)); }
        midiMeta(d, 0, 0x2F, 0, 0); midiChunk(f, "MTrk", d);
    }
    fclose(f); return true;
}

static bool bounceWav(const Song& s, const char* path, BounceJob* j = 0) {
    Engine* e = new Engine(); e->init(); e->song = s; std::vector<MidiNote> notes; e->log = &notes;
    int bars = bounceBars(s);
    if (s.chain && momentsUsed(s) > 1) { e->moment = 0; while (!momentUsed(s, e->moment) && e->moment < MOMENTS - 1) e->moment++; }
    else e->moment = s.moment;
    e->start(); e->stopAtBar = bars;
    double total = bars * STEPS * e->baseStep() + Engine::RATE * 4.0, made = 0;
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    std::vector<short> pcm; float tmp[1024 * 2]; int tail = -1;
    for (int guard = 0; guard < 40000; guard++) {
        e->render(tmp, 1024); made += 1024;
        for (int k = 0; k < 2048; k++) pcm.push_back((short)(clampf(tmp[k], -1, 1) * 32000));
        if (!e->playing && tail < 0) tail = Engine::RATE * 4;
        if (tail >= 0) { tail -= 1024; if (tail <= 0) break; }
        if (j) {
            j->progress = (float)tmin(1.0, made / total); j->head = e->playPos(); j->bar = e->posBar; j->moment = e->posMoment; j->playing = e->playing;
            QueryPerformanceCounter(&t1); double el = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart, want = j->progress * j->minSec;
            if (want > el) Sleep((DWORD)((want - el) * 1000));
        }
    }
    delete e;
    if (j) j->progress = 1;
    { char mp[MAX_PATH]; snprintf(mp, MAX_PATH, "%s", path); char* dot = strrchr(mp, '.'); if (dot) strcpy(dot, ".mid"); writeMidi(mp, s, notes); }
    FILE* f = fopen(path, "wb"); if (!f) return false;
    u32 data = (u32)(pcm.size() * 2), riff = 36 + data, sr = Engine::RATE, br = Engine::RATE * 4, fmtLen = 16; u16 pcmTag = 1, ch = 2, ba = 4, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmtLen, 4, 1, f); fwrite(&pcmTag, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    fwrite(pcm.data(), 2, pcm.size(), f); fclose(f); return true;
}
static DWORD WINAPI bounceThread(LPVOID p) { flushDenormals(); BounceJob* j = (BounceJob*)p; j->ok = bounceWav(j->song, j->path, j) ? 1 : 0; j->done = 1; return 0; }
static void startBounce(BounceJob* j, const Song& s, const char* path) {
    j->song = s; snprintf(j->path, MAX_PATH, "%s", path); j->done = 0; j->ok = 0; j->progress = 0; j->head = 0; j->bar = 0; j->playing = 1; j->moment = s.moment;
    j->songSec = bounceBars(s) * STEPS * 60.0 / tmax(s.bpm, 30) / 4.0;
    j->minSec = clampf((float)(j->songSec / 6.0), 3.5f, 7.0f); j->ff = (float)(j->songSec / j->minSec);
    j->th = CreateThread(0, 0, bounceThread, j, 0, 0);
}
