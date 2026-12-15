// models.h - every station module, item, drone, astronaut and ship, assembled from primitives with procedural materials.
// Modules are built in a local frame: +X is the front (where the output port is), +Y up, footprint centred on the origin,
// the deck surface at y = 0.
#pragma once
#include "sim.h"
#include "render.h"

struct Mat { vec3 c; float metal, rough; int pat; float emis, extra; };
static inline Mat MT(vec3 c, float metal, float rough, int pat = 0, float emis = 0, float extra = 0) { Mat m = { c, metal, rough, pat, emis, extra }; return m; }
static const Mat M_HULL = MT(V(0.80f, 0.81f, 0.83f), 0.15f, 0.42f, 1);
static const Mat M_HULL2 = MT(V(0.50f, 0.53f, 0.57f), 0.45f, 0.36f, 1);
static const Mat M_DECK = MT(V(0.26f, 0.28f, 0.31f), 0.7f, 0.45f, 1);
static const Mat M_DARK = MT(V(0.08f, 0.09f, 0.10f), 0.85f, 0.32f);
static const Mat M_STEEL = MT(V(0.60f, 0.62f, 0.66f), 0.92f, 0.26f);
static const Mat M_GOLD = MT(V(1.0f, 0.72f, 0.30f), 1.0f, 0.25f, 3);
static const Mat M_SILVER = MT(V(0.86f, 0.87f, 0.90f), 1.0f, 0.22f, 3);
static const Mat M_TRUSS = MT(V(0.46f, 0.48f, 0.52f), 0.85f, 0.35f, 10);
static const Mat M_SOLAR = MT(V(0.1f, 0.1f, 0.2f), 0.3f, 0.2f, 2);
static const Mat M_RAD = MT(V(0.86f, 0.86f, 0.84f), 0.1f, 0.5f, 5);
static const Mat M_HAZ = MT(V(1, 1, 1), 0, 0.5f, 6);
static const Mat M_WHITE = MT(V(0.88f, 0.89f, 0.9f), 0.05f, 0.35f);
static inline Mat M_GLOW(vec3 c, float e) { return MT(c, 0, 0.5f, 16, e); }
static inline Mat M_ACC(vec3 c) { return MT(c, 0.35f, 0.32f); }
static inline Mat M_WIN(float row, float e = 1) { return MT(V(0.75f, 0.77f, 0.8f), 0.2f, 0.4f, 4, e, row); }

static inline Xf TRS(vec3 t, const Xf& r, vec3 s) { Xf m = { r.x * s.x, r.y * s.y, r.z * s.z, t }; return m; }

struct Emit {
    FrameDesc* f = 0; bool ghost = false; vec3 tint = V(0.3f, 1, 0.5f); float alpha = 1; float t = 0; Xf base = xfIdent();
    void put(int prim, const Xf& m, const Mat& mt) {
        Inst in; in.r[0] = m.x.x; in.r[1] = m.y.x; in.r[2] = m.z.x; in.r[3] = m.t.x; in.r[4] = m.x.y; in.r[5] = m.y.y; in.r[6] = m.z.y; in.r[7] = m.t.y; in.r[8] = m.x.z; in.r[9] = m.y.z; in.r[10] = m.z.z; in.r[11] = m.t.z;
        if (ghost) { in.col[0] = tint.x; in.col[1] = tint.y; in.col[2] = tint.z; in.col[3] = alpha; in.prm[0] = 0; in.prm[1] = mt.pat == 10 ? 10.0f : 0.0f; in.prm[2] = 0; in.prm[3] = 0; f->ghost[prim].push_back(in); return; }
        in.col[0] = mt.c.x; in.col[1] = mt.c.y; in.col[2] = mt.c.z; in.col[3] = mt.metal; in.prm[0] = mt.rough; in.prm[1] = (float)mt.pat; in.prm[2] = mt.emis; in.prm[3] = mt.extra;
        f->opaque[prim].push_back(in);
    }
    void P(int prim, vec3 c, vec3 s, const Mat& m) { put(prim, mul(base, xfS(c, s.x, s.y, s.z)), m); }
    void PR(int prim, vec3 c, const Xf& r, vec3 s, const Mat& m) { put(prim, mul(base, TRS(c, r, s)), m); }
    void PX(int prim, const Xf& local, const Mat& m) { put(prim, mul(base, local), m); }
    void rod(vec3 a, vec3 b, float r, const Mat& m) { put(PR_CYL, mul(base, xfAlong(a, b, r * 2)), m); }
    void glowW(vec3 p, float size, vec3 col, float k) {
        if (ghost || k <= 0.001f) return; Inst in; memset(&in, 0, sizeof in); in.r[0] = size; in.r[3] = p.x; in.r[7] = p.y; in.r[11] = p.z; in.col[0] = col.x; in.col[1] = col.y; in.col[2] = col.z; in.col[3] = 1; in.prm[1] = 9; in.prm[2] = k; f->glow.push_back(in);
    }
    void glow(vec3 lp, float size, vec3 col, float k) { glowW(mul(base, lp), size * len(base.x), col, k); }
};

struct ModelCtx { const Sim* s; const Bld* b; float t, work; vec3 sunL; int idx; };

static void deck(Emit& e, float W, float H, bool lattice = true) {
    e.P(PR_BOX, V(0, -0.08f, 0), V(W - 0.04f, 0.14f, H - 0.04f), M_DECK);
    if (lattice) e.P(PR_CUBE, V(0, -0.42f, 0), V(W - 0.3f, 0.5f, H - 0.3f), M_TRUSS);
}
static float g_portZ = 0;   // local z of the output port cell (off-centre on even-sized sides), set by drawModel
static void portArrow(Emit& e, float W, float on) {
    vec3 c = V(W * 0.5f - 0.12f, 0.02f, g_portZ); Mat m = M_GLOW(V(0.3f, 0.85f, 1.0f), 0.6f + on * 2.0f);
    e.PR(PR_BOX, c + V(-0.05f, 0, 0.07f), xfRotY(0.7f), V(0.18f, 0.03f, 0.035f), m);
    e.PR(PR_BOX, c + V(-0.05f, 0, -0.07f), xfRotY(-0.7f), V(0.18f, 0.03f, 0.035f), m);
}
static void beacon(Emit& e, vec3 p, vec3 col, float t, float ph) {
    float bl = fmodf(t * 0.8f + ph, 1.0f) < 0.12f ? 1.0f : 0.0f;
    e.P(PR_SPHERE, p, V(0.07f, 0.07f, 0.07f), M_GLOW(col, 0.5f + bl * 6));
    if (bl > 0) e.glow(p, 0.9f, col, 1.2f);
}

static void modelCore(Emit& e, const ModelCtx& m) {
    deck(e, 3, 3);
    e.P(PR_CYL, V(0, 0.75f, 0), V(2.3f, 1.3f, 2.3f), M_WIN(0.2f, 1.2f));
    e.P(PR_CYL, V(0, 0.08f, 0), V(2.5f, 0.16f, 2.5f), M_HULL2);
    e.P(PR_TORUS, V(0, 1.42f, 0), V(2.45f, 0.9f, 2.45f), M_GOLD);
    e.P(PR_DOME, V(0, 1.4f, 0), V(2.1f, 1.3f, 2.1f), M_HULL);
    for (int i = 0; i < 4; i++) { float a = i * PI * 0.5f + PI * 0.25f; vec3 d = V(cosf(a), 0, sinf(a));
        e.rod(d * 1.05f + V(0, 0.7f, 0), d * 1.45f + V(0, 0.7f, 0), 0.26f, M_HULL);
        e.PR(PR_RING, d * 1.42f + V(0, 0.7f, 0), xfAlong(V(0, 0, 0), d, 1), V(0.62f, 0.62f, 0.62f), M_GOLD);
        beacon(e, d * 1.5f + V(0, 1.0f, 0), V(1, 0.2f, 0.15f), m.t, i * 0.25f); }
    e.rod(V(0, 2.0f, 0), V(0, 3.1f, 0), 0.05f, M_STEEL);
    { Xf r = mul(xfRotY(m.t * 0.25f), xfRotX(0.6f)); e.PR(PR_DISH, V(0, 2.9f, 0), r, V(0.9f, 0.9f, 0.9f), M_WHITE); e.PR(PR_CYL, V(0, 2.9f, 0), mul(r, xfT(0, 0.2f, 0)), V(0.04f, 0.4f, 0.04f), M_STEEL); }
    beacon(e, V(0, 3.15f, 0), V(1, 0.25f, 0.2f), m.t, 0.5f);
    e.P(PR_BOX, V(0, 1.95f, 0.55f), V(0.4f, 0.25f, 0.25f), M_HULL2);
    for (int i = 0; i < 2; i++) e.P(PR_BOX, V(0, 1.2f, (i ? 1 : -1) * 1.25f), V(1.6f, 0.5f, 0.05f), M_RAD);
    portArrow(e, 3, m.b->filter > 0 ? m.b->act : 0);
}
static void modelTube(Emit& e, const ModelCtx& m) {
    float sp = m.s ? m.s->tubeSpeed() : 1;
    int in = (m.s && m.b) ? m.s->tubeIn(*m.b) : -1;
    if (in >= 0) {   // corner piece: a quarter arc from the feeding side to the front
        float sz = in == ((m.b->rot + 1) & 3) ? 1.0f : -1.0f; vec3 K = V(0.5f, 0, 0.5f * sz);
        e.P(PR_BOX, V(0, -0.07f, 0), V(0.96f, 0.12f, 0.96f), M_DECK);
        Mat belt = MT(V(0.18f, 0.2f, 0.22f), 0.6f, 0.4f, 7, 0.4f + m.b->act * 0.8f, sp * 1.0f);
        Mat rail = M_ACC(sp > 1.5f ? V(0.3f, 0.55f, 1.0f) : V(0.2f, 0.75f, 0.9f));
        const int N = 6;
        for (int i = 0; i < N; i++) { float th = (i + 0.5f) / N * PI * 0.5f;
            vec3 rad = V(-cosf(th), 0, -sz * sinf(th)); vec3 tg = V(sinf(th), 0, -sz * cosf(th)); float a = atan2f(-tg.z, tg.x); Xf r = xfRotY(a);
            float ang = PI * 0.5f / N;
            e.PR(PR_BOX, K + rad * 0.5f, r, V(0.5f * ang * 1.12f, 0.04f, 0.6f), belt);
            e.PR(PR_BOX, K + rad * 0.15f + V(0, 0.05f, 0), r, V(0.15f * ang * 1.3f + 0.02f, 0.12f, 0.06f), rail);
            e.PR(PR_BOX, K + rad * 0.85f + V(0, 0.05f, 0), r, V(0.85f * ang * 1.1f, 0.12f, 0.06f), rail); }
        return;
    }
    e.P(PR_BOX, V(0, -0.07f, 0), V(1.0f, 0.12f, 0.86f), M_DECK);
    e.P(PR_BOX, V(0, 0.0f, 0), V(1.0f, 0.04f, 0.6f), MT(V(0.18f, 0.2f, 0.22f), 0.6f, 0.4f, 7, 0.4f + m.b->act * 0.8f, sp * 1.0f));
    Mat rail = M_ACC(sp > 1.5f ? V(0.3f, 0.55f, 1.0f) : V(0.2f, 0.75f, 0.9f));
    e.P(PR_BOX, V(0, 0.05f, 0.35f), V(1.0f, 0.12f, 0.06f), rail); e.P(PR_BOX, V(0, 0.05f, -0.35f), V(1.0f, 0.12f, 0.06f), rail);
    e.P(PR_BOX, V(0.0f, 0.0f, 0.4f), V(0.08f, 0.16f, 0.1f), M_DARK); e.P(PR_BOX, V(0.0f, 0.0f, -0.4f), V(0.08f, 0.16f, 0.1f), M_DARK);
}
static void modelTruss(Emit& e, const ModelCtx&) {
    e.P(PR_CUBE, V(0, -0.05f, 0), V(0.98f, 0.5f, 0.98f), M_TRUSS);
    for (int i = 0; i < 4; i++) { float x = (i & 1) ? 0.45f : -0.45f, z = (i & 2) ? 0.45f : -0.45f; e.P(PR_SPHERE, V(x, 0.2f, z), V(0.1f, 0.1f, 0.1f), M_STEEL); }
}
static void modelRouter(Emit& e, const ModelCtx& m) {
    e.P(PR_BOX, V(0, -0.07f, 0), V(0.96f, 0.12f, 0.96f), M_DECK);
    for (int d = 0; d < 4; d++) e.P(PR_BOX, V(DX[d] * 0.33f, 0.08f, DZ[d] * 0.33f), V(d & 1 ? 0.5f : 0.34f, 0.12f, d & 1 ? 0.34f : 0.5f), M_HULL2);
    e.P(PR_CYL, V(0, 0.18f, 0), V(0.62f, 0.32f, 0.62f), M_HULL);
    e.P(PR_RING, V(0, 0.36f, 0), V(0.66f, 0.8f, 0.66f), M_GLOW(V(0.3f, 0.85f, 1), 1.5f + m.b->n));
    for (int i = 0; i < 3; i++) { float a = m.t * 2.0f + i * 2.094f; e.P(PR_BOX, V(cosf(a) * 0.22f, 0.38f, sinf(a) * 0.22f), V(0.08f, 0.05f, 0.08f), M_GLOW(V(0.4f, 0.9f, 1), 3)); }
}
static void modelSorter(Emit& e, const ModelCtx& m) {
    e.P(PR_BOX, V(0, -0.07f, 0), V(0.96f, 0.12f, 0.96f), M_DECK);
    e.P(PR_BOX, V(0, 0.16f, 0), V(0.78f, 0.3f, 0.78f), M_HULL2);
    e.PR(PR_WEDGE, V(0.28f, 0.33f, 0), xfRotZ(-0.785f), V(0.14f, 0.14f, 0.3f), M_GLOW(V(0.3f, 0.85f, 1), 2));
    vec3 fc = m.b->filter > 0 ? ITEMS[m.b->filter].col : V(0.3f, 0.3f, 0.3f);
    e.P(PR_SPHERE, V(-0.1f, 0.42f, 0), V(0.22f, 0.22f, 0.22f), M_GLOW(fc, m.b->filter > 0 ? 2.5f : 0.2f));
    e.P(PR_BOX, V(0, 0.33f, 0.3f), V(0.5f, 0.06f, 0.08f), M_GLOW(V(1, 0.6f, 0.2f), 1)); e.P(PR_BOX, V(0, 0.33f, -0.3f), V(0.5f, 0.06f, 0.08f), M_GLOW(V(1, 0.6f, 0.2f), 1));
}
static void modelSubstation(Emit& e, const ModelCtx& m) {
    e.P(PR_BOX, V(0, -0.07f, 0), V(0.9f, 0.12f, 0.9f), M_DECK);
    e.P(PR_BOX, V(0, 0.14f, 0), V(0.6f, 0.28f, 0.6f), M_HULL2);
    e.P(PR_BOX, V(0, 0.29f, 0), V(0.62f, 0.03f, 0.62f), M_HAZ);
    e.rod(V(0, 0.28f, 0), V(0, 1.85f, 0), 0.07f, M_STEEL);
    e.P(PR_BOX, V(0, 1.75f, 0), V(0.9f, 0.07f, 0.1f), M_STEEL);
    bool on = m.b->linked;
    for (int i = -1; i <= 1; i += 2) { e.P(PR_CYL, V(i * 0.4f, 1.86f, 0), V(0.08f, 0.16f, 0.08f), MT(V(0.4f, 0.6f, 0.75f), 0.1f, 0.1f)); }
    e.P(PR_TORUS, V(0, 1.2f, 0), V(0.36f, 0.6f, 0.36f), M_ACC(V(0.85f, 0.5f, 0.2f)));
    e.P(PR_TORUS, V(0, 1.05f, 0), V(0.36f, 0.6f, 0.36f), M_ACC(V(0.85f, 0.5f, 0.2f)));
    e.P(PR_SPHERE, V(0, 1.98f, 0), V(0.12f, 0.12f, 0.12f), M_GLOW(on ? V(1, 0.8f, 0.3f) : V(1, 0.2f, 0.1f), on ? 3.0f : 1.5f));
    if (on) e.glow(V(0, 1.98f, 0), 0.8f, V(1, 0.75f, 0.3f), 0.8f);
}
static void modelSolar(Emit& e, const ModelCtx& m) {
    deck(e, 3, 3);
    e.P(PR_BOX, V(0, 0.15f, 0), V(0.8f, 0.3f, 0.8f), M_HULL2);
    e.rod(V(0, 0.3f, 0), V(0, 1.25f, 0), 0.12f, M_STEEL);
    e.rod(V(0, 1.3f, -1.45f), V(0, 1.3f, 1.45f), 0.07f, M_STEEL);
    e.P(PR_SPHERE, V(0, 1.3f, 0), V(0.3f, 0.3f, 0.3f), M_GOLD);
    vec3 sl = m.sunL; float th = atan2f(-sl.x, tmax(sl.y, 0.05f)); th = clampf(th, -1.2f, 1.2f);
    Xf r = xfRotZ(th);
    for (int s = -1; s <= 1; s += 2) {
        vec3 c = V(0, 1.3f, s * 0.82f);
        e.PR(PR_BOX, c, r, V(1.7f, 0.035f, 1.2f), M_SOLAR);
        e.PR(PR_BOX, c + rot(r, V(0.86f, 0, 0)), r, V(0.04f, 0.06f, 1.22f), M_STEEL);
        e.PR(PR_BOX, c + rot(r, V(-0.86f, 0, 0)), r, V(0.04f, 0.06f, 1.22f), M_STEEL);
        e.PR(PR_BOX, c + rot(r, V(0, -0.03f, 0)), r, V(0.06f, 0.05f, 1.2f), M_STEEL);
    }
}
static void modelBattery(Emit& e, const ModelCtx& m) {
    deck(e, 2, 2);
    float ch = m.s && m.s->batCap > 0 ? m.s->batE / m.s->batCap : 0;
    for (int i = 0; i < 4; i++) { float x = (i & 1) ? 0.45f : -0.45f, z = (i & 2) ? 0.45f : -0.45f;
        e.P(PR_CYL, V(x, 0.55f, z), V(0.62f, 1.0f, 0.62f), MT(V(0.16f, 0.2f, 0.28f), 0.6f, 0.3f, 1));
        e.P(PR_CYL, V(x, 1.08f, z), V(0.5f, 0.06f, 0.5f), M_STEEL);
        e.P(PR_RING, V(x, 0.1f + 0.9f * ch, z), V(0.66f, 0.8f, 0.66f), M_GLOW(V(1, 0.82f, 0.25f), 2.5f));
        e.P(PR_RING, V(x, 0.15f, z), V(0.66f, 0.8f, 0.66f), M_ACC(V(0.9f, 0.7f, 0.1f))); }
    e.P(PR_BOX, V(0, 1.15f, 0), V(1.3f, 0.05f, 0.12f), M_ACC(V(0.9f, 0.6f, 0.15f))); e.P(PR_BOX, V(0, 1.15f, 0), V(0.12f, 0.05f, 1.3f), M_ACC(V(0.9f, 0.6f, 0.15f)));
}
static void modelDroneBay(Emit& e, const ModelCtx& m) {
    deck(e, 3, 3);
    e.P(PR_BOX, V(0, 0.45f, 0), V(2.7f, 0.9f, 2.7f), M_HULL);
    e.P(PR_BOX, V(0, 0.9f, 0), V(2.3f, 0.06f, 2.3f), M_DARK);
    float open = m.work;
    for (int s = -1; s <= 1; s += 2) { e.P(PR_BOX, V(s * (0.58f + open * 0.62f), 0.97f, 0), V(1.15f, 0.1f, 2.2f), M_HULL2); e.P(PR_BOX, V(s * (0.58f + open * 0.62f) - s * 0.56f, 0.97f, 0), V(0.06f, 0.11f, 2.2f), M_HAZ); }
    if (open > 0.05f) { e.P(PR_PLANE, V(0, 0.93f, 0), V(2.0f, 1, 2.0f), M_GLOW(V(1, 0.55f, 0.2f), open * 0.8f)); e.glow(V(0, 1.1f, 0), 1.8f, V(1, 0.55f, 0.25f), open * 0.5f); }
    for (int s = -1; s <= 1; s += 2) e.P(PR_BOX, V(0, 0.45f, s * 1.38f), V(2.2f, 0.6f, 0.06f), M_RAD);
    e.P(PR_BOX, V(-1.38f, 0.45f, 0), V(0.06f, 0.8f, 2.2f), M_GOLD);
    e.rod(V(-1.0f, 0.9f, -1.0f), V(-1.0f, 1.6f, -1.0f), 0.04f, M_STEEL);
    { Xf r = mul(xfRotY(m.t * 0.6f), xfRotX(0.9f)); e.PR(PR_DISH, V(-1.0f, 1.6f, -1.0f), r, V(0.6f, 0.6f, 0.6f), M_WHITE); }
    vec3 oc = m.b->recipe >= 0 ? ITEMS[RECIPES[m.b->recipe].out[0].item].col : V(0.5f, 0.5f, 0.5f);
    e.P(PR_BOX, V(1.36f, 0.62f, 0), V(0.05f, 0.25f, 0.9f), M_GLOW(oc, 1.5f));
    beacon(e, V(1.2f, 1.0f, 1.2f), V(1, 0.6f, 0.2f), m.t, m.idx * 0.37f);
    portArrow(e, 3, m.work);
}
static void modelRefinery(Emit& e, const ModelCtx& m) {
    deck(e, 2, 2);
    float w = m.work;
    e.P(PR_CYL, V(-0.1f, 0.55f, 0), V(1.15f, 1.0f, 1.15f), MT(V(0.22f, 0.22f, 0.24f), 0.8f, 0.4f, 1));
    e.P(PR_TORUS, V(-0.1f, 0.45f, 0), V(1.2f, 0.6f, 1.2f), M_GLOW(V(1, 0.4f, 0.1f), 0.3f + w * 4.0f));
    e.P(PR_CONE, V(-0.1f, 1.28f, 0), V(1.0f, 0.5f, 1.0f), M_STEEL);
    e.rod(V(-0.1f, 1.4f, 0), V(-0.1f, 1.9f, 0), 0.1f, M_DARK);
    e.P(PR_CYL, V(-0.1f, 1.92f, 0), V(0.24f, 0.05f, 0.24f), M_GLOW(V(1, 0.45f, 0.15f), 0.5f + w * 4));
    if (w > 0.05f) e.glow(V(-0.1f, 2.0f, 0), 0.9f, V(1, 0.5f, 0.2f), w * 0.8f);
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 3; k++) e.P(PR_BOX, V(-0.4f + k * 0.35f, 0.7f, s * 0.86f), V(0.28f, 1.0f, 0.05f), MT(V(0.85f, 0.85f, 0.83f), 0.1f, 0.5f, 5, w * 1.5f));
    e.P(PR_BOX, V(0.72f, 0.25f, 0), V(0.45f, 0.3f, 0.5f), M_HULL2);
    e.P(PR_BOX, V(0.72f, 0.42f, 0), V(0.4f, 0.04f, 0.42f), M_HAZ);
    portArrow(e, 2, w);
}
static void modelFab(Emit& e, const ModelCtx& m) {
    deck(e, 3, 3);
    float w = m.work;
    e.P(PR_BOX, V(-0.35f, 0.55f, 0), V(2.1f, 1.1f, 2.7f), M_WIN(0.15f, 0.9f));
    e.P(PR_BOX, V(-0.35f, 1.15f, 0), V(1.9f, 0.12f, 2.5f), M_GOLD);
    e.P(PR_BOX, V(-0.35f, 1.28f, -0.6f), V(0.7f, 0.18f, 0.7f), M_HULL2);
    // assembly arm on the front apron
    vec3 base = V(0.95f, 0.0f, 0.55f);
    e.P(PR_CYL, base + V(0, 0.12f, 0), V(0.4f, 0.24f, 0.4f), M_HULL2);
    float yaw = sinf(m.t * 1.3f) * 0.9f * w + 0.4f, p1 = 0.5f + sinf(m.t * 2.1f) * 0.35f * w, p2 = 1.2f + sinf(m.t * 2.7f + 1) * 0.4f * w;
    vec3 j0 = base + V(0, 0.25f, 0);
    vec3 d1 = V(cosf(yaw) * sinf(p1), cosf(p1), sinf(yaw) * sinf(p1)); vec3 j1 = j0 + d1 * 0.7f;
    vec3 d2 = V(cosf(yaw) * sinf(p1 + p2), cosf(p1 + p2), sinf(yaw) * sinf(p1 + p2)); vec3 j2 = j1 + d2 * 0.55f;
    e.rod(j0, j1, 0.07f, MT(V(1, 0.55f, 0.15f), 0.4f, 0.35f)); e.P(PR_SPHERE, j1, V(0.16f, 0.16f, 0.16f), M_DARK);
    e.rod(j1, j2, 0.05f, MT(V(1, 0.55f, 0.15f), 0.4f, 0.35f));
    e.P(PR_SPHERE, j2, V(0.1f, 0.1f, 0.1f), M_GLOW(V(0.6f, 0.9f, 1), w * 4));
    if (w > 0.1f && fmodf(m.t * 7 + m.idx, 1.0f) < 0.5f) e.glow(j2, 0.7f, V(0.6f, 0.85f, 1), w);
    vec3 pc = m.b->recipe >= 0 ? ITEMS[RECIPES[m.b->recipe].out[0].item].col : V(0.3f, 0.3f, 0.3f);
    e.P(PR_BOX, V(0.72f, 0.45f, -0.8f), V(0.05f, 0.5f, 0.7f), MT(pc, 0, 0.5f, 11, 1.2f));
    e.P(PR_BOX, V(0.68f, 0.45f, -0.8f), V(0.04f, 0.6f, 0.8f), M_DARK);
    e.P(PR_BOX, V(1.1f, 0.05f, -0.1f), V(0.6f, 0.08f, 1.3f), M_HAZ);
    beacon(e, V(-1.35f, 1.3f, 1.25f), V(0.3f, 1, 0.4f), m.t, m.idx * 0.21f);
    portArrow(e, 3, w);
}
static void modelElectro(Emit& e, const ModelCtx& m) {
    deck(e, 2, 2);
    float w = m.work;
    e.P(PR_SPHERE, V(-0.35f, 0.62f, -0.45f), V(0.82f, 0.82f, 0.82f), MT(V(0.9f, 0.92f, 0.95f), 0.2f, 0.25f));
    e.P(PR_SPHERE, V(-0.35f, 0.62f, 0.45f), V(0.82f, 0.82f, 0.82f), MT(V(1.0f, 0.55f, 0.3f), 0.3f, 0.3f));
    e.P(PR_RING, V(-0.35f, 0.62f, -0.45f), V(0.86f, 1.0f, 0.86f), M_STEEL); e.P(PR_RING, V(-0.35f, 0.62f, 0.45f), V(0.86f, 1.0f, 0.86f), M_STEEL);
    e.P(PR_BOX, V(0.4f, 0.4f, 0), V(0.55f, 0.75f, 1.1f), M_HULL);
    e.P(PR_BOX, V(0.68f, 0.45f, 0), V(0.03f, 0.45f, 0.8f), M_GLOW(V(0.3f, 0.6f, 1), 0.5f + w * 3));
    e.rod(V(0.1f, 0.6f, -0.3f), V(-0.1f, 0.6f, -0.4f), 0.05f, M_STEEL); e.rod(V(0.1f, 0.6f, 0.3f), V(-0.1f, 0.6f, 0.4f), 0.05f, M_STEEL);
    for (int i = 0; i < 3; i++) { float k = fmodf(m.t * 0.7f + i * 0.33f, 1.0f); if (w > 0.1f) e.P(PR_SPHERE, V(0.69f, 0.2f + k * 0.5f, -0.25f + i * 0.25f), V(0.05f, 0.05f, 0.05f), M_GLOW(V(0.6f, 0.85f, 1), 2)); }
    portArrow(e, 2, w);
}
static void modelHydro(Emit& e, const ModelCtx& m) {
    deck(e, 2, 3);
    float w = m.work;
    for (int i = 0; i < 3; i++) { float z = -0.95f + i * 0.95f;
        e.P(PR_BOX, V(-0.05f, 0.18f, z), V(1.6f, 0.3f, 0.7f), M_HULL2);
        e.P(PR_BOX, V(-0.05f, 0.34f, z), V(1.5f, 0.04f, 0.6f), MT(V(0.1f, 0.4f, 0.1f), 0, 0.7f, 12, 0.4f + w * 1.2f, (float)i));
        for (int k = 0; k < 3; k++) { Xf r = xfRotX(PI * 0.5f); e.PR(PR_RING, V(-0.65f + k * 0.6f, 0.35f, z), r, V(0.8f, 0.8f, 1.2f), M_STEEL); }
        e.P(PR_BOX, V(-0.05f, 0.78f, z), V(1.5f, 0.03f, 0.12f), M_GLOW(V(0.9f, 0.35f, 1.0f), 1 + w * 2)); }
    e.glow(V(0, 0.8f, 0), 2.2f, V(0.8f, 0.3f, 1.0f), 0.2f + w * 0.3f);
    e.P(PR_CYL, V(0.78f, 0.5f, 0.0f), V(0.3f, 1.0f, 0.3f), MT(V(0.2f, 0.5f, 1.0f), 0.3f, 0.2f));
    portArrow(e, 2, w);
}
static void modelHab(Emit& e, const ModelCtx& m) {
    deck(e, 3, 3);
    float w = m.work; float spin = m.t * 0.35f * (0.3f + 0.7f * w) + m.idx;
    e.P(PR_CYL, V(0, 0.9f, 0), V(0.7f, 1.6f, 0.7f), M_HULL);
    e.P(PR_DOME, V(0, 1.7f, 0), V(0.7f, 0.5f, 0.7f), M_GOLD);
    e.P(PR_CYL, V(0, 0.15f, 0), V(1.2f, 0.3f, 1.2f), M_HULL2);
    Xf R = xfRotY(spin);
    e.PR(PR_TORUS, V(0, 0.9f, 0), R, V(2.85f, 2.4f, 2.85f), M_HULL);
    for (int i = 0; i < 4; i++) { float a = spin + i * PI * 0.5f; vec3 d = V(cosf(a), 0, sinf(a)); e.rod(d * 0.35f + V(0, 0.9f, 0), d * 1.0f + V(0, 0.9f, 0), 0.07f, M_STEEL); }
    for (int i = 0; i < 20; i++) { float a = spin + i * 2 * PI / 20; vec3 d = V(cosf(a), 0, sinf(a)); bool lit = hashf(i * 31 + m.idx) > 0.3f;
        e.PR(PR_BOX, d * 1.45f + V(0, 0.9f, 0), xfRotY(-a), V(0.04f, 0.1f, 0.16f), lit ? M_GLOW(V(1, 0.8f, 0.55f), 2.5f * w) : M_DARK); }
    beacon(e, V(0, 2.0f, 0), V(0.3f, 1, 0.4f), m.t, m.idx * 0.3f);
}
static void modelStorage(Emit& e, const ModelCtx& m) {
    deck(e, 2, 2);
    for (int i = 0; i < 4; i++) { float x = (i & 1) ? 0.45f : -0.45f, z = (i & 2) ? 0.45f : -0.45f;
        e.P(PR_CYL, V(x, 0.5f, z), V(0.78f, 0.9f, 0.78f), i % 2 ? M_SILVER : M_GOLD);
        e.P(PR_DOME, V(x, 0.95f, z), V(0.78f, 0.35f, 0.78f), M_HULL);
        e.P(PR_RING, V(x, 0.25f, z), V(0.82f, 0.8f, 0.82f), M_STEEL); }
    float fill = m.s && m.s->capacity > 0 ? (float)m.s->invTotal() / m.s->capacity : 0;
    e.P(PR_BOX, V(0.85f, 0.4f, 0), V(0.05f, 0.6f, 0.2f), M_DARK);
    e.P(PR_BOX, V(0.87f, 0.1f + 0.3f * fill, 0), V(0.04f, 0.6f * fill, 0.14f), M_GLOW(fill > 0.9f ? V(1, 0.3f, 0.2f) : V(0.3f, 1, 0.5f), 2));
    portArrow(e, 2, m.b->filter > 0 ? m.b->act : 0);
}
static void modelLab(Emit& e, const ModelCtx& m) {
    deck(e, 3, 3);
    float w = m.work;
    e.P(PR_BOX, V(0, 0.3f, 0), V(2.6f, 0.6f, 2.6f), M_HULL2);
    e.P(PR_DOME, V(0, 0.6f, 0), V(1.9f, 1.9f, 1.9f), M_HULL);
    e.P(PR_RING, V(0, 0.62f, 0), V(1.95f, 1.0f, 1.95f), M_GOLD);
    Xf tel = mul(xfRotY(m.t * 0.1f), xfRotZ(0.6f));
    e.PR(PR_CYL, V(0, 1.4f, 0), tel, V(0.3f, 1.2f, 0.3f), M_DARK);
    e.PR(PR_CYL, V(0, 1.4f, 0) + rot(tel, V(0, 0.62f, 0)), tel, V(0.36f, 0.06f, 0.36f), M_GLOW(V(0.7f, 0.5f, 1), 1 + w * 2));
    for (int k = 0; k < 2; k++) { Xf r = mul(xfRotY(m.t * (k ? -0.9f : 0.7f)), xfRotX(k ? 0.5f : -0.4f)); e.PR(PR_RING, V(0, 1.6f, 0), r, V(2.4f - k * 0.4f, 1, 2.4f - k * 0.4f), M_GLOW(V(0.75f, 0.45f, 1), 0.5f + w * 2.5f)); }
    if (w > 0.05f) e.glow(V(0, 1.6f, 0), 2.5f, V(0.7f, 0.4f, 1), w * 0.35f);
    for (int i = 0; i < 4; i++) { float a = i * PI * 0.5f + 0.785f; e.P(PR_BOX, V(cosf(a) * 1.15f, 0.75f, sinf(a) * 1.15f), V(0.25f, 0.3f, 0.25f), M_HULL); }
    e.P(PR_BOX, V(1.31f, 0.3f, 0.6f), V(0.03f, 0.35f, 0.7f), MT(V(0.7f, 0.5f, 1), 0, 0.5f, 11, 1.5f));
}
static void rocket(Emit& e, vec3 p, float scale, bool lander, float flame) {
    Mat body = MT(V(0.92f, 0.92f, 0.94f), 0.1f, 0.35f, 1);
    e.P(PR_CYL, p + V(0, 0.8f * scale, 0), V(0.5f * scale, 1.6f * scale, 0.5f * scale), body);
    e.P(PR_CYL, p + V(0, 1.2f * scale, 0), V(0.52f * scale, 0.18f * scale, 0.52f * scale), M_DARK);
    e.P(PR_CONE, p + V(0, 1.9f * scale, 0), V(0.5f * scale, 0.6f * scale, 0.5f * scale), lander ? MT(V(1, 0.4f, 0.3f), 0.3f, 0.35f) : M_GOLD);
    for (int i = 0; i < 4; i++) { Xf r = xfRotY(i * PI * 0.5f); e.PR(PR_WEDGE, p + rot(r, V(0.3f * scale, 0.25f * scale, 0)), r, V(0.3f * scale, 0.5f * scale, 0.04f * scale), M_DARK); }
    e.P(PR_CONE, p + V(0, -0.08f * scale, 0), V(0.34f * scale, 0.2f * scale, 0.34f * scale), M_STEEL);
    if (flame > 0) { e.P(PR_CONE, p + V(0, -0.5f * scale, 0), V(0.3f * scale, -0.7f * scale * flame, 0.3f * scale), M_GLOW(V(1, 0.6f, 0.25f), 6)); e.glow(p + V(0, -0.4f * scale, 0), 2.2f * scale * flame, V(1, 0.55f, 0.2f), 1.5f); }
}
static void modelLaunch(Emit& e, const ModelCtx& m) {
    deck(e, 3, 3);
    e.P(PR_CYL, V(0, 0.1f, 0), V(2.3f, 0.2f, 2.3f), M_DARK);
    e.P(PR_RING, V(0, 0.2f, 0), V(2.35f, 1.0f, 2.35f), M_HAZ);
    e.P(PR_CUBE, V(-1.05f, 1.4f, -1.05f), V(0.45f, 2.8f, 0.45f), M_TRUSS);
    e.P(PR_BOX, V(-1.05f, 2.85f, -1.05f), V(0.55f, 0.1f, 0.55f), M_STEEL);
    beacon(e, V(-1.05f, 2.95f, -1.05f), V(1, 0.2f, 0.15f), m.t, m.idx * 0.4f);
    const Bld& b = *m.b; bool loaded = b.buf[I_SATELLITE] > 0 || b.buf[I_LANDER] > 0 || b.launchT > 0;
    float arm = b.launchT > 0 ? smooth(6, 4.5f, b.launchT) : 0;
    e.PR(PR_BOX, V(-0.75f, 1.8f, -0.75f), xfRotY(0.785f + arm * 1.2f), V(0.7f, 0.08f, 0.12f), M_STEEL);
    if (loaded) {
        float y = 0.25f, fl = 0;
        if (b.launchT > 0) { float el = 6 - b.launchT; fl = smooth(0, 1.2f, el); float tt = tmax(0.0f, el - 1.5f); y += tt * tt * 0.9f; }
        if (y < 40) rocket(e, V(0, y, 0), 1.0f, b.launchT > 0 ? b.launchKind >= 100 : b.buf[I_LANDER] > 0 && b.buf[I_SATELLITE] == 0, fl);
        if (fl > 0 && y < 3) e.glow(V(0, 0.3f, 0), 3.5f, V(1, 0.6f, 0.3f), fl * 0.8f);
    }
    for (int i = 0; i < 2; i++) e.P(PR_CYL, V(1.0f, 0.35f, (i ? 1 : -1) * 0.9f), V(0.35f, 0.5f, 0.35f), MT(V(1, 0.7f, 0.15f), 0.4f, 0.35f));
}
static void modelDock(Emit& e, const ModelCtx& m) {
    deck(e, 2, 3);
    e.P(PR_BOX, V(-0.4f, 0.4f, 0), V(1.0f, 0.8f, 2.6f), M_HULL);
    e.P(PR_BOX, V(-0.4f, 0.85f, 0), V(0.9f, 0.1f, 2.4f), M_GOLD);
    for (int s = -1; s <= 1; s += 2) { e.rod(V(0.1f, 0.5f, s * 1.1f), V(0.9f, 0.5f, s * 1.1f), 0.08f, M_STEEL); beacon(e, V(0.9f, 0.6f, s * 1.1f), V(0.3f, 1, 0.4f), m.t, s * 0.25f + m.idx * 0.1f); }
    Xf r = xfRotZ(PI * 0.5f);
    e.PR(PR_TORUS, V(0.3f, 0.6f, 0), r, V(1.1f, 0.8f, 1.1f), M_GOLD);
    e.P(PR_BOX, V(0.75f, 0.06f, 0), V(0.5f, 0.06f, 1.6f), M_HAZ);
    portArrow(e, 2, m.b->act);
}
static void modelFusion(Emit& e, const ModelCtx& m) {
    deck(e, 4, 4);
    float w = m.work;
    e.P(PR_CYL, V(0, 0.2f, 0), V(3.2f, 0.4f, 3.2f), M_HULL2);
    e.P(PR_TORUS, V(0, 1.0f, 0), V(3.3f, 2.6f, 3.3f), M_HULL);
    e.P(PR_RING, V(0, 1.0f, 0), V(2.55f, 2.0f, 2.55f), M_GLOW(V(0.5f, 0.75f, 1.0f), 0.3f + w * 7));
    for (int i = 0; i < 12; i++) { float a = i * 2 * PI / 12; vec3 d = V(cosf(a), 0, sinf(a)); Xf r = { V(0, 1, 0), cross(d, V(0, 1, 0)), d, V(0, 0, 0) };
        e.PR(PR_TORUS, d * 1.25f + V(0, 1.0f, 0), r, V(1.15f, 0.7f, 1.15f), MT(V(0.85f, 0.45f, 0.2f), 1, 0.3f)); }
    e.P(PR_CYL, V(0, 1.0f, 0), V(0.7f, 2.0f, 0.7f), M_STEEL);
    e.P(PR_DOME, V(0, 2.0f, 0), V(0.7f, 0.5f, 0.7f), M_GLOW(V(0.6f, 0.8f, 1), 0.5f + w * 3));
    if (w > 0.05f) { e.glow(V(0, 1.0f, 0), 5.0f, V(0.5f, 0.7f, 1), w * 0.35f); e.glow(V(0, 2.1f, 0), 1.5f, V(0.6f, 0.8f, 1), w); }
    for (int i = 0; i < 4; i++) { float a = i * PI * 0.5f + 0.785f; vec3 d = V(cosf(a), 0, sinf(a)); e.PR(PR_BOX, d * 1.75f + V(0, 1.0f, 0), xfRotY(-a), V(0.06f, 1.6f, 0.9f), MT(V(0.86f, 0.86f, 0.84f), 0.1f, 0.5f, 5, w * 2)); }
}
static void modelGate(Emit& e, const ModelCtx& m) {
    deck(e, 5, 5);
    float ch = m.s ? m.s->warpCores / 50.0f : 0; bool open = m.s && m.s->won;
    Xf up = xfRotX(PI * 0.5f);
    vec3 c = V(0, 2.7f, 0);
    e.PR(PR_TORUS, c, up, V(4.8f, 4.8f, 4.0f), M_HULL2);
    e.PR(PR_RING, c, up, V(3.9f, 3.9f, 3.0f), M_GLOW(V(0.4f, 0.9f, 1), 0.5f + ch * 6));
    for (int i = 0; i < 9; i++) { float a = i * 2 * PI / 9 + m.t * 0.1f * ch; vec3 d = V(cosf(a), sinf(a), 0);
        e.PR(PR_BOX, c + d * 2.35f, xfRotZ(a), V(0.5f, 0.7f, 0.9f), M_GOLD);
        e.P(PR_SPHERE, c + d * 2.0f, V(0.2f, 0.2f, 0.2f), M_GLOW(V(0.4f, 0.9f, 1), i < ch * 9 ? 5.0f : 0.2f)); }
    e.P(PR_BOX, V(-1.6f, 0.6f, 0), V(0.6f, 1.2f, 1.2f), M_HULL); e.P(PR_BOX, V(1.6f, 0.6f, 0), V(0.6f, 1.2f, 1.2f), M_HULL);
    if (open) { for (int k = 0; k < 4; k++) e.glow(c + V(0, 0, (k - 1.5f) * 0.05f), 4.2f - k * 0.6f, V(0.4f + k * 0.1f, 0.8f, 1), 1.2f + 0.3f * sinf(m.t * 3 + k)); e.PR(PR_DISH, c, up, V(3.6f, 0.3f, 3.6f), M_GLOW(V(0.5f, 0.85f, 1), 3 + sinf(m.t * 2))); }
    else if (ch > 0) e.glow(c, 3.5f * ch, V(0.4f, 0.8f, 1), 0.4f * ch);
}

// Deflector: a mast with a field emitter dish and coil rings; the rings glow brighter as a storm comes in
static void modelDeflector(Emit& e, const ModelCtx& m) {
    deck(e, 2, 2);
    float w = m.work;
    e.P(PR_CYL, V(0, 0.18f, 0), V(1.3f, 0.36f, 1.3f), M_HULL2);
    e.P(PR_BOX, V(0, 0.37f, 0), V(1.35f, 0.03f, 1.35f), M_HAZ);
    e.rod(V(0, 0.36f, 0), V(0, 1.6f, 0), 0.11f, M_STEEL);
    for (int i = 0; i < 3; i++) e.P(PR_TORUS, V(0, 0.75f + i * 0.28f, 0), V(0.55f - i * 0.08f, 0.5f, 0.55f - i * 0.08f), MT(V(0.85f, 0.45f, 0.2f), 1, 0.3f));
    e.PR(PR_DISH, V(0, 1.65f, 0), xfIdent(), V(1.3f, 0.35f, 1.3f), M_WHITE);
    e.P(PR_SPHERE, V(0, 1.95f, 0), V(0.18f, 0.18f, 0.18f), M_GLOW(V(0.45f, 0.85f, 1), 0.6f + w * 6));
    for (int i = 0; i < 4; i++) { float a = i * PI * 0.5f + 0.785f; vec3 d = V(cosf(a), 0, sinf(a)); e.rod(d * 0.55f + V(0, 1.75f, 0), V(0, 1.95f, 0), 0.025f, M_STEEL); }
    if (w > 0.05f) e.glow(V(0, 1.95f, 0), 0.8f + w * 1.2f, V(0.45f, 0.85f, 1), w * 1.5f);
}
static void drawModel(Emit& e, int type, const ModelCtx& m) {
    g_portZ = 0;
    if (m.s && m.b) { int px, pz; m.s->portCell(*m.b, px, pz); vec3 d = cellPos((float)px, (float)pz) - m.s->center(*m.b);
        vec3 ex = V((float)DX[m.b->rot], 0, (float)DZ[m.b->rot]), ez = cross(ex, V(0, 1, 0)); g_portZ = dot(d, ez); }
    switch (type) {
    case B_CORE: modelCore(e, m); break; case B_TUBE: modelTube(e, m); break; case B_TRUSS: modelTruss(e, m); break; case B_ROUTER: modelRouter(e, m); break;
    case B_SORTER: modelSorter(e, m); break; case B_SUBSTATION: modelSubstation(e, m); break; case B_SOLAR: modelSolar(e, m); break; case B_BATTERY: modelBattery(e, m); break;
    case B_DRONEBAY: modelDroneBay(e, m); break; case B_REFINERY: modelRefinery(e, m); break; case B_FAB: modelFab(e, m); break; case B_ELECTRO: modelElectro(e, m); break;
    case B_HYDRO: modelHydro(e, m); break; case B_HAB: modelHab(e, m); break; case B_STORAGE: modelStorage(e, m); break; case B_LAB: modelLab(e, m); break;
    case B_LAUNCH: modelLaunch(e, m); break; case B_DOCK: modelDock(e, m); break; case B_FUSION: modelFusion(e, m); break; case B_GATE: modelGate(e, m); break;
    case B_DEFLECTOR: modelDeflector(e, m); break;
    }
}
static Xf bldFrame(int rot, vec3 c, float k) {
    vec3 ex = V((float)DX[rot], 0, (float)DZ[rot]), ey = V(0, 1, 0), ez = cross(ex, ey);
    Xf m = { ex * (0.4f + 0.6f * k), ey * k, ez * (0.4f + 0.6f * k), c }; return m;
}

// items riding on tubes, crates and canisters
static void drawItem(Emit& e, int item, vec3 p, float yaw, float s = 1) {
    const ItemDef& d = ITEMS[item]; Xf r = xfRotY(yaw); Xf save = e.base; e.base = xfIdent();
    switch (d.shape) {
    case SH_ROCK: e.PR(PR_ROCK, p + V(0, 0.13f * s, 0), mul(r, xfRotX(yaw * 3)), V(0.26f * s, 0.22f * s, 0.24f * s), MT(d.col, 0.2f, 0.85f, 15, d.emis, yaw)); break;
    case SH_PLATE: e.PR(PR_BOX, p + V(0, 0.07f * s, 0), r, V(0.3f * s, 0.08f * s, 0.22f * s), MT(d.col, 0.85f, 0.3f)); e.PR(PR_BOX, p + V(0, 0.15f * s, 0), r, V(0.26f * s, 0.07f * s, 0.18f * s), MT(d.col, 0.85f, 0.3f)); break;
    case SH_CAN: e.PR(PR_CYL, p + V(0, 0.15f * s, 0), r, V(0.18f * s, 0.28f * s, 0.18f * s), MT(V(0.8f, 0.82f, 0.85f), 0.8f, 0.3f)); e.PR(PR_CYL, p + V(0, 0.15f * s, 0), r, V(0.19f * s, 0.1f * s, 0.19f * s), M_GLOW(d.col, 1 + d.emis * 2)); break;
    case SH_CRATE: e.PR(PR_BOX, p + V(0, 0.12f * s, 0), r, V(0.24f * s, 0.22f * s, 0.24f * s), MT(d.col * 0.6f, 0.2f, 0.6f)); e.PR(PR_BOX, p + V(0, 0.12f * s, 0), r, V(0.25f * s, 0.05f * s, 0.25f * s), M_GLOW(d.col, 1.2f)); break;
    case SH_CHIP: e.PR(PR_BOX, p + V(0, 0.06f * s, 0), r, V(0.26f * s, 0.06f * s, 0.26f * s), MT(V(0.05f, 0.06f, 0.07f), 0.5f, 0.3f)); e.PR(PR_BOX, p + V(0, 0.095f * s, 0), r, V(0.14f * s, 0.02f * s, 0.14f * s), M_GLOW(d.col, 1.5f + d.emis * 2)); break;
    case SH_ORB: e.P(PR_SPHERE, p + V(0, 0.15f * s, 0), V(0.2f * s, 0.2f * s, 0.2f * s), M_GLOW(d.col, 2 + d.emis)); e.glowW(p + V(0, 0.15f * s, 0), 0.5f * s, d.col, 0.5f); break;
    default: e.PR(PR_BOX, p + V(0, 0.16f * s, 0), r, V(0.34f * s, 0.3f * s, 0.34f * s), MT(d.col, 0.4f, 0.4f, 1)); e.PR(PR_BOX, p + V(0, 0.32f * s, 0), r, V(0.36f * s, 0.04f * s, 0.36f * s), M_HAZ); break;
    }
    e.base = save;
}

static void drawDrone(Emit& e, vec3 p, vec3 dir, float t, int seed) {
    Xf save = e.base; e.base = xfIdent();
    float yaw = atan2f(dir.x, dir.z);
    Xf r = xfRotY(yaw);
    e.PR(PR_BOX, p, r, V(0.28f, 0.12f, 0.36f), M_HULL);
    e.PR(PR_BOX, p + V(0, 0.07f, 0), r, V(0.18f, 0.04f, 0.2f), M_GOLD);
    for (int i = 0; i < 2; i++) e.PR(PR_BOX, p + rot(r, V(i ? 0.2f : -0.2f, 0, 0)), r, V(0.12f, 0.03f, 0.24f), M_SOLAR);
    e.glowW(p - rot(r, V(0, 0, 0.22f)), 0.35f, V(1, 0.6f, 0.3f), 1.0f);
    if (fmodf(t * 1.3f + seed * 0.37f, 1.0f) < 0.15f) e.glowW(p + V(0, 0.1f, 0), 0.25f, V(1, 0.2f, 0.2f), 1.5f);
    e.base = save;
}
static void drawAstronaut(Emit& e, vec3 p, float yaw, float t, int seed) {
    Xf save = e.base; e.base = xfIdent(); Xf r = mul(xfRotY(yaw), xfRotX(0.25f * sinf(t * 0.7f + seed)));
    float s = 0.42f;
    auto L = [&](vec3 v) { return p + rot(r, v * s); };
    e.PR(PR_BOX, L(V(0, 0.32f, 0)), r, V(0.3f * s, 0.34f * s, 0.2f * s), M_WHITE);
    e.PR(PR_BOX, L(V(0, 0.34f, -0.15f)), r, V(0.26f * s, 0.3f * s, 0.12f * s), M_HULL2);
    e.PR(PR_SPHERE, L(V(0, 0.6f, 0)), r, V(0.24f * s, 0.24f * s, 0.24f * s), M_WHITE);
    e.PR(PR_SPHERE, L(V(0, 0.61f, 0.06f)), r, V(0.19f * s, 0.15f * s, 0.15f * s), MT(V(1, 0.75f, 0.3f), 1, 0.08f));
    for (int i = -1; i <= 1; i += 2) { e.put(PR_CYL, xfAlong(L(V(i * 0.1f, 0.15f, 0)), L(V(i * 0.13f, -0.15f, 0.05f * sinf(t * 2 + i + seed))), 0.1f * s), M_WHITE);
        e.put(PR_CYL, xfAlong(L(V(i * 0.18f, 0.45f, 0)), L(V(i * 0.3f, 0.2f + 0.1f * sinf(t * 1.5f + seed), 0.1f)), 0.08f * s), M_WHITE); }
    e.glowW(L(V(0, 0.75f, -0.05f)), 0.18f, V(0.3f, 1, 0.4f), fmodf(t + seed * 0.3f, 1.5f) < 0.2f ? 1.5f : 0.0f);
    e.base = save;
}
static void drawShuttle(Emit& e, vec3 p, vec3 dir, float thrust) {
    Xf save = e.base; e.base = xfIdent();
    vec3 f = norm(dir), x = norm(cross(V(0, 1, 0), f)); if (len(cross(V(0, 1, 0), f)) < 1e-3f) x = V(1, 0, 0); vec3 u = cross(f, x);
    Xf r = { x, u, f, V(0, 0, 0) };
    e.PR(PR_BOX, p, r, V(0.7f, 0.5f, 1.6f), M_WHITE);
    e.PR(PR_WEDGE, p + rot(r, V(0, 0.05f, 1.0f)), mul(r, xfRotY(-PI * 0.5f)), V(0.4f, 0.45f, 0.7f), M_WHITE);
    e.PR(PR_BOX, p + rot(r, V(0, 0.2f, 0.75f)), r, V(0.5f, 0.12f, 0.3f), MT(V(0.05f, 0.08f, 0.12f), 0.9f, 0.05f));
    for (int s = -1; s <= 1; s += 2) e.PR(PR_BOX, p + rot(r, V(s * 0.7f, -0.15f, -0.2f)), r, V(0.8f, 0.06f, 0.9f), M_HULL2);
    e.PR(PR_BOX, p + rot(r, V(0, 0.0f, -0.85f)), r, V(0.5f, 0.35f, 0.15f), M_DARK);
    e.glowW(p - f * 1.0f, 1.0f * thrust + 0.2f, V(0.5f, 0.7f, 1.0f), 1.5f);
    e.glowW(p + rot(r, V(0.75f, -0.15f, 0.2f)), 0.3f, V(1, 0.2f, 0.2f), 1); e.glowW(p + rot(r, V(-0.75f, -0.15f, 0.2f)), 0.3f, V(0.2f, 1, 0.3f), 1);
    e.base = save;
}
static void drawFreighter(Emit& e, vec3 p, vec3 dir, float thrust, int cargo) {
    Xf save = e.base; e.base = xfIdent();
    vec3 f = norm(dir), x = norm(cross(V(0, 1, 0), f)); if (len(cross(V(0, 1, 0), f)) < 1e-3f) x = V(1, 0, 0); vec3 u = cross(f, x);
    Xf r = { x, u, f, V(0, 0, 0) };
    e.PR(PR_CUBE, p, r, V(0.4f, 0.4f, 3.6f), M_TRUSS);
    e.PR(PR_BOX, p + rot(r, V(0, 0, 2.0f)), r, V(0.9f, 0.7f, 0.8f), M_WHITE);
    e.PR(PR_BOX, p + rot(r, V(0, 0.15f, 2.35f)), r, V(0.6f, 0.2f, 0.15f), MT(V(0.05f, 0.08f, 0.12f), 0.9f, 0.05f));
    vec3 cc = ITEMS[cargo > 0 ? cargo : I_HULL].col;
    for (int i = 0; i < 4; i++) for (int s = -1; s <= 1; s += 2) e.PR(PR_BOX, p + rot(r, V(s * 0.42f, 0, -1.2f + i * 0.75f)), r, V(0.42f, 0.5f, 0.65f), MT(cc * 0.8f, 0.3f, 0.5f, 1));
    e.PR(PR_CYL, p + rot(r, V(0, 0, -2.0f)), mul(r, xfRotX(PI * 0.5f)), V(0.7f, 0.5f, 0.7f), M_DARK);
    e.glowW(p - f * 2.4f, 1.6f * thrust + 0.3f, V(1, 0.65f, 0.35f), 1.5f);
    e.base = save;
}
