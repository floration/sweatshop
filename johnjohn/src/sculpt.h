// sculpt.h - the anatomy. Every body part is modelled here out of soft shapes: muscles, bones and holes melted into each
// other, turned into a smooth mesh once at startup (naive surface nets), shaded in its own creases, and tied to a few bones.
#pragma once
#include "world.h"
#include <unordered_map>

enum { M_OWN = 255, M_HOLE = 254 };   // sculpt materials: whatever the caller asks for; the inside of a throat
struct Prim { u8 op, mat, bone; vec3 a, b; float ra, rb, k; vec3 c; float R; };   // op 0: round cone, 1: ellipsoid (b: radii), +2: carve it away. c, R: a ball around it
struct SBone { vec3 a, b, ref; };
struct SVert { vec3 p, n; u32 loc; u8 mat, b0, b1, occ; float w; };
struct SMesh { std::vector<SVert> v; std::vector<u32> ix; };
struct BoneM { vec3 x, y, z, t; };   // columns and offset

static u32 packLoc(vec3 p, int flag) { auto c = [](float f) { return (u32)clampf((f + 8) * (1023.0f / 16), 0, 1023); }; return c(p.x) | c(p.y) << 10 | c(p.z) << 20 | (u32)flag << 30; }
static u32 packDir(vec3 p) { auto c = [](float f) { return (u32)clampf((f + 1) * 511.5f + 0.5f, 0, 1023); }; return c(p.x) | c(p.y) << 10 | c(p.z) << 20 | 2u << 30; }

struct Sculpt {
    std::vector<Prim> pr; std::vector<SBone> bn; float cell[4] = { 0.1f, 0.2f, 0.3f, 0.5f }, disp = 0, df = 1, mk = 1, bk = 0.5f; vec3 mo = { 0, 0, 0 }; bool ridge = false; u32 seed = 1; SMesh lod[4]; int cur = 0;
    void put(Prim p) { p.bone = (u8)cur; if (p.op & 1) { p.c = p.a; p.R = tmax(p.b.x, tmax(p.b.y, p.b.z)); } else { p.c = (p.a + p.b) * 0.5f; p.R = len(p.b - p.a) * 0.5f + tmax(p.ra, p.rb); } pr.push_back(p); }
    void cone(int m, vec3 a, vec3 b, float ra, float rb, float k) { Prim p = { 0, (u8)m, 0, a, b, ra, rb, k }; put(p); }
    void ell(int m, vec3 c, vec3 r, float k) { Prim p = { 1, (u8)m, 0, c, r, 0, 0, k }; put(p); }
    void cut(int m, vec3 c, vec3 r, float k) { Prim p = { 3, (u8)m, 0, c, r, 0, 0, k }; put(p); }
    void cutc(int m, vec3 a, vec3 b, float ra, float rb, float k) { Prim p = { 2, (u8)m, 0, a, b, ra, rb, k }; put(p); }
    // the same on both sides
    void cone2(int m, vec3 a, vec3 b, float ra, float rb, float k) { cone(m, a, b, ra, rb, k); a.x = -a.x; b.x = -b.x; cone(m, a, b, ra, rb, k); }
    void ell2(int m, vec3 c, vec3 r, float k) { ell(m, c, r, k); c.x = -c.x; ell(m, c, r, k); }
    void cut2(int m, vec3 c, vec3 r, float k) { cut(m, c, r, k); c.x = -c.x; cut(m, c, r, k); }
    void bone(vec3 a, vec3 b, vec3 ref) { SBone q = { a, b, ref }; bn.push_back(q); }

    static float dist(const Prim& q, vec3 p) {
        if (q.op & 1) { vec3 d = p - q.a, e = V(d.x / q.b.x, d.y / q.b.y, d.z / q.b.z), g = V(e.x / q.b.x, e.y / q.b.y, e.z / q.b.z); float k0 = len(e), k1 = len(g); return k1 < 1e-6f ? -tmin(q.b.x, tmin(q.b.y, q.b.z)) : k0 * (k0 - 1) / k1; }
        vec3 ba = q.b - q.a, pa = p - q.a; float t = clampf(dot(pa, ba) / tmax(dot(ba, ba), 1e-9f), 0, 1); return len(pa - ba * t) - lerpf(q.ra, q.rb, t);
    }
    float eval(vec3 p, int* mat = 0, float* bd = 0) const {
        float d = 1e3f; int mt = M_OWN;
        for (const Prim& q : pr) {
            float o = len(p - q.c) - q.R; bool carve = q.op & 2;
            if (!bd && (carve ? o > q.k + tmax(0.0f, -d) : o > d + q.k)) continue;
            float e = dist(q, p); if (bd && !carve) bd[q.bone] = tmin(bd[q.bone], e);
            if (carve) { if (-e > d) mt = q.mat; float h = q.k > 0 ? tmax(q.k - fabsf(d + e), 0.0f) / q.k : 0; d = tmax(d, -e) + h * h * q.k * 0.25f; }
            else { if (e < d) mt = q.mat; float h = q.k > 0 ? tmax(q.k - fabsf(d - e), 0.0f) / q.k : 0; d = tmin(d, e) - h * h * q.k * 0.25f; }
        }
        if (mat) *mat = mt;
        if (disp > 0 && fabsf(d) < disp * 4 && mt != TEETH) { float n = noise3(p.x * df, p.y * df, p.z * df, seed); if (ridge) n = 0.55f - tmin(1.0f, fabsf(n) * 3.2f); else n = n * 0.7f + noise3(p.x * df * 2.3f + 9, p.y * df * 2.3f, p.z * df * 2.3f, seed) * 0.3f; d -= n * disp; }
        return d;
    }
    void build(int L) {
        if (L >= 2) { Sculpt t; t.pr = pr; for (int i = 0; i < 4; i++) t.cell[i] = cell[i]; t.disp = disp; t.df = df; t.mk = mk; t.bk = bk; t.mo = mo; t.ridge = ridge; t.seed = seed;   /* not the meshes: other threads are writing those */ const float r = cell[L] * (L == 3 ? 0.50f : 0.30f); for (Prim& q : t.pr) if (q.op == 0) { q.ra = tmax(q.ra, r); q.rb = tmax(q.rb, r); q.R = len(q.b - q.a) * 0.5f + tmax(q.ra, q.rb); } t.mesh(L); lod[L] = std::move(t.lod[L]); }   // from far away, fingers have to be fat to exist at all
        else mesh(L);
    }
    void mesh(int L) {
        const float h = cell[L]; vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
        for (const Prim& q : pr) { if (q.op & 2) continue; vec3 a = q.a, b = q.b, r = q.op & 1 ? q.b : V(q.ra, q.ra, q.ra), r2 = V(q.rb, q.rb, q.rb); if (q.op & 1) { b = a; r2 = r; }
            lo = V(tmin(lo.x, tmin(a.x - r.x, b.x - r2.x)), tmin(lo.y, tmin(a.y - r.y, b.y - r2.y)), tmin(lo.z, tmin(a.z - r.z, b.z - r2.z))); hi = V(tmax(hi.x, tmax(a.x + r.x, b.x + r2.x)), tmax(hi.y, tmax(a.y + r.y, b.y + r2.y)), tmax(hi.z, tmax(a.z + r.z, b.z + r2.z))); }
        float pad = h * 2.5f + disp * 2; lo = lo - V(pad, pad, pad); hi = hi + V(pad, pad, pad); int nx = (int)((hi.x - lo.x) / h) + 2, ny = (int)((hi.y - lo.y) / h) + 2, nz = (int)((hi.z - lo.z) / h) + 2;
        std::vector<float> f((size_t)nx * ny * nz); std::vector<int> id((size_t)nx * ny * nz, -1); auto at = [&](int x, int y, int z) { return (size_t)(z * ny + y) * nx + x; }; const int B = 4;
        for (int z0 = 0; z0 < nz; z0 += B) for (int y0 = 0; y0 < ny; y0 += B) for (int x0 = 0; x0 < nx; x0 += B) {   // far from the surface one sample does for a whole block
            int x1 = tmin(nx, x0 + B), y1 = tmin(ny, y0 + B), z1 = tmin(nz, z0 + B); float dc = eval(lo + V(x0 + 1.5f, y0 + 1.5f, z0 + 1.5f) * h); bool far_ = fabsf(dc) > h * 2.6f * 2.4f + disp;
            for (int z = z0; z < z1; z++) for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) f[at(x, y, z)] = far_ ? dc : eval(lo + V((float)x, (float)y, (float)z) * h); }
        SMesh& m = lod[L]; m.v.clear(); m.ix.clear();
        for (int z = 0; z < nz - 1; z++) for (int y = 0; y < ny - 1; y++) for (int x = 0; x < nx - 1; x++) {
            float c[8]; int in = 0; for (int i = 0; i < 8; i++) { c[i] = f[at(x + (i & 1), y + ((i >> 1) & 1), z + (i >> 2))]; if (c[i] < 0) in++; } if (in == 0 || in == 8) continue;
            vec3 s = V(0, 0, 0); int n = 0; static const u8 E[12][2] = { {0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7} };
            for (auto& e : E) { float a = c[e[0]], b = c[e[1]]; if ((a < 0) == (b < 0)) continue; float t = a / (a - b); vec3 pa = V((float)(e[0] & 1), (float)((e[0] >> 1) & 1), (float)(e[0] >> 2)), pb = V((float)(e[1] & 1), (float)((e[1] >> 1) & 1), (float)(e[1] >> 2)); s += pa + (pb - pa) * t; n++; }
            SVert v; v.p = lo + (V((float)x, (float)y, (float)z) + s * (1.0f / n)) * h; float g = h * 0.35f;
            auto grad = [&](vec3 p) { return V(eval(p + V(g, 0, 0)) - eval(p - V(g, 0, 0)), eval(p + V(0, g, 0)) - eval(p - V(0, g, 0)), eval(p + V(0, 0, g)) - eval(p - V(0, 0, g))); };
            v.n = norm(grad(v.p)); v.p = v.p - v.n * clampf(eval(v.p), -h * 0.5f, h * 0.5f); v.n = norm(grad(v.p));   // slide it onto the real surface
            float bd[16]; for (float& q : bd) q = 1e6f; int mt; eval(v.p, &mt, bd); v.mat = (u8)mt; int i0 = 0, i1 = 0; for (int i = 1; i < 16; i++) if (bd[i] < bd[i0]) i0 = i; float d1 = 1e6f; for (int i = 0; i < 16; i++) if (i != i0 && bd[i] < d1) { d1 = bd[i]; i1 = i; }
            v.b0 = (u8)i0; v.b1 = (u8)i1; v.w = clampf(0.5f + 0.5f * (d1 - bd[i0]) / bk, 0, 1); if (d1 > 1e5f) { v.b1 = v.b0; v.w = 1; }
            float oc = 0, st = cell[0] * 1.7f; for (int i = 1; i <= 4; i++) { float r = st * i * i * 0.6f + st * 0.5f; oc += clampf((r - eval(v.p + v.n * r)) / r, 0, 1) * (0.40f - 0.06f * i); } v.occ = (u8)(clampf(oc * 1.25f, 0, 1) * 127);
            v.loc = packLoc((v.p - mo) * mk, 1); id[at(x, y, z)] = (int)m.v.size(); m.v.push_back(v);
        }
        auto quad = [&](int a, int b, int c, int d, bool fl) { if (a < 0 || b < 0 || c < 0 || d < 0) return; u32 q[6] = { (u32)a, (u32)b, (u32)c, (u32)a, (u32)c, (u32)d }; if (fl) { std::swap(q[1], q[2]); std::swap(q[4], q[5]); } m.ix.insert(m.ix.end(), q, q + 6); };
        for (int z = 1; z < nz - 1; z++) for (int y = 1; y < ny - 1; y++) for (int x = 1; x < nx - 1; x++) { bool s = f[at(x, y, z)] < 0;
            if (s != (f[at(x + 1, y, z)] < 0)) quad(id[at(x, y - 1, z - 1)], id[at(x, y, z - 1)], id[at(x, y, z)], id[at(x, y - 1, z)], !s);
            if (s != (f[at(x, y + 1, z)] < 0)) quad(id[at(x - 1, y, z - 1)], id[at(x - 1, y, z)], id[at(x, y, z)], id[at(x, y, z - 1)], !s);
            if (s != (f[at(x, y, z + 1)] < 0)) quad(id[at(x - 1, y - 1, z)], id[at(x, y - 1, z)], id[at(x, y, z)], id[at(x - 1, y, z)], !s); }
        if (L < 2) {   // cut the triangles where one material meets another, so a tooth meets its gum along a curve and not a staircase
            std::vector<u32> ox; ox.swap(m.ix); std::unordered_map<u64, u32> cuts; auto matAt = [&](vec3 p) { int q; eval(p, &q); return (u8)q; };
            // two new vertices on the edge a-b, in the same place: the first of a's material, the second of b's
            auto cut_ = [&](u32 a, u32 b) { bool sw = a > b; if (sw) std::swap(a, b); u64 key = (u64)a << 32 | b; auto it = cuts.find(key); if (it == cuts.end()) { SVert A = m.v[a], B = m.v[b]; float lo_ = 0, hi_ = 1; for (int i = 0; i < 7; i++) { float t = (lo_ + hi_) * 0.5f; if (matAt(A.p + (B.p - A.p) * t) == A.mat) lo_ = t; else hi_ = t; } float t = clampf(lo_, 0.03f, 0.97f);
                    SVert c = t < 0.5f ? A : B; c.p = A.p + (B.p - A.p) * t; c.n = norm(A.n + (B.n - A.n) * t); c.occ = (u8)lerpf(A.occ, B.occ, t); c.loc = packLoc((c.p - mo) * mk, 1); if (A.b0 == B.b0 && A.b1 == B.b1) c.w = lerpf(A.w, B.w, t); c.mat = A.mat; u32 n = (u32)m.v.size(); m.v.push_back(c); c.mat = B.mat; m.v.push_back(c); it = cuts.emplace(key, n).first; }
                u32 n = it->second; return sw ? std::pair<u32, u32>(n + 1, n) : std::pair<u32, u32>(n, n + 1); };
            for (size_t i = 0; i < ox.size(); i += 3) { u32 a = ox[i], b = ox[i + 1], c = ox[i + 2]; u8 ma = m.v[a].mat, mb = m.v[b].mat, mc = m.v[c].mat; if ((ma == mb && mb == mc) || (ma != mb && mb != mc && ma != mc)) { u32 q[3] = { a, b, c }; m.ix.insert(m.ix.end(), q, q + 3); continue; }
                if (ma == mc) { u32 t = a; a = b; b = c; c = t; } else if (ma == mb) { u32 t = c; c = b; b = a; a = t; }   // a is the odd one out
                auto e = cut_(a, b), g = cut_(a, c); u32 q[9] = { a, e.first, g.first, e.second, b, c, e.second, c, g.second }; m.ix.insert(m.ix.end(), q, q + 9); }
        }
    }
    // moves bone i of the sculpt to run from a to b, its front (ref) towards ref; s: thickness
    BoneM pose(int i, vec3 a, vec3 b, vec3 ref, float s) const {
        const SBone& q = bn[i]; vec3 y0 = norm(q.b - q.a), z0 = norm(q.ref - y0 * dot(q.ref, y0)), x0 = cross(y0, z0), y1 = norm(b - a), z1 = ref - y1 * dot(ref, y1); if (dot(z1, z1) < 1e-6f) z1 = fabsf(y1.y) < 0.9f ? cross(y1, V(0, 1, 0)) : cross(y1, V(1, 0, 0)); z1 = norm(z1); vec3 x1 = cross(y1, z1);
        float sy = len(b - a) / tmax(len(q.b - q.a), 1e-6f); auto col = [&](float ex, float ey, float ez) { return x1 * (ex * s) + y1 * (ey * sy) + z1 * (ez * s); };
        BoneM m; m.x = col(x0.x, y0.x, z0.x); m.y = col(x0.y, y0.y, z0.y); m.z = col(x0.z, y0.z, z0.z); m.t = a - (m.x * q.a.x + m.y * q.a.y + m.z * q.a.z); return m;
    }
};

enum { SC_ARM, SC_LEG, SC_TORSO, SC_HEAD, SC_MAW, SC_TICK, SC_HEART, SC_LIVER, SC_BRAIN, SC_STOMACH, SC_MOLAR, SC_CHUNK, SC_GNAWER, SC_HAULER, SC_BROODER, SC_DIGESTER, SC_GUARDIAN, SC_MEATLING, SC_COUNT };
static Sculpt g_sc[SC_COUNT];

// lips, gums, two rows of teeth and the hole behind them. c: middle of the opening, hw/hh: half size, dz: how deep; bu, bl: the bones of the upper and lower jaw
static void sculptMouth(Sculpt& s, vec3 c, float hw, float hh, float dz, int nt, float ln, float lip, int bu, int bl) {
    auto P = [&](float a, float r, float y) { return V(c.x + sinf(a) * hw * r, y, c.z - (1 - cosf(a)) * hw * 0.75f * r); }; const float A = 1.25f; const int N = 8;
    s.cut(M_HOLE, V(c.x, c.y, c.z - dz * 0.35f), V(hw * 0.86f, hh * 0.92f, dz), lip * 0.6f);
    for (int q = 0; q < 2; q++) { s.cur = q ? bl : bu; float sg = q ? -1.0f : 1.0f;
        for (int i = 0; i < N; i++) { float a0 = -A + 2 * A * i / N, a1 = -A + 2 * A * (i + 1) / N, y0 = c.y + sg * hh * (1 - 0.30f * a0 * a0 / (A * A)), y1 = c.y + sg * hh * (1 - 0.30f * a1 * a1 / (A * A)), w = 1 + 0.35f * sinf(i * 2.4f + q); s.cone(T_RAW, P(a0, 1.0f, y0), P(a1, 1.0f, y1), lip * w, lip * (1 + 0.35f * sinf((i + 1) * 2.4f + q)), lip * 0.7f); s.cone(FLESH, P(a0, 0.86f, y0 - sg * lip * 0.35f), P(a1, 0.86f, y1 - sg * lip * 0.35f), lip * 0.75f, lip * 0.75f, lip * 0.4f); }
        for (int r = 0; r < 2; r++) { int n = r ? nt - 3 : nt; for (int i = 0; i < n; i++) { float a = -A * 0.92f + 1.84f * A * (i + 0.5f) / n, y = c.y + sg * hh * (1 - 0.30f * a * a / (A * A)) - sg * lip * 0.3f, l = ln * (0.65f + 0.6f * hashf(i, q, r, 881)) * (r ? 0.7f : 1.0f), rr = r ? 0.68f : 0.87f, w = hw / n * (0.75f + 0.3f * hashf(i, q, r, 882)); vec3 b = P(a, rr, y), t = P(a + (hashf(i, q, r, 883) - 0.5f) * 0.16f, rr * (r ? 0.95f : 1.04f), y - sg * l); s.cone(TEETH, b, (b + t) * 0.5f, w, w * 0.72f, 0); s.cone(TEETH, (b + t) * 0.5f, t, w * 0.72f, w * 0.12f, 0); } } }
    s.cur = 0;
}

static void sculptAll() {
    const vec3 Z = V(0, 0, 1), Y = V(0, 1, 0);
    { Sculpt& s = g_sc[SC_ARM]; s.cell[0] = 0.16f; s.cell[1] = 0.28f; s.cell[2] = 0.42f; s.disp = 0.05f; s.df = 1.3f; s.mk = 0.62f; s.mo = V(0, 10, 0); s.bk = 1.0f;   // 1 unit: the thickness of the arm
      s.bone(V(0, 0, 0), V(0, 8, 0), Z); s.bone(V(0, 8, 0), V(0, 15, 0), Z); s.bone(V(0, 15, 0), V(0, 17.6f, 0), Z);
      s.cur = 0; s.cone(M_OWN, V(0, -0.4f, 0), V(0, 8, 0), 0.75f, 0.55f, 0); s.ell(M_OWN, V(0.25f, 1.1f, 0), V(0.98f, 1.8f, 1.0f), 0.5f); s.ell(M_OWN, V(0.05f, 3.9f, 0.42f), V(0.78f, 2.5f, 0.72f), 0.28f); s.ell(M_OWN, V(0.12f, 3.7f, -0.48f), V(0.72f, 2.8f, 0.62f), 0.28f); s.ell(M_OWN, V(-0.45f, 5.7f, 0.05f), V(0.42f, 1.7f, 0.45f), 0.25f);
      s.cone(TEETH, V(0.1f, 6.1f, 0.62f), V(0.0f, 8.1f, 0.40f), 0.17f, 0.12f, 0.25f);   // biceps tendon
      s.cur = 1; s.cone(M_OWN, V(0, 8, 0), V(0, 15, 0), 0.56f, 0.40f, 0.3f); s.ell(M_OWN, V(0.42f, 10.2f, 0.20f), V(0.52f, 2.3f, 0.55f), 0.25f); s.ell(M_OWN, V(-0.42f, 10.5f, 0.05f), V(0.50f, 2.6f, 0.52f), 0.25f); s.ell(M_OWN, V(0.0f, 10.3f, -0.42f), V(0.48f, 2.2f, 0.42f), 0.22f); s.ell(BONE, V(0, 8.05f, -0.55f), V(0.38f, 0.55f, 0.34f), 0.2f);
      s.cut(FLESH, V(-0.40f, 12.6f, -0.42f), V(0.34f, 1.25f, 0.40f), 0.12f); s.cone(BONE, V(-0.16f, 11.3f, -0.24f), V(-0.16f, 13.9f, -0.22f), 0.20f, 0.17f, 0.05f);   // a wound down to the bone
      for (int i = 0; i < 3; i++) s.cone(TEETH, V((i - 1) * 0.22f, 12.4f, 0.36f), V((i - 1) * 0.30f, 15.6f, 0.34f), 0.12f, 0.09f, 0.16f); s.cone(VEIN, V(0.75f, 8.8f, 0.45f), V(0.42f, 11.5f, 0.66f), 0.13f, 0.12f, 0.1f); s.cone(VEIN, V(0.42f, 11.5f, 0.66f), V(0.46f, 14.8f, 0.24f), 0.12f, 0.09f, 0.1f);
      s.cur = 2; s.ell(M_OWN, V(0, 15.1f, 0), V(0.60f, 0.70f, 0.42f), 0.3f); s.ell(M_OWN, V(0, 16.5f, 0), V(1.02f, 1.35f, 0.40f), 0.35f); s.ell(M_OWN, V(0.72f, 16.1f, 0.20f), V(0.45f, 0.95f, 0.38f), 0.25f); s.cut(M_OWN, V(0, 16.7f, 0.62f), V(0.50f, 0.8f, 0.34f), 0.2f);
      for (int i = 0; i < 4; i++) { float x = (i - 1.5f) * 0.60f, dy = 0.30f * (1 - fabsf(i - 1.4f) * 0.8f), x2 = (i - 1.5f) * 0.72f, x3 = (i - 1.5f) * 0.80f; vec3 a = V(x, 17.4f + dy, 0), b = V(x2, 19.5f + dy, 0), c = V(x3, 21.3f + dy, 0);
          s.bone(a, b, Z); s.bone(b, c, Z); s.cur = 2; s.cone(TEETH, V(x * 0.55f, 15.6f, -0.34f), a - V(0, 0, 0.26f), 0.08f, 0.11f, 0.12f);
          s.cur = 3 + i * 2; s.ell(M_OWN, a - V(0, 0, 0.08f), V(0.33f, 0.36f, 0.34f), 0.2f); s.cone(M_OWN, a, b, 0.27f, 0.22f, 0.15f); s.cur++; s.ell(M_OWN, b - V(0, 0, 0.05f), V(0.29f, 0.32f, 0.29f), 0.12f); s.cone(M_OWN, b, c, 0.22f, 0.20f, 0.1f); s.cone(BONE, c - V(0, 0.25f, 0.03f), c + V(0, 0.75f, 0.06f), 0.22f, 0.15f, 0.04f); s.cone(BONE, c + V(0, 0.75f, 0.06f), c + V(0, 1.55f, 0.42f), 0.15f, 0.025f, 0.03f); }
      vec3 a = V(0.85f, 16.0f, 0.1f), b = V(1.75f, 17.4f, 0.25f), c = V(2.15f, 18.8f, 0.35f); s.bone(a, b, Z); s.bone(b, c, Z); s.cur = 11; s.cone(M_OWN, a, b, 0.36f, 0.27f, 0.25f); s.cur = 12; s.ell(M_OWN, b, V(0.33f, 0.36f, 0.32f), 0.12f); s.cone(M_OWN, b, c, 0.26f, 0.22f, 0.1f); s.cone(BONE, c - V(0.05f, 0.2f, 0), c + V(0.1f, 1.3f, 0.35f), 0.22f, 0.03f, 0.04f); }

    { Sculpt& s = g_sc[SC_LEG]; s.cell[0] = 0.17f; s.cell[1] = 0.29f; s.cell[2] = 0.44f; s.disp = 0.05f; s.df = 1.2f; s.mk = 0.62f; s.mo = V(0, 6, 0); s.bk = 1.0f;
      s.bone(V(0, 0, 0), V(0, 6, 0), Z); s.bone(V(0, 6, 0), V(0, 12, 0), Z); s.bone(V(0, 12.2f, 0), V(0, 12.8f, 2.6f), V(0, -1, 0));
      s.cur = 0; s.cone(M_OWN, V(0, -0.3f, 0), V(0, 6, 0), 0.95f, 0.62f, 0); s.ell(M_OWN, V(0.35f, 2.6f, 0.45f), V(0.62f, 2.7f, 0.62f), 0.25f); s.ell(M_OWN, V(-0.35f, 2.9f, 0.42f), V(0.60f, 2.6f, 0.62f), 0.25f); s.ell(M_OWN, V(0.05f, 2.4f, -0.55f), V(0.80f, 2.7f, 0.62f), 0.3f); s.cone(TEETH, V(0, 4.6f, 0.75f), V(0, 6.0f, 0.68f), 0.22f, 0.18f, 0.25f);
      s.cur = 1; s.ell(BONE, V(0, 6.05f, 0.62f), V(0.42f, 0.55f, 0.28f), 0.15f); s.cone(M_OWN, V(0, 6, 0), V(0, 12, 0), 0.58f, 0.40f, 0.35f); s.ell(M_OWN, V(0.30f, 8.1f, -0.42f), V(0.48f, 1.9f, 0.55f), 0.22f); s.ell(M_OWN, V(-0.32f, 7.9f, -0.42f), V(0.48f, 1.8f, 0.55f), 0.22f); s.cone(BONE, V(0.05f, 6.9f, 0.40f), V(0.02f, 11.6f, 0.28f), 0.19f, 0.16f, 0.08f); s.cone(TEETH, V(0, 9.6f, -0.52f), V(0, 12.4f, -0.40f), 0.17f, 0.17f, 0.2f); s.cone(VEIN, V(-0.45f, 7.4f, 0.30f), V(-0.35f, 11.8f, 0.10f), 0.12f, 0.10f, 0.1f);
      s.cur = 2; s.ell(M_OWN, V(0, 12.1f, 0), V(0.55f, 0.55f, 0.55f), 0.3f); s.ell(M_OWN, V(0, 12.6f, -0.35f), V(0.45f, 0.42f, 0.55f), 0.3f); s.ell(M_OWN, V(0, 12.62f, 1.1f), V(0.66f, 0.40f, 1.6f), 0.35f);
      for (int i = 0; i < 5; i++) { float x = (i - 2) * 0.29f, z = 2.5f - fabsf(i - 1.0f) * 0.22f, r = i == 0 ? 0.24f : 0.17f; s.cone(M_OWN, V(x * 0.9f, 12.72f, z - 0.6f), V(x * 1.2f, 12.80f, z + 0.35f), r * 1.1f, r, 0.12f); s.cone(BONE, V(x * 1.2f, 12.76f, z + 0.30f), V(x * 1.35f, 12.98f, z + 1.05f), r * 0.85f, 0.03f, 0.03f); } }

    { Sculpt& s = g_sc[SC_TORSO]; s.cell[0] = 0.0165f; s.cell[1] = 0.029f; s.cell[2] = 0.048f; s.disp = 0.006f; s.df = 11; s.mk = 6; s.mo = V(0, 0.3f, 0); s.bk = 0.12f; s.seed = 5;   // metres; the hips at 0
      s.bone(V(0, -0.08f, 0), V(0, 0.22f, 0), Z); s.bone(V(0, 0.22f, 0), V(0, 0.58f, 0), Z); s.bone(V(0, 0.58f, 0), V(0, 0.84f, 0.02f), Z);
      s.cur = 0; s.ell(M_OWN, V(0, 0, 0), V(0.185f, 0.12f, 0.125f), 0); s.ell2(M_OWN, V(0.085f, -0.05f, -0.055f), V(0.095f, 0.10f, 0.09f), 0.04f); s.cone2(BONE, V(0.15f, 0.085f, 0.055f), V(0.165f, 0.045f, 0.075f), 0.026f, 0.020f, 0.02f); s.ell(M_OWN, V(0, 0.17f, -0.01f), V(0.125f, 0.17f, 0.085f), 0.06f);
      s.cur = 1; s.ell(M_OWN, V(0, 0.42f, 0), V(0.185f, 0.215f, 0.120f), 0.06f); s.ell2(M_OWN, V(0.155f, 0.56f, 0), V(0.085f, 0.065f, 0.075f), 0.05f); s.ell2(M_OWN, V(0.095f, 0.47f, -0.085f), V(0.085f, 0.13f, 0.05f), 0.03f); s.cone2(M_OWN, V(0.04f, 0.68f, -0.03f), V(0.17f, 0.585f, -0.02f), 0.035f, 0.045f, 0.05f);
      for (int q = -1; q <= 1; q += 2) for (int i = 0; i < 6; i++) { float y = 0.535f - i * 0.055f, w = 0.182f - fabsf(i - 2.5f) * 0.007f, wob = (hashf(i, q, 1, 71) - 0.5f) * 0.012f; vec3 p0 = V(q * 0.022f, y - 0.045f + wob, 0.128f), p1 = V(q * w * 0.62f, y - 0.030f, 0.106f), p2 = V(q * w * 1.03f, y + 0.006f, 0.012f), p3 = V(q * w * 0.60f, y + 0.035f, -0.100f); s.cone(BONE, p0, p1, 0.0125f, 0.0145f, 0.006f); s.cone(BONE, p1, p2, 0.0145f, 0.0135f, 0.006f); s.cone(BONE, p2, p3, 0.0135f, 0.011f, 0.006f); }   // ribs, showing through
      s.cone(BONE, V(0, 0.56f, 0.118f), V(0, 0.34f, 0.136f), 0.025f, 0.016f, 0.012f); s.cone2(BONE, V(0.022f, 0.585f, 0.098f), V(0.165f, 0.605f, 0.035f), 0.016f, 0.018f, 0.01f);   // breastbone and collarbones
      s.ell2(M_OWN, V(0.098f, 0.500f, 0.100f), V(0.080f, 0.045f, 0.030f), 0.02f);
      for (int i = 0; i < 9; i++) { s.cur = i < 3 ? 0 : 1; float y = 0.02f + i * 0.068f, z = -0.098f - 0.022f * sinf(i * 0.42f); s.ell(BONE, V(0, y, z), V(0.024f, 0.022f, 0.022f), 0.014f); s.cone(BONE, V(0, y, z), V(0, y - 0.014f, z - 0.034f), 0.012f, 0.006f, 0.006f); }   // backbone
      s.cur = 0; s.cut(FLESH, V(0.015f, 0.155f, 0.095f), V(0.082f, 0.115f, 0.075f), 0.025f);   // opened at the belly
      for (int i = 0; i < 9; i++) { float t0 = i * 1.05f, t1 = t0 + 1.05f; auto g = [&](float t) { return V(0.015f + 0.052f * sinf(t * 1.9f), 0.245f - t * 0.0205f, 0.066f + 0.016f * cosf(t * 2.7f)); }; s.cone(INTESTINE, g(t0), g(t1), 0.0235f, 0.021f, 0.008f); }
      s.cone2(T_RAW, V(0.085f, 0.24f, 0.082f), V(0.098f, 0.09f, 0.090f), 0.013f, 0.018f, 0.015f); s.cone(VEIN, V(-0.10f, 0.30f, 0.105f), V(-0.12f, 0.12f, 0.085f), 0.010f, 0.009f, 0.008f);
      s.cur = 2; s.cone(M_OWN, V(0, 0.58f, -0.01f), V(0, 0.84f, 0.02f), 0.060f, 0.052f, 0.05f); s.cone2(M_OWN, V(0.030f, 0.60f, 0.06f), V(0.050f, 0.80f, -0.005f), 0.018f, 0.021f, 0.018f); s.cone(GRISTLE, V(0, 0.615f, 0.052f), V(0, 0.80f, 0.060f), 0.019f, 0.021f, 0.015f); }

    { Sculpt& s = g_sc[SC_HEAD]; s.cell[0] = 0.034f; s.cell[1] = 0.075f; s.cell[2] = 0.14f; s.disp = 0.020f; s.df = 4.5f; s.mk = 2.0f; s.bk = 0.35f; s.seed = 9;   // about 1 in radius, looking along +z
      s.bone(V(0, -1, 0), V(0, 1, 0), Z); s.bone(V(0, -0.25f, -0.05f), V(0, -0.90f, 0.55f), Y);
      s.cur = 0; s.ell(M_OWN, V(0, 0.28f, -0.12f), V(0.72f, 0.72f, 0.86f), 0); s.ell(M_OWN, V(0, -0.12f, 0.20f), V(0.54f, 0.62f, 0.56f), 0.3f); s.cone(M_OWN, V(0, -0.55f, -0.22f), V(0, -1.05f, -0.28f), 0.34f, 0.30f, 0.25f);
      s.cut2(M_OWN, V(0.78f, 0.20f, 0.34f), V(0.18f, 0.32f, 0.34f), 0.2f); s.cone2(M_OWN, V(0.44f, 0.30f, 0.60f), V(0.06f, 0.29f, 0.76f), 0.10f, 0.11f, 0.14f); s.cone2(M_OWN, V(0.60f, -0.02f, 0.28f), V(0.32f, -0.13f, 0.64f), 0.12f, 0.12f, 0.14f);
      s.cone(M_OWN, V(0, 0.22f, 0.76f), V(0, -0.10f, 0.95f), 0.070f, 0.095f, 0.10f); s.ell2(M_OWN, V(0.085f, -0.15f, 0.87f), V(0.075f, 0.065f, 0.095f), 0.05f); s.cut2(M_HOLE, V(0.055f, -0.215f, 0.93f), V(0.036f, 0.060f, 0.055f), 0.02f);
      s.ell2(M_OWN, V(0.745f, 0.02f, -0.06f), V(0.055f, 0.20f, 0.13f), 0.04f); s.cut2(T_RAW, V(0.80f, 0.02f, 0.0f), V(0.055f, 0.11f, 0.06f), 0.04f);
      s.cur = 1; s.ell(M_OWN, V(0, -0.86f, 0.50f), V(0.22f, 0.16f, 0.21f), 0.2f); s.cone2(M_OWN, V(0.54f, -0.30f, 0.0f), V(0.18f, -0.84f, 0.46f), 0.13f, 0.14f, 0.18f); s.cur = 0;
      s.cut2(M_OWN, V(0.60f, -0.44f, 0.50f), V(0.17f, 0.24f, 0.26f), 0.16f);   // sunken cheeks
      s.cut2(T_RAW, V(0.30f, 0.10f, 0.80f), V(0.205f, 0.165f, 0.26f), 0.05f);  // sockets
      for (int q = -1; q <= 1; q += 2) { auto L = [&](float x, float y, float z) { return V(q * (0.30f + x), 0.10f + y, z); }; s.cone(M_OWN, L(-0.17f, 0.0f, 0.74f), L(-0.06f, 0.105f, 0.79f), 0.035f, 0.045f, 0.03f); s.cone(M_OWN, L(-0.06f, 0.105f, 0.79f), L(0.09f, 0.095f, 0.75f), 0.045f, 0.045f, 0.03f); s.cone(M_OWN, L(0.09f, 0.095f, 0.75f), L(0.19f, -0.03f, 0.62f), 0.045f, 0.035f, 0.03f);
          s.cone(T_RAW, L(-0.17f, -0.02f, 0.73f), L(-0.04f, -0.125f, 0.75f), 0.030f, 0.038f, 0.03f); s.cone(T_RAW, L(-0.04f, -0.125f, 0.75f), L(0.10f, -0.115f, 0.70f), 0.038f, 0.038f, 0.03f); s.cone(T_RAW, L(0.10f, -0.115f, 0.70f), L(0.19f, -0.04f, 0.61f), 0.038f, 0.030f, 0.03f); s.cone(M_OWN, L(-0.10f, -0.20f, 0.72f), L(0.14f, -0.19f, 0.63f), 0.030f, 0.030f, 0.05f); }   // eyelids, and the bags under them
      s.cut(M_HOLE, V(0, -0.52f, 0.62f), V(0.30f, 0.165f, 0.42f), 0.04f);
      auto lp = [&](float x, float y) { return V(x, y, 0.775f - x * x * 1.7f); };
      s.cur = 0; for (int i = 0; i < 6; i++) { float x0 = -0.30f + i * 0.10f, x1 = x0 + 0.10f; auto y = [](float x) { return -0.365f - x * x * 1.6f + 0.014f * cosf(x * 40); }; s.cone(T_RAW, lp(x0, y(x0)), lp(x1, y(x1)), 0.042f, 0.042f, 0.03f); }
      s.cur = 1; for (int i = 0; i < 6; i++) { float x0 = -0.30f + i * 0.10f, x1 = x0 + 0.10f; auto y = [](float x) { return -0.685f + x * x * 1.6f; }; s.cone(T_RAW, lp(x0, y(x0)), lp(x1, y(x1)), 0.048f, 0.048f, 0.03f); }
      for (int i = 0; i < 9; i++) { float x = (i - 4) * 0.058f, z = 0.715f - x * x * 1.9f, l = 0.10f + 0.05f * hashf(i, 1, 1, 72), sl = (hashf(i, 2, 1, 72) - 0.5f) * 0.035f; if (i != 6) { s.cur = 0; s.cone(TEETH, V(x, -0.385f - x * x, z), V(x + sl, -0.385f - x * x - l, z + 0.012f), 0.031f, 0.022f, 0); } if (i != 2) { s.cur = 1; s.cone(TEETH, V(x, -0.665f + x * x, z - 0.03f), V(x - sl, -0.665f + x * x + l * 0.85f, z - 0.025f), 0.028f, 0.020f, 0); } }
      s.ell(FLESH, V(0.02f, -0.63f, 0.46f), V(0.15f, 0.060f, 0.26f), 0.03f); s.cur = 0;
      s.cut(T_RAW, V(0.47f, -0.42f, 0.56f), V(0.13f, 0.095f, 0.20f), 0.04f); for (int i = 0; i < 3; i++) s.cone(TEETH, V(0.375f + i * 0.045f, -0.375f, 0.56f - i * 0.075f), V(0.375f + i * 0.045f, -0.465f, 0.565f - i * 0.075f), 0.034f, 0.026f, 0);   // a hole in the cheek, and the teeth behind it
      s.cut(T_RAW, V(-0.36f, 0.72f, 0.42f), V(0.20f, 0.10f, 0.24f), 0.04f); s.ell(BONE, V(-0.31f, 0.62f, 0.34f), V(0.20f, 0.17f, 0.22f), 0.02f); }   // and one down to the skull

    { Sculpt& s = g_sc[SC_MAW]; s.cell[0] = 0.040f; s.cell[1] = 0.068f; s.cell[2] = 0.115f; s.disp = 0.030f; s.df = 3.6f; s.mk = 3.2f; s.mo = V(0, 1, 0); s.bk = 0.28f; s.seed = 3;
      s.bone(V(0, 0.4f, 0), V(0, 1.6f, 0), Z); s.bone(V(0, 1.42f, -0.2f), V(0, 1.42f, 0.7f), Y); s.bone(V(0, 0.68f, -0.2f), V(0, 0.68f, 0.7f), Y);
      s.cur = 0; s.ell(M_OWN, V(0, 1.10f, -0.30f), V(0.84f, 0.70f, 0.78f), 0); s.ell(M_OWN, V(0, 0.62f, -0.25f), V(0.72f, 0.40f, 0.66f), 0.2f); s.ell(M_OWN, V(0.05f, 1.55f, -0.62f), V(0.52f, 0.38f, 0.46f), 0.2f); s.ell(FAT, V(-0.72f, 0.92f, -0.32f), V(0.27f, 0.36f, 0.46f), 0.08f); s.ell(FLESH, V(0.70f, 0.80f, -0.34f), V(0.30f, 0.36f, 0.40f), 0.08f);
      for (int i = 0; i < 4; i++) s.cone2(M_OWN, V(0.10f, 0.42f + i * 0.17f, -0.98f + 0.05f * fabsf(i - 1.5f)), V(0.80f, 0.55f + i * 0.17f, -0.35f), 0.10f, 0.12f, 0.06f);   // rolls of it
      s.cur = 1; s.ell(M_OWN, V(0, 1.46f, 0.24f), V(0.80f, 0.27f, 0.52f), 0.16f); s.cur = 2; s.ell(M_OWN, V(0, 0.62f, 0.26f), V(0.76f, 0.24f, 0.54f), 0.16f); s.ell(M_OWN, V(0.05f, 0.46f, 0.35f), V(0.50f, 0.22f, 0.36f), 0.14f); s.cur = 0;
      sculptMouth(s, V(0, 1.04f, 0.74f), 0.74f, 0.31f, 0.80f, 12, 0.27f, 0.085f, 1, 2);
      s.ell(TUMOR, V(0.46f, 1.66f, -0.42f), V(0.25f, 0.22f, 0.26f), 0.05f); s.ell(TUMOR, V(-0.34f, 1.74f, -0.20f), V(0.19f, 0.17f, 0.20f), 0.05f); s.ell(TUMOR, V(0.70f, 1.38f, -0.15f), V(0.17f, 0.15f, 0.17f), 0.04f);
      for (int i = 0; i < 7; i++) { float z = -0.20f - i * 0.14f, y = 1.88f - i * i * 0.022f; s.cone(BONE, V(0.05f, y - 0.10f, z), V(0.05f + 0.05f * sinf(i * 2.0f), y + 0.16f - i * 0.012f, z - 0.13f), 0.060f, 0.012f, 0.04f); }
      s.cur = 1; for (int k = 0; k < 5; k++) { vec3 e = V((k - 2) * 0.28f, 1.70f + (k % 2) * 0.12f, 0.20f + (k % 3) * 0.10f); s.ell(M_OWN, e - V(0, 0.03f, 0.04f), V(0.135f, 0.135f, 0.13f), 0.08f); s.cut(T_RAW, e + V(0, 0.0f, 0.06f), V(0.100f, 0.085f, 0.12f), 0.02f); } }

    { Sculpt& s = g_sc[SC_TICK]; s.cell[0] = 0.018f; s.cell[1] = 0.032f; s.cell[2] = 0.055f; s.disp = 0.010f; s.df = 14; s.mk = 7; s.bk = 0.08f; s.bone(V(0, 0, -0.15f), V(0, 0.6f, -0.15f), Z); s.bone(V(0, 0.28f, 0.10f), V(0, 0.28f, 0.45f), Y);
      s.ell(T_TICK, V(0, 0.32f, -0.16f), V(0.30f, 0.21f, 0.35f), 0); for (int i = 0; i < 5; i++) { float z = -0.42f + i * 0.115f, r = 0.30f * sqrtf(tmax(0.05f, 1 - powf((z + 0.16f) / 0.36f, 2.0f))); for (int j = 0; j < 6; j++) { float a0 = j * PI / 6, a1 = a0 + PI / 6; s.cone(T_TICK, V(cosf(a0) * r, 0.32f + sinf(a0) * r * 0.72f, z), V(cosf(a1) * r, 0.32f + sinf(a1) * r * 0.72f, z), 0.030f, 0.030f, 0.02f); } } s.ell(FLESH, V(0, 0.22f, -0.14f), V(0.24f, 0.14f, 0.28f), 0.03f);
      s.cur = 1; s.ell(T_TICK, V(0, 0.36f, 0.13f), V(0.19f, 0.11f, 0.15f), 0.03f); s.ell(T_TICK, V(0, 0.28f, 0.31f), V(0.12f, 0.085f, 0.12f), 0.04f); s.cone2(T_TICK, V(0.08f, 0.27f, 0.36f), V(0.115f, 0.24f, 0.50f), 0.028f, 0.022f, 0.02f); s.cone2(TEETH, V(0.035f, 0.27f, 0.40f), V(0.065f, 0.22f, 0.50f), 0.022f, 0.016f, 0.01f); s.cone2(TEETH, V(0.065f, 0.22f, 0.50f), V(0.015f, 0.18f, 0.57f), 0.016f, 0.004f, 0.01f); s.cone(FLESH, V(0, 0.24f, 0.38f), V(0, 0.19f, 0.54f), 0.022f, 0.012f, 0.01f); s.cur = 0; s.cone2(T_TICK, V(0.17f, 0.26f, 0.18f), V(0.20f, 0.26f, -0.28f), 0.055f, 0.050f, 0.04f); }

    // organs: all of them fit a box from -1 to 1
    auto organ = [&](int i, float c, float disp, float df, float mk) -> Sculpt& { Sculpt& s = g_sc[i]; s.cell[0] = c; s.cell[1] = c * 1.8f; s.cell[2] = c * 2.8f; s.disp = disp; s.df = df; s.mk = mk; s.seed = 20 + i; s.bone(V(0, -1, 0), V(0, 1, 0), V(0, 0, 1)); return s; };
    { Sculpt& s = organ(SC_HEART, 0.052f, 0.025f, 4, 1.6f); s.cone(HEART, V(0.10f, 0.15f, 0), V(-0.12f, -0.62f, 0.10f), 0.62f, 0.34f, 0); s.ell(HEART, V(0.30f, -0.05f, 0.12f), V(0.42f, 0.55f, 0.42f), 0.1f); s.ell(HEART, V(-0.44f, 0.42f, 0.02f), V(0.32f, 0.28f, 0.34f), 0.07f); s.ell(HEART, V(0.50f, 0.46f, -0.08f), V(0.29f, 0.26f, 0.32f), 0.07f); s.cone(FAT, V(-0.52f, 0.20f, 0.38f), V(0.55f, 0.24f, 0.34f), 0.11f, 0.12f, 0.1f); s.cone(FAT, V(0.0f, 0.2f, 0.56f), V(-0.10f, -0.62f, 0.42f), 0.08f, 0.05f, 0.08f);
      s.cone(FLESH, V(0.0f, 0.45f, 0.05f), V(0.05f, 0.88f, 0.05f), 0.21f, 0.18f, 0.08f); s.cone(FLESH, V(0.05f, 0.88f, 0.05f), V(0.46f, 0.98f, -0.12f), 0.18f, 0.16f, 0.06f); s.cutc(M_HOLE, V(0.46f, 0.98f, -0.12f), V(0.75f, 0.98f, -0.22f), 0.10f, 0.11f, 0.02f); s.cone(VEIN, V(-0.26f, 0.55f, 0.18f), V(-0.40f, 1.0f, 0.22f), 0.15f, 0.14f, 0.05f); s.cutc(M_HOLE, V(-0.40f, 0.98f, 0.22f), V(-0.46f, 1.2f, 0.24f), 0.085f, 0.1f, 0.02f);
      for (int i = 0; i < 5; i++) { float a = i * 0.9f - 0.9f; s.cone(VEIN, V(sinf(a) * 0.58f, 0.10f, cosf(a) * 0.50f), V(sinf(a + 0.3f) * 0.40f - 0.05f, -0.45f, cosf(a + 0.3f) * 0.42f + 0.08f), 0.045f, 0.028f, 0.04f); } }
    { Sculpt& s = organ(SC_LIVER, 0.055f, 0.03f, 3, 1.5f); s.ell(LIVER, V(-0.28f, 0, 0), V(0.70f, 0.48f, 0.62f), 0); s.ell(LIVER, V(0.46f, 0.10f, 0.12f), V(0.52f, 0.34f, 0.46f), 0.10f); s.cutc(LIVER, V(0.16f, 0.6f, 0.5f), V(0.10f, -0.2f, 0.75f), 0.07f, 0.06f, 0.06f); s.ell(PUS, V(0.12f, -0.40f, 0.36f), V(0.15f, 0.26f, 0.16f), 0.04f); s.cone(FLESH, V(0.0f, -0.35f, 0.1f), V(0.05f, -0.72f, 0.05f), 0.10f, 0.08f, 0.06f); s.cone(VEIN, V(-0.1f, -0.35f, 0.0f), V(-0.12f, -0.70f, -0.05f), 0.11f, 0.09f, 0.06f); s.cone(FAT, V(-0.85f, 0.15f, 0.2f), V(-0.4f, 0.42f, 0.25f), 0.07f, 0.08f, 0.08f); }
    { Sculpt& s = organ(SC_BRAIN, 0.050f, 0.085f, 4.6f, 1.6f); s.ridge = true; s.ell2(BRAIN, V(0.33f, 0.12f, 0.02f), V(0.44f, 0.60f, 0.86f), 0); s.ell2(BRAIN, V(0.48f, -0.18f, 0.18f), V(0.32f, 0.30f, 0.50f), 0.05f); s.ell(BRAIN, V(0, -0.42f, -0.55f), V(0.46f, 0.26f, 0.32f), 0.04f); s.cone(NERVE, V(0, -0.3f, -0.25f), V(0, -0.95f, -0.42f), 0.17f, 0.12f, 0.05f); }
    { Sculpt& s = organ(SC_STOMACH, 0.055f, 0.03f, 3, 1.5f); s.ell(STOMACH, V(-0.22f, 0.15f, 0), V(0.58f, 0.62f, 0.52f), 0); s.cone(STOMACH, V(-0.25f, -0.15f, 0), V(0.42f, -0.48f, 0.05f), 0.48f, 0.26f, 0.2f); s.cone(INTESTINE, V(0.42f, -0.48f, 0.05f), V(0.80f, -0.15f, 0.1f), 0.22f, 0.16f, 0.08f); s.cone(FLESH, V(0.05f, 0.5f, 0), V(0.15f, 1.0f, 0), 0.17f, 0.14f, 0.12f); s.cutc(M_HOLE, V(0.15f, 0.98f, 0), V(0.18f, 1.2f, 0), 0.08f, 0.09f, 0.02f); s.cone(FAT, V(-0.75f, -0.05f, 0.2f), V(0.05f, -0.70f, 0.25f), 0.09f, 0.10f, 0.08f); s.cone(VEIN, V(-0.55f, 0.45f, 0.40f), V(0.1f, -0.3f, 0.48f), 0.04f, 0.03f, 0.04f); }
    { Sculpt& s = organ(SC_MOLAR, 0.055f, 0.02f, 3, 1.4f); s.ell(TEETH, V(0, 0.35f, 0), V(0.62f, 0.42f, 0.56f), 0); for (int i = 0; i < 4; i++) s.ell(TEETH, V((i & 1) ? 0.30f : -0.30f, 0.66f, (i & 2) ? 0.26f : -0.26f), V(0.27f, 0.25f, 0.25f), 0.10f); s.cut(MARROW, V(0.12f, 0.88f, 0.05f), V(0.20f, 0.24f, 0.17f), 0.05f); s.cone2(BONE, V(0.28f, 0.1f, 0), V(0.40f, -0.92f, 0.05f), 0.28f, 0.07f, 0.12f); s.ell(FLESH, V(0.25f, -0.10f, 0.12f), V(0.34f, 0.17f, 0.34f), 0.06f); s.cone(FLESH, V(-0.38f, -0.85f, 0), V(-0.48f, -1.1f, 0.12f), 0.05f, 0.02f, 0.04f); }
    { Sculpt& s = organ(SC_CHUNK, 0.055f, 0.07f, 2.4f, 1.6f); s.ell(M_OWN, V(0, 0, 0), V(0.85f, 0.58f, 0.70f), 0); s.ell(M_OWN, V(0.35f, 0.25f, 0.2f), V(0.45f, 0.42f, 0.45f), 0.1f); s.ell(FAT, V(-0.12f, 0.46f, -0.05f), V(0.66f, 0.17f, 0.55f), 0.08f); s.cut(M_OWN, V(0.75f, -0.45f, 0.45f), V(0.35f, 0.35f, 0.35f), 0.08f); s.cone(BONE, V(-0.95f, -0.05f, 0.05f), V(0.98f, 0.05f, -0.08f), 0.20f, 0.17f, 0.05f); s.cutc(MARROW, V(0.96f, 0.05f, -0.08f), V(1.3f, 0.06f, -0.1f), 0.11f, 0.12f, 0.01f); s.cutc(MARROW, V(-0.95f, -0.05f, 0.05f), V(-1.3f, -0.06f, 0.05f), 0.12f, 0.13f, 0.01f); s.cone(SKIN, V(-0.5f, 0.60f, 0.35f), V(0.35f, 0.60f, -0.30f), 0.10f, 0.12f, 0.08f); s.cone(VEIN, V(-0.3f, -0.4f, 0.45f), V(-0.55f, -0.85f, 0.55f), 0.07f, 0.04f, 0.05f); }

    // the ones you grow. Measured like the creature itself: metres, feet at 0. Bones: body, upper jaw, lower jaw.
    auto beast = [&](int i, float c, vec3 up, vec3 lo) -> Sculpt& { Sculpt& s = g_sc[i]; s.cell[0] = c; s.cell[1] = c * 1.7f; s.cell[2] = c * 2.8f; s.disp = c * 0.7f; s.df = 7; s.mk = 5; s.mo = V(0, 0.6f, 0); s.bk = 0.14f; s.seed = 40 + i; s.bone(V(0, 0, 0), V(0, 1, 0), V(0, 0, 1)); s.bone(up, up + V(0, 0, 0.4f), V(0, 1, 0)); s.bone(lo, lo + V(0, 0, 0.4f), V(0, 1, 0)); return s; };
    { Sculpt& s = beast(SC_GNAWER, 0.022f, V(0, 0.70f, 0.2f), V(0, 0.38f, 0.2f)); s.ell(T_RAW, V(0, 0.55f, -0.05f), V(0.30f, 0.24f, 0.42f), 0); s.ell2(T_RAW, V(0.20f, 0.56f, -0.22f), V(0.17f, 0.20f, 0.25f), 0.05f); s.ell(T_DEAD, V(0, 0.70f, -0.22f), V(0.22f, 0.13f, 0.27f), 0.03f); s.ell2(T_RAW, V(0.22f, 0.52f, 0.20f), V(0.15f, 0.18f, 0.18f), 0.05f);
      s.cur = 1; s.ell(T_RAW, V(0, 0.72f, 0.38f), V(0.27f, 0.13f, 0.25f), 0.08f); s.ell2(T_DEAD, V(0.17f, 0.80f, 0.42f), V(0.10f, 0.09f, 0.10f), 0.05f); s.cut2(T_RAW, V(0.17f, 0.80f, 0.50f), V(0.075f, 0.062f, 0.08f), 0.015f); s.cur = 2; s.ell(T_RAW, V(0, 0.36f, 0.38f), V(0.25f, 0.10f, 0.25f), 0.08f); s.cur = 0; sculptMouth(s, V(0, 0.54f, 0.61f), 0.25f, 0.12f, 0.32f, 9, 0.10f, 0.036f, 1, 2);
      s.cut(FLESH, V(0, 0.90f, 0.13f), V(0.19f, 0.17f, 0.18f), 0.04f); for (int i = 0; i < 4; i++) s.cone2(BONE, V(0.03f, 0.80f, -0.08f - i * 0.10f), V(0.27f - i * 0.02f, 0.62f, -0.06f - i * 0.10f), 0.018f, 0.016f, 0.012f); s.cone(INTESTINE, V(0, 0.55f, -0.42f), V(0.05f, 0.34f, -0.60f), 0.05f, 0.03f, 0.04f); for (int i = 0; i < 6; i++) { float q = i < 3 ? 1.0f : -1.0f; s.ell(T_RAW, V(q * 0.30f, 0.5f, -0.35f + (i % 3) * 0.35f), V(0.085f, 0.085f, 0.085f), 0.04f); } }
    { Sculpt& s = beast(SC_HAULER, 0.026f, V(0, 1, 0), V(0, 1, 0)); s.ell(BONE, V(0, 1.0f, 0), V(0.47f, 0.20f, 0.47f), 0); s.cut(FLESH, V(0, 1.24f, -0.04f), V(0.38f, 0.25f, 0.36f), 0.04f); for (int i = 0; i < 12; i++) { float a = i * PI / 6 + 0.26f; s.cone(BONE, V(cosf(a) * 0.42f, 1.06f, sinf(a) * 0.42f), V(cosf(a) * 0.45f, 1.30f + 0.05f * (i & 1), sinf(a) * 0.45f), 0.032f, 0.018f, 0.03f); }
      s.ell(T_RAW, V(0, 0.88f, 0), V(0.30f, 0.12f, 0.30f), 0.05f); s.ell(T_RAW, V(0, 1.08f, 0.42f), V(0.20f, 0.15f, 0.14f), 0.05f); for (int i = 0; i < 4; i++) { float sx = (i & 1) ? 1.0f : -1.0f, sz = (i & 2) ? 1.0f : -1.0f; s.ell(T_RAW, V(sx * 0.35f, 1.0f, sz * 0.35f), V(0.11f, 0.11f, 0.11f), 0.05f); } s.cone(INTESTINE, V(-0.1f, 0.80f, 0), V(0.12f, 0.62f, 0.05f), 0.055f, 0.045f, 0.04f); s.cone(INTESTINE, V(0.12f, 0.62f, 0.05f), V(0.18f, 0.80f, -0.1f), 0.045f, 0.055f, 0.03f); }
    { Sculpt& s = beast(SC_BROODER, 0.030f, V(0, 1, 0), V(0, 1, 0)); s.ell(T_DEAD, V(0, 0.62f, -0.05f), V(0.62f, 0.45f, 0.64f), 0); for (int i = 0; i < 4; i++) { float y = 0.34f + i * 0.15f, r = 0.60f * sqrtf(1 - powf((y - 0.62f) / 0.5f, 2.0f)); for (int j = 0; j < 12; j++) { float a = j * PI / 6, b = a + PI / 6; s.cone(T_DEAD, V(cosf(a) * r, y - 0.02f, sinf(a) * r - 0.05f), V(cosf(b) * r, y - 0.02f, sinf(b) * r - 0.05f), 0.095f, 0.095f, 0.035f); } }   // folds
      s.ell(FAT, V(0.48f, 0.50f, 0.22f), V(0.22f, 0.13f, 0.20f), 0.03f); s.ell(FLESH, V(-0.50f, 0.40f, 0.05f), V(0.20f, 0.15f, 0.22f), 0.03f); s.ell(FAT, V(-0.34f, 0.68f, -0.46f), V(0.20f, 0.13f, 0.19f), 0.03f);   // split at the seams
      s.ell(FAT, V(0.32f, 0.98f, -0.25f), V(0.20f, 0.14f, 0.22f), 0.04f); s.ell(FAT, V(-0.30f, 0.98f, 0.05f), V(0.16f, 0.11f, 0.17f), 0.04f); s.ell(T_DEAD, V(0, 0.80f, 0.52f), V(0.24f, 0.22f, 0.20f), 0.12f); s.cut(FLESH, V(0, 1.12f, 0.08f), V(0.21f, 0.17f, 0.21f), 0.05f);
      for (int i = 0; i < 6; i++) { float x = (i % 2 ? 1 : -1) * 0.17f, z = 0.38f - (i / 2) * 0.32f; s.ell(FLESH, V(x, 0.22f, z), V(0.085f, 0.10f, 0.085f), 0.05f); s.cone(T_RAW, V(x, 0.15f, z), V(x * 1.05f, 0.09f, z), 0.030f, 0.024f, 0.02f); } s.cut(M_HOLE, V(0, 0.60f, -0.72f), V(0.14f, 0.13f, 0.16f), 0.05f); }
    { Sculpt& s = beast(SC_DIGESTER, 0.026f, V(0, 0.86f, 0.1f), V(0, 0.52f, 0.1f)); s.ell(STOMACH, V(0, 0.66f, -0.05f), V(0.47f, 0.41f, 0.48f), 0); s.ell(STOMACH, V(0.18f, 0.52f, -0.30f), V(0.34f, 0.30f, 0.32f), 0.08f); s.cone(FLESH, V(-0.12f, 0.95f, -0.25f), V(-0.20f, 1.28f, -0.34f), 0.11f, 0.085f, 0.08f); s.cutc(M_HOLE, V(-0.20f, 1.27f, -0.34f), V(-0.23f, 1.4f, -0.36f), 0.05f, 0.06f, 0.01f);
      for (int i = 0; i < 10; i++) { float a = i * 0.55f, b = a + 0.55f; auto g = [](float t) { return V(0.44f * cosf(t) + 0.02f, 0.34f + 0.035f * sinf(t * 5), 0.42f * sinf(t) - 0.06f); }; s.cone(INTESTINE, g(a), g(b), 0.075f + 0.012f * (i & 1), 0.075f + 0.012f * ((i + 1) & 1), 0.02f); } s.cone(FAT, V(-0.42f, 0.8f, -0.1f), V(-0.2f, 0.98f, -0.32f), 0.06f, 0.07f, 0.04f); s.cone(VEIN, V(0.38f, 0.90f, 0.05f), V(0.46f, 0.55f, 0.08f), 0.025f, 0.02f, 0.02f);
      s.cur = 1; s.ell(T_RAW, V(0, 0.90f, 0.28f), V(0.34f, 0.12f, 0.24f), 0.08f); s.ell2(T_DEAD, V(0.20f, 0.99f, 0.42f), V(0.095f, 0.09f, 0.09f), 0.05f); s.cut2(T_RAW, V(0.20f, 0.99f, 0.50f), V(0.075f, 0.062f, 0.08f), 0.015f); s.cur = 0; sculptMouth(s, V(0, 0.69f, 0.51f), 0.32f, 0.12f, 0.40f, 11, 0.085f, 0.040f, 1, 2); }
    { Sculpt& s = beast(SC_GUARDIAN, 0.027f, V(0, 1.0f, 0.1f), V(0, 0.5f, 0.1f)); s.ell(T_RAW, V(0, 0.82f, -0.10f), V(0.42f, 0.36f, 0.50f), 0); s.ell2(T_RAW, V(0.34f, 0.92f, 0.12f), V(0.23f, 0.26f, 0.28f), 0.06f); s.ell2(T_RAW, V(0.27f, 0.76f, -0.42f), V(0.21f, 0.25f, 0.24f), 0.06f); s.ell(T_DEAD, V(0, 1.10f, -0.20f), V(0.30f, 0.17f, 0.38f), 0.03f);
      for (int i = 0; i < 4; i++) s.cone2(BONE, V(0.03f, 1.14f, -0.12f - i * 0.12f), V(0.40f, 0.80f, -0.14f - i * 0.10f), 0.024f, 0.022f, 0.014f);
      s.cur = 1; s.ell(T_RAW, V(0, 1.06f, 0.36f), V(0.42f, 0.17f, 0.34f), 0.08f); s.cone2(BONE, V(0.10f, 1.18f, 0.50f), V(0.34f, 1.22f, 0.40f), 0.045f, 0.030f, 0.04f); s.ell2(T_DEAD, V(0.25f, 1.13f, 0.46f), V(0.10f, 0.09f, 0.10f), 0.05f); s.cut2(T_RAW, V(0.25f, 1.12f, 0.56f), V(0.08f, 0.062f, 0.09f), 0.015f); s.cur = 2; s.ell(T_RAW, V(0, 0.50f, 0.36f), V(0.40f, 0.14f, 0.36f), 0.08f); s.cone2(BONE, V(0.40f, 0.60f, 0.1f), V(0.18f, 0.40f, 0.64f), 0.045f, 0.040f, 0.03f); s.cur = 0;
      sculptMouth(s, V(0, 0.78f, 0.70f), 0.40f, 0.20f, 0.46f, 9, 0.20f, 0.045f, 1, 2); s.cut(FLESH, V(0, 1.18f, -0.36f), V(0.20f, 0.17f, 0.20f), 0.04f);
      for (int k = 0; k < 9; k++) { float x = ((k % 3) - 1) * 0.22f, z = -0.30f + (k / 3) * 0.24f; if (k == 1 || k == 0 || k == 2) z -= 0.18f; vec3 a = V(x, 1.10f, z), b = V(x * 1.6f, 1.52f + (k % 2) * 0.12f, z - 0.18f), m = (a + b) * 0.5f + V(0, 0, 0.05f); s.cone(TEETH, a, m, 0.065f, 0.045f, 0.03f); s.cone(TEETH, m, b, 0.045f, 0.008f, 0.01f); s.ell(T_DEAD, a, V(0.085f, 0.07f, 0.085f), 0.03f); } }
    { Sculpt& s = beast(SC_MEATLING, 0.021f, V(0, 1, 0), V(0, 1, 0)); s.ell(T_DEAD, V(0, 0.45f, 0), V(0.29f, 0.24f, 0.36f), 0); s.ell(T_DEAD, V(0, 0.34f, 0.02f), V(0.27f, 0.16f, 0.31f), 0.08f); for (int i = 0; i < 3; i++) s.cone2(T_DEAD, V(0.02f, 0.66f - i * 0.02f, 0.20f - i * 0.20f), V(0.29f, 0.36f, 0.16f - i * 0.18f), 0.045f, 0.055f, 0.03f); s.ell(FLESH, V(0, 0.46f, 0.34f), V(0.12f, 0.10f, 0.09f), 0.04f); s.cut2(M_HOLE, V(0.04f, 0.47f, 0.43f), V(0.022f, 0.032f, 0.03f), 0.01f); s.cut(M_HOLE, V(0, 0.36f, 0.35f), V(0.10f, 0.022f, 0.06f), 0.015f);
      s.cone2(T_DEAD, V(0.20f, 0.62f, 0.10f), V(0.33f, 0.70f, 0.08f), 0.05f, 0.02f, 0.03f); s.cone(T_RAW, V(0, 0.48f, -0.34f), V(0.05f, 0.58f, -0.44f), 0.03f, 0.018f, 0.02f); for (int i = 0; i < 6; i++) s.cone(FLESH, V((i & 1) ? 0.09f : -0.09f, 0.20f, 0.18f - (i / 2) * 0.15f), V((i & 1) ? 0.10f : -0.10f, 0.13f, 0.18f - (i / 2) * 0.15f), 0.034f, 0.018f, 0.02f); s.cut(T_RAW, V(0.24f, 0.52f, -0.16f), V(0.09f, 0.09f, 0.10f), 0.02f); }

    // every part at every distance, side by side on as many cores as there are
    for (auto& s : g_sc) s.cell[3] = s.cell[2] * 1.6f;
    static volatile LONG next = 0; next = 0; SYSTEM_INFO si; GetSystemInfo(&si); HANDLE th[16]; int nt = tmin(16, tmax(1, (int)si.dwNumberOfProcessors)); LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
    for (int i = 0; i < nt; i++) th[i] = CreateThread(0, 0, [](LPVOID) -> DWORD { for (;;) { LONG j = InterlockedIncrement(&next) - 1; if (j >= SC_COUNT * 4) return 0; g_sc[j % SC_COUNT].build(j / SC_COUNT); } }, 0, 0, 0);
    WaitForMultipleObjects(nt, th, TRUE, INFINITE); for (int i = 0; i < nt; i++) CloseHandle(th[i]); QueryPerformanceCounter(&b); size_t tr[4] = {}; for (auto& s : g_sc) for (int i = 0; i < 4; i++) tr[i] += s.lod[i].ix.size() / 3;
    LOG("sculpted %d parts in %.0f ms (%d, %d, %d and %d triangles)", (int)SC_COUNT, (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart, (int)tr[0], (int)tr[1], (int)tr[2], (int)tr[3]);
}
