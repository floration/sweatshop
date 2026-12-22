// engine.h - the clock, the mixer and the WAV export. Voices play into their node's effects (if the node has any), then into
// their circle's effects, then into the song's effects and a limiter.
#pragma once
#include "fx.h"
#include <windows.h>
#include <xmmintrin.h>

struct Cmd { int type, a, b, c; Node nd; };          // PREVIEW a = circle (or -1), b = pattern << 8 | step (or -1), c = instrument
enum { CMD_PLAY, CMD_STOP, CMD_QUEUE, CMD_PREVIEW };

struct Pos { bool playing; int seq, block, rep, queued; double tick, run; };       // tick: in the sequence. run: since the sequence came on, over all its repeats
struct NodeBus { bool on; int circ, key; u32 last; Fx d[NFX]; Filt flt; Chain ch; float L[BL], R[BL]; bool fed; };

// how long a click on the list holds the note: slow sounds need a moment to open up
static float hearFor(int inst) { const Preset& p = PRE[inst]; return is808(inst) ? 0.1f : p.cat <= CAT_BELL ? 0.45f : p.cat == CAT_FIG ? 1.7f : p.kind == K_STRUCK && p.q[8] > 0 ? 1.1f : p.a > 0.1f ? 1.6f : 0.6f; }

struct Engine {
    static const int NV = 112, NB = 48;
    Project P; Voice v[NV]; NodeBus nb[NB]; Chain cc[MAXC + 1], master; float cl[MAXC + 1][BL], cr[MAXC + 1][BL]; bool fed[MAXC + 1]; float level[MAXC + 1], lastNote[MAXC + 1]; Circle aud;
    LowMono lm[MAXC + 1], lmMaster; bool playing, trackMode, stopAtEnd; int seq, block, rep, queued, seqTick, run; double tickLeft, beat; u32 rng, ids, stamp; float limEnv, mg;

    void init() {
        playing = trackMode = stopAtEnd = false; seq = block = rep = seqTick = run = 0; queued = -1; tickLeft = 0; beat = 0; rng = 0x9E3779B9u; ids = stamp = 0; limEnv = 0; mg = 0.8f; memset(lm, 0, sizeof lm); memset(&lmMaster, 0, sizeof lmMaster); blankProject(P);
        for (Voice& o : v) o.live = false; for (NodeBus& b : nb) { b.on = false; b.ch.init(); b.fed = false; } for (int i = 0; i <= MAXC; i++) { cc[i].init(); fed[i] = false; level[i] = 0; lastNote[i] = -1; } master.init(); aud = newCircle(P, 0, 0, 0);
    }
    ~Engine() { for (NodeBus& b : nb) b.ch.release(); for (Chain& c : cc) c.release(); master.release(); }
    float bps() const { return P.bpm / 60; }
    void play(bool track, int s, int blk) { playing = true; trackMode = track && !P.track.empty(); seqTick = run = 0; rep = 0; queued = -1; tickLeft = 0; beat = 0; block = clampi(blk, 0, tmax(0, (int)P.track.size() - 1)); seq = trackMode ? P.track[block].seq : s; }
    void stop() { playing = false; queued = -1; for (Voice& o : v) if (o.live) { if (o.wait > 0) o.live = false; else { o.gate = tmin(o.gate, o.t); if (is808(o.inst)) o.choke = true; } } }

    int nodeBus(int circ, int key, const Node& nd) {
        int best = 0; u32 old = ~0u; for (int i = 0; i < NB; i++) { if (nb[i].on && nb[i].key == key && nb[i].circ == circ) { best = i; goto got; } u32 a = nb[i].on ? nb[i].last : 0; if (a < old) { old = a; best = i; } }
        { NodeBus& b = nb[best]; for (Voice& o : v) if (o.live && o.bus == best) o.live = false; b.on = true; b.circ = circ; b.key = key; b.ch.restart(nd.fx); }
    got: nb[best].last = ++stamp; memcpy(nb[best].d, nd.fx, sizeof nd.fx); nb[best].flt = nd.flt; return best;
    }
    int freeVoice() const { int b = -1; float old = -1; for (int i = 0; i < NV; i++) { if (!v[i].live) return i; if (v[i].wait <= 0 && v[i].t > old) { old = v[i].t; b = i; } } return b; }
    // the sounds that play a chord, an arpeggio or a reply from one node (FIGS in model.h). Never quite on the grid, never twice as loud
    void figure(const Fig& f, int slot, const Circle& c, const Node& nd, int nn, float vel, float stepSec, int wait, int bus, u32 id) {
        const float unit = f.rate / (bps() * PPB), whole = nd.len * stepSec * 0.97f, base = PRE[c.inst].poly ? (float)c.lo : 60.0f; int nt[NOTES]; for (int k = 0; k < nn; k++) nt[k] = c.poly ? nd.note[k] : (int)base + nd.tune; int cnt = 0;
        auto put1 = [&](int note, float at, float len, float loud, float pan) {
            const int b = freeVoice(); if (b < 0) return; Voice& o = v[b]; o.start(c.inst, (float)note, vel * loud * (0.95f + 0.1f * rnd01(rng)), clampf(nd.pan / 100.0f + pan, -1, 1), len, rnd32(rng)); o.circ = slot; o.bus = bus; o.id = id * 8; o.wait = wait + (int)((at + 0.003f * rnd01(rng)) * SR);
            if (c.glide > 0.01f && c.poly && lastNote[slot] > 0) o.nt = lastNote[slot]; cnt++;
        };
        if (f.kind == FG_CHORD) { const float g = 1 / powf(1.0f + f.n, 0.4f); put1(nt[0], 0, whole, g, 0); for (int i = 0; i < f.n; i++) put1(degNote(P, nt[0], f.deg[i]), 0.011f * (i + 1), whole, g * 0.92f, 0.12f * (i & 1 ? 1 : -1)); }
        else if (f.kind == FG_ARP) { const int steps = clampi((int)(nd.len * stepSec / unit + 0.5f), 1, 32); for (int i = 0; i < steps; i++) put1(nn > 1 ? nt[i % nn] + (i / nn % 2 ? 12 : 0) : degNote(P, nt[0], f.deg[i % f.n]), i * unit, unit * 0.9f, i % 4 ? 0.62f + 0.12f * (i % 3) : 1.0f, 0.22f * (i & 1 ? 1 : -1)); }
        else { const float g = 1 / powf((float)nn, 0.4f); int top = nt[0]; for (int k = 0; k < nn; k++) { put1(nt[k], 0, whole, g, 0); top = tmax(top, nt[k]); } for (int i = 0; i < f.n; i++) put1(degNote(P, top, f.deg[i]), (i + 1) * unit, unit * 1.6f, 0.52f - 0.08f * i, 0.4f * (i & 1 ? 1 : -1)); }
        lastNote[slot] = (float)nt[0];
    }
    void fire(int ci, const Circle& c, int key, const Node& nd, float stepSec, int wait, bool sure) {
        if (!sure && rnd01(rng) * 100 >= nd.chance) return;
        int slot = ci < 0 ? MAXC : ci, bus = fxAny(nd.fx) || filtOn(nd.flt) ? nodeBus(slot, key, nd) : -1, reps = clampi(nd.rep, 1, 8), nn = c.poly ? clampi(nd.n, 1, NOTES) : 1; u32 id = ++ids;
        float vel = powf(nd.vel / 100.0f, 1.4f), g = 1 / powf((float)nn, 0.4f); const Preset& p = PRE[c.inst];
        if (const Fig* fg = c.plain ? 0 : LOOK.fig[c.inst]) if (reps == 1 && !(fg->kind == FG_CHORD && nn > 1)) { figure(*fg, slot, c, nd, nn, vel, stepSec, wait, bus, id); return; }
        for (int r = 0; r < reps; r++) for (int k = 0; k < nn; k++) {
            float note = c.poly ? (float)nd.note[k] : (p.poly ? (float)c.lo : 60.0f) + nd.tune, len = reps > 1 ? tmin(nd.len, 1.0f) / reps : nd.len;
            int b = freeVoice(); if (b < 0) return;
            Voice& o = v[b]; o.start(c.inst, note, vel * (reps > 1 ? 1 - 0.12f * r : 1), nd.pan / 100.0f, len * stepSec * 0.97f, rnd32(rng)); o.gl *= g; o.gr *= g; o.circ = slot; o.bus = bus; o.id = id * 8 + r; o.wait = wait + (int)(r * stepSec * SR / reps);
            if (c.glide > 0.01f && c.poly && lastNote[slot] > 0) o.nt = lastNote[slot]; if (k == nn - 1) lastNote[slot] = note;
        }
    }
    void doTick() {
        if (P.seq.empty()) { playing = false; return; }
        if (trackMode && P.track.empty()) trackMode = false; if (trackMode) { block = clampi(block, 0, (int)P.track.size() - 1); seq = P.track[block].seq; } seq = clampi(seq, 0, (int)P.seq.size() - 1);
        if (queued >= 0 && seqTick % BAR == 0) { if (trackMode) { block = clampi(queued, 0, (int)P.track.size() - 1); seq = P.track[block].seq; rep = 0; } else seq = clampi(queued, 0, (int)P.seq.size() - 1); queued = -1; seqTick = run = 0; }
        // while a sequence repeats the circles run on, so odd loops drift against each other instead of being cut off
        if (seqTick >= P.seq[seq].bars * BAR) {
            seqTick = 0;
            if (trackMode && ++rep >= P.track[block].rep) { rep = run = 0; if (++block >= (int)P.track.size()) { block = 0; if (stopAtEnd || !P.loop) { playing = false; return; } } seq = P.track[block].seq; }
            else if (!trackMode && stopAtEnd) { playing = false; return; }
        }
        const Seq& S = P.seq[seq]; bool solo = false; for (const Circle& c : P.c) solo |= c.used && c.solo;
        float spt = SR / (bps() * PPB);
        for (int i = 0; i < (int)P.c.size(); i++) {
            const Circle& c = P.c[i]; int pi = S.pat[i]; if (!c.used || pi < 0 || c.mute || (solo && !c.solo)) continue;
            // step s starts at s * len / div ticks. When that isn't whole (7 steps in a bar) it fires on the tick before, late by the rest
            const Pattern& q = c.p[pi]; int len = turnLen(q), t = run % len, s = (t * q.div + len - 1) / len; if (s >= q.div || s * len / q.div != t) continue; const Node& nd = q.s[s]; if (!nd.on) continue;
            int st = len / q.div, wait = (int)((s * len % q.div) * spt / q.div); if (len % q.div == 0 && 12 % st == 0 && (seqTick / 12) % 2 == 1) wait += (int)(P.swing * 8 * spt);      // swing: the off 16ths come late, up to a full triplet and a bit
            fire(i, c, pi << 8 | s, nd, (float)len / q.div * spt / SR, wait, false);
        }
        seqTick++; run++;
    }
    void preview(const Cmd& m) {
        if (m.a >= 0 && m.a < (int)P.c.size() && P.c[m.a].used) { const Circle& c = P.c[m.a]; float st = m.b >= 0 ? tmin(192.0f, (float)turnLen(c.p[m.b >> 8]) / c.p[m.b >> 8].div) : 12.0f; fire(m.a, c, m.b, m.nd, st / (bps() * PPB), 0, true); }
        else if (m.c >= 0) { int lo = PRE[m.c].poly ? tonicNear(P, PRE[m.c].lo) : 60; aud = newCircle(P, m.c, 0, 0); Node n = m.nd; if (!n.on) { n.n = 1; n.note[0] = (u8)lo; const int ct = PRE[m.c].cat; if (ct == CAT_POLY || ct == CAT_KEYS || ct == CAT_SYNTH || ct == CAT_EPNO || ct == CAT_APAD) { n.n = 3; n.note[1] = (u8)(lo + 3); n.note[2] = (u8)(lo + 7); } } if (PRE[m.c].cat > CAT_BELL) for (Voice& o : v) if (o.live && o.circ == MAXC) { if (o.wait > 0) o.live = false; else o.choke = true; } fire(-1, aud, -1, n, hearFor(m.c), 0, true); }
    }
    void chunk(float* out, int n) {
        float b = bps(); memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(fed, 0, sizeof fed);
        for (NodeBus& o : nb) if (o.on) { memset(o.L, 0, sizeof o.L); memset(o.R, 0, sizeof o.R); o.fed = false; const int pi = o.key >> 8, si = o.key & 255; if (o.key >= 0 && o.circ < (int)P.c.size() && P.c[o.circ].used && P.c[o.circ].p[pi & 15].s[si & 31].on) { const Node& z = P.c[o.circ].p[pi & 15].s[si & 31]; memcpy(o.d, z.fx, sizeof o.d); o.flt = z.flt; } }
        for (Voice& o : v) {
            if (!o.live) continue; int off = 0; if (o.wait > 0) { if (o.wait >= n) { o.wait -= n; continue; } off = o.wait; o.wait = 0; }
            const Circle& c = o.circ == MAXC || o.circ >= (int)P.c.size() ? aud : P.c[o.circ]; if (o.t == 0 && c.mono) for (Voice& w : v) if (w.live && w.circ == o.circ && w.id != o.id && w.wait <= 0 && w.t > 0) w.choke = true;
            float *L = cl[o.circ], *R = cr[o.circ]; if (o.bus >= 0) { L = nb[o.bus].L; R = nb[o.bus].R; nb[o.bus].fed = true; } else fed[o.circ] = true;
            o.render(L + off, R + off, n - off, c, (float)fmod(beat, 1024.0), b);
        }
        for (NodeBus& o : nb) if (o.on) { if (!o.ch.run(o.d, o.flt, o.L, o.R, n, beat, b, o.fed)) { bool busy = false; for (Voice& w : v) busy |= w.live && w.bus == int(&o - nb); if (!busy) o.on = false; continue; } fed[o.circ] = true; for (int i = 0; i < n; i++) { cl[o.circ][i] += o.L[i]; cr[o.circ][i] += o.R[i]; } }
        float ml[BL] = {}, mr[BL] = {}; bool monoOut = false;
        for (int k = 0; k <= MAXC; k++) {
            const Circle& c = k == MAXC || k >= (int)P.c.size() ? aud : P.c[k]; float lv = 0;
            if (cc[k].run(c.fx, c.flt, cl[k], cr[k], n, beat, b, fed[k])) {
                float g = c.vol * c.vol * 1.3f, gl = g * tmin(1.0f, 1 - c.pan), gr = g * tmin(1.0f, 1 + c.pan); for (int i = 0; i < n; i++) { lv = tmax(lv, fabsf(cl[k][i]) + fabsf(cr[k][i])); cl[k][i] *= gl; cr[k][i] *= gr; }
                if (c.lowmono) { lm[k].run(cl[k], cr[k], n); monoOut = true; } for (int i = 0; i < n; i++) { ml[i] += cl[k][i]; mr[i] += cr[k][i]; }
            }
            level[k] = tmax(lv * 0.5f, level[k] * (1 - n * DT * 7));
        }
        // the song's own effects could pull the lows apart again, so with a low-mono circle around they're folded once more after those
        master.run(P.mfx, P.mflt, ml, mr, n, beat, b, true); if (monoOut && fxAny(P.mfx)) lmMaster.run(ml, mr, n);
        for (int i = 0; i < n; i++) {
            mg += (P.master * P.master * 1.1f - mg) * 0.002f; float l = ml[i] * mg, r = mr[i] * mg, x = tmax(fabsf(l), fabsf(r)); limEnv = x > limEnv ? limEnv + (x - limEnv) * 0.25f : limEnv + (x - limEnv) * 0.00025f; float g = limEnv > 0.82f ? 0.82f / limEnv : 1; l *= g; r *= g;
            out[i * 2] = fabsf(l) < 0.8f ? l : (l > 0 ? 1 : -1) * (0.8f + 0.19f * tanhf((fabsf(l) - 0.8f) * 5)); out[i * 2 + 1] = fabsf(r) < 0.8f ? r : (r > 0 ? 1 : -1) * (0.8f + 0.19f * tanhf((fabsf(r) - 0.8f) * 5));
        }
    }
    void render(float* out, int n) {
        int done = 0; while (done < n) {
            if (playing && tickLeft <= 0) { doTick(); tickLeft += SR / (double)(bps() * PPB); continue; }
            int m = tmin(n - done, BL); if (playing) m = clampi((int)ceil(tickLeft), 1, m); chunk(out + done * 2, m); done += m; if (playing) tickLeft -= m; beat += m * (double)bps() / SR;
        }
    }
    Pos pos() const { Pos p; p.playing = playing; p.seq = seq; p.block = trackMode ? block : -1; p.rep = rep; p.queued = queued; double left = tickLeft * bps() * PPB / SR; p.tick = tmax(0.0, seqTick - left); p.run = tmax(0.0, run - left); return p; }
};

// fading tails must not turn into denormal numbers, which are very slow. Every thread that renders calls this first
static void fastFloats() { _mm_setcsr(_mm_getcsr() | 0x8040); }

// ------------------------------------------------------------------ export
struct Bounce { Project P; int seq; char path[MAX_PATH]; volatile LONG done, ok, busy; volatile float prog; };
static double songSeconds(const Project& P, int seq) { double bars = 0; if (P.track.empty()) bars = P.seq[seq].bars; else for (const Block& b : P.track) bars += P.seq[b.seq].bars * b.rep; return bars * 4 * 60 / P.bpm; }
static bool writeWav(const char* path, const std::vector<short>& pcm, u32 sr = SR, u16 ch = 2) {
    FILE* f = fopen(path, "wb"); if (!f) return false; u32 data = (u32)(pcm.size() * 2), riff = 36 + data, br = sr * ch * 2, fl = 16; u16 tag = 1, ba = ch * 2, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f); fwrite(&tag, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(pcm.data(), 2, pcm.size(), f);
    bool ok = !ferror(f); fclose(f); return ok;
}
static bool bounceWav(const Project& P, int seq, const char* path, volatile float* prog) {
    Engine* e = new Engine(); e->init(); e->P = P; e->stopAtEnd = true; e->play(true, seq, 0); std::vector<short> pcm; static const int N = 1024; float t[N * 2]; double total = songSeconds(P, seq) * SR; int quiet = 0; size_t cap = (size_t)(total + SR * 12);
    while (pcm.size() / 2 < cap) { e->render(t, N); float pk = 0; for (int i = 0; i < N * 2; i++) { pk = tmax(pk, fabsf(t[i])); pcm.push_back((short)(clampf(t[i], -1, 1) * 32700)); } if (prog) *prog = (float)tmin(1.0, pcm.size() / 2 / (total + 1)); if (!e->playing) { quiet = pk < 0.0004f ? quiet + N : 0; if (quiet > SR / 3) break; } }
    delete e; return writeWav(path, pcm);
}
static DWORD WINAPI bounceThread(LPVOID p) { Bounce* b = (Bounce*)p; fastFloats(); b->ok = bounceWav(b->P, b->seq, b->path, &b->prog); b->done = 1; return 0; }
