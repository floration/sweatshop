// game.h - the trip itself: where the spaceman is, what a key press does, undo, and how a move looks while it happens.
#pragma once
#include "models.h"
#include "audio.h"

struct Quat { float w, x, y, z; };
static inline Quat qAxis(vec3 a, float t) { const float s = sinf(t / 2); Quat q = { cosf(t / 2), a.x * s, a.y * s, a.z * s }; return q; }
static inline Quat operator*(Quat a, Quat b) { Quat q = { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w }; return q; }
static inline vec3 qrot(Quat q, vec3 v) { const vec3 u = V(q.x, q.y, q.z), t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static inline Aff qaff(Quat q) { Aff a = { qrot(q, V(1, 0, 0)), qrot(q, V(0, 1, 0)), qrot(q, V(0, 0, 1)), V(0, 0, 0) }; return a; }
static inline Quat qback(Quat q) { return { q.w, -q.x, -q.y, -q.z }; }
static inline Quat qunit(Quat q) { const float l = 1 / sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z), s = q.w < 0 ? -l : l; return { q.w * s, q.x * s, q.y * s, q.z * s }; }
// the turn that brings y to u and z to f
static Quat qlook(vec3 u, vec3 f) {
    const vec3 r = cross(u, f); const float t = r.x + u.y + f.z; Quat q; if (t > 0) q = { 1 + t, u.z - f.y, f.x - r.z, r.y - u.x }; else if (r.x > u.y && r.x > f.z) q = { u.z - f.y, 1 + r.x - u.y - f.z, u.x + r.y, f.x + r.z }; else if (u.y > f.z) q = { f.x - r.z, u.x + r.y, 1 + u.y - r.x - f.z, f.y + u.z }; else q = { r.y - u.x, f.x + r.z, f.y + u.z, 1 + f.z - r.x - u.y }; return qunit(q);
}
static inline float ease(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }

static const float T_WALK = 0.15f, T_WRAPS = 0.30f, T_GLIDES = 0.075f, T_LANDS = 0.20f;
static inline float howLong(u8 how) { return how == H_STEP ? T_WALK : how == H_WRAP ? T_WRAPS : how == H_LAND ? T_LANDS : how == H_GLIDE ? T_GLIDES : 0; }
static float traceLen(const Trace& t) { float s = 0; for (const Pose& p : t.p) s += howLong(p.how); return s; }
// Where a moving thing is after t seconds: its middle, how far it has turned since the start, and which way is up. All in the island's directions.
static void traceAt(const Island& L, const Trace& tr, float t, int roll, vec3& at, Quat& turn, vec3& up) {
    turn = { 1, 0, 0, 0 }; at = L.pos(tr.p[0].c); up = dirv(tr.p[0].u);
    for (size_t i = 1; i < tr.p.size(); i++) {
        const Pose& a = tr.p[i - 1], & b = tr.p[i]; const float d = howLong(b.how), k = d > 0 ? clampf(t / d, 0, 1) : 1; const vec3 A = L.pos(a.c), B = L.pos(b.c), u = dirv(a.u), w = dirv(tr.d);
        if (b.how == H_WRAP) { const vec3 ax = norm(cross(u, w)); const float r = ease((k - 0.25f) / 0.5f), k1 = clampf(k / 0.35f, 0, 1), k2 = clampf((k - 0.65f) / 0.35f, 0, 1); const Quat q = qAxis(ax, r * PI / 2); up = qrot(q, u); const vec3 foot = A - u * 0.5f + w * (0.5f * k1) - u * (0.5f * k2); at = foot + up * 0.5f; turn = q * turn; }
        else if (b.how == H_LAND) { const vec3 v = dirv(b.u); const bool flip = b.u == opp(a.u); const Quat q = qAxis(flip ? dirv(roll) : norm(cross(u, v)), ease(k) * (flip ? PI : PI / 2)); up = qrot(q, u); at = B; turn = q * turn; }
        else { at = mixv(A, B, k); up = dirv(b.u); }
        if (k < 1) return; t -= d; if (t <= 0 && i + 1 < tr.p.size()) return;
    }
}

struct Where { int isl = 0, link = -1, k = 0; };   // on an island, or k steps along the walkway to island `link`
struct Snap { State st[NISL]; Where w; int vu, vf, face; };
struct Ghost { vec3 p, d; Item it; Aff rot; float t; int isl; bool in; };   // in: a parcel that is being taken into the house
enum Event { E_NONE, E_REFUSED, E_MOVED };

struct Game {
    World W; State st[NISL]; u8 pw[NISL] = {}; float lev[NISL][NCH] = {}; bool rung[NISL] = {}, seen[NISL] = {}, xrung[NPD] = {}; float roll[NISL] = {}, door[ND] = {}; /* rung[0]: the carpet off the first planet lies. xrung: the sales on it */ Where w; int vu = YP, vf = ZP, face = ZP; std::vector<Snap> undo; std::vector<Ghost> ghosts; Audio* au = 0;
    // the move being shown
    struct Turn { float t; vec3 ax; float ang; int nu, nf; }; bool busy = false; float t = 0, dur = 0; Trace me, cargo; State before; int animIsl = 0; bool walking = false; vec3 wa, wb; std::vector<Turn> turns; Quat off = { 1, 0, 0, 0 }; std::vector<float> knocks;
    bool lost = false; float black = 0;   // drifting off into space; when the move is over everything is back where it was
    int justRung = -1, arrived = -1; float bump = 9, stride = 0, drift = 0; int moves = 0; std::string say; float sayT = 9; int faceAfter = ZP; int bumpDir = 0;

    int planetSales() const { int n = 0; for (bool b : xrung) n += b; return n; }
    int sales() const { int n = planetSales(); for (int i = 1; i < NISL; i++) n += rung[i]; return n; }
    // e: the number of a door, see levels.h
    static int isleOf(int e) { return e < NISL ? e : 0; }
    bool sold(int e) const { return e < NISL ? rung[e] : xrung[e - NISL]; }
    Spot doorSpot(int e) const { if (e >= NISL) return W.isl[0].doors[e - NISL]; Spot s = W.isl[e].mat; s.d = (u8)doorDir(e); return s; }
    int region() const { return regionOf(w.link >= 0 ? w.link : w.isl); }
    Spot spot() const { Spot s = { st[w.isl].c, st[w.isl].u, 0 }; return s; }
    void refresh(int i) { Sim q; q.L = &W.isl[i]; q.s = st[i]; q.power(); pw[i] = q.pw; }
    void fresh(int i) { st[i] = W.isl[i].s0; st[i].c = GONE; refresh(i); }
    void put(int i, const Spot& s) { w.isl = i; w.link = -1; w.k = 0; st[i].c = s.c; st[i].u = s.u; Sim q; q.L = &W.isl[i]; q.s = st[i]; for (int k = 0; k < st[i].n; k++) if (W.isl[i].on(st[i].it[k], s.c)) { const State a = W.isl[i].s0; for (int j = 0; j < a.n; j++) st[i].it[j] = a.it[j]; noParcel(i); break; } refresh(i); seen[i] = true; }
    void noParcel(int i) { if (i && rung[i]) for (int k = 0; k < st[i].n; k++) if (st[i].it[k].k == I_PARCEL) takeAway(st[i].it[k]); }   // they have it already
    static void takeAway(Item& m) { m.c = GONE; m.u = m.l = 0; }
    void start() { memset(xrung, 0, sizeof xrung); for (float& d : door) d = 0; for (int i = 0; i < NISL; i++) { rung[i] = seen[i] = false; roll[i] = 0; fresh(i); for (int k = 0; k < NCH; k++) lev[i][k] = (float)(pw[i] >> k & 1); } undo.clear(); ghosts.clear(); busy = lost = false; black = 0; moves = 0; put(0, W.isl[0].start); stand(0, W.isl[0].start.u, opp(W.isl[0].start.d)); arrived = 0; justRung = -1; }
    // looks the way that local direction d points on island i
    void stand(int i, int u, int d) { vu = W.pl[i].map[u]; vf = face = faceAfter = W.pl[i].map[d]; if ((vf >> 1) == (vu >> 1)) { vf = face = faceAfter = (vu + 2) % 6; } off = { 1, 0, 0, 0 }; spin = V(0, 0, 0); }
    void standAtDoor(int i) { if (i == 0) { /* where he first set foot: never behind a ditch he can't get back over */ put(0, W.isl[0].start); stand(0, W.isl[0].start.u, opp(W.isl[0].start.d)); busy = false; return; } put(i, W.isl[i].mat); const int e = doorDir(i); stand(i, W.isl[i].mat.u, opp(e)); busy = false; }
    bool keys() const { for (int k : KEYS) if (!rung[k]) return false; return true; }
    bool open(int to) const { return rung[W.link[to].from] && (to != LAST || sales() >= LAST_NEEDS) && (to != SORTING || keys()); }
    // why a carpet doesn't come although the door it starts from has its mail
    std::string whyShut(int to) const { char b[120]; if (to == LAST) { snprintf(b, sizeof b, "Head Office sees nobody with fewer than %d deliveries.", LAST_NEEDS); return b; } for (int k : KEYS) if (!rung[k]) { snprintf(b, sizeof b, "The Sorting Yard opens after your delivery to %s, %s.", STOPS[k].place, REGION[regionOf(k)]); return b; } return ""; }
    // the door stands at that edge of the mat where it is least in the way
    int doorDir(int i) const { const Island& L = W.isl[i]; if (L.hd >= 0) return L.hd; int best = 0, bs = 99; for (int d = 0; d < 6; d++) { if ((d >> 1) == (L.mat.u >> 1)) continue; const int q = L.nb(L.mat.c, d); int s = 5; if (q >= 0 && L.t[q]) s = 0; else if (q >= 0) { const int f = L.nb(q, opp(L.mat.u)); s = f < 0 || !L.t[f] ? 2 : 5; for (int k = 0; k < L.s0.n; k++) if (L.on(L.s0.it[k], q)) s = 6; } if (s < bs) { bs = s; best = d; } } return best; }
    void snap() { Snap s; memcpy(s.st, st, sizeof st); s.w = w; s.vu = vu; s.vf = vf; s.face = face; undo.push_back(s); if (undo.size() > 6000) undo.erase(undo.begin(), undo.begin() + 1000); }
    void tell(const char* s) { say = s; sayT = 0; }
    void sound(int s, float g = 1, float l = 0.3f) { if (au) au->play(s, g, l); }

    // The view. off: how far it still has to turn to where it belongs, spin: how fast it is turning. It gets there like a door with a good closer: starts gently, never
    // swings past, and takes up whatever comes on the way. Nothing that happens to him may make it jump, so what puts him somewhere else at once uses glideFrom
    vec3 spin = V(0, 0, 0);
    Quat view() const { return off * qlook(dirv(vu), dirv(vf)); }
    void glideFrom(Quat was, vec3 speed) { off = qunit(was * qback(qlook(dirv(vu), dirv(vf)))); spin = speed; }
    void turnOn(float dt) {
        if (dt > 1) { off = { 1, 0, 0, 0 }; spin = V(0, 0, 0); return; } const int n = 1 + (int)(dt / 0.002f); const float h = dt / n, K = 11;
        for (int i = 0; i < n; i++) { off = qunit(off); const vec3 v = V(off.x, off.y, off.z); const float s = len(v), a = 2 * atan2f(s, off.w), w = len(spin); if (a < 0.0015f && w < 0.02f) { off = { 1, 0, 0, 0 }; spin = V(0, 0, 0); return; } const vec3 r = s > 1e-6f ? v * (a / s) : V(0, 0, 0); spin = spin + (r * (-K * K) - spin * (2 * K)) * h; const float w2 = len(spin); if (w2 > 1e-6f) off = qAxis(spin * (1 / w2), w2 * h) * off; }
    }
    void finishAnim() { if (!busy) return; const Quat was = view(); const vec3 sp = spin; tick(99); spare = 0; glideFrom(was, sp); }
    // A step hardly ever ends exactly on a frame. What is left of that frame goes to the next step, so walking is just as fast and as even at any frame rate
    float spare = 0;
    float begun() { const float s = spare; spare = 0; return s; }
    void turnView(float at, int u, int d, bool flip) { // the ground turns under the camera: u goes to d. u, d in world directions
        Turn q; q.t = at; const int cu = turns.empty() ? vu : turns.back().nu, cf = turns.empty() ? vf : turns.back().nf; if (flip) { q.ax = dirv(face); q.ang = PI; q.nu = opp(cu); q.nf = (cf >> 1) == (face >> 1) ? cf : opp(cf); /* rolls about the way he faces, as he does */ } else { q.ax = norm(cross(dirv(u), dirv(d))); q.ang = PI / 2; q.nu = turnDir(cu, u, d); q.nf = turnDir(cf, u, d); } turns.push_back(q);
    }
    Event refuse(int d) { bump = 0; bumpDir = d; sound(S_BUMP); return E_REFUSED; }
    Event walk(vec3 a, vec3 b, bool out) { busy = walking = true; t = begun(); stride += 1; dur = T_WALK * 0.8f; wa = a; wb = b; me.p.clear(); cargo.p.clear(); cargo.item = -1; turns.clear(); moves++; if (out) sound(S_STEP, 0.6f); return E_MOVED; }
    vec3 cellPos(int i, int c) const { int q[3]; W.pl[i].cell(W.isl[i], c, q); return V((float)q[0], (float)q[1], (float)q[2]); }

    // d: a direction in the world
    Event move(int d) {
        if (busy) return E_NONE; if (d == opp(vu)) return refuse(d); const bool jump = d == vu; if (!jump) face = faceAfter = d; walking = false;
        if (w.link >= 0) { const Link& k = W.link[w.link]; const int s = d == k.d ? 1 : d == opp(k.d) ? -1 : 0; if (!s) return refuse(d); snap(); const vec3 a = k.at((float)w.k); w.k += s; const vec3 b = k.at((float)w.k); if (w.k == 0) { const Spot e = k.exit; put(k.from, e); arrived = k.from; } else if (w.k == k.len) { const int to = k.to; put(to, W.isl[to].start); arrived = to; } return walk(a, b, true); }
        const int i = w.isl; const Island& L = W.isl[i]; const int ld = W.pl[i].back[d]; const State& s = st[i];
        for (int c = 1; c < NISL; c++) { const Link& k = W.link[c]; if (k.from != i || s.c != k.exit.c || s.u != k.exit.u || ld != k.exit.d || !rung[i]) continue; if (!open(c)) { tell(whyShut(c).c_str()); return refuse(d); } snap(); st[i].c = GONE; refresh(i); w.link = c; w.k = 1; return walk(k.at(0), k.at(1), true); }
        if (i > 0 && s.c == L.start.c && s.u == L.start.u && ld == L.start.d) { snap(); const Link& k = W.link[i]; st[i].c = GONE; refresh(i); w.link = i; w.k = k.len - 1; return walk(k.at((float)k.len), k.at((float)k.len - 1), true); }
        Sim q; q.L = &L; q.s = s; q.power(); before = s; const int u0 = s.u; if (!q.step(ld, &me, &cargo)) { if (!q.lost) return refuse(d);
            lost = busy = true; animIsl = i; t = begun(); turns.clear(); knocks.clear(); dur = tmax(traceLen(me) + 0.7f,cargo.item >= 0 ? traceLen(cargo) + 0.3f : 0); if (cargo.item >= 0) sound(S_PUSH); if (jump) sound(S_JUMP); sound(S_LOST); return E_MOVED; } snap(); moves++; st[i] = q.s; animIsl = i; busy = true; t = begun(); turns.clear(); knocks.clear();
        const float tm = me.p.empty() ? 0.12f : traceLen(me), tc = cargo.item >= 0 ? traceLen(cargo) : 0; dur = tmax(tm, tc); const Place& P = W.pl[i]; float at = 0; int up = u0, fc = d;
        for (size_t n = 1; n < me.p.size(); n++) { const Pose& p = me.p[n]; if (p.how == H_WRAP) { turnView(at + 0.04f, P.map[up], P.map[me.d], false); fc = opp(P.map[up]); up = p.u; } if (p.how == H_LAND) { const bool fl = p.u == opp(up); turnView(at, P.map[up], P.map[p.u], fl); if (!fl) fc = P.map[up]; up = p.u; } at += howLong(p.how); }
        faceAfter = jump ? face : fc; bool wrap = false, glide = false; for (const Pose& p : me.p) { wrap |= p.how == H_WRAP; glide |= p.how == H_GLIDE; } if (cargo.item >= 0) sound(S_PUSH); if (jump) sound(S_JUMP); if (glide) { sound(S_SLIDE, 0.7f, tm); knocks.push_back(tm); } else if (!me.p.empty()) sound(wrap ? S_WRAP : S_STEP); if (cargo.item >= 0 && cargo.p.size() > 3) knocks.push_back(tc); if (cargo.gone) sound(S_LOST); stride += me.p.size() > 1 ? 1.0f : 0; return E_MOVED;
    }
    void tick(float dt) {
        bump += dt; sayT += dt; t += dt; spare = 0; float left = dt;   // a turn starts at its own moment, not at the next frame
        while (!turns.empty() && (t >= turns[0].t || !busy)) { const Turn q = turns[0]; const float rem = busy ? clampf(t - q.t, 0, left) : 0; turnOn(left - rem); left = rem; turns.erase(turns.begin()); vu = q.nu; vf = q.nf; off = off * qAxis(q.ax, -q.ang); if (dt > 50) off = { 1, 0, 0, 0 }; } turnOn(left);
        for (size_t i = 0; i < knocks.size();) if (t >= knocks[i]) { sound(S_LAND, 0.7f); knocks.erase(knocks.begin() + i); } else i++; for (size_t i = 0; i < ghosts.size();) { ghosts[i].t += dt; if (ghosts[i].t > 1.6f) ghosts.erase(ghosts.begin() + i); else i++; }
        black = busy && lost ? clampf((t - dur + 0.3f) / 0.3f, 0, 1) : tmax(0.0f, black - dt * 4);
        if (busy && t >= dur) { spare = clampf(t - dur, 0, tmin(dt, 0.05f)); busy = false; face = faceAfter; if (!walking) landed(); walking = false; }
        for (int i = 0; i < NISL; i++) { for (int k = 0; k < NCH; k++) lev[i][k] = damp(lev[i][k], (float)(pw[i] >> k & 1), 9, dt); roll[i] = i && open(i) ? tmin(1.0f, roll[i] + dt * 0.9f) : 0; } for (int e = 0; e < ND; e++) door[e] = damp(door[e], sold(e) ? 1.0f : 0.0f, 3.2f, dt);
    }
    void landed() {
        if (lost) { lost = false; tell(me.gone ? "Lost in space! Back to where you jumped." : "The parcel is lost in space! Back to where it was."); me.p.clear(); me.gone = false; cargo.p.clear(); cargo.item = -1; return; }
        const int i = animIsl; if (cargo.item >= 0 && cargo.gone) { Ghost g; g.in = false; vec3 p, up; Quat q; traceAt(W.isl[i], cargo, 99, 0, p, q, up); p += qrot(q, cargo.mid); const Aff A = W.pl[i].aff(); g.p = xpt(A, p); g.d = dirv(W.pl[i].map[cargo.d]); g.it = before.it[cargo.item]; g.rot = mul(A, qaff(q)); g.rot.o = V(0, 0, 0); g.t = 0; g.isl = i; ghosts.push_back(g); }
        const u8 was = pw[i]; refresh(i); if (pw[i] & ~was) sound(S_ON); else if (was & ~pw[i]) sound(S_OFF); for (int k = 0; !i && k < NPD; k++) { const Spot& m = W.isl[0].doors[k]; if (st[0].c != m.c || st[0].u != m.u || xrung[k]) continue; xrung[k] = true; justRung = NISL + k; sound(S_BELL); if (!rung[0] && planetSales() >= NEED) { rung[0] = true; sound(S_CARPET); } }
        if (!i) return; Sim z; z.L = &W.isl[i]; z.s = st[i]; const int k = z.delivered(); if (!rung[i] && z.won()) { rung[i] = true; justRung = i; sound(S_BELL); sound(S_CARPET); } if (!rung[i] && z.L->parcel() && st[i].c == z.L->mat.c && st[i].u == z.L->mat.u) tell("They are waiting for their parcel, not for you.");
        if (k >= 0) { Item& m = st[i].it[k]; const Spot o = doorSpot(i); Ghost g; const Aff A = W.pl[i].aff(); g.p = cellPos(i, m.c); g.d = dirv(W.pl[i].map[o.d]); g.it = m; g.rot = A; g.rot.o = V(0, 0, 0); g.t = 0; g.isl = i; g.in = true; ghosts.push_back(g); takeAway(m); refresh(i); }
    }
    bool back() { if (busy && lost) { finishAnim(); return true; } if (undo.empty()) return false; finishAnim(); const Quat was = view(); const vec3 sp = spin; const Snap& s = undo.back(); memcpy(st, s.st, sizeof st); w = s.w; vu = s.vu; vf = s.vf; face = faceAfter = s.face; undo.pop_back(); for (int i = 0; i < NISL; i++) refresh(i); turns.clear(); glideFrom(was, sp); ghosts.clear(); sound(S_UNDO); return true; }
    void restart() { if (w.link >= 0) return; finishAnim(); const Quat was = view(); const vec3 sp = spin; snap(); const int i = w.isl; st[i] = W.isl[i].s0; noParcel(i); if (rung[i]) standAtDoor(i); else { put(i, W.isl[i].start); stand(i, W.isl[i].start.u, opp(W.isl[i].start.d)); } glideFrom(was, sp); sound(S_RESET); }

    // the spaceman right now, in the world: middle of his cell, up, forward
    void pose(vec3& at, vec3& up, vec3& fwd) const {
        up = dirv(vu); fwd = dirv(face); if (busy && walking) { at = mixv(wa, wb, clampf(t / dur, 0, 1)); return; } if (busy && !me.p.empty()) { vec3 p, u; Quat q; const Aff A = W.pl[animIsl].aff(); const int lf = W.pl[animIsl].back[face]; const int r0 = (lf >> 1) == (me.p[0].u >> 1) ? (me.p[0].u + 2) % 6 : lf; traceAt(W.isl[animIsl], me, t, r0, p, q, u); at = xpt(A, p); up = xdir(A, u); fwd = xdir(A, qrot(q, dirv(r0))); if (lost) { const float tl = traceLen(me); if (t > tl) at += dirv(W.pl[animIsl].map[me.d]) * ((t - tl) / T_GLIDES * 0.7f); const Quat s = qAxis(norm(cross(up, fwd) + up * 0.4f), tmax(0.0f, t - 0.15f) * 3.2f); up = qrot(s, up); fwd = qrot(s, fwd); } return; }
        if (w.link >= 0) at = W.link[w.link].at((float)w.k); else at = cellPos(w.isl, st[w.isl].c);
    }
};
