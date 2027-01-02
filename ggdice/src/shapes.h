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
static const char* SHAPE_NAME[SHAPES] = { "D4", "D6", "D8", "D10", "D%", "D12", "D20", "D30", "D2 coin", "D3", "D5 crystal", "D7 crystal", "D14", "D16", "D18", "D24", "D48", "D60", "D120", "D12 rhombic", "D6 crystal", "D8 crystal", "D100 zocchihedron" };
static const char* SHAPE_TAG[SHAPES] = { "D4", "D6", "D8", "D10", "D%", "D12", "D20", "D30", "D2", "D3", "D5", "D7", "D14", "D16", "D18", "D24", "D48", "D60", "D120", "R12", "C6", "C8", "D100" };   // short, for small places
static const int SHAPE_ORDER[SHAPES] = { D4, D6, D8, D10, D100, D12, D20, D30, D2, D3, D5, D7, D14, D16, D18, D24, D48, D60, D120, DZ, DR12, DC6, DC8 };   // as listed in the menu
struct Shape { std::vector<vec3> n, c, up, verts; std::vector<std::vector<int>> fv; std::vector<int> num, spin, opp; std::vector<float> dist; std::vector<float> rest, bulge, share; bool odd = false, bar = false, orb = false; int sides = 0, like = 0; float d = 1, half = 1, R = 1, clip = 0, near_ = 2; std::vector<float> room; int low = 0, edges = 0;
    int fx = 0, sm = 0; std::vector<vec3> sn; std::vector<float> sd;   // fx: one of the styles that need more than planes (ST_SPHERE and up). A stellated die: it rolls as its hull, the planes above, and is drawn as every point that lies outside fewer than sm of the planes sn, sd
    vec3 top(int f) const { return f < low ? n[f] * -1 : n[f]; }   // what points straight up when side f counts
    int printed(int g, int lower) const { return (g + (edges + (lower ? -1 : 1)) / 2) % edges; } };   // low: the first so many sides count when they lie on the table, as on a D4. edges: a prism with that many long sides. One of those lies down, an edge points up, and its number stands on both sides of that edge: printed() is which result long side g carries near its upper or lower edge. room: half the size of the label of each plane. rest: how high the middle lies with this side up. odd: an odd number of sides, each number once, and opposite every one a small blank foot to stand on; the numbered sides are a little domed (bulge: how far), so it cannot stay on one. like: it rolls like a solid with that many sides. near_: two odd sides closer than this (as a cosine) are neighbors. unit scale: R is the distance to the furthest corner. dist: of every plane; d: of the numbered ones. spin: numbers in a row over neighboring sides. clip: a ball the corners are ground down to, 0 for none
static const int DN = 64, NMAX = 250;   // shape DN + n: a die with any number n of results, cut the first time somebody asks for it (needShape)
// The same number of sides can come in another form. Files hold shape ST0 + (style - 1) * 256 + n, so only ever add styles at the end.
// All of these are fair because every side can be turned into every other one. Where no side lies opposite another, there are feet
// as on the odd dice (Shape::odd). orb: a ball with round flats, whose corners are only the rims of those. bar: lies along x
enum { ST_CLASSIC, ST_BALL, ST_PILL, ST_CRYSTAL, ST_TOP, ST_DOUBLE, ST_TWIST, ST_PRISM, ST_STICK, ST_BONE, ST_THROW, ST_SPHERE, ST_STAR, ST_TESS, ST_FRACTAL, ST_STORM, ST_MORPH, ST_MOEBIUS, STYLES };   // prism: the D5 and D7 of the shops, not fair by symmetry but by how thick they are. From ST_TESS on: the impossible ones, whose result is not the side that lies on top (fx.h)
static const char* STYLE[STYLES] = { "Classic", "Ball", "Pill", "Crystal bar", "Teetotum", "Double pyramid", "Twisted", "Prism", "Stick", "Knucklebone", "Throwing stick", "Weighted sphere", "Stellated", "Tesseract", "Fractal", "Lightning", "Liquid chrome", "Moebius band" };
static const char* STYLE_SHORT[STYLES] = { "", "ball", "pill", "crystal", "top", "double", "twist", "", "stick", "bone", "throw", "sphere", "star", "tesseract", "fractal", "storm", "chrome", "moebius" };
static const int ST0 = 512, SHAPEN = ST0 + (STYLES - 1) * 256;
static Shape g_shape[SHAPEN];
static bool canStyle(int st, int n) {
    switch (st) { case ST_CLASSIC: return true; case ST_BALL: return n == 3 || n == 5 || n == 7 || n == 30 || (n >= 4 && n <= 26 && n % 2 == 0); case ST_PILL: case ST_CRYSTAL: case ST_TOP: return n >= 3 && n <= 20; case ST_DOUBLE: return n >= 6 && n <= 24 && n % 2 == 0; case ST_TWIST: return n >= 4 && n <= 24 && n % 2 == 0; case ST_PRISM: return n == 5 || n == 7; case ST_STICK: return n == 4 || n == 6 || n == 8; case ST_BONE: return n == 4; case ST_THROW: return n == 2; case ST_SPHERE: return n == 30 || (n >= 6 && n <= 26 && n % 2 == 0); case ST_STAR: return n == 6 || n == 12 || n == 20; case ST_TESS: return n == 24; case ST_STORM: return n == 6; case ST_FRACTAL: case ST_MORPH: case ST_MOEBIUS: return n >= 6 && n <= 20 && n % 2 == 0; } return false;
}
static bool anyN(int n) { return n >= 1 && n <= NMAX; }   // there is room for 256 sides
static const int PRISM5 = ST0 + (ST_PRISM - 1) * 256 + 5, PRISM7 = PRISM5 + 2;
static int dieFor(int n) { static const int F[19][2] = { { 2, D2 }, { 3, D3 }, { 4, D4 }, { 5, PRISM5 }, { 6, D6 }, { 7, PRISM7 }, { 8, D8 }, { 10, D10 }, { 12, D12 }, { 14, D14 }, { 16, D16 }, { 18, D18 }, { 20, D20 }, { 24, D24 }, { 30, D30 }, { 48, D48 }, { 60, D60 }, { 100, DZ }, { 120, D120 } }; for (auto& f : F) if (f[0] == n) return f[1]; return DN + n; }   // the ones everybody knows keep their own shape
static int dieOf(int st, int n) { if (!st || !canStyle(st, n)) return dieFor(n); if (st == ST_CRYSTAL) { if (n == 3) return D3; if (n == 5) return D5; if (n == 7) return D7; if (n == 6) return DC6; if (n == 8) return DC8; } return ST0 + (st - 1) * 256 + n; }   // some crystals have been there from the start
static int styleOf(int k) { return k >= ST0 ? (k - ST0) / 256 + 1 : k == DC6 || k == DC8 || k == D3 || k == D5 || k == D7 ? ST_CRYSTAL : ST_CLASSIC; }
static bool shapeOk(int k) { if (k >= ST0) return k < SHAPEN && canStyle(styleOf(k), (k - ST0) % 256) && dieOf(styleOf(k), (k - ST0) % 256) == k; return k >= 0 && (k < SHAPES || (k > DN && k <= DN + NMAX && anyN(k - DN) && dieFor(k - DN) == k)); }
static int plainOf(int k) { return k == DC6 ? D6 : k == DC8 ? D8 : k == DR12 ? D12 : k == D5 ? PRISM5 : k == D7 ? PRISM7 : k >= ST0 && (k - ST0) % 256 != 10 ? dieFor((k - ST0) % 256) : k; }   // what a game takes it for. Not the D10: that one counts from 0
static const char* shapeName(int k) { static char t[SHAPEN][16]; if (k < SHAPES) return SHAPE_NAME[k]; if (k >= ST0) snprintf(t[k], 16, styleOf(k) == ST_PRISM ? "D%d" : "D%d %s", (k - ST0) % 256, STYLE_SHORT[styleOf(k)]); else snprintf(t[k], 16, "D%d", k - DN); return t[k]; }
static const char* shapeTag(int k) { static char t[256][8]; if (k < SHAPES) return SHAPE_TAG[k]; if (k < ST0) return shapeName(k); const int n = (k - ST0) % 256; snprintf(t[n], 8, "D%d", n); return t[n]; }
static bool zeroBased(int k) { return k == D10 || k == D100 || (k >= ST0 && styleOf(k) == ST_THROW); }   // a throwing stick counts 1 with its flat side up and 0 with its round one
static void scaleShape(Shape& s, float k) { for (auto& v : s.verts) v = v * k; for (auto& v : s.c) v = v * k; for (float& d : s.dist) d *= k; for (float& d : s.rest) d *= k; for (float& d : s.bulge) d *= k; for (float& d : s.room) d *= k; s.d *= k; s.half *= k; s.R *= k; s.clip *= k; }

static void numberFaces(Shape& s, bool zero) {   // opposite sides add up to the same total, and corners are kept as even as possible
    int n = s.sides; s.num.assign(n, 0); s.opp.assign(n, -1); for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (dot(s.n[i], s.n[j]) < -.999f) s.opp[i] = j;
    int base = zero ? 0 : 1; if (s.odd) {   /* nothing opposite: high and low ones are mixed as evenly as it goes */
        for (int i = 0; i < n; i++) s.num[i] = i + 1; std::vector<std::vector<int>> nb(n); for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (dot(s.n[i], s.n[j]) > s.near_) nb[i].push_back(j);
        auto cost = [&]() { float c = 0; for (auto& v : nb) { float t = 0; for (int f : v) t += s.num[f] - (n + 1) * .5f; c += t * t; } return c; }; Rng r(n * 17 + 3); float best = cost(); for (int it = 0; it < 4000; it++) { int a = r.i(n), b = r.i(n); std::swap(s.num[a], s.num[b]); float c = cost(); if (c <= best) best = c; else std::swap(s.num[a], s.num[b]); } return;
    }
    if (s.opp[0] < 0) { for (int i = 0; i < n; i++) s.num[i] = i + base; return; }
    std::vector<int> pr; for (int i = 0; i < n; i++) if (s.opp[i] > i) pr.push_back(i); int m = (int)pr.size(); std::vector<int> val(m); for (int i = 0; i < m; i++) val[i] = i;
    std::vector<std::vector<int>> at(s.verts.size()); for (int f = 0; f < n; f++) for (int q : s.fv[f]) at[q].push_back(f);
    auto put = [&]() { for (int i = 0; i < m; i++) { s.num[pr[i]] = val[i] + base; s.num[s.opp[pr[i]]] = n - 1 - val[i] + base; } };
    auto cost = [&]() { put(); float mean = (n - 1) * .5f + base, c = 0; for (auto& a : at) { float t = 0; int k = 0; for (int f : a) t += s.num[f] - mean, k++; c += t * t / std::max(1, k); } return c; };
    Rng r(n * 17 + 3); float best = cost(); for (int it = 0; it < 6000; it++) { int a = r.i(m), b = r.i(m); std::vector<int> o = val; if (a == b) val[a] = n - 1 - val[a]; else std::swap(val[a], val[b]); float c = cost(); if (c <= best) best = c; else val = o; } put();
}
static bool touching(const Shape& s, int a, int b) { if (s.odd) return dot(s.n[a], s.n[b]) > s.near_; int k = 0; for (int i : s.fv[a]) for (int j : s.fv[b]) k += i == j; return k >= 2; }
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
// how big each foot of an odd die is. No odd number of spots spreads evenly over a ball, so the feet of those with few sides are
// trimmed until real throws come out even: the self test "tune" measures that and writes feet.h
#include "feet.h"
static std::vector<float> g_trim;   // while tuning: these instead
static int g_layout = -1;   // and this layout of the spots
static int layoutOf(int n) { if (g_layout >= 0) return g_layout; for (auto& t : ODD_FEET) if (t.n == n) return t.layout; return 0; }
static float footSize(int n, int i) { if (i < (int)g_trim.size()) return g_trim[i]; for (auto& t : ODD_FEET) if (t.n == n) return .2f + (t.p[i] - 48) * .006f; return .34f; }
static float g_thick[2] = { 1.078f, .96f };   // half the thickness of the D5 and D7 prism, where the middle of an end is 1 away from its edges. Only this decides how often they land on an end: the self test "prism" measures it
static float g_bone = .62f;   // how far the two broad sides of a knucklebone are from its middle, where the narrow ones are 1 away: the broad ones come up far more often, as on a real one
static void makeShape(int key) {
    const int st = key >= ST0 ? styleOf(key) : 0, many = st ? (key - ST0) % 256 : 0, pm = st == ST_PRISM ? many - 2 : 0;
    if (st >= ST_STAR) {   // these borrow the body of another die: a stellated one rolls as its hull, a thunderstorm lives in a cube, the other impossible ones in a weighted ball
        const int from = st == ST_STORM ? D6 : st == ST_STAR ? dieFor(many) : dieOf(ST_SPHERE, many); if (g_shape[from].sides == 0) makeShape(from); Shape s = g_shape[from]; s.fx = st;
        if (st == ST_STAR) {   // 6: two tetrahedra through each other, the corners of a cube. 20: a spike on every side of a dodecahedron, the corners of an icosahedron. 12: the last stellation of the dodecahedron, twenty long spikes
            scaleShape(s, many == 12 ? 1.3f : 1.22f); if (many == 12) { for (int f = 0; f < 12; f++) { s.sn.push_back(s.n[f]); s.sd.push_back(s.R * .18759f); } s.sm = 4; } else { for (auto& v : s.verts) { s.sn.push_back(norm(v)); s.sd.push_back(s.R * (many == 6 ? 1 / 3.f : .44721f)); } s.sm = 2; }
            for (int f = 0; f < s.sides; f++) s.room[f] = s.half * (many == 6 ? .62f : many == 20 ? .6f : .5f);
        }
        g_shape[key] = s; return;
    }
    const bool sphere = st == ST_SPHERE, longx = st == ST_BONE || st == ST_THROW, orb = st == ST_BALL || sphere; const int k = !st ? key : orb && many % 2 == 0 && many > 4 ? dieFor(many) : -1;   // an even ball has its flats where the classic one has its sides
    const float P = 1.6180339887f; auto cyc = [](std::vector<vec3>& v, float a, float b, float c) { for (int i = 0; i < 8; i++) { float x = i & 1 ? -a : a, y = i & 2 ? -b : b, z = i & 4 ? -c : c; if ((a == 0 && (i & 1)) || (b == 0 && (i & 2)) || (c == 0 && (i & 4))) continue; v.push_back(vec3(x, y, z)); v.push_back(vec3(z, x, y)); v.push_back(vec3(y, z, x)); } };
    static const float SIZE[SHAPES] = { 1.32f, 1.28f, 1.18f, 1.2f, 1.2f, 1.14f, 1.2f, 1.26f, 1.3f, 1.75f, 1.65f, 1.65f, 1.24f, 1.26f, 1.28f, 1.24f, 1.4f, 1.45f, 1.7f, 1.24f, 1.6f, 1.6f, 1.75f };
    const int gen = k > DN ? k - DN : 0, cut = gen, log_ = st == ST_PILL || st == ST_CRYSTAL || st == ST_STICK ? many : k == D3 ? 3 : k == D5 ? 5 : k == D7 ? 7 : 0;   // log_: the small odd ones are bars with that many sides and pointed ends
    const bool odd = log_ ? log_ % 2 == 1 : st ? st == ST_TOP || st == ST_TWIST || (st == ST_DOUBLE && many / 2 % 2) || (orb && k < 0) : gen > 1 && gen % 2, coin = k == D2 || gen == 1, ball = !st && (k == DZ || cut > 28 || (odd && !log_)), round_ = ball && !odd && (k == DZ || cut >= 60);
    static const float STSIZE[STYLES] = { 0, 1.22f, 1.85f, 1.65f, 1.55f, 1.6f, 1.5f, 1.25f, 2.25f, 1.5f, 2.f, 1.22f, 1, 1, 1, 1, 1, 1 }; const float size = st ? STSIZE[st] : gen == 1 ? SIZE[D2] : gen && odd ? 1.3f + .45f * std::max(0.f, (gen - 21) / 72.f) : gen ? (ball ? 1.3f + .45f * (cut - 28) / 72 : 1.28f) : SIZE[k];   // many sides: a ball with flats on it
    {
        Shape& s = g_shape[key]; s = Shape(); std::vector<vec3>& n = s.n; s.R = 1; s.odd = odd; s.bar = log_ != 0 || longx; s.orb = orb; if (sphere) s.fx = st; int kites = k == D10 || k == D100 ? 5 : k == D14 ? 7 : k == D18 ? 9 : gen > 1 && !odd && cut <= 26 ? cut / 2 : 0, prism = k == DC6 ? 6 : k == DC8 ? 8 : 0;
        if (k == D4) n = { vec3(1, 1, 1), vec3(1, -1, -1), vec3(-1, 1, -1), vec3(-1, -1, 1) };
        if (k == D6) cyc(n, 1, 0, 0);
        if (k == D8) for (int i = 0; i < 8; i++) n.push_back(vec3(i & 1 ? -1.f : 1.f, i & 2 ? -1.f : 1.f, i & 4 ? -1.f : 1.f));
        for (int i = 0; i < kites * 2; i++) { float a = i * PI / kites, e = .73f; n.push_back(vec3(cosf(a) * cosf(e), ((i & 1) != 0 ? -1.f : 1.f) * sinf(e), sinf(a) * cosf(e))); }
        if (k == D16) for (int i = 0; i < 16; i++) { float a = (i >> 1) * PI / 4, e = .62f; n.push_back(vec3(cosf(a) * cosf(e), (i & 1 ? -1.f : 1.f) * sinf(e), sinf(a) * cosf(e))); }   // eight is even, so two pyramids base to base: kites would leave it without opposite sides
        if (gen == 28) for (int i = 0; i < 28; i++) { float a = (i >> 1) * PI / 7, e = .7f; n.push_back(vec3(cosf(a) * cosf(e), (i & 1 ? -1.f : 1.f) * sinf(e), sinf(a) * cosf(e))); }   // the same, because 28 spots on a ball never get equal sides
        if (k == D12) cyc(n, 0, 1, P);
        if (k == D20) { for (int i = 0; i < 8; i++) n.push_back(vec3(i & 1 ? -1.f : 1.f, i & 2 ? -1.f : 1.f, i & 4 ? -1.f : 1.f)); cyc(n, 0, 1 / P, P); }
        if (k == D30) { cyc(n, 1, 0, 0); cyc(n, .5f, P / 2, P * P / 2); }
        if (k == DR12) cyc(n, 1, 1, 0);
        const float Q = 1.41421356f; if (k == D24) cyc(n, 1, 1, 1 + Q); if (k == D48) { cyc(n, 1, 1 + Q, 1 + 2 * Q); cyc(n, 1 + Q, 1, 1 + 2 * Q); }
        if (k == D60) { cyc(n, 1, 1, P * P * P); cyc(n, P * P, P, 2 * P); cyc(n, 2 + P, 0, P * P); }
        if (k == D120) { cyc(n, 1 / P, 1 / P, 3 + P); cyc(n, 2 / P, P, 1 + 2 * P); cyc(n, 1 / P, P * P, 3 * P - 1); cyc(n, 2 * P - 1, 2, 2 + P); cyc(n, P, 3, 2 * P); }
        if (coin) n = { vec3(0, 1, 0), vec3(0, -1, 0) };
        for (int i = 0; i < prism; i++) { float a = i * 2 * PI / prism; n.push_back(vec3(0, cosf(a), sinf(a))); }
        for (int i = 0; i < log_; i++) { float a = i * 2 * PI / log_; n.push_back(vec3(0, cosf(a), sinf(a))); }
        for (int i = 0; i < pm; i++) { float a = i * 2 * PI / pm; n.push_back(vec3(0, cosf(a), sinf(a))); } if (pm) { n.push_back(vec3(1, 0, 0)); n.push_back(vec3(-1, 0, 0)); s.edges = pm; } s.low = k == D4 ? 4 : pm;
        if (st == ST_BONE) n = { vec3(0, 1, 0), vec3(0, -1, 0), vec3(0, 0, 1), vec3(0, 0, -1) };   /* a knucklebone: two broad sides, two narrow ones, and it lies along x */
        if (st == ST_THROW) n = { vec3(0, 1, 0), vec3(0, -1, 0) };   /* half a round stick: the round back, then the flat side */
        float tilt = 0; if (st == ST_TOP || (orb && odd && many != 4)) { tilt = orb ? .3f + .03f * many : .6f; for (int i = 0; i < many; i++) { float a = i * 2 * PI / many; n.push_back(vec3(cosf(a) * cosf(tilt), sinf(tilt), sinf(a) * cosf(tilt))); } }   // all numbers on the upper half, all feet on the lower
        if (orb && many == 4) n = { vec3(1, 1, 1), vec3(1, -1, -1), vec3(-1, 1, -1), vec3(-1, -1, 1) };
        if (st == ST_DOUBLE || st == ST_TWIST) { const int m = many / 2; tilt = m == 2 ? .6f : m == 3 ? .36f : lerpf(.45f, .62f, sat((m - 4) / 8.f)); for (int i = 0; i < many; i++) { float a = ((i >> 1) + (st == ST_TWIST && (i & 1) ? .25f : 0)) * 2 * PI / m; n.push_back(vec3(cosf(a) * cosf(tilt), (i & 1 ? -1.f : 1.f) * sinf(tilt), sinf(a) * cosf(tilt))); } }   // two pyramids base to base; twisted: the lower one is turned by a quarter of a side
        if (odd && ball) {   // spots pushing each other apart on a ball, and a little less the places opposite the others, where the feet go
            const int H = gen, runs = std::min(1500, 90000 / H); const float sq = (50.f / H) * (50.f / H); std::vector<vec3> v(H), keep; float most = 1e9f; const int lay = layoutOf(gen); Rng r(gen * 7 + 1 + lay * 1000);
            for (int go = lay ? 1 : 0; go < (lay ? 3 : gen <= 35 ? 16 : gen <= 63 ? 5 : 1); go++) {
                for (int i = 0; i < H; i++) { float y = 1 - (2 * i + 1.f) / H, a = i * 2.39996323f, q = sqrtf(1 - y * y); v[i] = vec3(cosf(a) * q, y, sinf(a) * q); if (go) { vec3 w; do w = vec3(r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)); while (dot(w, w) > 1 || dot(w, w) < .01f); v[i] = norm(w); } }
                auto shares = [&](int M) { std::vector<float> c(H, 0.f); for (int i = 0; i < M; i++) { float y = 1 - (2 * i + 1.f) / M, a = i * 2.39996323f, q = sqrtf(1 - y * y), m = -2; vec3 d(cosf(a) * q, y, sinf(a) * q); int f = 0; for (int j = 0; j < H; j++) { float e = dot(v[j], d); if (e > m) { m = e; f = j; } } c[f] += (float)H / M; } return c; };   // how much of the ball is closest to each of them, 1 is fair
                std::vector<float> Q(H, 1.f); for (int it = 0; it < runs; it++) { if (it > runs / 3 && it % std::max(10, runs / 50) == 0) { std::vector<float> c = shares(H * 120); for (int i = 0; i < H; i++) Q[i] = clampf(Q[i] / std::max(.5f, powf(c[i], .8f)), .2f, 5.f); }   /* who has too little pushes harder */
                    std::vector<vec3> f(H); for (int i = 0; i < H; i++) for (int j = 0; j < H; j++) for (int g = 0; g < 2; g++) { if (i == j) continue; vec3 e = v[i] - v[j] * (g ? -1.f : 1.f); float l = std::max(.05f, len(e)); f[i] = f[i] + e * ((g ? .35f : Q[j]) / (l * l * l * l)); } float st = .003f * sq * (1 - it / (runs * 1.0833f)); for (int i = 0; i < H; i++) { vec3 e = f[i] * st; float l = len(e); if (l > .05f) e = e * (.05f / l); v[i] = norm(v[i] + e); } }
                std::vector<float> c = shares(std::max(20000, H * 400)); float dev = 0; for (float q : c) dev += (q - 1) * (q - 1); if (dev < most) { most = dev; keep = v; s.share = c; }   /* the start with the most equal share of the ball for every foot is taken */
            }
            n = keep;
        } else if (ball) {   // spots pushing each other apart on a ball, in opposite pairs
            const int H = k == DZ ? 50 : cut / 2, runs = std::min(1200, 60000 / H); const float sq = (50.f / H) * (50.f / H); std::vector<vec3> v(H), keep; float most = 1e9f; Rng r(cut * 7 + 1);
            for (int go = 0; go < (gen && cut <= 60 ? 10 : 1); go++) {   // few sides: from several starts, and the one with the most equal sides is taken
            for (int i = 0; i < H; i++) { float y = (i + .5f) / H, a = i * 2.39996323f, q = sqrtf(1 - y * y); v[i] = vec3(cosf(a) * q, y, sinf(a) * q); if (go) { vec3 w; do w = vec3(r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)); while (dot(w, w) > 1 || dot(w, w) < .01f); v[i] = norm(w); } }
            for (int it = 0; it < runs; it++) { std::vector<vec3> f(H); for (int i = 0; i < H; i++) for (int j = 0; j < H; j++) for (int g = 0; g < 2; g++) { if (i == j) continue; vec3 e = v[i] - v[j] * (g ? -1.f : 1.f); float l = std::max(.05f, len(e)); f[i] = f[i] + e * (1 / (l * l * l * l)); } float st = .0016f * sq * (1 - it / (runs * 1.0833f)); for (int i = 0; i < H; i++) { vec3 e = f[i] * st; float l = len(e); if (l > .05f) e = e * (.05f / l); v[i] = norm(v[i] + e); } }
            if (!gen || cut > 60) { keep = v; break; } const int M = 6000; std::vector<int> c(H, 0); for (int i = 0; i < M; i++) { float y = 1 - (i + .5f) / M, a = i * 2.39996323f, q = sqrtf(1 - y * y), m = 0; vec3 d(cosf(a) * q, y, sinf(a) * q); int f = 0; for (int j = 0; j < H; j++) { float e = fabsf(dot(v[j], d)); if (e > m) { m = e; f = j; } } c[f]++; } float dev = 0; for (int q : c) dev += (q - M / (float)H) * (q - M / (float)H); if (dev < most) { most = dev; keep = v; }
            }
            for (auto& q : keep) { n.push_back(q); n.push_back(q * -1); }
        }
        s.sides = (int)n.size(); s.dist.assign(n.size(), 1.f); if (pm) s.dist[pm] = s.dist[pm + 1] = g_thick[pm > 3]; if (st == ST_BONE) { s.dist[0] = s.dist[1] = g_bone; } if (st == ST_THROW) { s.dist[0] = .28f; s.dist[1] = .72f; } auto extra = [&](vec3 q, float d) { n.push_back(q); s.dist.push_back(d / len(q)); };
        if (coin) for (int i = 0; i < 24; i++) { float a = i * PI / 12; extra(vec3(cosf(a), 0, sinf(a)), 6.6f); }
        if (st == ST_BONE) { const float b = g_bone; for (int e = -1; e < 2; e += 2) { extra(vec3(0, .8f, e * .6f), .8f * b + .6f - .13f); extra(vec3(0, -.92f, e * .39f), .92f * b + .39f - .05f); extra(vec3((float)e, 0, 0), 1.5f); extra(vec3(e * .7f, .71f, 0), 1.05f + .71f * b - .26f); extra(vec3(e * .7f, -.71f, 0), 1.05f + .71f * b - .22f); for (int g = -1; g < 2; g += 2) { extra(vec3(e * .7f, 0, g * .71f), 1.05f + .71f - .3f); extra(vec3(e * .6f, .55f, g * .58f), .9f + .55f * b + .58f - .42f); } } }   /* a rounded belly on one broad side, knobs at both ends: nothing it can stand on but its four sides */
        if (st == ST_THROW) { for (int i = 1; i < 4; i++) for (int e = -1; e < 2; e += 2) { const float a = i * e * .4363f; extra(vec3(0, cosf(a), sinf(a)), 1 - .72f * cosf(a)); } extra(vec3(1, 0, 0), 3.2f); extra(vec3(-1, 0, 0), 3.2f); }   /* the back in seven strips, narrow enough that it rolls on to the middle one: the weight sits .72 under the flat side, the bark is the heavy part */
        for (auto& v : n) v = norm(v); float clip = 0, gap = 9; if (orb) { std::vector<vec3> u = n; if (odd) for (auto& v : n) u.push_back(v * -1); for (size_t a = 0; a < u.size(); a++) for (size_t b = a + 1; b < u.size(); b++) gap = std::min(gap, acosf(clampf(dot(u[a], u[b]), -1, 1)) * (sphere ? .1f : .42f)); clip = 1 / cosf(gap); }   // the flats never quite touch
        std::vector<float> dome(s.sides, 1.f); if (odd) {   // the feet: a corner cut off opposite every number
            float mean = 0; std::vector<vec3> u(n.begin(), n.begin() + s.sides); for (auto& a : u) { float m = -2; for (auto& b : u) if (&a != &b) m = std::max(m, dot(a, b)); mean += acosf(m) / s.sides; } s.near_ = cosf(std::min(3.1f, std::max(mean * 1.5f, st == ST_DOUBLE || st == ST_TWIST ? tilt * 2.5f : 0.f)));
            for (int i = 0; i < s.sides; i++) { if (orb || st == ST_TOP) { extra(u[i] * -1, orb ? clip * cosf(gap * .75f) : .85f); continue; } float m = -2; for (auto& b : u) m = std::max(m, dot(b, u[i] * -1)); const float t = acosf(std::min(1.f, m)); const float p = log_ == 3 ? .43f : log_ == 5 ? .38f : log_ ? .34f : st == ST_DOUBLE ? .24f : st ? .32f : footSize(gen, i); extra(u[i] * -1, cosf(t * p) / cosf(t * (1 - p))); if (log_) dome[i] = 1 / cosf(t * (1 - p)); }
        }
        if (st == ST_TOP) { const float r = .9f * 1.85f / (2 * cosf(tilt)); for (int i = 0; i < many * (1 + many % 2); i++) { float a = i * 2 * PI / many + (i >= many ? PI : 0); extra(vec3(cosf(a), 0, sinf(a)), r); } extra(vec3(0, 1, 0), .5f / sinf(tilt)); }   // a belt around the waist and a flat crown; the lower end stays pointed
        if (st == ST_PILL) for (int e = 0; e < 2; e++) for (float g : { .38f, .77f, 1.08f }) for (int i = 0; i < log_; i++) { float a = i * 2 * PI / log_; extra(vec3((e ? -1.f : 1.f) * sinf(g), cosf(g) * cosf(a), cosf(g) * sinf(a)), 1 + sinf(g) * (1.19f * dome[0] - .19f)); }   // round ends, a ball's width apart: on none of their facets does it stay lying
        else for (int e = 0; e < 2; e++) for (int i = 0; i < log_; i++) { float a = i * 2 * PI / log_; extra(vec3((e ? -1.f : 1.f) * .72f, .69f * cosf(a), .69f * sinf(a)), (st == ST_STICK ? 3.1f : 1.55f) * dome[0]); }   // long enough that it cannot stand on a point
        for (int e = 0; e < 2; e++) for (int i = 0; i < prism; i++) { float a = i * 2 * PI / prism, L = prism == 6 ? 1.55f : 1.75f; vec3 q((e ? -1.f : 1.f) * .72f, .69f * cosf(a), .69f * sinf(a)); extra(q, .72f * L + .69f); }
        for (auto& v : n) v = norm(v); int N = (int)n.size(); s.fv.assign(N, {});
        if (st == ST_TOP) { double sum = 0; int cnt = 0; const int M = 64; for (int y = 0; y < M; y++) for (int z = 0; z < M; z++) for (int x = 0; x < M; x++) { vec3 q((x + .5f) * 5 / M - 2.5f, (y + .5f) * 5 / M - 2.5f, (z + .5f) * 5 / M - 2.5f); bool in = true; for (int f = 0; f < N && in; f++) in = dot(n[f], q) < s.dist[f]; if (in) { sum += q.y; cnt++; } } const float c = (float)(sum / std::max(1, cnt)); for (int f = 0; f < N; f++) s.dist[f] -= n[f].y * c; }   // everything turns around the center of mass
        const float reach = odd && ball && N > 40 ? cosf(5 * sqrtf(4.f / N)) : -2;   // planes too far apart never meet in a corner
        for (int a = 0; a < N; a++) for (int b = a + 1; b < N; b++) { if (dot(n[a], n[b]) < reach) continue; vec3 ab = cross(n[a], n[b]); for (int c = b + 1; c < N; c++) { if (dot(n[a], n[c]) < reach) continue;
            float det = dot(n[c], ab); if (fabsf(det) < 1e-4f) continue; vec3 v = (cross(n[b], n[c]) * s.dist[a] + cross(n[c], n[a]) * s.dist[b] + ab * s.dist[c]) * (1 / det); bool in = true; for (int q = 0; q < N && in; q++) if (dot(n[q], v) > s.dist[q] + 1e-4f) in = false; if (!in) continue;
            bool dup = false; for (auto& w : s.verts) if (len(w - v) < 1.5e-3f) dup = true; if (!dup) s.verts.push_back(v);
        } }
        for (auto& v : s.verts) s.R = std::max(s.R, len(v)); if (orb) s.R = clip; float sc = size / s.R; s.R = size; for (auto& v : s.verts) v = v * sc; for (auto& d : s.dist) d *= sc; s.d = *std::min_element(s.dist.begin(), s.dist.end()); s.half = 1e9f; const bool old = !st && k <= D30;
        for (int f = 0; f < N; f++) {
            vec3 c; for (int i = 0; i < (int)s.verts.size(); i++) if (dot(s.verts[i], n[f]) > s.dist[f] - 2e-3f) { s.fv[f].push_back(i); c = c + s.verts[i]; } c = c * (1.f / std::max<size_t>(1, s.fv[f].size()));
            vec3 up(0, 1, 0); float best = -1; for (int i : s.fv[f]) { float w = len(s.verts[i] - c); if (kites) w = fabsf(s.verts[i].y); if (w > best + 1e-3f) { best = w; up = s.verts[i] - c; } }
            if (k == D6) up = fabsf(n[f].y) > .9f ? vec3(0, 0, -1) : vec3(0, 1, 0); if (k == D10 || k == D100) c = c - norm(up) * (s.R * .04f); if (coin) up = vec3(0, 0, -1); if ((prism || log_ || longx) && fabsf(n[f].x) < .99f) up = cross(vec3(1, 0, 0), n[f]); if (st >= ST_TOP) up = vec3(0, n[f].y < 0 ? -1.f : 1.f, 0); if (ball || orb || (st && fabsf(n[f].y) > .95f)) { c = n[f] * s.dist[f]; up = fabsf(n[f].y) > .95f ? vec3(0, 0, -1) : vec3(0, 1, 0); } if (pm) { c = n[f] * s.dist[f]; up = f < pm ? cross(vec3(1, 0, 0), n[f]) : vec3(0, -1, 0); }
            auto room = [&](vec3 q, int* near_) { float in = 1e9f; for (int g = 0; g < N; g++) if (g != f) { float t = dot(n[f], n[g]); if (t > -.99f) { float e = (s.dist[g] - dot(q, n[g])) / sqrtf(std::max(1e-6f, 1 - t * t)); if (e < in) { in = e; if (near_) *near_ = g; } } } return in; };
            if (!old && !round_ && !orb && !pm && f < s.sides) { float st = s.R * .05f; for (int it = 0; it < 400; it++, st *= .985f) { int g = 0; room(c, &g); vec3 w = n[g] - n[f] * dot(n[g], n[f]); c = c - norm(w) * st; } }   /* the middle of the biggest circle that fits */
            s.c.push_back(c); s.up.push_back(norm(up - n[f] * dot(up, n[f]))); if (f < s.sides) s.half = std::min(s.half, k == D4 ? best * 1.0f : room(c, nullptr));
        }
        if (round_) { float mean = 0; for (int a = 0; a < N; a++) { float m = -1; for (int b = 0; b < N; b++) if (a != b) m = std::max(m, dot(n[a], n[b])); mean += acosf(m) / N; } s.clip = s.d / cosf(mean * .5f); s.half = s.d * tanf(mean * .5f) * .96f; }
        if (orb) { s.clip = clip * sc; s.half = sqrtf(s.clip * s.clip - sc * sc) * .97f; if (sphere) s.half = s.clip * sinf(gap * 5) * .7f; }   /* a weighted sphere: the flats are only as big as the weight needs to hold it still, the numbers are written around them */
        s.room.assign(N, s.half); for (int f = 0; f < pm + 2 && pm; f++) s.room[f] = sc * (f < pm ? tanf(PI / pm) : 1.f) * .98f;   /* a long side carries two numbers, one over the other */
        s.like = odd ? std::max(28, 2 * s.sides) : orb || log_ >= 8 || prism >= 8 || (st && many >= 14) ? std::max(28, s.sides) : s.sides; for (int f = 0; f < N; f++) { if (f < s.sides) s.rest.push_back(k == D4 ? s.d : odd ? s.dist[s.sides + f] : s.dist[f]); float m = 0; for (int i : s.fv[f]) m = std::max(m, len(s.verts[i]) * 1.005f); s.bulge.push_back(log_ && f < s.sides ? dome[f] * sc : m); }
        bool z = zeroBased(key); numberFaces(s, z); if (gen == 1) { s.num = { 1, 1 }; s.spin = s.num; } else if (pm) { s.num = pm == 3 ? std::vector<int>{ 2, 3, 4, 5, 1 } : std::vector<int>{ 5, 2, 6, 3, 4, 7, 1 }; spinFaces(s, z); /* lowest and highest on the ends, so that the average stays the same however often it lands on one */ } else if (st == ST_BONE) { s.num = { 4, 3, 1, 6 }; s.spin = s.num; /* as the Greeks and Romans counted them: the broad sides 3 and 4, the narrow ones 1 and 6 */ } else if (st == ST_THROW) { s.num = { 0, 1 }; s.spin = s.num; std::swap(s.rest[0], s.rest[1]); s.room[1] = sc * .5f; /* the flat side up counts 1. It lies on what is opposite, and that is not equally far away here */ } else spinFaces(s, z);   /* a D1 is a coin with a 1 on both sides */
        if (orb) { s.verts.clear(); const int M = N > 16 ? 8 : 12; for (int f = 0; f < N; f++) { s.fv[f].clear(); const float r = sqrtf(std::max(0.f, s.clip * s.clip - s.dist[f] * s.dist[f])); const vec3 e = cross(s.up[f], n[f]); for (int i = 0; i < M; i++) { const float a = i * 2 * PI / M; s.fv[f].push_back((int)s.verts.size()); s.verts.push_back(n[f] * s.dist[f] + e * (cosf(a) * r) + s.up[f] * (sinf(a) * r)); } } }   /* the corners were only needed to number it: what is left of them are the rims */
    }
}
static void makeShapes() { for (int k = 0; k < SHAPES; k++) makeShape(k); makeShape(PRISM5); makeShape(PRISM7); }
static int countOf(int shape);
static int sidesOf(int shape) { return shape >= ST0 && styleOf(shape) == ST_BONE ? 4 : countOf(shape); }   // a knucklebone has four sides that count 1, 3, 4 and 6
static const int EXTRAS = 10; static const int EXTRA[EXTRAS][2] = { { ST_TESS, 24 }, { ST_FRACTAL, 8 }, { ST_STORM, 6 }, { ST_MORPH, 10 }, { ST_MOEBIUS, 6 }, { ST_STAR, 20 }, { ST_SPHERE, 12 }, { ST_BONE, 4 }, { ST_THROW, 2 }, { ST_TOP, 6 } };   // the strange ones also stand in the list of dice to add, below the ordinary ones
static const char* EXTRA_NAME[EXTRAS] = { "Tesseract", "Fractal", "Lightning", "Liquid chrome", "Moebius band", "Stellated D20", "Weighted sphere", "Knucklebone", "Throwing stick", "Teetotum" };
static int fromMenu(int k) { return k == D5 ? PRISM5 : k == D7 ? PRISM7 : k; }   // the long crystals are only in the Style menu
static void needShape(int k) { if (g_shape[k].sides == 0) makeShape(k); }
static int countOf(int shape) { const Shape& s = g_shape[shape]; return *std::max_element(s.num.begin(), s.num.end()) - (zeroBased(shape) ? 0 : 1) + 1; }   // how many different results
