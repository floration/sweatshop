// fontsmith: builds the sweatshop genre font library.
// Each glyph is a stroke skeleton (skeletons.h). A style (styles.h) picks the pen, shape and effects; the glyph is
// rendered into a signed field on a fine grid, the effects are applied to the field, and the zero contour is traced
// (marching squares), simplified and written into a TrueType font. Pixel styles snap the skeleton to a cell grid
// and trace the cells exactly instead.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <thread>
#include <atomic>
#include <algorithm>
#include <unordered_map>
#include <filesystem>
#include <chrono>
#include "styles.h"
#include "skeletons.h"

namespace fs = std::filesystem;

struct V2 { float x, y; };
static inline V2 operator+(V2 a, V2 b) { return { a.x + b.x, a.y + b.y }; }
static inline V2 operator-(V2 a, V2 b) { return { a.x - b.x, a.y - b.y }; }
static inline V2 operator*(V2 a, float s) { return { a.x * s, a.y * s }; }
static inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
static inline float vlen(V2 a) { return std::sqrt(dot(a, a)); }
static inline float clamp01(float t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }

// ------------------------------------------------------------------ noise
static inline uint32_t hsh(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static inline float h01(int x, int y, uint32_t s) { return (hsh(x, y, s) & 0xFFFFFF) / 16777215.f; }
static float vnoise(float x, float y, uint32_t s) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;
    float ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
    float a = h01(ix, iy, s), b = h01(ix + 1, iy, s), c = h01(ix, iy + 1, s), d = h01(ix + 1, iy + 1, s);
    return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
}
static uint32_t strHash(const std::string& s) { uint32_t h = 2166136261u; for (char c : s) { h ^= (uint8_t)c; h *= 16777619u; } return h; }

// ------------------------------------------------------------------ skeleton parsing
struct Cmd { char t; float v[6]; };
static std::vector<Cmd> parseSk(const char* s) {
    std::vector<Cmd> out;
    const char* p = s;
    while (*p) {
        char c = *p;
        if (c == ' ' || c == ',') { p++; continue; }
        int n;
        if (c == 'M' || c == 'L') n = 2; else if (c == 'A') n = 6; else if (c == 'D') n = 1; else if (c == '|') n = 0;
        else { fprintf(stderr, "bad skeleton token '%c' in %s\n", c, s); exit(1); }
        p++;
        Cmd cm{ c, {0, 0, 0, 0, 0, 0} };
        for (int i = 0; i < n; i++) {
            while (*p == ' ' || *p == ',') p++;
            char* e; cm.v[i] = strtof(p, &e);
            if (e == p) { fprintf(stderr, "bad number in skeleton %s\n", s); exit(1); }
            p = e;
        }
        out.push_back(cm);
    }
    return out;
}

struct Path {
    std::vector<V2> p; std::vector<float> rad;
    bool dot = false, idot = false, extra = false, closed = false, freeS = false, freeE = false;
};

static float radial(float c, float s, const Style& st) {
    float ac = std::fabs(c), as = std::fabs(s);
    if (st.oct > 0) {
        float k = 2.f - st.oct, r = 1e9f;
        if (ac > 1e-6f) r = std::min(r, 1.f / ac);
        if (as > 1e-6f) r = std::min(r, 1.f / as);
        if (ac + as > 1e-6f) r = std::min(r, k / (ac + as));
        return r;
    }
    if (st.sq > 0) {
        float n = 2.f / (1.f - 0.85f * st.sq);
        float v = std::pow(ac, n) + std::pow(as, n);
        return std::pow(v, -1.f / n);
    }
    return 1.f;
}

static void samplePaths(const char* sk, const Style& st, std::vector<Path>& out) {
    std::vector<Cmd> cmds = parseSk(sk);
    Path cur;
    auto flush = [&] { if (!cur.p.empty()) out.push_back(cur); cur = Path(); };
    for (const Cmd& c : cmds) {
        if (c.t == 'M') { flush(); cur.p.push_back({ c.v[0], c.v[1] }); }
        else if (c.t == 'L') cur.p.push_back({ c.v[0], c.v[1] });
        else if (c.t == '|') flush();
        else if (c.t == 'D') { flush(); Path d; d.p.push_back({ c.v[0], 0 }); d.idot = d.dot = true; out.push_back(d); }
        else if (c.t == 'A') {
            float a0 = c.v[4], a1 = c.v[5];
            std::vector<float> angs; angs.push_back(a0);
            if (a1 > a0) { for (float a = std::floor(a0 / 5) * 5 + 5; a < a1 - 0.01f; a += 5) angs.push_back(a); }
            else { for (float a = std::ceil(a0 / 5) * 5 - 5; a > a1 + 0.01f; a -= 5) angs.push_back(a); }
            angs.push_back(a1);
            for (float a : angs) {
                float rad = a * PI / 180.f, cs = std::cos(rad), sn = std::sin(rad);
                float rr = radial(cs, sn, st);
                V2 q{ c.v[0] + c.v[2] * rr * cs, c.v[1] + c.v[3] * rr * sn };
                if (!cur.p.empty() && vlen(cur.p.back() - q) < 0.5f) continue;
                cur.p.push_back(q);
            }
        }
    }
    flush();
    for (Path& p : out) {
        if (!p.dot && p.p.size() >= 2) {
            float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
            for (V2 q : p.p) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); }
            if (x1 - x0 < 3 && y1 - y0 < 3) { p.dot = true; p.p.resize(1); }
            else p.closed = vlen(p.p.front() - p.p.back()) < 1.f;
        }
        if (p.p.size() == 1) p.dot = true;
        p.rad.assign(p.p.size(), 1.f);
    }
}

static float lcMap(float y, float xh) {
    if (y <= 0) return y;
    if (y <= 500) return y * xh / 500.f;
    return xh + (y - 500) * (750 - xh) / 250.f;
}
static float pw(float y, const float* G, const float* T) {
    int k = y <= G[1] ? 0 : (y <= G[2] ? 1 : 2);
    float t = (y - G[k]) / (G[k + 1] - G[k]);
    return T[k] + (T[k + 1] - T[k]) * t;
}
static void resample(Path& p, float step) {
    if (p.p.size() < 2) return;
    std::vector<V2> np; std::vector<float> nr;
    for (size_t i = 0; i + 1 < p.p.size(); i++) {
        V2 a = p.p[i], b = p.p[i + 1];
        int k = std::max(1, (int)std::ceil(vlen(b - a) / step));
        for (int m = 0; m < k; m++) {
            float t = (float)m / k;
            np.push_back(a + (b - a) * t);
            nr.push_back(p.rad[i] + (p.rad[i + 1] - p.rad[i]) * t);
        }
    }
    np.push_back(p.p.back()); nr.push_back(p.rad.back());
    p.p = np; p.rad = nr;
}
static float segDist(V2 q, V2 a, V2 b) {
    V2 ab = b - a; float L2 = dot(ab, ab);
    float t = L2 > 0 ? clamp01(dot(q - a, ab) / L2) : 0;
    return vlen(q - (a + ab * t));
}

// ------------------------------------------------------------------ contour tracing
// Marching squares on a field (inside > 0). Every loop keeps the inside on its right, so outer loops run
// clockwise and holes counter-clockwise, as TrueType wants.
static void march(const std::vector<float>& F, int NX, int NY, float x0, float y0, float h, std::vector<std::vector<V2>>& loops) {
    std::vector<int> nxt((size_t)2 * NX * NY, -1);
    std::vector<V2> pos((size_t)2 * NX * NY);
    for (int j = 0; j + 1 < NY; j++) for (int i = 0; i + 1 < NX; i++) {
        float v[4] = { F[j * NX + i], F[j * NX + i + 1], F[(j + 1) * NX + i + 1], F[(j + 1) * NX + i] };
        bool in[4] = { v[0] > 0, v[1] > 0, v[2] > 0, v[3] > 0 };
        if (in[0] == in[1] && in[1] == in[2] && in[2] == in[3]) continue;
        int eid[4] = { (j * NX + i) * 2, (j * NX + i + 1) * 2 + 1, ((j + 1) * NX + i) * 2, (j * NX + i) * 2 + 1 };
        V2 cn[4] = { {(float)i, (float)j}, {(float)i + 1, (float)j}, {(float)i + 1, (float)j + 1}, {(float)i, (float)j + 1} };
        int cr[4], ty[4], nc = 0;   // crossing edges in CCW order, type 1 entry 0 exit
        for (int k = 0; k < 4; k++) {
            int a = k, b = (k + 1) & 3;
            if (in[a] == in[b]) continue;
            float t = v[a] / (v[a] - v[b]);
            V2 g = cn[a] + (cn[b] - cn[a]) * t;
            pos[eid[k]] = { x0 + g.x * h, y0 + g.y * h };
            cr[nc] = eid[k]; ty[nc] = in[a] ? 0 : 1; nc++;
        }
        if (nc == 2) {
            if (ty[0] == 1) nxt[cr[0]] = cr[1]; else nxt[cr[1]] = cr[0];
        } else if (nc == 4) {
            bool cin = (v[0] + v[1] + v[2] + v[3]) * 0.25f > 0;
            for (int m = 0; m < 4; m++) if (ty[m] == 1) nxt[cr[m]] = cr[cin ? (m + 3) & 3 : (m + 1) & 3];
        }
    }
    for (size_t id = 0; id < nxt.size(); id++) {
        if (nxt[id] < 0) continue;
        std::vector<V2> L;
        int cur = (int)id;
        while (cur >= 0 && nxt[cur] >= 0) { L.push_back(pos[cur]); int t = nxt[cur]; nxt[cur] = -1; cur = t; }
        if (L.size() >= 3) loops.push_back(L);
    }
}

static std::vector<V2> simplifyLoop(const std::vector<V2>& P, float tol) {
    int n = (int)P.size();
    if (n < 5) return P;
    int far = 0; float best = -1;
    for (int i = 1; i < n; i++) { float d = dot(P[i] - P[0], P[i] - P[0]); if (d > best) { best = d; far = i; } }
    std::vector<char> keep(n, 0); keep[0] = keep[far] = 1;
    std::vector<std::pair<int, int>> st; st.push_back({ 0, far }); st.push_back({ far, n });
    while (!st.empty()) {
        auto [a, b] = st.back(); st.pop_back();
        if (b - a < 2) continue;
        V2 A = P[a], B = P[b % n];
        float md = -1; int mi = -1;
        for (int k = a + 1; k < b; k++) { float d = segDist(P[k], A, B); if (d > md) { md = d; mi = k; } }
        if (md > tol) { keep[mi] = 1; st.push_back({ a, mi }); st.push_back({ mi, b }); }
    }
    std::vector<V2> out;
    for (int i = 0; i < n; i++) if (keep[i]) out.push_back(P[i]);
    return out;
}

typedef std::vector<std::pair<int, int>> Contour;
struct TTGlyph { std::vector<Contour> c; int adv = 0; };

static void cleanContour(Contour& c) {
    bool changed = true;
    while (changed && c.size() >= 3) {
        changed = false;
        for (size_t i = 0; i < c.size() && c.size() >= 3; i++) {
            auto& a = c[(i + c.size() - 1) % c.size()]; auto& b = c[i]; auto& d = c[(i + 1) % c.size()];
            long long cx = (long long)(b.first - a.first) * (d.second - b.second) - (long long)(b.second - a.second) * (d.first - b.first);
            bool dup = (a == b);
            if (dup || cx == 0) { c.erase(c.begin() + i); changed = true; break; }
        }
    }
}
static void addLoops(std::vector<std::vector<V2>>& loops, float tol, TTGlyph& G, bool simplify) {
    for (auto& L : loops) {
        std::vector<V2> S = simplify ? simplifyLoop(L, tol) : L;
        Contour c;
        for (V2 q : S) {
            int x = (int)std::lround(q.x), y = (int)std::lround(q.y);
            if (!c.empty() && c.back().first == x && c.back().second == y) continue;
            c.push_back({ x, y });
        }
        while (c.size() > 1 && c.front() == c.back()) c.pop_back();
        cleanContour(c);
        if (c.size() < 3) continue;
        double area = 0;
        for (size_t i = 0; i < c.size(); i++) { auto& a = c[i]; auto& b = c[(i + 1) % c.size()]; area += (double)a.first * b.second - (double)b.first * a.second; }
        if (std::fabs(area) * 0.5 < 60) continue;
        G.c.push_back(c);
    }
}

// ------------------------------------------------------------------ variants
static const char* VARN[5] = { "Regular", "Bold", "Light", "Condensed", "Loose" };
struct Ev { float r, X, track, cw, ch; int dil; };
static Ev evFor(const Style& s, int v) {
    Ev e{ s.w, s.wid, 0, s.pcw, s.pch, 0 };
    if (s.pix) {
        e.X = s.wid * 0.85f;
        if (v == 1) e.dil = 1;
        if (v == 2) { e.cw *= 0.5f; e.ch *= 0.5f; }
        if (v == 3) e.X *= 0.62f;
        if (v == 4) e.track = 2 * e.cw;
        return e;
    }
    if (v == 1) { float rb = std::min(s.w * 1.55f, 72.f); if (rb < s.w + 12) rb = s.w + 12; e.r = rb; e.X = s.wid * (1 + (rb - s.w) / 320.f); }
    if (v == 2) { e.r = std::max(10.f, s.w * 0.5f); e.X = s.wid * 0.97f; }
    if (v == 3) { e.r = s.w * 0.86f; e.X = s.wid * 0.7f; }
    if (v == 4) { e.X = s.wid * 1.06f; e.track = 150; }
    return e;
}

// ------------------------------------------------------------------ pixel glyphs
static TTGlyph pixelGlyph(const Style& s, const Ev& e, std::vector<Path>& P, bool lowerClass) {
    TTGlyph G;
    float cw = e.cw, ch = e.ch;
    float G4[4] = { -200, 0, lowerClass ? s.xh : 700.f, 750 };
    float T4[4] = { -200 + ch / 2, ch / 2, G4[2] - ch / 2, 700 - ch / 2 };
    float xmin = 1e9f;
    for (Path& p : P) for (V2& q : p.p) {
        q.y = p.idot ? s.xh - ch / 2 + 2 * ch : pw(q.y, G4, T4);
        xmin = std::min(xmin, q.x);
    }
    const int W = 160, H = 160, OX = 16, OY = 64;
    std::vector<uint8_t> lit(W * H, 0);
    auto set = [&](int i, int j) { i += OX; j += OY; if (i >= 0 && i < W && j >= 0 && j < H) lit[j * W + i] = 1; };
    for (Path& p : P) {
        std::vector<std::pair<int, int>> cells;
        for (V2 q : p.p) cells.push_back({ (int)std::lround((q.x - xmin) / cw), (int)std::lround((q.y - ch / 2) / ch) });
        if (cells.size() == 1) { set(cells[0].first, cells[0].second); continue; }
        for (size_t k = 0; k + 1 < cells.size(); k++) {
            int i0 = cells[k].first, j0 = cells[k].second, i1 = cells[k + 1].first, j1 = cells[k + 1].second;
            int n = std::max(std::abs(i1 - i0), std::abs(j1 - j0));
            if (n == 0) { set(i0, j0); continue; }
            for (int m = 0; m <= n; m++) set(i0 + (int)std::lround((float)(i1 - i0) * m / n), j0 + (int)std::lround((float)(j1 - j0) * m / n));
        }
    }
    if (e.dil) for (int j = 0; j < H; j++) for (int i = W - 1; i >= 1; i--) if (lit[j * W + i - 1]) lit[j * W + i] = 1;
    if (s.slant != 0) {
        std::vector<uint8_t> sh(W * H, 0);
        for (int j = 0; j < H; j++) {
            int d = (int)std::lround((j - OY) * s.slant * (cw > 0 ? ch / cw : 1));
            for (int i = 0; i < W; i++) if (lit[j * W + i] && i + d >= 0 && i + d < W) sh[j * W + i + d] = 1;
        }
        lit.swap(sh);
    }
    int mi = W, ma = -1, mj = H, maj = -1;
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) if (lit[j * W + i]) { mi = std::min(mi, i); ma = std::max(ma, i); mj = std::min(mj, j); maj = std::max(maj, j); }
    if (ma < 0) { G.adv = (int)(3 * cw + e.track); return G; }
    G.adv = (int)std::lround((ma - mi + 2) * cw + e.track);
    auto L = [&](int i, int j) -> bool { return i >= 0 && i < W && j >= 0 && j < H && lit[j * W + i]; };
    if (s.pmode == 0) {
        // exact cell outlines: directed edges with the cell on the right, then follow them
        struct Ed { int x0, y0, x1, y1; bool used; };
        std::vector<Ed> ed;
        std::unordered_map<long long, std::vector<int>> out;
        auto key = [](int x, int y) { return (long long)(x + 1000) * 100000 + (y + 1000); };
        auto add = [&](int x0, int y0, int x1, int y1) { out[key(x0, y0)].push_back((int)ed.size()); ed.push_back({ x0, y0, x1, y1, false }); };
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) if (lit[j * W + i]) {
            if (!L(i, j + 1)) add(i, j + 1, i + 1, j + 1);
            if (!L(i + 1, j)) add(i + 1, j + 1, i + 1, j);
            if (!L(i, j - 1)) add(i + 1, j, i, j);
            if (!L(i - 1, j)) add(i, j, i, j + 1);
        }
        std::vector<std::vector<V2>> loops;
        for (size_t s0 = 0; s0 < ed.size(); s0++) {
            if (ed[s0].used) continue;
            std::vector<V2> lp;
            int cur = (int)s0;
            int sx = ed[s0].x0, sy = ed[s0].y0;
            for (int guard = 0; guard < 100000; guard++) {
                Ed& c = ed[cur]; c.used = true;
                lp.push_back({ (c.x0 - mi) * cw, (c.y0 - OY) * ch });
                if (c.x1 == sx && c.y1 == sy) break;
                int dx = c.x1 - c.x0, dy = c.y1 - c.y0;
                int pick = -1, pickScore = 99;
                for (int o : out[key(c.x1, c.y1)]) {
                    if (ed[o].used) continue;
                    int ox = ed[o].x1 - ed[o].x0, oy = ed[o].y1 - ed[o].y0;
                    int cr = dx * oy - dy * ox;
                    int score = cr < 0 ? 0 : (cr == 0 ? 1 : 2);
                    if (score < pickScore) { pickScore = score; pick = o; }
                }
                if (pick < 0) break;
                cur = pick;
            }
            if (lp.size() >= 3) loops.push_back(lp);
        }
        addLoops(loops, 0, G, false);
    } else {
        float h = std::min(cw, ch) / 8.f;
        float x0 = -2 * h, y0 = (mj - OY) * ch - 2 * h;
        int NX = (int)std::ceil(((ma - mi + 1) * cw + 4 * h) / h) + 1;
        int NY = (int)std::ceil(((maj - mj + 1) * ch + 4 * h) / h) + 1;
        std::vector<float> F((size_t)NX * NY);
        float R = 0.42f * std::min(cw, ch);
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            float X = x0 + i * h, Y = y0 + j * h;
            int ci = (int)std::floor(X / cw), cj = (int)std::floor(Y / ch);
            float f = -0.3f * std::min(cw, ch);
            if (L(ci + mi, cj + OY)) {
                float dx = X - (ci + 0.5f) * cw, dy = Y - (cj + 0.5f) * ch;
                if (s.pmode == 1) f = R - std::sqrt(dx * dx + dy * dy);
                else f = std::min(0.42f * cw - std::fabs(dx), 0.42f * ch - std::fabs(dy));
            }
            F[(size_t)j * NX + i] = f;
        }
        std::vector<std::vector<V2>> loops;
        march(F, NX, NY, x0, y0, h, loops);
        addLoops(loops, 0.3f * h, G, true);
    }
    return G;
}

// ------------------------------------------------------------------ vector glyphs
struct Seg { V2 a, b; float ra, rb; bool st, dot; };

static TTGlyph makeGlyph(const Style& s, const Ev& e, int code, uint32_t seed) {
    TTGlyph G;
    bool az = code >= 'a' && code <= 'z';
    if (code == ' ') { G.adv = (int)std::lround(s.pix ? 3 * e.cw + e.track : (220 + e.r * 0.6f) * e.X + e.track); return G; }
    const char* sk;
    if (az && s.caps) sk = SK[code - 64];
    else if (code == 'a' && (s.fx & SA)) sk = SK_A_SINGLE;
    else if (code == '0' && (s.fx & Z0)) sk = SK_ZERO_SLASH;
    else sk = SK[code - 32];
    bool lowerClass = az && s.caps != 2, lcSkel = az && s.caps == 0, small = az && s.caps == 1;

    std::vector<Path> P;
    samplePaths(sk, s, P);
    for (Path& p : P) for (V2& q : p.p) {
        if (small) { q.y *= s.xh / 700.f; q.x *= 0.88f; }
        else if (lcSkel && !p.idot) q.y = lcMap(q.y, s.xh);
        q.x *= e.X;
    }
    if (s.pix) return pixelGlyph(s, e, P, lowerClass);

    float ca = std::cos(s.nang), sa = std::sin(s.nang);
    float ex = 1, ey = 1;
    if (s.nib == 2) { ex = std::sqrt(s.nax * ca * s.nax * ca + s.nay * sa * s.nay * sa); ey = std::sqrt(s.nax * sa * s.nax * sa + s.nay * ca * s.nay * ca); }
    float r = e.r, rv = r * ey;
    float rDot = s.nib == 2 ? r * (ex + ey) * 0.55f : r;
    float G4[4] = { -200, 0, lowerClass ? s.xh : 700.f, 750 };
    float T4[4] = { -200 + rv, rv, G4[2] - rv, 750 - rv };
    for (Path& p : P) for (V2& q : p.p) {
        if (p.idot) q.y = s.xh + std::max(28.f, rDot * 0.8f) + rDot;
        else if (p.dot) q.y = pw(q.y, G4, T4) - rv + rDot;
        else q.y = pw(q.y, G4, T4);
    }

    // which stroke ends are free (not joined to another stroke)
    int NP = (int)P.size();
    std::vector<std::vector<float>> cum(NP);
    for (int k = 0; k < NP; k++) {
        cum[k].assign(P[k].p.size(), 0.f);
        for (size_t i = 1; i < P[k].p.size(); i++) cum[k][i] = cum[k][i - 1] + vlen(P[k].p[i] - P[k].p[i - 1]);
    }
    auto freeAt = [&](int k, bool atStart) -> bool {
        const Path& pp = P[k];
        V2 q = atStart ? pp.p.front() : pp.p.back();
        float tot = cum[k].back(), skip = 2.5f * r + 20, best = 1e9f;
        for (int m = 0; m < NP; m++) {
            const Path& o = P[m];
            if (o.p.size() == 1) { if (m != k) best = std::min(best, vlen(q - o.p[0])); continue; }
            for (size_t i = 0; i + 1 < o.p.size(); i++) {
                if (m == k) { float along = atStart ? cum[k][i] : tot - cum[k][i + 1]; if (along < skip) continue; }
                best = std::min(best, segDist(q, o.p[i], o.p[i + 1]));
            }
        }
        return best > r * 1.3f + 12;
    };
    for (int k = 0; k < NP; k++) if (!P[k].dot && !P[k].closed && P[k].p.size() >= 2) { P[k].freeS = freeAt(k, true); P[k].freeE = freeAt(k, false); }
    auto dirAt = [&](const Path& pp, bool atStart) -> V2 {
        V2 q = atStart ? pp.p.front() : pp.p.back();
        int n = (int)pp.p.size();
        for (int m = 1; m < n; m++) { V2 o = atStart ? pp.p[m] : pp.p[n - 1 - m]; V2 d = q - o; float L = vlen(d); if (L > 14) return d * (1 / L); }
        V2 d = q - (atStart ? pp.p[n - 1] : pp.p[0]); float L = vlen(d);
        return L > 0 ? d * (1 / L) : V2{ 0, 1 };
    };

    // tapered ends
    if (s.fx & TA) for (int k = 0; k < NP; k++) {
        Path& pp = P[k];
        if (pp.dot || pp.closed || pp.p.size() < 2) continue;
        resample(pp, 20);
        cum[k].assign(pp.p.size(), 0.f);
        for (size_t i = 1; i < pp.p.size(); i++) cum[k][i] = cum[k][i - 1] + vlen(pp.p[i] - pp.p[i - 1]);
        float tot = cum[k].back();
        if (tot < 60) continue;
        float Lt = std::min(tot * 0.45f, 220.f);
        for (size_t i = 0; i < pp.p.size(); i++) {
            float dS = pp.freeS ? cum[k][i] : 1e9f, dE = pp.freeE ? tot - cum[k][i] : 1e9f;
            float t = clamp01(std::min(dS, dE) / Lt); t = t * t * (3 - 2 * t);
            pp.rad[i] = 0.3f + 0.7f * t;
        }
    }

    // serifs, spikes, drips
    std::vector<Path> X;
    auto addExtra = [&](std::vector<V2> pts, std::vector<float> rads) { Path p; p.p = pts; p.rad = rads; p.extra = true; X.push_back(p); };
    float gInk[4] = { rv, (lowerClass ? s.xh : 700.f) - rv, 750 - rv, -200 + rv };
    for (int k = 0; k < NP; k++) {
        const Path& pp = P[k];
        if (pp.dot || pp.closed || pp.p.size() < 2) continue;
        for (int end = 0; end < 2; end++) {
            bool atStart = end == 0;
            if (!(atStart ? pp.freeS : pp.freeE)) continue;
            V2 q = atStart ? pp.p.front() : pp.p.back();
            V2 d = dirAt(pp, atStart);
            float rEnd = atStart ? pp.rad.front() : pp.rad.back();
            if (s.serif && std::fabs(d.y) > 0.55f * std::fabs(d.x)) {
                bool on = false;
                for (float g : gInk) if (std::fabs(q.y - g) < 30) on = true;
                if (on) {
                    float sg = d.y > 0 ? 1.f : -1.f;
                    if (s.serif == 1) { float L = 38 + r * 0.9f; addExtra({ {q.x - L, q.y}, {q.x + L, q.y} }, { 0.78f, 0.78f }); }
                    else {
                        float L = 46 + r * 1.0f, y0 = q.y + sg * rv * 0.15f, y1 = q.y + sg * rv * 0.75f;
                        addExtra({ {q.x, y0}, {q.x - L, y1} }, { 0.95f, 0.1f });
                        addExtra({ {q.x, y0}, {q.x + L, y1} }, { 0.95f, 0.1f });
                    }
                }
            }
            if (s.fx & SP) { float L = 30 + r * 1.6f; addExtra({ q, q + d * L }, { rEnd, 0.04f }); }
        }
    }
    if (s.fx & DR) {
        std::vector<V2> cand;
        for (const Path& pp : P) if (!pp.dot) for (V2 q : pp.p) if (q.y < rv + 6) cand.push_back(q);
        std::sort(cand.begin(), cand.end(), [](V2 a, V2 b) { return a.x < b.x; });
        float lastX = -1e9f;
        for (V2 q : cand) {
            if (q.x - lastX < 80) continue;
            lastX = q.x;
            uint32_t hh = hsh((int)q.x, code, seed);
            if ((hh & 255) < 120) continue;
            float L = 60 + ((hh >> 8) & 255) / 255.f * 190;
            addExtra({ q, {q.x, q.y - L} }, { 0.55f, 0.42f });
            addExtra({ {q.x, q.y - L} }, { 0.62f });
        }
    }
    for (Path& x : X) P.push_back(x);

    // deformations
    uint32_t gs = seed ^ (uint32_t)(code * 2654435761u);
    if (s.fx & (WO | WA)) for (Path& p : P) if (!p.dot) resample(p, 20);
    if (s.fx & WO) for (Path& p : P) for (V2& q : p.p) {
        q.x += (vnoise(q.x / 110.f, q.y / 110.f, gs) - 0.5f) * 2 * s.wob;
        q.y += (vnoise(q.x / 110.f + 31.7f, q.y / 110.f, gs + 7) - 0.5f) * 2 * s.wob;
    }
    if (s.fx & WA) {
        float ph = h01(code, 1, seed) * 2 * PI;
        for (Path& p : P) for (V2& q : p.p) q.y += 26 * std::sin(q.x * 2 * PI / 430.f + ph);
    }
    if (s.fx & BO) {
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
        for (Path& p : P) for (V2 q : p.p) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); }
        V2 c{ (x0 + x1) / 2, (y0 + y1) / 2 };
        float ang = (h01(code, 2, seed) - 0.5f) * 0.2f, dy = (h01(code, 3, seed) - 0.5f) * 96;
        float cs = std::cos(ang), sn = std::sin(ang);
        for (Path& p : P) for (V2& q : p.p) { V2 d = q - c; q = { c.x + d.x * cs - d.y * sn, c.y + d.x * sn + d.y * cs + dy }; }
    }

    // segments
    std::vector<Seg> S;
    for (const Path& p : P) {
        if (p.p.size() == 1) { float rr = p.dot ? rDot : r * p.rad[0]; S.push_back({ p.p[0], p.p[0], rr, rr, false, p.dot }); continue; }
        for (size_t i = 0; i + 1 < p.p.size(); i++) S.push_back({ p.p[i], p.p[i + 1], r * p.rad[i], r * p.rad[i + 1], !p.extra, false });
    }

    // spacing (before slant), then place and slant
    float inkL = 1e9f, inkR = -1e9f;
    for (const Seg& g : S) {
        float k = g.dot ? 1.f : ex;
        inkL = std::min({ inkL, g.a.x - g.ra * k, g.b.x - g.rb * k });
        inkR = std::max({ inkR, g.a.x + g.ra * k, g.b.x + g.rb * k });
    }
    float sb = 28 + r * 0.32f;
    float shOff = 0, shGap = 6 + r * 0.18f;
    if (s.fx & SH) shOff = 14 + r * 0.4f;
    if (s.fx & EX) shOff = 30 + r * 0.9f;
    float shift = sb - inkL;
    G.adv = (int)std::lround(inkR - inkL + 2 * sb + e.track + shOff);
    const float pivot = 330;
    for (Seg& g : S) {
        g.a.x += shift + (g.a.y - pivot) * s.slant;
        g.b.x += shift + (g.b.y - pivot) * s.slant;
    }
    float cx = (inkL + inkR) / 2 + shift;

    // field grid
    const float h = 4;
    float bx0 = 1e9f, bx1 = -1e9f, by0 = 1e9f, by1 = -1e9f;
    for (const Seg& g : S) {
        float rr = std::max(g.ra, g.rb);
        bx0 = std::min({ bx0, g.a.x - rr, g.b.x - rr }); bx1 = std::max({ bx1, g.a.x + rr, g.b.x + rr });
        by0 = std::min({ by0, g.a.y - rr, g.b.y - rr }); by1 = std::max({ by1, g.a.y + rr, g.b.y + rr });
    }
    float margin = 4 * h + ((s.fx & RO) ? s.rough : 0);
    float x0 = std::floor((bx0 - margin) / h) * h, y0 = std::floor((by0 - margin - shOff) / h) * h;
    int NX = (int)std::ceil((bx1 + margin + shOff - x0) / h) + 1, NY = (int)std::ceil((by1 + margin - y0) / h) + 1;
    std::vector<float> F((size_t)NX * NY, -1e4f);
    bool needD = (s.fx & IN) != 0;
    std::vector<float> D;
    if (needD) D.assign((size_t)NX * NY, 1e4f);
    float sgap = 8 + r * 0.22f;
    float iax = 1.f / s.nax, iay = 1.f / s.nay;
    for (const Seg& g : S) {
        float rr = std::max(g.ra, g.rb), reach = rr + 2 * h;
        int i0 = std::max(0, (int)std::floor((std::min(g.a.x, g.b.x) - reach - x0) / h));
        int i1 = std::min(NX - 1, (int)std::ceil((std::max(g.a.x, g.b.x) + reach - x0) / h));
        int j0 = std::max(0, (int)std::floor((std::min(g.a.y, g.b.y) - reach - y0) / h));
        int j1 = std::min(NY - 1, (int)std::ceil((std::max(g.a.y, g.b.y) + reach - y0) / h));
        V2 ab = g.b - g.a;
        bool stc = (s.fx & ST) && g.st && std::fabs(ab.x) > std::fabs(ab.y);
        int mode = (g.dot && s.nib == 2) ? 0 : s.nib;
        auto tf = [&](V2 v) -> V2 { return { (v.x * ca + v.y * sa) * iax, (-v.x * sa + v.y * ca) * iay }; };
        V2 tab = tf(ab);
        float L2 = dot(ab, ab), tL2 = dot(tab, tab);
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
            V2 p{ x0 + i * h, y0 + j * h };
            V2 ap = p - g.a;
            float v;
            if (mode == 0) {
                float t = L2 > 0 ? clamp01(dot(ap, ab) / L2) : 0;
                v = g.ra + (g.rb - g.ra) * t - vlen(ap - ab * t);
            } else if (mode == 2) {
                V2 tp = tf(ap);
                float t = tL2 > 0 ? clamp01(dot(tp, tab) / tL2) : 0;
                v = g.ra + (g.rb - g.ra) * t - vlen(tp - tab * t);
            } else {
                V2 o = g.a - p;
                float cand[6]; int n = 0; cand[n++] = 0; cand[n++] = 1;
                if (std::fabs(ab.x) > 1e-6f) cand[n++] = -o.x / ab.x;
                if (std::fabs(ab.y) > 1e-6f) cand[n++] = -o.y / ab.y;
                if (std::fabs(ab.x - ab.y) > 1e-6f) cand[n++] = (o.y - o.x) / (ab.x - ab.y);
                if (std::fabs(ab.x + ab.y) > 1e-6f) cand[n++] = -(o.x + o.y) / (ab.x + ab.y);
                v = -1e9f;
                for (int k = 0; k < n; k++) {
                    float t = clamp01(cand[k]);
                    float m = std::max(std::fabs(o.x + t * ab.x), std::fabs(o.y + t * ab.y));
                    v = std::max(v, g.ra + (g.rb - g.ra) * t - m);
                }
            }
            if (stc) v = std::min(v, std::fabs(p.x - (cx + (p.y - pivot) * s.slant)) - sgap);
            size_t id = (size_t)j * NX + i;
            if (v > F[id]) F[id] = v;
            if (needD) { float t = L2 > 0 ? clamp01(dot(ap, ab) / L2) : 0; float d = vlen(ap - ab * t); if (d < D[id]) D[id] = d; }
        }
    }

    // effects on the field
    if (s.fx & CL) {
        float gap = 5 + r * 0.12f;
        float base = cx - 80 + (h01(code, 5, seed) - 0.5f) * 60;
        V2 la[3], lb[3];
        for (int k = 0; k < 3; k++) { float bx = base + k * 80; la[k] = { bx - 130, 60 }; lb[k] = { bx + 130, 640 }; }
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            V2 p{ x0 + i * h, y0 + j * h };
            float m = 1e9f;
            for (int k = 0; k < 3; k++) m = std::min(m, segDist(p, la[k], lb[k]));
            float& f = F[(size_t)j * NX + i];
            f = std::min(f, m - gap);
        }
    }
    if (needD) { float wIn = 3 + r * 0.18f; for (size_t id = 0; id < F.size(); id++) F[id] = std::min(F[id], D[id] - wIn); }
    if (s.fx & OU) { float t = 5 + r * 0.38f; for (float& f : F) f = std::min(f, t - f); }
    if (s.fx & (RO | DI)) for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
        float X = x0 + i * h, Y = y0 + j * h;
        float& f = F[(size_t)j * NX + i];
        if (f < -60) continue;
        if (s.fx & RO) {
            float n = 0.7f * vnoise(X / 36.f, Y / 36.f, seed) + 0.3f * vnoise(X / 12.f, Y / 12.f, seed + 3);
            f += s.rough * (n - 0.5f) * 2;
        }
        if (s.fx & DI) {
            float n = vnoise(X / 18.f, Y / 18.f, seed + 11);
            if (n > s.dist) f = std::min(f, (s.dist - n) * 400);
        }
    }
    if (s.fx & (SH | EX)) {
        std::vector<float> G0 = F;
        int steps = (s.fx & EX) ? std::max(1, (int)std::lround(shOff / h)) : 1;
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            float fs = -1e4f;
            for (int k = 1; k <= steps; k++) {
                int o = (int)std::lround(shOff * k / steps / h);
                int si = i - o, sj = j + o;
                if (si >= 0 && sj < NY) fs = std::max(fs, G0[(size_t)sj * NX + si]);
            }
            float g0 = G0[(size_t)j * NX + i];
            F[(size_t)j * NX + i] = std::max(g0, std::min(fs, -(g0 + shGap)));
        }
    }
    if (s.fx & SC) for (int j = 0; j < NY; j++) {
        float Y = y0 + j * h;
        if (Y >= s.scL) continue;
        float dd = std::fabs(Y - s.scO - s.scP * std::round((Y - s.scO) / s.scP)) - s.scG / 2;
        for (int i = 0; i < NX; i++) { float& f = F[(size_t)j * NX + i]; f = std::min(f, dd); }
    }

    std::vector<std::vector<V2>> loops;
    march(F, NX, NY, x0, y0, h, loops);
    addLoops(loops, 0.35f * h, G, true);
    return G;
}

// ------------------------------------------------------------------ TrueType writer
struct Bin {
    std::vector<uint8_t> b;
    void u8(int v) { b.push_back((uint8_t)(v & 255)); }
    void u16(int v) { u8(v >> 8); u8(v); }
    void u32(uint32_t v) { u16((int)(v >> 16)); u16((int)(v & 0xFFFF)); }
    void tag(const char* t) { for (int i = 0; i < 4; i++) u8(t[i]); }
    void pad() { while (b.size() & 3) b.push_back(0); }
};
static uint32_t csum(const std::vector<uint8_t>& d) {
    uint32_t s = 0;
    for (size_t i = 0; i < d.size(); i += 4) {
        uint32_t w = 0;
        for (int k = 0; k < 4; k++) { w <<= 8; if (i + k < d.size()) w |= d[i + k]; }
        s += w;
    }
    return s;
}
struct Names { std::string fam, sub, full, ps, tfam, tsub; bool typo; };

static bool writeTTF(const std::string& path, const std::vector<TTGlyph>& G, const Names& nm, int wcls, int widcls, bool bold, int xh) {
    int ng = (int)G.size();
    Bin glyf; std::vector<uint32_t> loca;
    int gx0 = 32767, gy0 = 32767, gx1 = -32768, gy1 = -32768, maxPts = 0, maxCont = 0;
    std::vector<int> lsb(ng, 0), gxmax(ng, 0);
    bool anyInk = false;
    for (int g = 0; g < ng; g++) {
        loca.push_back((uint32_t)glyf.b.size());
        const TTGlyph& gl = G[g];
        if (gl.c.empty()) continue;
        int x0 = 32767, y0 = 32767, x1 = -32768, y1 = -32768, np = 0;
        for (auto& c : gl.c) for (auto& p : c) { x0 = std::min(x0, p.first); x1 = std::max(x1, p.first); y0 = std::min(y0, p.second); y1 = std::max(y1, p.second); np++; }
        lsb[g] = x0; gxmax[g] = x1; anyInk = true;
        gx0 = std::min(gx0, x0); gy0 = std::min(gy0, y0); gx1 = std::max(gx1, x1); gy1 = std::max(gy1, y1);
        maxPts = std::max(maxPts, np); maxCont = std::max(maxCont, (int)gl.c.size());
        glyf.u16((int)gl.c.size()); glyf.u16(x0); glyf.u16(y0); glyf.u16(x1); glyf.u16(y1);
        int e = -1;
        for (auto& c : gl.c) { e += (int)c.size(); glyf.u16(e); }
        glyf.u16(0);
        std::vector<uint8_t> fl, xs, ys;
        int px = 0, py = 0;
        for (auto& c : gl.c) for (auto& p : c) {
            int dx = p.first - px, dy = p.second - py; px = p.first; py = p.second;
            uint8_t f = 1;
            if (dx == 0) f |= 0x10;
            else if (std::abs(dx) < 256) { f |= 0x02; if (dx > 0) f |= 0x10; xs.push_back((uint8_t)std::abs(dx)); }
            else { xs.push_back((uint8_t)((dx >> 8) & 255)); xs.push_back((uint8_t)(dx & 255)); }
            if (dy == 0) f |= 0x20;
            else if (std::abs(dy) < 256) { f |= 0x04; if (dy > 0) f |= 0x20; ys.push_back((uint8_t)std::abs(dy)); }
            else { ys.push_back((uint8_t)((dy >> 8) & 255)); ys.push_back((uint8_t)(dy & 255)); }
            fl.push_back(f);
        }
        glyf.b.insert(glyf.b.end(), fl.begin(), fl.end());
        glyf.b.insert(glyf.b.end(), xs.begin(), xs.end());
        glyf.b.insert(glyf.b.end(), ys.begin(), ys.end());
        glyf.pad();
    }
    loca.push_back((uint32_t)glyf.b.size());
    if (!anyInk) return false;

    int advMax = 0, minL = 32767, minR = 32767, xMaxExt = -32768; long long advSum = 0; int advN = 0;
    for (int g = 0; g < ng; g++) {
        advMax = std::max(advMax, G[g].adv);
        if (G[g].adv > 0) { advSum += G[g].adv; advN++; }
        if (G[g].c.empty()) continue;
        minL = std::min(minL, lsb[g]); minR = std::min(minR, G[g].adv - gxmax[g]); xMaxExt = std::max(xMaxExt, gxmax[g]);
    }
    int winAsc = std::max(gy1, 800), winDesc = std::max(-gy0, 200);

    Bin head; head.u32(0x00010000); head.u32(0x00010000); head.u32(0); head.u32(0x5F0F3CF5); head.u16(0x000B); head.u16(1000);
    head.u32(0); head.u32(0xE0000000u); head.u32(0); head.u32(0xE0000000u);
    head.u16(gx0); head.u16(gy0); head.u16(gx1); head.u16(gy1);
    head.u16(bold ? 1 : 0); head.u16(8); head.u16(2); head.u16(1); head.u16(0);

    Bin hhea; hhea.u32(0x00010000); hhea.u16(winAsc); hhea.u16(-winDesc); hhea.u16(0); hhea.u16(advMax);
    hhea.u16(minL); hhea.u16(minR); hhea.u16(xMaxExt); hhea.u16(1); hhea.u16(0); hhea.u16(0);
    for (int i = 0; i < 4; i++) hhea.u16(0);
    hhea.u16(0); hhea.u16(ng);

    Bin maxp; maxp.u32(0x00010000); maxp.u16(ng); maxp.u16(maxPts); maxp.u16(maxCont); maxp.u16(0); maxp.u16(0); maxp.u16(2);
    for (int i = 0; i < 8; i++) maxp.u16(0);

    Bin os2; os2.u16(4); os2.u16(advN ? (int)(advSum / advN) : 500); os2.u16(wcls); os2.u16(widcls); os2.u16(0);
    os2.u16(650); os2.u16(600); os2.u16(0); os2.u16(75); os2.u16(650); os2.u16(600); os2.u16(0); os2.u16(350);
    os2.u16(50); os2.u16(300); os2.u16(0);
    for (int i = 0; i < 10; i++) os2.u8(0);
    os2.u32(1); os2.u32(0); os2.u32(0); os2.u32(0);
    os2.tag("SWSH");
    os2.u16(bold ? 0x20 : 0x40); os2.u16(32); os2.u16(126);
    os2.u16(800); os2.u16(-200); os2.u16(200); os2.u16(winAsc); os2.u16(winDesc);
    os2.u32(1); os2.u32(0);
    os2.u16(xh); os2.u16(700); os2.u16(0); os2.u16(32); os2.u16(1);

    Bin hmtx; for (int g = 0; g < ng; g++) { hmtx.u16(G[g].adv); hmtx.u16(lsb[g]); }
    Bin locb; for (uint32_t o : loca) locb.u32(o);

    Bin cmap; cmap.u16(0); cmap.u16(2); cmap.u16(0); cmap.u16(3); cmap.u32(20); cmap.u16(3); cmap.u16(1); cmap.u32(20);
    cmap.u16(4); cmap.u16(32); cmap.u16(0); cmap.u16(4); cmap.u16(4); cmap.u16(1); cmap.u16(0);
    cmap.u16(126); cmap.u16(0xFFFF); cmap.u16(0); cmap.u16(32); cmap.u16(0xFFFF); cmap.u16((1 - 32) & 0xFFFF); cmap.u16(1); cmap.u16(0); cmap.u16(0);

    std::vector<std::pair<int, std::string>> rec = {
        {0, "Generated by sweatshop fontsmith"}, {1, nm.fam}, {2, nm.sub}, {3, "sweatshop: " + nm.ps}, {4, nm.full}, {5, "Version 1.000"}, {6, nm.ps} };
    if (nm.typo) { rec.push_back({ 16, nm.tfam }); rec.push_back({ 17, nm.tsub }); }
    Bin name, str; name.u16(0); name.u16((int)rec.size()); name.u16(6 + 12 * (int)rec.size());
    for (auto& r : rec) {
        name.u16(3); name.u16(1); name.u16(0x409); name.u16(r.first); name.u16((int)r.second.size() * 2); name.u16((int)str.b.size());
        for (char c : r.second) str.u16((uint8_t)c);
    }
    name.b.insert(name.b.end(), str.b.begin(), str.b.end());

    Bin post; post.u32(0x00030000); post.u32(0); post.u16(-100); post.u16(50); post.u32(0); post.u32(0); post.u32(0); post.u32(0); post.u32(0);

    struct T { const char* tag; std::vector<uint8_t>* d; };
    T tabs[10] = { {"OS/2", &os2.b}, {"cmap", &cmap.b}, {"glyf", &glyf.b}, {"head", &head.b}, {"hhea", &hhea.b},
                   {"hmtx", &hmtx.b}, {"loca", &locb.b}, {"maxp", &maxp.b}, {"name", &name.b}, {"post", &post.b} };
    Bin f; f.u32(0x00010000); f.u16(10); f.u16(128); f.u16(3); f.u16(32);
    uint32_t off = 12 + 16 * 10, headOff = 0;
    for (auto& t : tabs) {
        f.tag(t.tag); f.u32(csum(*t.d)); f.u32(off); f.u32((uint32_t)t.d->size());
        if (!strcmp(t.tag, "head")) headOff = off;
        off += (uint32_t)((t.d->size() + 3) & ~3u);
    }
    for (auto& t : tabs) { f.b.insert(f.b.end(), t.d->begin(), t.d->end()); f.pad(); }
    uint32_t adj = 0xB1B0AFBAu - csum(f.b);
    f.b[headOff + 8] = (uint8_t)(adj >> 24); f.b[headOff + 9] = (uint8_t)(adj >> 16); f.b[headOff + 10] = (uint8_t)(adj >> 8); f.b[headOff + 11] = (uint8_t)adj;

    FILE* fp = fopen(path.c_str(), "wb");
    if (!fp) return false;
    fwrite(f.b.data(), 1, f.b.size(), fp);
    fclose(fp);
    return true;
}

// ------------------------------------------------------------------ driver
static std::string compact(const std::string& s) { std::string o; for (char c : s) if (isalnum((unsigned char)c)) o += c; return o; }
static std::string genreDir(int g) {
    char b[64]; snprintf(b, sizeof b, "%02d-", g + 1);
    std::string o = b;
    for (const char* p = GENRES[g]; *p; p++) o += (*p == ' ') ? '-' : (char)tolower((unsigned char)*p);
    return o;
}
static std::string fileFor(const Style& s, int v) { return "ttf/" + genreDir(s.genre) + "/" + compact(s.name) + "-" + VARN[v] + ".ttf"; }
static void namesFor(const Style& s, int v, Names& n) {
    n.ps = compact(s.name) + "-" + VARN[v];
    n.full = s.name + " " + VARN[v];
    if (v == 0 || v == 1) { n.fam = s.name; n.sub = VARN[v]; n.typo = false; }
    else { n.fam = s.name + " " + VARN[v]; n.sub = "Regular"; n.typo = true; n.tfam = s.name; n.tsub = VARN[v]; }
}

static bool buildFont(int si, int v) {
    const Style& s = g_styles[si];
    Ev e = evFor(s, v);
    uint32_t seed = strHash(s.name);
    std::vector<TTGlyph> G;
    TTGlyph nd; nd.adv = 500;
    nd.c.push_back({ {50, 0}, {50, 700}, {450, 700}, {450, 0} });
    nd.c.push_back({ {100, 50}, {400, 50}, {400, 650}, {100, 650} });
    G.push_back(nd);
    for (int c = 32; c < 127; c++) G.push_back(makeGlyph(s, e, c, seed));
    Names n; namesFor(s, v, n);
    int wcls = v == 1 ? 700 : (v == 2 ? 300 : 400), widcls = v == 3 ? 3 : (v == 4 ? 7 : 5);
    return writeTTF(fileFor(s, v), G, n, wcls, widcls, v == 1, (int)s.xh);
}

static void writeIndex() {
    FILE* f = fopen("index.html", "wb");
    if (!f) return;
    fprintf(f, "<!doctype html>\n<html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n<title>Genre Fonts</title>\n<style>\n");
    for (size_t i = 0; i < g_styles.size(); i++) for (int v = 0; v < 5; v++)
        fprintf(f, "@font-face{font-family:'f%d_%d';src:url('%s') format('truetype');font-display:swap}\n", (int)i, v, fileFor(g_styles[i], v).c_str());
    fprintf(f, ":root{--bg:#15151b;--fg:#eeeae2;--dim:#8a8a96;--acc:#ffc440;--card:#1e1e27}\n"
        "body{margin:0;background:var(--bg);color:var(--fg);font-family:system-ui,sans-serif;padding:24px 16px}\n"
        "h1{margin:0 0 4px}nav a{color:var(--acc);margin-right:12px;text-decoration:none;white-space:nowrap}\n"
        "h2{color:var(--acc);margin:40px 0 12px;border-bottom:1px solid #333;padding-bottom:6px}\n"
        ".card{background:var(--card);border-radius:8px;padding:14px 16px;margin:10px 0;overflow:hidden}\n"
        ".big{font-size:46px;line-height:1.25;white-space:nowrap;overflow:hidden;text-overflow:clip}\n"
        ".row{display:flex;flex-wrap:wrap;gap:8px 28px;margin-top:8px}.row div{font-size:28px}.row small{display:block;font:12px system-ui;color:var(--dim)}\n"
        "input{background:#0e0e13;color:var(--fg);border:1px solid #444;border-radius:6px;padding:6px 10px;font-size:16px;width:min(420px,100%%)}\n"
        "</style></head><body>\n<h1>Genre Fonts</h1><p style=\"color:var(--dim)\">%d fonts, 10 per genre, each in Regular, Bold, Light, Condensed and Loose.</p>\n"
        "<p><input id=\"t\" placeholder=\"Type a sample...\" oninput=\"document.querySelectorAll('.big').forEach(e=>e.textContent=this.value||e.dataset.d)\"></p>\n<nav>",
        (int)g_styles.size());
    for (int g = 0; g < 16; g++) fprintf(f, "<a href=\"#g%d\">%s</a> ", g, GENRES[g]);
    fprintf(f, "</nav>\n");
    for (int g = 0; g < 16; g++) {
        fprintf(f, "<h2 id=\"g%d\">%s</h2>\n", g, GENRES[g]);
        for (size_t i = 0; i < g_styles.size(); i++) {
            if (g_styles[i].genre != g) continue;
            const char* nm = g_styles[i].name.c_str();
            fprintf(f, "<div class=\"card\"><div class=\"big\" style=\"font-family:'f%d_0'\" data-d=\"%s: The quick brown fox 0123456789\">%s: The quick brown fox 0123456789</div><div class=\"row\">", (int)i, nm, nm);
            for (int v = 0; v < 5; v++) fprintf(f, "<div style=\"font-family:'f%d_%d'\">Level 7 Boss!<small>%s</small></div>", (int)i, v, VARN[v]);
            fprintf(f, "</div></div>\n");
        }
    }
    fprintf(f, "</body></html>\n");
    fclose(f);
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    defineStyles();
    int counts[16] = {};
    for (auto& s : g_styles) counts[s.genre]++;
    for (int g = 0; g < 16; g++) if (counts[g] != 10) { fprintf(stderr, "genre %s has %d fonts, want 10\n", GENRES[g], counts[g]); return 1; }
    std::error_code ec;
    fs::remove_all("ttf", ec);
    for (int g = 0; g < 16; g++) fs::create_directories("ttf/" + genreDir(g));

    int jobs = (int)g_styles.size() * 5;
    std::atomic<int> next{ 0 }, failed{ 0 };
    unsigned nt = std::max(1u, std::thread::hardware_concurrency());
    std::vector<std::thread> th;
    for (unsigned t = 0; t < nt; t++) th.emplace_back([&] {
        for (;;) {
            int j = next++;
            if (j >= jobs) break;
            if (!buildFont(j / 5, j % 5)) { fprintf(stderr, "failed: %s\n", fileFor(g_styles[j / 5], j % 5).c_str()); failed++; }
        }
    });
    for (auto& t : th) t.join();
    if (failed) return 1;

    FILE* m = fopen("manifest.tsv", "wb");
    if (!m) return 1;
    fprintf(m, "genre\tgenreName\tidx\tname\tvariant\tfile\tfamily\tstyle\tdir\n");
    for (size_t i = 0; i < g_styles.size(); i++) for (int v = 0; v < 5; v++) {
        Names n; namesFor(g_styles[i], v, n);
        fprintf(m, "%d\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\n", g_styles[i].genre, GENRES[g_styles[i].genre], (int)i, g_styles[i].name.c_str(), VARN[v],
            fileFor(g_styles[i], v).c_str(), n.fam.c_str(), v == 1 ? "Bold" : "Regular", genreDir(g_styles[i].genre).c_str());
    }
    fclose(m);
    writeIndex();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    printf("fontsmith: %d families, %d font files in %.1fs\n", (int)g_styles.size(), jobs, secs);
    return 0;
}
