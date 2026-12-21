// Vectors, noise, contour tracing (marching squares) and quadratic curve fitting.
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>

struct V2 { float x, y; };
static inline V2 operator+(V2 a, V2 b) { return { a.x + b.x, a.y + b.y }; }
static inline V2 operator-(V2 a, V2 b) { return { a.x - b.x, a.y - b.y }; }
static inline V2 operator*(V2 a, float s) { return { a.x * s, a.y * s }; }
static inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
static inline float cross(V2 a, V2 b) { return a.x * b.y - a.y * b.x; }
static inline float vlen(V2 a) { return std::sqrt(dot(a, a)); }
static inline V2 unit(V2 a) { float l = vlen(a); return l > 1e-6f ? a * (1 / l) : V2{ 0, 0 }; }
static inline float smooth(float t) { t = t < 0 ? 0 : (t > 1 ? 1 : t); return t * t * (3 - 2 * t); }

static inline uint32_t hsh(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static inline float h01(int x, int y, uint32_t s) { return (hsh(x, y, s) & 0xFFFFFF) / 16777215.f; }
static float vnoise(float x, float y, uint32_t s) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float ux = smooth(x - ix), uy = smooth(y - iy);
    float a = h01(ix, iy, s), b = h01(ix + 1, iy, s), c = h01(ix, iy + 1, s), d = h01(ix + 1, iy + 1, s);
    return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
}
static uint32_t strHash(const std::string& s) { uint32_t h = 2166136261u; for (char c : s) { h ^= (uint8_t)c; h *= 16777619u; } return h; }

static float segDist(V2 q, V2 a, V2 b) {
    V2 ab = b - a; float L2 = dot(ab, ab), t = L2 > 0 ? dot(q - a, ab) / L2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    return vlen(q - (a + ab * t));
}
static std::vector<V2> simplifyOpen(const std::vector<V2>& P, float tol) {
    int n = (int)P.size(); std::vector<char> keep(n, 0); keep[0] = keep[n - 1] = 1;
    std::vector<std::pair<int, int>> st{ {0, n - 1} };
    if (vlen(P[0] - P[n - 1]) < 1) { keep[n / 2] = 1; st = { {0, n / 2}, {n / 2, n - 1} }; }
    while (!st.empty()) {
        auto [a, b] = st.back(); st.pop_back(); float md = tol; int mi = -1;
        for (int k = a + 1; k < b; k++) { float d = segDist(P[k], P[a], P[b]); if (d > md) { md = d; mi = k; } }
        if (mi >= 0) { keep[mi] = 1; st.push_back({ a, mi }); st.push_back({ mi, b }); }
    }
    std::vector<V2> o; for (int i = 0; i < n; i++) if (keep[i]) o.push_back(P[i]);
    return o;
}

// Left and right ink edges per 20-unit band of height; spacing and kerning work from these.
struct Prof {
    static const int N = 80; float L[N], R[N];
    Prof() { for (int i = 0; i < N; i++) { L[i] = 1e9f; R[i] = -1e9f; } }
    static int band(float y) { return (int)std::floor((y + 450) / 20); }
    bool has(int b) const { return b >= 0 && b < N && L[b] < 1e8f; }
    void add(float y, float l, float r) { int b = band(y); if (b < 0 || b >= N) return; L[b] = std::min(L[b], l); R[b] = std::max(R[b], r); }
};

// Every loop keeps the inside on its right, so outer loops run clockwise and holes counter-clockwise, as TrueType wants.
static void march(const std::vector<float>& F, int NX, int NY, float x0, float y0, float h, std::vector<std::vector<V2>>& loops) {
    // Reused between glyphs: tracing the loops puts every used entry of nxt back to -1.
    static thread_local std::vector<int> nxt; static thread_local std::vector<V2> pos;
    const size_t need = (size_t)2 * NX * NY;
    if (nxt.size() < need) { nxt.resize(need, -1); pos.resize(need); }
    for (int j = 0; j + 1 < NY; j++) for (int i = 0; i + 1 < NX; i++) {
        float v[4] = { F[j * NX + i], F[j * NX + i + 1], F[(j + 1) * NX + i + 1], F[(j + 1) * NX + i] };
        bool in[4] = { v[0] > 0, v[1] > 0, v[2] > 0, v[3] > 0 };
        if (in[0] == in[1] && in[1] == in[2] && in[2] == in[3]) continue;
        int eid[4] = { (j * NX + i) * 2, (j * NX + i + 1) * 2 + 1, ((j + 1) * NX + i) * 2, (j * NX + i) * 2 + 1 };
        V2 cn[4] = { {(float)i, (float)j}, {(float)i + 1, (float)j}, {(float)i + 1, (float)j + 1}, {(float)i, (float)j + 1} };
        int cr[4], ty[4], nc = 0;
        for (int k = 0; k < 4; k++) {
            int b = (k + 1) & 3; if (in[k] == in[b]) continue;
            V2 g = cn[k] + (cn[b] - cn[k]) * (v[k] / (v[k] - v[b]));
            pos[eid[k]] = { x0 + g.x * h, y0 + g.y * h }; cr[nc] = eid[k]; ty[nc++] = in[k] ? 0 : 1;
        }
        if (nc == 2) { if (ty[0]) nxt[cr[0]] = cr[1]; else nxt[cr[1]] = cr[0]; }
        else { bool cin = v[0] + v[1] + v[2] + v[3] > 0; for (int m = 0; m < 4; m++) if (ty[m]) nxt[cr[m]] = cr[cin ? (m + 3) & 3 : (m + 1) & 3]; }
    }
    for (size_t id = 0; id < need; id++) {
        std::vector<V2> L; int cur = (int)id;
        while (cur >= 0 && nxt[cur] >= 0) { L.push_back(pos[cur]); int t = nxt[cur]; nxt[cur] = -1; cur = t; }
        if (L.size() >= 3) loops.push_back(L);
    }
}

struct TPt { int x, y; bool on; };
typedef std::vector<TPt> Contour;
struct TTGlyph { std::vector<Contour> c; int adv = 0; };

// Fits lines and quadratic curves to a dense loop. Corners are found and rebuilt sharp, on-curve points are put on the
// horizontal and vertical extremes, and neighbouring curves share their tangent so joins stay smooth.
struct Fitter {
    std::vector<V2> S; int n = 0; float tol = 1; struct Q { V2 p; bool on; }; std::vector<Q> out;
    V2 at(int k) const { return S[((k % n) + n) % n]; }
    void run(int a, int b, V2 ta, V2 tb, int depth) {
        V2 A = at(a), B = at(b), d = B - A; float md = -1; int mi = (a + b) / 2;
        for (int k = a + 1; k < b; k++) { float e = segDist(at(k), A, B); if (e > md) { md = e; mi = k; } }
        if (b - a <= 1 || md < tol * 0.75f || depth > 14) { out.push_back({ B, true }); return; }
        float det = cross(ta, tb), L = vlen(d);
        if (std::fabs(det) > 0.02f) {
            float u = cross(d, tb) / det, w = cross(ta, d) / det;
            if (u > 0 && w > 0 && u < 1.6f * L && w < 1.6f * L) {
                V2 C = A + ta * u, smp[17]; float err = 0;
                for (int i = 0; i <= 16; i++) { float t = i / 16.f; smp[i] = A * ((1 - t) * (1 - t)) + C * (2 * t * (1 - t)) + B * (t * t); }
                for (int k = a + 1; k < b && err < tol; k++) { float m = 1e9f; for (int i = 0; i < 16; i++) m = std::min(m, segDist(at(k), smp[i], smp[i + 1])); err = std::max(err, m); }
                if (err < tol) { out.push_back({ C, false }); out.push_back({ B, true }); return; }
            }
        }
        if (b - a < 6) mi = (a + b) / 2;
        mi = std::max(a + 1, std::min(b - 1, mi));
        V2 tm = unit(at(std::min(b, mi + 2)) - at(std::max(a, mi - 2)));
        run(a, mi, ta, tm, depth + 1); run(mi, b, tm, tb, depth + 1);
    }
    void fit(const std::vector<V2>& raw, float tolerance, float h) {
        S = raw; n = (int)raw.size(); tol = tolerance; out.clear();
        if (n < 8) { for (V2 p : raw) out.push_back({ p, true }); return; }
        std::vector<float> ang(n);
        for (int k = 0; k < n; k++) { V2 a = unit(at(k) - at(k - 3)), b = unit(at(k + 3) - at(k)); ang[k] = std::acos(std::max(-1.f, std::min(1.f, dot(a, b)))); }
        std::vector<char> corner(n, 0);
        for (int k = 0; k < n; k++) {
            if (ang[k] < 0.5f) continue;
            bool mx = true;
            for (int m = 1; m <= 3 && mx; m++) if (ang[(k + m) % n] > ang[k] || ang[(k - m + n) % n] >= ang[k]) mx = false;
            corner[k] = mx;
        }
        std::vector<V2> R = S; std::vector<char> drop(n, 0);
        for (int k = 0; k < n; k++) if (corner[k]) {                 // extend both sides until they meet
            V2 a = at(k - 2), da = unit(a - at(k - 4)), b = at(k + 2), db = unit(b - at(k + 4)); float det = cross(da, db);
            if (std::fabs(det) < 0.25f) continue;
            V2 X = a + da * (cross(b - a, db) / det);
            if (vlen(X - at(k)) < 2.2f * h) { R[k] = X; drop[(k + 1) % n] = drop[(k + n - 1) % n] = 1; }
        }
        std::vector<V2> T; std::vector<char> cc;
        for (int k = 0; k < n; k++) if (!drop[k] || corner[k]) { T.push_back(R[k]); cc.push_back(corner[k]); }
        S = T; corner = cc; n = (int)S.size();
        for (int it = 0; it < 2; it++) { std::vector<V2> P = S; for (int k = 0; k < n; k++) if (!corner[k]) { int a = (k + n - 1) % n, b = (k + 1) % n; S[k] = P[a] * 0.25f + P[k] * 0.5f + P[b] * 0.25f; } }
        struct Br { int k; V2 in, out; }; std::vector<Br> br;
        for (int k = 0; k < n; k++) {
            if (corner[k]) { br.push_back({ k, unit(at(k) - at(k - 2)), unit(at(k + 2) - at(k)) }); continue; }
            bool near_ = false; for (int m = -3; m <= 3; m++) if (corner[((k + m) % n + n) % n]) near_ = true;
            if (near_ || (!br.empty() && k - br.back().k < 3)) continue;
            bool yM = true, ym = true, xM = true, xm = true;
            for (int m = -4; m <= 4; m++) { V2 q = at(k + m); if (q.y > S[k].y) yM = false; if (q.y < S[k].y) ym = false; if (q.x > S[k].x) xM = false; if (q.x < S[k].x) xm = false; }
            V2 t = at(k + 2) - at(k - 2);
            if ((yM || ym) && !(yM && ym)) { V2 u{ t.x > 0 ? 1.f : -1.f, 0 }; br.push_back({ k, u, u }); }
            else if ((xM || xm) && !(xM && xm)) { V2 u{ 0, t.y > 0 ? 1.f : -1.f }; br.push_back({ k, u, u }); }
        }
        if (br.size() < 2) { br.clear(); for (int k : { 0, n / 2 }) { V2 u = unit(at(k + 2) - at(k - 2)); br.push_back({ k, u, u }); } }
        out.push_back({ S[br[0].k], true });
        for (size_t i = 0; i < br.size(); i++) { const Br& a = br[i]; const Br& b = br[(i + 1) % br.size()]; run(a.k, i + 1 == br.size() ? b.k + n : b.k, a.out, b.in, 0); }
        out.pop_back();
    }
};

static void addOutline(std::vector<std::vector<V2>>& loops, float tol, float h, TTGlyph& G) {
    Fitter ft;
    for (auto& L : loops) {
        double ar = 0; for (size_t i = 0; i < L.size(); i++) ar += cross(L[i] - L[0], L[(i + 1) % L.size()] - L[0]);
        if (std::fabs(ar) * 0.5 < 90) continue;
        ft.fit(L, tol, h);
        Contour c;
        for (auto& q : ft.out) { TPt p{ (int)std::lround(q.p.x), (int)std::lround(q.p.y), q.on }; if (!c.empty() && c.back().x == p.x && c.back().y == p.y) { c.back().on = c.back().on || p.on; continue; } c.push_back(p); }
        while (c.size() > 1 && c.front().x == c.back().x && c.front().y == c.back().y) c.pop_back();
        for (bool ch = true; ch && c.size() > 3;) {                   // drop points in the middle of straight lines
            ch = false;
            for (size_t i = 0; i < c.size(); i++) {
                TPt a = c[(i + c.size() - 1) % c.size()], b = c[i], d = c[(i + 1) % c.size()];
                if (!a.on || !b.on || !d.on) continue;
                V2 u{ (float)(d.x - a.x), (float)(d.y - a.y) }, w{ (float)(b.x - a.x), (float)(b.y - a.y) };
                if (dot(u, w) > 0 && dot(w, w) < dot(u, u) && std::fabs(cross(u, w)) / vlen(u) < 0.6f) { c.erase(c.begin() + i); ch = true; break; }
            }
        }
        if (c.size() >= 3) G.c.push_back(c);
    }
}
