// stone.h - stones are real shapes. Weight, balance and how hard they are to turn are worked out from the mesh and the rock, and that is
// all the flight ever sees: there is no number for how well a stone skips.
#pragma once
#include "base.h"

struct Rock {
    const char* name;
    float density;   // kg / m3
    float grain;     // skin friction in water, 1 = smooth
    float pitch;     // of the sound it makes
    vec3 col, col2;  // body, bands and specks
    float bands, specks, gloss;
};
// Ten kinds of stone lie on the beach. a, b, c: half width, half thickness, half length in meters
struct Kind {
    const char* name; int rock; float a, b, c;
    float square;    // 2 = lens, 4 = slab with a rounded rim
    float tri;       // three-cornered from above
    float wedge;     // thicker at one side: its weight is not in the middle
    float lump, freq; int chips; float often;
};
enum { R_SLATE, R_BASALT, R_GRANITE, R_SANDSTONE, R_PUMICE, R_LIMESTONE, R_QUARTZ, R_GNEISS, R_SCHIST, R_GREYWACKE, NROCK };
static const Rock ROCK[NROCK] = {
    { "slate",      2760, 1.0f, 1.15f, { .150f, .170f, .200f }, { .230f, .245f, .270f }, .35f, .05f, .35f },
    { "basalt",     2950, 1.0f, 1.00f, { .090f, .092f, .098f }, { .190f, .185f, .180f }, 0,    .20f, .40f },
    { "granite",    2680, 1.3f, .92f,  { .500f, .440f, .410f }, { .100f, .095f, .095f }, 0,    1.0f, .30f },
    { "sandstone",  2300, 1.8f, .70f,  { .520f, .370f, .230f }, { .380f, .230f, .130f }, .55f, .15f, .10f },
    { "pumice",      640, 2.6f, .45f,  { .560f, .540f, .500f }, { .330f, .310f, .290f }, 0,    .60f, .02f },
    { "limestone",  2580, 1.1f, .95f,  { .600f, .570f, .500f }, { .440f, .410f, .350f }, .20f, .10f, .30f },
    { "quartz",     2650, .9f, 1.30f,  { .780f, .740f, .690f }, { .640f, .560f, .480f }, .15f, .05f, .65f },
    { "gneiss",     2740, 1.2f, .90f,  { .360f, .345f, .335f }, { .660f, .640f, .600f }, 1.0f, .30f, .30f },
    { "schist",     2800, 1.2f, .95f,  { .250f, .260f, .235f }, { .420f, .420f, .380f }, .60f, .50f, .55f },
    { "greywacke",  2660, 1.1f, .93f,  { .240f, .235f, .225f }, { .620f, .610f, .580f }, .25f, .12f, .25f },
};
static const Kind KIND[] = {
    { "slate plate",      R_SLATE,     .046f, .0052f, .041f, 4.2f, .05f, 0,    .05f, 2.2f, 5, 1.0f },
    { "basalt disc",      R_BASALT,    .039f, .0088f, .036f, 2.7f, .02f, 0,    .03f, 1.6f, 0, .8f },
    { "granite egg",      R_GRANITE,   .036f, .0240f, .029f, 2.1f, .04f, .06f, .07f, 1.8f, 0, 1.3f },
    { "sandstone corner", R_SANDSTONE, .044f, .0098f, .042f, 3.0f, .13f, .05f, .05f, 1.7f, 1, 1.0f },
    { "pumice lump",      R_PUMICE,    .043f, .0270f, .037f, 2.3f, .06f, .05f, .16f, 3.1f, 0, .5f },
    { "limestone lens",   R_LIMESTONE, .043f, .0085f, .040f, 2.2f, .03f, .03f, .03f, 1.5f, 0, .9f },
    { "quartz pebble",    R_QUARTZ,    .021f, .0088f, .018f, 2.2f, .05f, .05f, .06f, 1.8f, 0, 1.0f },
    { "gneiss wedge",     R_GNEISS,    .043f, .0115f, .036f, 2.7f, .06f, .55f, .06f, 1.9f, 2, .9f },
    { "schist slab",      R_SCHIST,    .066f, .0125f, .054f, 3.8f, .05f, .08f, .06f, 2.0f, 6, .6f },
    { "greywacke ball",   R_GREYWACKE, .029f, .0265f, .028f, 2.0f, .02f, 0,    .04f, 1.6f, 0, 1.2f },
};
static const int NKIND = sizeof KIND / sizeof KIND[0];

struct Ball { std::vector<vec3> v; std::vector<int> t; };
static const Ball& ballOf(int level) {   // an evenly divided sphere
    static Ball B[6]; static std::mutex m; std::lock_guard<std::mutex> g(m);
    if (B[0].v.empty()) {
        const float p = 1.6180340f; const float P[12][3] = { { -1, p, 0 }, { 1, p, 0 }, { -1, -p, 0 }, { 1, -p, 0 }, { 0, -1, p }, { 0, 1, p }, { 0, -1, -p }, { 0, 1, -p }, { p, 0, -1 }, { p, 0, 1 }, { -p, 0, -1 }, { -p, 0, 1 } };
        const int F[60] = { 0, 11, 5, 0, 5, 1, 0, 1, 7, 0, 7, 10, 0, 10, 11, 1, 5, 9, 5, 11, 4, 11, 10, 2, 10, 7, 6, 7, 1, 8, 3, 9, 4, 3, 4, 2, 3, 2, 6, 3, 6, 8, 3, 8, 9, 4, 9, 5, 2, 4, 11, 6, 2, 10, 8, 6, 7, 9, 8, 1 };
        for (auto& q : P) B[0].v.push_back(norm(V(q[0], q[1], q[2]))); B[0].t.assign(F, F + 60);
        for (int l = 1; l < 6; l++) {
            B[l].v = B[l - 1].v; std::vector<std::pair<u64, int>> made; auto& S = B[l - 1].t; made.reserve(S.size()); struct E { u64 k; int at; }; std::vector<E> es;
            for (size_t i = 0; i < S.size(); i += 3) for (int k = 0; k < 3; k++) { u32 a = S[i + k], b = S[i + (k + 1) % 3]; if (a > b) std::swap(a, b); es.push_back({ (u64)a << 32 | b, 0 }); }
            std::sort(es.begin(), es.end(), [](const E& a, const E& b) { return a.k < b.k; }); es.erase(std::unique(es.begin(), es.end(), [](const E& a, const E& b) { return a.k == b.k; }), es.end());
            for (E& e : es) { e.at = (int)B[l].v.size(); B[l].v.push_back(norm(B[l - 1].v[(int)(e.k >> 32)] + B[l - 1].v[(int)(e.k & 0xffffffff)])); }
            auto mid = [&](u32 a, u32 b) { if (a > b) std::swap(a, b); u64 k = (u64)a << 32 | b; return std::lower_bound(es.begin(), es.end(), k, [](const E& e, u64 q) { return e.k < q; })->at; };
            for (size_t i = 0; i < S.size(); i += 3) { int a = S[i], b = S[i + 1], c = S[i + 2], x = mid(a, b), y = mid(b, c), z = mid(c, a); int n[12] = { a, x, z, x, b, y, z, y, c, x, y, z }; B[l].t.insert(B[l].t.end(), n, n + 12); }
        }
    }
    return B[level];
}

struct Shape {
    std::vector<vec3> v; std::vector<int> t;   // around the center of mass, y is the thin way through
    float mass, radius, area; mat3 I, Ii;      // I: moments about the center of mass, kg m2
    int kind, rock; float scale; vec3 half; u32 seed; float shade = 1;
};

// How far the surface is in the direction the point s of a sphere stands for
struct Former {
    Kind k; vec3 cut[8]; float cutD[8]; vec3 off; u32 seed;
    Former(const Kind& kk, u32 s) : k(kk), seed(s) {
        u32 r = s * 2654435761u | 1; auto f = [&](float a, float b) { rndu(r); return a + (b - a) * (rndu(r) >> 8) * (1.f / 16777216.f); }; for (int i = 0; i < 4; i++) rndu(r);
        off = V(f(0, 90), f(0, 90), f(0, 90)); k.a *= f(.90f, 1.10f); k.c *= f(.90f, 1.10f); k.b *= f(.86f, 1.14f); k.tri *= f(.4f, 1.5f); k.wedge *= f(.6f, 1.3f); k.lump *= f(.7f, 1.4f);
        for (int i = 0; i < k.chips; i++) { float a = f(0, TAU), t = f(-.35f, .35f), d = f(.78f, .97f); cut[i] = norm(V(cosf(a) / k.a, t / k.b * .12f, sinf(a) / k.c)); cutD[i] = d * len(V(cut[i].x * k.a, cut[i].y * k.b, cut[i].z * k.c)); }
    }
    vec3 at(vec3 s) const {
        vec3 d = V(s.x * k.a, s.y * k.b, s.z * k.c); float th = atan2f(s.z, s.x), plan = 1 + k.tri * cosf(3 * th + off.x) + .35f * k.tri * cosf(2 * th + off.y);
        float bb = k.b * (1 + k.wedge * s.x), rr = sqrtf(d.x * d.x / (k.a * k.a) + d.z * d.z / (k.c * k.c)) / plan, yy = fabsf(d.y) / bb, q = powf(powf(rr, k.square) + powf(yy, k.square), 1 / k.square); d = d * (1 / tmax(q, 1e-6f));
        float n = vnoise(s * k.freq + off) - .5f + (vnoise(s * (k.freq * 2.3f) + off * 1.7f) - .5f) * .45f; d = d * (1 + k.lump * 2 * n);
        for (int i = 0; i < k.chips; i++) { float o = dot(cut[i], d) - cutD[i]; if (o > 0) d = d - cut[i] * (o * .93f); }
        return d;
    }
};
static void weigh(Shape& s, float density) {   // exact integrals over the closed mesh, one tetrahedron per triangle
    double vol = 0, cx = 0, cy = 0, cz = 0, xx = 0, yy = 0, zz = 0, xy = 0, yz = 0, zx = 0; float ar = 0;
    for (size_t i = 0; i < s.t.size(); i += 3) {
        vec3 a = s.v[s.t[i]], b = s.v[s.t[i + 1]], c = s.v[s.t[i + 2]]; vec3 n = cross(b - a, c - a); ar += len(n) * .5f; double w = (double)dot(a, cross(b, c)) / 6; vol += w; vec3 q = a + b + c; cx += w * q.x / 4; cy += w * q.y / 4; cz += w * q.z / 4;
        auto m = [&](int i0, int j0) { return w / 20 * ((double)a[i0] * a[j0] + (double)b[i0] * b[j0] + (double)c[i0] * c[j0] + (double)q[i0] * q[j0]); }; xx += m(0, 0); yy += m(1, 1); zz += m(2, 2); xy += m(0, 1); yz += m(1, 2); zx += m(2, 0);
    }
    vec3 c = V(cx / vol, cy / vol, cz / vol); xx -= vol * c.x * c.x; yy -= vol * c.y * c.y; zz -= vol * c.z * c.z; xy -= vol * c.x * c.y; yz -= vol * c.y * c.z; zx -= vol * c.z * c.x; double D = density;
    s.mass = (float)(vol * D); s.area = ar; s.I = M3(V((yy + zz) * D, -xy * D, -zx * D), V(-xy * D, (xx + zz) * D, -yz * D), V(-zx * D, -yz * D, (xx + yy) * D)); s.Ii = inverse(s.I * 1e6f) * 1e6f;
    s.radius = 0; s.half = V(0, 0, 0); for (vec3& p : s.v) { p -= c; s.radius = tmax(s.radius, len(p)); s.half = vmax(s.half, vabs(p)); }
}
static Shape makeShape(int kind, u32 seed, float scale, int level = 2) {
    Shape s; s.kind = kind; s.rock = KIND[kind].rock; s.scale = scale; s.seed = seed; Former f(KIND[kind], seed); const Ball& b = ballOf(level); s.t = b.t; for (vec3 p : b.v) s.v.push_back(f.at(p) * scale); weigh(s, ROCK[s.rock].density); return s;
}
