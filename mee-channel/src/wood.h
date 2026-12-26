// wood.h - a tree on the ground: its limbs, the logs and rounds it gets cut into, and firewood. No drawing in here but shapes.
//
// Everything keeps the standing tree's coordinates: y runs up the trunk from the roots, so rings and bark stay where they grew.
// A Log is a stretch of trunk from s0 to s1. Its cross section is round until it has been split, then it is a polygon.
#pragma once
#include "gear.h"
#include <memory>

struct RimPt { float x, z; bool bark; };   // bark: the edge from this corner to the next one is the outside of the tree
struct Kerf { float s = 0, depth = 0, ax = 1, az = 0; bool axe = false; };   // a cut from the side (ax,az) down into the log. An axe leaves a V
enum LogKind { LK_LONG, LK_ROUND, LK_FIREWOOD, LK_SAWLOG, LK_TWIGS };   // LK_TWIGS: a bundle of limbs, tied up
enum LogMode { LM_NONE, LM_LIMB, LM_BUCK, LM_STAND, LM_SPLIT, LM_RUN };   // LM_RUN: it lies on the splitter

static const float ROUND_L = 0.65f, STICK_L = 1.30f, STICK_A = 0.0177f, SAWLOG_D = 0.40f, SAWLOG_L0 = 2.4f, SAWLOG_L1 = 5.2f;   // what is short and thin enough
static const float NOTCH = 0.45f;                                                   // how wide an axe opens its cut, meters each way per meter of depth
static const float PAYK = 1.3f, SAWK = 1.5f, FIREK = 2.5f, CREWK = 0.65f;           // plain wood, how much more saw logs and firewood bring, and what the crew leaves you: half of PAYK

static inline float radY(const TreeDef& d, float y) { return d.D * 0.5f * powf(clampf(1 - y / d.H, 0, 1), 0.75f); }
static inline float volY(const TreeDef& d, float a, float b) { auto f = [&](float y) { return powf(clampf(1 - y / d.H, 0, 1), 2.5f); }; return PI * 0.25f * d.D * d.D * d.H / 2.5f * (f(a) - f(b)); }
static inline float topY(const TreeDef& d, float s0) { float t = tmax(0.04f, 0.12f * d.D); return tmax(s0 + 0.4f, d.H * (1 - powf(tmin(t / d.D, 1.0f), 4 / 3.0f))); }   // above this it is only a twig
static inline float segArea(float r, float dep) { dep = clampf(dep, 0, 2 * r); float h = r - dep; return r * r * acosf(clampf(h / r, -1, 1)) - h * sqrtf(tmax(0.0f, r * r - h * h)); }
static inline float segChord(float r, float dep) { float h = r - clampf(dep, 0, 2 * r); return 2 * sqrtf(tmax(0.0f, r * r - h * h)); }

// ---- limbs come off in handfuls: neighbors on the trunk that one stance can reach
static inline int limbCount(const TreeDef& d) { return clampi((int)(2.5f + 14 * powf(d.D, 0.7f)), 3, 24); }
static inline float crownLow(const TreeDef& d) { return SPEC[d.sp].crownBase * (SPEC[d.sp].conifer ? 1.0f : 0.92f); }
static inline float limbY(const TreeDef& d, int g, int G) { return d.H * lerpf(crownLow(d), SPEC[d.sp].conifer ? 0.985f : 0.93f, (g + 0.4f) / G); }
static inline float limbArea(const TreeDef& d, int g, int G) { float r = radY(d, limbY(d, g, G)) * 0.26f; return 1.5f * PI * tmax(r * r, 0.006f * 0.006f); }

struct Fell { // one tree that is down and not cleared yet
    int wi = -1; mat3 m = ident(); vec3 o = { 0,0,0 }; float s0 = 0, yT = 0, mul = 1, limbP = 0, t = 0; int G = 3, limbG = -1; u32 limbs = 0; bool touched = false;
    void init(const TreeDef& d, int w, float cut) { wi = w; s0 = cut; yT = topY(d, cut); G = limbCount(d); limbs = 0; for (int g = 0; g < G; g++) if (g == G - 1 || limbY(d, g, G) > cut + 0.01f) limbs |= 1u << g; }   // what grew below the cut stays with the stump
};

struct Log {
    int wi = -1; float s0 = 0, s1 = 1; Lump b; std::vector<RimPt> poly; std::vector<Kerf> cuts; Kerf e0, e1; bool up = false, done = false, stuck = false; u8 kind = LK_LONG, on = 0; float age = 0;   // on: 1 the chopping block, 2 the splitter
    bool muddy = false, car = false; float val = 0; vec3 slot = { 0,0,0 };              // muddy: split on the ground. val: what a yard pays for it once it is done. car: it is being carried, and slot is where in the load it lies (haul.h)
    bool crack = false; float cx = 0, cz = 0, cdx = 1, cdz = 0, cp = 0;                 // a split begun: a line through (cx,cz), cp 0..1
    std::shared_ptr<IMesh> butt; float yb = 0; bool buttDirty = false, dirty = true; GBuf vb, ib, vb2, ib2; u32 cnt = 0, cnt2 = 0;   // butt: the end with the notch in it, as it was cut
    float mid() const { return (s0 + s1) * 0.5f; } float length() const { return s1 - s0; }
    vec3 at(vec3 l) const { return b.p + b.R * (l - b.com); } vec3 to(vec3 q) const { return tmul(b.R, q - b.p) + b.com; }
    float area(const TreeDef& d) const { if (poly.empty()) { float r = radY(d, mid()); return PI * r * r; } float a = 0; for (size_t i = 0; i < poly.size(); i++) { const RimPt &p = poly[i], &q = poly[(i + 1) % poly.size()]; a += p.x * q.z - q.x * p.z; } return fabsf(a) * 0.5f; }
};

// the thing rounds get split on, wherever you set it down last. ram: how far the plate is out. lx: where the log lies along the beam. warm: seconds until the engine dies down
struct Station { int kind = 0; vec3 p = { 0,0,0 }; float yaw = 0; mat3 R = ident(); float ram = 0, lx = 0, wing = 0.15f, warm = 0; bool run = false, back = false, load = false; };
// what you haul with. kind: 0 your arms, 1 the wheelbarrow, 2 the carrier. on: you have hold of it. x, top, thick: where the next piece goes, in the back and the front half of the bed
struct Hole { float x0, y0, lim, x[2], y[2], th[2]; };   // the room left beside long logs in a layer: short wood fills it from the bottom up, in the back half and the front half
struct Cart { std::vector<Hole> holes; bool longs = false; bool on = false; int kind = 0; vec3 p = { 0,0,0 }; float yaw = 0; mat3 R = ident(); std::vector<Log*> load; float kg = 0, val = 0, cd = 0, off = 0, x[2] = {}, top[2] = {}, thick[2] = {}; };
struct Yard { vec3 p = { 0,0,0 }, front = { 0,0,1 }; float yaw = 0, room = 0, kg = 0; int sp = 0; };   // where wood gets paid for. kg: what lies stacked there until the truck comes

static inline void rimOf(const TreeDef& d, float y, std::vector<RimPt>& p, int n = 20) { p.clear(); for (int i = 0; i < n; i++) { float a = i * 2 * PI / n, r = trunkRadius(d, a, y); p.push_back({ cosf(a) * r, sinf(a) * r, true }); } }
// the part of a cross section on one side of a line. s: 1 or -1
static inline void clipRim(const std::vector<RimPt>& p, float cx, float cz, float dx, float dz, float s, std::vector<RimPt>& o) {
    o.clear(); const size_t n = p.size(); auto side = [&](const RimPt& q) { return ((q.x - cx) * dz - (q.z - cz) * dx) * s; };
    for (size_t i = 0; i < n; i++) { const RimPt &a = p[i], &b = p[(i + 1) % n]; float fa = side(a), fb = side(b); if (fa >= 0) o.push_back(a); if ((fa >= 0) != (fb >= 0)) { float t = fa / (fa - fb); o.push_back({ lerpf(a.x, b.x, t), lerpf(a.z, b.z, t), fa >= 0 ? false : a.bark }); } }
}
static inline float chordRim(const std::vector<RimPt>& p, float cx, float cz, float dx, float dz, float* l0 = 0, float* h0 = 0) { float lo = 1e9f, hi = -1e9f; const size_t n = p.size(); for (size_t i = 0; i < n; i++) { const RimPt &a = p[i], &b = p[(i + 1) % n]; float fa = (a.x - cx) * dz - (a.z - cz) * dx, fb = (b.x - cx) * dz - (b.z - cz) * dx; if ((fa >= 0) == (fb >= 0)) continue; float t = fa / (fa - fb), u = (lerpf(a.x, b.x, t) - cx) * dx + (lerpf(a.z, b.z, t) - cz) * dz; lo = tmin(lo, u); hi = tmax(hi, u); } if (l0 && hi > lo) { *l0 = lo; *h0 = hi; } return hi > lo ? hi - lo : 0; }

// weight, middle and the points it touches things with. R and o: the tree frame it lies in now
static inline void logBody(Log& g, const TreeDef& d, const mat3& R, vec3 o) {
    Lump& b = g.b; const float L = g.length(), A = g.area(d); float cx = 0, cz = 0; if (!g.poly.empty()) { float w = 0; for (size_t i = 0; i < g.poly.size(); i++) { const RimPt &p = g.poly[i], &q = g.poly[(i + 1) % g.poly.size()]; float c = p.x * q.z - q.x * p.z; w += c; cx += (p.x + q.x) * c; cz += (p.z + q.z) * c; } if (fabsf(w) > 1e-9f) { cx /= 3 * w; cz /= 3 * w; } }
    b.wi = g.wi; b.sp = d.sp; b.com = V(cx, g.mid(), cz); b.R = R; b.p = o + R * b.com; b.m = tmax(0.05f, (g.poly.empty() ? volY(d, g.s0, g.s1) : A * L) * SPEC[d.sp].dens); float r2 = A / PI, iy = 0.5f * b.m * r2, ix = b.m * (3 * r2 + L * L) / 12; b.inv = V(1 / ix, 1 / iy, 1 / ix); b.v = b.w = V(0, 0, 0); b.still = b.age = 0;
    b.pts.clear(); int rings = clampi((int)(L / 0.9f) + 2, 2, 26); for (int k = 0; k < rings; k++) { float y = lerpf(g.s0, g.s1, k / (rings - 1.0f)), rk = radY(d, y); if (g.poly.empty()) for (int i = 0; i < 10; i++) { float a = i * 2 * PI / 10; b.pts.push_back(V(cosf(a) * rk, y, sinf(a) * rk) - b.com); } else { float q = rk / tmax(1e-4f, radY(d, g.mid())); size_t st = tmax<size_t>(1, g.poly.size() / 9); for (size_t i = 0; i < g.poly.size(); i += st) b.pts.push_back(V(g.poly[i].x * q, y, g.poly[i].z * q) - b.com); } }
}
static inline LogKind kindOf(const Log& g, const TreeDef& d) { float L = g.length(), A = g.area(d); if (A <= STICK_A && L <= STICK_L) return LK_FIREWOOD; if (L <= ROUND_L) return LK_ROUND; if (g.poly.empty() && 2 * radY(d, g.mid()) >= SAWLOG_D && L >= SAWLOG_L0 && L <= SAWLOG_L1) return LK_SAWLOG; return LK_LONG; }
// the same question for a piece that isn't cut yet
static inline LogKind kindFor(const TreeDef& d, float a, float b) { Log g; g.s0 = a; g.s1 = b; return kindOf(g, d); }

// is a point inside? How deep, and which way is out (tree space)
static inline bool inLog(const Log& g, const TreeDef& d, vec3 l, vec3& n, float& pen) {
    if (l.y < g.s0 || l.y > g.s1) return false; float rk = radY(d, l.y), r = sqrtf(l.x * l.x + l.z * l.z); if (r > rk * 1.02f) return false;
    if (g.poly.empty()) { pen = rk - r; if (pen <= 0) return false; n = r > 1e-4f ? V(l.x / r, 0, l.z / r) : V(1, 0, 0); }
    else { float q = rk / tmax(1e-4f, radY(d, g.mid())); pen = 1e9f; for (size_t i = 0; i < g.poly.size(); i++) { const RimPt &a = g.poly[i], &b = g.poly[(i + 1) % g.poly.size()]; float ex = b.x - a.x, ez = b.z - a.z, el = sqrtf(ex * ex + ez * ez); if (el < 1e-5f) continue; float nx = ez / el, nz = -ex / el, dd = (a.x * nx + a.z * nz) * q - (l.x * nx + l.z * nz); if (dd < 0) return false; if (dd < pen) { pen = dd; n = V(nx, 0, nz); } } }
    float e0 = l.y - g.s0, e1 = g.s1 - l.y; if (tmin(e0, e1) < pen * 0.6f && tmin(e0, e1) < 0.05f) { pen = tmin(e0, e1); n = V(0, e0 < e1 ? -1.0f : 1.0f, 0); } return true;
}
// first wood along a ray in tree space. Returns the distance or -1. fat: thin ones are easier to point at than they are to hit
static inline float rayLog(const Log& g, const TreeDef& d, vec3 o, vec3 v, float s1, float fat) {
    float t = -1, y = clampf(g.mid(), g.s0, s1); for (int it = 0; it < 4; it++) {
        float t0 = 0, t1 = 1e9f; auto cut = [&](float a, float b) { /* a + b t <= 0 */ if (fabsf(b) < 1e-7f) { if (a > 0) t1 = -1; return; } float q = -a / b; if (b > 0) t1 = tmin(t1, q); else t0 = tmax(t0, q); }; cut(g.s0 - o.y, -v.y); cut(o.y - s1, v.y);
        if (g.poly.empty()) { float r = tmax(radY(d, y), fat), A = v.x * v.x + v.z * v.z, B = o.x * v.x + o.z * v.z, C = o.x * o.x + o.z * o.z - r * r, q = B * B - A * C; if (q < 0) t1 = -1; else if (A > 1e-7f) { q = sqrtf(q); t0 = tmax(t0, (-B - q) / A); t1 = tmin(t1, (-B + q) / A); } }
        else for (size_t i = 0; i < g.poly.size(); i++) { const RimPt &a = g.poly[i], &b = g.poly[(i + 1) % g.poly.size()]; float ex = b.x - a.x, ez = b.z - a.z, el = sqrtf(ex * ex + ez * ez); if (el < 1e-5f) continue; float nx = ez / el, nz = -ex / el; cut(o.x * nx + o.z * nz - (a.x * nx + a.z * nz), v.x * nx + v.z * nz); }
        if (t1 < t0) return -1; t = t0; float y2 = o.y + v.y * t; if (fabsf(y2 - y) < 0.05f) break; y = y2; }
    return t;
}

// ---- shapes
// how far the end of a piece draws back from the cut at one spot of its rim or face
static inline float backOff(const Kerf& k, float r, float x, float z) { if (k.depth <= 0) return 0; float h = x * k.ax + z * k.az - (r - k.depth); return h <= 0 ? 0 : k.axe ? 0.002f + h * NOTCH : tmin(h * 0.4f, 0.0032f); }
static inline void trunkBit(const TreeDef& d, float a, float b, const Kerf& ka, const Kerf& kb, bool capA, bool capB, IMesh& m) {
    const int A = d.D > 0.8f ? 56 : 36, K = clampi((int)((b - a) / 0.40f) + 2, 2, 70); const float ra = radY(d, a), rb = radY(d, b); const u32 wc = TreeMesh::woodCol(), base = (u32)m.v.size();
    for (int j = 0; j <= K; j++) for (int i = 0; i <= A; i++) { float t = j / (float)K, an = (i % A) * 2 * PI / A, c = cosf(an), s = sinf(an), y0 = a + backOff(ka, ra, c * ra, s * ra), y1 = b - backOff(kb, rb, c * rb, s * rb), y = lerpf(y0, tmax(y0, y1), t), r = trunkRadius(d, an, y); m.v.push_back(vt(V(c * r, y, s * r), V(c, 0.02f, s), 1, 1, wc)); }
    for (int j = 0; j < K; j++) for (int i = 0; i < A; i++) { u32 p = base + j * (A + 1) + i, q = p + 1, u = p + A + 1, w = u + 1; const u32 x[6] = { p, u, w, p, w, q }; for (u32 e : x) m.i.push_back(e); }
    for (int e = 0; e < 2; e++) { if (!(e ? capB : capA)) continue; static const float RG[7] = { 0, 0.25f, 0.5f, 0.7f, 0.85f, 0.95f, 1.0f }; const Kerf& k = e ? kb : ka; const float y = e ? b : a, r0 = e ? rb : ra, sg = e ? 1.0f : -1.0f; const u32 o = (u32)m.v.size(); for (int j = 0; j < 7; j++) for (int i = 0; i <= A; i++) { float an = (i % A) * 2 * PI / A, r = trunkRadius(d, an, y) * RG[j], x = cosf(an) * r, z = sinf(an) * r, bo = backOff(k, r0, x, z); vec3 n = bo > 0.003f && k.axe ? norm(V(k.ax * NOTCH, sg, k.az * NOTCH)) : V(0, sg, 0); m.v.push_back(vt(V(x, y - sg * bo, z), n, RG[j], 1, wc)); }
        for (int j = 0; j < 6; j++) for (int i = 0; i < A; i++) { u32 p = o + j * (A + 1) + i, q = p + 1, u = p + A + 1, w = u + 1; const u32 up[6] = { p, w, u, p, q, w }, dn[6] = { p, u, w, p, w, q }; for (int f = 0; f < 6; f++) m.i.push_back(e ? up[f] : dn[f]); } }
}
static inline void logMesh(const Log& g, const TreeDef& d, float tip, IMesh& m) { // tip: draw the trunk on to here, past s1, while the top is still on
    float a = g.butt ? g.yb : g.s0, end = tmax(g.s1, tip); Kerf none;
    if (g.poly.empty()) { std::vector<const Kerf*> k; for (const Kerf& c : g.cuts) if (c.depth > 0.001f && c.s > a) k.push_back(&c); std::sort(k.begin(), k.end(), [](const Kerf* x, const Kerf* y) { return x->s < y->s; }); const Kerf* prev = g.butt ? &none : &g.e0; bool cap = !g.butt; for (const Kerf* c : k) { if (c->s > a + 0.01f) trunkBit(d, a, c->s, *prev, *c, cap, true, m); a = c->s; prev = c; cap = true; } if (end > a + 0.01f) trunkBit(d, a, end, *prev, g.e1, cap, true, m); return; }
    // a split piece: faces run along the grain. Long faces are cut up so that the middle of the tree shows its heartwood
    const u32 wc = TreeMesh::woodCol(); const float rm = tmax(1e-4f, radY(d, g.mid())), k0 = radY(d, g.s0) / rm, k1 = radY(d, g.s1) / rm; const size_t n = g.poly.size(); auto rel = [&](float x, float z) { float r = sqrtf(x * x + z * z); return tmin(1.0f, r / tmax(1e-4f, trunkRadius(d, atan2f(z, x), g.mid()))); }; auto Q = [&](float x, float z, bool top, vec3 nn, float rl) { float q = top ? k1 : k0; m.v.push_back(vt(V(x * q, top ? g.s1 : g.s0, z * q), nn, rl, 1, wc)); return (u32)m.v.size() - 1; };
    float mx = 0, mz = 0; for (const RimPt& p : g.poly) { mx += p.x / n; mz += p.z / n; }
    for (size_t i = 0; i < n; i++) { const RimPt &p = g.poly[i], &q = g.poly[(i + 1) % n]; float ex = q.x - p.x, ez = q.z - p.z, el = tmax(1e-6f, sqrtf(ex * ex + ez * ez)); vec3 fn = V(ez / el, 0, -ex / el); int seg = p.bark ? 1 : 8; for (int s = 0; s < seg; s++) { float t0 = s / (float)seg, t1 = (s + 1) / (float)seg, x0 = p.x + ex * t0, z0 = p.z + ez * t0, x1 = p.x + ex * t1, z1 = p.z + ez * t1; vec3 n0 = p.bark ? norm(V(x0, 0, z0)) : fn, n1 = p.bark ? norm(V(x1, 0, z1)) : fn; float r0 = p.bark ? 1 : tmin(rel(x0, z0), s ? 1.0f : 0.95f), r1 = p.bark ? 1 : tmin(rel(x1, z1), s + 1 < seg ? 1.0f : 0.95f); u32 a0 = Q(x0, z0, false, n0, r0), a1 = Q(x1, z1, false, n1, r1), b0 = Q(x0, z0, true, n0, r0), b1 = Q(x1, z1, true, n1, r1); const u32 w[6] = { a0, b0, b1, a0, b1, a1 }; for (u32 e : w) m.i.push_back(e);
            for (int top = 0; top < 2; top++) { vec3 un = V(0, top ? 1.0f : -1.0f, 0); u32 c = Q(mx, mz, top != 0, un, rel(mx, mz)), u = Q(x0, z0, top != 0, un, rel(x0, z0)), v = Q(x1, z1, top != 0, un, rel(x1, z1)); m.i.push_back(c); m.i.push_back(top ? v : u); m.i.push_back(top ? u : v); } } }
}
// the end with the notch, cut off flat at y1
static inline void buttMesh(const IMesh& b, float y1, IMesh& m) { m.v = b.v; m.i.clear(); for (size_t i = 0; i + 2 < b.i.size(); i += 3) if (b.v[b.i[i]].p[1] < y1 || b.v[b.i[i + 1]].p[1] < y1 || b.v[b.i[i + 2]].p[1] < y1) for (int k = 0; k < 3; k++) m.i.push_back(b.i[i + k]); for (Vtx& v : m.v) v.p[1] = tmin(v.p[1], y1); }

// ---- how hard it is
static inline float limbJoules(const TreeDef& d, int g, int G) { return limbArea(d, g, G) * SPEC[d.sp].cutP * 1500; }
static inline float splitJoules(const TreeDef& d, float chord, float L, float y) { return chord * L * SPEC[d.sp].cutQ * 62 * (y > crownLow(d) * d.H ? 1.5f : 1.0f); }   // wood parts easily along the grain. Knots hold it together
static inline float splitWith(int tool) { return tool == T_MAUL ? 1.35f : tool == T_AXE ? 0.75f : tool == T_HATCHET ? 0.50f : 0; }
// one stroke on a lying log frees about as much as on a standing one
static inline float strokeVolume(const TreeDef& d, float E, float r) { return 0.00020f * (E / 65) * (30 / SPEC[d.sp].cutP) * clampf(r * 2 / 0.3f, 0.45f, 1); }
static inline float notchStep(float r, float dep, float vol) { const float ds = tmax(0.0005f, r * 0.004f); while (vol > 0 && dep < 2 * r) { float dv = (2 * NOTCH * segArea(r, dep) + 0.012f * segChord(r, dep + ds)) * ds; vol -= dv; dep += ds; } return dep; }

// where a sensible person would cut next: from the thin or thick end, the longest piece that is still good for something
static inline float nextCut(const TreeDef& d, float a, float b) {
    if (b - a <= STICK_L && kindFor(d, a, b) != LK_LONG) return -1; float r = radY(d, a + 0.3f); float L = 2 * radY(d, a + 2.5f) >= SAWLOG_D + 0.005f ? 5.0f : PI * r * r <= STICK_A ? 1.25f : 0.62f; if (L > 2 && b - a <= SAWLOG_L1) return kindFor(d, a, b) == LK_SAWLOG ? -1 : a + 0.62f;
    if (b - (a + L) < 0.12f) L = (b - a) * 0.5f; return a + L;
}
static inline float twigKg(const TreeDef& d) { return clampf(3 + 30 * d.D, 3, 25); }   // one tied bundle of limbs
// what the worked-up tree brings, in dollars: firewood and twigs, saw logs you have to move yourself, and those so big that the mill comes for them. block: rounds get split on something
struct Yield { float fire = 0, logs = 0, big = 0, kg = 0, logKg = 0; int n = 0, nl = 0; float all() const { return fire + logs + big; } };
static inline Yield yieldOf(const TreeDef& d, bool block) { const float s0 = 0.75f, yT = topY(d, s0), all = volY(d, s0, yT), pay = (float)treePay(d); Yield y; for (float a = s0; a < yT;) { float c = nextCut(d, a, yT), b = c < 0 ? yT : c, v = volY(d, a, b), kg = v * SPEC[d.sp].dens; const LogKind k = kindFor(d, a, b); if (k == LK_SAWLOG) { const float m = pay * v / all * PAYK * SAWK; if (kg > DUMP_KG) y.big += m; else { y.logs += m; y.logKg += kg; y.nl++; } } else { y.fire += pay * v / all * PAYK * FIREK * (k == LK_ROUND && !block ? MUDDY : 1.0f); y.kg += kg; y.n += k == LK_ROUND ? (int)ceilf(v / (b - a) / (STICK_A * 0.75f)) : 1; } a = b; }
    const int G = limbCount(d); y.fire += pay * PAYK * FIREK * TWIGK; y.kg += twigKg(d) * G; y.n += G; return y; }
static const float RAMSECS = 5.5f;   // one round on the splitter: fetch it, lift it on, push it through
// seconds of work to turn a lying tree into wood, for the money test in tour.h. own: what is in the shed
static inline float processSecs(const bool* own, const TreeDef& d) {
    const float s0 = 0.75f, yT = topY(d, s0), soft = 30 / SPEC[d.sp].cutP; const int G = limbCount(d); const float E = own[I_AXE] ? 115.0f : 45.0f, es = own[I_MAUL] ? 150 * 1.35f : own[I_AXE] ? 115 * 0.75f : 45 * 0.5f; float t = 4;
    auto saw = [&](float A, float D) { float x = 1e9f; if (own[I_CHAIN]) x = tmin(x, A / (0.0180f * soft) + 0.6f); if (own[I_BOW] && D < 0.38f) x = tmin(x, A / (0.0027f * soft) + 1.0f); if (own[I_CROSS]) x = tmin(x, A / (0.0050f * soft) + 1.5f); return x; };
    for (int g = 0; g < G; g++) { if (limbY(d, g, G) > yT && g + 1 < G) continue; float A = limbArea(d, g, G); t += tmin(saw(A, 0.1f), ceilf(limbJoules(d, g, G) / E) * 1.9f) + 1.6f; }
    for (float a = s0; a < yT;) { float c = nextCut(d, a, yT), b = c < 0 ? yT : c, r = radY(d, b); if (c > 0) t += tmin(saw(PI * r * r, 2 * r), ceilf(PI * r * r * r * 2 * NOTCH / strokeVolume(d, E, r)) * 1.9f + 1) + 2.2f; if (kindFor(d, a, b) == LK_ROUND) { float q = radY(d, (a + b) / 2), n = ceilf(PI * q * q / (STICK_A * 0.75f)), m = volY(d, a, b) * SPEC[d.sp].dens; int i = 1; const bool ram = own[I_SPLITTER], blk = own[I_BLOCK] || ram; auto blow = [&](bool on) { t += ceilf(splitJoules(d, 2 * q * (i < 2 ? 1.0f : 0.7f), b - a, a) / (es * (on ? 1.0f : DIRT))) * 1.9f + (on ? 1.4f : 2.2f); i++; m *= i > 2 && !(i & 1) ? 0.6f : 0.8f; }; const float kg = ram ? LIFT_KG : HAND_KG; while (i < n && (!blk || m > kg)) blow(false); if (ram && i < n) t += ceilf((n - i) / 3) * RAMSECS; else if (i < n) { t += 2.5f; while (i < n) blow(true); } /* one lift, then the halves stay standing up there */ } a = b; }
    return t * 0.8f;   // measured: the bot in tour.h, which never has to look for anything, needs a bit over half of the plain sum
}
