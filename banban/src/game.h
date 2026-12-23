// game.h - one board being played, its animation, and the drawing of a board inside itself inside itself.
#pragma once
#include "models.h"
#include "levels.h"
#include "audio.h"

static Level g_lv[NLEVELS]; static State g_start[NLEVELS]; static Mesh g_board[NLEVELS];
static const vec3 HAZE[THEMES] = { { 0.55f, 0.83f, 0.96f }, { 0.74f, 0.80f, 0.90f }, { 0.97f, 0.76f, 0.58f }, { 0.76f, 0.58f, 0.97f }, { 0.80f, 0.90f, 1.0f }, { 0.50f, 0.44f, 0.86f } };
static const char* CHNAME[THEMES] = { "Turquoise Coast", "Graffiti District", "Harbor Town", "Music Planet", "Snow Resort", "Cosmic Station" };
static inline float easeIO(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static inline float easeOut(float t) { t = clampf(t, 0, 1); return 1 - (1 - t) * (1 - t); }

struct View { // a board and whatever it is in the middle of doing
    int lv = 0; State prev, cur; Step st; float T = 1e9f, total = 0; int bumpD = -1; float bumpT = 9; float gulp = 9, cheer = -1; int lookD = 2; float walk = 0;
    const Level& L() const { return g_lv[lv]; } int theme() const { return lv / 8; }
    void reset(int l) { *this = View(); lv = l; prev = cur = g_start[l]; }
    float spinAt() const { float m = 1; for (auto& s : st.seg) m = tmax(m, s.t1); return m; }
    void begin(const State& from, const State& to, const Step& s) { prev = from; cur = to; st = s; T = 0; float m = spinAt(); total = m + (s.spun || s.flipped ? 1.7f : 0); }
    bool busy() const { return T < total; }
    float spinE() const { return !st.spun && !st.flipped ? 1.0f : easeIO((T - spinAt()) / 1.7f); }
    vec3 youPos() const { vec3 a = cellPos(L(), prev.you), b = cellPos(L(), cur.you); vec3 p = mixv(a, b, easeOut(T)); if (bumpD >= 0 && bumpT < 1) p += V((float)DX[bumpD], 0, (float)DY[bumpD]) * (0.09f * sinf(bumpT * PI)); return p; }
    // board space of the child board -> this board's space
    Aff turn() const { float e = spinE(); if (T >= total) return mul(spinY(cur.o * PI / 2), scaleBy(cur.m ? -1.0f : 1.0f, 1, 1)); Aff r = mul(spinY((prev.o + st.spun * e) * PI / 2), scaleBy(prev.m ? -1.0f : 1.0f, 1, 1)); if (st.flipped) { float c = cosf(PI * e); if (fabsf(c) < 0.03f) c = c < 0 ? -0.03f : 0.03f; r = mul(scaleBy(c, 1, 1), r); } return r; }
    float hop() const { float h = 0; if (st.flipped && T < total) h += 0.35f * sinf(PI * clampf((T - spinAt()) / 1.7f, 0, 1)); if (cheer >= 0) h += 0.35f * fabsf(sinf(cheer * 9)) * smooth(0.8f, 0.3f, cheer); return h; }
    Aff M(int childN) const { float g = gulp < 1 ? sinf(gulp * PI) : 0, s = FIT / (childN + 2); vec3 p = youPos(); p.y = YOUTOP * (1 + g * 0.12f) + hop(); Aff a = mul(moveTo(p), mul(turn(), scaleBy(s * (1 + g * 0.05f), s * (1 + g * 0.12f), s * (1 + g * 0.05f)))); return a; }
    Aff obj(int i) const {
        const Seg* g = 0; for (auto& s : st.seg) if (s.obj == i && (T >= s.t0 || !g)) g = &s; if (!g || T >= 1e8f || (T >= g->t1)) { return moveTo(cellPos(L(), g && T < 1e8f ? g->to : cur.at[i])); } if (T < g->t0) return moveTo(cellPos(L(), g->from));
        float u = (T - g->t0) / (g->t1 - g->t0); vec3 a = cellPos(L(), g->from), b = cellPos(L(), g->to); float sa = 1, sb = 1; const float s = FIT / (L().n + 2); if (!g->up && !g->down) { float e = g->t0 < 0.5f ? easeOut(u) : u; return moveTo(mixv(a, b, e)); }
        Aff m = M(L().n); for (int k = 0; k < g->up; k++) { a = xpt(m, a); sa *= s; } for (int k = 0; k < g->down; k++) { b = xpt(m, b); sb *= s; } float e = easeIO(u), sc = expf(lerpf(logf(sa), logf(sb), e)); vec3 p = mixv(a, b, e); p.y += 0.55f * sinf(PI * u); Aff r = scaleBy(sc, sc, sc); r = mul(spinY(u * PI * 2 * (g->up ? -1 : 1)), r); r.o = p; return r;
    }
    void tick(float dt) { T = tmin(T + dt, 1e9f); bumpT += dt * 0.9f; gulp += dt * 0.55f; if (cheer >= 0) cheer += dt * 0.15f; }
};

struct Scene {
    FrameIn f; std::vector<Cmd> late; float time = 0; int depths = 0;
    void clear() { f.inst.clear(); f.lev.clear(); f.box.clear(); f.cmd.clear(); f.ui.clear(); depths = 0; }
    static void rows(vec4* r, const Aff& a) { vec4 x = { a.x.x, a.y.x, a.z.x, a.o.x }, y = { a.x.y, a.y.y, a.z.y, a.o.y }, z = { a.x.z, a.y.z, a.z.z, a.o.z }; r[0] = x; r[1] = y; r[2] = z; }
    void put(const Aff& W, const Aff& O, Mesh m, int lev, int own, int pipe = P_SOLID, vec3 tint = V(1, 1, 1), float glow = 0, float a = 0, float b = 0) { Inst i; rows(i.w, mul(W, O)); rows(i.l, O); vec4 t = { tint.x, tint.y, tint.z, glow }, q = { (float)lev, (float)own, a, b }; i.tint = t; i.misc = q; Cmd c = { pipe, m.first, m.count, (u32)f.inst.size() }; f.inst.push_back(i); f.cmd.push_back(c); }
    void board(const View& v, const Aff& W, const View* parent, int parentLev, float haze, int childN, int hint) {
        const Level& L = v.L(); int id = (int)f.lev.size(); Lev l = {}; float s = len(W.z); vec3 sunW = norm(V(-0.50f, 0.80f, 0.42f)), wx = norm(W.x), wy = norm(W.y), wz = norm(W.z); vec4 li = { dot(sunW, wx), dot(sunW, wy), dot(sunW, wz), (float)v.theme() }; l.light = li; const vec3 hz = f.haze; vec4 hh = { hz.x, hz.y, hz.z, haze }; l.haze = hh; (void)s;
        l.info[0] = L.n; l.info[1] = (u32)f.box.size() / 2; l.info[3] = parent ? parentLev + 1 : 0; if (parent) rows(l.par, parent->M(L.n)); for (int y = -1; y <= L.n; y++) for (int x = -1; x <= L.n; x++) if (wallRing(L, x, y)) { int b = (y + 1) * (L.n + 2) + x + 1; l.walls[b >> 5] |= 1u << (b & 31); }
        auto box = [&](vec3 c, vec3 h) { vec4 a = { c.x, c.y, c.z, 0 }, b = { h.x, h.y, h.z, 0 }; f.box.push_back(a); f.box.push_back(b); }; vec3 yp = v.youPos(); yp.y = v.hop() + 0.34f; box(yp, V(0.43f, 0.34f, 0.43f)); const State& cs = v.cur; std::vector<Aff> ob; for (int i = 0; i < cs.no; i++) { Aff o = v.obj(i); ob.push_back(o); float k = len(o.y); box(o.o + V(0, 0.4f * k, 0), V(0.39f, 0.4f, 0.39f) * k); } l.info[2] = 1 + cs.no; f.lev.push_back(l);
        if (childN < 0) { // the outside is hidden: draw only the pieces that are on their way through a door
            l = f.lev.back(); l.haze.w = 0; f.lev.back() = l; for (int i = 0; i < cs.no; i++) for (auto& g : v.st.seg) if (g.obj == i && (g.up || g.down) && v.T >= g.t0 && v.T < g.t1) put(W, ob[i], g_mesh[i >= cs.no - cs.nb ? M_BARREL : M_CRATE], id, i + 1); return; }
        put(W, ident(), g_board[v.lv], id, -1);
        Sim sim; sim.L = &L; sim.s = cs; bool match = !cs.o && !cs.m && L.t[cs.you] == T_PAD && !v.busy();
        for (int c = 0; c < L.n * L.n; c++) { u8 t = L.t[c]; if (t < T_GOAL) continue; vec3 p = cellPos(L, c); p.y = 0.012f; if (t == T_GOAL) put(W, moveTo(p), g_mesh[M_GOAL], id, -1, P_BLEND, V(1, 1, 1), 0, sim.objAt(c) >= 0 ? 1.0f : 0.0f); if (t == T_PAD) put(W, moveTo(p), g_mesh[M_PAD], id, -1, P_BLEND, V(1, 1, 1), 0, match ? 1.0f : 0.0f); if (t == T_CW || t == T_CCW) put(W, moveTo(p), g_mesh[M_DISC], id, -1, P_SOLID, V(1, 1, 1), 0, t == T_CW ? 1.0f : -1.0f); if (t == T_MIRROR) put(W, moveTo(p), g_mesh[M_MIRROR], id, -1, P_SOLID); }
        for (int i = 0; i < cs.no; i++) { bool ba = i >= cs.no - cs.nb, on = L.t[cs.at[i]] == T_GOAL && !v.busy(); Aff o = ob[i]; if (ba && v.T < v.total) for (auto& g : v.st.seg) if (g.obj == i && v.T >= g.t0 && v.T < g.t1) { vec3 q = o.o; o = mul(o, spinY((v.T - g.t0) / (g.t1 - g.t0) * PI)); o.o = q; } put(W, o, g_mesh[ba ? M_BARREL : M_CRATE], id, i + 1, P_SOLID, on ? V(1.05f, 1.12f, 1.02f) : V(1, 1, 1), on ? 0.18f : 0); }
        for (int y = -1; y <= L.n; y++) for (int x = -1; x <= L.n; x++) { bool ring = x < 0 || y < 0 || x >= L.n || y >= L.n; if (!ring || !wallRing(L, x, y)) continue; float r = hashf(x, y, v.lv * 31 + 7); bool corner = (x < 0 || x >= L.n) && (y < 0 || y >= L.n); if (r > (corner ? 0.75f : 0.16f) || y >= L.n) continue; float o = (L.n - 1) * 0.5f, k = 0.7f + r * 1.5f; if (corner) k = 0.8f + r * 0.4f; put(W, mul(moveTo(V(x - o, WALLH - 0.02f, y - o)), mul(spinY(r * 40), scaleBy(k, k, k))), g_mesh[M_TUFT], id, -1); }
        if (hint >= 0) { vec3 p = v.youPos(); p.y = YOUTOP + 0.42f + 0.05f * sinf(time * 6); put(W, mul(moveTo(p), spinY(hint * PI / 2)), g_mesh[M_ARROW], id, -1, P_SOLID, V(1, 1, 1), 0.3f); }
        // the face, shoes and gloves on the body of this board. One unit here is one cell of the board outside
        float F = (L.n + 2) / FIT; const View& me = parent ? *parent : v; Aff C = scaleBy(F, F, F); auto ball = [&](vec3 p, vec3 r, vec3 col, float glow = 0) { put(W, mul(C, mul(moveTo(p), scaleBy(r.x, r.y, r.z))), g_mesh[M_BALL], id, -1, P_SOLID, col, glow); };
        float bl = fmodf(time + v.lv * 0.37f, 3.7f); float open = bl < 0.14f ? 0.10f : 1.0f; bool happy = me.cheer >= 0; int ld = w2l(me.lookD, me.cur.o, me.cur.m); vec3 look = V((float)DX[ld] * 0.030f, ld == DN ? 0.040f : ld == DS ? -0.022f : 0.0f, 0);
        for (int e = -1; e <= 1; e += 2) { vec3 p = V(e * 0.155f, -0.185f, 0.440f); ball(p, V(0.112f, (happy ? 0.150f : 0.140f) * tmax(open, 0.14f), 0.045f), V(1, 1, 1), 0.10f); if (open > 0.5f) { ball(p + look + V(-e * 0.018f, 0, 0.026f), V(0.055f, 0.080f, 0.030f), V(0.06f, 0.07f, 0.16f)); ball(p + look + V(-e * 0.018f + 0.020f, 0.032f, 0.050f), V(0.018f, 0.022f, 0.012f), V(1, 1, 1), 0.4f); } }
        float gp = me.gulp < 1 ? sinf(me.gulp * PI) : 0; ball(V(0, -0.355f, 0.430f), V(0.045f + gp * 0.05f + (happy ? 0.05f : 0), 0.012f + gp * 0.05f + (happy ? 0.03f : 0), 0.022f), V(0.30f, 0.04f, 0.05f));
        bool mov = me.T < 1; float ph = mov ? sinf(me.T * PI) : 0; int md = w2l(me.lookD, me.cur.o, me.cur.m); vec3 go = V((float)DX[md], 0, (float)DY[md]); int foot = (int)me.walk & 1;
        for (int e = 0; e < 2; e++) { float k = ph * (e == foot ? 1.0f : -0.6f); vec3 p = V(e ? 0.20f : -0.20f, -0.520f + tmax(0.0f, k) * 0.07f, 0.27f) + go * (k * 0.12f); ball(p, V(0.125f, 0.085f, 0.230f), V(0.08f, 0.36f, 0.95f)); ball(p + V(0, -0.058f, 0.008f), V(0.134f, 0.034f, 0.238f), V(0.10f, 0.11f, 0.22f)); ball(p + V(0, -0.004f, 0.150f), V(0.104f, 0.074f, 0.090f), V(1, 1, 1)); }
        bool psh = me.st.pushed && me.T < 1.3f; for (int e = -1; e <= 1; e += 2) { vec3 p = V(e * 0.485f, -0.30f + 0.012f * sinf(time * 2.4f + e), 0.13f); if (psh) { vec3 r = V(-go.z, 0, go.x); p = go * 0.47f + r * (e * 0.24f) + V(0, -0.24f, 0); } if (happy) p = V(e * 0.50f, -0.08f, 0.13f); ball(p, V(0.070f, 0.075f, 0.075f), V(1, 1, 1)); ball(p + V(-e * 0.02f, 0.03f, 0.06f), V(0.028f, 0.034f, 0.034f), V(1, 1, 1)); ball(p + V(0, -0.05f, 0), V(0.058f, 0.024f, 0.060f), V(0.15f, 0.40f, 0.95f)); }
        (void)childN;
    }
    // boards[k] is what is drawn k levels down. Everything past the end repeats the last one, everything above repeats `outer`.
    void nest(const View* const* boards, int nb, const View& outer, const Aff& root, float shift, int hint, float veil) {
        auto at = [&](int k) -> const View& { return k < 0 ? outer : *boards[tmin(k, nb - 1)]; }; auto hz = [&](int k) { float x = shift - k; return x <= 0 ? 0.0f : clampf(x < 1 ? 0.36f * x : 0.36f + 0.36f * (x - 1), 0, 0.85f); };
        Aff w = root; Aff up[2]; up[0] = mul(root, inv(outer.M(at(0).L().n))); up[1] = mul(up[0], inv(outer.M(outer.L().n)));
        for (int k = 1; k >= 0; k--) { float h = hz(-1 - k); h += (1 - h) * veil; if (h > 0.995f) { if (k == 0) board(outer, up[0], 0, 0, 0, -1, -1); continue; } board(outer, up[k], k == 0 ? &outer : 0, (int)f.lev.size() - 1, h, 0, -1); }
        int base = (int)f.lev.size(); for (int k = 0; k < 7; k++) { float s = len(w.z); if (s < 0.0004f) break; const View& v = at(k); board(v, w, k ? &at(k - 1) : 0, base + k - 1, hz(k), 0, k == 0 && shift < 0.5f ? hint : -1); depths++; w = mul(w, v.M(at(k + 1).L().n)); }
    }
    // The way from this picture to the one t boards further in: turn and grow around the one point that is the same in all of them.
    static Aff spiral(const Aff& A, float t) {
        Aff T = inv(A); float s = len(T.y); bool flip = dot(cross(T.x, T.y), T.z) < 0; vec3 zx = T.z * (1 / s); float yaw = atan2f(-zx.x, zx.z); Aff D = { V(1 - T.x.x, -T.x.y, -T.x.z), V(-T.y.x, 1 - T.y.y, -T.y.z), V(-T.z.x, -T.z.y, 1 - T.z.z), V(0, 0, 0) }; vec3 c = xpt(inv(D), T.o); float k = powf(s, t), fx = flip ? 1 - 2 * easeIO(t) : 1; if (fabsf(fx) < 0.02f) fx = 0.02f;
        Aff r = mul(spinY(yaw * t), scaleBy(k * fx, k, k)); r.o = c - xdir(r, c); return r;
    }
    void camera(float n, float yaw, float pitch, float dist, float aspect, float offX) {
        const float fov = 30 * PI / 180; float sz = n + 2; vec3 t = V(0, 0, 0.075f * sz); float d = sz * 2.12f * dist * tmax(1.0f, 1.25f / aspect); vec3 dir = V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)), eye = t + dir * d, fw = dir * -1, r = norm(cross(fw, V(0, 1, 0))), u = cross(r, fw); float g = 1 / tanf(fov / 2), zn = 0.05f; f.cam = eye;
        float m[16] = { r.x * g / aspect + fw.x * offX, -u.x * g, 0, fw.x, r.y * g / aspect + fw.y * offX, -u.y * g, 0, fw.y, r.z * g / aspect + fw.z * offX, -u.z * g, 0, fw.z, -dot(r, eye) * g / aspect - dot(fw, eye) * offX, dot(u, eye) * g, zn, -dot(fw, eye) }; memcpy(f.vp, m, sizeof m);
    }
};
