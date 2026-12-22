// engine.h - the scene (instruments, microphones, room), the audio graph and the threads that keep impulse responses up to date.
#pragma once
#include "mallets.h"
#include "room.h"
#include "files.h"
#include <thread>

enum { K_DRUMS, K_ACOUSTIC, K_ELECTRIC, K_BASS, K_PIANO, K_TINE, K_VOICE, K_NYLON, K_UPRIGHT, K_BANJO, K_VIOLIN, K_CELLO, K_SAX, K_TRUMPET, K_FLUTE, K_ORGAN, K_VIBES, K_MARIMBA, K_PERC, K_COUNT };   // sessions are saved by number: only ever add at the end
static const char* KNAME[] = { "Drum kit", "Acoustic guitar", "Electric guitar", "Bass guitar", "Grand piano", "Tine piano", "Voice", "Nylon guitar", "Upright bass", "Banjo", "Violin", "Cello", "Alto sax", "Trumpet", "Flute", "Drawbar organ", "Vibraphone", "Marimba", "Hand percussion" };
static const int MAXE = 48, MAXM = 12;
static bool isKit(int k) { return k == K_DRUMS || k == K_PERC; }   // hits, not notes
static bool isHeld(int k) { return k == K_VOICE || (k >= K_VIOLIN && k <= K_ORGAN); }   // sounds for as long as the key is down
static int groupOf(int kind) { switch (kind) { case K_ACOUSTIC: return G_ACO; case K_ELECTRIC: return G_ELE; case K_BASS: return G_BASS; case K_PIANO: return G_PIANO; case K_TINE: return G_TINE; case K_NYLON: return G_NYLON; case K_UPRIGHT: return G_UPRIGHT; case K_BANJO: return G_BANJO; case K_VIOLIN: return G_VIOLIN; case K_CELLO: return G_CELLO; case K_SAX: return G_SAX; case K_TRUMPET: return G_TRUMPET; case K_FLUTE: return G_FLUTE; case K_ORGAN: return G_ORGAN; case K_VIBES: return G_VIBES; case K_MARIMBA: return G_MARIMBA; } return -1; }
static Part* withCurve(Part* p, int g, const Mat& m) { if (p && g >= 0) p->radiate(m.cv[g]); return p; }
static Part* makeMelodic_(int kind, u32 id, const Mat& m) {
    switch (kind) { case K_ACOUSTIC: return new Acoustic(id, m); case K_NYLON: return new Acoustic(id, m, BOX_NYLON); case K_UPRIGHT: return new Acoustic(id, m, BOX_UPRIGHT); case K_BANJO: return new Acoustic(id, m, BOX_BANJO); case K_ELECTRIC: return new Electric(false, id, m); case K_BASS: return new Electric(true, id, m); case K_PIANO: return new Piano(id, m); case K_TINE: return new Tine(id, m);
    case K_VIOLIN: return new Bowed(false, id, m); case K_CELLO: return new Bowed(true, id, m); case K_SAX: return new Wind(W_SAX, id, m); case K_TRUMPET: return new Wind(W_TRUMPET, id, m); case K_FLUTE: return new Wind(W_FLUTE, id, m); case K_ORGAN: return new Organ(id, m); case K_VIBES: return new BarSet(true, id, m); case K_MARIMBA: return new BarSet(false, id, m); } return 0;
}
static Part* makeMelodic(int kind, u32 id, const Mat& m) { return withCurve(makeMelodic_(kind, id, m), groupOf(kind), m); }
// the kit: kick, snare, hi-hat, high, mid and floor tom, crash, ride, side snare
static const int KITN = 9;
static Part* makeKit(int p, u32 id, const Mat& m) {
    switch (p) { case 0: return withCurve(new Drum(kickSpec(m), id), G_KICK, m); case 1: return withCurve(new Drum(snareSpec(m), id), G_SNARE, m); case 2: return withCurve(new Hat(id, m), G_HAT, m); case 6: return withCurve(new Cymbal(false, 17, id, m), G_CRASH, m); case 7: return withCurve(new Cymbal(true, 20, id, m), G_RIDE, m); case 8: return withCurve(new Drum(snareSpec(m, true), id), G_SNARE2, m); } return withCurve(new Drum(tomSpec(m, p - 3), id), G_TOM, m);
}
static bool kitNote(int n, int& p, int& k) { k = 0; switch (n) { case 35: case 36: p = 0; return true; case 38: p = 1; return true; case 40: p = 1; k = 1; return true; case 37: p = 1; k = 2; return true; case 42: p = 2; return true; case 44: p = 2; k = 2; return true; case 46: p = 2; k = 1; return true; case 54: p = 2; k = 3; return true; case 48: case 50: p = 3; return true; case 45: case 47: p = 4; return true; case 41: case 43: p = 5; return true; case 49: case 52: case 55: case 57: p = 6; return true; case 51: case 59: p = 7; return true; case 53: p = 7; k = 1; return true; case 39: p = 8; return true; } return false; }
static Part* makePerc(int p, u32 id, const Mat& m) { return withCurve(p < 4 ? (Part*)new Drum(skinSpec(m, p), id + p) : p == 4 ? (Part*)new Bell(id, m) : (Part*)new Rattle(p == 6, id, m), p < 2 ? G_SKIN : p < 4 ? G_BONGO : p == 4 ? G_BELL : p == 5 ? G_TAMB : -1, m); }   // high conga, low conga, high bongo, low bongo, cowbell, tambourine, shaker
static bool percNote(int n, int& p, int& k) { k = 0; switch (n) { case 63: p = 0; return true; case 62: p = 0; k = 3; return true; case 65: p = 0; k = 4; return true; case 64: case 66: p = 1; return true; case 60: p = 2; return true; case 61: p = 3; return true; case 56: p = 4; return true; case 54: p = 5; return true; case 58: p = 5; k = 1; return true; case 69: case 70: case 82: p = 6; return true; } return false; }

// ---- the person: plays an imported recording from the mouth; without one, a simple sung vowel stands in
struct Voice : Part {
    std::shared_ptr<Clip> clip; std::vector<float> m; double pos = -1; float ph = 0, f0 = 0, tgt = 0, amp = 0, ta = 0, jit = 0, vib = 0, pulse = 0; Biquad fm[5]; OnePole br, tl; float level = 1, ef = 0.7f, te = 0.7f; int vow = 0;   // ef: effort. Sung loudly the vocal folds snap shut, and that snap is where the overtones come from; softly they barely meet and let air through
    Voice(u32 seed) { rs = seedOf(seed, 606); br.set(3500); tl.set(3200); vowel(0); }
    void vowel(int v) { vow = v; static const float F[3][5] = { { 700, 1120, 2600, 3300, 4100 }, { 420, 820, 2550, 3200, 4000 }, { 320, 2150, 2900, 3400, 4200 } }; static const float B[5] = { 80, 95, 130, 180, 260 }; for (int i = 0; i < 5; i++) fm[i].bp(F[v][i], F[v][i] / B[i]); }
    void setClip(std::shared_ptr<Clip> c) { clip = c; m = c->mono(); pos = -1; double e = 0; size_t n = 0; float pk = 1e-6f; for (float x : m) pk = tmax(pk, fabsf(x)); for (float x : m) if (fabsf(x) > pk * 0.03f) { e += x * x; n++; } level = (float)(0.16 / sqrt(tmax(1e-12, e / tmax<size_t>(n, 1)))); }
    void ev(const Ev& e) override { if (e.type == EV_PANIC) { pos = -1; ta = amp = 0; } else if (e.type == EV_CTL && e.a == 10) { pos = m.empty() ? -1 : (double)e.b * SR; } else if (e.type == EV_CTL && e.a == 11) pos = -1; else if (m.empty()) { if (e.type == EV_ON) { tgt = noteHz(e.a); if (amp < 0.01f) f0 = tgt * 0.96f; const float v = clampf(e.b, 0.02f, 1); ta = 0.05f + 0.73f * powf(v / 0.7f, 1.6f); te = v; if (amp < 0.01f) ef = v; vowel((int)(rnd01(rs) * 2.99f)); } else if (e.type == EV_OFF && fabsf(noteHz(e.a) - tgt) < 1) ta = 0; } }
    bool chunk(float* const* o, int N) override {
        bool live = false; if (pos >= 0 && !m.empty()) { for (int i = 0; i < N; i++) { size_t k = (size_t)pos; if (k >= m.size()) { pos = -1; break; } o[0][i] += m[k] * level; pos += 1; } live = true; }
        if (ta > 0 || amp > 1e-4f) { live = true; for (int i = 0; i < N; i++) { amp += (ta - amp) * (ta > amp ? 0.0008f : 0.0004f); f0 += (tgt - f0) * 0.0007f; vib += 5.4f * TS; jit += (rndS(rs) - jit) * 0.002f; float f = f0 * (1 + 0.006f * sinf(TAU * vib) * smooth(0.1f, 0.9f, amp) + 0.05f * jit); ph += f * TS; if (ph >= 1) { ph -= 1; pulse = 1 + 0.05f * rndS(rs); } ef += (te - ef) * 0.0008f; const float cl = 0.34f - 0.257f * ef; float g = ph < 0.42f ? 3 * sq(ph / 0.42f) - 2 * sq(ph / 0.42f) * ph / 0.42f : ph < 0.42f + cl ? cosf(PI * 0.5f * (ph - 0.42f) / cl) : 0; float ns = rndS(rs), src = (g * pulse - 0.35f) + (ns - br.lp(ns)) * 0.05f * (1.7f - ef) * (0.4f + g); static const float A[5] = { 1.0f, 0.75f, 0.45f, 0.35f, 0.16f }; float s = 0; for (int k = 0; k < 5; k++) s += fm[k].run(src) * A[k] * (k & 1 ? -1.0f : 1.0f); o[0][i] += s * amp * 0.9f; } } return live;
    }
};

struct EmDesc { vec3 off, dir; int dirType; float size; int part, ch; };
struct Object { int kind = 0; vec3 pos = { 0, 0, 0 }; float yaw = 0, level = 0; bool on = true; float ctl[5] = { 0.12f, 0.5f, 0.5f, 0.5f, 0.5f }; char file[300] = ""; };
struct Inst {
    Object o; u32 id = 0; std::vector<std::unique_ptr<Part>> parts; std::vector<EmDesc> em; int slot = 0;
    Inst(const Object& ob, u32 id_, const Mat& m) : o(ob), id(id_) {
        const vec3 F = { 0, 0, 1 }, U = { 0, 1, 0 }; auto add = [&](vec3 off, vec3 d, int t, float sz, int ch = 0) { EmDesc e = { off, norm(d), t, sz, (int)parts.size() - 1, ch }; em.push_back(e); };
        switch (o.kind) {
        case K_DRUMS: {
            static const struct { float x, y, z, dx, dy, dz; int dir; float sz; } P[KITN] = { { 0, .30f, .30f, 0, 0, 1, DIR_DRUM, .20f }, { .27f, .66f, -.22f, 0, 1, 0, DIR_DRUM, .13f }, { .62f, .92f, -.12f, 0, 1, 0, DIR_CYMBAL, .13f }, { .19f, .88f, .24f, 0, 1, 0, DIR_DRUM, .10f }, { -.17f, .88f, .24f, 0, 1, 0, DIR_DRUM, .12f }, { -.55f, .56f, -.18f, 0, 1, 0, DIR_DRUM, .16f }, { .60f, 1.34f, .34f, -.2f, 1, -.2f, DIR_CYMBAL, .17f }, { -.66f, 1.12f, .26f, .25f, 1, -.2f, DIR_CYMBAL, .20f }, { .74f, .64f, -.50f, 0, 1, 0, DIR_DRUM, .12f } };
            for (int p = 0; p < KITN; p++) { parts.emplace_back(makeKit(p, id, m)); add(V(P[p].x, P[p].y, P[p].z), V(P[p].dx, P[p].dy, P[p].dz), P[p].dir, P[p].sz); } break; }
        case K_ACOUSTIC: parts.emplace_back(makeMelodic(o.kind, id, m)); add(V(0, .82f, .16f), F, DIR_GUITAR, .15f); break;
        case K_ELECTRIC: parts.emplace_back(makeMelodic(o.kind, id, m)); add(V(0, .38f, .16f), V(0, .15f, 1), DIR_AMP, .13f); break;
        case K_BASS: parts.emplace_back(makeMelodic(o.kind, id, m)); add(V(0, .55f, .20f), F, DIR_BASSAMP, .25f); break;
        case K_PIANO: parts.emplace_back(makeMelodic(o.kind, id, m)); add(V(.30f, 1.0f, .35f), V(-.55f, .75f, 0), DIR_PIANO, .35f, 0); add(V(.05f, 1.0f, 1.15f), V(-.55f, .75f, .1f), DIR_PIANO, .35f, 1); break;
        case K_TINE: parts.emplace_back(makeMelodic(o.kind, id, m)); add(V(0, .35f, .55f), V(0, .15f, 1), DIR_AMP, .13f); break;
        case K_VOICE: { Voice* v = new Voice(id); parts.emplace_back(v); add(V(0, 1.56f, .10f), F, DIR_MOUTH, .02f); if (o.file[0]) { auto c = std::make_shared<Clip>(); if (loadClip(o.file, *c)) v->setClip(c); else o.file[0] = 0; } break; }
        case K_PERC: { static const float P[7][3] = { { -.24f, .75f, .02f }, { .14f, .75f, -.04f }, { .50f, .98f, .10f }, { .71f, .98f, .06f }, { .33f, 1.10f, .26f }, { -.56f, 1.02f, .16f }, { -.62f, .95f, -.12f } }; static const float SZ[7] = { .11f, .12f, .07f, .08f, .05f, .10f, .04f }; for (int p = 0; p < 7; p++) { parts.emplace_back(makePerc(p, id, m)); add(V(P[p][0], P[p][1], P[p][2]), p < 4 ? U : F, p < 4 ? DIR_DRUM : DIR_OMNI, SZ[p]); } break; }
        default: { static const struct { int k; float x, y, z, dy; int dir; float sz; } E[] = { { K_NYLON, 0, .82f, .16f, 0, DIR_GUITAR, .15f }, { K_UPRIGHT, 0, .72f, .22f, 0, DIR_GUITAR, .28f }, { K_BANJO, 0, .72f, .16f, 0, DIR_GUITAR, .12f }, { K_VIOLIN, 0, 1.30f, .06f, .25f, DIR_GUITAR, .08f }, { K_CELLO, 0, .58f, .16f, 0, DIR_GUITAR, .18f }, { K_SAX, 0, 1.02f, .20f, .35f, DIR_GUITAR, .08f }, { K_TRUMPET, 0, 1.38f, .30f, 0, DIR_BELL, .06f }, { K_FLUTE, .12f, 1.42f, .03f, 0, DIR_OMNI, .06f }, { K_VIBES, 0, .86f, 0, 1, DIR_OMNI, .35f }, { K_MARIMBA, 0, .88f, 0, 1, DIR_OMNI, .45f } };
            if (Part* p = makeMelodic(o.kind, id, m)) parts.emplace_back(p); if (o.kind == K_ORGAN) { add(V(1.00f, .92f, .16f), V(-.8f, 0, .6f), DIR_OMNI, .15f, 0); add(V(1.24f, .92f, .16f), V(.8f, 0, .6f), DIR_OMNI, .15f, 1); } for (auto& e : E) if (e.k == o.kind) add(V(e.x, e.y, e.z), V(0, e.dy, e.dy >= 1 ? 0.0f : 1.0f), e.dir, e.sz); }
        }
        for (int i = 0; i < 5; i++) ctl(i);
    }
    int knobs() const { return o.kind == K_ELECTRIC || o.kind == K_BASS || o.kind == K_TINE || o.kind == K_ORGAN ? 5 : o.kind == K_VIBES ? 2 : 0; }
    void ctl(int i) { if (i < knobs()) { Ev e = { 0, EV_CTL, (float)i, o.ctl[i] }; parts[0]->q.push_back(e); } }
    vec3 emPos(int i) const { return o.pos + rotY(em[i].off, o.yaw); }
    // GM drum notes go to the right drum; everything else goes to the only part
    u8 vh[40] = {}; int vn = 0;   // how hard the last notes were played, for the display
    void send(int at, int type, float a, float b) {
        if (type == EV_ON) { vh[vn % 40] = (u8)clampf(b * 127 + 0.5f, 1, 127); vn++; }
        if (o.kind == K_PERC && type != EV_PANIC) { int p = 0, k = 0; if (type == EV_ON && percNote((int)a, p, k)) { Ev e = { at, type, (float)k, b }; parts[p]->q.push_back(e); } return; }
        if (!isKit(o.kind)) { Ev e = { at, type, a, b }; parts[0]->q.push_back(e); return; } if (type == EV_PANIC) { for (auto& p : parts) { Ev e = { at, type, 0, 0 }; p->q.push_back(e); } return; } if (type != EV_ON) return; int p = -1, k = 0; if (!kitNote((int)a, p, k)) return; Ev e = { at, type, (float)k, b }; parts[p]->q.push_back(e);
    }
};
struct Mic { vec3 pos = { 0, 1, 0 }; float yaw = 0, pitch = 0; int type = 1, pat = 2; float gain = 0, pan = 0; bool mute = false, solo = false; char name[24] = "Mic"; float meter = 0, peak = 0; };
struct SEv { double t; int kind, type; float a, b; };
struct Song { std::string name; std::vector<SEv> ev; double len = 0; };

// a few workers that wake up for every audio block
struct Pool {
    std::vector<std::thread> th; HANDLE sem = 0; std::atomic<int> next{ 0 }, left{ 0 }; int total = 0; const std::function<void(int)>* fn = 0; std::atomic<bool> quit{ false };
    void start(int n) { sem = CreateSemaphoreA(0, 0, 64, 0); for (int i = 0; i < n; i++) th.emplace_back([this] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST); _mm_setcsr(_mm_getcsr() | 0x8040); for (;;) { WaitForSingleObject(sem, INFINITE); if (quit) return; work(); left--; } }); }
    void work() { for (;;) { int i = next++; if (i >= total) return; (*fn)(i); } }
    void run(int n, const std::function<void(int)>& f) { fn = &f; total = n; next = 0; int w = tmin((int)th.size(), n - 1); if (w > 0) { left = w; ReleaseSemaphore(sem, w, 0); } work(); while (w > 0 && left > 0) _mm_pause(); total = 0; }
    ~Pool() { quit = true; if (sem) ReleaseSemaphore(sem, (LONG)th.size(), 0); for (auto& t : th) t.join(); if (sem) CloseHandle(sem); }
};
template<class F> static void parFor(int n, int threads, F f) { std::atomic<int> k{ 0 }; std::vector<std::thread> t; auto w = [&] { _mm_setcsr(_mm_getcsr() | 0x8040); for (;;) { int i = k++; if (i >= n) return; f(i); } }; for (int i = 1; i < threads && i < n; i++) t.emplace_back(w); w(); for (auto& x : t) x.join(); }
static u32 hashB(const void* p, size_t n, u32 h) { const u8* b = (const u8*)p; for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; return h; }

struct Engine {
    CRITICAL_SECTION cs; Room room; Mat mat; std::vector<std::unique_ptr<Inst>> inst; std::vector<Mic> mic; u32 nextId = 1; Pool pool; float master = 0; std::atomic<u32> ver{ 1 };
    // audio state
    std::vector<float> fr, fi; bool nz[MAXE][PARTS] = {}; int fdl = 0; float prev[MAXE][BLK] = {}; std::atomic<EarlySpec*> nxE[MAXE][MAXM] = {}; EarlySpec* cuE[MAXE][MAXM] = {}; std::atomic<TailSpec*> nxT[MAXM] = {}; TailSpec* cuT[MAXM] = {}; u32 keyE[MAXE][MAXM] = {}, keyT[MAXM] = {};
    std::vector<float> tr, ti; int tfdl = 0, tfill = 0, TP = 300; float tin[TB * 2] = {}, tout[MAXM][TB] = {}, tout2[TB] = {}; float micOut[MAXM][BLK]; float emEnv[MAXE] = {}; u32 nrs = 99; float lim = 1; float peakL = 0, peakR = 0; float load = 0;
    // transport
    Song song; bool playing = false, loop = true; double pos = 0; size_t cur = 0; std::vector<SEv> live; std::vector<EarlySpec*> binE; std::vector<TailSpec*> binT; std::thread irTh; std::atomic<bool> quit{ false }; std::atomic<int> irBusy{ 0 }; std::vector<float> clipBuf[2]; size_t clipPos = 0; bool rec = false; std::vector<float> recL, recR;

    Engine(int workers) { InitializeCriticalSection(&cs); room = ROOMS[1].r; fr.assign((size_t)MAXE * PARTS * BIN, 0); fi = fr; tr.assign((size_t)TP * TBIN, 0); ti = tr; if (workers) pool.start(workers); }
    ~Engine() { quit = true; if (irTh.joinable()) irTh.join(); for (int e = 0; e < MAXE; e++) for (int m = 0; m < MAXM; m++) { delete cuE[e][m]; delete nxE[e][m].load(); } for (int m = 0; m < MAXM; m++) { delete cuT[m]; delete nxT[m].load(); } for (auto* p : binE) delete p; for (auto* p : binT) delete p; DeleteCriticalSection(&cs); }
    struct Lock { CRITICAL_SECTION* c; Lock(Engine& e) : c(&e.cs) { EnterCriticalSection(c); } ~Lock() { LeaveCriticalSection(c); } };

    void slots() { int s = 0; for (auto& i : inst) { i->slot = s; s += (int)i->em.size(); } ver++; }
    int emCount() const { int s = 0; for (auto& i : inst) s += (int)i->em.size(); return s; }
    Inst* add(const Object& o) { std::unique_ptr<Inst> n(new Inst(o, nextId++, mat)); Lock l(*this); if (emCount() + (int)n->em.size() > MAXE) return 0; inst.push_back(std::move(n)); slots(); return inst.back().get(); }
    void remove(Inst* p) { std::unique_ptr<Inst> dead; { Lock l(*this); for (size_t i = 0; i < inst.size(); i++) if (inst[i].get() == p) { dead = std::move(inst[i]); inst.erase(inst.begin() + i); break; } slots(); } }
    void clearScene() { std::vector<std::unique_ptr<Inst>> dead; { Lock l(*this); dead.swap(inst); mic.clear(); slots(); } }
    void setSong(const Song& s) { Lock l(*this); song = s; cur = 0; pos = 0; for (auto& i : inst) i->send(0, EV_PANIC, 0, 0); }
    void play(bool on) { Lock l(*this); playing = on; for (auto& i : inst) if (i->o.kind == K_VOICE) i->send(0, EV_CTL, on ? 10.0f : 11.0f, (float)pos); if (!on) quietAll(); }
    void quietAll() { for (auto& i : inst) { if (isKit(i->o.kind)) continue; for (int n = 21; n < 109; n++) i->send(0, EV_OFF, (float)n, 0); i->send(0, EV_PEDAL, 0, 0); } }
    void seek(double t) { Lock l(*this); pos = t; cur = 0; while (cur < song.ev.size() && song.ev[cur].t < t) cur++; quietAll(); if (playing) for (auto& i : inst) if (i->o.kind == K_VOICE) i->send(0, EV_CTL, 10, (float)t); }
    void liveEv(int id, int type, float a, float b) { Lock l(*this); SEv e = { 0, -1 - id, type, a, b }; live.push_back(e); }

    // ---- impulse responses
    struct Snap { Room r; std::vector<SrcDesc> s; std::vector<MicDesc> m; };
    Snap snap() { Lock l(*this); Snap s; s.r = room; for (auto& i : inst) for (size_t k = 0; k < i->em.size(); k++) { SrcDesc d = { i->emPos((int)k), rotY(i->em[k].dir, i->o.yaw), i->em[k].dirType, i->em[k].size }; vec3& p = d.pos; p.x = clampf(p.x, 0.05f, room.w - 0.05f); p.y = clampf(p.y, 0.05f, room.h - 0.05f); p.z = clampf(p.z, 0.05f, room.d - 0.05f); s.s.push_back(d); } for (auto& m : mic) { MicDesc d = { V(clampf(m.pos.x, 0.03f, room.w - 0.03f), clampf(m.pos.y, 0.03f, room.h - 0.03f), clampf(m.pos.z, 0.03f, room.d - 0.03f)), dirOf(m.yaw, m.pitch), m.type, m.pat }; s.m.push_back(d); } return s; }
    static EarlySpec* pairSpec(const Snap& s, const RoomStats& st, int e, int m) { std::vector<float> h; earlyIR(s.r, st, s.s[e], s.m[m], h); return makeEarly(fftConv(h, micFir(s.m[m].type), EARLY)); }
    static TailSpec* tailSpec(const Snap& s, const RoomStats& st, int m) { std::vector<float> h; tailIR(s.r, st, s.m[m], (u32)m + 1, h); if (h.empty()) return new TailSpec; return makeTail(fftConv(h, micFir(s.m[m].type), h.size())); }
    int updateIR(int threads, int budget) {   // rebuild whatever changed; returns how many are still waiting
        Snap s = snap(); RoomStats st = roomStats(s.r); u32 rh = hashB(&s.r, sizeof s.r, 2166136261u); struct J { int e, m; u32 k; }; std::vector<J> j; for (size_t m = 0; m < s.m.size(); m++) { u32 mh = hashB(&s.m[m], sizeof(MicDesc), rh); struct { Room r; int t, p; } tk = { s.r, s.m[m].type, s.m[m].pat }; u32 th = hashB(&tk.t, 8, rh) | 1; if (keyT[m] != th) { J x = { -1, (int)m, th }; j.push_back(x); } for (size_t e = 0; e < s.s.size(); e++) { u32 k = hashB(&s.s[e], sizeof(SrcDesc), mh) | 1; if (keyE[e][m] != k) { J x = { (int)e, (int)m, k }; j.push_back(x); } } }
        int n = tmin((int)j.size(), budget); irBusy = (int)j.size(); if (!n) return 0; parFor(n, threads, [&](int i) { const J& x = j[i]; if (x.e < 0) { delete nxT[x.m].exchange(tailSpec(s, st, x.m)); keyT[x.m] = x.k; } else { delete nxE[x.e][x.m].exchange(pairSpec(s, st, x.e, x.m)); keyE[x.e][x.m] = x.k; } }); return (int)j.size() - n;
    }
    void startIR() { irTh = std::thread([this] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); while (!quit) { int left = updateIR(4, 48); { std::vector<EarlySpec*> a; std::vector<TailSpec*> b; { Lock l(*this); a.swap(binE); b.swap(binT); } for (auto* p : a) delete p; for (auto* p : b) delete p; } if (!left) Sleep(12); } }); }

    // ---- one block of 256 samples. Optional: raw microphone signals (after gain), for multitrack recording
    void block(float* L, float* R) {
        Lock lk(*this); const int ne = tmin(emCount(), MAXE), nm = tmin((int)mic.size(), MAXM);
        for (auto& e : live) for (auto& i : inst) if (-1 - (int)i->id == e.kind) i->send(0, e.type, e.a, e.b); live.clear();
        if (playing) { double end = pos + BLK * (double)TS; for (;;) { while (cur < song.ev.size() && song.ev[cur].t < end) { const SEv& e = song.ev[cur++]; int at = clampi((int)((e.t - pos) * SR), 0, BLK - 1); for (auto& i : inst) if (i->o.kind == e.kind) i->send(at, e.type, e.a, e.b); } if (end >= song.len && song.len > 0) { if (!loop) { playing = false; break; } pos -= song.len; end -= song.len; cur = 0; for (auto& i : inst) if (i->o.kind == K_VOICE) i->send(0, EV_CTL, 10, 0); continue; } break; } pos = end; }
        std::vector<Part*> pv; std::vector<Inst*> pi; for (auto& i : inst) for (auto& p : i->parts) { pv.push_back(p.get()); pi.push_back(i.get()); } if (!pv.empty()) pool.run((int)pv.size(), [&](int i) { pv[i]->block(); });
        fdl = (fdl + PARTS - 1) % PARTS; float tb[BLK] = {}; std::vector<Inst*> ei(ne); std::vector<int> ek(ne); { int e = 0; for (auto& i : inst) for (size_t k = 0; k < i->em.size() && e < ne; k++, e++) { ei[e] = i.get(); ek[e] = (int)k; } }
        for (int e = 0; e < ne; e++) { const EmDesc& d = ei[e]->em[ek[e]]; Part* p = ei[e]->parts[d.part].get(); float g = ei[e]->o.on ? dbToLin(ei[e]->o.level) : 0; for (int i = 0; i < BLK; i++) p->out[d.ch][i] *= g; emEnv[e] = p->env * g; float df = 0; for (int b = 3; b < 7; b++) df += DIRS[d.dirType].back[b] * 0.25f; df = expf(-0.11513f * df * 0.55f); if (!p->quiet) for (int i = 0; i < BLK; i++) tb[i] += p->out[d.ch][i] * df; }
        if (ne) pool.run(ne, [&](int e) { const EmDesc& d = ei[e]->em[ek[e]]; const float* x = ei[e]->parts[d.part]->out[d.ch]; float en = 0; for (int i = 0; i < BLK; i++) en += x[i] * x[i] + prev[e][i] * prev[e][i]; nz[e][fdl] = en > 1e-16f; if (nz[e][fdl]) { Cx a[BLK * 2]; for (int i = 0; i < BLK; i++) { a[i].r = prev[e][i]; a[i].i = 0; a[BLK + i].r = x[i]; a[BLK + i].i = 0; } fftOf(BLK * 2).run(a, false); float *re = &fr[((size_t)e * PARTS + fdl) * BIN], *im = &fi[((size_t)e * PARTS + fdl) * BIN]; for (int k = 0; k <= BLK; k++) { re[k] = a[k].r; im[k] = a[k].i; } } memcpy(prev[e], x, BLK * 4); });
        for (int e = ne; e < MAXE; e++) nz[e][fdl] = false;
        memcpy(tin + TB + tfill, tb, sizeof tb); int tplay = tfill; tfill += BLK; bool tnew = tfill == TB; if (tnew) { tfdl = (tfdl + TP - 1) % TP; std::vector<Cx> a(TB * 2); for (int i = 0; i < TB * 2; i++) { a[i].r = tin[i]; a[i].i = 0; } fftOf(TB * 2).run(a.data(), false); for (int k = 0; k <= TB; k++) { tr[(size_t)tfdl * TBIN + k] = a[k].r; ti[(size_t)tfdl * TBIN + k] = a[k].i; } memmove(tin, tin + TB, TB * 4); tfill = 0; }
        std::vector<EarlySpec*> dead[MAXM]; TailSpec* deadT[MAXM] = {};
        if (nm) pool.run(nm, [&](int m) {
            __declspec(align(32)) float yr[2][BIN], yi[2][BIN]; memset(yr, 0, sizeof yr); memset(yi, 0, sizeof yi); bool sw = false; EarlySpec* old[MAXE]; for (int e = 0; e < ne; e++) { old[e] = cuE[e][m]; EarlySpec* n = nxE[e][m].exchange(0); if (n) { cuE[e][m] = n; dead[m].push_back(old[e]); sw = true; } }
            for (int e = 0; e < ne; e++) for (int v = 0; v < (sw ? 2 : 1); v++) { const EarlySpec* s = v ? old[e] : cuE[e][m]; if (!s) continue; for (int p = s->first; p < s->last; p++) { int q = (fdl + p) % PARTS; if (!nz[e][q]) continue; size_t o = ((size_t)e * PARTS + q) * BIN; cmac(yr[v], yi[v], &fr[o], &fi[o], &s->re[p * BIN], &s->im[p * BIN], BIN); } }
            Cx a[BLK * 2]; auto inv = [&](int v) { for (int k = 0; k <= BLK; k++) { a[k].r = yr[v][k]; a[k].i = yi[v][k]; if (k && k < BLK) { a[BLK * 2 - k].r = yr[v][k]; a[BLK * 2 - k].i = -yi[v][k]; } } fftOf(BLK * 2).run(a, true); }; float* o = micOut[m]; inv(0); for (int i = 0; i < BLK; i++) o[i] = a[BLK + i].r; if (sw) { inv(1); for (int i = 0; i < BLK; i++) o[i] = lerpf(a[BLK + i].r, o[i], (i + 0.5f) / BLK); }
            for (int i = 0; i < BLK; i++) o[i] += tout[m][tplay + i];
            if (tnew) { TailSpec* n = nxT[m].exchange(0); if (n) { deadT[m] = cuT[m]; cuT[m] = n; } const TailSpec* s = cuT[m]; if (s && s->parts) { static thread_local std::vector<float> R, I; static thread_local std::vector<Cx> c; R.assign(TBIN, 0); I.assign(TBIN, 0); c.resize(TB * 2); for (int p = 0; p < s->parts && p < TP; p++) { size_t q = (size_t)((tfdl + p) % TP) * TBIN; cmac(R.data(), I.data(), &tr[q], &ti[q], &s->re[(size_t)p * TBIN], &s->im[(size_t)p * TBIN], TBIN); } for (int k = 0; k <= TB; k++) { c[k].r = R[k]; c[k].i = I[k]; if (k && k < TB) { c[TB * 2 - k].r = R[k]; c[TB * 2 - k].i = -I[k]; } } fftOf(TB * 2).run(c.data(), true); for (int i = 0; i < TB; i++) tout[m][i] = c[TB + i].r; } else memset(tout[m], 0, sizeof tout[m]); }
        });
        for (int m = 0; m < nm; m++) { for (auto* p : dead[m]) if (p) binE.push_back(p); if (deadT[m]) binT.push_back(deadT[m]); }
        memset(L, 0, BLK * 4); memset(R, 0, BLK * 4); bool solo = false; for (auto& m : mic) solo |= m.solo;
        for (int m = 0; m < nm; m++) { Mic& c = mic[m]; float g = dbToLin(c.gain) / 20.0f, ns = 2e-5f * dbToLin((float)MICS[c.type].noise) * 1.7f, pk = 0; float* o = micOut[m]; for (int i = 0; i < BLK; i++) { float x = (o[i] + rndS(nrs) * ns) * g; o[i] = x; pk = tmax(pk, fabsf(x)); } c.meter = tmax(pk, c.meter * 0.94f); c.peak = tmax(c.peak, pk); if (c.mute || (solo && !c.solo)) continue; float a = (c.pan + 1) * PI / 4, l = cosf(a) * 1.2f, r = sinf(a) * 1.2f; for (int i = 0; i < BLK; i++) { L[i] += o[i] * l; R[i] += o[i] * r; } }
        float mg = dbToLin(master); peakL *= 0.94f; peakR *= 0.94f; for (int i = 0; i < BLK; i++) { L[i] *= mg; R[i] *= mg; if (clipPos < clipBuf[0].size()) { L[i] = clipBuf[0][clipPos]; R[i] = clipBuf[1][clipPos]; clipPos++; } float p = tmax(fabsf(L[i]), fabsf(R[i])); float want = p > 0.95f ? 0.95f / p : 1; lim = want < lim ? want : lim + (1 - lim) * 0.0002f; L[i] *= lim; R[i] *= lim; peakL = tmax(peakL, fabsf(L[i])); peakR = tmax(peakR, fabsf(R[i])); }
        if (rec && recL.size() < (size_t)SR * 1800) { recL.insert(recL.end(), L, L + BLK); recR.insert(recR.end(), R, R + BLK); }
    }
    void setLevels() { Lock l(*this); for (auto& m : mic) { if (m.peak > 1e-5f) m.gain = clampf(m.gain + linToDb(0.25f / m.peak), -30, 60); m.peak = 0; } }
};

// ---- WASAPI shared mode output, event driven
#include <mmdeviceapi.h>
#include <audioclient.h>
struct AudioOut {
    std::thread th; std::atomic<bool> quit{ false }; std::atomic<bool> ok{ false }; Engine* e = 0; float ms = 0;
    void start(Engine* en) { e = en; th = std::thread([this] { while (!quit) { run(); for (int i = 0; i < 20 && !quit; i++) Sleep(50); } }); }
    void stop() { quit = true; if (th.joinable()) th.join(); }
    void run() {
        static const GUID cEnum = { 0xBCDE0395,0xE52F,0x467C,{0x8E,0x3D,0xC4,0x57,0x92,0x91,0x69,0x2E} }, iEnum = { 0xA95664D2,0x9614,0x4F35,{0xA7,0x46,0xDE,0x8D,0xB6,0x36,0x17,0xE6} }, iClient = { 0x1CB9AD4C,0xDBFA,0x4c32,{0xB1,0x78,0xC2,0xF5,0x68,0xA7,0x03,0xB2} }, iRender = { 0xF294ACFC,0x3146,0x4483,{0xA7,0xBF,0xAD,0xDC,0xA7,0xC2,0x60,0xE2} };
        CoInitializeEx(0, COINIT_MULTITHREADED); IMMDeviceEnumerator* en = 0; IMMDevice* d = 0; IAudioClient* c = 0; IAudioRenderClient* r = 0; HANDLE ev = CreateEventA(0, FALSE, FALSE, 0); UINT32 cap = 0; WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_IEEE_FLOAT; f.nChannels = 2; f.nSamplesPerSec = SR; f.wBitsPerSample = 32; f.nBlockAlign = 8; f.nAvgBytesPerSec = SR * 8;
        bool g = SUCCEEDED(CoCreateInstance(cEnum, 0, CLSCTX_ALL, iEnum, (void**)&en)) && SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &d)) && SUCCEEDED(d->Activate(iClient, CLSCTX_ALL, 0, (void**)&c)) && SUCCEEDED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, 0x00040000 | 0x80000000 | 0x08000000, 200000, 0, &f, 0)) && SUCCEEDED(c->SetEventHandle(ev)) && SUCCEEDED(c->GetBufferSize(&cap)) && SUCCEEDED(c->GetService(iRender, (void**)&r));
        if (g) {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); _mm_setcsr(_mm_getcsr() | 0x8040); c->Start(); ok = true; float L[BLK], R[BLK]; int have = 0, at = 0; const int want = tmin((int)cap, 1100); ms = want * 1000.0f / SR; LARGE_INTEGER fq, a, b; QueryPerformanceFrequency(&fq);
            while (!quit) { WaitForSingleObject(ev, 200); UINT32 pad = 0; if (FAILED(c->GetCurrentPadding(&pad))) break; int n = want - (int)pad; if (n <= 0) continue; BYTE* o; if (FAILED(r->GetBuffer(n, &o))) break; float* x = (float*)o; for (int i = 0; i < n; i++) { if (!have) { QueryPerformanceCounter(&a); e->block(L, R); QueryPerformanceCounter(&b); float t = (float)((b.QuadPart - a.QuadPart) / (double)fq.QuadPart) * SR / BLK; e->load += (t - e->load) * 0.05f; have = BLK; at = 0; } x[i * 2] = L[at]; x[i * 2 + 1] = R[at]; at++; have--; } r->ReleaseBuffer(n, 0); }
            c->Stop(); ok = false;
        }
        if (r) r->Release(); if (c) c->Release(); if (d) d->Release(); if (en) en->Release(); CloseHandle(ev); CoUninitialize();
    }
};
