// pocket.h - a hollow inside a stone: a bubble, a faceted hole, a gap thinner than a few waves of light, or a grid of tiny holes.
// The same rules as shaders/pocket.glsl. There a ray picks one way at each wall by chance; here it takes both, so the numbers have no noise.
#pragma once
#include "gem.h"

enum { PK_NONE, PK_BUBBLE, PK_FACET, PK_GAP, PK_GRID, NPK };
static const char* PK_NAME[NPK] = { "None, solid", "Bubble", "Faceted hole", "Thin gap", "Tiny grid" };
enum { GAS_VACUUM, GAS_AIR, GAS_NEON, GAS_ARGON, GAS_XENON, NGAS };
static const char* GAS_NAME[NGAS] = { "Vacuum", "Air", "Glowing neon", "Glowing argon", "Glowing xenon" };
static const float GAS_N[NGAS] = { 1, 1.000277f, 1.000067f, 1.000281f, 1.000702f };   // at one atmosphere
struct Pocket { int kind, fill; float size, z, up, dn, twist, tilt, nm; int sides; };   // size: share of the biggest that fits there. z: -1 bottom to 1 top. up, dn: slopes of a faceted hole. nm: how thick the gap is, or how far apart the holes of the grid
struct Hole { int kind = 0, fill = 0, n = 0; vec3 c = V(0, 0, 0), ax = V(0, 0, 1), e1 = V(1, 0, 0); float r = 0, nm = 0, ng = 1, vol = 0, top = 0, bot = 0; float pl[24][4] = {}; };   // a pocket fitted into a stone. top, bot: how far its points reach
static Pocket pocketOf(int kind) {   // starts where a search over a few cuts in diamond and rutile found each kind to help the most; except the faceted hole, which only helps when it is too small to see
    Pocket p = { kind, GAS_VACUUM, .92f, -.46f, 35, 45, 0, 0, 360, 8 }; if (kind == PK_FACET) { p.size = .8f; p.z = 0; } if (kind == PK_GAP) { p.size = .96f; p.z = .7f; p.tilt = 7; } if (kind == PK_GRID) { p.size = 1; p.z = -.28f; p.nm = 188; } return p;
}

static Hole makeHole(const Stone& s, const Pocket& k) {
    Hole h; if (k.kind <= PK_NONE || k.kind >= NPK) return h; h.fill = clampi(k.fill, 0, NGAS - 1); h.ng = GAS_N[h.fill]; h.nm = k.nm; const float tw = k.twist * PI / 180, tl = k.tilt * PI / 180; h.ax = V(sinf(tl) * cosf(tw), sinf(tl) * sinf(tw), cosf(tl)); h.e1 = V(-sinf(tw), cosf(tw), 0);
    float zt = 9, zb = -9; for (int i = 0; i < s.n; i++) { float z = s.pl[i][2]; if (z > 1e-4f) zt = tmin(zt, s.pl[i][3] / z); if (z < -1e-4f) zb = tmax(zb, s.pl[i][3] / z); } h.c = V(0, 0, (zt + zb) * .5f + clampf(k.z, -1, 1) * .9f * (zt - zb) * .5f);
    const int N = clampi(k.sides, 3, 12); const float up = tanf(clampf(k.up, 4, 82) * PI / 180), dn = tanf(clampf(k.dn, 4, 82) * PI / 180); std::vector<vec3> v; if (k.kind == PK_FACET) { v.push_back(V(0, 0, up)); v.push_back(V(0, 0, -dn)); const float R = 1 / cosf(PI / N); for (int i = 0; i < N; i++) { float a = tw + (i + .5f) * TAU / N; v.push_back(V(R * cosf(a), R * sinf(a), 0)); } }
    float fit = 9; for (int i = 0; i < s.n; i++) { const vec3 n = plN(s, i); float room = s.pl[i][3] - .012f - dot(n, h.c), g = 1; if (k.kind == PK_FACET) { g = -9; for (vec3 q : v) g = tmax(g, dot(n, q)); } if (k.kind == PK_GAP) { float c = dot(n, h.ax); g = sqrtf(tmax(0.f, 1 - c * c)); } if (room <= 0) return h; if (g > 1e-5f) fit = tmin(fit, room / g); }   // never through a facet, whatever the stone
    h.r = fit * clampf(k.size, .02f, 1); if (h.r < .004f || h.r > 3) return h; h.kind = k.kind; h.top = h.r * up; h.bot = h.r * dn; if (h.kind == PK_BUBBLE) h.vol = 4 / 3.f * PI * h.r * h.r * h.r; if (h.kind == PK_GRID) h.vol = .5f * 4 / 3.f * PI * h.r * h.r * h.r;
    if (h.kind == PK_FACET) { h.vol = N * tanf(PI / N) * h.r * h.r * (h.top + h.bot) / 3; h.n = N * 2; for (int i = 0; i < h.n; i++) { float a = tw + (i % N) * TAU / N, t = atanf(i < N ? up : dn); vec3 n = V(sinf(t) * cosf(a), sinf(t) * sinf(a), i < N ? cosf(t) : -cosf(t)); h.pl[i][0] = n.x; h.pl[i][1] = n.y; h.pl[i][2] = n.z; h.pl[i][3] = h.r * sinf(t) + dot(n, h.c); } }
    return h;
}
static bool holeWall(const Hole& h, vec3 p, vec3 d, bool in, float& t, vec3& m) {   // wall() of pocket.glsl
    t = 1e9f; m = d; if (h.kind == PK_GAP) { float dn = dot(d, h.ax); if (fabsf(dn) < 1e-6f) return false; t = dot(h.c - p, h.ax) / dn; vec3 x = p + d * t - h.c; m = dn > 0 ? h.ax : h.ax * -1.f; return t > 1e-4f && dot(x, x) < h.r * h.r; }
    if (h.kind == PK_FACET) { float t0 = -1e9f, t1 = 1e9f; vec3 a = d, b = d; for (int i = 0; i < h.n; i++) { vec3 N = V(h.pl[i][0], h.pl[i][1], h.pl[i][2]); float dn = dot(N, d), x = h.pl[i][3] - dot(N, p); if (fabsf(dn) < 1e-7f) { if (x < 0 && !in) return false; continue; } x /= dn; if (dn < 0) { if (x > t0) { t0 = x; a = N * -1.f; } } else if (x < t1) { t1 = x; b = N; } } if (in) { t = tmax(t1, 0.f); m = b; return true; } t = t0; m = a; return t0 > 1e-4f && t0 < t1; }
    vec3 v = p - h.c; float b = dot(v, d), D = b * b - dot(v, v) + h.r * h.r; if (in) { t = tmax(-b + sqrtf(tmax(D, 0.f)), 0.f); m = norm(v + d * t); return true; } if (D <= 0) return false; t = -b - sqrtf(D); m = norm(v + d * t) * -1.f; return t > 1e-4f;
}
static float holeFilm(float ci, float n, float ng, float nm, float l) {   // film() of pocket.glsl, for light without a polarization
    const float kk = n * n * (1 - ci * ci), z = TAU * nm / l; if (kk < ng * ng) { float ct = sqrtf(1 - kk / (ng * ng)), s = sinf(z * ng * ct), a = (n * ci - ng * ct) / (n * ci + ng * ct), b = (ng * ci - n * ct) / (ng * ci + n * ct), out = 0; for (float R : { a * a, b * b }) { float f = 4 * R * s * s; out += .5f * f / tmax((1 - R) * (1 - R) + f, 1e-9f); } return out; }
    float w = sqrtf(kk - ng * ng), e = expf(-2 * z * w), out = 0; w /= n; for (float g : { 1.f, ng * ng / (n * n) }) out += .5f * (1 - e) * (1 - e) / tmax(1 - 2 * e * cosf(4 * atan2f(w, g * ci)) + e * e, 1e-9f); return out;
}
static float holeGrid(const Hole& h, vec3 k, float l, vec3& best) {   // grid() of pocket.glsl, but off the strongest planes only
    const vec3 e2 = cross(h.ax, h.e1), c = V(dot(k, h.e1), dot(k, e2), dot(k, h.ax)); float sum = 0, top = -1; const float a = .70710678f, b = .57735027f; static const float L[13][4] = { { 1, 0, 0, 1 }, { 0, 1, 0, 1 }, { 0, 0, 1, 1 }, { a, a, 0, a }, { a, -a, 0, a }, { a, 0, a, a }, { a, 0, -a, a }, { 0, a, a, a }, { 0, a, -a, a }, { b, b, b, b }, { -b, b, b, b }, { b, -b, b, b }, { -b, -b, b, b } };
    for (auto& q : L) { float x = (2 * h.nm * q[3] * fabsf(dot(c, V(q[0], q[1], q[2]))) / l - 1) / .022f, w = 14 * expf(-.5f * x * x); sum += w; if (w > top) { top = w; best = h.e1 * q[0] + e2 * q[1] + h.ax * q[2]; } } return sum;
}
static bool holeSpan(const Hole& h, vec3 p, vec3 d, float& t0, float& t1) { vec3 v = p - h.c; float b = dot(v, d), D = b * b - dot(v, v) + h.r * h.r; if (D <= 0) return false; D = sqrtf(D); t0 = tmax(-b - D, 0.f); t1 = -b + D; return t1 > t0 + 1e-5f; }
static bool snell(vec3 I, vec3 N, float e, vec3& o) { vec3 t = (I - N * dot(I, N)) * e; float k = 1 - dot(t, t); if (k < 0) return false; o = t - N * sqrtf(k); return true; }   // N faces the ray
static float stays(float cd, float cg, float n) { cd = fabsf(cd); cg = fabsf(cg); n = fabsf(n); float a = (n * cd - cg) / (n * cd + cg), b = (cd - n * cg) / (cd + n * cg); return .5f * (a * a + b * b); }   // the share a wall reflects. cd, cg: cosines in the stone and in the gas

// Follow light that is already inside a hollow stone, both ways at every wall, until less than `least` is left of a branch.
// next(p, d, t): the facet ahead. face(i): its normal. push(i): its grooves. index(d): for this direction. out(way, share, bounces): a part that gets out
template <class NX, class FC, class PU, class IX, class OT> static void hollowGo(const Hole& H, vec3 p0, vec3 d0, float a0, float least, float ab, float lam, NX next, FC face, PU push, IX index, OT out) {
    struct B { vec3 p, d; float a; int b, steps; bool in; }; B st[64]; int k = 0, left = 900; auto add = [&](vec3 p, vec3 d, float a, int b, int steps, bool in) { if (a > least && steps < 60 && k < 64) { B q = { p, d, a, b, steps, in }; st[k++] = q; } }; add(p0, d0, a0, 0, 0, false); const float nm = lam * 1000;
    while (k && left-- > 0) {
        B q = st[--k]; const float n = index(q.d); float t; vec3 m, o; auto mirror = [&](vec3 N) { return q.d - N * (2 * dot(q.d, N)); };
        if (q.in) { holeWall(H, q.p, q.d, true, t, m); q.p += q.d * t; if (!snell(q.d, m * -1.f, H.ng / n, o)) { add(q.p, mirror(m), q.a, q.b, q.steps + 1, true); continue; } float R = stays(dot(o, m), dot(q.d, m), n / H.ng); add(q.p, mirror(m), q.a * R, q.b + 1, q.steps + 1, true); add(q.p, o, q.a * (1 - R), q.b, q.steps + 1, false); continue; }
        const int h = next(q.p, q.d, t); if (h < 0) continue; float x, x1;
        if (H.kind == PK_GRID) { vec3 hn; if (holeSpan(H, q.p, q.d, x, x1)) { float mu = holeGrid(H, q.d * n, nm, hn), L = x1 - x, e = expf(-mu * L); if (1 - e > .01f) { float z = x + 1 / mu - L * e / (1 - e); add(q.p + q.d * z, mirror(hn), q.a * (1 - e) * expf(-ab * z), q.b + 1, q.steps + 1, false); q.a *= e; } } }
        else if (holeWall(H, q.p, q.d, false, x, m) && x < t) {
            q.p += q.d * x; q.a *= expf(-ab * x); if (H.kind == PK_GAP) { float R = holeFilm(dot(q.d, m), fabsf(n), H.ng, H.nm, nm); add(q.p, mirror(m), q.a * R, q.b + 1, q.steps + 1, false); add(q.p, q.d, q.a * (1 - R), q.b, q.steps + 1, false); continue; }
            if (!snell(q.d, m * -1.f, n / H.ng, o)) { add(q.p, mirror(m), q.a, q.b + 1, q.steps + 1, false); continue; } float R = stays(dot(q.d, m), dot(o, m), n / H.ng); add(q.p, mirror(m), q.a * R, q.b + 1, q.steps + 1, false); add(q.p, o, q.a * (1 - R), q.b, q.steps + 1, true); continue; }
        q.p += q.d * t; q.a *= expf(-ab * t); const vec3 N = face(h); vec3 way = (q.d - N * dot(q.d, N)) * n + push(h); float c = 1 - dot(way, way); if (c >= 0) { way = way + N * sqrtf(c); float R = stays(dot(q.d, N), dot(way, N), n); out(way, q.a * (1 - R), q.b); q.a *= R; } add(q.p, mirror(N), q.a, q.b + 1, q.steps + 1, false);
    }
}
