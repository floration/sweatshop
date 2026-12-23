// geom.h - every shape in the game is made here: the voxel trunk's surface, trees, foliage pictures, axe, gloves, rocks.
#pragma once
#include "tree.h"
#include <thread>
#include <atomic>

struct Vtx { float p[3]; u32 n; float uv[2]; u32 c; };
typedef std::vector<Vtx> Mesh; struct IMesh { Mesh v; std::vector<u32> i; };
enum { M_PLAIN = 0, M_TRUNK, M_GROUND, M_STEEL, M_HAFT, M_PLAID, M_LEATHER, M_ROCK, M_CHIP, M_PAINT };   // goes in the alpha of a vertex color
static inline u32 packN(vec3 n, float w = 1) { auto k = [](float v) { return (u32)(u8)(int8_t)(clampf(v, -1, 1) * 127); }; return k(n.x) | k(n.y) << 8 | k(n.z) << 16 | k(w) << 24; }
static inline u32 mcol(float r, float g, float b, int m) { return (rgba(r, g, b, 0) & 0xffffff) | (u32)m << 24; }
static inline Vtx vt(vec3 p, vec3 n, float u, float v, u32 c, float ao = 1) { Vtx q = { { p.x, p.y, p.z }, packN(n, ao), { u, v }, c }; return q; }
static inline void tri(Mesh& m, const Vtx& a, const Vtx& b, const Vtx& c) { m.push_back(a); m.push_back(b); m.push_back(c); }
static inline void quad(Mesh& m, const Vtx& a, const Vtx& b, const Vtx& c, const Vtx& d) { tri(m, a, b, c); tri(m, a, c, d); }

// ---- surface nets over one block of samples. S(i,j,k): 0..1, wood above 0.5. VF(grid position, gradient) makes a vertex
template<class SF, class VF> static void nets(int x0, int y0, int z0, int x1, int y1, int z1, SF S, VF mk, IMesh& out) {
    const int W = x1 - x0 + 1, H = y1 - y0 + 1, D = z1 - z0 + 1; std::vector<float> s((size_t)(W + 1) * (H + 1) * (D + 1)); std::vector<int> map((size_t)W * H * D, -1); auto SI = [&](int i, int j, int k) { return ((size_t)j * (D + 1) + k) * (W + 1) + i; };
    bool any0 = false, any1 = false; for (int j = 0; j <= H; j++) for (int k = 0; k <= D; k++) for (int i = 0; i <= W; i++) { float v = S(x0 - 1 + i, y0 - 1 + j, z0 - 1 + k); s[SI(i, j, k)] = v; (v >= 0.5f ? any1 : any0) = true; } if (!any0 || !any1) return;
    for (int j = 0; j < H; j++) for (int k = 0; k < D; k++) for (int i = 0; i < W; i++) {
        float c[8]; int m = 0; for (int q = 0; q < 8; q++) { c[q] = s[SI(i + (q & 1), j + (q >> 1 & 1), k + (q >> 2))]; m |= (c[q] >= 0.5f) << q; } if (m == 0 || m == 255) continue; vec3 p = V(0, 0, 0); int n = 0;
        for (int a = 0; a < 3; a++) for (int q = 0; q < 8; q++) if (!(q >> a & 1)) { int r = q | 1 << a; if ((m >> q & 1) == (m >> r & 1)) continue; float t = (0.5f - c[q]) / (c[r] - c[q]); vec3 e = V((float)(q & 1), (float)(q >> 1 & 1), (float)(q >> 2)); (a == 0 ? e.x : a == 1 ? e.y : e.z) += t; p += e; n++; }
        p = p * (1.0f / n); vec3 g = V((c[1] + c[3] + c[5] + c[7]) - (c[0] + c[2] + c[4] + c[6]), (c[2] + c[3] + c[6] + c[7]) - (c[0] + c[1] + c[4] + c[5]), (c[4] + c[5] + c[6] + c[7]) - (c[0] + c[1] + c[2] + c[3]));
        map[((size_t)j * D + k) * W + i] = (int)out.v.size(); out.v.push_back(mk(V(x0 - 1 + i + p.x, y0 - 1 + j + p.y, z0 - 1 + k + p.z), g));
    }
    auto MI = [&](int i, int j, int k) { return map[((size_t)j * D + k) * W + i]; }; auto face = [&](int a, int b, int c, int d, bool flip) { if (a < 0 || b < 0 || c < 0 || d < 0) return; if (flip) std::swap(b, d); const int q[6] = { a, b, c, a, c, d }; for (int e : q) out.i.push_back((u32)e); };
    for (int j = 1; j < H; j++) for (int k = 1; k < D; k++) for (int i = 1; i < W; i++) {
        bool a = s[SI(i, j, k)] >= 0.5f;
        if (a != (s[SI(i + 1, j, k)] >= 0.5f)) face(MI(i, j - 1, k - 1), MI(i, j, k - 1), MI(i, j, k), MI(i, j - 1, k), !a);
        if (a != (s[SI(i, j + 1, k)] >= 0.5f)) face(MI(i - 1, j, k - 1), MI(i - 1, j, k), MI(i, j, k), MI(i, j, k - 1), !a);
        if (a != (s[SI(i, j, k + 1)] >= 0.5f)) face(MI(i - 1, j - 1, k), MI(i, j - 1, k), MI(i, j, k), MI(i - 1, j, k), !a);
    }
}

// ---- the cut tree's own surface, kept in bricks so one blow only rebuilds what it touched
struct TreeMesh {
    static const int B = 28; int bx = 0, by = 0, bz = 0; std::vector<IMesh> br; int part = 0; IMesh all;   // part 0: whole, 1: stump, 2: log
    static u32 woodCol() { return mcol(1, 1, 1, M_TRUNK); }
    void build(const CutTree& t, int which, const int* lo, const int* hi) {
        // parting from a whole trunk: only the bricks around the break have to be made again
        bool part2 = which && part == 0 && !br.empty() && !t.breakH.empty(); float b0 = 1e9f, b1 = -1e9f; if (part2) for (float b : t.breakH) { b0 = tmin(b0, b); b1 = tmax(b1, b); }
        bool full = br.empty() || (which != part && !part2); part = which; bx = (t.nx + B) / B; by = (t.ny + B - 1) / B; bz = (t.nz + B) / B; if (full) { br.clear(); br.resize((size_t)bx * by * bz); } std::vector<int> todo;
        for (int j = 0; j < by; j++) for (int k = 0; k < bz; k++) for (int i = 0; i < bx; i++) { bool redo = false; if (part2) { float yl = t.Y((float)(j * B)) - 3 * t.vy, yh = t.Y((float)((j + 1) * B)) + 3 * t.vy; if (which == 1 ? yl > b1 : yh < b0) { IMesh& m = br[(j * bz + k) * bx + i]; m.v.clear(); m.i.clear(); continue; } redo = !(which == 1 ? yh < b0 : yl > b1); } if (!full && !redo && ((i + 1) * B + 1 < lo[0] || i * B - 1 > hi[0] || (j + 1) * B + 1 < lo[1] || j * B - 1 > hi[1] || (k + 1) * B + 1 < lo[2] || k * B - 1 > hi[2])) continue; todo.push_back((j * bz + k) * bx + i); }
        std::atomic<int> next(0); auto work = [&]() { for (int n; (n = next++) < (int)todo.size();) brick(t, todo[n]); }; std::vector<std::thread> th; if (todo.size() > 12) for (int i = 0; i < 3; i++) th.emplace_back(work); work(); for (auto& x : th) x.join();
        size_t nv = 0, ni = 0; for (auto& b : br) { nv += b.v.size(); ni += b.i.size(); } all.v.clear(); all.i.clear(); all.v.reserve(nv); all.i.reserve(ni); for (auto& b : br) { u32 o = (u32)all.v.size(); all.v.insert(all.v.end(), b.v.begin(), b.v.end()); for (u32 x : b.i) all.i.push_back(x + o); }
    }
    void brick(const CutTree& t, int n) {
        IMesh& m = br[n]; m.v.clear(); m.i.clear(); int i = n % bx, k = n / bx % bz, j = n / bx / bz; const int nx = t.nx, ny = t.ny, nz = t.nz; const bool split = part && !t.breakH.empty();
        auto S = [&](int x, int y, int z) -> float { if (x < 0 || z < 0 || x >= nx || z >= nz) return 0; int yy = clampi(y, 0, ny - 1); float v = t.g[t.id(x, yy, z)] / 255.0f; if (split) { float d = (t.breakH[(size_t)z * nx + x] - t.Y((float)y)) / t.vy; v = tmin(v, clampf(0.5f + (part == 1 ? d : -d) * 0.5f, 0, 1)); } return v; };
        auto mk = [&](vec3 g, vec3 gr) { vec3 p = V(t.X(g.x), t.Y(g.y), t.X(g.z)); float r = sqrtf(p.x * p.x + p.z * p.z), R = t.Rat(atan2f(p.z, p.x), p.y), rel = r / tmax(R, 1e-4f); vec3 N = norm(V(-gr.x / t.vx, -gr.y / t.vy, -gr.z / t.vx)); float ao = lerpf(1.0f, lerpf(0.80f, 0.42f, smooth(0.08f, 0.9f, t.d.D)), smooth(0, 0.9f, (1 - rel) * 1.3f)); if (N.y < 0 && rel < 0.97f) ao *= 0.8f; return vt(p, N, rel, 1, woodCol(), ao); };
        nets(i * B, j * B, k * B, (i + 1) * B, tmin((j + 1) * B, ny - 1), (k + 1) * B, S, mk, m);
    }
};
// a lump that came off, still in the tree's coordinates so its rings and bark stay where they were
static void pieceMesh(const CutTree& t, const Piece& c, IMesh& m) {
    const int A = c.n[0], B = c.n[1], C = c.n[2]; auto S = [&](int x, int y, int z) -> float { return x < 0 || y < 0 || z < 0 || x >= A || y >= B || z >= C ? 0 : c.g[((size_t)y * C + z) * A + x] / 255.0f; };
    auto mk = [&](vec3 g, vec3 gr) { vec3 p = V(t.X(g.x + c.lo[0]), t.Y(g.y + c.lo[1]), t.X(g.z + c.lo[2])); float rel = sqrtf(p.x * p.x + p.z * p.z) / tmax(t.Rat(atan2f(p.z, p.x), p.y), 1e-4f); return vt(p, norm(V(-gr.x / t.vx, -gr.y / t.vy, -gr.z / t.vx)), rel, 1, TreeMesh::woodCol(), 1); }; nets(-1, -1, -1, A, B, C, S, mk, m);
}
// the rest of the trunk, from the top of the voxels up
static void upperTrunk(const TreeDef& d, float y0, IMesh& m) {
    const int A = d.D > 0.8f ? 56 : 32, K = 46; for (int j = 0; j <= K; j++) { float t = j / (float)K, y = lerpf(y0, d.H * 0.985f, t * t * 0.5f + t * 0.5f); for (int i = 0; i <= A; i++) { float a = i / (float)A * 2 * PI, r = trunkRadius(d, a, y); m.v.push_back(vt(V(cosf(a) * r, y, sinf(a) * r), V(cosf(a), 0.02f, sinf(a)), 1, 1, TreeMesh::woodCol())); } }
    for (int j = 0; j < K; j++) for (int i = 0; i < A; i++) { u32 a = j * (A + 1) + i, b = a + 1, c = a + A + 1, e = c + 1; const u32 q[6] = { a, c, e, a, e, b }; for (u32 x : q) m.i.push_back(x); }
}

// ---- foliage pictures: 4 x 2 cells of 512
struct Atlas {
    static const int C = 512, W = C * 4, H = C * 2; std::vector<float> px; int ox = 0, oy = 0;   // r g b a
    enum { NEEDLE, LEAF, FERN, GRASS, REDW, ROUND, OAKL, SINGLE };
    void dab(float x, float y, vec3 c, float a) { int i = (int)x, j = (int)y; if (i < 1 || j < 1 || i >= C - 1 || j >= C - 1) return; float* p = &px[((size_t)(j + oy) * W + i + ox) * 4]; p[0] += (c.x - p[0]) * a; p[1] += (c.y - p[1]) * a; p[2] += (c.z - p[2]) * a; p[3] = p[3] + (1 - p[3]) * a; }
    // a leaf or needle: kind 0 lens, 1 round, 2 lobed, 3 straight tapering blade, 4 twig
    void leaf(float x0, float y0, float x1, float y1, float w, vec3 c, int kind) {
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 0.5f) return; dx /= l; dy /= l; float m = w + 2; int a0 = (int)(tmin(x0, x1) - m), a1 = (int)(tmax(x0, x1) + m), b0 = (int)(tmin(y0, y1) - m), b1 = (int)(tmax(y0, y1) + m);
        for (int j = b0; j <= b1; j++) for (int i = a0; i <= a1; i++) { float px0 = i + 0.5f - x0, py0 = j + 0.5f - y0, t = (px0 * dx + py0 * dy) / l, s = px0 * -dy + py0 * dx; if (t < 0 || t > 1) continue; float hw = kind == 0 ? w * powf(sinf(PI * powf(t, 0.8f)), 0.8f) : kind == 1 ? w * sqrtf(tmax(0.0f, 1 - (2 * t - 1) * (2 * t - 1))) : kind == 2 ? w * powf(sinf(PI * powf(t, 0.7f)), 0.6f) * (0.78f + 0.30f * sinf(t * 24)) : kind == 3 ? w * (1 - t) : w * (1 - 0.6f * t); float a = clampf(hw - fabsf(s) + 0.5f, 0, 1); if (a <= 0) continue; float sh = 1; if (kind < 3) sh = 0.86f + 0.22f * (s > 0) - 0.25f * expf(-s * s / 1.5f) + 0.12f * t; dab((float)i, (float)j, c * sh, a); }
    }
    void bake() {
        px.assign((size_t)W * H * 4, 0); u32 r = 991; auto R = [&](float a, float b) { return rnds(r, a, b); }; auto cell = [&](int c) { ox = c % 4 * C; oy = c / 4 * C; };
        const vec3 bark = V(0.30f, 0.23f, 0.17f);
        for (int c = 0; c < 2; c++) { // sprays: NEEDLE bristles all round, REDW lies flat like a feather
            cell(c ? REDW : NEEDLE); float nl = c ? 19.0f : 20.0f, stepN = c ? 5.0f : 3.8f; for (int s = 0; s < 22; s++) { float t = s / 22.0f, y = 505 - t * 470; int side = s & 1 ? 1 : -1; float l = (c ? 235.0f : 215.0f) * powf(1 - t, 0.75f) * (0.35f + 0.65f * smooth(0, 0.22f, t)) + 26, a = (c ? 0.62f : 0.80f) + R(-0.12f, 0.12f), x1 = 256 + side * sinf(a + 0.35f) * l, y1 = y - cosf(a + 0.35f) * l * 0.75f; leaf(256, y, x1, y1, 2.0f, bark, 4);
                for (float q = 6; q < l; q += stepN) { float f = q / l, bx = lerpf(256, x1, f), by = lerpf(y, y1, f), da = atan2f(y1 - y, x1 - 256.0f); for (int e = -1; e <= 1; e += 2) { float an = da + e * (c ? 0.95f : R(0.45f, 1.0f)), ll = nl * (0.55f + 0.45f * sinf(PI * tmin(1.0f, 0.25f + f * 0.75f))) * R(0.8f, 1.1f); vec3 g = mixv(c ? V(0.20f, 0.34f, 0.16f) : V(0.15f, 0.29f, 0.17f), c ? V(0.44f, 0.58f, 0.26f) : V(0.33f, 0.47f, 0.24f), R(0, 1) * (0.4f + 0.6f * f)); leaf(bx, by, bx + cosf(an) * ll, by + sinf(an) * ll, c ? 2.4f : 1.7f, g, 0); } } } leaf(256, 511, 256, 30, 3.4f, bark, 4);
        }
        for (int c = 0; c < 3; c++) { // leafy twigs
            cell(c == 0 ? LEAF : c == 1 ? ROUND : OAKL); for (int s = 0; s < 15; s++) { float t = (s + 0.5f) / 15, y = 505 - t * 400; int side = s & 1 ? 1 : -1; float l = lerpf(190, 80, t) * R(0.8f, 1.1f), a = R(0.5f, 1.1f), x1 = 256 + side * sinf(a) * l, y1 = y - cosf(a) * l; leaf(256, y, x1, y1, 2.2f, bark, 4);
                int n = c == 1 ? 11 : 9; for (int k = 0; k < n; k++) { float f = (k + 1.0f) / n, bx = lerpf(256, x1, f), by = lerpf(y, y1, f), an = atan2f(y1 - y, x1 - 256.0f) + (k == n - 1 ? 0 : (k & 1 ? 1 : -1) * R(0.6f, 1.2f)), ll = (c == 0 ? R(36, 50) : c == 1 ? R(21, 30) : R(38, 54)); vec3 g = mixv(c == 1 ? V(0.36f, 0.50f, 0.18f) : V(0.22f, 0.37f, 0.13f), c == 1 ? V(0.66f, 0.70f, 0.28f) : V(0.48f, 0.60f, 0.24f), R(0, 1)); leaf(bx, by, bx + cosf(an) * ll, by + sinf(an) * ll, ll * (c == 0 ? 0.24f : c == 1 ? 0.46f : 0.27f), g, c); } } leaf(256, 511, 256, 90, 3.6f, bark, 4);
        }
        cell(FERN); for (int s = 0; s < 46; s++) { float t = s / 46.0f, y = 500 - t * 480, x = 256 + 24 * sinf(t * 2.2f); int side = s & 1 ? 1 : -1; float l = 205 * powf(sinf(PI * clampf(0.16f + t * 0.84f, 0, 1)), 0.8f) + 6, a = 1.15f - t * 0.35f, x1 = x + side * sinf(a) * l, y1 = y - cosf(a) * l; int n = (int)(l / 8) + 2; for (int k = 0; k < n; k++) { float f = (k + 0.5f) / n, bx = lerpf(x, x1, f), by = lerpf(y, y1, f), da = atan2f(y1 - y, x1 - x), ll = 21 * (1 - f * 0.75f); vec3 g = mixv(V(0.20f, 0.36f, 0.12f), V(0.46f, 0.62f, 0.24f), R(0, 0.6f) + t * 0.4f); for (int e = -1; e <= 1; e += 2) leaf(bx, by, bx + cosf(da + e * 1.15f) * ll, by + sinf(da + e * 1.15f) * ll, 4.6f, g, 0); } leaf(x, y, x1, y1, 1.4f, V(0.33f, 0.42f, 0.18f), 4); } leaf(256, 511, 268, 60, 3.4f, V(0.36f, 0.36f, 0.18f), 4);
        cell(GRASS); for (int s = 0; s < 42; s++) { float x = R(150, 362), lean = (x - 256) * 0.9f + R(-60, 60), h = R(220, 480); vec3 g = mixv(V(0.26f, 0.38f, 0.14f), V(0.60f, 0.62f, 0.30f), R(0, 1)); float px0 = x, py0 = 511; for (int k = 1; k <= 7; k++) { float t = k / 7.0f, qx = x + lean * t * t, qy = 511 - h * t; leaf(px0, py0 + 1, qx, qy - 2, 5.5f * (1 - t * 0.85f), g * (0.6f + 0.4f * t), 4); px0 = qx; py0 = qy; } }
        cell(SINGLE); leaf(256, 500, 256, 12, 128, V(0.62f, 0.50f, 0.22f), 0);
    }
    // 8 bit with mips; color bleeds under the transparent parts so edges don't go dark
    void mips(std::vector<std::vector<u8>>& out) {
        std::vector<float> a = px; int w = W, h = H; for (int c = 0; c < 8; c++) { int x0 = c % 4 * C, y0 = c / 4 * C; vec3 s = V(0, 0, 0); float n = 0; for (int y = 0; y < C; y++) for (int x = 0; x < C; x++) { float* p = &a[((size_t)(y + y0) * W + x + x0) * 4]; if (p[3] > 0.5f) { s += V(p[0], p[1], p[2]); n++; } } s = s * (1 / tmax(n, 1.0f)); for (int y = 0; y < C; y++) for (int x = 0; x < C; x++) { float* p = &a[((size_t)(y + y0) * W + x + x0) * 4]; float k = clampf(p[3] * 1.5f, 0, 1); p[0] = lerpf(s.x, p[0], k); p[1] = lerpf(s.y, p[1], k); p[2] = lerpf(s.z, p[2], k); } }
        for (int l = 0; l < 8; l++) { std::vector<u8> o((size_t)w * h * 4); float boost = 1 + l * 0.10f; for (size_t i = 0; i < (size_t)w * h * 4; i++) o[i] = (u8)(clampf((i & 3) == 3 ? a[i] * boost : a[i], 0, 1) * 255 + 0.5f); out.push_back(o); int nw = w / 2, nh = h / 2; std::vector<float> b((size_t)nw * nh * 4); for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) for (int c = 0; c < 4; c++) b[((size_t)y * nw + x) * 4 + c] = 0.25f * (a[((size_t)y * 2 * w + x * 2) * 4 + c] + a[((size_t)y * 2 * w + x * 2 + 1) * 4 + c] + a[((size_t)(y * 2 + 1) * w + x * 2) * 4 + c] + a[((size_t)(y * 2 + 1) * w + x * 2 + 1) * 4 + c]); a.swap(b); w = nw; h = nh; }
    }
};
// a picture card. o: middle of its foot, up: along the twig, right: across. n: normal to shade with. Wind weight goes in alpha
static void card(Mesh& m, int cell, vec3 o, vec3 up, vec3 right, vec3 n, vec3 col, float wind) {
    const float e = 1.5f / 512; float u0 = cell % 4 / 4.0f + e / 4, u1 = u0 + 0.25f - e / 2, v0 = cell / 4 / 2.0f + e / 2, v1 = v0 + 0.5f - e; u32 a = rgba(col.x, col.y, col.z, wind * 0.6f), b = rgba(col.x, col.y, col.z, wind);
    quad(m, vt(o - right, n, u0, v1, a), vt(o + right, n, u1, v1, a), vt(o + right + up, n, u1, v0, b), vt(o - right + up, n, u0, v0, b));
}
static void cone(Mesh& m, vec3 a, vec3 b, float ra, float rb, int sides, u32 c) { vec3 d = norm(b - a), x = norm(fabsf(d.y) < 0.9f ? cross(d, V(0, 1, 0)) : cross(d, V(1, 0, 0))), y = cross(d, x); for (int i = 0; i < sides; i++) { float p = i * 2 * PI / sides, q = (i + 1) * 2 * PI / sides; vec3 n0 = x * cosf(p) + y * sinf(p), n1 = x * cosf(q) + y * sinf(q); quad(m, vt(a + n0 * ra, n0, 1, 0, c), vt(a + n1 * ra, n1, 1, 0, c), vt(b + n1 * rb, n1, 1, 0, c), vt(b + n0 * rb, n0, 1, 0, c)); } }

// ---- whole trees, one unit tall. wood: bare branches, leaf: picture cards. lod 0 near .. 2 far
// marks: where every limb begins in both lists, and where the last one ends, so they can be taken off one by one
static void crown(int sp, u32 seed, int lod, Mesh& wood, Mesh& leaf, std::vector<u32>* marks = 0) {
    auto mark = [&]() { if (marks) { marks->push_back((u32)wood.size()); marks->push_back((u32)leaf.size()); } };
    const Species& s = SPEC[sp]; u32 r = seed * 7919 + 17; auto R = [&](float a, float b) { return rnds(r, a, b); }; const u32 wc = sp == SP_BIRCH ? mcol(0.42f, 0.38f, 0.36f, M_PLAIN) : sp == SP_REDWOOD ? mcol(0.36f, 0.22f, 0.16f, M_PLAIN) : mcol(0.30f, 0.25f, 0.21f, M_PLAIN); const float dr = sp == SP_REDWOOD ? 0.020f : 0.010f;
    if (s.conifer) {
        int cell = sp == SP_REDWOOD ? Atlas::REDW : Atlas::NEEDLE, wh = lod == 0 ? 30 : lod == 1 ? 17 : 10, per = lod == 0 ? 5 : 4; vec3 tint = sp == SP_REDWOOD ? V(0.80f, 0.95f, 0.72f) : sp == SP_SPRUCE ? V(0.72f, 0.92f, 0.98f) : sp == SP_PINE ? V(1.0f, 1.0f, 0.75f) : V(0.80f, 0.95f, 0.80f);
        for (int w = 0; w < wh; w++) { float t = (w + R(0, 0.8f)) / wh, y = lerpf(s.crownBase, 0.985f, t), a0 = R(0, 6.28f); for (int k = 0; k < per; k++) { mark();
            float a = a0 + k * 2 * PI / per + R(-0.4f, 0.4f), shape = sp == SP_PINE ? powf(sinf(PI * (0.22f + 0.78f * t) * 0.98f), 0.6f) : powf(1 - t, 0.72f) * (0.55f + 0.45f * smooth(0, 0.18f, t)); float l = s.crownR * shape * R(0.75f, 1.15f) + 0.012f, dy = lerpf(-0.28f, 0.35f, t) + R(-0.12f, 0.12f); vec3 d = norm(V(cosf(a), dy, sinf(a))), o = V(0, y, 0), side = V(-sinf(a), 0, cosf(a)), up = cross(side, d); if (up.y < 0) up = -up;
            if (lod < 2) cone(wood, o, o + d * l * 0.9f, dr * 0.32f * (1 - t * 0.7f), dr * 0.05f, 3, wc); vec3 col = tint * R(0.75f, 1.12f); int nc = lod == 0 ? 3 : lod == 1 ? 1 : 0; float cs = lod == 0 ? 0.56f : lod == 1 ? 0.75f : 1.0f; auto put = [&](vec3 at, vec3 dir, float sz) { float roll = R(-0.6f, 0.6f); vec3 rt = norm(cross(dir, up)); rt = rotv(rt, dir, roll); vec3 n = norm(V(cosf(a) * 0.6f, 0.75f, sinf(a) * 0.6f) + up * 0.3f); card(leaf, cell, at, (dir - V(0, 0.18f, 0)) * sz, rt * (sz * 0.5f), n, col, 0.35f + 0.4f * t); };
            for (int c = 0; c < nc; c++) { float f = 0.22f + c * 0.24f; for (int e = -1; e <= 1; e += 2) put(o + d * (l * f), norm(d * 0.75f + side * (e * 0.75f)), l * cs * (1 - f * 0.35f)); } put(o + d * (l * (lod == 2 ? 0.05f : 0.48f)), d, l * (lod == 2 ? 1.1f : 0.66f)); if (lod == 2) put(o, norm(d + side * 0.6f), l);
        } }
        card(leaf, cell, V(0, 0.95f, 0), V(0, 0.06f, 0), V(0.012f, 0, 0), V(0, 1, 0), tint, 0.8f); card(leaf, cell, V(0, 0.95f, 0), V(0, 0.06f, 0), V(0, 0, 0.012f), V(0, 1, 0), tint, 0.8f); mark();
        if (lod == 0) for (int i = 0; i < 26; i++) { float y = R(s.crownBase * 0.35f, s.crownBase), a = R(0, 6.28f), l = s.crownR * R(0.12f, 0.45f); cone(wood, V(0, y, 0), V(cosf(a) * l, y + l * R(-0.35f, 0.1f), sinf(a) * l), dr * 0.13f, dr * 0.03f, 3, wc); }
    } else {
        int cell = sp == SP_OAK ? Atlas::OAKL : sp == SP_HICKORY ? Atlas::LEAF : Atlas::ROUND; vec3 tint = sp == SP_ASPEN ? V(1.15f, 1.05f, 0.60f) : sp == SP_BIRCH ? V(0.98f, 1.05f, 0.75f) : sp == SP_HICKORY ? V(0.95f, 1.0f, 0.75f) : V(0.80f, 0.92f, 0.70f);
        int limbs = lod == 0 ? 26 : lod == 1 ? 15 : 9, tw = lod == 0 ? 6 : lod == 1 ? 4 : 2, cards = lod == 0 ? 7 : lod == 1 ? 5 : 3; float cs = s.crownR * (lod == 0 ? 0.36f : lod == 1 ? 0.52f : 0.85f);
        for (int i = 0; i < limbs; i++) { mark();
            float t = (i + R(0, 0.7f)) / limbs, y = lerpf(s.crownBase * 0.92f, 0.93f, t), a = i * 2.399f + R(-0.4f, 0.4f), l = s.crownR * powf(sinf(PI * clampf(0.20f + t * 0.72f, 0, 1)), 0.7f) * R(0.78f, 1.1f); vec3 o = V(0, y, 0), d = norm(V(cosf(a), 0.35f + 0.7f * t + R(0, 0.3f), sinf(a))), mid = o + d * (l * 0.55f) + V(0, R(0, 0.02f), 0); if (lod < 2) cone(wood, o, mid, dr * (sp == SP_OAK ? 0.85f : 0.42f) * (1 - t * 0.6f), dr * 0.18f, lod ? 3 : 4, wc);
            for (int k = 0; k < tw; k++) { vec3 e = norm(d + V(R(-1, 1), R(-0.5f, 0.7f), R(-1, 1)) * 0.85f), q = mid + e * (l * R(0.25f, 0.65f)); if (lod < 2) cone(wood, mid, q, dr * 0.13f, dr * 0.04f, 3, wc); vec3 n = norm(q - V(0, lerpf(s.crownBase, 1, 0.42f), 0) + V(0, 0.05f, 0)); for (int c = 0; c < cards; c++) { vec3 u = norm(e * 0.5f + V(R(-1, 1), R(-0.6f, 0.9f), R(-1, 1))), rt = norm(cross(u, V(R(-1, 1), R(-1, 1), R(-1, 1)))); float z = cs * R(0.7f, 1.15f); card(leaf, cell, q - u * (z * 0.45f), u * z, rt * (z * 0.5f), norm(n + V(R(-0.4f, 0.4f), R(-0.2f, 0.4f), R(-0.4f, 0.4f))), tint * R(0.72f, 1.12f), 0.45f + 0.4f * t); } }
        }
        mark();
    }
}
static void trunkUnit(int sp, int lod, Mesh& m) { // diameter 1, height 1
    int A = lod == 0 ? 28 : lod == 1 ? 10 : 5; static const float ys[] = { -0.01f, 0, 0.004f, 0.01f, 0.02f, 0.05f, 0.12f, 0.25f, 0.45f, 0.65f, 0.82f, 0.93f, 0.985f }; int K = 13; const float f = SPEC[sp].flare; auto P = [&](int j, int i) { float a = i * 2 * PI / A, y = ys[j], r = 0.5f * powf(clampf(1 - y, 0, 1), 0.75f) * (1 + f * 2 * (0.55f + 0.32f * sinf(a * 4) + 0.18f * sinf(a * 7 + 2)) * expf(-tmax(y, 0.0f) * 110)) * (1 + 0.012f * sinf(a * 5 + y * 60) + 0.010f * sinf(a * 3 - y * 37)); return vt(V(cosf(a) * r, y, sinf(a) * r), V(cosf(a), 0.02f, sinf(a)), 1, 0, TreeMesh::woodCol(), y < 0.004f ? 0.55f : 1); };
    for (int j = 0; j + 1 < K; j++) { if (lod == 2 && j < 2) continue; for (int i = 0; i < A; i++) quad(m, P(j, i), P(j + 1, i), P(j + 1, i + 1), P(j, i + 1)); }
    if (lod < 2) { Vtx c = vt(V(0, -0.006f, 0), V(0, -1, 0), 0, 0, TreeMesh::woodCol()); for (int i = 0; i < A; i++) { Vtx a = P(0, i), b = P(0, i + 1); a.n = b.n = c.n; tri(m, c, a, b); } }   // torn off at the foot, for trees that get knocked over
}

// ---- sculpting with distance functions
template<class F, class C> static void sculpt(Mesh& out, vec3 lo, vec3 hi, float cell, F sdf, C color) {
    int nx = (int)((hi.x - lo.x) / cell) + 1, ny = (int)((hi.y - lo.y) / cell) + 1, nz = (int)((hi.z - lo.z) / cell) + 1; IMesh m; auto P = [&](vec3 g) { return lo + g * cell; };
    nets(0, 0, 0, nx, ny, nz, [&](int i, int j, int k) { return clampf(0.5f - sdf(P(V((float)i, (float)j, (float)k))) / cell * 0.4f, 0, 1); }, [&](vec3 g, vec3) { vec3 p = P(g); const float e = cell * 0.7f; vec3 n = norm(V(sdf(p + V(e, 0, 0)) - sdf(p - V(e, 0, 0)), sdf(p + V(0, e, 0)) - sdf(p - V(0, e, 0)), sdf(p + V(0, 0, e)) - sdf(p - V(0, 0, e)))); return vt(p, n, p.x, p.z, color(p)); }, m);
    for (u32 i : m.i) out.push_back(m.v[i]);
}
static inline float smin(float a, float b, float k) { float h = clampf(0.5f + 0.5f * (b - a) / k, 0, 1); return lerpf(b, a, h) - k * h * (1 - h); }
static inline float capsule(vec3 p, vec3 a, vec3 b, float r) { vec3 d = b - a, q = p - a; float t = clampf(dot(q, d) / dot(d, d), 0, 1); return len(q - d * t) - r; }

// The axe. Origin in the middle of the edge, +z is the way it cuts, +x runs down the haft to the hands, y across the blade.
static void axeHead(Mesh& m) {
    auto sdf = [](vec3 p) {
        float z = -p.z, t = clampf(z / 0.165f, 0, 1), arc = p.x * p.x * 2.6f; float hx = z < 0.075f ? lerpf(0.060f, 0.033f, smooth(0, 0.075f, z)) : 0.033f, beard = p.x > 0 ? 0.008f * (1 - smooth(0.0f, 0.06f, z)) : 0; hx += beard;
        float ty = z < 0.020f ? lerpf(0.0011f, 0.0042f, tmax(z, 0.0f) / 0.020f) : lerpf(0.0042f, 0.0175f, smooth(0.020f, 0.115f, z)); (void)t; float a = fabsf(p.y) - ty, b = fabsf(p.x) - hx, c = tmax(p.z + arc, -p.z - 0.165f); float e = 0.0045f; vec3 q = V(tmax(b + e, 0.0f), tmax(a + (z > 0.05f ? e : 0), 0.0f), tmax(c + (z > 0.1f ? e : 0), 0.0f)); float o = len(q) - (z > 0.05f ? e : 0.0f); return tmax(o, tmax(a, tmax(b, c)) - e) * 0.8f; };
    sculpt(m, V(-0.078f, -0.026f, -0.175f), V(0.082f, 0.026f, 0.006f), 0.0011f, sdf, [](vec3 p) { float z = -p.z - p.x * p.x * 2.6f; float g = z < 0.021f ? 1.0f : 0.0f; return mcol(g > 0.5f ? 0.86f : 0.30f, g > 0.5f ? 0.87f : 0.31f, g > 0.5f ? 0.88f : 0.33f, M_STEEL); });
}
static void maulHead(Mesh& m) { // a blunt wedge with a hammer's back
    auto sdf = [](vec3 p) { float z = -p.z, hx = lerpf(0.036f, 0.029f, smooth(0, 0.08f, z)), ty = z < 0.012f ? lerpf(0.0015f, 0.0062f, tmax(z, 0.0f) / 0.012f) : lerpf(0.0062f, 0.0285f, smooth(0.0f, 1.0f, (z - 0.012f) / 0.105f)), arc = p.x * p.x * 1.6f, e = 0.005f, a = fabsf(p.y) - ty, b = fabsf(p.x) - hx, c = tmax(p.z + arc, -p.z - 0.178f); vec3 q = V(tmax(b + e, 0.0f), tmax(a + (z > 0.04f ? e : 0), 0.0f), tmax(c + (z > 0.1f ? e : 0), 0.0f)); float o = len(q) - (z > 0.04f ? e : 0.0f); return tmax(o, tmax(a, tmax(b, c)) - e) * 0.7f; };
    sculpt(m, V(-0.050f, -0.038f, -0.190f), V(0.050f, 0.038f, 0.006f), 0.0014f, sdf, [](vec3 p) { float z = -p.z - p.x * p.x * 1.6f; bool g = z < 0.026f; return mcol(g ? 0.84f : 0.34f, g ? 0.85f : 0.15f, g ? 0.86f : 0.11f, g ? M_STEEL : M_PAINT); });
}
static vec3 haftAt(float L, float x) { return V(x, 0, haftZ(L, x)); }
static void axeHaft(Mesh& m, float L) {
    const int K = 40, A = 14; auto P = [&](int k, int i) { float x = lerpf(-0.045f, L, k / (float)K), t = clampf(x / L, 0, 1), a = i * 2 * PI / A; float ry = 0.0115f + 0.003f * smooth(0.8f, 1, t), rz = x < 0.05f ? 0.024f : lerpf(0.0185f, 0.0165f, t) + 0.010f * smooth(0.90f, 1.0f, t); if (k == 0 || k == K) { ry *= 0.7f; rz *= 0.7f; } vec3 n = V(0, cosf(a), sinf(a)); return vt(haftAt(L, x) + V(0, n.y * ry, n.z * rz), n, x, 0, mcol(0.72f, 0.55f, 0.36f, M_HAFT)); };
    for (int k = 0; k < K; k++) for (int i = 0; i < A; i++) quad(m, P(k, i), P(k + 1, i), P(k + 1, i + 1), P(k, i + 1)); vec3 c0 = haftAt(L, L); Vtx c = vt(c0, V(1, 0, 0), L, 0, mcol(0.80f, 0.64f, 0.44f, M_HAFT)); for (int i = 0; i < A; i++) { Vtx a = P(K, i), b = P(K, i + 1); a.n = b.n = c.n; tri(m, a, b, c); }
}
// a gloved fist round a bar that runs along x. The wrist leaves toward -z
static void glove(Mesh& m) {
    auto sdf = [](vec3 p) { float d = 1e9f; for (int f = 0; f < 4; f++) { float x = -0.036f + f * 0.0245f, r = 0.0118f - (f == 0 ? 0.0015f : 0); vec3 prev = V(x, 0.026f, -0.030f); static const float an[6] = { 0.60f, 1.35f, 2.2f, 3.0f, 3.8f, 4.4f }; for (int k = 0; k < 6; k++) { float a = an[k], R = 0.0305f - (k > 3 ? 0.004f : 0); vec3 q = V(x + 0.001f * k, cosf(a - 0.9f) * R, sinf(a - 0.9f) * R); d = smin(d, capsule(p, prev, q, r), 0.0035f); prev = q; } }
        vec3 q = p - V(0.002f, 0.012f, -0.046f); q = V(tmax(fabsf(q.x) - 0.036f, 0.0f), tmax(fabsf(q.y) - 0.012f, 0.0f), tmax(fabsf(q.z) - 0.022f, 0.0f)); d = smin(d, len(q) - 0.013f, 0.012f); d = smin(d, capsule(p, V(0.040f, 0.012f, -0.050f), V(0.044f, -0.020f, -0.010f), 0.0135f), 0.010f); d = smin(d, capsule(p, V(0.044f, -0.020f, -0.010f), V(0.022f, -0.032f, 0.016f), 0.0125f), 0.006f); d = smin(d, capsule(p, V(0, 0.012f, -0.065f), V(0, 0.010f, -0.115f), 0.029f), 0.014f); float cuff = tmax(capsule(p, V(0, 0.010f, -0.100f), V(0, 0.010f, -0.130f), 0.047f), p.z + 0.090f); d = tmin(d, cuff); return d; };
    sculpt(m, V(-0.066f, -0.062f, -0.187f), V(0.074f, 0.066f, 0.050f), 0.0032f, sdf, [](vec3 p) { float k = p.z < -0.094f ? 0.75f : 1.0f; return mcol(0.60f * k, 0.42f * k, 0.22f * k, M_LEATHER); });
}
static void rock(Mesh& m, u32 seed) { float s = (float)(seed % 97); sculpt(m, V(-1.25f, -0.9f, -1.25f), V(1.25f, 1.0f, 1.25f), 0.13f, [&](vec3 p) { vec3 q = V(p.x / 1.0f, p.y / 0.66f, p.z / 0.85f); float d = (len(q) - 0.95f) * 0.66f; d += 0.12f * sinf(p.x * 2.3f + s) * sinf(p.y * 2.9f + s * 2) + 0.10f * sinf(p.z * 3.1f + s * 3 + p.x); for (int i = 0; i < 5; i++) { float a = s + i * 1.7f; vec3 n = norm(V(cosf(a), 0.5f * sinf(a * 2.1f), sinf(a))); d = tmax(d, dot(p, n) - 0.72f); } return d; }, [](vec3) { return mcol(0.40f, 0.40f, 0.38f, M_ROCK); }); }
static void chipMesh(Mesh& m) { // a wedge of wood, half a unit each way
    vec3 p[6] = { V(-0.5f, -0.5f, -0.5f), V(0.5f, -0.5f, -0.5f), V(0.42f, -0.30f, 0.5f), V(-0.42f, -0.30f, 0.5f), V(0.45f, 0.5f, 0.0f), V(-0.45f, 0.5f, 0.0f) }; const u32 c = mcol(0.93f, 0.78f, 0.55f, M_CHIP); auto f3 = [&](int a, int b, int d) { vec3 n = norm(cross(p[b] - p[a], p[d] - p[a])); if (dot(n, p[a] + p[b] + p[d]) < 0) n = -n; tri(m, vt(p[a], n, 0, 0, c), vt(p[b], n, 1, 0, c), vt(p[d], n, 1, 1, c)); };
    f3(0, 1, 2); f3(0, 2, 3); f3(0, 1, 4); f3(0, 4, 5); f3(3, 2, 4); f3(3, 4, 5); f3(0, 3, 5); f3(1, 2, 4);
}
static void tubeUnit(Mesh& m, int A, int mat, vec3 col) { for (int k = 0; k < 6; k++) for (int i = 0; i < A; i++) { auto P = [&](int kk, int ii) { float a = ii * 2 * PI / A; return vt(V(cosf(a), kk / 6.0f, sinf(a)), V(cosf(a), 0, sinf(a)), a, kk / 6.0f, mcol(col.x, col.y, col.z, mat)); }; quad(m, P(k, i), P(k + 1, i), P(k + 1, i + 1), P(k, i + 1)); } }
static void boxMesh(Mesh& m, vec3 a, vec3 b, u32 c) { for (int f = 0; f < 6; f++) { int ax = f / 2; float s = f & 1 ? 1.0f : -1.0f; vec3 n = V(ax == 0 ? s : 0, ax == 1 ? s : 0, ax == 2 ? s : 0), u = ax == 0 ? V(0, 1, 0) : V(1, 0, 0), w = cross(n, u), mid = (a + b) * 0.5f, h = (b - a) * 0.5f; auto P = [&](float i, float j) { vec3 d = n + u * i + w * j; return vt(mid + V(d.x * h.x, d.y * h.y, d.z * h.z), n, i, j, c); }; quad(m, P(-1, -1), P(1, -1), P(1, 1), P(-1, 1)); } }
static void fernMesh(Mesh& m, u32 seed) { u32 r = seed; int n = 9; for (int i = 0; i < n; i++) { float a = i * 2 * PI / n + rnds(r, -0.3f, 0.3f), l = rnds(r, 0.7f, 1.0f), rise = rnds(r, 0.55f, 0.95f); vec3 o = V(cosf(a), 0, sinf(a)), s = V(-sinf(a), 0, cosf(a)), col = V(1, 1, 1) * rnds(r, 0.75f, 1.1f); vec3 p0 = V(0, 0, 0), p1 = o * (0.45f * l) + V(0, rise * 0.62f * l, 0), p2 = o * (0.98f * l) + V(0, rise * 0.60f * l, 0); const float w = 0.21f; float u0 = 0.502f, u1 = 0.748f; auto P = [&](vec3 p, float sg, float v, float wd) { return vt(p + s * (sg * w), norm(V(0, 1, 0) + o * 0.4f), sg < 0 ? u0 : u1, v, rgba(col.x, col.y, col.z, wd)); }; quad(m, P(p0, -1, 0.498f, 0), P(p0, 1, 0.498f, 0), P(p1, 1, 0.25f, 0.4f), P(p1, -1, 0.25f, 0.4f)); quad(m, P(p1, -1, 0.25f, 0.4f), P(p1, 1, 0.25f, 0.4f), P(p2, 1, 0.003f, 0.8f), P(p2, -1, 0.003f, 0.8f)); } }
static void grassMesh(Mesh& m, u32 seed) { u32 r = seed; for (int i = 0; i < 4; i++) { float a = i * PI / 4 + rnds(r, -0.2f, 0.2f); vec3 rt = V(cosf(a), 0, sinf(a)) * 0.5f; card(m, Atlas::GRASS, V(rnds(r, -0.2f, 0.2f), -0.02f, rnds(r, -0.2f, 0.2f)), V(rnds(r, -0.15f, 0.15f), 0.75f, rnds(r, -0.15f, 0.15f)), rt, V(0, 1, 0), V(1, 1, 1) * rnds(r, 0.7f, 1.05f), 0.9f); } }
