// pocket.h - a hollow inside a stone: a bubble, a faceted hole, a gap thinner than a few waves of light, or a grid of tiny holes.
// The same rules as shaders/pocket.glsl. There a ray picks one way at each wall by chance; here it takes both, so the numbers have no noise.
#pragma once
#include "gem.h"

enum { PK_NONE, PK_BUBBLE, PK_FACET, PK_GAP, PK_GRID, PK_SHIFT, PK_SHEET, NPK };   // SHIFT: a grid whose spacing grows from bottom to top. SHEET: fine lines written in a flat sheet, which split light like a CD
static const char* PK_NAME[NPK] = { "None, solid", "Bubble", "Faceted hole", "Thin gap", "Tiny grid", "Rainbow grid", "Rainbow sheet" };
enum { GAS_VACUUM, GAS_AIR, GAS_NEON, GAS_ARGON, GAS_XENON, IN_WATER, IN_RUBY, IN_RUTILE, IN_GOLD, NGAS };
static const char* GAS_NAME[NGAS] = { "Vacuum", "Air", "Glowing neon", "Glowing argon", "Glowing xenon", "Water", "Ruby", "Rutile", "Gold" };
static const float GAS_N[NGAS] = { 1, 1.000277f, 1.000067f, 1.000281f, 1.000702f, 1.333f, 1.77f, 2.616f, 1 };   // the gases at one atmosphere
static const int IN_MAT[NGAS] = { -1, -1, -1, -1, -1, 56, 9, 24, 48 };   // the lab material a filling is made of
static bool roomy(int kind) { return kind == PK_BUBBLE || kind == PK_FACET; }   // big enough to put something in
static bool gridded(int kind) { return kind == PK_GRID || kind == PK_SHIFT; }
struct Pocket { int kind, fill; float size, z, up, dn, twist, tilt, nm; int sides; float rough; };   // size: share of the biggest that fits there. z: -1 bottom to 1 top. up, dn: slopes of a faceted hole. nm: how thick the gap is, or how far apart the holes of the grid
struct Hole { int kind = 0, fill = 0, n = 0; vec3 c = V(0, 0, 0), ax = V(0, 0, 1), e1 = V(1, 0, 0); float r = 0, nm = 0, ng = 1, S = 0, C = 0, rough = 0, vol = 0, top = 0, bot = 0; float pl[24][4] = {}; };   // a pocket fitted into a stone. top, bot: how far its points reach
static Pocket pocketOf(int kind) {   // starts where a search over a few cuts in diamond and rutile found each kind to help the most; except the faceted hole, which only helps when it is too small to see
    Pocket p = { kind, GAS_VACUUM, .92f, -.46f, 35, 45, 0, 0, 360, 8 }; if (kind == PK_FACET) { p.size = .8f; p.z = 0; } if (kind == PK_GAP) { p.size = .96f; p.z = .7f; p.tilt = 7; } if (gridded(kind)) { p.size = 1; p.z = -.28f; p.nm = 188; } if (kind == PK_SHEET) { p.size = .96f; p.z = .5f; p.nm = 1000; } return p;
}

// what can be put on the outside of a stone. The film goes on every facet; the others go behind it, as in old rhinestones and opal doublets
enum { SK_NONE, SK_FILM, SK_SILVER, SK_GOLD, SK_COLOR, SK_BLACK, NSK };
static const char* SK_NAME[NSK] = { "Nothing", "Rainbow film", "Silver foil", "Gold foil", "Colored foil", "Black paint" };
struct Skin { int kind; float nm, hue; };   // nm: how thick the film is. hue: 0 to 1 round the color wheel, for the colored foil
static vec3 hueOf(float h) { auto c = [&](float o) { float x = fabsf((h + o - floorf(h + o)) * 6 - 3) - 1; return clampf(x, 0, 1); }; return V(c(0), c(.6667f), c(.3333f)); }
static vec3 foilColor(const Skin& k) { if (k.kind == SK_GOLD) return V(1, .70f, .34f); if (k.kind != SK_COLOR) return V(.95f, .95f, .95f); vec3 h = hueOf(k.hue); return V(.05f + .9f * h.x, .05f + .9f * h.y, .05f + .9f * h.z); }
static float backShare(const Skin& k, float ci, float n, float um);
static bool backed(const Skin* k, vec3 N) { return k && k->kind > SK_FILM && N.z < -.02f; }

static Hole makeHole(const Stone& s, const Pocket& k) {
    Hole h; if (k.kind <= PK_NONE || k.kind >= NPK) return h; h.fill = clampi(k.fill, 0, NGAS - 1); if (!roomy(k.kind)) h.fill = tmin(h.fill, (int)GAS_AIR); h.ng = GAS_N[h.fill]; h.rough = clampf(k.rough, 0, 1); if (h.fill >= IN_WATER && h.fill != IN_GOLD) { const Optics o = opticsOf(IN_MAT[h.fill]); h.S = o.S; h.C = o.C; } h.nm = k.nm; const float tw = k.twist * PI / 180, tl = k.tilt * PI / 180; h.ax = V(sinf(tl) * cosf(tw), sinf(tl) * sinf(tw), cosf(tl)); h.e1 = V(-sinf(tw), cosf(tw), 0);
    float zt = 9, zb = -9; for (int i = 0; i < s.n; i++) { float z = s.pl[i][2]; if (z > 1e-4f) zt = tmin(zt, s.pl[i][3] / z); if (z < -1e-4f) zb = tmax(zb, s.pl[i][3] / z); } h.c = V(0, 0, (zt + zb) * .5f + clampf(k.z, -1, 1) * .9f * (zt - zb) * .5f);
    const int N = clampi(k.sides, 3, 12); const float up = tanf(clampf(k.up, 4, 82) * PI / 180), dn = tanf(clampf(k.dn, 4, 82) * PI / 180); std::vector<vec3> v; if (k.kind == PK_FACET) { v.push_back(V(0, 0, up)); v.push_back(V(0, 0, -dn)); const float R = 1 / cosf(PI / N); for (int i = 0; i < N; i++) { float a = tw + (i + .5f) * TAU / N; v.push_back(V(R * cosf(a), R * sinf(a), 0)); } }
    float fit = 9; for (int i = 0; i < s.n; i++) { const vec3 n = plN(s, i); float room = s.pl[i][3] - .012f - dot(n, h.c), g = 1; if (k.kind == PK_FACET) { g = -9; for (vec3 q : v) g = tmax(g, dot(n, q)); } if (k.kind == PK_GAP || k.kind == PK_SHEET) { float c = dot(n, h.ax); g = sqrtf(tmax(0.f, 1 - c * c)); } if (room <= 0) return h; if (g > 1e-5f) fit = tmin(fit, room / g); }   // never through a facet, whatever the stone
    h.r = fit * clampf(k.size, .02f, 1); if (h.r < .004f || h.r > 3) return h; h.kind = k.kind; h.top = h.r * up; h.bot = h.r * dn; if (h.kind == PK_BUBBLE) h.vol = 4 / 3.f * PI * h.r * h.r * h.r; if (gridded(h.kind)) h.vol = .5f * 4 / 3.f * PI * h.r * h.r * h.r;
    if (h.kind == PK_FACET) { h.vol = N * tanf(PI / N) * h.r * h.r * (h.top + h.bot) / 3; h.n = N * 2; for (int i = 0; i < h.n; i++) { float a = tw + (i % N) * TAU / N, t = atanf(i < N ? up : dn); vec3 n = V(sinf(t) * cosf(a), sinf(t) * sinf(a), i < N ? cosf(t) : -cosf(t)); h.pl[i][0] = n.x; h.pl[i][1] = n.y; h.pl[i][2] = n.z; h.pl[i][3] = h.r * sinf(t) + dot(n, h.c); } }
    return h;
}
static bool holeWall(const Hole& h, vec3 p, vec3 d, bool in, float& t, vec3& m) {   // wall() of pocket.glsl
    t = 1e9f; m = d; if (h.kind == PK_GAP || h.kind == PK_SHEET) { float dn = dot(d, h.ax); if (fabsf(dn) < 1e-6f) return false; t = dot(h.c - p, h.ax) / dn; vec3 x = p + d * t - h.c; m = dn > 0 ? h.ax : h.ax * -1.f; return t > 1e-4f && dot(x, x) < h.r * h.r; }
    if (h.kind == PK_FACET) { float t0 = -1e9f, t1 = 1e9f; vec3 a = d, b = d; for (int i = 0; i < h.n; i++) { vec3 N = V(h.pl[i][0], h.pl[i][1], h.pl[i][2]); float dn = dot(N, d), x = h.pl[i][3] - dot(N, p); if (fabsf(dn) < 1e-7f) { if (x < 0 && !in) return false; continue; } x /= dn; if (dn < 0) { if (x > t0) { t0 = x; a = N * -1.f; } } else if (x < t1) { t1 = x; b = N; } } if (in) { t = tmax(t1, 0.f); m = b; return true; } t = t0; m = a; return t0 > 1e-4f && t0 < t1; }
    vec3 v = p - h.c; float b = dot(v, d), D = b * b - dot(v, v) + h.r * h.r; if (in) { t = tmax(-b + sqrtf(tmax(D, 0.f)), 0.f); m = norm(v + d * t); return true; } if (D <= 0) return false; t = -b - sqrtf(D); m = norm(v + d * t) * -1.f; return t > 1e-4f;
}
static float holeFilm(float ci, float n, float ng, float nm, float l) {   // film() of pocket.glsl, for light without a polarization
    const float kk = n * n * (1 - ci * ci), z = TAU * nm / l; if (kk < ng * ng) { float ct = sqrtf(1 - kk / (ng * ng)), s = sinf(z * ng * ct), a = (n * ci - ng * ct) / (n * ci + ng * ct), b = (ng * ci - n * ct) / (ng * ci + n * ct), out = 0; for (float R : { a * a, b * b }) { float f = 4 * R * s * s; out += .5f * f / tmax((1 - R) * (1 - R) + f, 1e-9f); } return out; }
    float w = sqrtf(kk - ng * ng), e = expf(-2 * z * w), out = 0; w /= n; for (float g : { 1.f, ng * ng / (n * n) }) out += .5f * (1 - e) * (1 - e) / tmax(1 - 2 * e * cosf(4 * atan2f(w, g * ci)) + e * e, 1e-9f); return out;
}
static float holeN(const Hole& h, float um) { return h.S > 0 ? sqrtf(tmax(.01f, 1 + h.S * um * um / (um * um - h.C))) : h.ng; }
static float holeAbsorb(const Hole& h, float l) { auto B = [&](float m, float s) { float x = (l - m) / s; return expf(-.5f * x * x); }; return h.fill == IN_RUBY ? 2.4f * B(415, 42) + 2 * B(550, 42) + 1.2f * B(480, 34) : h.fill == IN_RUTILE ? .5f * B(400, 32) : 0; }
static float goldBack(float l, float ci) { float t = clampf((l - 470) / 120, 0, 1), r = .36f + .61f * t * t * (3 - 2 * t); return r + (1 - r) * powf(1 - tmin(1.f, fabsf(ci)), 5); }
static vec3 bumpy(const Hole& h, vec3 p, vec3 m, vec3 d) { if (h.rough <= 0) return m; auto H = [&](float a, float b, float c) { float x = sinf(p.x * a + p.y * b + p.z * c) * 43758.547f; return x - floorf(x); }; vec3 b = norm(m + V(H(127.1f, 311.7f, 74.7f) + H(269.5f, 183.3f, 246.1f) - 1, H(113.5f, 271.9f, 124.6f) + H(419.2f, 371.9f, 91.3f) - 1, H(63.7f, 512.1f, 217.4f) + H(331.9f, 97.3f, 158.2f) - 1) * (.55f * h.rough)); return dot(b, d) > .02f ? b : m; }   // a wall the laser left rough
static vec3 keepSide(vec3 o, vec3 m, float want) { float c = dot(o, m); return c * want < 0 ? o - m * (2 * c) : o; }
static bool sheetTurn(const Hole& h, vec3 d, vec3 m, float n, float um, float way, vec3& o) { n = fabsf(n); vec3 t = d - m * dot(d, m) + h.e1 * (way * um * 1000 / h.nm / n); float c = 1 - dot(t, t); if (c < .002f) return false; o = t + m * sqrtf(c); return true; }
static float holeGrid(const Hole& h, vec3 k, float l, vec3& best, float scale = 1) {   // grid() of pocket.glsl, but off the strongest planes only
    const vec3 e2 = cross(h.ax, h.e1), c = V(dot(k, h.e1), dot(k, e2), dot(k, h.ax)); float sum = 0, top = -1; const float a = .70710678f, b = .57735027f; static const float L[13][4] = { { 1, 0, 0, 1 }, { 0, 1, 0, 1 }, { 0, 0, 1, 1 }, { a, a, 0, a }, { a, -a, 0, a }, { a, 0, a, a }, { a, 0, -a, a }, { 0, a, a, a }, { 0, a, -a, a }, { b, b, b, b }, { -b, b, b, b }, { b, -b, b, b }, { -b, -b, b, b } };
    const float wide = .022f * (1 + 5 * h.rough), most = 14 / (1 + 5 * h.rough) * expf(-2.5f * h.rough * h.rough); for (auto& q : L) { float x = (2 * h.nm * scale * q[3] * fabsf(dot(c, V(q[0], q[1], q[2]))) / l - 1) / wide, w = most * expf(-.5f * x * x); sum += w; if (w > top) { top = w; best = h.e1 * q[0] + e2 * q[1] + h.ax * q[2]; } } return sum;
}
static bool holeSpan(const Hole& h, vec3 p, vec3 d, float& t0, float& t1) { vec3 v = p - h.c; float b = dot(v, d), D = b * b - dot(v, v) + h.r * h.r; if (D <= 0) return false; D = sqrtf(D); t0 = tmax(-b - D, 0.f); t1 = -b + D; return t1 > t0 + 1e-5f; }
static float spacing(const Hole& h, vec3 p) { return h.kind == PK_SHIFT ? 1 + .35f * dot(p - h.c, h.ax) / h.r : 1; }
static bool snell(vec3 I, vec3 N, float e, vec3& o) { vec3 t = (I - N * dot(I, N)) * e; float k = 1 - dot(t, t); if (k < 0) return false; o = t - N * sqrtf(k); return true; }   // N faces the ray
static float stays(float cd, float cg, float n) { cd = fabsf(cd); cg = fabsf(cg); n = fabsf(n); float a = (n * cd - cg) / (n * cd + cg), b = (cd - n * cg) / (cd + n * cg); return .5f * (a * a + b * b); }   // the share a wall reflects. cd, cg: cosines in the stone and in the gas

static float backShare(const Skin& k, float ci, float n, float um) {   // foil() and behind() of optics.glsl: the share that comes back off what is behind the stone
    ci = fabsf(ci); if (k.kind == SK_SILVER) return .95f; if (k.kind == SK_GOLD) return goldBack(um * 1000, ci); if (k.kind == SK_BLACK) { n = fabsf(n); float kk = n * n * (1 - ci * ci) / (1.52f * 1.52f); return kk >= 1 ? 1 : stays(ci, sqrtf(1 - kk), n / 1.52f); } vec3 c = foilColor(k); float r = um > .583f ? c.x : um > .492f ? c.y : c.z; return r + (1 - r) * powf(1 - ci, 5);
}
static float filmShare(float ci, float n1, float n2, float nm, float um) {   // edge() of optics.glsl for light without a polarization
    ci = fabsf(ci); n1 = fabsf(n1); n2 = fabsf(n2); const float nf = tmax(n1, n2) > 2 ? 1.38f : 2.4f, k = n1 * n1 * (1 - ci * ci), c2 = 1 - k / (n2 * n2); if (c2 <= 0) return 1; const float ct = sqrtf(c2), cf = sqrtf(tmax(1 - k / (nf * nf), 1e-4f)), co = cosf(4 * PI * nf * cf * nm / (um * 1000)); auto R = [&](float r, float s) { float x = 2 * r * s * co; return (r * r + s * s + x) / (1 + r * r * s * s + x); };
    return .5f * (R((n1 * ci - nf * cf) / (n1 * ci + nf * cf), (nf * cf - n2 * ct) / (nf * cf + n2 * ct)) + R((nf * ci - n1 * cf) / (nf * ci + n1 * cf), (n2 * cf - nf * ct) / (n2 * cf + nf * ct)));
}

// Follow light that is already inside a hollow stone, both ways at every wall, until less than `least` is left of a branch.
// next(p, d, t): the facet ahead. face(i): its normal. push(i): its grooves. index(d): for this direction. out(way, share, bounces): a part that gets out
template <class NX, class FC, class PU, class IX, class OT> static void hollowGo(const Hole& H, vec3 p0, vec3 d0, float a0, float least, float ab, float lam, NX next, FC face, PU push, IX index, OT out, const Skin* sk = 0) {
    struct B { vec3 p, d; float a; int b, steps; bool in; }; B st[64]; int k = 0, left = 900; auto add = [&](vec3 p, vec3 d, float a, int b, int steps, bool in) { if (a > least && steps < 60 && k < 64) { B q = { p, d, a, b, steps, in }; st[k++] = q; } }; add(p0, d0, a0, 0, 0, false); const float nm = lam * 1000, ng = holeN(H, lam), soak = holeAbsorb(H, nm); vec3 f;
    while (k && left-- > 0) {
        B q = st[--k]; const float n = index(q.d); float t; vec3 m, o; auto mirror = [&](vec3 N) { return q.d - N * (2 * dot(q.d, N)); };
        if (q.in) { holeWall(H, q.p, q.d, true, t, f); q.p += q.d * t; q.a *= expf(-soak * t); m = bumpy(H, q.p, f, q.d); const vec3 back = keepSide(mirror(m), f, -1); if (!snell(q.d, m * -1.f, ng / n, o)) { add(q.p, back, q.a, q.b, q.steps + 1, true); continue; } float R = stays(dot(o, m), dot(q.d, m), n / ng); add(q.p, back, q.a * R, q.b + 1, q.steps + 1, true); add(q.p, keepSide(o, f, 1), q.a * (1 - R), q.b, q.steps + 1, false); continue; }
        const int h = next(q.p, q.d, t); if (h < 0) continue; float x, x1;
        if (gridded(H.kind)) { vec3 hn; if (holeSpan(H, q.p, q.d, x, x1)) { const int parts = H.kind == PK_SHIFT ? 10 : 1; const float L = (x1 - x) / parts; for (int i = 0; i < parts; i++) { const float at = x + i * L, mu = holeGrid(H, q.d * n, nm, hn, spacing(H, q.p + q.d * (at + .5f * L))), e = expf(-mu * L); if (1 - e > .01f) { float z = at + 1 / mu - L * e / (1 - e); add(q.p + q.d * z, mirror(hn), q.a * (1 - e) * expf(-ab * z), q.b + 1, q.steps + 1, false); q.a *= e; } } } }
        else if (holeWall(H, q.p, q.d, false, x, f) && x < t) {
            q.p += q.d * x; q.a *= expf(-ab * x); if (H.kind == PK_SHEET) { float w = .42f * (1 - H.rough), rest = 1; for (float way : { 1.f, -1.f }) if (sheetTurn(H, q.d, f, n, lam, way, o)) { add(q.p, o, q.a * w, q.b, q.steps + 1, false); rest -= w; } add(q.p, q.d, q.a * rest, q.b, q.steps + 1, false); continue; }
            m = bumpy(H, q.p, f, q.d); const vec3 back = keepSide(mirror(m), f, -1); if (H.fill == IN_GOLD) { add(q.p, back, q.a * goldBack(nm, dot(q.d, m)), q.b + 1, q.steps + 1, false); continue; } if (H.kind == PK_GAP) { float R = holeFilm(dot(q.d, m), fabsf(n), ng, H.nm, nm); add(q.p, back, q.a * R, q.b + 1, q.steps + 1, false); add(q.p, q.d, q.a * (1 - R), q.b, q.steps + 1, false); continue; }
            if (!snell(q.d, m * -1.f, n / ng, o)) { add(q.p, back, q.a, q.b + 1, q.steps + 1, false); continue; } float R = stays(dot(q.d, m), dot(o, m), n / ng); add(q.p, back, q.a * R, q.b + 1, q.steps + 1, false); add(q.p, keepSide(o, f, 1), q.a * (1 - R), q.b, q.steps + 1, true); continue; }
        q.p += q.d * t; q.a *= expf(-ab * t); const vec3 N = face(h); if (backed(sk, N)) { add(q.p, mirror(N), q.a * backShare(*sk, dot(q.d, N), n, lam), q.b + 1, q.steps + 1, false); continue; } vec3 way = (q.d - N * dot(q.d, N)) * n + push(h); float c = 1 - dot(way, way); if (c >= 0) { way = way + N * sqrtf(c); float R = stays(dot(q.d, N), dot(way, N), n); out(way, q.a * (1 - R), q.b); q.a *= R; } add(q.p, mirror(N), q.a, q.b + 1, q.steps + 1, false);
    }
}
