// game.h - one board being played, its animation, and the drawing of a board inside itself inside itself.
#pragma once
#include "models.h"
#include "levels.h"
#include "search.h"
#include "audio.h"

static const int NALL = NLEVELS + 2;   // two places for fresh and homemade boards: one to play, one to be the next
static Level g_lv[NALL]; static State g_start[NALL]; static Mesh g_board[NALL][2], g_body[NALL];
struct Custom { std::string name, map, label; int theme = 0; LevelDef d = { "", 0, "", "" }; }; static Custom g_cus[2];
static int themeOf(int lv) { return lv < NLEVELS ? chapterOf(lv / 8) : g_cus[lv - NLEVELS].theme; }
static const LevelDef& defOf(int lv) { return lv < NLEVELS ? LEVELS[lv] : g_cus[lv - NLEVELS].d; }
static const vec3 HAZE[THEMES] = { { 0.55f, 0.83f, 0.96f }, { 0.74f, 0.80f, 0.90f }, { 0.97f, 0.76f, 0.58f }, { 0.76f, 0.58f, 0.97f }, { 0.80f, 0.90f, 1.0f }, { 0.50f, 0.44f, 0.86f }, { 0.98f, 0.72f, 0.50f }, { 0.60f, 0.70f, 0.62f }, { 0.98f, 0.84f, 0.60f }, { 0.44f, 0.46f, 0.82f }, { 0.72f, 0.88f, 0.60f }, { 0.36f, 0.62f, 0.90f }, { 0.84f, 0.80f, 0.86f } };
static const char* CHNAME[THEMES] = { "Turquoise Coast", "Graffiti District", "Harbor Town", "Music Planet", "Snow Resort", "Cosmic Station", "Casino Strip", "Zombie Estate", "Lost Pyramid", "Midnight Freeway", "Jungle Relic", "Ocean Trench", "Rocket Base" };
static inline float easeIO(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static inline float easeOut(float t) { t = clampf(t, 0, 1); return 1 - (1 - t) * (1 - t); }

struct View { // a board and whatever it is in the middle of doing
    int lv = 0; State prev, cur; Step st; float T = 1e9f, total = 0; int bumpD = -1; float bumpT = 9; float gulp = 9, cheer = -1; int lookD = 2; float walk = 0; State fin; float gate = 0, peek = 0;   // peek: how far this is turned over to show the other side. fin: after swapping bodies. gate: how far the shutters are open
    const Level& L() const { return g_lv[lv]; } int theme() const { return themeOf(lv); }
    void reset(int l) { *this = View(); lv = l; prev = cur = g_start[l]; gate = L().shut && allHeld(L(), cur) ? 1.0f : 0.0f; }
    static constexpr float GO = 4.2f; bool going() const { return st.into && T < GO; } float goE() const { return easeIO(T / GO); }   // on your way into the spare
    // Going round the edge: the whole block rolls over under your feet, like a log. The side you end up on is the one that is up.
    static constexpr float ROLL = 4.6f, CLIMB = 2.4f; int face() const { return L().face(cur.you); } bool rolling() const { return st.wrap && T < ROLL; } bool both() const { return L().two && (rolling() || peek > 0); }
    float lift(float a) const { const float h = thick(L()); return (L().n + 2) * 0.5f * fabsf(sinf(a)) + h * 0.5f * (fabsf(cosf(a)) - 1); }
    float turned() const { return rolling() ? st.wrap * PI * (easeIO(T / ROLL) - 1) : L().two && peek > 0 ? PI * easeIO(peek) : 0.0f; }
    Aff side(int f) const { if (f == face() && !both()) return ident(); const float a = turned() + (f == face() ? 0.0f : PI); return mul(moveTo(V(0, lift(a), 0)), tumble(L(), a)); }   // where a side is while the block turns
    static vec3 hopTo(vec3 a, vec3 b, float e) { vec3 p = mixv(a, b, e); if (b.y < a.y) p.y = lerpf(a.y, b.y, smooth(0.45f, 1.0f, e)); return p; }   // off a ledge: out first, then down
    bool flying(int i) const { for (auto& g : st.seg) if (g.obj == i && (g.up || g.down) && T >= g.t0 && T < g.t1) return true; return false; }
    float spinAt() const { float m = st.into ? GO : 1.0f; for (auto& s : st.seg) m = tmax(m, s.t1); return tmax(m, st.wrap ? ROLL : st.climb ? CLIMB : 1.0f); }
    static constexpr float SW = 4.6f;   // how long it takes to fall asleep and wake up as the other one
    void begin(const State& from, const State& to, const Step& s) { prev = from; cur = s.swap ? s.mid : to; fin = to; st = s; T = 0; float m = spinAt(); total = m + (s.spun || s.flipped || s.spun2 || s.flipped2 ? 1.7f : 0) + (s.swap ? SW : 0); }
    void finish() { T = 1e9f; if (st.swap) { prev = cur = fin; total = 0; st = Step(); } }   // from here on the other one is you
    const State& goal() const { return st.swap ? fin : cur; }
    float swapE() const { return st.swap ? easeIO((T - (total - SW) - 0.3f) / (SW - 0.6f)) : 0.0f; }
    bool busy() const { return T < total; }
    float spinE() const { return easeIO((T - spinAt()) / 1.7f); }
    static Aff pose(int o, int m, int spun, int flip, float e) { Aff r = mul(spinY((o + spun * e) * PI / 2), scaleBy(m ? -1.0f : 1.0f, 1, 1)); if (flip) { float c = cosf(PI * e); if (fabsf(c) < 0.03f) c = c < 0 ? -0.03f : 0.03f; r = mul(scaleBy(c, 1, 1), r); } return r; }
    vec3 youPos() const { if (going()) return cellPos(L(), prev.you); vec3 a = cellPos(L(), prev.you), b = cellPos(L(), cur.you); if (rolling()) { const float e = easeIO(T / ROLL), t = PI * e; return V(a.x * cosf(t) + (a.x + b.x) * e, lerpf(a.y, b.y, e) + (st.climb ? 0.66f * sinf(t) : 0.0f) + (L().n + 2) * sinf(t) + thick(L()) * (fabsf(cosf(t)) - 1), a.z); }
        if (st.climb && T < CLIMB) { const float u = T / CLIMB; vec3 q = mixv(a, b, easeIO(u)); q.y += 0.66f * sinf(PI * u); return q; } vec3 p = st.wrap ? b : hopTo(a, b, easeOut(T)); if (bumpD >= 0 && bumpT < 1) p += V((float)DX[bumpD], 0, (float)DY[bumpD]) * (0.09f * sinf(bumpT * PI)); return p; }
    // board space of the child board -> this board's space
    Aff turn() const { if (T >= total) return pose(cur.o, cur.m, 0, 0, 0); if (going()) return pose(prev.o, prev.m, 0, 0, 0); return pose(st.o1, st.m1, st.spun, st.flipped, spinE()); }
    Aff turnS() const { if (T >= total) return pose(cur.so, cur.sm, 0, 0, 0); for (auto& g : st.seg) if (!g.obj && (g.up || g.down) && T < (g.t0 + g.t1) * 0.5f) return pose(prev.so, prev.sm, 0, 0, 0); return pose(st.so1, st.sm1, st.spun2, st.flipped2, spinE()); }   // the spare
    float hop() const { float h = 0; if (st.flipped && T < total) h += 0.35f * sinf(PI * clampf((T - spinAt()) / 1.7f, 0, 1)); if (cheer >= 0) h += 0.35f * fabsf(sinf(cheer * 9)) * smooth(0.8f, 0.3f, cheer); return h; }
    Aff M(int childN) const { // you
        Aff a = M0(childN, youPos()); if (!going()) return a; Aff b = mul(S(L().n), place(childN, cellPos(L(), cur.you), pose(st.o1, st.m1, 0, 0, 0))); float e = goE(), k = powf(FIT / (L().n + 2), e); a.x = a.x * k; a.y = a.y * k; a.z = a.z * k; a.o = mixv(a.o, b.o, e); a.o.y += 0.45f * sinf(PI * e); return a; }
    Aff S(int childN) const { float s = FIT / (childN + 2); return mul(obj(0), mul(moveTo(V(0, YOUTOP, 0)), mul(turnS(), scaleBy(s, s, s)))); }   // the spare
    Aff M0(int childN, vec3 p) const { return place(childN, p, turn()); }
    Aff place(int childN, vec3 p, const Aff& tn) const { float g = gulp < 1 ? sinf(gulp * PI) : 0, s = FIT / (childN + 2); p.y += YOUTOP * (1 + g * 0.12f) + hop(); Aff a = mul(moveTo(p), mul(tn, scaleBy(s * (1 + g * 0.05f), s * (1 + g * 0.12f), s * (1 + g * 0.05f)))); return a; }
    const Seg* now(int i) const { const Seg* g = 0; if (T < 1e8f) for (auto& s : st.seg) if (s.obj == i && (T >= s.t0 || !g)) g = &s; return g; }
    int faceOf(int i) const { const Level& l = L(); const Seg* g = now(i); if (!g) return l.face(cur.at[i]); if (T >= g->t1) return l.face(g->to); if (T < g->t0) return l.face(g->from); return g->up || g->down || l.face(g->from) != l.face(g->to) ? face() : l.face(g->to); }   // the side piece i is on. On its way between them that is the one that is up
    Aff obj(int i) const { // in the space of the side it is on
        const Seg* g = now(i); if (!g || T >= g->t1) return moveTo(cellPos(L(), g ? g->to : cur.at[i])); if (T < g->t0) return moveTo(cellPos(L(), g->from));
        const int F = face(), f0 = L().face(g->from); float u = (T - g->t0) / (g->t1 - g->t0); vec3 a = cellIn(L(), g->from, F), b = cellIn(L(), g->to, F); float sa = 1, sb = 1; const float s = FIT / (L().n + 2);
        if (!g->up && !g->down && f0 != L().face(g->to)) { // round the edge
            const float k = (float)DX[g->dir], t = PI * u; const vec3 p = cellPos(L(), g->from), q = cellPos(L(), g->to); Aff r = spinZ(-k * t); r.o = V(p.x + k * 1.55f * sinf(t), lerpf(p.y, -thick(L()) - q.y, 0.5f - 0.5f * cosf(t)), p.z); return f0 == F ? r : mul(tumble(L(), PI), r); }
        if (!g->up && !g->down) return moveTo(hopTo(cellPos(L(), g->from), cellPos(L(), g->to), g->t0 < 0.5f ? easeOut(u) : u));
        Aff m = M0(L().n, youPos()); if (rolling()) m = mul(inv(side(F)), m); Aff sp = g->via && i ? S(L().n) : m; for (int k = 0; k < g->up; k++) { a = xpt(m, a); sa *= s; } for (int k = g->down - 1; k >= 0; k--) { b = xpt(g->via >> k & 1 ? sp : m, b); sb *= s; } float e = easeIO(u), sc = expf(lerpf(logf(sa), logf(sb), e)); vec3 p = mixv(a, b, e); p.y += 0.55f * sinf(PI * u); Aff r = scaleBy(sc, sc, sc); r = mul(spinY(u * PI * 2 * (g->up ? -1 : 1)), r); r.o = p; return r;
    }
    // you and the spare as they are drawn, with this block turned over or not
    Aff me(int childN) const { return peek > 0 && L().two && !rolling() ? mul(side(face()), M(childN)) : M(childN); } Aff it(int childN) const { return mul(side(faceOf(0)), S(childN)); } bool itShown() const { return cur.sp && (both() || faceOf(0) == face()); }
    void tick(float dt) { T = tmin(T + dt, 1e9f); if (st.swap && T >= total) finish(); if (L().shut && T >= 0.8f) gate = damp(gate, allHeld(L(), cur) ? 1.0f : 0.0f, 1.3f, dt); bumpT += dt * 0.9f; gulp += dt * 0.55f; if (cheer >= 0) cheer += dt * 0.15f; }
};

struct Scene {
    FrameIn f; std::vector<Cmd> late; float time = 0; int depths = 0;
    void clear() { f.inst.clear(); f.lev.clear(); f.box.clear(); f.cmd.clear(); f.ui.clear(); depths = 0; }
    static void rows(vec4* r, const Aff& a) { vec4 x = { a.x.x, a.y.x, a.z.x, a.o.x }, y = { a.x.y, a.y.y, a.z.y, a.o.y }, z = { a.x.z, a.y.z, a.z.z, a.o.z }; r[0] = x; r[1] = y; r[2] = z; }
    void put(const Aff& W, const Aff& O, Mesh m, int lev, int own, int pipe = P_SOLID, vec3 tint = V(1, 1, 1), float glow = 0, float a = 0, float b = 0) { Inst i; rows(i.w, mul(W, O)); rows(i.l, O); vec4 t = { tint.x, tint.y, tint.z, glow }, q = { (float)lev, (float)own, a, b }; i.tint = t; i.misc = q; Cmd c = { pipe, m.first, m.count, (u32)f.inst.size() }; f.inst.push_back(i); f.cmd.push_back(c); }
    void board(const View& v, const Aff& W0, const View* parent, int parentLev, float haze, int childN, int hint, int slot = 0, float wake = 0, bool under = false) { // slot: 0 this board is you, 1 it is the spare. under: draw the side that is not up, for when both can be seen
        const Level& L = v.L(); const int F0 = v.face(), fc = under ? 1 - F0 : F0, nn = L.n * L.n; const Aff sd = v.side(fc), W = mul(W0, sd); const vec3 GONE = V(0, -90, 0); int id = (int)f.lev.size(); Lev l = {}; float s = len(W.z); vec3 sunW = norm(V(-0.50f, 0.80f, 0.42f)), wx = norm(W.x), wy = norm(W.y), wz = norm(W.z); vec4 li = { dot(sunW, wx), dot(sunW, wy), dot(sunW, wz), (float)v.theme() }; l.light = li; const vec3 hz = f.haze; vec4 hh = { hz.x, hz.y, hz.z, haze }; l.haze = hh; (void)s;
        l.info[0] = L.n; l.info[1] = (u32)f.box.size() / 2; l.info[3] = parent ? (u32)(parentLev + 1) | (parentLev >= 0 ? (u32)slot << 16 : 0) : 0; if (parent) rows(l.par, mul(inv(parent->side(parent->face())), mul(slot ? parent->it(L.n) : parent->me(L.n), sd))); for (int y = -1; y <= L.n; y++) for (int x = -1; x <= L.n; x++) if (wallRing(L, x, y, fc)) { int b = (y + 1) * (L.n + 2) + x + 1; l.walls[b >> 5] |= 1u << (b & 31); }
        auto box = [&](vec3 c, vec3 h) { vec4 a = { c.x, c.y, c.z, 0 }, b = { h.x, h.y, h.z, 0 }; f.box.push_back(a); f.box.push_back(b); }; vec3 yp = v.youPos(); yp.y += v.hop() + 0.34f; if (v.rolling()) yp = xpt(inv(sd), yp); else if (under) yp = GONE; float yk = 1; if (v.going()) { Aff y = v.M(L.n); yk = len(y.y) * (L.n + 2) / FIT; yp = y.o + V(0, (0.34f - YOUTOP) * yk, 0); } box(yp, V(0.43f, 0.34f, 0.43f) * yk); const State& cs = v.cur; std::vector<Aff> ob; for (int i = 0; i < cs.no; i++) { Aff o = v.obj(i); ob.push_back(o); float k = len(o.y); if (!i && cs.sp && v.going()) k *= 1 - smooth(0.15f, 0.5f, v.goE()); if (v.faceOf(i) != fc) { box(GONE, V(0.01f, 0.01f, 0.01f)); continue; } const bool la = i >= cs.no - cs.nb - cs.nk - cs.nl && i < cs.no - cs.nb - cs.nk; box(o.o + V(0, 0.4f * k, 0), (la ? V(0.28f, 0.40f, 0.28f) : V(0.39f, 0.4f, 0.39f)) * k); }
        l.info[2] = 1 + cs.no; vec3 sh[4]; int shD[4], nsh = 0; for (int d = 0; d < 4; d++) if (L.door[d + fc * 4] >= 0 && (L.shut >> (d + fc * 4) & 1) && v.gate < 0.97f) { const float e = (L.n - 1) * 0.5f, k = L.door[d + fc * 4] - e; sh[nsh] = V(DX[d] ? DX[d] * (e + 1) : k, -0.44f * v.gate, DY[d] ? DY[d] * (e + 1) : k); shD[nsh] = d; box(sh[nsh] + V(0, 0.20f, 0), DX[d] ? V(0.20f, 0.20f, 0.5f) : V(0.5f, 0.20f, 0.20f)); nsh++; l.info[2]++; }
        for (int y = 0; y < L.n; y++) for (int x = 0, e; x < L.n; x = e + 1) { for (e = x; e < L.n && L.hi[fc * nn + y * L.n + e]; e++) {} if (e == x) continue; const float o = (L.n - 1) * 0.5f; box(V((x + e - 1) * 0.5f - o, HIGH * 0.5f, y - o), V((e - x) * 0.5f, HIGH * 0.5f, 0.5f)); f.box[f.box.size() - 2].w = 1; l.info[2]++; } f.lev.push_back(l);
        auto kind = [&](int i) { return i >= cs.no - cs.nb ? M_BARREL : i >= cs.no - cs.nb - cs.nk ? M_CLING : i >= cs.no - cs.nb - cs.nk - cs.nl ? M_LADDER : M_CRATE; }; const vec3 PINK = V(1.0f, 0.36f, 0.62f);
        if (childN < 0) { // the outside is hidden: draw only the pieces that are on their way through a door
            l = f.lev.back(); l.haze.w = 0; f.lev.back() = l; for (int i = cs.sp; i < cs.no; i++) for (auto& g : v.st.seg) if (g.obj == i && (g.up || g.down) && v.T >= g.t0 && v.T < g.t1) put(W, ob[i], g_mesh[kind(i)], id, i + 1, P_SOLID, kind(i) == M_CLING ? PINK : V(1, 1, 1)); return; }
        float aw = slot ? wake : 1.0f; if (parent && parentLev >= 0 && parent->swapE() > 0) aw = slot ? parent->swapE() : 1 - parent->swapE(); const vec3 skin = mixv(V(0.16f, 0.36f, 0.92f), V(1.0f, 0.46f, 0.07f), aw); put(W, ident(), g_board[v.lv][fc], id, -1); if (!under) put(W, ident(), g_body[v.lv], id, -1, P_SOLID, skin);
        Sim sim; sim.L = &L; sim.s = cs; bool match = !cs.o && !cs.m && L.t[cs.you] == T_PAD && !v.busy();
        for (int c = fc * nn; c < fc * nn + nn; c++) { u8 t = L.t[c]; if (t < T_GOAL) continue; vec3 p = cellPos(L, c); p.y += 0.012f; if (t == T_GOAL) put(W, moveTo(p), g_mesh[M_GOAL], id, -1, P_BLEND, V(1, 1, 1), 0, sim.objAt(c) >= 0 ? 1.0f : 0.0f); if (t == T_PAD) put(W, moveTo(p), g_mesh[M_PAD], id, -1, P_BLEND, V(1, 1, 1), 0, match ? 1.0f : 0.0f); if (t == T_CW || t == T_CCW) put(W, moveTo(p), g_mesh[M_DISC], id, -1, P_SOLID, V(1, 1, 1), 0, t == T_CW ? 1.0f : -1.0f); if (t == T_MIRROR) put(W, moveTo(p), g_mesh[M_MIRROR], id, -1, P_SOLID); if (t == T_BED) put(W, moveTo(p), g_mesh[M_BED], id, -1, P_SOLID);
            if (t == T_BUTTON) { const bool on = v.T >= 0.8f ? cs.you == c || sim.objAt(c) >= 0 : false; put(W, moveTo(p), g_mesh[M_BUTTON], id, -1, P_SOLID, V(1, 1, 1), 0, on ? 1.0f : 0.0f); put(W, mul(moveTo(p), scaleBy(0.27f, on ? 0.03f : 0.11f, 0.27f)), g_mesh[M_BALL], id, -1, P_SOLID, on ? V(0.25f, 0.95f, 0.45f) : V(1.0f, 0.16f, 0.14f), 0.25f); } }
        for (int k = 0; k < nsh; k++) { const Aff o = mul(moveTo(sh[k]), spinY(shD[k] * PI / 2)); put(W, o, g_mesh[M_SHUT], id, 1 + cs.no + k, P_SOLID, V(1.35f, 0.30f, 0.26f), 0.12f); for (int e = -1; e <= 1; e += 2) put(W, mul(o, mul(moveTo(V(e * 0.32f, 0.40f, 0)), scaleBy(0.07f, 0.06f, 0.07f))), g_mesh[M_BALL], id, 1 + cs.no + k, P_SOLID, V(1.0f, 0.85f, 0.45f), 0.5f); }
        for (int i = cs.sp; i < cs.no; i++) { if (v.faceOf(i) != fc) continue; bool ba =i >= cs.no - cs.nb, on = L.t[cs.at[i]] == T_GOAL && !v.busy(); Aff o = ob[i]; if (ba && v.T < v.total) for (auto& g : v.st.seg) if (g.obj == i && v.T >= g.t0 && v.T < g.t1) { vec3 q = o.o; o = mul(o, spinY((v.T - g.t0) / (g.t1 - g.t0) * PI)); o.o = q; }
            if (kind(i) == M_LADDER) for (int d = 0; d < 4; d++) { const int q = L.next(cs.at[i], d); if (q < 0 || L.face(q) != L.face(cs.at[i]) || !L.rise(cs.at[i], q)) continue; const vec3 at = o.o; o = mul(o, spinY(d * PI / 2)); o.o = at; break; }   // it turns to the ledge it leans on
            if (kind(i) != M_CLING) { put(W, o, g_mesh[kind(i)], id, i + 1, P_SOLID, on ? V(1.05f, 1.12f, 1.02f) : V(1, 1, 1), on ? 0.18f : 0); continue; }
            // a clingy one: big worried eyes on you, and mitts that grab you when you are next to it
            put(W, o, g_mesh[M_CLING], id, i + 1, P_SOLID, PINK, on ? 0.22f : 0.04f); auto part = [&](vec3 p, vec3 r, vec3 col, float glow = 0) { put(W, mul(o, mul(moveTo(p), scaleBy(r.x, r.y, r.z))), g_mesh[M_BALL], id, i + 1, P_SOLID, col, glow); };
            vec3 to = v.youPos() - o.o; to.y = 0; const float dist = len(to); to = norm(to); const bool grab = dist < 1.35f && dist > 0.5f && fabsf(to.x * to.z) < 0.2f; const vec3 rt = V(-to.z, 0, to.x);
            for (int e = -1; e <= 1; e += 2) { const vec3 c = V(e * 0.165f, 0.50f, 0.395f); part(c, V(0.120f, 0.135f, 0.040f), V(1, 1, 1), 0.10f); part(c + V(to.x * 0.045f, -to.z * 0.045f, 0.026f), V(0.058f, 0.068f, 0.026f), V(0.10f, 0.05f, 0.12f)); part(c + V(-e * 0.02f, 0.155f, 0.010f), V(0.075f, 0.018f, 0.022f), V(0.55f, 0.10f, 0.30f));
                part(grab ? to * 0.46f + rt * (e * 0.23f) + V(0, 0.42f, 0) : V(e * 0.43f, 0.30f + 0.02f * sinf(time * 3 + e), 0.16f), V(0.085f, 0.085f, 0.085f), V(1.0f, 0.72f, 0.84f)); } part(V(0, 0.27f, 0.400f), V(0.060f, 0.020f, 0.018f), V(0.45f, 0.05f, 0.22f)); }
        for (int y = -1; y <= L.n; y++) for (int x = -1; x <= L.n; x++) { bool ring = x < 0 || y < 0 || x >= L.n || y >= L.n; if (!ring || !wallRing(L, x, y, fc)) continue; float r = hashf(x, y, v.lv * 31 + 7); bool corner = (x < 0 || x >= L.n) && (y < 0 || y >= L.n); if (r > (corner ? 0.75f : 0.16f) || y >= L.n) continue; float o = (L.n - 1) * 0.5f, k = 0.7f + r * 1.5f; if (corner) k = 0.8f + r * 0.4f; put(W, mul(moveTo(V(x - o, WALLH - 0.02f, y - o)), mul(spinY(r * 40), scaleBy(k, k, k))), g_mesh[M_TUFT], id, -1); }
        if (under) return; if (hint >= 0) { vec3 p = v.youPos(); p.y += YOUTOP + 0.42f + 0.05f * sinf(time * 6); put(W, mul(moveTo(p), spinY(hint * PI / 2)), g_mesh[M_ARROW], id, -1, P_SOLID, V(1, 1, 1), 0.3f); }
        // the face, shoes and gloves on the body of this board. One unit here is one cell of the board outside
        float F = (L.n + 2) / FIT; static const View still; const View& me = slot ? still : parent ? *parent : v; const bool asleep = aw < 0.5f; Aff C = mul(inv(sd), scaleBy(F, F, F)); const float up = v.lift(v.turned()) / F; auto ball = [&](vec3 p, vec3 r, vec3 col, float glow = 0) { if (p.y > -0.45f) p.y += up; put(W, mul(C, mul(moveTo(p), scaleBy(r.x, r.y, r.z))), g_mesh[M_BALL], id, -1, P_SOLID, col, glow); };
        float bl = fmodf(time + v.lv * 0.37f, 3.7f); float open = bl < 0.14f ? 0.10f : 1.0f; bool happy = me.cheer >= 0; int ld = w2l(me.lookD, me.cur.o, me.cur.m); vec3 look = V((float)DX[ld] * 0.030f, ld == DN ? 0.040f : ld == DS ? -0.022f : 0.0f, 0);
        for (int e = -1; e <= 1; e += 2) { vec3 p = V(e * 0.155f, -0.185f, 0.440f); if (asleep) { ball(p, V(0.112f, 0.125f, 0.045f), skin * 0.80f, 0.05f); ball(p + V(0, -0.055f, 0.026f), V(0.092f, 0.020f, 0.030f), V(0.03f, 0.04f, 0.14f)); continue; } ball(p, V(0.112f, (happy ? 0.150f : 0.140f) * tmax(open, 0.14f), 0.045f), V(1, 1, 1), 0.10f); if (open > 0.5f) { ball(p + look + V(-e * 0.018f, 0, 0.026f), V(0.055f, 0.080f, 0.030f), V(0.06f, 0.07f, 0.16f)); ball(p + look + V(-e * 0.018f + 0.020f, 0.032f, 0.050f), V(0.018f, 0.022f, 0.012f), V(1, 1, 1), 0.4f); } }
        float gp = me.gulp < 1 ? sinf(me.gulp * PI) : 0; ball(V(0, -0.355f, 0.430f), V(0.045f + gp * 0.05f + (happy ? 0.05f : 0), 0.012f + gp * 0.05f + (happy ? 0.03f : 0), 0.022f), V(0.30f, 0.04f, 0.05f));
        bool mov = me.T < 1; float ph = mov ? sinf(me.T * PI) : 0; int md = w2l(me.lookD, me.cur.o, me.cur.m); vec3 go = V((float)DX[md], 0, (float)DY[md]); int foot = (int)me.walk & 1;
        for (int e = 0; e < 2; e++) { float k = ph * (e == foot ? 1.0f : -0.6f); vec3 p = V(e ? 0.20f : -0.20f, -0.520f + tmax(0.0f, k) * 0.07f, 0.27f) + go * (k * 0.12f); ball(p, V(0.125f, 0.085f, 0.230f), mixv(V(0.95f, 0.42f, 0.08f), V(0.08f, 0.36f, 0.95f), aw)); ball(p + V(0, -0.058f, 0.008f), V(0.134f, 0.034f, 0.238f), V(0.10f, 0.11f, 0.22f)); ball(p + V(0, -0.004f, 0.150f), V(0.104f, 0.074f, 0.090f), V(1, 1, 1)); }
        bool psh = me.st.pushed && me.T < 1.3f; for (int e = -1; e <= 1; e += 2) { vec3 p = V(e * 0.485f, -0.30f + 0.012f * sinf(time * 2.4f + e), 0.13f); if (psh) { vec3 r = V(-go.z, 0, go.x); p = go * 0.47f + r * (e * 0.24f) + V(0, -0.24f, 0); } if (happy) p = V(e * 0.50f, -0.08f, 0.13f); ball(p, V(0.070f, 0.075f, 0.075f), V(1, 1, 1)); ball(p + V(-e * 0.02f, 0.03f, 0.06f), V(0.028f, 0.034f, 0.034f), V(1, 1, 1)); ball(p + V(0, -0.05f, 0), V(0.058f, 0.024f, 0.060f), V(0.15f, 0.40f, 0.95f)); }
        (void)childN;
    }
    // boards[k] is what is drawn k levels down. Everything past the end repeats the last one, everything above repeats `outer`.
    void nest(const View* const* boards, int nb, const View& outer, const Aff& root, float shift, int hint, float veil, float wake = 0) { // wake: how far you are into the spare
        auto at = [&](int k) -> const View& { return k < 0 ? outer : *boards[tmin(k, nb - 1)]; }; auto hz = [&](int k) { float x = shift - k; return x <= 0 ? 0.0f : clampf(x < 1 ? 0.36f * x : 0.36f + 0.36f * (x - 1), 0, 0.85f); };
        Aff up[2]; up[0] = mul(root, inv(outer.M(at(0).L().n))); up[1] = mul(up[0], inv(outer.M(outer.L().n)));
        // With a spare on the board there are two of you in every picture, so this is a tree. chain: still following you and not the spare. fix: one haze for the whole branch
        auto tree = [&](auto&& self, int k, const Aff& w, const View* par, int parLev, int slot, bool chain, float wk, float fix) -> void {
            if (k >= 7 || len(w.z) < (fix >= 0 ? 0.03f : chain ? 0.0004f : 0.004f) || f.lev.size() >= Renderer::MAX_LEV) return; const View& v = at(k); const int id = (int)f.lev.size(), n = at(k + 1).L().n; float h = fix >= 0 ? fix : hz(k); if (!par && wake > 0) h += (1 - h) * 0.99f * smooth(0.5f, 0.95f, wake);
            board(v, w, par, parLev, h, 0, !par && shift < 0.5f ? hint : -1, slot, wk); if (v.both() && f.lev.size() < Renderer::MAX_LEV) board(v, w, par, parLev, h, 0, -1, slot, wk, true); depths += chain; self(self, k + 1, mul(w, v.me(n)), &v, id, 0, chain, 0.0f, fix); if (v.itShown()) self(self, k + 1, mul(w, v.it(n)), &v, id, 1, false, par ? 0.0f : wake, fix); };
        int last = -1; for (int k = 1; k >= 0; k--) {
            float h = hz(-1 - k); h += (1 - h) * veil; const int id = (int)f.lev.size(), n = k ? outer.L().n : at(0).L().n; const bool hide = h > 0.995f; if (hide) { if (k) continue; board(outer, up[0], 0, 0, 0, -1, -1); } else { board(outer, up[k], k == 0 ? &outer : 0, last, h, 0, -1); if (outer.both()) board(outer, up[k], k == 0 ? &outer : 0, last, h, 0, -1, 0, 0, true); last = id; }
            if (outer.itShown() && (!hide || (outer.flying(0) && !outer.going()))) tree(tree, -k, mul(up[k], outer.it(n)), &outer, id, 1, false, 0.0f, hide ? 0.0f : h); }
        tree(tree, 0, root, 0, 0, 0, true, 0.0f, -1.0f);
    }
    // The way from this picture to the one t boards further in: turn and grow around the one point that is the same in all of them.
    static Aff spiral(const Aff& A, float t) {
        Aff T = inv(A); float s = len(T.y); bool flip = dot(cross(T.x, T.y), T.z) < 0; vec3 zx = T.z * (1 / s); float yaw = atan2f(-zx.x, zx.z); Aff D = { V(1 - T.x.x, -T.x.y, -T.x.z), V(-T.y.x, 1 - T.y.y, -T.y.z), V(-T.z.x, -T.z.y, 1 - T.z.z), V(0, 0, 0) }; vec3 c = xpt(inv(D), T.o); float k = powf(s, t), fx = flip ? 1 - 2 * easeIO(t) : 1; if (fabsf(fx) < 0.02f) fx = 0.02f;
        Aff r = mul(spinY(yaw * t), scaleBy(k * fx, k, k)); r.o = c - xdir(r, c); return r;
    }
    void camera(float n, float yaw, float pitch, float dist, float aspect, float offX, const View* roll = 0) { // roll: step back while this one turns over
        const float fov = 30 * PI / 180; float sz = n + 2; vec3 t = V(0, 0, 0.075f * sz); if (roll && roll->both()) { const float s = fabsf(sinf(roll->turned())); t.y = sz * 0.36f * s; dist *= 1 + 0.75f * s; } float d = sz * 2.12f * dist * tmax(1.0f, 1.25f / aspect); vec3 dir = V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)), eye = t + dir * d, fw = dir * -1, r = norm(cross(fw, V(0, 1, 0))), u = cross(r, fw); float g = 1 / tanf(fov / 2), zn = 0.05f; f.cam = eye;
        float m[16] = { r.x * g / aspect + fw.x * offX, -u.x * g, 0, fw.x, r.y * g / aspect + fw.y * offX, -u.y * g, 0, fw.y, r.z * g / aspect + fw.z * offX, -u.z * g, 0, fw.z, -dot(r, eye) * g / aspect - dot(fw, eye) * offX, dot(u, eye) * g, zn, -dot(fw, eye) }; memcpy(f.vp, m, sizeof m);
    }
};
