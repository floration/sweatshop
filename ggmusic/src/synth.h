// synth.h - the song model, the sequencer and every instrument, all synthesised live (no samples).
// Beads never hold absolute notes: a bead's value is a step up the current chord (root, third, fifth, seventh, octave...),
// so every ring follows the "path" (chord progression) and nothing can sound wrong. Drums use the value as how hard they hit.
// A song has four "moments" (A-D): separate bead layouts for the same rings. With CHAIN on, the player moves to the next
// moment that has beads each time the path comes back round.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum { I_KICK, I_CLAP, I_HAT, I_BASS, I_KEYS, I_BELL, I_PAD, I_PLUCK, I_VOX, I_SHAKER, I_COUNT };
static const char* INAME[I_COUNT] = { "KICK", "CLAP", "HAT", "BASS", "KEYS", "BELL", "PAD", "PLUCK", "VOX", "SHAKER" };
static inline bool isDrum(int i) { return i <= I_HAT || i == I_SHAKER; }
static const int MAXTR = 6, STEPS = 16, MOMENTS = 4;
static const u32 SONG_MAGIC = 0x334D4747u;

struct Track { int inst, muted; float vol, tone, loose; u8 on[MOMENTS][STEPS], val[MOMENTS][STEPS]; int lastVal, paint; };
struct Song { u32 magic; int ntr; Track tr[MAXTR]; int bpm, key, path; float swing, warm, space, master, dust; int moment, chain; };

static bool momentUsed(const Song& s, int m) { for (int i = 0; i < s.ntr; i++) for (int k = 0; k < STEPS; k++) if (s.tr[i].on[m][k]) return true; return false; }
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
    int live, inst, wait; float f, vel, pan, tone, t, gate, rs, ds, gl, gr; float ph0, ph1, ph2, a, b, c, d, e, f2, g, h; int ksLen, ksIdx; float ks[1024];
};

struct PreviewEv { int inst, val; float vol, tone; };

struct Engine {
    enum { RATE = 44100, NV = 72, DLMAX = 88200, WOW = 2048 };
    struct Comb { float buf[1700]; int len, i; float f; };
    struct AP { float buf[600]; int len, i; };
    Song song; int playing, step, bar, posStep, posBar, stopAtBar, moment, posMoment; double cnt, curDur;
    Voice v[NV]; u32 rs; float duck, lpL1, lpL2, lpR1, lpR2, dlp;
    float dL[DLMAX], dR[DLMAX]; int dw;
    Comb cL[8], cR[8]; AP aL[4], aR[4];
    float wL[WOW], wR[WOW]; int ww; double wowPh, flutPh; float crackle, crackLp, hissLp;

    void init() {
        static const int CL[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, AL[4] = { 556, 441, 341, 225 };
        for (int i = 0; i < 8; i++) { cL[i].len = CL[i]; cR[i].len = CL[i] + 23; }
        for (int i = 0; i < 4; i++) { aL[i].len = AL[i]; aR[i].len = AL[i] + 23; }
        rs = 0x1234567u; stopAtBar = -1; curDur = 1;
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

    int gapSteps(const Track& T, int m, int s) { for (int k = 1; k <= STEPS; k++) if (T.on[m][(s + k) % STEPS]) return k; return STEPS; }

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
            noteOn(inst, 60, vol * (0.3f + 0.2f * clampf((float)val, 1, 4)), pan, T.tone, 0, wait); return;
        }
        int g = gapSteps(T, m, s);
        if (inst == I_PAD || inst == I_VOX) {
            float gate = tmin(g, 16) * sec * 0.98f; int n = inst == I_VOX ? 3 : 4;
            for (int k = 0; k < n; k++) {
                if (k == 3 && !PATHS[song.path].sev) continue;
                noteOn(inst, (float)noteFor(song, inst, b, val + k), vol * (inst == I_VOX ? 0.26f : 0.28f), pan + (k - 1.5f) * 0.3f, T.tone, gate, wait + k * (inst == I_VOX ? 900 : 0));
            }
            return;
        }
        int cap = inst == I_BASS ? 4 : inst == I_KEYS ? 4 : inst == I_PLUCK ? 3 : 6;
        float gate = tmin(g, cap) * sec * 0.9f;
        noteOn(inst, (float)noteFor(song, inst, b, val), vol * 0.8f, pan, T.tone, gate, wait);
    }

    void advanceMoment() {
        for (int k = 1; k <= MOMENTS; k++) { int m = (moment + k) % MOMENTS; if (momentUsed(song, m)) { moment = m; return; } }
    }
    void doStep(int s) {
        if (stopAtBar >= 0 && bar >= stopAtBar) { playing = 0; return; }
        if (s == 0 && bar > 0 && (bar & 3) == 0 && song.chain) advanceMoment();
        posStep = s; posBar = bar; posMoment = moment;
        for (int i = 0; i < song.ntr && i < MAXTR; i++) { const Track& T = song.tr[i]; if (T.muted || !T.on[moment][s]) continue; playTrack(T, i, moment, s, bar, 1, true); }
    }

    void preview(const PreviewEv& e) {
        Track T; memset(&T, 0, sizeof T); T.inst = e.inst; T.vol = e.vol; T.tone = e.tone; T.on[0][0] = 1; T.val[0][0] = (u8)e.val; T.on[0][2] = 1;
        if (e.inst == I_PAD || e.inst == I_VOX) T.on[0][2] = 0, T.on[0][6] = 1;
        playTrack(T, 1, 0, 0, playing ? posBar : 0, 0.8f, false);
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
        float warm = clampf(song.warm, 0, 1), space = clampf(song.space, 0, 1), dust = clampf(song.dust, 0, 1);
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

// The live output: a waveOut stream fed from a thread. The UI hands over a copy of the song every frame.
struct Audio {
    static const int FR = 512, NB = 4;
    Engine* e; CRITICAL_SECTION cs; HWAVEOUT wo; WAVEHDR hdr[NB]; short buf[NB][FR * 2]; float tmp[FR * 2]; HANDLE ev, th; volatile bool quit; bool ok;
    Song pend; int wantPlay, wantMoment; PreviewEv q[32]; int nq;
    float pubPos; int pubBar, pubPlaying, pubMoment; LARGE_INTEGER pubStamp, freq; double pubStepSec; int next;
    float scope[FR]; float level;

    void start(const Song& s) {
        InitializeCriticalSection(&cs); e = new Engine(); e->init(); e->song = s; e->moment = s.moment; pend = s; wantPlay = -1; wantMoment = -1; nq = 0; quit = false; ok = false; next = 0;
        pubPos = 0; pubBar = 0; pubPlaying = 0; pubMoment = s.moment; pubStepSec = 0.1; level = 0; memset(scope, 0, sizeof scope);
        QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&pubStamp);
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
        if (wantMoment >= 0) { e->moment = e->posMoment = wantMoment; wantMoment = -1; }
        if (wantPlay == 1 && !e->playing) e->start(); else if (wantPlay == 0) e->playing = 0;
        wantPlay = -1; ln = nq; memcpy(lq, q, sizeof(PreviewEv) * nq); nq = 0;
        LeaveCriticalSection(&cs);
        for (int k = 0; k < ln; k++) e->preview(lq[k]);
        e->render(tmp, FR);
        float sum = 0;
        for (int k = 0; k < FR * 2; k++) { buf[i][k] = (short)(clampf(tmp[k], -1, 1) * 32000); }
        EnterCriticalSection(&cs);
        for (int k = 0; k < FR; k++) { scope[k] = (tmp[k * 2] + tmp[k * 2 + 1]) * 0.5f; sum += scope[k] * scope[k]; }
        level = sqrtf(sum / FR);
        pubPos = e->playPos(); pubBar = e->posBar; pubPlaying = e->playing; pubMoment = e->playing ? e->posMoment : e->moment; pubStepSec = e->curDur / Engine::RATE; QueryPerformanceCounter(&pubStamp);
        LeaveCriticalSection(&cs);
        hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(wo, &hdr[i], sizeof hdr[i]);
    }
    void setSong(const Song& s) { if (!ok) return; EnterCriticalSection(&cs); pend = s; LeaveCriticalSection(&cs); }
    void setPlay(bool p) { if (!ok) return; EnterCriticalSection(&cs); wantPlay = p ? 1 : 0; LeaveCriticalSection(&cs); }
    void setMoment(int m) { if (!ok) return; EnterCriticalSection(&cs); wantMoment = m; pubMoment = m; LeaveCriticalSection(&cs); }
    void preview(int inst, int val, float vol, float tone) {
        if (!ok) return; EnterCriticalSection(&cs); if (nq < 32) { PreviewEv& p = q[nq++]; p.inst = inst; p.val = val; p.vol = vol; p.tone = tone; } LeaveCriticalSection(&cs);
    }
    void readScope(float* out, int n, float& lv) {
        if (!ok) { memset(out, 0, n * sizeof(float)); lv = 0; return; }
        EnterCriticalSection(&cs); for (int k = 0; k < n; k++) out[k] = scope[k * FR / n]; lv = level; LeaveCriticalSection(&cs);
    }
    // where the playhead is as heard: extrapolated from the last buffer and pushed back by the output latency
    void where(float& pos, int& bar, bool& playing, int& moment) {
        if (!ok) { pos = 0; bar = 0; playing = false; moment = 0; return; }
        EnterCriticalSection(&cs); float p = pubPos; int b = pubBar; playing = pubPlaying != 0; moment = pubMoment; LARGE_INTEGER st = pubStamp; double ss = pubStepSec; LeaveCriticalSection(&cs);
        LARGE_INTEGER now; QueryPerformanceCounter(&now); double el = (double)(now.QuadPart - st.QuadPart) / freq.QuadPart;
        double lat = (double)(NB * FR) / Engine::RATE;
        double fp = p + tmin(el, 0.05) / tmax(ss, 1e-3) - lat / tmax(ss, 1e-3);
        while (fp < 0) { fp += STEPS; b--; } while (fp >= STEPS) { fp -= STEPS; b++; }
        pos = (float)fp; bar = b < 0 ? 0 : b;
    }
    void stop() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(wo); for (int i = 0; i < NB; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo); }
};

// A bounce runs on its own thread so the show can play while it works. It's slowed down to last a few seconds
// (the song plays "fast forward" on the stage) and reports where it's got to.
struct BounceJob {
    Song song; char path[MAX_PATH]; HANDLE th; volatile LONG done, ok; volatile float progress, head, ff; volatile int bar, moment, playing; double minSec, songSec;
};
static int bounceBars(const Song& s) { return (s.chain && momentsUsed(s) > 1) ? 4 * momentsUsed(s) : 8; }

// Renders the song to a 16-bit stereo WAV: with CHAIN on, one trip round the path for every moment that has beads,
// otherwise two trips of the current moment. Plus the echo tail.
static bool bounceWav(const Song& s, const char* path, BounceJob* j = 0) {
    Engine* e = new Engine(); e->init(); e->song = s;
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
    FILE* f = fopen(path, "wb"); if (!f) return false;
    u32 data = (u32)(pcm.size() * 2), riff = 36 + data, sr = Engine::RATE, br = Engine::RATE * 4, fmtLen = 16; u16 pcmTag = 1, ch = 2, ba = 4, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmtLen, 4, 1, f); fwrite(&pcmTag, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    fwrite(pcm.data(), 2, pcm.size(), f); fclose(f); return true;
}
static DWORD WINAPI bounceThread(LPVOID p) { BounceJob* j = (BounceJob*)p; j->ok = bounceWav(j->song, j->path, j) ? 1 : 0; j->done = 1; return 0; }
static void startBounce(BounceJob* j, const Song& s, const char* path) {
    j->song = s; snprintf(j->path, MAX_PATH, "%s", path); j->done = 0; j->ok = 0; j->progress = 0; j->head = 0; j->bar = 0; j->playing = 1; j->moment = s.moment;
    j->songSec = bounceBars(s) * STEPS * 60.0 / tmax(s.bpm, 30) / 4.0;
    j->minSec = clampf((float)(j->songSec / 6.0), 3.5f, 7.0f); j->ff = (float)(j->songSec / j->minSec);
    j->th = CreateThread(0, 0, bounceThread, j, 0, 0);
}
