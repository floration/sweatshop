// digirender.h - the little ray tracer behind the digicam pictures. Hard shapes (boxes, ellipsoids, cones, triangles) and soft ones (blended
// distance fields: people, animals) share one tree. x is right, y is up, z goes away from the camera; meters.
#pragma once

namespace dg {
static V3 crs(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static V3 operator*(V3 a, V3 b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
static V3 operator-(V3 a) { return { -a.x, -a.y, -a.z }; }
static V3 mix3(V3 a, V3 b, float t) { return a + (b - a) * t; }
static V3 g3(float v) { return { v, v, v }; }
static float lum3(V3 c) { return c.x * .3f + c.y * .59f + c.z * .11f; }
static float max3(V3 c) { return std::max(c.x, std::max(c.y, c.z)); }
static float toLin(float v) { return powf(v, 2.2f); }
static V3 lin(u32 h) { static const std::vector<float> T = [] { std::vector<float> t(256); for (int i = 0; i < 256; i++) t[i] = toLin(i / 255.f); return t; }(); return { T[h >> 16 & 255], T[h >> 8 & 255], T[h & 255] }; }

struct Fr {   // a place with a direction and a size
    V3 o = { 0, 0, 0 }, x = { 1, 0, 0 }, y = { 0, 1, 0 }, z = { 0, 0, 1 }; float k = 1;
    V3 dir(V3 d) const { return x * d.x + y * d.y + z * d.z; } V3 at(V3 p) const { return o + dir(p) * k; }
    V3 inDir(V3 d) const { return { dot(d, x), dot(d, y), dot(d, z) }; } V3 in(V3 p) const { return inDir(p - o) * (1 / k); }
};
static Fr turn(V3 o, float yaw, float pitch = 0, float roll = 0, float k = 1) {   // yaw turns to the right, pitch looks up, roll leans to the right
    Fr f; f.o = o; f.k = k; float a = cosf(yaw), b = sinf(yaw), c = cosf(pitch), d = sinf(pitch); V3 x = { a, 0, -b }, z = { b * c, d, a * c }, y = crs(z, x); float e = cosf(roll), g = sinf(roll); f.z = z; f.x = x * e - y * g; f.y = y * e + x * g; return f;
}
static Fr join(const Fr& p, const Fr& c) { Fr f; f.o = p.at(c.o); f.x = p.dir(c.x); f.y = p.dir(c.y); f.z = p.dir(c.z); f.k = p.k * c.k; return f; }
static Fr along(V3 a, V3 b) { Fr f; f.o = (a + b) * .5f; f.y = norm(b - a); V3 q = fabsf(f.y.y) > .95f ? V3{ 1, 0, 0 } : V3{ 0, 1, 0 }; f.x = norm(crs(q, f.y)); f.z = crs(f.x, f.y); return f; }

static u32 h3(int x, int y, int z, int s) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)z * 2147483647u + (u32)s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float hf(int x, int y, int z, int s) { return (h3(x, y, z, s) & 0xFFFFFF) / 16777216.f; }
static float n3(V3 p, int s) {
    int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z); float a = p.x - x, b = p.y - y, c = p.z - z; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c);
    float q0 = mixf(mixf(hf(x, y, z, s), hf(x + 1, y, z, s), a), mixf(hf(x, y + 1, z, s), hf(x + 1, y + 1, z, s), a), b), q1 = mixf(mixf(hf(x, y, z + 1, s), hf(x + 1, y, z + 1, s), a), mixf(hf(x, y + 1, z + 1, s), hf(x + 1, y + 1, z + 1, s), a), b); return mixf(q0, q1, c);
}
static float f3(V3 p, int s, int oct = 4) { float a = .5f, v = 0, n = 0; for (int i = 0; i < oct; i++) { v += a * n3(p, s + i); n += a; a *= .5f; p = p * 2.03f; } return v / n; }

struct Img { int w = 0, h = 0; std::vector<u32> p; bool at(float u, float v, V3& c) const { if (!(u >= 0 && v >= 0 && u < 1 && v < 1)) return false; u32 q = p[(size_t)((int)(v * h)) * w + (int)(u * w)]; if (!(q >> 24)) return false; c = lin(q); return true; } };
typedef std::shared_ptr<Img> ImgP;

enum { T_FLAT, T_NOISE, T_BRICK, T_PLANK, T_WOOD, T_CARPET, T_TILE, T_VSTRIPE, T_HSTRIPE, T_PLAID, T_DOTS, T_FLORAL, T_DENIM, T_KNIT, T_BLOCK, T_MARBLE, T_SAND, T_GRASS, T_WATER, T_ROAD, T_LEAF, T_BARK, T_ROCK, T_FACADE, T_ROOF, T_SKIN, T_FACE, T_HAIR, T_CLOTH, T_COBBLE, T_CANDY, T_FUR, T_SNOW, T_FOOD, T_RUG, T_SCHOOL, T_CLOUD };
struct Face { V3 skin, hair, iris; float eyeGap = 1, eye = 1, brow = 1, smile = .6f, open = 0, lid = 1, gx = 0, gy = 0, beard = 0, lips = .35f, old = 0, freck = 0, blush = .3f, lash = 0, paint = 0; bool red = false; int seed = 0; V3 lip = { .5f, .16f, .14f }; };
struct Mat {
    V3 a = { .5f, .5f, .5f }, b = { .3f, .3f, .3f }, c = { .1f, .1f, .1f }; int tex = T_FLAT; float sc = 1, spec = .03f, gloss = 24, refl = 0, bump = 0, bf = 30, glow = 0, thin = 0; int seed = 0, img = 0; ImgP im; std::shared_ptr<Face> face; bool ghost = false;   // img: 1 on the front of a box, 2 on its top, 3 on a chest, 4 by triangle uv. ghost: casts no shadow
};
struct Hit { float t = 1e9f; int m = -1; V3 n, l, ln, h; float u = 0, v = 0; int id = 0; };

enum { H_BOX, H_ELL, H_CONE, H_TRI };
struct Hard { int type, m; V3 c, x, y, z, h; float r0 = 0, r1 = 0; };   // a triangle keeps its corners in c x y, its corner normals in z h n2 and its uvs in uv
struct TriX { V3 n2; float uv[6]; };
enum { P_CAP, P_ELL, P_BOX, P_RING, P_CONE };
struct SP { int type = P_CAP, m = 0; V3 a, b, h; float ra = .1f, rb = .1f, k = .02f; bool turned = false, cut = false; Fr f; };
struct Soft { Fr f; std::vector<SP> p; V3 lo, hi; float disp = 0, df = 30; int seed = 0; };
static float smin(float a, float b, float k) { if (k <= 0) return std::min(a, b); float h = std::max(k - fabsf(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
static float spDist(const SP& s, V3 p) {
    switch (s.type) {
    case P_CAP: { V3 pa = p - s.a, ba = s.b - s.a; float q = dot(ba, ba), h = q > 1e-9f ? sat(dot(pa, ba) / q) : 0; return len(pa - ba * h) - mixf(s.ra, s.rb, h); }
    case P_ELL: { V3 q = p - s.a; if (s.turned) q = s.f.inDir(q); V3 e = { q.x / s.h.x, q.y / s.h.y, q.z / s.h.z }, g = { e.x / s.h.x, e.y / s.h.y, e.z / s.h.z }; float k0 = len(e), k1 = len(g); return k1 < 1e-5f ? -std::min(s.h.x, std::min(s.h.y, s.h.z)) : k0 * (k0 - 1) / k1; }
    case P_BOX: { V3 q = p - s.a; if (s.turned) q = s.f.inDir(q); q = { fabsf(q.x) - s.h.x, fabsf(q.y) - s.h.y, fabsf(q.z) - s.h.z }; V3 e = { std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f) }; return len(e) + std::min(max3(q), 0.f) - s.ra; }
    case P_RING: { V3 q = p - s.a; if (s.turned) q = s.f.inDir(q); float e = sqrtf(q.x * q.x + q.y * q.y) - s.ra; return sqrtf(e * e + q.z * q.z) - s.rb; }
    default: { V3 ba = s.b - s.a, pa = p - s.a; float L = len(ba), y = dot(pa, ba) / L, x = sqrtf(std::max(0.f, dot(pa, pa) - y * y)); y = y - L * .5f; float h = L * .5f, r1 = s.ra, r2 = s.rb; V2 k1 = { r2, h }, k2 = { r2 - r1, 2 * h }, ca = { x - std::min(x, y < 0 ? r1 : r2), fabsf(y) - h }; float e = sat(((k1.x - x) * k2.x + (k1.y - y) * k2.y) / (k2.x * k2.x + k2.y * k2.y)); V2 cb = { x - k1.x + k2.x * e, y - k1.y + k2.y * e }; float sg = cb.x < 0 && ca.y < 0 ? -1.f : 1.f; return sg * sqrtf(std::min(ca.x * ca.x + ca.y * ca.y, cb.x * cb.x + cb.y * cb.y)) - .004f; }
    }
}
static float softDist(const Soft& s, V3 p, int* m = nullptr) {
    float d = 1e9f, best = 1e9f; for (auto& q : s.p) { float e = spDist(q, p); if (q.cut) { d = -smin(-d, e, q.k); continue; } if (m && e < best) { best = e; *m = q.m; } d = smin(d, e, q.k); }
    if (s.disp > 0 && d < s.disp * 3) d -= s.disp * (n3(p * s.df, s.seed) + .5f * n3(p * (s.df * 2.3f), s.seed + 1) - .75f); return d;
}

struct Light { V3 p, c; float r = .05f; bool sun = false, flash = false; V3 dir = { 0, -1, 0 }; float cone = -2; };   // cone: cosine of a spot's edge
struct Ray { V3 o, d; };

struct Scene {
    std::vector<Mat> mats; std::vector<Hard> hard; std::vector<TriX> tx; std::vector<Soft> soft; std::vector<Light> lights; Fr f;
    // sky and air
    bool room = false; float night = 0, cloud = .3f, haze = 0; V3 zen = { .15f, .32f, .8f }, hor = { .6f, .75f, .95f }, sunD = { 0, 1, 0 }, sunC = { 0, 0, 0 }, amb = { .1f, .1f, .1f }, glowC = { 0, 0, 0 }; float glowW = 0; int seed = 0; bool stars = false;
    V3 cp = { 0, 1.5f, 0 }, look = { 0, 1.4f, 3 }; float fov = 40, focus = 2.5f, tilt = 0; std::vector<V3> bursts;

    // ---- building
    int mat(const Mat& m) { mats.push_back(m); mats.back().seed += (int)mats.size() * 17; return (int)mats.size() - 1; }
    int mat(V3 a, int tex = T_FLAT, float spec = .03f, V3 b = { .3f, .3f, .3f }, float sc = 1) { Mat m; m.a = a; m.b = b; m.tex = tex; m.spec = spec; m.sc = sc; return mat(m); }
    int mat(u32 a, int tex = T_FLAT, float spec = .03f, u32 b = 0x808080, float sc = 1) { return mat(lin(a), tex, spec, lin(b), sc); }
    int lamp(V3 c, float glow) { Mat m; m.a = c; m.glow = glow; m.ghost = true; return mat(m); }
    int shiny(u32 a, float refl, float spec = .5f) { Mat m; m.a = lin(a); m.refl = refl; m.spec = spec; m.gloss = 90; return mat(m); }
    int pic(ImgP i, int how, float glow = 0, float spec = .05f) { Mat m; m.im = i; m.img = how; m.glow = glow; m.spec = spec; m.a = { .02f, .02f, .02f }; return mat(m); }
    void box(int m, V3 c, V3 h, float yaw = 0, float pitch = 0, float roll = 0) { Fr q = join(f, turn(c, yaw, pitch, roll)); hard.push_back({ H_BOX, m, q.o, q.x, q.y, q.z, h * f.k }); }
    void ell(int m, V3 c, V3 r, float yaw = 0, float pitch = 0, float roll = 0) { Fr q = join(f, turn(c, yaw, pitch, roll)); hard.push_back({ H_ELL, m, q.o, q.x, q.y, q.z, r * f.k }); }
    void ball(int m, V3 c, float r) { ell(m, c, { r, r, r }); }
    void rod(int m, V3 a, V3 b, float r0, float r1 = -1) { a = f.at(a); b = f.at(b); float L = len(b - a); if (L < 1e-5f) return; Fr q = along(a, b); if (r1 < 0) r1 = r0; hard.push_back({ H_CONE, m, q.o, q.x, q.y, q.z, { 0, L / 2, 0 }, r0 * f.k, r1 * f.k }); }
    void cyl(int m, V3 base, float h, float r0, float r1 = -1) { rod(m, base, base + V3{ 0, h, 0 }, r0, r1); }
    void triN(int m, V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, const float* uv = nullptr) { Hard h; h.type = H_TRI; h.m = m; h.c = f.at(a); h.x = f.at(b); h.y = f.at(c); h.z = f.dir(na); h.h = f.dir(nb); h.r0 = (float)tx.size(); TriX q; q.n2 = f.dir(nc); for (int i = 0; i < 6; i++) q.uv[i] = uv ? uv[i] : 0; tx.push_back(q); hard.push_back(h); }
    void tri(int m, V3 a, V3 b, V3 c, const float* uv = nullptr) { V3 n = norm(crs(b - a, c - a)); triN(m, a, b, c, n, n, n, uv); }
    void quad(int m, V3 a, V3 b, V3 c, V3 d) { static const float U[] = { 0, 1, 1, 1, 1, 0 }, W[] = { 0, 1, 1, 0, 0, 0 }; tri(m, a, b, c, U); tri(m, a, c, d, W); }   // a bottom left, b bottom right, c top right, d top left
    void lathe(int m, V3 base, const std::vector<V2>& pr, int n = 20, float flat = 1, float ph = 0) {   // a profile of (radius, height) turned around
        for (size_t i = 0; i + 1 < pr.size(); i++) { V2 p = pr[i], q = pr[i + 1]; float dx = q.x - p.x, dy = q.y - p.y; for (int k = 0; k < n; k++) { float a = TAU * k / n + ph, b = TAU * (k + 1) / n + ph; auto P = [&](V2 s, float t) { return base + V3{ s.x * cosf(t), s.y, s.x * sinf(t) * flat }; }; auto N = [&](float t) { return norm(V3{ dy * cosf(t), -dx, dy * sinf(t) }); }; float c = n < 9 ? (a + b) / 2 : a, d = n < 9 ? c : b; if (p.x > 1e-4f) triN(m, P(p, a), P(p, b), P(q, b), N(c), N(d), N(d)); if (q.x > 1e-4f) triN(m, P(p, a), P(q, b), P(q, a), N(c), N(d), N(c)); } }
    }
    void roof(int m, int wall, V3 c, float hw, float hd, float h, float yaw = 0) {   // a gable roof, ridge along x
        Fr s = f; f = join(f, turn(c, yaw)); float o = .12f * h; V3 a = { -hw - o, -o * .4f, -hd - o }, b = { hw + o, -o * .4f, -hd - o }, r0 = { -hw - o, h, 0 }, r1 = { hw + o, h, 0 }, d = { -hw - o, -o * .4f, hd + o }, e = { hw + o, -o * .4f, hd + o }; quad(m, a, b, r1, r0); quad(m, e, d, r0, r1); for (float x : { -hw, hw }) tri(wall, { x, 0, -hd }, { x, 0, hd }, { x, h * .97f, 0 }); f = s;
    }
    void pyr(int m, V3 c, float hw, float hd, float h) { V3 t = c + V3{ 0, h, 0 }, p[4] = { c + V3{ -hw, 0, -hd }, c + V3{ hw, 0, -hd }, c + V3{ hw, 0, hd }, c + V3{ -hw, 0, hd } }; for (int i = 0; i < 4; i++) { static const float U[] = { 0, 1, 1, 1, .5f, 0 }; tri(m, p[i], p[(i + 1) % 4], t, U); } }
    Soft& blob(V3 o, float yaw = 0, float pitch = 0, float roll = 0, float k = 1) { Soft s; s.f = join(f, turn(o, yaw, pitch, roll, k)); s.seed = (int)soft.size() * 7 + 3; soft.push_back(s); return soft.back(); }

    // ---- the tree
    struct Node { V3 lo, hi; int a, n; }; std::vector<Node> nodes; std::vector<int> items; struct Bx { V3 lo, hi; }; std::vector<Bx> bx;
    static void grow(Bx& b, V3 p) { b.lo = { std::min(b.lo.x, p.x), std::min(b.lo.y, p.y), std::min(b.lo.z, p.z) }; b.hi = { std::max(b.hi.x, p.x), std::max(b.hi.y, p.y), std::max(b.hi.z, p.z) }; }
    void split(int at_, int a, int b, int depth) {
        Bx q = { g3(1e9f), g3(-1e9f) }, c = q; for (int i = a; i < b; i++) { const Bx& e = bx[items[i]]; grow(q, e.lo); grow(q, e.hi); grow(c, (e.lo + e.hi) * .5f); } nodes[at_].lo = q.lo; nodes[at_].hi = q.hi; if (b - a <= 2 || depth > 40) { nodes[at_].a = a; nodes[at_].n = b - a; return; }
        V3 d = c.hi - c.lo; int ax = d.x > d.y && d.x > d.z ? 0 : d.y > d.z ? 1 : 2; auto key = [&](int i) { const Bx& e = bx[i]; return ax == 0 ? e.lo.x + e.hi.x : ax == 1 ? e.lo.y + e.hi.y : e.lo.z + e.hi.z; }; int m = (a + b) / 2;
        // the cheapest of a few cuts, or the middle
        float bestC = 1e30f, lo = ax == 0 ? c.lo.x : ax == 1 ? c.lo.y : c.lo.z, hi = ax == 0 ? c.hi.x : ax == 1 ? c.hi.y : c.hi.z, cutAt = 0; auto area = [](const Bx& e) { V3 s = e.hi - e.lo; return s.x < 0 ? 0.f : s.x * s.y + s.y * s.z + s.z * s.x; };
        for (int k = 1; k < 10; k++) { float v = lo + (hi - lo) * k / 10; Bx l = { g3(1e9f), g3(-1e9f) }, r = l; int nl = 0, nr = 0; for (int i = a; i < b; i++) { const Bx& e = bx[items[i]]; if (key(items[i]) < 2 * v) { grow(l, e.lo); grow(l, e.hi); nl++; } else { grow(r, e.lo); grow(r, e.hi); nr++; } } float co = area(l) * nl + area(r) * nr; if (nl && nr && co < bestC) { bestC = co; cutAt = v; } }
        if (bestC < 1e29f) m = (int)(std::partition(items.begin() + a, items.begin() + b, [&](int i) { return key(i) < 2 * cutAt; }) - items.begin()); else std::nth_element(items.begin() + a, items.begin() + m, items.begin() + b, [&](int i, int j) { return key(i) < key(j); }); if (m <= a || m >= b) m = (a + b) / 2;
        int k = (int)nodes.size(); nodes.push_back({}); nodes.push_back({}); nodes[at_].a = k; nodes[at_].n = 0; split(k, a, m, depth + 1); split(k + 1, m, b, depth + 1);
    }
    void finish() {
        bx.clear(); for (auto& h : hard) { Bx b = { g3(1e9f), g3(-1e9f) }; if (h.type == H_TRI) { grow(b, h.c); grow(b, h.x); grow(b, h.y); } else { V3 r = h.type == H_CONE ? V3{ std::max(h.r0, h.r1), h.h.y, std::max(h.r0, h.r1) } : h.h; V3 e = { fabsf(h.x.x) * r.x + fabsf(h.y.x) * r.y + fabsf(h.z.x) * r.z, fabsf(h.x.y) * r.x + fabsf(h.y.y) * r.y + fabsf(h.z.y) * r.z, fabsf(h.x.z) * r.x + fabsf(h.y.z) * r.y + fabsf(h.z.z) * r.z }; grow(b, h.c - e); grow(b, h.c + e); } b.lo = b.lo - g3(1e-4f); b.hi = b.hi + g3(1e-4f); bx.push_back(b); }
        for (auto& s : soft) { Bx b = { g3(1e9f), g3(-1e9f) }; for (auto& q : s.p) { if (q.cut) continue; if (q.type == P_CAP || q.type == P_CONE) { grow(b, q.a - g3(q.ra)); grow(b, q.a + g3(q.ra)); grow(b, q.b - g3(q.rb)); grow(b, q.b + g3(q.rb)); } else { float r = q.type == P_RING ? q.ra + q.rb : 0; V3 e = q.type == P_RING ? g3(r) : q.turned ? g3(len(q.h)) : q.h; if (q.type == P_BOX) e = e + g3(q.ra); grow(b, q.a - e); grow(b, q.a + e); } } float mg = .012f + s.disp * 1.5f; s.lo = b.lo - g3(mg); s.hi = b.hi + g3(mg); Bx w = { g3(1e9f), g3(-1e9f) }; for (int i = 0; i < 8; i++) grow(w, s.f.at({ i & 1 ? s.hi.x : s.lo.x, i & 2 ? s.hi.y : s.lo.y, i & 4 ? s.hi.z : s.lo.z })); bx.push_back(w); }
        items.resize(bx.size()); for (size_t i = 0; i < items.size(); i++) items[i] = (int)i; nodes.clear(); nodes.reserve(bx.size() * 2 + 2); nodes.push_back({ { 0, 0, 0 }, { 0, 0, 0 }, 0, 0 }); if (!items.empty()) split(0, 0, (int)items.size(), 0); if (items.empty()) nodes.clear();
    }

    // ---- looking
    static bool slab(V3 lo, V3 hi, V3 o, V3 inv, float tm, float& t0) { float a = (lo.x - o.x) * inv.x, b = (hi.x - o.x) * inv.x, c = std::min(a, b), d = std::max(a, b); a = (lo.y - o.y) * inv.y; b = (hi.y - o.y) * inv.y; c = std::max(c, std::min(a, b)); d = std::min(d, std::max(a, b)); a = (lo.z - o.z) * inv.z; b = (hi.z - o.z) * inv.z; c = std::max(c, std::min(a, b)); d = std::min(d, std::max(a, b)); t0 = c; return d >= std::max(c, 0.f) && c < tm; }
    static V3 invOf(V3 d) { auto q = [](float v) { return 1 / (fabsf(v) < 1e-7f ? (v < 0 ? -1e-7f : 1e-7f) : v); }; return { q(d.x), q(d.y), q(d.z) }; }
    bool hitHard(int id, const Ray& r, Hit& h, bool any) const {
        const Hard& q = hard[id];
        if (q.type == H_TRI) { V3 e1 = q.x - q.c, e2 = q.y - q.c, p = crs(r.d, e2); float det = dot(e1, p); if (fabsf(det) < 1e-12f) return false; float iv = 1 / det; V3 s = r.o - q.c; float u = dot(s, p) * iv; if (u < 0 || u > 1) return false; V3 w = crs(s, e1); float v = dot(r.d, w) * iv; if (v < 0 || u + v > 1) return false; float t = dot(e2, w) * iv; if (t < 1e-3f || t >= h.t) return false; if (mats[q.m].tex == T_LEAF) { float a = u * 5, b = v * 5; int i = (int)a, j = (int)b; a -= i + .5f; b -= j + .5f; if (a * a + b * b + a * b * .9f > .2f || hf(i, j, id, 5) < .16f) return false; }   // a triangle is a twig with leaves on it, not one big leaf
            if (any) return true; const TriX& x = tx[(size_t)q.r0]; float c = 1 - u - v; h.t = t; h.m = q.m; h.n = norm(q.z * c + q.h * u + x.n2 * v); if (dot(h.n, r.d) > 0) h.n = -h.n; h.l = r.o + r.d * t; h.ln = h.n; h.u = x.uv[0] * c + x.uv[2] * u + x.uv[4] * v; h.v = x.uv[1] * c + x.uv[3] * u + x.uv[5] * v; h.id = id; return true; }
        V3 s = r.o - q.c, o = { dot(s, q.x), dot(s, q.y), dot(s, q.z) }, d = { dot(r.d, q.x), dot(r.d, q.y), dot(r.d, q.z) }; float t = 1e9f; V3 n = { 0, 1, 0 };
        if (q.type == H_BOX) { V3 inv = invOf(d); float a = (-q.h.x - o.x) * inv.x, b = (q.h.x - o.x) * inv.x, x0 = std::min(a, b), x1 = std::max(a, b); a = (-q.h.y - o.y) * inv.y; b = (q.h.y - o.y) * inv.y; float y0 = std::min(a, b), y1 = std::max(a, b); a = (-q.h.z - o.z) * inv.z; b = (q.h.z - o.z) * inv.z; float z0 = std::min(a, b), z1 = std::max(a, b), t0 = std::max(x0, std::max(y0, z0)), t1 = std::min(x1, std::min(y1, z1)); if (t1 < t0) return false; if (t0 > 1e-3f) { t = t0; n = t0 == x0 ? V3{ d.x > 0 ? -1.f : 1.f, 0, 0 } : t0 == y0 ? V3{ 0, d.y > 0 ? -1.f : 1.f, 0 } : V3{ 0, 0, d.z > 0 ? -1.f : 1.f }; } else if (t1 > 1e-3f) { t = t1; n = t1 == x1 ? V3{ d.x > 0 ? -1.f : 1.f, 0, 0 } : t1 == y1 ? V3{ 0, d.y > 0 ? -1.f : 1.f, 0 } : V3{ 0, 0, d.z > 0 ? -1.f : 1.f }; } else return false; }
        else if (q.type == H_ELL) { V3 e = { o.x / q.h.x, o.y / q.h.y, o.z / q.h.z }, g = { d.x / q.h.x, d.y / q.h.y, d.z / q.h.z }; float a = dot(g, g), b = dot(e, g), c = dot(e, e) - 1, D = b * b - a * c; if (D < 0) return false; D = sqrtf(D); t = (-b - D) / a; if (t < 1e-3f) t = (-b + D) / a; if (t < 1e-3f) return false; V3 p = o + d * t; n = norm({ p.x / (q.h.x * q.h.x), p.y / (q.h.y * q.h.y), p.z / (q.h.z * q.h.z) }); }
        else { float H = q.h.y, k = (q.r1 - q.r0) / (2 * H), R = (q.r0 + q.r1) / 2; float a = d.x * d.x + d.z * d.z - k * k * d.y * d.y, b = o.x * d.x + o.z * d.z - k * d.y * (R + k * o.y), rr = R + k * o.y, c = o.x * o.x + o.z * o.z - rr * rr; if (fabsf(a) > 1e-12f) { float D = b * b - a * c; if (D >= 0) { D = sqrtf(D); for (float s2 : { (-b - D) / a, (-b + D) / a }) { float y = o.y + d.y * s2; if (s2 > 1e-3f && s2 < t && fabsf(y) <= H && R + k * y >= 0) { t = s2; V3 p = o + d * s2; float l = sqrtf(p.x * p.x + p.z * p.z); n = l > 1e-9f ? norm({ p.x / l, -k, p.z / l }) : V3{ 0, 1, 0 }; } } } } if (fabsf(d.y) > 1e-9f) for (int e = 0; e < 2; e++) { float y = e ? H : -H, rc = e ? q.r1 : q.r0, s2 = (y - o.y) / d.y; if (s2 > 1e-3f && s2 < t) { V3 p = o + d * s2; if (p.x * p.x + p.z * p.z <= rc * rc) { t = s2; n = { 0, e ? 1.f : -1.f, 0 }; } } } if (t > 9e8f) return false; }
        if (t >= h.t) return false; if (any) return true; h.t = t; h.m = q.m; h.l = o + d * t; h.ln = n; h.n = q.x * n.x + q.y * n.y + q.z * n.z; h.h = q.type == H_CONE ? V3{ std::max(q.r0, q.r1), q.h.y, 0 } : q.h; h.id = id; if (dot(h.n, r.d) > 0) h.n = -h.n; return true;
    }
    bool hitSoft(int id, const Ray& r, Hit& h, bool any) const {
        const Soft& s = soft[id]; float ik = 1 / s.f.k; V3 o = s.f.in(r.o), d = s.f.inDir(r.d); V3 inv = invOf(d); float a = (s.lo.x - o.x) * inv.x, b = (s.hi.x - o.x) * inv.x, t0 = std::min(a, b), t1 = std::max(a, b); a = (s.lo.y - o.y) * inv.y; b = (s.hi.y - o.y) * inv.y; t0 = std::max(t0, std::min(a, b)); t1 = std::min(t1, std::max(a, b)); a = (s.lo.z - o.z) * inv.z; b = (s.hi.z - o.z) * inv.z; t0 = std::max(t0, std::min(a, b)); t1 = std::min(t1, std::max(a, b)); t0 = std::max(t0, .002f); t1 = std::min(t1, h.t * ik); if (t1 <= t0) return false;
        float t = t0, eps = .0007f + .00045f * t0; for (int i = 0; i < 70; i++) { V3 p = o + d * t; float e = softDist(s, p); if (e < eps) { if (any) return true; int m = 0; softDist(s, p, &m); const float w = std::max(.0012f, eps); static const V3 K[] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } }; V3 n = { 0, 0, 0 }; for (auto& k : K) n = n + k * softDist(s, p + k * w); n = norm(n); h.t = t * s.f.k; h.m = m; h.l = p; h.ln = n; h.n = s.f.dir(n); if (dot(h.n, r.d) > 0) h.n = norm(h.n - r.d * (dot(h.n, r.d) * 1.02f)); h.id = 100000 + id; h.h = { 1, 1, 1 }; return true; } t += std::max(e * (s.disp > 0 ? .7f : .93f), eps * .6f); if (t > t1) return false; } return false;
    }
    bool trace(const Ray& r, Hit& h, bool any = false) const {
        if (nodes.empty()) return false; int st[96], sp = 0; st[sp++] = 0; V3 inv = invOf(r.d); bool got = false; int nh = (int)hard.size();
        while (sp) { const Node& q = nodes[st[--sp]]; float t; if (!slab(q.lo, q.hi, r.o, inv, h.t, t)) continue; if (q.n) { for (int i = q.a; i < q.a + q.n; i++) { int id = items[i]; if (any) { if (id < nh && mats[hard[id].m].ghost) continue; if (id < nh ? hitHard(id, r, h, true) : hitSoft(id - nh, r, h, true)) return true; } else { if (!slab(bx[id].lo, bx[id].hi, r.o, inv, h.t, t)) continue; got |= id < nh ? hitHard(id, r, h, false) : hitSoft(id - nh, r, h, false); } } continue; }
            float ta, tb; bool a = slab(nodes[q.a].lo, nodes[q.a].hi, r.o, inv, h.t, ta), b = slab(nodes[q.a + 1].lo, nodes[q.a + 1].hi, r.o, inv, h.t, tb); if (sp > 92) continue; if (a && b) { if (ta < tb) { st[sp++] = q.a + 1; st[sp++] = q.a; } else { st[sp++] = q.a; st[sp++] = q.a + 1; } } else if (a) st[sp++] = q.a; else if (b) st[sp++] = q.a + 1; }
        return got;
    }
    bool dark(V3 p, V3 d, float dist) const { Hit h; h.t = dist; return trace({ p, d }, h, true); }

    V3 skyAt(V3 d, bool soft_ = false) const {
        if (room) return amb; float e = std::max(0.f, d.y); V3 c = mix3(hor, zen, powf(sat(e * 1.25f), .55f)); float s = std::max(0.f, dot(d, sunD)); c = c + glowC * powf(s, glowW > 0 ? glowW : 6.f); if (soft_) { return mix3(c, g3(lum3(c)) * 1.05f, cloud * .6f); }
        if (sunC.x > 0 && s > .99985f) c = c + sunC * 30; if (d.y > .005f) { float k = 1 / (d.y + .12f); V3 q = { d.x * k * 1.3f + seed * 3.1f, seed * .37f, d.z * k * 1.3f }; if (cloud > .01f) { float n = f3(q, 5 + seed, 5), w = smooth(.82f - cloud * .62f, 1.02f - cloud * .45f, n); float lit = sat(.75f + (n - f3(q + V3{ sunD.x, 0, sunD.z } * .25f, 5 + seed, 3)) * 2.2f); V3 cc = mix3(hor, g3(1), .5f) * (lum3(hor) * 1.25f + .02f) + sunC * (.11f * lit * (1 - night)) + glowC * .35f * powf(s, 3); c = mix3(c, cc * (.62f + .5f * lit), w * smooth(0, .12f, d.y) * .92f); } }
        if (stars && d.y > 0) { int a = (int)(d.x * 260 + 900), b = (int)(d.z * 260 + 900); float h = hf(a, b, 1, seed); if (h > .9965f) c = c + g3((h - .9965f) * 60); }
        for (size_t i = 0; i < bursts.size(); i++) {   // fireworks, drawn into the sky
            V3 b = norm(bursts[i] - cp); V3 x = norm(crs({ 0, 1, 0 }, b)), y = crs(b, x); float u = dot(d, x), v = dot(d, y); if (dot(d, b) < .5f) continue; float R = .13f + .1f * hf((int)i, 2, 0, seed), q = sqrtf(u * u + v * v) / R; if (q > 1.15f) continue; v += .035f * q * q * (R / .2f); float a = atan2f(v, u) / TAU, n = 34 + 14 * hf((int)i, 3, 0, seed); int k = (int)floorf(a * n + .5f); float o = fabsf(a * n - k) / n * TAU * q * R, lenk = .75f + .3f * hf(k, (int)i, 4, seed); C4 col = hsv(hf((int)i, 5, 0, seed), .75f, 1); V3 f_ = { toLin(col.r), toLin(col.g), toLin(col.b) }; if (q < lenk && q > .06f) c = c + mix3(f_, g3(1), .25f) * (smooth(.0045f, 0, o) * (.4f + 2.6f * q * q)); c = c + f_ * (.35f * powf(1 - q / 1.15f, 2)); if (q < .1f) c = c + g3(1.2f * (1 - q * 10)); }
        return c;
    }
};

// ------------------------------------------------------------------ what things look like up close
static V2 flatUv(V3 l, V3 n) { V3 a = { fabsf(n.x), fabsf(n.y), fabsf(n.z) }; return a.y > a.x && a.y > a.z ? V2{ l.x, l.z } : a.x > a.z ? V2{ l.z, l.y } : V2{ l.x, l.y }; }
static float ovl(float x, float y, float cx, float cy, float rx, float ry) { x = (x - cx) / rx; y = (y - cy) / ry; return x * x + y * y; }
static V3 faceAt(const Face& f, V3 p, V3 n, float& spec) {   // paint on a head; p in head space, the face looks along z, features from life in meters
    V3 c = f.skin; float mott = f3(p * 90, f.seed, 3) - .5f; c = c * (1 + mott * .16f); float x = p.x, y = p.y, ax = fabsf(x); if (p.z < .012f) return c;
    c = mix3(c, V3{ c.x * 1.12f, c.y * .62f, c.z * .58f }, f.blush * .75f * expf(-ovl(ax, y, .04f, -.026f, .021f, .018f)) + .22f * expf(-ovl(x, y, 0, -.024f, .014f, .012f)));   // cheeks, tip of the nose
    if (f.freck > 0) { float q = n3(p * 420, f.seed + 9); if (q > .78f && y < .012f && y > -.045f) c = c * (1 - f.freck * .4f); }
    float gap = .0305f * f.eyeGap, ew = .0152f * f.eye, eh = .0078f * f.eye * f.lid, ey = .0075f, dx = (ax - gap) / ew, side = x < 0 ? -1.f : 1.f;
    c = c * (1 - .3f * expf(-ovl(ax, y, gap, ey + .002f, .019f, .0125f)));   // sockets
    c = c * (1 - .1f * expf(-ovl(ax, y, gap, ey - .0125f, .014f, .004f)) * (1 + f.old * 2));
    if (f.paint > 0) c = mix3(c, f.lip * .7f, .4f * f.paint * expf(-ovl(ax, y, gap, ey + .009f, .014f, .005f)));
    if (fabsf(dx) < 1.12f) {
        float k = std::max(0.f, 1 - dx * dx), up = ey + eh * k + dx * .0012f, lo = ey - eh * .72f * k + dx * .0008f; float lw = .0014f + f.lash * .0011f;
        if (f.lid < .25f) { if (fabsf(y - (ey - .003f * k)) < lw) c = c * .2f; }
        else if (y < up && y > lo && fabsf(dx) < 1) { float ir = .0066f * std::min(1.12f, f.eye), ox = x - side * gap - f.gx * .005f, oy = y - ey - f.gy * .003f - .0006f, q = sqrtf(ox * ox + oy * oy); V3 w = lin(0xC2B4AA) * (.5f + .5f * sat((up - y) / .0035f)); if (q < ir) { w = f.iris * (.55f + .6f * q / ir); if (q > ir * .84f) w = w * .4f; if (q < ir * .45f) w = f.red ? V3{ .95f, .06f, .02f } : g3(.008f); if (f.red && q < ir * .8f) w = V3{ .9f, .08f, .03f }; } if (ovl(x, y, side * gap + f.gx * .005f - .0018f, ey + .0026f, .0014f, .0014f) < 1) w = g3(1.6f); c = w; spec = .5f; }
        if (f.lid >= .25f) { if (fabsf(y - up) < lw && y > lo) c = mix3(c, f.hair * .12f, .85f); else if (fabsf(y - lo) < .0008f) c = c * .72f; if (y > up + .003f && y < up + .0042f) c = c * .8f; }
    }
    { float u = (ax - (gap - .014f)) / .034f, by = ey + .0195f + .0045f * f.eye - .5f * u * (u - .9f) * -.02f, th = (.0024f + .0018f * f.brow) * smooth(-.05f, .15f, u) * smooth(1.05f, .6f, u); by += .004f * sinf(sat(u) * 2.6f) - .002f; if (u > -.05f && u < 1.05f && fabsf(y - by) < th) c = mix3(c, f.hair * .55f, .78f * sat(.6f + .8f * n3({ x * 900, y * 260, 0 }, f.seed))); }
    if (p.z > .082f && ovl(ax, y, .0072f, -.0345f, .0036f, .0022f) < 1) c = c * .16f;   // nostrils
    { float q = smooth(.012f, .0f, fabsf(ax - (.017f + (-.03f - y) * .52f))) * smooth(-.062f, -.05f, y) * smooth(-.026f, -.036f, y); c = c * (1 - q * (.1f * f.smile + .2f * f.old)); }   // the fold beside the mouth
    float mw = .0205f + .0065f * f.smile, my = -.0565f, q = ax / mw; if (q < 1.15f) {
        float cv = my + f.smile * .0085f * q * q - .0015f * f.smile, k = std::max(0.f, 1 - q * q), op = f.open * .0165f * sqrtf(k) * (1 - .25f * q), up = cv + op * .28f, lo = cv - op * .72f, tu = .0044f * k * (1 + .25f * cosf(x * 420)) + .0006f, tl = .0062f * powf(k, .7f) + .0004f; V3 lp = mix3(c * V3{ 1.05f, .55f, .5f }, f.lip, f.lips);
        if (op > .0014f && y < up && y > lo && q < 1) { float tv = (up - y) / std::max(1e-5f, op); V3 teeth = lin(0xE9E2D2) * (.72f + .28f * (1 - q)); if (fabsf(fractf(ax / .0062f) - .5f) > .44f) teeth = teeth * .72f; bool th = (up - y) < .0088f && q < .93f; c = th ? teeth * (.65f + .35f * sat(tv * 9)) : V3{ .10f, .02f, .02f }; if (!th && tv > .72f) c = { .42f, .1f, .1f }; spec = .3f; }
        else if (y >= up && y < up + tu) { c = lp * .82f; spec = .1f; } else if (y <= lo && y > lo - tl) { c = lp * (1.05f + .25f * (lo - y) / tl); spec = .16f; } else if (op <= .0014f && fabsf(y - cv) < .001f) c = c * .3f; if (q > .9f && q < 1.12f && fabsf(y - (my + f.smile * .0085f)) < .0024f) c = c * .5f;
    }
    if (f.beard > 0 && y < -.012f) { float full = f.beard, r = smooth(-.028f, -.044f, y + (ax > .035f ? .022f : 0)) * (ax < .02f || ax > .024f || y < -.066f ? 1.f : .7f); if (full > 1.5f && full < 2.5f) r *= ax < .026f && y > -.0535f + .003f && y < -.036f ? 1.f : 0.f; else if (full > 2.5f && full < 3.5f) r *= ax < .026f ? 1.f : 0.f; bool mouth = ovl(x, y, 0, my, mw, .0095f + f.open * .009f) < 1; float dens = full < 1.5f ? .32f : .86f; if (!mouth) c = mix3(c, f.hair * (.35f + .7f * n3({ x * 520, y * 150, p.z * 200 }, f.seed)), r * dens); }
    if (f.old > 0) { float w = 0; if (y > .035f && y < .075f) w += smooth(.6f, 1, sinf(y * 900 + 6 * n3(p * 30, 3))) * .22f; if (ax > .045f && ax < .062f) w += smooth(.5f, 1, sinf((y - ey) * 1500 + ax * 300)) * .16f * smooth(.02f, 0, fabsf(y - ey)); c = c * (1 - w * f.old); }
    return c;
}
struct Surf { V3 a, n, e; float refl, spec, gloss; bool skin = false; float thin = 0; };
// paint and cloth as they really are: nothing reflects everything, nothing is perfectly black, strong colors are darker than a color picker thinks and leaves are half yellow
static V3 real(V3 a, bool skin) {
    float m = max3(a); if (m < 1e-4f) return g3(.008f); if (!skin && a.y > a.x && a.y > a.z) { a.x += std::max(0.f, a.y * .92f - a.x) * .72f; a.z += (a.y * .36f - a.z) * .45f; } if (skin) a = a * (1 - .3f * smooth(.25f, .7f, m));
    float sn = (m - std::min(a.x, std::min(a.y, a.z))) / m, y = lum3(a); a = mix3(a, g3(y), skin ? .1f : .16f * sn * sn); if (!skin) a = a * (1 - .3f * sn * std::min(1.f, m)); m = max3(a); if (m > .45f) a = a * ((.45f + .33f * (1 - expf(-(m - .45f) / .33f))) / m); return a + g3(.008f);
}
static bool fabric(int t) { return t == T_CLOTH || t == T_KNIT || t == T_PLAID || t == T_HSTRIPE || t == T_VSTRIPE || t == T_DOTS || t == T_FLORAL || t == T_DENIM; }
static Surf surfAt(const Scene& s, const Hit& h, V3 rd, bool cheap) {
    const Mat& m = s.mats[h.m]; Surf o; o.a = m.a; o.n = h.n; o.e = { 0, 0, 0 }; o.refl = m.refl; o.spec = m.spec; o.gloss = m.gloss; o.thin = m.thin; V3 p = h.l; V2 q = flatUv(p, h.ln); float k = 1 / m.sc, u = q.x * k, v = q.y * k; const int sd = m.seed;
    switch (m.tex) {
    case T_NOISE: o.a = mix3(m.a, m.b, f3(p * (6 * k), sd, cheap ? 2 : 4)); break;
    case T_BRICK: { v /= .075f; int r = (int)floorf(v); u = u / .22f + (r & 1) * .5f; int c = (int)floorf(u); float fu = u - c, fv = v - r; bool mo = fu < .05f || fv < .13f; o.a = mo ? m.b : m.a * (.7f + .5f * hf(c, r, 0, sd) + .25f * (n3(p * (60 * k), sd) - .5f)); break; }
    case T_PLANK: { int c = (int)floorf(u / .11f); float e = q.y * k + hf(c, 0, 0, sd) * 3; int r = (int)floorf(e / 1.3f); float fu = u / .11f - c, g = f3({ u * 30, e * 2.2f, c * 3.f }, sd, 3); o.a = mix3(m.a, m.b, sat(g * 1.3f - .2f + (hf(c, r, 1, sd) - .5f) * .6f)); if (fu < .035f || fractf(e / 1.3f) < .004f) o.a = o.a * .35f; o.refl = std::max(o.refl, .02f); break; }
    case T_WOOD: { float g = f3({ p.x * 3 * k, p.y * 26 * k, p.z * 26 * k }, sd, 3); if (fabsf(h.ln.y) > .6f) g = f3({ p.x * 3 * k, p.y * 9 * k, p.z * 30 * k }, sd, 3); o.a = mix3(m.a, m.b, sat(g * 1.6f - .3f)); break; }
    case T_CARPET: { float g = n3(p * (170 * k), sd) * .6f + n3(p * (34 * k), sd + 1) * .4f; o.a = mix3(m.a, m.b, sat(g * 1.5f - .35f)); break; }
    case T_TILE: { int a = (int)floorf(u), b = (int)floorf(v); float fu = u - a, fv = v - b; o.a = (a ^ b) & 1 ? m.a : m.b; o.a = o.a * (.92f + .12f * hf(a, b, 3, sd)); if (fu < .025f || fv < .025f) { o.a = m.c; o.refl = 0; } break; }
    case T_VSTRIPE: o.a = fractf(u / .16f) < .5f ? m.a : m.b; if (fabsf(fractf(u / .08f) - .5f) > .47f) o.a = mix3(o.a, m.c, .3f); break;
    case T_HSTRIPE: o.a = fractf(p.y * k / .09f) < .5f ? m.a : m.b; break;
    case T_PLAID: { float a = fractf(p.x * k / .13f), b = fractf(p.y * k / .13f); float w = (a < .45f) + (b < .45f); o.a = mix3(m.a, m.b, w * .5f); if (fabsf(a - .72f) < .035f || fabsf(b - .72f) < .035f) o.a = mix3(o.a, m.c, .7f); break; }
    case T_DOTS: { float a = u / .07f, b = v / .07f; int r = (int)floorf(b); a += (r & 1) * .5f; float dx = fractf(a) - .5f, dy = fractf(b) - .5f; o.a = dx * dx + dy * dy < .07f ? m.b : m.a; break; }
    case T_FLORAL: { float a = u / .16f, b = v / .16f; int ca = (int)floorf(a), cb = (int)floorf(b); float dx = a - ca - .35f - .3f * hf(ca, cb, 1, sd), dy = b - cb - .35f - .3f * hf(ca, cb, 2, sd), r = sqrtf(dx * dx + dy * dy), an = atan2f(dy, dx); o.a = m.a; float e = .2f + .07f * cosf(an * 5 + hf(ca, cb, 3, sd) * 6); if (r < e) o.a = m.b; if (r < .075f) o.a = m.c; else if (r > e && r < .34f && fabsf(sinf(an * 1.5f + 1)) > .93f) o.a = mix3(m.a, V3{ .1f, .25f, .06f }, .7f); break; }
    case T_DENIM: { float g = n3({ p.x * 400, p.y * 90, p.z * 400 }, sd); o.a = m.a * (.72f + .5f * g) + g3(.035f * smooth(.55f, .85f, f3(p * 7, sd + 2, 2))); break; }
    case T_KNIT: { float g = .5f + .5f * sinf(p.x * 420 * k) * sinf(p.y * 300 * k + (fractf(p.x * 33 * k) < .5f ? 1.5f : 0)); o.a = m.a * (.7f + .4f * g); if (m.sc < .9f && fabsf(fractf(p.y / .11f) - .5f) < .16f) o.a = m.b * (.7f + .4f * g); break; }
    case T_BLOCK: { v /= .42f; int r = (int)floorf(v); u = u / .85f + hf(r, 1, 0, sd) * .7f; int c = (int)floorf(u); float fu = u - c, fv = v - r; float g = f3(p * (3 * k), sd, cheap ? 2 : 4); o.a = mix3(m.a, m.b, sat(g * 1.5f - .3f)) * (.84f + .28f * hf(c, r, 0, sd)); if (fu < .025f || fv < .045f) o.a = o.a * .55f; break; }
    case T_MARBLE: { float g = f3(p * (2.2f * k), sd, 4); o.a = mix3(m.a, m.b, powf(1 - fabsf(sinf((p.x * k + g * 3) * 5)), 6) * .8f); break; }
    case T_SAND: { float g = f3(p * (2.f * k), sd, 3), e = n3(p * 70, sd + 4); o.a = mix3(m.a, m.b, g) * (.86f + .28f * e); if (!cheap) { V3 w = { n3(p * V3{ 9, 1, 14 }, sd + 1) - .5f, 0, n3(p * V3{ 9, 1, 14 }, sd + 2) - .5f }; o.n = norm(o.n + w * .5f); } break; }
    case T_GRASS: { float g = f3(p * (.5f * k), sd, 3), e = n3({ p.x * 60, 0, p.z * 22 }, sd + 4), t = sat(h.t / 40); o.a = mix3(m.a, m.b, sat(g * 1.4f - .2f)) * mixf(.62f + .76f * e, 1, t); o.a = mix3(o.a, V3{ .2f, .17f, .08f }, .42f * smooth(.5f, .78f, f3(p * (1.7f * k), sd + 6, 3)));   // dry patches
        if (!cheap) { V3 w = { n3(p * 28, sd + 1) - .5f, 0, n3(p * 28, sd + 2) - .5f }; o.n = norm(o.n + w * (.55f * (1 - t))); } if (m.c.x > .4f && t < .6f) { float x = p.x * 9, z = p.z * 9; int a = (int)floorf(x), b = (int)floorf(z); x -= a + .5f; z -= b + .5f; if (hf(a, b, 7, sd) > .985f && x * x + z * z < .03f) o.a = m.c * .8f; } break; }
    case T_WATER: { float t = .35f / (1 + h.t * .035f + h.t * h.t * .0006f); V3 a = { p.x * .8f * k, sd * .1f, p.z * 2.1f * k }; float e = .06f; V3 w = { f3(a + V3{ e, 0, 0 }, sd, 4) - f3(a, sd, 4), 0, f3(a + V3{ 0, 0, e }, sd, 4) - f3(a, sd, 4) }; o.n = norm(V3{ -w.x * t / e * .5f, 1, -w.z * t / e * .5f }); float c = std::max(0.f, -dot(o.n, rd)); o.refl = .04f + .85f * powf(1 - c, 5); o.spec = .9f; o.gloss = 220; o.a = mix3(m.a, m.b, f3(p * .12f, sd, 2)); float fo = f3({ p.x * .9f, 0, p.z * 1.4f }, sd + 8, 4); if (m.c.x > .5f) { float shore = p.z - m.bf + 1.3f * sinf(p.x * .35f + sd) + 2.2f * (n3({ p.x * .4f, 0, 0 }, sd) - .5f); for (float w0 : { .15f, 2.6f, 6.5f }) { float d = fabsf(shore - w0) / (.24f + w0 * .06f); if (d < 1 && fo > .28f + .3f * d) { o.a = m.c; o.refl *= .2f; } } } break; }
    case T_ROAD: { float g = n3(p * 90, sd) * .6f + f3(p * 1.4f, sd + 1, 3) * .4f; o.a = m.a * (.65f + .7f * g); if (m.b.x > .2f) { float x = p.x; if (fabsf(x) < .07f && fractf(p.z / 6) < .5f) o.a = m.b; if (fabsf(fabsf(x) - m.sc) < .07f) o.a = m.b; } break; }
    case T_COBBLE: { float a = q.x / (.15f * m.sc), b = q.y / (.12f * m.sc); int r = (int)floorf(b); a += (r & 1) * .5f; int c = (int)floorf(a); float fx = fabsf(a - c - .5f) * 2, fy = fabsf(b - r - .5f) * 2, e = std::max(fx, fy); o.a = m.a * (.62f + .6f * hf(c, r, 0, sd)) * (1 - .7f * smooth(.72f, 1, e)); break; }
    case T_LEAF: { float g = hf(h.id, 3, 1, sd); o.a = mix3(m.a, m.b, g) * (.75f + .5f * hf(h.id, 5, 2, sd)); if (m.c.x > .3f && hf(h.id, 7, 3, sd) > .8f) o.a = m.c; o.thin = .5f; break; }
    case T_BARK: { float g = f3(p * V3{ 22, 3, 22 }, sd, 3); o.a = mix3(m.a, m.b, sat(g * 1.8f - .4f)); break; }
    case T_ROCK: { float g = f3(p * (1.f * k), sd, cheap ? 3 : 5); o.a = mix3(m.a, m.b, sat(g * 1.7f - .35f)); if (m.c.x > .5f) { float hgt = p.y - m.bf + (g - .5f) * m.bf * .5f; if (hgt > 0 && h.n.y > .42f + .3f * (g - .5f)) o.a = m.c; } break; }
    case T_FACADE: { float fh = 3.1f, cw = 2.3f; int r = (int)floorf(v / fh), c = (int)floorf(u / cw); float fu = u / cw - c, fv = v / fh - r; o.a = m.a * (.9f + .2f * f3(p * .8f, sd, 2)); if (fabsf(h.ln.y) > .5f) { o.a = g3(.12f); break; } int st = sd % 3; bool win = st == 1 ? fv > .3f && fv < .92f : fu > .24f && fu < .76f && fv > .27f && fv < .84f; if (st == 2 && fv < .06f) o.a = m.a * .7f; if (win) { bool fr = st == 1 ? fabsf(fu - .5f) > .47f : fabsf(fu - .5f) < .018f || fu < .27f || fu > .73f || fv < .3f || fv > .81f; float w = hf(c, r, (int)(h.ln.x * 3 + h.ln.z * 5), sd); if (fr) o.a = m.c; else { o.a = m.b * (.5f + .7f * w); o.refl = .22f; o.spec = .5f; if (s.night > 0 && w < .42f) { V3 l = w < .09f ? V3{ .7f, .85f, 1 } : V3{ 1, .72f, .36f }; o.e = l * (s.night * (.35f + 2.2f * w)); o.refl = .03f; } } } break; }
    case T_ROOF: { float a = u / .2f, b = v / .16f; if (fabsf(h.ln.y) > .3f) { a = p.x * k / .2f; b = sqrtf(p.y * p.y + p.z * p.z) * k / .16f; } int r = (int)floorf(b); a += (r & 1) * .5f; int c = (int)floorf(a); o.a = m.a * (.62f + .55f * hf(c, r, 0, sd)) * (1 - .5f * smooth(.25f, 0, b - r)); break; }
    case T_SKIN: o.skin = true; o.a = m.a * (1 + .18f * (f3(p * 45, sd, 2) - .5f)); break;
    case T_FACE: o.skin = true; o.a = faceAt(*m.face, p, h.ln, o.spec); if (o.spec > .25f) { o.gloss = 260; o.spec *= .12f; } break;
    case T_HAIR: { float an = atan2f(p.x, p.z), y = m.sc > 1.5f ? 0 : p.y; float g = n3({ an * 34, y * 14 + p.z * 9, p.x * 60 }, sd) * .6f + n3({ an * 90, y * 20, p.z * 40 }, sd + 1) * .4f; o.a = mix3(m.a * .4f, m.a * 1.45f, g); if (m.b.x > m.a.x + .15f && p.y > .075f + .02f * n3(p * 90, 3)) o.a = m.b * (.6f + .6f * g); V3 w = { n3({ an * 60, y * 8, 1 }, sd) - .5f, 0, n3({ an * 60, y * 8, 9 }, sd) - .5f }; o.n = norm(o.n + w * .7f); break; }
    case T_CLOTH: {   // sc 2: buttons and a placket; 3: a suit with shirt and tie; 4: zip
        o.a = m.a * (.9f + .2f * f3(p * 26, sd, 2)); float x = p.x, z = p.z; if (z > 0 && m.sc > 1.5f) { int st = (int)(m.sc + .5f); float y = p.y - m.bf; if (st == 2) { if (fabsf(fabsf(x) - .016f) < .0016f) o.a = o.a * .75f; if (fabsf(x) < .006f && fractf(y / .085f) < .12f) o.a = m.b; } if (st == 3 && y < 0) { float w = .072f * sat(1 + y / .34f); if (fabsf(x) < w) { o.a = m.b; float tw = .013f + .016f * sat(-y / .3f); if (m.c.x >= 0 && fabsf(x) < tw) o.a = m.c * (fractf((x + y) * 38) < .5f ? 1.f : .75f); } else if (fabsf(x) < w + .028f) o.a = o.a * 1.25f; else if (fabsf(x) < .012f && y < -.34f && fractf(y / .1f) < .15f) o.a = o.a * .3f; } if (st == 4 && fabsf(x) < .006f) o.a = m.b; } break; }
    case T_CANDY: { float a = atan2f(p.z, p.x) / TAU; o.a = fractf(a + p.y * k * 7) < .5f ? m.a : m.b; break; }
    case T_FUR: { float g = f3(p * (5 * k), sd, 3), e = n3(p * V3{ 160, 60, 160 } * k, sd + 3); o.a = (g > .53f ? m.b : m.a) * (.66f + .6f * e); V3 w = { n3(p * (90 * k), sd + 1) - .5f, n3(p * (90 * k), sd + 5) - .5f, n3(p * (90 * k), sd + 2) - .5f }; o.n = norm(o.n + w * .9f); break; }
    case T_SNOW: { float g = f3(p * 1.3f, sd, 4); o.a = m.a * (.9f + .12f * g); if (!cheap) { V3 w = { f3(p * 5 + V3{ 7, 0, 0 }, sd, 3) - .5f, 0, f3(p * 5, sd + 2, 3) - .5f }; o.n = norm(o.n + w * .55f); } break; }
    case T_FOOD: { float g = f3(p * (38 * k), sd, 3); o.a = mix3(m.a, m.b, smooth(.4f, .62f, g)); o.n = norm(o.n + V3{ n3(p * (70 * k), sd) - .5f, 0, n3(p * (70 * k), sd + 3) - .5f } * .8f); break; }
    case T_RUG: { float a = p.x / h.h.x, b = p.z / h.h.z, e = std::max(fabsf(a), fabsf(b)); o.a = m.a; if (e > .9f) o.a = m.c; else if (e > .78f) o.a = fractf((a + b) * 9) < .5f ? m.b : m.a; else { float w = fabsf(fractf(a * 2.5f) - .5f) + fabsf(fractf(b * 2.5f) - .5f); o.a = w < .22f ? m.c : w < .4f ? m.b : m.a; } o.a = o.a * (.75f + .5f * n3(p * 120, sd)); break; }
    case T_SCHOOL: { float g = f3(p * 1.7f, sd, 5), e = expf(-(p.x * p.x + (p.y - 1.4f) * (p.y - 1.4f)) * 1.3f); o.a = mix3(m.a, m.b, sat(g * 1.6f - .4f)) * (.35f + 1.1f * e); break; }
    case T_CLOUD: { float g = f3(p * (.09f * k), sd, 5); o.a = mix3(m.a, m.b, sat(g * 2.4f - .7f)); V3 w = { f3(p * (.12f * k) + V3{ .5f, 0, 0 }, sd, 4) - f3(p * (.12f * k) - V3{ .5f, 0, 0 }, sd, 4), 0, f3(p * (.12f * k) + V3{ 0, 0, .5f }, sd, 4) - f3(p * (.12f * k) - V3{ 0, 0, .5f }, sd, 4) }; o.n = norm(V3{ -w.x * 2.5f, 1, -w.z * 2.5f }); break; }
    }
    if (m.im) { V3 c; bool on = false; if (m.img == 1 && h.ln.z < -.5f) on = m.im->at(p.x / h.h.x * .5f + .5f, .5f - p.y / h.h.y * .5f, c); else if (m.img == 2 && h.ln.y > .5f) on = m.im->at(p.x / h.h.x * .5f + .5f, .5f - p.z / (h.h.z > 0 ? h.h.z : h.h.x) * .5f, c); else if (m.img == 3 && h.ln.z > .1f) on = m.im->at(.5f - p.x / .24f, .5f - (p.y - m.bf) / .24f, c); else if (m.img == 4) on = m.im->at(h.u, h.v, c); if (on) { o.a = c; if (m.glow > 0) o.e = c * m.glow; } }
    else if (m.glow > 0) o.e = m.a * m.glow;
    if (m.bump > 0 && !cheap) { V3 e = p * m.bf; o.n = norm(o.n + V3{ f3(e, sd + 1, 2) - .5f, f3(e, sd + 4, 2) - .5f, f3(e, sd + 7, 2) - .5f } * (m.bump * 2)); }
    const bool cl = fabric(m.tex); if (!cheap && m.glow <= 0 && (cl || m.tex == T_FLAT || m.tex == T_TILE || m.tex == T_PLANK || m.tex == T_WOOD)) {   // nothing is evenly clean, and cloth has folds
        o.a = o.a * (.84f + .32f * f3(p * 2.3f, sd + 31, 3)); if (cl) o.spec *= .2f; if (cl && h.id >= 100000) { V3 a = p * V3{ 15, 8, 15 } + g3(1.6f * n3(p * 5, sd + 32)), b = p * V3{ 38, 21, 38 }; V3 w = V3{ n3(a, sd + 33) - .5f, n3(a, sd + 34) - .5f, n3(a, sd + 35) - .5f } * .62f + V3{ n3(b, sd + 36) - .5f, n3(b, sd + 37) - .5f, n3(b, sd + 38) - .5f } * .32f; o.n = norm(o.n + w); o.a = o.a * (.9f + .2f * n3(a, sd + 33)); }
    }
    o.a = real(o.a, o.skin); if (dot(o.n, rd) > 0) o.n = norm(o.n - rd * (1.05f * dot(o.n, rd))); return o;
}

// ------------------------------------------------------------------ light
struct Film { int W = 0, H = 0; std::vector<V3> amb, flash, alb, nor, ind; std::vector<float> dep; };
struct Tracer {
    const Scene& s; Rng g; Tracer(const Scene& q, u64 sd) : s(q), g(sd) {}
    V3 ball() { for (;;) { V3 p = { g.r(-1, 1), g.r(-1, 1), g.r(-1, 1) }; if (dot(p, p) <= 1) return p; } }
    V3 hemi(V3 n) { V3 d = n + norm(ball()); return len(d) < 1e-3f ? n : norm(d); }
    V3 fog(V3 c, float t, V3 d) const { if (s.haze <= 0) return c; float k = 1 - expf(-t * s.haze); return mix3(c, s.skyAt(norm({ d.x, .03f, d.z }), true), k); }
    V3 one(const Light& l, V3 p, const Surf& f, V3 rd, bool specular) {   // one light on one spot
        V3 d; float dist, k = 1; if (l.sun) { d = norm(l.p + ball() * l.r); dist = 1e8f; } else { V3 q = l.p + ball() * l.r - p; dist = len(q); d = q * (1 / std::max(1e-4f, dist)); k = 1 / std::max(.04f, dist * dist); if (l.cone > -1) { float c = -dot(d, l.dir); k *= smooth(l.cone, l.cone + .08f, c); } }
        if (k < 1e-5f) return { 0, 0, 0 }; float nl = dot(f.n, d); V3 w; if (f.skin) w = { sat((nl + .3f) / 1.3f), sat((nl + .12f) / 1.12f), sat((nl + .07f) / 1.07f) }; else if (f.thin > 0) w = g3(mixf(sat(nl), fabsf(nl) * .8f + .15f, f.thin)); else w = g3(sat(nl)); if (max3(w) <= 0) return { 0, 0, 0 };
        if (s.dark(p + f.n * .006f + d * .003f, d, l.sun ? 1e8f : dist - .02f - l.r)) return { 0, 0, 0 }; V3 o = f.a * w; if (specular && f.spec > 0 && nl > 0) { V3 h = norm(d - rd); float c = std::max(0.f, dot(f.n, h)); o = o + g3(f.spec * powf(c, f.gloss) * (f.gloss + 8) * .06f); if (f.skin) o = o + g3(.024f * powf(c, 9) * 1.4f + .022f * powf(c, 60) * 2.2f); } return o * l.c * k;
    }
    V3 bounce(V3 p, V3 d) {   // what comes back from that direction, roughly
        Hit h; if (!s.trace({ p, d }, h)) return s.skyAt(d, true); Surf f = surfAt(s, h, d, true); V3 q = p + d * h.t, c = f.e + f.a * s.amb * .8f; if (!s.lights.empty()) { const Light& l = s.lights[g.i((int)s.lights.size())]; if (!l.flash) { c = c + one(l, q, f, d, false) * (float)s.lights.size(); } } if (!s.room) c = c + f.a * s.skyAt(f.n, true) * .35f; float m = max3(c); return m > 6 ? c * (6 / m) : c;
    }
    // flash light is kept apart from the rest: it freezes, the rest may blur
    void look(const Ray& r, V3& am, V3& fl, V3& al, V3& no, V3& in, float& dep, int left = 1) {
        Hit h; if (!s.trace(r, h)) { am = am + s.skyAt(r.d); dep += 1e4f; no = no - r.d; return; } Surf f = surfAt(s, h, r.d, false); V3 p = r.o + r.d * h.t; dep += h.t; no = no + f.n; V3 a = f.e, b = { 0, 0, 0 }; for (auto& l : s.lights) (l.flash ? b : a) = (l.flash ? b : a) + one(l, p, f, r.d, true);
        V3 e = bounce(p + f.n * .006f, hemi(f.n)); float k = 1; if (s.haze > 0) k = expf(-h.t * s.haze);
        if (f.refl > .015f && left > 0) { float fr = f.refl; if (f.refl < .6f) fr = f.refl + (1 - f.refl) * .55f * powf(1 - std::max(0.f, -dot(f.n, r.d)), 5); V3 d = norm(r.d - f.n * (2 * dot(f.n, r.d))), x = { 0, 0, 0 }, y = x, z = x, w = x, v = x; float q = 0; look({ p + f.n * .006f, d }, x, y, z, w, v, q, left - 1); float m = max3(x); if (m > 12) x = x * (12 / m); a = a * (1 - fr) + (x + z * v) * fr; b = b * (1 - fr) + y * fr; f.a = f.a * (1 - fr); }
        am = am + fog(a, h.t, r.d); fl = fl + b * k; al = al + f.a * k; in = in + e;
    }
};
static Ray eye(const Scene& s, float u, float v, float barrel) {   // u and v from -1 to 1 along the long and short side
    V3 z = norm(s.look - s.cp), x = norm(crs({ 0, 1, 0 }, z)), y = crs(z, x); float c = cosf(s.tilt), d = sinf(s.tilt); V3 X = x * c + y * d, Y = y * c - x * d; float r2 = u * u + v * v, k = 1 + barrel * r2; return { s.cp, norm(z + X * (u * k) + Y * (v * k)) };
}
static void render(const Scene& s, Film& f, int W, int H, int spp, int cores, float barrel, u64 seed) {
    f.W = W; f.H = H; size_t N = (size_t)W * H; f.amb.assign(N, g3(0)); f.flash = f.alb = f.nor = f.ind = f.amb; f.dep.assign(N, 0); float t = tanf(s.fov * TAU / 720) / std::min(W, H); auto rows = [&](std::atomic<int>& next) { for (int y; (y = next++) < H;) { Tracer q(s, seed * 7919 + y); for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; for (int k = 0; k < spp; k++) { float jx = ((k & 1) + q.g.f()) * .5f, jy = ((k >> 1 & 1) + q.g.f()) * .5f; if (spp < 4) { jx = q.g.f(); jy = q.g.f(); } Ray r = eye(s, (2 * (x + jx) - W) * t, -(2 * (y + jy) - H) * t, barrel); q.look(r, f.amb[i], f.flash[i], f.alb[i], f.nor[i], f.ind[i], f.dep[i]); } float n = 1.f / spp; f.amb[i] = f.amb[i] * n; f.flash[i] = f.flash[i] * n; f.alb[i] = f.alb[i] * n; f.ind[i] = f.ind[i] * n; f.nor[i] = norm(f.nor[i]); f.dep[i] *= n; } } };
    std::atomic<int> next{ 0 }; if (cores < 2) rows(next); else { std::vector<std::thread> th; for (int i = 0; i < cores; i++) th.emplace_back([&] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); rows(next); }); for (auto& q : th) q.join(); }
    // the bounced light is noisy, but it changes slowly: smooth it along surfaces
    std::vector<V3> b(N); static const float K[] = { .375f, .25f, .0625f }; for (int pass = 0; pass < 4; pass++) { int st = 1 << pass; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; V3 c = { 0, 0, 0 }; float sum = 0; for (int j = -2; j <= 2; j++) for (int k = -2; k <= 2; k++) { int X = x + k * st, Y = y + j * st; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; size_t q = (size_t)Y * W + X; float n = std::max(0.f, dot(f.nor[i], f.nor[q])); n *= n; n *= n; n *= n; float w = K[abs(j)] * K[abs(k)] * n * expf(-fabsf(f.dep[i] - f.dep[q]) / (.04f * f.dep[i] * st + .02f)); c = c + f.ind[q] * w; sum += w; } b[i] = sum > 1e-6f ? c * (1 / sum) : f.ind[i]; } f.ind.swap(b); }
    for (size_t i = 0; i < N; i++) f.amb[i] = f.amb[i] + f.alb[i] * f.ind[i];
}
}
