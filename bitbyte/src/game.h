// game.h - the rules: biting, chewing, what the computers do about it, the eight floors. No drawing in here (see scene.h).
#pragma once
#include "vox.h"
#include "audio.h"
#include <memory>

// ------------------------------------------------------------------ numbers worth changing
struct FloorDef { const char* name; const char* hint; float W, D, scale, secs; u32 carpet, wall; vec3 lamp; int n[KINDS]; };      // n: how many of each kind
static const FloorDef FLOORS[8] = {
    { "SPARE ROOM",     "HOLD TO OPEN WIDE. LET GO TO BITE.",             5.0f, 4.6f, 0.60f,  60, 0x6d5f7c, 0x8a7f73, { 1.00f, 0.62f, 0.34f }, { 3, 0, 0, 0, 0, 0, 0, 0 } },
    { "ACCOUNTS",       "THEY BITE BACK WHILE PLUGGED IN. BITE THE CORD.", 7.0f, 6.0f, 0.62f, 115, 0x3f5a63, 0x77827c, { 0.55f, 0.80f, 0.74f }, { 0, 5, 0, 0, 0, 0, 0, 0 } },
    { "REMOTE WORK",    "LAPTOPS RUN. SPIT A MOUTHFUL TO STUN ONE.",      8.0f, 7.0f, 0.66f, 100, 0x5b5a3c, 0x857a5c, { 0.95f, 0.76f, 0.40f }, { 1, 2, 5, 0, 0, 0, 0, 0 } },
    { "BREAK ROOM",     "NOT EVERYTHING WITH A WINDOW IS A COMPUTER.",    7.6f, 7.0f, 0.70f, 105, 0x7a4b45, 0x8f8a80, { 0.90f, 0.86f, 0.70f }, { 2, 3, 2, 0, 0, 0, 0, 4 } },
    { "GAMES DIVISION", "THE FANS BLOW YOU BACK. COME IN FROM BEHIND.",   8.4f, 7.6f, 0.78f, 100, 0x33304f, 0x3b3950, { 0.62f, 0.36f, 0.95f }, { 0, 1, 2, 4, 0, 0, 0, 0 } },
    { "SERVER ROOM",    "EAT THE BOTTOM AND THE TOP COMES DOWN.",         9.0f, 8.4f, 0.95f, 120, 0x39464d, 0x4a565c, { 0.40f, 0.72f, 0.95f }, { 0, 0, 2, 0, 5, 0, 0, 1 } },
    { "THE ARCHIVE",    "PUNCH CARDS CAN BE EATEN OUT OF THE AIR.",      10.0f, 9.0f, 1.10f, 115, 0x6b4a35, 0x6e6250, { 1.00f, 0.66f, 0.36f }, { 2, 2, 0, 0, 1, 4, 0, 1 } },
    { "THE BASEMENT",   "THE CORE IS BEHIND ITS FACE.",                  12.0f, 11.0f, 1.35f, 150, 0x40383a, 0x554746, { 1.00f, 0.34f, 0.22f }, { 0, 0, 3, 0, 1, 0, 1, 0 } },
};
enum Up { U_JAW, U_ENAMEL, U_THROAT, U_CHEEKS, U_LEGS, U_RUBBER, U_SPIT, UPS };
static const struct { const char *name, *what; } UPINFO[UPS] = { { "WIDER JAW", "BIGGER BITES" }, { "ENAMEL", "BITE THROUGH STEEL" }, { "OPEN THROAT", "SWALLOW FASTER" }, { "CHEEKS", "HOLD MORE IN YOUR MOUTH" }, { "FAST LEGS", "RUN AND LUNGE FASTER" }, { "RUBBER GUMS", "SHOCKS COST FEWER TEETH" }, { "COLD SPIT", "STUNS FOR LONGER, WASTES NOTHING" } };
static const int TEETH = 16; static const float EATEN = 0.28f, EATEN_CORELESS = 0.48f;      // a computer falls apart once only this much of it is left, sooner without its core

struct Input { float x = 0, z = 0, dyaw = 0, dpitch = 0; bool bite = false, spit = false, lunge = false; };
struct Static { vec3 c, h; bool desk; };
struct Crumb { vec3 p, v; u32 col; float size, life; bool suck; int mat; };
struct Shot { vec3 p, v; float life, size, spin; bool mine; };      // mine: spat by you. Otherwise a punch card
struct Zap { vec3 a, b; float t; u32 seed; };
enum Mood { MD_IDLE, MD_SCARED, MD_ANGRY, MD_CHARGE, MD_OFF, MD_STUN };

struct Comp;
struct Thing { Vox v; Mesh mesh; vec3 pos = { 0, 0, 0 }, vel = { 0, 0, 0 }, lo = { 0, 0, 0 }, hi = { 0, 0, 0 }; float yaw = 0, tilt = 0, spin = 0, flash = 0; int cnt = 0, comp = -1, slot = 0; bool chunk = false, gone = false, falling = false; float shiver = 0; };      // lo, hi: what is left of it, in its own space
struct Comp {
    int kind = 0, total = 0, left = 0, main = -1, stage = 0; bool dead = false, live = true, plugged = false, core = true, seen = false, fallsApart = false; Mood mood = MD_IDLE; vec3 cord[16], outlet = { 0, 0, 0 }; float stun = 0, cool = 1, charge = 0, near_ = 0, sinceBite = 99, run = 0, rest = 0, leap = 0, gust = 0, regen = 0, heading = 0; std::vector<u32> bitten; std::vector<u8> orig;
    bool food() const { return kind != K_OVEN; }
};
enum State { TITLE, PLAY, PICK, DEAD, ENDING };

struct Game {
    State st = TITLE; int fl = 0, reached = 0, up[UPS] = {}, savedUp[8][UPS] = {}, offer[3] = {}, picks = 3; double bytes = 0, best = 0, floorBytes = 0; Audio* A = 0; std::string path; u32 seed = 1;
    std::vector<std::unique_ptr<Thing>> T; std::vector<Comp> K; std::vector<Static> S; std::vector<Crumb> cr; std::vector<Shot> sh; std::vector<Zap> zp; bool slotUsed[96] = {};
    vec3 pos = { 0, 0, 0 }, vel = { 0, 0, 0 }; float yaw = 0, pitch = 0, s = 0.6f, bob = 0, clock = 0, time = 0, stT = 0; int teeth = TEETH; bool toothOut[TEETH] = {}, toothGold[TEETH] = {};
    float open = 0, snapT = 9, fill = 0, stock = 0, shake = 0, hurtT = 9, sick = 0, spicy = 0, lungeT = 0, lungeCd = 0, stopT = 0, chewT = 0, airT = 0; bool held = false, spitWas = false, lungeWas = false; vec3 aim = { 0, 0, 0 }; bool aimHit = false; u32 lastCrunch = 0;
    std::string msg, sub; float msgT = 0; int bites = 0, lost = 0, endBites = 0; float endX[8], endY[8]; std::string pcName = "THIS ONE"; const char* why = "";

    const FloorDef& F() const { return FLOORS[fl]; }
    vec3 eye() const { return pos + V(0, s * 0.92f + sinf(bob * 2) * 0.012f * s, 0); }
    vec3 look() const { return dirFrom(yaw, pitch); }
    float reach() const { return s * 1.55f; }
    float biteR() const { return s * 0.195f * (1 + 0.17f * up[U_JAW]) * (0.8f + 0.2f * teeth / TEETH); }
    float speed() const { return (1.35f + 1.25f * s) * (1 + 0.13f * up[U_LEGS]) * (spicy > 0 ? 1.5f : 1.0f) * (fill > 0.98f ? 0.88f : 1.0f); }
    void snd(int id, float g, float rate = 1, float pan = 0) { if (A) A->play(id, g, rate, pan); }
    void sndAt(int id, vec3 p, float g, float rate = 1) { vec3 d = p - eye(); float l = len(d); snd(id, g / (1 + l * l * 0.12f / (s * s)), rate, clampf(dot(norm(d), norm(cross(look(), UP))), -1, 1) * 0.7f); }
    void say(const char* a, const char* b = "", float t = 3) { msg = a; sub = b; msgT = t; }

    // ---------------------------------------------------------------- building a floor
    int newSlot() { for (int i = 0; i < 90; i++) if (!slotUsed[i]) { slotUsed[i] = true; return i; } return -1; }
    void bounds(Thing& t) { int a[3] = { 999, 999, 999 }, b[3] = { -1, -1, -1 }; t.cnt = 0; const Vox& v = t.v; for (int z = 0; z < v.nz; z++) for (int y = 0; y < v.ny; y++) for (int x = 0; x < v.nx; x++) if (v.m[v.at(x, y, z)]) { t.cnt++; a[0] = tmin(a[0], x); a[1] = tmin(a[1], y); a[2] = tmin(a[2], z); b[0] = tmax(b[0], x); b[1] = tmax(b[1], y); b[2] = tmax(b[2], z); } if (!t.cnt) { t.lo = t.hi = V(0, 0, 0); return; } t.lo = V((a[0] - v.nx * 0.5f) * v.vs, a[1] * v.vs, (a[2] - v.nz * 0.5f) * v.vs); t.hi = V((b[0] + 1 - v.nx * 0.5f) * v.vs, (b[1] + 1) * v.vs, (b[2] + 1 - v.nz * 0.5f) * v.vs); }
    static vec3 toWorld(const Thing& t, vec3 p) { float c = cosf(t.tilt), q = sinf(t.tilt); return rotY(V(p.x, p.y * c - p.z * q, p.y * q + p.z * c), t.yaw) + t.pos; }
    static vec3 toLocalDir(const Thing& t, vec3 p) { p = rotY(p, -t.yaw); float c = cosf(-t.tilt), q = sinf(-t.tilt); return V(p.x, p.y * c - p.z * q, p.y * q + p.z * c); }
    static vec3 toLocal(const Thing& t, vec3 p) { return toLocalDir(t, p - t.pos); }
    static vec3 middle(const Thing& t) { return toWorld(t, (t.lo + t.hi) * 0.5f); }

    // parts that hold on to nothing. Fills lab with a part number per voxel; returns the parts that are not held up
    struct Part { int n, ylo; std::vector<int> cells; };
    static std::vector<Part> loose(const Vox& v) {
        static std::vector<int> lab, q; lab.assign(v.m.size(), -1); std::vector<Part> P; int low = 9999; const int st[3] = { 1, v.nx, v.nx * v.ny };
        for (int i = 0; i < (int)v.m.size(); i++) { if (!v.m[i] || lab[i] >= 0) continue; int id = (int)P.size(); P.push_back({ 0, 9999, {} }); q.clear(); q.push_back(i); lab[i] = id; for (size_t h = 0; h < q.size(); h++) { int c = q[h], x = c % v.nx, y = c / v.nx % v.ny, z = c / st[2]; P[id].ylo = tmin(P[id].ylo, y); int p[3] = { x, y, z }, d[3] = { v.nx, v.ny, v.nz }; for (int a = 0; a < 3; a++) for (int g = -1; g <= 1; g += 2) if (p[a] + g >= 0 && p[a] + g < d[a]) { int e = c + g * st[a]; if (v.m[e] && lab[e] < 0) { lab[e] = id; q.push_back(e); } } } P[id].n = (int)q.size(); P[id].cells = q; low = tmin(low, P[id].ylo); }
        // big enough parts that reach the lowest layer stand; if only crumbs do, the largest part becomes the thing itself
        int big = -1; for (int i = 0; i < (int)P.size(); i++) if (big < 0 || P[i].n > P[big].n) big = i; bool stands = big >= 0 && P[big].ylo == low; std::vector<Part> out; for (int i = 0; i < (int)P.size(); i++) if (i != big && (P[i].ylo != low || (!stands && P[i].n < P[big].n / 6))) out.push_back(std::move(P[i])); return out;
    }
    int addComp(int kind, vec3 p, float yw) {
        int id = (int)K.size(); K.push_back(Comp()); Comp& c = K[id]; c.kind = kind; T.emplace_back(new Thing()); Thing& t = *T.back(); c.main = (int)T.size() - 1; t.comp = id; t.pos = p; t.yaw = yw; t.slot = newSlot(); makeVox(kind, t.v, seed + id * 5 + fl); for (Part& q : loose(t.v)) for (int i : q.cells) t.v.m[i] = 0; bounds(t); t.v.build(t.mesh); c.total = c.left = t.cnt; c.orig = t.v.m; c.heading = yw; c.cool = 1 + rnd(0, 1.5f);
        c.plugged = kind != K_LAPTOP && kind != K_MICRO && kind != K_BOSS; /* the mainframe is wired into the building */ if (c.plugged) {
            vec3 b = toWorld(t, V(0, 0.05f, t.hi.z)); float W = F().W * 0.5f, D = F().D * 0.5f, dl = b.x + W, dr = W - b.x, df = b.z + D, db = D - b.z, m = tmin(tmin(dl, dr), tmin(df, db)); c.outlet = m == dl ? V(-W + 0.02f, 0.16f, b.z + 0.35f) : m == dr ? V(W - 0.02f, 0.16f, b.z - 0.35f) : m == df ? V(b.x + 0.35f, 0.16f, -D + 0.02f) : V(b.x - 0.35f, 0.16f, D - 0.02f);
            vec3 o = c.outlet, side = norm(cross(flat(o - b), UP)); for (int i = 0; i < 16; i++) { float u = i / 15.0f; vec3 q = mix(b, o, u) + side * (sinf(u * PI * 2.4f + id) * 0.10f * sinf(u * PI)); float drop = smooth(0, 0.16f, u) * smooth(1, 0.93f, u); q.y = lerpf(u < 0.5f ? b.y : o.y, 0.014f, drop); c.cord[i] = q; }
        }
        return id;
    }
    bool freeSpot(float x, float z, float r) { if (len(V(x, 0, z) - flat(pos)) < 1.1f + r) return false; for (auto& t : T) if (len(flat(t->pos) - V(x, 0, z)) < r + 0.5f * len(flat(t->hi - t->lo)) + 0.42f * s + 0.12f) return false; return true; }
    void startFloor(int f) {
        fl = f; s = F().scale; seed = 77 + f * 131; g_rng = seed * 2654435761u + 5; T.clear(); K.clear(); S.clear(); cr.clear(); sh.clear(); zp.clear(); memset(slotUsed, 0, sizeof slotUsed); st = PLAY; stT = 0; time = 0; clock = F().secs; teeth = TEETH; memset(toothOut, 0, sizeof toothOut); memset(toothGold, 0, sizeof toothGold); fill = stock = open = shake = sick = spicy = lungeT = lungeCd = stopT = 0; snapT = hurtT = 9; held = true; floorBytes = 0; bites = lost = 0; vel = V(0, 0, 0);
        float W = F().W * 0.5f, D = F().D * 0.5f; pos = V(0, 0, D - 0.55f); yaw = 0; pitch = -0.12f; T.reserve(96); K.reserve(48); if (F().n[K_BOSS]) addComp(K_BOSS, V(0, 0, -D + 1.7f), PI);
        for (int k = KINDS - 1; k >= 0; k--) for (int i = 0; k != K_BOSS && i < F().n[k]; i++) {
            static const float RAD[KINDS] = { 0.24f, 0.32f, 0.22f, 0.32f, 0.33f, 0.34f, 1.6f, 0.30f }; float r = RAD[k]; for (int tr = 0; tr < 900; tr++) {
                float gap = tr < 500 ? 0.22f : 0.0f, x = rnd(-W + r + 0.30f, W - r - 0.30f), z = rnd(-D + r + 0.30f, D - r - 0.75f); if (!freeSpot(x, z, r + gap)) continue; bool desk = k == K_MICRO || k == K_OVEN || (k == K_DESK && i % 2); vec3 toC = norm(V(-x, 0, 0.4f - z) + V(rnd(-1, 1), 0, rnd(-1, 1)) * 0.8f); float yw = yawOf(toC), h = desk ? s * 0.34f : 0; if (desk) yw = roundf(yw / (PI / 2)) * (PI / 2);
                if (desk) S.push_back({ V(x, h * 0.5f, z), V(r + 0.08f, h * 0.5f, r + 0.08f), true }); addComp(k, V(x, h, z), yw); break;
            }
        }
        // screens look along dirFrom(yaw): the front of a model is its own -z
        if (!F().n[K_BOSS]) for (Comp& c : K) c.heading = T[c.main]->yaw; else { T[K[0].main]->yaw = PI; }
        say(F().name, F().hint, 5.5f); snd(S_BOOT, 0.35f); memcpy(savedUp[f], up, sizeof up); reached = tmax(reached, f);
    }
    int foodLeft() const { int n = 0; for (const Comp& c : K) n += c.food() && !c.dead; return n; }

    // ---------------------------------------------------------------- eating
    void crumb(vec3 p, vec3 v, u32 col, float size, float life, bool suck, int mat = M_MATTE) { if (cr.size() < 1500) cr.push_back({ p, v, col, size, life, suck, mat }); }
    void gain(double b) { bytes += b; floorBytes += b; }
    void loseTeeth(int n, const char* what) {
        if (st != PLAY || hurtT < 0.8f) return; hurtT = 0; /* a moment of peace after each hit */ shake = tmax(shake, 0.5f); lost += n; snd(S_HURT, 0.9f); snd(S_TOOTH, 0.6f, rnd(0.9f, 1.1f)); vec3 f = look(), r = norm(cross(f, UP)); static const int ORDER[TEETH] = { 3, 12, 5, 10, 1, 14, 4, 11, 6, 9, 2, 13, 0, 15, 7, 8 };
        for (int i = 0; i < TEETH && n > 0; i++) { int k = ORDER[i]; if (toothOut[k]) continue; toothOut[k] = true; toothGold[k] = false; teeth--; n--; crumb(eye() + f * 0.25f * s + r * ((k % 8 - 3.5f) * 0.03f), f * rnd(0.8f, 1.6f) + V(rnd(-.5f, .5f), rnd(0.8f, 1.8f), rnd(-.5f, .5f)), 0xf3ead2, 0.026f * s, 4, false, M_TOOTH); }
        if (teeth <= 0) { st = DEAD; stT = 0; why = what; snd(S_DOWN, 0.8f, 0.7f); }
    }
    void growTeeth(int n) { for (int k = 0; k < TEETH && n > 0; k++) if (toothOut[k]) { toothOut[k] = false; toothGold[k] = true; teeth++; n--; } }
    void updateLeft(int id) { Comp& c = K[id]; c.left = 0; for (auto& t : T) if (!t->gone && t->comp == id) c.left += t->cnt; if (!c.dead && (c.left < c.total * (c.core ? EATEN : EATEN_CORELESS) || (c.kind == K_BOSS && !c.core))) c.fallsApart = true; }
    void powerDown(Comp& c, vec3 at) { if (!c.live) return; c.live = false; c.charge = c.gust = 0; c.mood = MD_OFF; sndAt(S_DOWN, at, 0.7f, c.kind == K_BOSS ? 0.5f : rnd(0.9f, 1.15f)); }
    void crumble(int id) {      // what is left of it comes to you in crumbs
        Comp& c = K[id]; c.dead = true; vec3 at = middle(*T[c.main]); powerDown(c, at); int all = 0; for (auto& t : T) if (!t->gone && t->comp == id) all += t->cnt; int every = tmax(1, all / 170); double w = 0; u32 r = id * 77 + 5;
        for (auto& t : T) { if (t->gone || t->comp != id) continue; const Vox& v = t->v; int n = 0; for (int i = 0; i < (int)v.m.size(); i++) if (v.m[i]) { w += STUFF[v.m[i]].worth * v.vs * v.vs * v.vs; if (n++ % every) continue; vec3 p = toWorld(*t, V((i % v.nx + .5f - v.nx * .5f) * v.vs, (i / v.nx % v.ny + .5f) * v.vs, (i / v.nx / v.ny + .5f - v.nz * .5f) * v.vs)); crumb(p, norm(p - at + V(0, .1f, 0)) * (rnd01(r) * 1.4f) + V(0, rnd01(r) * 1.5f, 0), STUFF[v.m[i]].col, v.vs * tmin(2.6f, 1.0f + every * 0.03f), 1.2f + rnd01(r) * 0.8f, true, STUFF[v.m[i]].mat == M_METAL ? M_METAL : M_MATTE); } t->gone = true; if (t->slot >= 0) slotUsed[t->slot] = false; }
        gain(w * 1e6); snd(S_GULP, 0.9f, 0.85f); snd(S_CORE, 0.35f, 1.3f); int n = foodLeft(); if (n) { char b[64]; snprintf(b, sizeof b, n == 1 ? "%d COMPUTER LEFT" : "%d COMPUTERS LEFT", n); say(b, "", 1.8f); }
    }
    void breakLoose(int ti) {
        Thing& t = *T[ti]; for (Part& p : loose(t.v)) {
            Vox& v = t.v; Comp& c = K[t.comp]; int slot = p.n >= 60 && T.size() < 90 ? newSlot() : -1;
            if (slot < 0) { for (int i : p.cells) { if (rnd01(g_rng) < 24.0f / p.n) { vec3 q = toWorld(t, V((i % v.nx + .5f - v.nx * .5f) * v.vs, (i / v.nx % v.ny + .5f) * v.vs, (i / v.nx / v.ny + .5f - v.nz * .5f) * v.vs)); crumb(q, V(rnd(-.4f, .4f), rnd(0, .5f), rnd(-.4f, .4f)), STUFF[v.m[i]].col, v.vs, 2, false); } if (!t.chunk) c.bitten.push_back(i); v.m[i] = 0; } continue; }
            int a[3] = { 999, 999, 999 }, b[3] = { -1, -1, -1 }; for (int i : p.cells) { int q[3] = { i % v.nx, i / v.nx % v.ny, i / v.nx / v.ny }; for (int k = 0; k < 3; k++) { a[k] = tmin(a[k], q[k]); b[k] = tmax(b[k], q[k]); } }
            std::unique_ptr<Thing> u(new Thing()); u->v.size(b[0] - a[0] + 1, b[1] - a[1] + 1, b[2] - a[2] + 1, v.vs); u->v.phos = v.phos; u->v.sx0 = v.sx0 - a[0]; u->v.sx1 = v.sx1 - a[0]; u->v.sy0 = v.sy0 - a[1]; u->v.sy1 = v.sy1 - a[1]; for (int i : p.cells) { u->v.set(i % v.nx - a[0], i / v.nx % v.ny - a[1], i / v.nx / v.ny - a[2], v.m[i]); if (!t.chunk) c.bitten.push_back(i); v.m[i] = 0; }
            u->pos = toWorld(t, V(((a[0] + b[0] + 1) * .5f - v.nx * .5f) * v.vs, a[1] * v.vs, ((a[2] + b[2] + 1) * .5f - v.nz * .5f) * v.vs)); u->yaw = t.yaw; u->tilt = t.tilt; u->spin = rnd(-0.5f, 0.5f); u->comp = t.comp; u->chunk = true; u->falling = true; u->slot = slot; vec3 away = norm(flat(u->pos - pos)); u->vel = away * rnd(0.05f, 0.3f); bounds(*u); u->v.build(u->mesh); T.push_back(std::move(u));
        }
    }
    // first thing along a ray: 0 nothing, 1 a voxel, 2 a cord, 3 a punch card
    int cast(vec3 o, vec3 d, float far_, int& ti, vec3& at) const {
        float best = far_; int kind = 0; ti = -1;
        for (int i = 0; i < (int)T.size(); i++) {
            const Thing& t = *T[i]; if (t.gone) continue; vec3 p = toLocal(t, o), q = toLocalDir(t, d); float a = 0, b = best; const float *P = &p.x, *Q = &q.x, *L = &t.lo.x, *H = &t.hi.x; for (int k = 0; k < 3; k++) { float inv = 1 / (fabsf(Q[k]) < 1e-6f ? 1e-6f : Q[k]), u = (L[k] - P[k]) * inv, w = (H[k] - P[k]) * inv; a = tmax(a, tmin(u, w)); b = tmin(b, tmax(u, w)); } if (a > b) continue;
            const Vox& v = t.v; float st_ = v.vs * 0.45f; for (float u = a; u <= b + st_; u += st_) { vec3 w = p + q * u; int x = (int)floorf(w.x / v.vs + v.nx * .5f), y = (int)floorf(w.y / v.vs), z = (int)floorf(w.z / v.vs + v.nz * .5f); if (v.get(x, y, z)) { if (u < best) { best = u; kind = 1; ti = i; } break; } }
        }
        auto close = [&](vec3 c, float r) { float u = clampf(dot(c - o, d), 0, far_); return len(o + d * u - c) < r && u - r * 0.5f < best ? u : -1.0f; };
        for (int i = 0; i < (int)K.size(); i++) if (K[i].plugged) for (int j = 1; j < 16; j++) for (int h = 0; h < 3; h++) { float u = close(mix(K[i].cord[j - 1], K[i].cord[j], h / 3.0f), 0.085f * s); if (u >= 0) { best = u; kind = 2; ti = i; } }
        for (int i = 0; i < (int)sh.size(); i++) if (!sh[i].mine) { float u = close(sh[i].p, 0.24f * s); if (u >= 0) { best = u; kind = 3; ti = i; } } at = o + d * best; return kind;
    }
    // a mouth is wide: if the middle of the view points past something, look a little around it
    int castWide(vec3 o, vec3& d, float far_, int& ti, vec3& at) const {
        int k = cast(o, d, far_, ti, at); if (k) return k; vec3 r = norm(cross(d, UP)), u = cross(r, d), d0 = d; for (int ring = 1; ring <= 3; ring++) for (int i = 0; i < 8; i++) { float a = i * PI / 4 + ring * 0.39f; d = norm(d0 + (r * cosf(a) + u * sinf(a)) * (ring * 0.055f)); k = cast(o, d, far_, ti, at); if (k) return k; } d = d0; return 0;
    }
    void bite(float o) {
        snapT = 0; airT = 0; snd(S_SNAP, 0.55f, rnd(0.92f, 1.08f)); int ti; vec3 at, e = eye(), d = look(); int kind = castWide(e, d, reach(), ti, at);
        if (fill >= 1) { chewT = 0; snd(S_CHEW, 0.7f, rnd(0.85f, 1.1f)); swallow(0.13f); shake = tmax(shake, 0.08f); return; } if (!kind) { if (fill > 0) { swallow(0.06f); snd(S_CHEW, 0.45f, rnd(0.9f, 1.2f)); } return; }
        bites++; shake = tmax(shake, 0.18f); stopT = 0.035f;
        if (kind == 3) { vec3 p = sh[ti].p; sh[ti] = sh.back(); sh.pop_back(); snd(S_CHEW, 0.9f, 1.4f); gain(64); for (int i = 0; i < 8; i++) crumb(p, V(rnd(-1, 1), rnd(0, 1), rnd(-1, 1)), 0xe6d6a8, 0.014f * s, 0.8f, true); return; }
        if (kind == 2) { Comp& c = K[ti]; c.plugged = false; sndAt(S_UNPLUG, at, 1.0f); for (int i = 0; i < 14; i++) crumb(at, V(rnd(-1, 1), rnd(0.3f, 2), rnd(-1, 1)), 0xffd070, 0.008f, 0.5f, false, M_SPARK); powerDown(c, middle(*T[c.main])); if (c.kind != K_OVEN) say("UNPLUGGED", "", 1.2f); return; }
        Thing& t = *T[ti]; Comp& c = K[t.comp]; Vox& v = t.v; float R = biteR() * (0.55f + 0.45f * o), T_ = 1 + 0.38f * up[U_ENAMEL]; vec3 f = toLocalDir(t, d), r = toLocalDir(t, norm(cross(d, UP))), u = cross(r, f), m = toLocal(t, at + d * (R * 0.25f)); c.sinceBite = 0; c.seen = true; t.shiver = 0.35f;
        if (c.kind == K_OVEN) { sick = 3; fill = stock = 0; snd(S_BAD, 1); snd(S_METAL, 0.6f); say("THAT IS NOT A COMPUTER.", "", 2.6f); for (int i = 0; i < 26; i++) crumb(e + d * 0.2f, d * rnd(1, 2.4f) + V(rnd(-.6f, .6f), rnd(-.2f, .8f), rnd(-.6f, .6f)), i & 1 ? 0x8fa53a : 0xb5522f, 0.02f * s, 1.6f, false); loseTeeth(3, "YOU KEPT EATING THE MICROWAVE."); }
        int n = 0, metal = 0, hist[4] = {}, tough = 0; double w = 0; bool battery = false, core = false; int x0 = (int)((m.x - R * 1.3f) / v.vs + v.nx * .5f), x1 = (int)((m.x + R * 1.3f) / v.vs + v.nx * .5f) + 1, y0 = (int)((m.y - R * 1.3f) / v.vs), y1 = (int)((m.y + R * 1.3f) / v.vs) + 1, z0 = (int)((m.z - R * 1.3f) / v.vs + v.nz * .5f), z1 = (int)((m.z + R * 1.3f) / v.vs + v.nz * .5f) + 1;
        for (int z = tmax(0, z0); z <= tmin(z1, v.nz - 1); z++) for (int y = tmax(0, y0); y <= tmin(y1, v.ny - 1); y++) for (int x = tmax(0, x0); x <= tmin(x1, v.nx - 1); x++) {
            int i = v.at(x, y, z); u8 k = v.m[i]; if (!k) continue; vec3 p = V((x + .5f - v.nx * .5f) * v.vs, (y + .5f) * v.vs, (z + .5f - v.nz * .5f) * v.vs) - m; float a = dot(p, r) / (R * 1.24f), b = dot(p, u) / (R * 0.88f), q = dot(p, f) / R, scal = 0.88f + 0.13f * fabsf(cosf(a * 8.5f)); if (a * a + b * b + q * q > scal * scal) continue;      // the wavy edge is the row of teeth
            float hard = (k == BRAIN && c.kind == K_BOSS && !t.chunk ? 3.0f : STUFF[k].hard) / T_; if (hard > 1 && rnd01(g_rng) > 1 / (hard * hard)) { tough++; continue; } n++; hist[STUFF[k].crunch]++; w += STUFF[k].worth * v.vs * v.vs * v.vs; battery |= k == BATTERY; core |= k == BRAIN; metal += STUFF[k].mat == M_METAL; if (!t.chunk) c.bitten.push_back(i); v.m[i] = 0; if (rnd01(g_rng) < 0.05f || n < 6) { vec3 g = toWorld(t, p + m); crumb(g, V(rnd(-1, 1), rnd(0, 1.6f), rnd(-1, 1)) * (0.8f * s + 0.3f) - d * rnd(0, 1.0f), k == SCREEN ? v.phos : STUFF[k].col, v.vs * rnd(0.6f, 1.2f), rnd(0.8f, 2.2f), rnd01(g_rng) < 0.3f, STUFF[k].mat == M_METAL ? M_METAL : M_MATTE); }
        }
        if (c.food()) { fill = tmin(1.25f, fill + n * v.vs * v.vs * v.vs / (R * R * R * (2.6f + 0.9f * up[U_CHEEKS]))); stock += w * 1e6 * (c.live ? 2 : 1); }
        int top = 0; for (int i = 1; i < 4; i++) if (hist[i] > hist[top]) top = i; if (n) { snd(S_PLASTIC + top, 0.9f, rnd(0.85f, 1.15f)); if (hist[2] > 8 && top != 2) snd(S_GLASS, 0.5f, rnd(0.9f, 1.2f)); if (hist[1] > 20 && top != 1) snd(S_METAL, 0.4f, rnd(0.9f, 1.2f)); } if (tough > n / 2) { snd(S_METAL, 0.7f, 1.35f); for (int i = 0; i < 10; i++) crumb(at, V(rnd(-1, 1), rnd(0, 1.5f), rnd(-1, 1)) - d, 0xffc860, 0.007f, 0.35f, false, M_SPARK); }
        if (battery && spicy <= 0) { spicy = 4; say("SPICY!", "", 1.2f); } int id = t.comp; if (core && c.kind == K_BOSS && !t.chunk) { int l = 0, a = 0; for (size_t i = 0; i < v.m.size(); i++) { l += v.m[i] == BRAIN; a += c.orig[i] == BRAIN; } core = l < a * 0.15f; if (!core && c.core) { char b[40]; snprintf(b, sizeof b, "CORE %d%%", tmax(1, (int)((l - a * 0.15f) * 100 / (a * 0.85f)))); say(b, "", 1.5f); snd(S_CORE, 0.6f, 0.6f); } } if (core && c.core) { c.core = false; growTeeth(3); snd(S_CORE, 0.9f); say(c.live ? "CORE EATEN LIVE" : "CORE EATEN", "THREE NEW TEETH", 1.8f); gain(c.live ? 1024 : 256); powerDown(c, at); }
        if (n) { breakLoose(ti); Thing& t2 = *T[ti]; bounds(t2); t2.v.build(t2.mesh); if (!t2.cnt && t2.chunk) { t2.gone = true; if (t2.slot >= 0) slotUsed[t2.slot] = false; } if (c.food()) updateLeft(id); }
    }
    void swallow(float amt) { if (fill <= 0) return; float k = tmin(1.0f, amt / fill); gain(stock * k); stock *= 1 - k; fill -= amt; if (fill <= 0.001f) { fill = 0; gain(stock); stock = 0; snd(S_GULP, 0.7f, rnd(0.9f, 1.1f)); } }

    // ---------------------------------------------------------------- moving around things
    void pushOut(vec3& p, float r, float h, int skip) const {
        float W = F().W * 0.5f - r, D = F().D * 0.5f - r; p.x = clampf(p.x, -W, W); p.z = clampf(p.z, -D, D); auto rect = [&](vec3 c, float yw, vec3 half, float base, float top) { if (top < p.y + 0.10f * s || base > p.y + h) return; vec3 q = rotY(p - c, -yw); float ax = half.x + r - fabsf(q.x), az = half.z + r - fabsf(q.z); if (ax <= 0 || az <= 0) return; float ox = tmax(0.0f, fabsf(q.x) - half.x), oz = tmax(0.0f, fabsf(q.z) - half.z), l = sqrtf(ox * ox + oz * oz); if (l > 0) { if (l >= r) return; float k = r / l; if (ox > 0) q.x = (q.x > 0 ? 1 : -1) * (half.x + ox * k); if (oz > 0) q.z = (q.z > 0 ? 1 : -1) * (half.z + oz * k); } else if (ax < az) q.x += q.x > 0 ? ax : -ax; else q.z += q.z > 0 ? az : -az; vec3 w = rotY(q, yw) + c; p.x = w.x; p.z = w.z; };
        for (const Static& b : S) rect(b.c, 0, b.h, 0, b.c.y + b.h.y); for (int i = 0; i < (int)T.size(); i++) { const Thing& t = *T[i]; if (i == skip || t.gone || (t.chunk && t.cnt < 900) || (t.falling && t.chunk)) continue; vec3 c = t.pos + rotY(V((t.lo.x + t.hi.x) * .5f, 0, (t.lo.z + t.hi.z) * .5f), t.yaw); rect(c, t.yaw, (t.hi - t.lo) * 0.5f, t.pos.y + t.lo.y, t.pos.y + t.hi.y); }
    }
    float ground(const Thing& t, int self) const { float base = t.pos.y + t.lo.y, g = 0; vec3 c = middle(t); auto under = [&](vec3 o, float yw, vec3 h, float top) { vec3 q = rotY(c - o, -yw); if (fabsf(q.x) < h.x && fabsf(q.z) < h.z && top <= base + 0.03f) g = tmax(g, top); }; for (const Static& b : S) under(b.c, 0, b.h, b.c.y + b.h.y); for (int i = 0; i < (int)T.size(); i++) { const Thing& o = *T[i]; if (i == self || o.gone || o.falling) continue; under(o.pos + rotY(V((o.lo.x + o.hi.x) * .5f, 0, (o.lo.z + o.hi.z) * .5f), o.yaw), o.yaw, (o.hi - o.lo) * 0.5f, o.pos.y + o.hi.y); } return g; }
    float zapR(const Comp& c) const { return c.kind == K_BOSS ? 3.3f : (c.kind == K_RACK || c.kind == K_TAPE ? 2.0f : 1.75f) * s + 0.25f; }

    void think(int id, float dt) {
        Comp& c = K[id]; Thing& t = *T[c.main]; vec3 m = middle(t), to = pos - m; float D = len(flat(to)); c.sinceBite += dt; if (c.dead || !c.food()) return;
        if (c.stun > 0) { c.stun -= dt; if (c.live) c.mood = MD_STUN; if (c.stun > 0) return; }
        if (c.live && c.plugged && c.sinceBite > 9 && !c.bitten.empty() && c.kind != K_BOSS) {      // still has power: it restores itself from backup
            c.regen += dt * c.total * 0.03f; if (c.regen > c.total * 0.012f) { int k = (int)c.regen; c.regen = 0; while (k-- > 0 && !c.bitten.empty()) { u32 i = c.bitten.back(); c.bitten.pop_back(); t.v.m[i] = c.orig[i]; } bounds(t); t.v.build(t.mesh); updateLeft(id); t.flash = 0.35f; if (rnd(0, 1) < 0.3f) sndAt(S_BOOT, m, 0.25f, 1.5f); }
        }
        if (!c.live && c.kind != K_LAPTOP) { c.mood = MD_OFF; return; } bool aware = c.seen || D < s * 3.4f; vec3 dir = norm(flat(to));
        if (c.kind == K_MICRO) { c.mood = aware ? MD_SCARED : MD_IDLE; if (aware) t.shiver = tmax(t.shiver, 0.06f); return; }
        if (c.kind == K_LAPTOP) {
            if (!c.live) { c.mood = MD_OFF; return; } c.mood = aware ? MD_SCARED : MD_IDLE; if (D < s * 4) c.seen = true; if (!c.seen) return; float v = 0; vec3 go = -dir;
            if (c.leap > 0) { float was = c.leap; c.leap -= dt; if (c.leap > 0.34f) { c.mood = MD_CHARGE; c.heading = yawOf(dir); } else { c.mood = MD_ANGRY; go = dirFrom(c.heading, 0); v = 3.6f * s + 1.2f; if (was > 0.34f) sndAt(S_LUNGE, m, 0.8f, 1.3f); if (D < 0.42f * s + 0.1f && fabsf(t.pos.y) < s) { c.leap = 0; loseTeeth(tmax(1, 2 - (up[U_RUBBER] > 2)), "A LAPTOP BIT YOU."); vel += dir * 2.0f; } } if (c.leap <= 0) { c.rest = 1.5f; c.run = 0; } }
            else if (c.rest > 0) { c.rest -= dt; if (c.rest <= 0) c.run = rnd(2.0f, 3.2f); }
            else if (c.run > 0) { c.run -= dt; if (D < s * 5) { v = speed() * 0.80f; vec3 mid = norm(flat(V(0, 0, 0) - t.pos)); float W = F().W * .5f, H = F().D * .5f, edge = smooth(0.9f, 0.3f, tmin(W - fabsf(t.pos.x), H - fabsf(t.pos.z))); vec3 side = cross(dir, UP) * (sinf(time * 1.7f + id * 2) > 0 ? 1.0f : -1.0f); go = norm(go + side * (0.5f + edge * 1.6f) + mid * edge * 0.9f); } if (c.run <= 0) { if (D < s * 2.1f && c.sinceBite > 0.8f) { c.leap = 0.86f; sndAt(S_CHARGE, m, 0.35f, 1.9f); } else c.rest = 1.3f; } } else c.run = 1.5f;
            if (v > 0) { float hop = fabsf(sinf(time * 11 + id)); if (hop < 0.12f && t.pos.y > 0.02f) sndAt(S_HOP, m, 0.35f, rnd(0.8f, 1.2f)); t.pos.y = hop * 0.13f * s; float want = c.leap > 0 ? c.heading : yawOf(go); t.yaw += wrapAngle(want - t.yaw) * (1 - expf(-12 * dt)); t.pos += go * (v * dt); pushOut(t.pos, 0.2f, 0.3f, c.main); } else { t.pos.y = damp(t.pos.y, 0, 14, dt); t.yaw += wrapAngle(yawOf(dir) - t.yaw) * (1 - expf(-8 * dt)); } return;
        }
        // everything else stands still, and shocks whoever stays too close
        c.mood = !aware ? MD_IDLE : c.seen ? MD_ANGRY : MD_SCARED; c.cool -= dt; float R = zapR(c); c.near_ = D < R ? c.near_ + dt : tmax(0.0f, c.near_ - dt);
        if (c.kind == K_GAMER && c.seen) { c.gust -= dt; if (c.gust < -3.0f) c.gust = 1.5f; if (c.gust > 0) { vec3 fw = dirFrom(t.yaw, 0); if (dot(dir, fw) > 0.45f && D < s * 4) { vel += dir * (dt * 15 * s * smooth(4 * s, 0.6f, D)); if (rnd(0, 1) < dt * 50) crumb(m + fw * 0.3f + V(rnd(-.15f, .15f), rnd(-.25f, .2f), rnd(-.15f, .15f)), dir * rnd(2, 3.5f), 0xaab0c8, 0.008f, 0.5f, false); } } }
        if (c.charge > 0) { float was = c.charge; c.charge -= dt; c.mood = MD_CHARGE; t.shiver = tmax(t.shiver, 0.2f); if (was > 0 && c.charge <= 0) { c.cool = c.kind == K_BOSS ? 4.4f : 3.3f; t.flash = 1; sndAt(S_ZAP, m, 1.1f, rnd(0.9f, 1.1f)); bool hit = D < R; for (int i = 0; i < 7; i++) { float a = i * 0.9f + rnd(0, 0.8f); zp.push_back({ m, i < 3 && hit ? eye() - V(0, 0.15f * s, 0) + look() * 0.3f : flat(m) + V(sinf(a) * R, 0.03f, cosf(a) * R), 0.28f, (u32)(i * 91 + time * 977) }); } if (hit) { loseTeeth(tmax(1, 3 - up[U_RUBBER]), "SHOCKED."); vel += dir * 3.2f; } } }
        else if (c.cool <= 0 && (c.near_ > 1.3f || (c.seen && D < R * 1.05f))) { c.charge = c.kind == K_BOSS ? 1.15f : 0.95f; sndAt(S_CHARGE, m, 0.8f, 0.95f / c.charge); }
        if ((c.kind == K_TAPE || c.kind == K_BOSS) && aware && c.charge <= 0 && D < s * 4.2f) { float was = c.rest; c.rest += dt; float per = c.kind == K_BOSS ? 2.5f : 2.9f; if (was < per && c.rest >= per) { c.rest = 0; int n = c.kind == K_BOSS ? 5 : 1; vec3 from = m + V(0, (t.hi.y - t.lo.y) * (c.kind == K_BOSS ? 0.05f : 0.2f), 0) + dir * (c.kind == K_BOSS ? 0.8f : 0.32f); for (int i = 0; i < n; i++) { vec3 a = norm(eye() - V(0, 0.1f * s, 0) - from); a = rotY(a, (i - (n - 1) * .5f) * 0.24f); sh.push_back({ from, a * (2.1f * s + 0.6f), 5, 0.085f * s, rnd(0, 6), false }); } sndAt(S_CARD, m, 1.0f); } }
        if (c.kind == K_BOSS) { float left = c.left / (float)c.total; int want = left < 0.89f ? 2 : left < 0.96f ? 1 : 0; if (c.stage < want && K.size() < 14) { c.stage++; say("IT CALLS FOR HELP", "", 2); vec3 p = t.pos; for (int i = 0; i < 2; i++) { int k = addComp(K_LAPTOP, V(p.x + (i ? 2.4f : -2.4f), 0, p.z + 1.2f), PI); K[k].seen = true; } } }
    }
    void tick(const Input& in, float dt) {
        stT += dt; msgT -= dt; hurtT += dt; if (st == TITLE || st == ENDING || st == PICK) { particles(dt); return; } if (stopT > 0) { stopT -= dt; dt *= 0.12f; } time += dt; snapT += dt; chewT += dt; airT += dt; sick = tmax(0.0f, sick - dt); spicy = tmax(0.0f, spicy - dt); shake = damp(shake, 0, 7, dt); lungeCd -= dt; if (st == DEAD) { particles(dt); return; }
        clock -= dt; yaw = wrapAngle(yaw + in.dyaw); pitch = clampf(pitch + in.dpitch, -1.45f, 1.45f); vec3 f = dirFrom(yaw, 0), r = cross(f, UP), want = f * in.z + r * in.x; float l = len(want); if (l > 1) want = want * (1 / l); if (sick > 0) want = rotY(want, sinf(time * 5) * 0.8f) * 0.7f;
        if (in.lunge && !lungeWas && lungeCd <= 0) { lungeT = 0.2f; lungeCd = 1.15f; vec3 d = l > 0.1f ? norm(want) : f; vel = d * (speed() * 3.1f); snd(S_LUNGE, 0.6f); } lungeWas = in.lunge; lungeT -= dt; float k = lungeT > 0 ? 1.5f : 11; vel = want * speed() + (vel - want * speed()) * expf(-k * dt); vel.y = 0; vec3 before = pos; pos += vel * dt; pushOut(pos, 0.24f * s, s, -1); if (len(pos - before) < len(vel) * dt * 0.5f) vel = vel * 0.8f; bob += len(vel) * dt * 4.2f / s;
        // the mouth
        int ti; vec3 ld = look(); aimHit = castWide(eye(), ld, reach(), ti, aim) != 0; if (in.bite) { if (!held) open = tmin(1.0f, open + dt / 0.30f); } else { if (!held && open > 0.02f && snapT > 0.12f) bite(open); open = 0; held = false; } swallow(dt * (0.17f + 0.075f * up[U_THROAT]) * (0.5f + fill)); if (fill > 0 && open <= 0 && chewT > 0.42f) { chewT = 0; snd(S_CHEW, 0.28f, rnd(0.8f, 1.1f)); }
        if (in.spit && !spitWas) { if (fill > 0.12f) { snd(S_SPIT, 0.9f, rnd(0.9f, 1.1f)); sh.push_back({ eye() + look() * 0.2f * s, look() * (6.5f + 2 * s) + V(0, 0.7f, 0), 3, 0.10f * s * (0.6f + 0.5f * fill), 0, true }); if (up[U_SPIT]) gain(stock); fill = stock = 0; } else if (msgT <= 0) say("YOUR MOUTH IS EMPTY", "", 1); } spitWas = in.spit;
        for (int i = 0; i < (int)K.size(); i++) think(i, dt); for (int i = 0; i < (int)K.size(); i++) if (K[i].fallsApart && !K[i].dead) crumble(i);
        for (int i = 0; i < (int)T.size(); i++) { Thing& t = *T[i]; if (t.gone) continue; t.flash = damp(t.flash, 0, 7, dt); t.shiver = tmax(0.0f, t.shiver - dt); if (!t.chunk && K[t.comp].kind == K_LAPTOP) continue; float g = ground(t, i), base = t.pos.y + t.lo.y; if (base > g + 0.004f) { if (!t.falling) t.vel = V(0, 0, 0); t.falling = true; t.vel.y -= 9.8f * dt; t.pos += t.vel * dt; t.tilt = clampf(t.tilt + t.spin * dt, -0.22f, 0.22f); if (t.chunk) pushOut(t.pos, 0.05f, 0.2f, i); base = t.pos.y + t.lo.y; } if (base <= g + 0.004f && (t.falling || base < g)) { t.pos.y += g - base; if (t.falling && t.vel.y < -0.6f) { float w = t.cnt * t.v.vs * t.v.vs * t.v.vs * 60; shake = tmax(shake, clampf(w, 0, 0.5f)); sndAt(S_THUD, t.pos, clampf(0.4f + w, 0, 1.2f), clampf(1.4f - w, 0.6f, 1.4f)); for (int q = 0; q < 12; q++) { float a = rnd(0, 6.28f); crumb(flat(t.pos) + V(sinf(a) * .2f, g + 0.02f, cosf(a) * .2f), V(sinf(a), 0.4f, cosf(a)) * rnd(0.4f, 1.1f), 0x6d6a66, 0.012f, 0.7f, false); } } t.falling = false; t.vel = V(0, 0, 0); } }
        for (int i = 0; i < (int)sh.size();) {
            Shot& q = sh[i]; q.life -= dt; q.spin += dt * 14; if (q.mine) q.v.y -= 6 * dt; vec3 o = q.p; float step_ = len(q.v) * dt; int hit; vec3 at; bool end = q.life <= 0 || q.p.y < 0.01f || fabsf(q.p.x) > F().W * .5f || fabsf(q.p.z) > F().D * .5f;
            if (q.mine && !end) { for (int j = 0; j < (int)T.size() && !end; j++) { Thing& t = *T[j]; if (t.gone) continue; vec3 p = toLocal(t, o); float m_ = q.size + step_; if (p.x > t.lo.x - m_ && p.x < t.hi.x + m_ && p.y > t.lo.y - m_ && p.y < t.hi.y + m_ && p.z > t.lo.z - m_ && p.z < t.hi.z + m_) { end = true; Comp& c = K[t.comp]; if (c.food() && c.live) { c.stun = (c.kind == K_BOSS ? 1.2f : 2.6f) + 1.1f * up[U_SPIT]; c.charge = c.leap = c.gust = 0; c.cool = tmax(c.cool, 1.2f); c.seen = true; sndAt(S_BOOT, o, 0.5f, 0.6f); } t.shiver = 0.4f; } } }
            else if (!end) { if (len(o - (eye() - V(0, 0.12f * s, 0))) < 0.24f * s) { end = true; loseTeeth(1, "PUNCHED BY A CARD."); } else if (cast(o, norm(q.v), step_ + 0.02f, hit, at) == 1 && q.life < 4.6f) end = true; }
            if (end) { if (q.mine) { sndAt(S_SPLAT, o, 0.9f, rnd(0.9f, 1.1f)); for (int j = 0; j < 18; j++) crumb(o, V(rnd(-1, 1), rnd(0, 1.4f), rnd(-1, 1)), j % 3 ? 0x8a8d78 : 0x1f7a45, 0.016f * s, 1, false); } sh[i] = sh.back(); sh.pop_back(); } else { q.p += q.v * dt; i++; }
        }
        for (size_t i = 0; i < zp.size();) { zp[i].t -= dt; if (zp[i].t <= 0) { zp[i] = zp.back(); zp.pop_back(); } else i++; } particles(dt);
        if (st == PLAY && !foodLeft()) { swallow(9); gain(floor(clock) * 16); best = tmax(best, bytes); stT = 0; snd(S_WIN, 0.7f); if (fl == 7) { st = ENDING; endBites = 0; } else { st = PICK; rollOffer(); } } else if (st == PLAY && clock <= 0) { st = DEAD; stT = 0; why = "MORNING. THE HUMANS ARE BACK."; snd(S_BAD, 0.8f, 0.7f); }
    }
    void particles(float dt) { vec3 mouth = eye() + look() * 0.12f * s - V(0, 0.08f * s, 0); for (size_t i = 0; i < cr.size();) { Crumb& c = cr[i]; c.life -= dt; if (c.suck && c.life < 1.3f) { vec3 d = mouth - c.p; float l = len(d); c.v = c.v * expf(-6 * dt) + norm(d) * (28 * s * dt); if (l < 0.12f * s) c.life = 0; } else { c.v.y -= (c.mat == M_SPARK ? 4 : 8) * dt; if (c.p.y < c.size * .5f && c.v.y < 0) { c.p.y = c.size * .5f; if (c.mat == M_TOOTH && c.v.y < -0.8f) sndAt(S_HOP, c.p, 0.3f, 2); c.v = V(c.v.x * 0.6f, -c.v.y * 0.35f, c.v.z * 0.6f); } } c.p += c.v * dt; if (c.life <= 0) { cr[i] = cr.back(); cr.pop_back(); } else i++; } }
    void rollOffer() { u32 r = seed + (u32)bytes; int pool[UPS], n = 0; for (int i = 0; i < UPS; i++) if (up[i] < 3) pool[n++] = i; picks = tmin(3, n); for (int i = 0; i < picks; i++) { int k = i + (int)(rnd01(r) * (n - i)); std::swap(pool[i], pool[tmin(k, n - 1)]); offer[i] = pool[i]; } }
    void take(int i) { if (i < 0 || i >= picks) return; up[offer[i]]++; snd(S_CORE, 0.6f); startFloor(fl + 1); }
    void newGame(int f) { bytes = 0; if (f) memcpy(up, savedUp[f], sizeof up); else memset(up, 0, sizeof up); startFloor(f); }
    void endBite(float x, float y) { if (endBites >= 8) return; endX[endBites] = x; endY[endBites] = y; endBites++; snd(S_SNAP, 0.6f); snd(endBites == 8 ? S_DOWN : S_GLASS, 0.9f, rnd(0.85f, 1.1f)); snd(S_PLASTIC, 0.7f, rnd(0.8f, 1.1f)); stT = tmin(stT, 100.0f); if (endBites == 8) stT = 200; }
    void load() { FILE* f = fopen(path.c_str(), "rb"); if (!f) return; int v = 0, re = 0, u[8][UPS]; double b = 0; if (fread(&v, 4, 1, f) == 1 && v == 1 && fread(&re, 4, 1, f) == 1 && fread(&b, 8, 1, f) == 1 && fread(u, sizeof u, 1, f) == 1 && re >= 0 && re < 8) { reached = re; best = b; for (auto& a : u) for (int& x : a) x = x < 0 ? 0 : x > 3 ? 3 : x; memcpy(savedUp, u, sizeof u); } fclose(f); }
    void save() const { if (path.empty()) return; FILE* f = fopen(path.c_str(), "wb"); if (!f) return; int v = 1; fwrite(&v, 4, 1, f); fwrite(&reached, 4, 1, f); fwrite(&best, 8, 1, f); fwrite(savedUp, sizeof savedUp, 1, f); fclose(f); }
};

// ------------------------------------------------------------------ a player made of code, for the self-test
struct Bot {
    int target = -1, was = -2; float think = 0; vec3 bit = { 0, 0, 0 }; float stuck = 0, side = 1, t = 0; vec3 last = { 0, 0, 0 }; bool cords = true; float slow = 0;      // slow: how long it waits between bites
    Input drive(const Game& G, float dt) {
        Input in; t += dt; if (G.st != PLAY) return in; if (target < 0 || target >= (int)G.K.size() || G.K[target].dead) { target = -1; float b = 1e9f; for (int i = 0; i < (int)G.K.size(); i++) if (G.K[i].food() && !G.K[i].dead) { float d = len(flat(G.T[G.K[i].main]->pos - G.pos)) + (G.K[i].kind == K_LAPTOP ? 1.0f : G.K[i].kind == K_BOSS ? -30.0f : 0.0f); if (d < b) { b = d; target = i; } } } if (target < 0) return in; const Comp& c = G.K[target];
        think -= dt; if (think <= 0 || target != was) { think = 0.25f; was = target; float bd = 1e9f; for (auto& q : G.T) if (!q->gone && q->comp == target) { const Vox& v = q->v; for (int i = (int)(rnd(0, 23)); i < (int)v.m.size(); i += 23) if (v.m[i]) { vec3 m = Game::toWorld(*q, V((i % v.nx + .5f - v.nx * .5f) * v.vs, (i / v.nx % v.ny + .5f) * v.vs, (i / v.nx / v.ny + .5f - v.nz * .5f) * v.vs)); float d = len(m - G.eye()) - (v.m[i] == BRAIN ? c.kind == K_BOSS ? 50.0f : 0.15f : 0); if (d < bd) { bd = d; bit = m; } } } } vec3 goal = bit; if (cords && c.plugged && c.kind != K_BOSS) goal = c.cord[7]; float D = len(flat(goal - G.pos)); vec3 e = G.eye(), d = norm(goal - e);        in.dyaw = clampf(wrapAngle(yawOf(d) - G.yaw), -7 * dt, 7 * dt); in.dpitch = clampf(asinf(clampf(d.y, -1, 1)) - G.pitch, -5 * dt, 5 * dt); int ti; vec3 at; int k = G.cast(e, G.look(), G.reach() * 0.95f, ti, at); bool ours = (k == 1 && G.K[G.T[ti]->comp].food()) || k == 2 || k == 3; if (!ours || (k == 1 && len(at - e) > G.reach() * 0.75f)) in.z = 1;
        bool danger = false; vec3 flee = V(0, 0, 0); for (const Comp& q : G.K) if (!q.dead && q.kind != K_LAPTOP && q.charge > 0 && q.charge < (q.kind == K_BOSS ? 0.90f : 0.70f)) { vec3 a = flat(G.pos - Game::middle(*G.T[q.main])); if (len(a) < G.zapR(q) + 0.15f) { danger = true; flee += norm(a); } } if (danger) { flee = norm(flee); vec3 f = dirFrom(G.yaw, 0); in.z = dot(flee, f); in.x = dot(flee, cross(f, UP)); in.lunge = true; }      // a quarter second to notice for (const Shot& q : G.sh) if (!q.mine && len(q.p - G.eye()) < 1.6f && dot(q.v, G.eye() - q.p) > 0 && !danger) { vec3 r = cross(G.look(), UP); in.x = dot(q.p + q.v * 0.4f - G.eye(), r) > 0 ? -1.f : 1.f; }
        if (len(G.pos - last) < 0.25f * dt && in.z != 0) stuck += dt; else stuck = tmax(0.0f, stuck - dt * 0.5f); last = G.pos; if (stuck > 0.35f && !danger) { if (stuck < 0.4f) side = rnd(-1, 1) > 0 ? 1.f : -1.f; in.x = side; if (stuck > 1.3f) { stuck = 0; side = -side; } } (void)D;
        float cyc = 0.42f + slow; if (ours || G.open > 0 || G.fill > 0.98f) { float u = fmodf(t, cyc); in.bite = u < 0.30f; } if (!ours && G.open > 0 && G.open < 0.9f) in.bite = true; return in;
    }
};
