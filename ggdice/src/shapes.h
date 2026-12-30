// shapes.h - every solid a die can have. All of them are cut from flat planes; the first `sides` planes carry a number, the rest
// (the rim of a coin, the points of a crystal) are only there to give it its form.
#pragma once
#include "base.h"

struct quat { float x = 0, y = 0, z = 0, w = 1; };
static vec3 cross(vec3 a, vec3 b) { return vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static float len(vec3 a) { return sqrtf(dot(a, a)); }
static quat qmul(quat a, quat b) { return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; }
static quat qnorm(quat q) { float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (l < 1e-9f) return quat(); l = 1 / l; return { q.x * l, q.y * l, q.z * l, q.w * l }; }
static quat qaxis(vec3 a, float t) { a = norm(a); float s = sinf(t / 2); return { a.x * s, a.y * s, a.z * s, cosf(t / 2) }; }
static vec3 qrot(quat q, vec3 v) { vec3 u(q.x, q.y, q.z), t = cross(u, v) * 2; return v + t * q.w + cross(u, t); }
static quat qconj(quat q) { return { -q.x, -q.y, -q.z, q.w }; }
static quat qbetween(vec3 a, vec3 b) { float d = dot(a, b); if (d < -.9999f) { vec3 s = fabsf(a.x) < .8f ? vec3(1, 0, 0) : vec3(0, 0, 1); return qaxis(cross(a, s), PI); } vec3 c = cross(a, b); return qnorm({ c.x, c.y, c.z, 1 + d }); }

// files hold these numbers: only ever add behind the last one
enum { D4, D6, D8, D10, D100, D12, D20, D30, D2, D3, D5, D7, D14, D16, D18, D24, D48, D60, D120, DR12, DC6, DC8, DZ, SHAPES };
static const char* SHAPE_NAME[SHAPES] = { "D4", "D6", "D8", "D10", "D%", "D12", "D20", "D30", "D2 coin", "D3", "D5", "D7", "D14", "D16", "D18", "D24", "D48", "D60", "D120", "D12 rhombic", "D6 crystal", "D8 crystal", "D100 zocchihedron" };
static const char* SHAPE_TAG[SHAPES] = { "D4", "D6", "D8", "D10", "D%", "D12", "D20", "D30", "D2", "D3", "D5", "D7", "D14", "D16", "D18", "D24", "D48", "D60", "D120", "R12", "C6", "C8", "D100" };   // short, for small places
static const int SHAPE_ORDER[SHAPES] = { D4, D6, D8, D10, D100, D12, D20, D30, D2, D3, D5, D7, D14, D16, D18, D24, D48, D60, D120, DZ, DR12, DC6, DC8 };   // as listed in the menu
struct Shape { std::vector<vec3> n, c, up, verts; std::vector<std::vector<int>> fv; std::vector<int> num, spin, opp; std::vector<float> dist; int sides = 0; float d = 1, half = 1, R = 1, clip = 0; };   // unit scale: R is the distance to the furthest corner. dist: of every plane; d: of the numbered ones. spin: numbers in a row over neighboring sides. clip: a ball the corners are ground down to, 0 for none
static const int DN = 64, NMAX = 250;   // shape DN + n: a die with any number n of results, cut the first time somebody asks for it (needShape)
static Shape g_shape[DN + NMAX + 1];
static bool anyN(int n) { return n >= 1 && n <= NMAX && (n <= NMAX / 2 || n % 2 == 0); }   // an odd one carries every number twice, so that one side always lies on top; there is room for 256 sides
static int dieFor(int n) { static const int F[19][2] = { { 2, D2 }, { 3, D3 }, { 4, D4 }, { 5, D5 }, { 6, D6 }, { 7, D7 }, { 8, D8 }, { 10, D10 }, { 12, D12 }, { 14, D14 }, { 16, D16 }, { 18, D18 }, { 20, D20 }, { 24, D24 }, { 30, D30 }, { 48, D48 }, { 60, D60 }, { 100, DZ }, { 120, D120 } }; for (auto& f : F) if (f[0] == n) return f[1]; return DN + n; }   // the ones everybody knows keep their own shape
static bool shapeOk(int k) { return k >= 0 && (k < SHAPES || (k > DN && k <= DN + NMAX && anyN(k - DN) && dieFor(k - DN) == k)); }
static const char* shapeName(int k) { static char t[NMAX + 1][8]; if (k < SHAPES) return SHAPE_NAME[k]; snprintf(t[k - DN], 8, "D%d", k - DN); return t[k - DN]; }
static const char* shapeTag(int k) { return k < SHAPES ? SHAPE_TAG[k] : shapeName(k); }
static bool zeroBased(int k) { return k == D10 || k == D100; }

static void numberFaces(Shape& s, bool zero) {   // opposite sides add up to the same total, and corners are kept as even as possible
    int n = s.sides; s.num.assign(n, 0); s.opp.assign(n, -1); for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (dot(s.n[i], s.n[j]) < -.999f) s.opp[i] = j;
    int base = zero ? 0 : 1; if (s.opp[0] < 0) { for (int i = 0; i < n; i++) s.num[i] = i + base; return; }
    std::vector<int> pr; for (int i = 0; i < n; i++) if (s.opp[i] > i) pr.push_back(i); int m = (int)pr.size(); std::vector<int> val(m); for (int i = 0; i < m; i++) val[i] = i;
    std::vector<std::vector<int>> at(s.verts.size()); for (int f = 0; f < n; f++) for (int q : s.fv[f]) at[q].push_back(f);
    auto put = [&]() { for (int i = 0; i < m; i++) { s.num[pr[i]] = val[i] + base; s.num[s.opp[pr[i]]] = n - 1 - val[i] + base; } };
    auto cost = [&]() { put(); float mean = (n - 1) * .5f + base, c = 0; for (auto& a : at) { float t = 0; int k = 0; for (int f : a) t += s.num[f] - mean, k++; c += t * t / std::max(1, k); } return c; };
    Rng r(n * 17 + 3); float best = cost(); for (int it = 0; it < 6000; it++) { int a = r.i(m), b = r.i(m); std::vector<int> o = val; if (a == b) val[a] = n - 1 - val[a]; else std::swap(val[a], val[b]); float c = cost(); if (c <= best) best = c; else val = o; } put();
}
static bool touching(const Shape& s, int a, int b) { int k = 0; for (int i : s.fv[a]) for (int j : s.fv[b]) k += i == j; return k >= 2; }
static void spinFaces(Shape& s, bool zero) {   // spindown: one walk over all sides, every number next to the one before it
    int n = s.sides; s.spin = s.num; std::vector<std::vector<int>> nb(n); for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) if (a != b && touching(s, a, b)) nb[a].push_back(b); for (auto& v : nb) if (v.empty()) return;
    Rng r(n * 31 + 7); std::vector<int> path, at(n, -1); int top = 0; for (int i = 0; i < n; i++) if (s.num[i] > s.num[top]) top = i; path.push_back(top); at[top] = 0;
    for (int it = 0; it < 1200000 && (int)path.size() < n; it++) {
        if (it % std::max(3000, n * 60) == 2999) { path.assign(1, top); at.assign(n, -1); at[top] = 0; }   /* a dead end: once more from the start, with other choices */
        int e = path.back(), go = -1; float best = -1; for (int q : nb[e]) if (at[q] < 0) { float k = it < 3000 ? 0 : r.range(0, 1.6f); for (int w : nb[q]) k += at[w] >= 0; if (k > best) { best = k; go = q; } }   /* hug what is numbered already: the numbers wind around the die */
        if (go >= 0) { at[go] = (int)path.size(); path.push_back(go); continue; } int i = at[nb[e][r.i((int)nb[e].size())]]; std::reverse(path.begin() + i + 1, path.end()); for (int k = i + 1; k < (int)path.size(); k++) at[path[k]] = k;   /* stuck: turn the end of the walk around and go on from there */
    }
    if ((int)path.size() == n) for (int i = 0; i < n; i++) s.spin[path[i]] = n - 1 - i + (zero ? 0 : 1);
}
static void makeShape(int k) {
    const float P = 1.6180339887f; auto cyc = [](std::vector<vec3>& v, float a, float b, float c) { for (int i = 0; i < 8; i++) { float x = i & 1 ? -a : a, y = i & 2 ? -b : b, z = i & 4 ? -c : c; if ((a == 0 && (i & 1)) || (b == 0 && (i & 2)) || (c == 0 && (i & 4))) continue; v.push_back(vec3(x, y, z)); v.push_back(vec3(z, x, y)); v.push_back(vec3(y, z, x)); } };
    static const float SIZE[SHAPES] = { 1.32f, 1.28f, 1.18f, 1.2f, 1.2f, 1.14f, 1.2f, 1.26f, 1.3f, 1.28f, 1.2f, 1.24f, 1.24f, 1.26f, 1.28f, 1.24f, 1.4f, 1.45f, 1.7f, 1.24f, 1.6f, 1.6f, 1.75f };
    const int gen = k > DN ? k - DN : 0, cut = gen & 1 ? gen * 2 : gen;   // cut: how many sides a die of any number gets
    const bool coin = k == D2 || gen == 1, ball = k == DZ || (cut > 28 && gen != 15), round_ = ball && (k == DZ || cut >= 60); const float size = gen == 1 ? SIZE[D2] : gen == 15 ? SIZE[D30] : gen ? (ball ? 1.3f + .45f * (cut - 28) / 72 : 1.28f) : SIZE[k];   // many sides: a ball with flats on it
    {
        Shape& s = g_shape[k]; s = Shape(); std::vector<vec3>& n = s.n; s.R = 1; int kites = k == D10 || k == D100 || k == D5 ? 5 : k == D7 || k == D14 ? 7 : k == D18 ? 9 : gen > 1 && cut <= 26 ? cut / 2 : 0, prism = k == DC6 ? 6 : k == DC8 ? 8 : 0;
        if (k == D4) n = { vec3(1, 1, 1), vec3(1, -1, -1), vec3(-1, 1, -1), vec3(-1, -1, 1) };
        if (k == D6 || k == D3) cyc(n, 1, 0, 0);
        if (k == D8) for (int i = 0; i < 8; i++) n.push_back(vec3(i & 1 ? -1.f : 1.f, i & 2 ? -1.f : 1.f, i & 4 ? -1.f : 1.f));
        for (int i = 0; i < kites * 2; i++) { float a = i * PI / kites, e = .73f; n.push_back(vec3(cosf(a) * cosf(e), ((i & 1) != 0 ? -1.f : 1.f) * sinf(e), sinf(a) * cosf(e))); }
        if (k == D16) for (int i = 0; i < 16; i++) { float a = (i >> 1) * PI / 4, e = .62f; n.push_back(vec3(cosf(a) * cosf(e), (i & 1 ? -1.f : 1.f) * sinf(e), sinf(a) * cosf(e))); }   // eight is even, so two pyramids base to base: kites would leave it without opposite sides
        if (gen == 28) for (int i = 0; i < 28; i++) { float a = (i >> 1) * PI / 7, e = .7f; n.push_back(vec3(cosf(a) * cosf(e), (i & 1 ? -1.f : 1.f) * sinf(e), sinf(a) * cosf(e))); }   // the same, because 28 spots on a ball never get equal sides
        if (k == D12) cyc(n, 0, 1, P);
        if (k == D20) { for (int i = 0; i < 8; i++) n.push_back(vec3(i & 1 ? -1.f : 1.f, i & 2 ? -1.f : 1.f, i & 4 ? -1.f : 1.f)); cyc(n, 0, 1 / P, P); }
        if (k == D30 || gen == 15) { cyc(n, 1, 0, 0); cyc(n, .5f, P / 2, P * P / 2); }
        if (k == DR12) cyc(n, 1, 1, 0);
        const float Q = 1.41421356f; if (k == D24) cyc(n, 1, 1, 1 + Q); if (k == D48) { cyc(n, 1, 1 + Q, 1 + 2 * Q); cyc(n, 1 + Q, 1, 1 + 2 * Q); }
        if (k == D60) { cyc(n, 1, 1, P * P * P); cyc(n, P * P, P, 2 * P); cyc(n, 2 + P, 0, P * P); }
        if (k == D120) { cyc(n, 1 / P, 1 / P, 3 + P); cyc(n, 2 / P, P, 1 + 2 * P); cyc(n, 1 / P, P * P, 3 * P - 1); cyc(n, 2 * P - 1, 2, 2 + P); cyc(n, P, 3, 2 * P); }
        if (coin) n = { vec3(0, 1, 0), vec3(0, -1, 0) };
        for (int i = 0; i < prism; i++) { float a = i * 2 * PI / prism; n.push_back(vec3(0, cosf(a), sinf(a))); }
        if (ball) {   // spots pushing each other apart on a ball, in opposite pairs
            const int H = k == DZ ? 50 : cut / 2, runs = std::min(1200, 60000 / H); const float sq = (50.f / H) * (50.f / H); std::vector<vec3> v(H), keep; float most = 1e9f; Rng r(cut * 7 + 1);
            for (int go = 0; go < (gen && cut <= 60 ? 10 : 1); go++) {   // few sides: from several starts, and the one with the most equal sides is taken
            for (int i = 0; i < H; i++) { float y = (i + .5f) / H, a = i * 2.39996323f, q = sqrtf(1 - y * y); v[i] = vec3(cosf(a) * q, y, sinf(a) * q); if (go) { vec3 w; do w = vec3(r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)); while (dot(w, w) > 1 || dot(w, w) < .01f); v[i] = norm(w); } }
            for (int it = 0; it < runs; it++) { std::vector<vec3> f(H); for (int i = 0; i < H; i++) for (int j = 0; j < H; j++) for (int g = 0; g < 2; g++) { if (i == j) continue; vec3 e = v[i] - v[j] * (g ? -1.f : 1.f); float l = std::max(.05f, len(e)); f[i] = f[i] + e * (1 / (l * l * l * l)); } float st = .0016f * sq * (1 - it / (runs * 1.0833f)); for (int i = 0; i < H; i++) { vec3 e = f[i] * st; float l = len(e); if (l > .05f) e = e * (.05f / l); v[i] = norm(v[i] + e); } }
            if (!gen || cut > 60) { keep = v; break; } const int M = 6000; std::vector<int> c(H, 0); for (int i = 0; i < M; i++) { float y = 1 - (i + .5f) / M, a = i * 2.39996323f, q = sqrtf(1 - y * y), m = 0; vec3 d(cosf(a) * q, y, sinf(a) * q); int f = 0; for (int j = 0; j < H; j++) { float e = fabsf(dot(v[j], d)); if (e > m) { m = e; f = j; } } c[f]++; } float dev = 0; for (int q : c) dev += (q - M / (float)H) * (q - M / (float)H); if (dev < most) { most = dev; keep = v; }
            }
            for (auto& q : keep) { n.push_back(q); n.push_back(q * -1); }
        }
        s.sides = (int)n.size(); s.dist.assign(n.size(), 1.f); auto extra = [&](vec3 q, float d) { n.push_back(q); s.dist.push_back(d / len(q)); };
        if (coin) for (int i = 0; i < 24; i++) { float a = i * PI / 12; extra(vec3(cosf(a), 0, sinf(a)), 6.6f); }
        for (int e = 0; e < 2; e++) for (int i = 0; i < prism; i++) { float a = i * 2 * PI / prism, L = prism == 6 ? 1.55f : 1.75f; vec3 q((e ? -1.f : 1.f) * .72f, .69f * cosf(a), .69f * sinf(a)); extra(q, .72f * L + .69f); }
        for (auto& v : n) v = norm(v); int N = (int)n.size(); s.fv.assign(N, {});
        for (int a = 0; a < N; a++) for (int b = a + 1; b < N; b++) { vec3 ab = cross(n[a], n[b]); for (int c = b + 1; c < N; c++) {
            float det = dot(n[c], ab); if (fabsf(det) < 1e-4f) continue; vec3 v = (cross(n[b], n[c]) * s.dist[a] + cross(n[c], n[a]) * s.dist[b] + ab * s.dist[c]) * (1 / det); bool in = true; for (int q = 0; q < N && in; q++) if (dot(n[q], v) > s.dist[q] + 1e-4f) in = false; if (!in) continue;
            bool dup = false; for (auto& w : s.verts) if (len(w - v) < 1.5e-3f) dup = true; if (!dup) s.verts.push_back(v);
        } }
        for (auto& v : s.verts) s.R = std::max(s.R, len(v)); float sc = size / s.R; s.R = size; s.d = sc; for (auto& v : s.verts) v = v * sc; for (auto& d : s.dist) d *= sc; s.half = 1e9f; const bool old = k <= D30;
        for (int f = 0; f < N; f++) {
            vec3 c; for (int i = 0; i < (int)s.verts.size(); i++) if (dot(s.verts[i], n[f]) > s.dist[f] - 2e-3f) { s.fv[f].push_back(i); c = c + s.verts[i]; } c = c * (1.f / std::max<size_t>(1, s.fv[f].size()));
            vec3 up(0, 1, 0); float best = -1; for (int i : s.fv[f]) { float w = len(s.verts[i] - c); if (kites) w = fabsf(s.verts[i].y); if (w > best + 1e-3f) { best = w; up = s.verts[i] - c; } }
            if (k == D6 || k == D3) up = fabsf(n[f].y) > .9f ? vec3(0, 0, -1) : vec3(0, 1, 0); if (k == D10 || k == D100) c = c - norm(up) * (s.R * .04f); if (coin) up = vec3(0, 0, -1); if (prism) up = cross(vec3(1, 0, 0), n[f]); if (ball) { c = n[f] * s.dist[f]; up = fabsf(n[f].y) > .95f ? vec3(0, 0, -1) : vec3(0, 1, 0); }
            auto room = [&](vec3 q, int* near_) { float in = 1e9f; for (int g = 0; g < N; g++) if (g != f) { float t = dot(n[f], n[g]); if (t > -.99f) { float e = (s.dist[g] - dot(q, n[g])) / sqrtf(std::max(1e-6f, 1 - t * t)); if (e < in) { in = e; if (near_) *near_ = g; } } } return in; };
            if (!old && !round_ && f < s.sides) { float st = s.R * .05f; for (int it = 0; it < 400; it++, st *= .985f) { int g = 0; room(c, &g); vec3 w = n[g] - n[f] * dot(n[g], n[f]); c = c - norm(w) * st; } }   /* the middle of the biggest circle that fits */
            s.c.push_back(c); s.up.push_back(norm(up - n[f] * dot(up, n[f]))); if (f < s.sides) s.half = std::min(s.half, k == D4 ? best * 1.0f : room(c, nullptr));
        }
        if (round_) { float mean = 0; for (int a = 0; a < N; a++) { float m = -1; for (int b = 0; b < N; b++) if (a != b) m = std::max(m, dot(n[a], n[b])); mean += acosf(m) / N; } s.clip = s.d / cosf(mean * .5f); s.half = s.d * tanf(mean * .5f) * .96f; }
        bool z = zeroBased(k); numberFaces(s, z); int half = k == D3 ? 3 : k == D5 ? 5 : k == D7 ? 7 : gen & 1 ? gen : 0; if (!half) spinFaces(s, z); else { for (int& v : s.num) if (v > half) v = 2 * half + 1 - v; s.spin = s.num; }   /* every number twice, on opposite sides */
    }
}
static void makeShapes() { for (int k = 0; k < SHAPES; k++) makeShape(k); }
static void needShape(int k) { if (g_shape[k].sides == 0) makeShape(k); }
static int countOf(int shape) { const Shape& s = g_shape[shape]; return *std::max_element(s.num.begin(), s.num.end()) - (zeroBased(shape) ? 0 : 1) + 1; }   // how many different results
