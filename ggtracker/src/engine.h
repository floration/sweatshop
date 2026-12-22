// engine.h - the clock, the mixer and the sound card. Voices play into their node's effects (if the node has any), then into
// their circle's effects, then into the song's effects and a limiter.
#pragma once
#include "fx.h"
#include <windows.h>
#include <mmsystem.h>

struct Cmd { int type, a, b, c; Node nd; };          // PREVIEW a = circle (or -1), b = pattern << 8 | step (or -1), c = instrument
enum { CMD_PLAY, CMD_STOP, CMD_QUEUE, CMD_PREVIEW };

struct Pos { bool playing; int seq, block, rep, queued; double tick; };
struct NodeBus { bool on; int circ, key; u32 last; Fx d[NFX]; Chain ch; float L[BL], R[BL]; bool fed; };

struct Engine {
    static const int NV = 112, NB = 48;
    Project P; Voice v[NV]; NodeBus nb[NB]; Chain cc[MAXC + 1], master; float cl[MAXC + 1][BL], cr[MAXC + 1][BL]; bool fed[MAXC + 1]; float level[MAXC + 1], lastNote[MAXC + 1]; Circle aud;
    bool playing, trackMode, stopAtEnd; int seq, block, rep, queued, seqTick; double tickLeft, beat; u32 rng, ids, stamp; float limEnv, mg;

    void init() {
        playing = trackMode = stopAtEnd = false; seq = block = rep = seqTick = 0; queued = -1; tickLeft = 0; beat = 0; rng = 0x9E3779B9u; ids = stamp = 0; limEnv = 0; mg = 0.8f; blankProject(P);
        for (Voice& o : v) o.live = false; for (NodeBus& b : nb) { b.on = false; b.ch.init(); b.fed = false; } for (int i = 0; i <= MAXC; i++) { cc[i].init(); fed[i] = false; level[i] = 0; lastNote[i] = -1; } master.init(); aud = newCircle(P, 0, 0, 0);
    }
    ~Engine() { for (NodeBus& b : nb) b.ch.release(); for (Chain& c : cc) c.release(); master.release(); }
    float bps() const { return P.bpm / 60; }
    void play(bool track, int s, int blk) { playing = true; trackMode = track && !P.track.empty(); seqTick = 0; rep = 0; queued = -1; tickLeft = 0; beat = 0; block = clampi(blk, 0, tmax(0, (int)P.track.size() - 1)); seq = trackMode ? P.track[block].seq : s; }
    void stop() { playing = false; queued = -1; for (Voice& o : v) if (o.live) { if (o.wait > 0) o.live = false; else o.gate = tmin(o.gate, o.t); } }

    int nodeBus(int circ, int key, const Fx* d) {
        int best = 0; u32 old = ~0u; for (int i = 0; i < NB; i++) { if (nb[i].on && nb[i].key == key && nb[i].circ == circ) { best = i; goto got; } u32 a = nb[i].on ? nb[i].last : 0; if (a < old) { old = a; best = i; } }
        { NodeBus& b = nb[best]; for (Voice& o : v) if (o.live && o.bus == best) o.live = false; b.on = true; b.circ = circ; b.key = key; for (int k = 0; k < NFX; k++) b.ch.f[k].reset(d[k].type); }
    got: nb[best].last = ++stamp; memcpy(nb[best].d, d, sizeof(Fx) * NFX); return best;
    }
    void fire(int ci, const Circle& c, int key, const Node& nd, float stepSec, int wait, bool sure) {
        if (!sure && rnd01(rng) * 100 >= nd.chance) return;
        int slot = ci < 0 ? MAXC : ci, bus = fxAny(nd.fx) ? nodeBus(slot, key, nd.fx) : -1, reps = clampi(nd.rep, 1, 8), nn = c.poly ? clampi(nd.n, 1, NOTES) : 1; u32 id = ++ids;
        float vel = powf(nd.vel / 100.0f, 1.4f), g = 1 / powf((float)nn, 0.4f); const Preset& p = PRE[c.inst];
        for (int r = 0; r < reps; r++) for (int k = 0; k < nn; k++) {
            float note = c.poly ? (float)nd.note[k] : (p.poly ? (float)c.lo : 60.0f) + nd.tune, len = reps > 1 ? tmin(nd.len, 1.0f) / reps : nd.len;
            int b = -1; float old = -1; for (int i = 0; i < NV; i++) { if (!v[i].live) { b = i; break; } if (v[i].wait <= 0 && v[i].t > old) { old = v[i].t; b = i; } } if (b < 0) return;
            Voice& o = v[b]; o.start(c.inst, note, vel * (reps > 1 ? 1 - 0.12f * r : 1), nd.pan / 100.0f, len * stepSec * 0.97f, rnd32(rng)); o.gl *= g; o.gr *= g; o.circ = slot; o.bus = bus; o.id = id * 8 + r; o.wait = wait + (int)(r * stepSec * SR / reps);
            if (c.glide > 0.01f && c.poly && lastNote[slot] > 0) o.nt = lastNote[slot]; if (k == nn - 1) lastNote[slot] = note;
        }
    }
    void doTick() {
        if (P.seq.empty()) { playing = false; return; }
        if (trackMode && P.track.empty()) trackMode = false; if (trackMode) { block = clampi(block, 0, (int)P.track.size() - 1); seq = P.track[block].seq; } seq = clampi(seq, 0, (int)P.seq.size() - 1);
        if (queued >= 0 && seqTick % BAR == 0) { if (trackMode) { block = clampi(queued, 0, (int)P.track.size() - 1); seq = P.track[block].seq; rep = 0; } else seq = clampi(queued, 0, (int)P.seq.size() - 1); queued = -1; seqTick = 0; }
        if (seqTick >= P.seq[seq].bars * BAR) {
            seqTick = 0;
            if (trackMode && ++rep >= P.track[block].rep) { rep = 0; if (++block >= (int)P.track.size()) { block = 0; if (stopAtEnd || !P.loop) { playing = false; return; } } seq = P.track[block].seq; }
            else if (!trackMode && stopAtEnd) { playing = false; return; }
        }
        const Seq& S = P.seq[seq]; bool solo = false; for (const Circle& c : P.c) solo |= c.used && c.solo;
        float spt = SR / (bps() * PPB);
        for (int i = 0; i < (int)P.c.size(); i++) {
            const Circle& c = P.c[i]; int pi = S.pat[i]; if (!c.used || pi < 0 || c.mute || (solo && !c.solo)) continue;
            const Pattern& q = c.p[pi]; int len = TURN[q.turn], st = len / q.div, t = seqTick % len; if (t % st) continue; const Node& nd = q.s[t / st]; if (!nd.on) continue;
            int wait = (st <= 12 && (seqTick / 12) % 2 == 1) ? (int)(P.swing * 8 * spt) : 0;             // swing: the off 16ths come late, up to a full triplet and a bit
            fire(i, c, pi << 8 | t / st, nd, st * spt / SR, wait, false);
        }
        seqTick++;
    }
    void preview(const Cmd& m) {
        if (m.a >= 0 && m.a < (int)P.c.size() && P.c[m.a].used) { const Circle& c = P.c[m.a]; int st = m.b >= 0 ? TURN[c.p[m.b >> 8].turn] / c.p[m.b >> 8].div : 12; fire(m.a, c, m.b, m.nd, st / (bps() * PPB), 0, true); }
        else if (m.c >= 0) { int lo = PRE[m.c].poly ? tonicNear(P, PRE[m.c].lo) : 60; aud = newCircle(P, m.c, 0, 0); Node n = m.nd; if (!n.on) { n.n = 1; n.note[0] = (u8)lo; if (PRE[m.c].cat == CAT_POLY || PRE[m.c].cat == CAT_KEYS) { n.n = 3; n.note[1] = (u8)(lo + 3); n.note[2] = (u8)(lo + 7); } } fire(-1, aud, -1, n, 0.45f, 0, true); }
    }
    void chunk(float* out, int n) {
        float b = bps(); memset(cl, 0, sizeof cl); memset(cr, 0, sizeof cr); memset(fed, 0, sizeof fed);
        for (NodeBus& o : nb) if (o.on) { memset(o.L, 0, sizeof o.L); memset(o.R, 0, sizeof o.R); o.fed = false; const int pi = o.key >> 8, si = o.key & 255; if (o.key >= 0 && o.circ < (int)P.c.size() && P.c[o.circ].used && P.c[o.circ].p[pi & 15].s[si & 31].on) memcpy(o.d, P.c[o.circ].p[pi & 15].s[si & 31].fx, sizeof o.d); }
        for (Voice& o : v) {
            if (!o.live) continue; int off = 0; if (o.wait > 0) { if (o.wait >= n) { o.wait -= n; continue; } off = o.wait; o.wait = 0; }
            const Circle& c = o.circ == MAXC || o.circ >= (int)P.c.size() ? aud : P.c[o.circ]; if (o.t == 0 && c.mono) for (Voice& w : v) if (w.live && w.circ == o.circ && w.id != o.id && w.wait <= 0 && w.t > 0) w.choke = true;
            float *L = cl[o.circ], *R = cr[o.circ]; if (o.bus >= 0) { L = nb[o.bus].L; R = nb[o.bus].R; nb[o.bus].fed = true; } else fed[o.circ] = true;
            o.render(L + off, R + off, n - off, c, (float)fmod(beat, 1024.0), b);
        }
        for (NodeBus& o : nb) if (o.on) { if (!o.ch.run(o.d, o.L, o.R, n, beat, b, o.fed)) { bool busy = false; for (Voice& w : v) busy |= w.live && w.bus == int(&o - nb); if (!busy) o.on = false; continue; } fed[o.circ] = true; for (int i = 0; i < n; i++) { cl[o.circ][i] += o.L[i]; cr[o.circ][i] += o.R[i]; } }
        float ml[BL] = {}, mr[BL] = {};
        for (int k = 0; k <= MAXC; k++) {
            const Circle& c = k == MAXC || k >= (int)P.c.size() ? aud : P.c[k]; float lv = 0;
            if (cc[k].run(c.fx, cl[k], cr[k], n, beat, b, fed[k])) { float g = c.vol * c.vol * 1.3f, gl = g * tmin(1.0f, 1 - c.pan), gr = g * tmin(1.0f, 1 + c.pan); for (int i = 0; i < n; i++) { ml[i] += cl[k][i] * gl; mr[i] += cr[k][i] * gr; lv = tmax(lv, fabsf(cl[k][i]) + fabsf(cr[k][i])); } }
            level[k] = tmax(lv * 0.5f, level[k] * (1 - n * DT * 7));
        }
        master.run(P.mfx, ml, mr, n, beat, b, true);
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
    Pos pos() const { Pos p; p.playing = playing; p.seq = seq; p.block = trackMode ? block : -1; p.rep = rep; p.queued = queued; p.tick = tmax(0.0, seqTick - tickLeft * bps() * PPB / SR); return p; }
};

// The live output: a waveOut stream fed from a thread. The UI hands over a copy of the song whenever something changes.
struct Audio {
    static const int FR = 480, NB = 5, HIST = 32;
    Engine* e; CRITICAL_SECTION cs; HWAVEOUT wo; WAVEHDR hdr[NB]; short buf[NB][FR * 2]; float tmp[FR * 2]; HANDLE ev, th; volatile bool quit; bool ok; Project* pend; std::vector<Cmd> q; int next;
    struct H { u64 at; Pos p; float lv[MAXC + 1]; } hist[HIST]; u64 made; LARGE_INTEGER stamp, freq; float scope[FR], peak;

    void start(const Project& s) {
        InitializeCriticalSection(&cs); e = new Engine(); e->init(); e->P = s; pend = 0; quit = ok = false; next = 0; made = 0; memset(hist, 0, sizeof hist); memset(scope, 0, sizeof scope); peak = 0; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&stamp);
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = SR; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = SR * 4; ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&wo, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return; ok = true;
        for (int i = 0; i < NB; i++) { memset(&hdr[i], 0, sizeof hdr[i]); hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader(wo, &hdr[i], sizeof hdr[i]); fill(i); }
        th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 20); while (!quit && (hdr[next].dwFlags & WHDR_DONE)) { fill(next); next = (next + 1) % NB; } } }
    void apply() {
        std::vector<Cmd> l; Project* np; EnterCriticalSection(&cs); np = pend; pend = 0; l.swap(q); LeaveCriticalSection(&cs); if (np) { std::swap(e->P, *np); delete np; }
        for (const Cmd& c : l) { if (c.type == CMD_PLAY) e->play(c.a != 0, c.b, c.c); else if (c.type == CMD_STOP) e->stop(); else if (c.type == CMD_QUEUE) e->queued = c.a; else e->preview(c); }
    }
    void fill(int i) {
        apply(); Pos p = e->pos(); e->render(tmp, FR); float pk = 0; for (int k = 0; k < FR * 2; k++) { pk = tmax(pk, fabsf(tmp[k])); buf[i][k] = (short)(clampf(tmp[k], -1, 1) * 32700); }
        EnterCriticalSection(&cs); H& h = hist[(made / FR) % HIST]; h.at = made; h.p = p; memcpy(h.lv, e->level, sizeof h.lv); made += FR; for (int k = 0; k < FR; k++) scope[k] = (tmp[k * 2] + tmp[k * 2 + 1]) * 0.5f; peak = tmax(pk, peak * 0.93f); QueryPerformanceCounter(&stamp); LeaveCriticalSection(&cs);
        hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(wo, &hdr[i], sizeof hdr[i]);
    }
    void setProject(const Project& s) { if (!ok) return; Project* n = new Project(s); EnterCriticalSection(&cs); Project* o = pend; pend = n; LeaveCriticalSection(&cs); delete o; }
    void send(const Cmd& c) { if (!ok) return; EnterCriticalSection(&cs); if (q.size() < 256) q.push_back(c); LeaveCriticalSection(&cs); }
    // where the music is as heard right now, not as rendered: the buffers in flight are taken off
    Pos where(float bpm, float* lv) {
        Pos p; memset(&p, 0, sizeof p); p.block = p.queued = -1; if (!ok) return p; LARGE_INTEGER now; QueryPerformanceCounter(&now); EnterCriticalSection(&cs);
        double at = (double)made - NB * FR + tmin(0.06, (double)(now.QuadPart - stamp.QuadPart) / freq.QuadPart) * SR; int n = (int)tmin<u64>(HIST, made / FR); u64 last = made / FR; const H* h = 0; for (int i = 0; i < n; i++) { h = &hist[(last - 1 - i) % HIST]; if ((double)h->at <= at) break; }
        int newest = (int)((last - 1) % HIST); if (h) { p = h->p; if (p.playing) p.tick += tmax(0.0, at - (double)h->at) * bpm / 60 * PPB / SR; memcpy(lv, h->lv, sizeof h->lv); p.queued = hist[newest].p.queued; } LeaveCriticalSection(&cs); return p;
    }
    void stop() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(wo); for (int i = 0; i < NB; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo); }
};

// ------------------------------------------------------------------ export
struct Bounce { Project P; int seq; char path[MAX_PATH]; volatile LONG done, ok, busy; volatile float prog; };
static double songSeconds(const Project& P, int seq) { double bars = 0; if (P.track.empty()) bars = P.seq[seq].bars; else for (const Block& b : P.track) bars += P.seq[b.seq].bars * b.rep; return bars * 4 * 60 / P.bpm; }
static bool bounceWav(const Project& P, int seq, const char* path, volatile float* prog) {
    Engine* e = new Engine(); e->init(); e->P = P; e->stopAtEnd = true; e->play(true, seq, 0); std::vector<short> pcm; static const int N = 1024; float t[N * 2]; double total = songSeconds(P, seq) * SR; int quiet = 0; size_t cap = (size_t)(total + SR * 12);
    while (pcm.size() / 2 < cap) { e->render(t, N); float pk = 0; for (int i = 0; i < N * 2; i++) { pk = tmax(pk, fabsf(t[i])); pcm.push_back((short)(clampf(t[i], -1, 1) * 32700)); } if (prog) *prog = (float)tmin(1.0, pcm.size() / 2 / (total + 1)); if (!e->playing) { quiet = pk < 0.0004f ? quiet + N : 0; if (quiet > SR / 3) break; } }
    delete e; FILE* f = fopen(path, "wb"); if (!f) return false; u32 data = (u32)(pcm.size() * 2), riff = 36 + data, sr = SR, br = SR * 4, fl = 16; u16 tag = 1, ch = 2, ba = 4, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f); fwrite(&tag, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(pcm.data(), 2, pcm.size(), f);
    bool ok = !ferror(f); fclose(f); return ok;
}
static DWORD WINAPI bounceThread(LPVOID p) { Bounce* b = (Bounce*)p; b->ok = bounceWav(b->P, b->seq, b->path, &b->prog); b->done = 1; return 0; }
