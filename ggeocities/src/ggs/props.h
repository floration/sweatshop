// props.h - things that stand in the picture: their settings, how they are saved, where every copy of them is, and their shapes.
#pragma once
#include "base.h"
#include <functional>

enum { PV_SHOW, PV_SHAPE, PV_MAT, PV_R, PV_G, PV_B, PV_R2, PV_G2, PV_B2, PV_ROUGH, PV_METAL, PV_GLOW, PV_SCALE, PV_X, PV_Y, PV_Z, PV_SIZE, PV_WIDE, PV_TALL, PV_DEEP, PV_TX, PV_TY, PV_TZ,
       PV_SPIN, PV_TUMBLE, PV_BOB, PV_ORBIT, PV_ORBSPEED, PV_PULSE, PV_LAYOUT, PV_COUNT, PV_GAP, PV_TWIST, PV_SHRINK, PV_CAROUSEL, PV_N };
enum { PT_SLIDER, PT_CHOICE, PT_COLOR, PT_TOGGLE, PT_REST }; // PT_REST: green and blue of the color before it
struct PropSet {
    const char *id, *label;
    float lo, hi, step, def;
    int type;
    const char* group; // starts a new heading
};
static const PropSet PROP_SETS[] = {
    { "show", "Shown", 0, 1, 1, 1, PT_TOGGLE, 0 },
    { "shape", "Shape", 0, 63, 1, 0, PT_CHOICE, 0 },
    { "material", "Material", 0, 63, 1, 0, PT_CHOICE, "Look" },
    { "color", "Color", 0, 1, .01f, .85f, PT_COLOR, 0 }, { "g", "", 0, 1, .01f, .2f, PT_REST, 0 }, { "b", "", 0, 1, .01f, .15f, PT_REST, 0 },
    { "second", "Second color", 0, 1, .01f, .95f, PT_COLOR, 0 }, { "g2", "", 0, 1, .01f, .95f, PT_REST, 0 }, { "b2", "", 0, 1, .01f, .9f, PT_REST, 0 },
    { "rough", "Roughness", 0, 1, .01f, .25f, PT_SLIDER, 0 },
    { "metal", "Metal", 0, 1, .01f, 0, PT_SLIDER, 0 },
    { "glow", "Glow", 0, 2, .01f, 0, PT_SLIDER, 0 },
    { "pattern", "Pattern size", .1f, 4, .01f, 1, PT_SLIDER, 0 },
    { "x", "Left, right", -5, 5, .01f, 0, PT_SLIDER, "Place" },
    { "y", "Up, down", -3, 5, .01f, 0, PT_SLIDER, 0 },
    { "z", "Near, far", -8, 5, .01f, 0, PT_SLIDER, 0 },
    { "size", "Size", .05f, 4, .01f, 1, PT_SLIDER, 0 },
    { "wide", "Width", .05f, 4, .01f, 1, PT_SLIDER, 0 },
    { "tall", "Height", .05f, 4, .01f, 1, PT_SLIDER, 0 },
    { "deep", "Depth", .05f, 4, .01f, 1, PT_SLIDER, 0 },
    { "tilt", "Tilt", -180, 180, 1, 0, PT_SLIDER, 0 },
    { "turn", "Turn", -180, 180, 1, 0, PT_SLIDER, 0 },
    { "roll", "Roll", -180, 180, 1, 0, PT_SLIDER, 0 },
    { "spin", "Spin", -4, 4, .01f, .5f, PT_SLIDER, "Movement" },
    { "tumble", "Tumble", -4, 4, .01f, 0, PT_SLIDER, 0 },
    { "bob", "Bounce", 0, 2, .01f, 0, PT_SLIDER, 0 },
    { "orbit", "Orbit", 0, 5, .01f, 0, PT_SLIDER, 0 },
    { "orbitspeed", "Orbit speed", -4, 4, .01f, 1, PT_SLIDER, 0 },
    { "pulse", "Pulse", 0, 1, .01f, 0, PT_SLIDER, 0 },
    { "layout", "Lined up as", 0, 63, 1, 0, PT_CHOICE, "Copies" },
    { "count", "How many", 1, 64, 1, 1, PT_SLIDER, 0 },
    { "gap", "Distance", 0, 4, .01f, 1.2f, PT_SLIDER, 0 },
    { "twist", "Twist", -90, 90, 1, 0, PT_SLIDER, 0 },
    { "shrink", "Shrink", .5f, 1.2f, .01f, 1, PT_SLIDER, 0 },
    { "carousel", "Carousel", -4, 4, .01f, 0, PT_SLIDER, 0 },
};
static_assert(sizeof PROP_SETS / sizeof *PROP_SETS == PV_N, "a prop setting is missing");
enum { PS_BALL, PS_CUBE, PS_DONUT, PS_KNOT, PS_PILLAR, PS_TILE, PS_CONE, PS_PYRAMID, PS_CRYSTAL, PS_ICOSA, PS_CAPSULE, PS_RING, PS_SPRING, PS_STAR, PS_HEART, PS_GEAR, PS_PAWN, PS_GOBLET, PS_COLUMN, PS_MOEBIUS, PS_STAIRS, PS_ARCH,
       PS_DIAMOND, PS_MONITOR, PS_PALM, PS_ROCKET, PS_VASE, PS_SPIKES, PS_TEAPOT, PS_DUCK, PS_SHAPES };
static const char* const PROP_SHAPES[] = { "Ball", "Cube", "Donut", "Knot", "Pillar", "Tile", "Cone", "Pyramid", "Crystal", "Twenty-sided", "Capsule", "Ring", "Spring", "Star", "Heart", "Gear", "Chess pawn", "Goblet", "Greek column", "Moebius strip", "Stairs", "Arch",
                                           "Diamond", "Monitor", "Palm tree", "Rocket", "Vase", "Spike ball", "Teapot", "Rubber duck" };
static_assert(sizeof PROP_SHAPES / sizeof *PROP_SHAPES == PS_SHAPES, "a shape has no name");
static const char* const PROP_MATS[] = { "Plain", "Chrome", "Glass", "Checker", "Stripes", "Dots", "Marble", "Wood", "Bricks", "Wireframe", "Rainbow", "Soap film", "Lava", "Cartoon", "Jelly", "X-ray", "Rust", "Granite", "Camouflage", "Circuit", "Water",
                                         "Hologram", "Brushed metal", "Plasma", "The Surface effect" };
static const int PROP_MAT_N = sizeof PROP_MATS / sizeof *PROP_MATS, PM_SURFACE = PROP_MAT_N - 1;
enum { PL_ROW, PL_RING, PL_GRID, PL_TOWER, PL_SPIRAL, PL_ARC, PL_WAVE, PL_HEAP, PL_CLOUD, PL_TUNNEL, PL_N };
static const char* const PROP_LAYOUTS[] = { "A row", "A ring", "A field", "A tower", "A spiral", "A rainbow", "A wave", "A heap", "A swarm", "A tunnel" };
static_assert(sizeof PROP_LAYOUTS / sizeof *PROP_LAYOUTS == PL_N, "a layout has no name");

struct Prop {
    float v[PV_N];
    Prop() {
        for (int i = 0; i < PV_N; i++) v[i] = PROP_SETS[i].def;
    }
    int whole(int i) const { return (int)(v[i] + .5f); }
    int copies() const { return v[PV_SHOW] < .5f ? 0 : (int)clampf(v[PV_COUNT] + .5f, 1, 64); }
    int shape() const { return (int)clampf(v[PV_SHAPE] + .5f, 0, PS_SHAPES - 1); }
    int mat() const { return (int)clampf(v[PV_MAT] + .5f, 0, (float)PM_SURFACE); }
    std::string write() const {
        std::string o = "prop";
        char b[64];
        for (int i = 0; i < PV_N; i++) {
            if (v[i] == PROP_SETS[i].def) continue;
            snprintf(b, sizeof b, " %s=%.5g", PROP_SETS[i].id, v[i]);
            o += b;
        }
        return o + "\n";
    }
    void read(const std::vector<std::string>& w) {
        for (const std::string& s : w) {
            const size_t e = s.find('=');
            if (e == std::string::npos) continue;
            for (int i = 0; i < PV_N; i++)
                if (s.compare(0, e, PROP_SETS[i].id) == 0 && strlen(PROP_SETS[i].id) == e) {
                    const float f = strtof(s.c_str() + e + 1, 0);
                    v[i] = f > -1e4f && f < 1e4f ? f : PROP_SETS[i].def;
                }
        }
    }
};
static const int MAX_PROPS = 24;

static void mul4(const float* a, const float* b, float* o) { // columns, as GLSL has them
    float r[16];
    for (int c = 0; c < 4; c++)
        for (int k = 0; k < 4; k++) r[c * 4 + k] = a[k] * b[c * 4] + a[4 + k] * b[c * 4 + 1] + a[8 + k] * b[c * 4 + 2] + a[12 + k] * b[c * 4 + 3];
    memcpy(o, r, sizeof r);
}
static void turnM(float* m, int axis, float a) {
    float r[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    const float c = cosf(a), s = sinf(a);
    const int i = (axis + 1) % 3, j = (axis + 2) % 3;
    r[i * 4 + i] = r[j * 4 + j] = c;
    r[i * 4 + j] = s;
    r[j * 4 + i] = -s;
    mul4(m, r, m);
}
static void moveM(float* m, float x, float y, float z) {
    const float r[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1 };
    mul4(m, r, m);
}
// Where copy i stands at a time. Drawing and clicking both ask here.
static void propModel(const Prop& p, int i, float t, float* m) {
    const float* v = p.v;
    const int n = p.copies();
    const float g = v[PV_GAP], T = 2 * PI, D = PI / 180;
    float x = 0, y = 0, z = 0, face = 0;
    switch ((int)clampf(v[PV_LAYOUT] + .5f, 0, PL_N - 1)) {
    case PL_ROW: x = (i - (n - 1) * .5f) * g; break;
    case PL_RING: {
        const float a = i * T / n, r = n > 1 ? tmax(g, g * n / T) : 0;
        x = sinf(a) * r, z = cosf(a) * r, face = a;
        break;
    }
    case PL_GRID: {
        const int k = (int)ceilf(sqrtf((float)n));
        x = (i % k - (k - 1) * .5f) * g, z = (i / k - ((n + k - 1) / k - 1) * .5f) * g;
        break;
    }
    case PL_TOWER: y = i * g; break;
    case PL_SPIRAL: {
        const float a = i * .62f;
        x = sinf(a) * g * 1.4f, z = cosf(a) * g * 1.4f, y = i * g * .22f, face = a;
        break;
    }
    case PL_ARC: {
        const float a = n > 1 ? PI * i / (n - 1) : PI * .5f, r = tmax(g, g * (n - 1) / PI);
        x = -cosf(a) * r, y = sinf(a) * r;
        break;
    }
    case PL_WAVE: x = (i - (n - 1) * .5f) * g, y = sinf(i * .7f + t * 2) * .5f; break;
    case PL_HEAP: {
        int row = 0, left = i, w = 1;
        while (w * (w + 1) / 2 < n) w++;
        while (left >= w - row) left -= w - row, row++;
        x = (left - (w - row - 1) * .5f) * g, y = row * g * .87f;
        break;
    }
    case PL_CLOUD: {
        u32 s = 77u + i * 2654435761u;
        for (int k = 0; k < 4; k++) rnd32(s);
        const float a = rnd01(s) * T, u = rnd01(s) * 2 - 1, r = g * cbrtf((float)n) * .75f * sqrtf(rnd01(s) * .9f + .1f), q = sqrtf(tmax(0.0f, 1 - u * u));
        x = sinf(a) * q * r, y = u * r * .6f, z = cosf(a) * q * r, face = a;
        break;
    }
    case PL_TUNNEL: z = -i * g; break;
    }
    const float one[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    memcpy(m, one, sizeof one);
    const float oa = t * v[PV_ORBSPEED];
    moveM(m, v[PV_X] + sinf(oa) * v[PV_ORBIT], v[PV_Y] + fabsf(sinf(t * 2.6f + i * .45f)) * v[PV_BOB], v[PV_Z] + cosf(oa) * v[PV_ORBIT] - (v[PV_ORBIT] > 0 ? v[PV_ORBIT] * .0f : 0));
    if (v[PV_CAROUSEL] != 0) turnM(m, 1, t * v[PV_CAROUSEL]);
    moveM(m, x, y, z);
    turnM(m, 1, face + v[PV_TY] * D + i * v[PV_TWIST] * D + t * v[PV_SPIN]);
    turnM(m, 0, v[PV_TX] * D + t * v[PV_TUMBLE]);
    turnM(m, 2, v[PV_TZ] * D);
    const float s = v[PV_SIZE] * powf(tmax(.01f, v[PV_SHRINK]), (float)i) * (1 + v[PV_PULSE] * .4f * sinf(t * 5 + i * .5f));
    const float k[3] = { s * v[PV_WIDE], s * v[PV_TALL], s * v[PV_DEEP] };
    for (int c = 0; c < 3; c++)
        for (int q = 0; q < 3; q++) m[c * 4 + q] *= k[c];
}

// ---- the shapes. Every piece is a closed or nearly closed surface; done() turns its normals outward
struct PropV { // the same layout as MeshV
    vec3 p, n;
    float u, v;
};
static thread_local float g_fine = 1; // the demos draw by hand and want fewer triangles
static int fineN(int n, int lo) { return g_fine >= 1 || n <= lo ? n : tmax(lo, (int)(n * g_fine + .5f)); }
struct PropMesh {
    std::vector<PropV>& v;
    size_t from = 0;
    explicit PropMesh(std::vector<PropV>& o) : v(o), from(o.size()) {}
    typedef std::function<vec3(float, float)> F;
    void grid(int nu, int nv, const F& f) {
        nu = fineN(nu, 6);
        nv = fineN(nv, 6);
        const size_t a = v.size();
        auto at = [&](int i, int j) {
            const float u = i / (float)nu, w = j / (float)nv, e = .002f;
            PropV m;
            m.p = f(u, w);
            const vec3 n = cross(f(u, w + e) - f(u, w - e), f(u + e, w) - f(u - e, w));
            m.n = len(n) > 1e-9f ? norm(n) : V(0, 1, 0);
            m.u = u;
            m.v = 1 - w;
            return m;
        };
        for (int j = 0; j < nv; j++)
            for (int i = 0; i < nu; i++) {
                const PropV q[4] = { at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1) };
                for (int k : { 0, 1, 2, 0, 2, 3 }) v.push_back(q[k]);
            }
        close(a);
    }
    void close(size_t a) { // outward, by the sign of the volume the piece encloses
        double out = 0;
        for (size_t i = a; i + 2 < v.size(); i += 3) {
            const vec3 n = v[i].n + v[i + 1].n + v[i + 2].n;
            out += dot(n, v[i].p - v[a].p) * len(cross(v[i + 1].p - v[i].p, v[i + 2].p - v[i].p));
        }
        if (out < 0)
            for (size_t i = a; i < v.size(); i++) v[i].n = v[i].n * -1.0f;
    }
    void tri(vec3 a, vec3 b, vec3 c, vec3 mid) { // flat, away from mid
        vec3 n = norm(cross(b - a, c - a));
        if (dot(n, (a + b + c) * .3333f - mid) < 0) n = n * -1.0f;
        v.push_back({ a, n, 0, 0 });
        v.push_back({ b, n, 1, 0 });
        v.push_back({ c, n, .5f, 1 });
    }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 mid) {
        const size_t s = v.size();
        tri(a, b, c, mid);
        tri(a, c, d, mid);
        static const float U[6][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } };
        for (int i = 0; i < 6; i++) v[s + i].u = U[i][0], v[s + i].v = U[i][1];
    }
    void box(vec3 c, vec3 h, float bevel = .03f) { // with cut edges, which catch the light
        const float b = tmin(bevel, tmin(h.x, tmin(h.y, h.z)) * .5f);
        const float H[3] = { h.x, h.y, h.z };
        auto at = [&](int ax, float s, float a, float q, float in) { // a corner of the face along ax
            float p[3];
            p[ax] = s * H[ax];
            p[(ax + 1) % 3] = a * (H[(ax + 1) % 3] - in);
            p[(ax + 2) % 3] = q * (H[(ax + 2) % 3] - in);
            return c + V(p[0], p[1], p[2]);
        };
        for (int ax = 0; ax < 3; ax++)
            for (float s : { -1.0f, 1.0f }) {
                quad(at(ax, s, -1, -1, b), at(ax, s, 1, -1, b), at(ax, s, 1, 1, b), at(ax, s, -1, 1, b), c);
                const int bx = (ax + 1) % 3; // the edge between this face and the next one
                for (float t : { -1.0f, 1.0f }) quad(at(ax, s, t, -1, b), at(ax, s, t, 1, b), at(bx, t, 1, s, b), at(bx, t, -1, s, b), c);
            }
        for (float x : { -1.0f, 1.0f })
            for (float y : { -1.0f, 1.0f })
                for (float z : { -1.0f, 1.0f }) tri(at(0, x, y, z, b), at(1, y, z, x, b), at(2, z, x, y, b), c);
    }
    typedef std::vector<std::pair<float, float>> Line; // radius, height
    void lathe(const Line& l, int nu, vec3 at = { 0, 0, 0 }, float flute = 0, int flutes = 0) { // straight pieces, each with its own shading
        if (!flutes) nu = fineN(nu, 10);
        for (size_t i = 0; i + 1 < l.size(); i++) {
            const size_t a = v.size();
            const float r0 = l[i].first, y0 = l[i].second, r1 = l[i + 1].first, y1 = l[i + 1].second, dr = r1 - r0, dy = y1 - y0, L = sqrtf(dr * dr + dy * dy);
            if (L < 1e-6f) continue;
            auto pt = [&](int k, float t) {
                const float an = k * 2 * PI / nu, r = lerpf(r0, r1, t) * (flutes ? 1 - flute * fabsf(sinf(an * flutes * .5f)) : 1);
                PropV q;
                q.p = at + V(sinf(an) * r, lerpf(y0, y1, t), cosf(an) * r);
                q.n = norm(V(sinf(an) * dy, -dr, cosf(an) * dy));
                q.u = k / (float)nu;
                q.v = 1 - (lerpf(y0, y1, t) * .5f + .5f);
                return q;
            };
            for (int k = 0; k < nu; k++) {
                const PropV q[4] = { pt(k, 0), pt(k + 1, 0), pt(k + 1, 1), pt(k, 1) };
                for (int j : { 0, 1, 2, 0, 2, 3 }) v.push_back(q[j]);
            }
            (void)a; // the line runs from the bottom up, so the normals already point away from the axis
        }
    }
    void smooth(const Line& l, int nu, vec3 at = { 0, 0, 0 }) { // the same with a soft curve through the points
        Line o;
        const int n = (int)l.size();
        nu = fineN(nu, 10);
        const int steps = fineN(8, 2);
        for (int i = 0; i + 1 < n; i++)
            for (int k = 0; k < steps; k++) {
                const float t = k / (float)steps;
                auto c = [&](float a, float b, float d, float e) { return .5f * (2 * b + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t + (3 * b - a - 3 * d + e) * t * t * t); };
                const auto &a = l[tmax(0, i - 1)], &b = l[i], &d = l[i + 1], &e = l[tmin(n - 1, i + 2)];
                o.push_back({ tmax(0.0f, c(a.first, b.first, d.first, e.first)), c(a.second, b.second, d.second, e.second) });
            }
        o.push_back(l.back());
        const size_t s = v.size();
        const float was = g_fine;
        g_fine = 1;
        lathe(o, nu, at);
        g_fine = was;
        // shade across the steps
        const size_t ring = (size_t)nu * 6, rows = (v.size() - s) / ring;
        std::vector<PropV> w(v.begin() + s, v.end());
        for (size_t r = 0; r < rows; r++)
            for (size_t i = 0; i < ring; i++) {
                const size_t k = i % 6;
                const bool up = k == 2 || k == 4 || k == 5;
                if (up ? r + 1 >= rows : !r) continue;
                static const int same[6] = { 5, 2, 1, 5, 1, 0 }; // the same corner seen from the neighbor
                const size_t q = (up ? r + 1 : r - 1) * ring + i - k + same[k];
                v[s + r * ring + i].n = norm(w[r * ring + i].n + w[q].n);
            }
    }
    void tube(int nu, int nv, float r0, float r1, const std::function<vec3(float)>& f) {
        grid(nu, nv, [&](float u, float w) {
            const vec3 p = f(u), t = norm(f(u + .003f) - f(u - .003f)), up = fabsf(t.y) > .9f ? V(1, 0, 0) : V(0, 1, 0), n = norm(cross(t, up)), b = cross(t, n);
            const float r = lerpf(r0, r1, u);
            return p + n * (r * cosf(w * 2 * PI)) + b * (r * sinf(w * 2 * PI));
        });
    }
    void ball(vec3 c, vec3 r, int nu = 48, int nv = 32) {
        grid(nu, nv, [&](float u, float w) { return c + V(-cosf(u * 2 * PI) * sinf(w * PI) * r.x, -cosf(w * PI) * r.y, sinf(u * 2 * PI) * sinf(w * PI) * r.z); });
    }
    void cut(const std::vector<std::pair<float, float>>& o, float d, float bevel, vec3 at = { 0, 0, 0 }) { // an outline around 0,0 with thickness and cut edges
        const int n = (int)o.size();
        const float in = 1 - bevel;
        for (int i = 0; i < n; i++) {
            const auto &a = o[i], &b = o[(i + 1) % n];
            const vec3 mid = at;
            for (float s : { -1.0f, 1.0f }) {
                const vec3 A = at + V(a.first, a.second, s * d), B = at + V(b.first, b.second, s * d), C = at + V(b.first * in, b.second * in, s * (d + bevel * .6f)), E = at + V(a.first * in, a.second * in, s * (d + bevel * .6f));
                quad(A, B, C, E, mid);
                tri(E, C, at + V(0, 0, s * (d + bevel * .6f)), mid);
            }
            // the rim, facing away from the inside of the outline and not from its middle: a star has edges that lean
            const vec3 A = at + V(a.first, a.second, -d), B = at + V(b.first, b.second, -d);
            const float ex = b.first - a.first, ey = b.second - a.second;
            const size_t k = v.size();
            quad(A, B, B + V(0, 0, 2 * d), A + V(0, 0, 2 * d), mid);
            const vec3 nn = norm(V(ey, -ex, 0)); // outlines run counterclockwise
            for (size_t j = k; j < v.size(); j++) v[j].n = nn;
        }
    }
};
static void propShape(int k, std::vector<PropV>& out) {
    PropMesh m(out);
    const float T = 2 * PI;
    std::vector<std::pair<float, float>> o;
    switch (k) {
    case PS_CONE: m.lathe({ { 0, -.95f }, { .78f, -.95f }, { .8f, -.92f }, { .02f, .95f }, { 0, .96f } }, 96); break;
    case PS_PYRAMID: {
        const float b = .95f, y = -.7f, h = .85f;
        const vec3 c[4] = { V(-b, y, -b), V(b, y, -b), V(b, y, b), V(-b, y, b) }, top = V(0, h, 0), mid = V(0, -.4f, 0);
        for (int i = 0; i < 4; i++) m.tri(c[i], c[(i + 1) % 4], top, mid);
        m.quad(c[0], c[1], c[2], c[3], mid);
        break;
    }
    case PS_CRYSTAL:
        for (int i = 0; i < 6; i++) {
            const float a = i * T / 6, b = (i + 1) * T / 6;
            const vec3 p = V(sinf(a) * .42f, -.45f, cosf(a) * .42f), q = V(sinf(b) * .42f, -.45f, cosf(b) * .42f), up = V(0, .95f, 0);
            m.quad(p, q, q + up, p + up, V(0, 0, 0));
            m.tri(p + up, q + up, V(0, 1, 0), V(0, 0, 0));
            m.tri(p, q, V(0, -1, 0), V(0, 0, 0));
        }
        break;
    case PS_ICOSA: {
        const float g = 1.618034f, s = .55f;
        const vec3 p[12] = { V(-1, g, 0), V(1, g, 0), V(-1, -g, 0), V(1, -g, 0), V(0, -1, g), V(0, 1, g), V(0, -1, -g), V(0, 1, -g), V(g, 0, -1), V(g, 0, 1), V(-g, 0, -1), V(-g, 0, 1) };
        for (int a = 0; a < 12; a++)
            for (int b = a + 1; b < 12; b++)
                for (int c = b + 1; c < 12; c++)
                    if (len(p[a] - p[b]) < 2.1f && len(p[b] - p[c]) < 2.1f && len(p[a] - p[c]) < 2.1f) m.tri(p[a] * s, p[b] * s, p[c] * s, V(0, 0, 0));
        break;
    }
    case PS_CAPSULE:
        m.grid(72, 60, [&](float u, float w) {
            const float a = w * PI, y = -cosf(a);
            return V(-cosf(u * T) * sinf(a) * .45f, y * .45f + (w > .5f ? .5f : w < .5f ? -.5f : 0), sinf(u * T) * sinf(a) * .45f);
        });
        break;
    case PS_RING: m.grid(160, 24, [&](float u, float w) { return V(-cosf(u * T) * (.9f + .07f * cosf(w * T)), sinf(u * T) * (.9f + .07f * cosf(w * T)), .07f * sinf(w * T)); }); break;
    case PS_SPRING:
        m.tube(420, 14, .085f, .085f, [&](float u) { return V(sinf(u * T * 6) * .5f, (u * 2 - 1) * .88f, cosf(u * T * 6) * .5f); });
        for (float s : { -1.0f, 1.0f }) m.ball(V(0, s * .88f, .5f), V(.085f, .085f, .085f), 16, 12);
        break;
    case PS_STAR:
        for (int i = 0; i < 10; i++) {
            const float a = i * T / 10 + PI / 2, r = i & 1 ? .42f : 1;
            o.push_back({ cosf(a) * r, sinf(a) * r });
        }
        m.cut(o, .14f, .16f);
        break;
    case PS_HEART:
        for (int i = 0; i < 64; i++) {
            const float a = -i * T / 64 + PI, s = sinf(a);
            o.push_back({ s * s * s * .96f, (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 17 + .1f });
        }
        m.cut(o, .16f, .24f);
        break;
    case PS_GEAR:
        for (int i = 0; i < 12; i++)
            for (int q = 0; q < 4; q++) {
                static const float W[4] = { -.32f, -.2f, .2f, .32f };
                const float a = (i + W[q]) * T / 12, r = q == 1 || q == 2 ? 1 : .8f;
                o.push_back({ cosf(a) * r, sinf(a) * r });
            }
        m.cut(o, .16f, .05f);
        for (float s : { -1.0f, 1.0f }) m.grid(64, 16, [&](float u, float w) { return V(cosf(u * T) * (.34f + .08f * cosf(w * T)), sinf(u * T) * (.34f + .08f * cosf(w * T)), s * .2f + .08f * sinf(w * T)); });
        break;
    case PS_PAWN:
        m.lathe({ { 0, -.95f }, { .56f, -.95f }, { .58f, -.9f }, { .58f, -.8f }, { .48f, -.72f } }, 72);
        m.smooth({ { .48f, -.72f }, { .4f, -.62f }, { .24f, -.35f }, { .19f, .02f }, { .22f, .24f } }, 72);
        m.lathe({ { .22f, .24f }, { .36f, .28f }, { .36f, .34f }, { .2f, .4f } }, 72);
        m.ball(V(0, .62f, 0), V(.32f, .32f, .32f));
        break;
    case PS_GOBLET:
        m.lathe({ { 0, -.95f }, { .5f, -.95f }, { .5f, -.91f } }, 72);
        m.smooth({ { .5f, -.91f }, { .2f, -.82f }, { .08f, -.6f }, { .07f, -.3f }, { .13f, -.12f }, { .42f, .08f }, { .56f, .42f }, { .5f, .9f } }, 72);
        m.smooth({ { .46f, .9f }, { .5f, .5f }, { .4f, .18f }, { 0, .06f } }, 72);
        m.lathe({ { .5f, .9f }, { .46f, .9f } }, 72);
        break;
    case PS_COLUMN:
        m.box(V(0, -.93f, 0), V(.44f, .07f, .44f), .015f);
        m.smooth({ { .3f, -.86f }, { .4f, -.82f }, { .37f, -.76f }, { .3f, -.73f } }, 72);
        m.lathe({ { .29f, -.73f }, { .245f, .7f } }, 144, V(0, 0, 0), .1f, 20);
        m.smooth({ { .25f, .7f }, { .28f, .74f }, { .38f, .82f }, { .4f, .86f } }, 72);
        m.box(V(0, .92f, 0), V(.44f, .06f, .44f), .015f);
        break;
    case PS_MOEBIUS:
        for (float s : { -1.0f, 1.0f }) // two skins with a little air between them
            m.grid(200, 14, [&](float u, float w) {
                const float a = u * T, h = a * .5f, q = (w - .5f) * .7f, r = .68f + q * cosf(h), e = s * .012f;
                return V(cosf(a) * (r - e * sinf(h)), q * sinf(h) + e * cosf(h), sinf(a) * (r - e * sinf(h)));
            });
        break;
    case PS_STAIRS:
        for (int i = 0; i < 7; i++) {
            const float h = (i + 1) * .125f;
            m.box(V(-.84f + i * .28f, -.9f + h, 0), V(.14f, h, .55f), .012f);
        }
        break;
    case PS_ARCH:
        for (float s : { -1.0f, 1.0f }) {
            m.box(V(s * .7f, -.45f, 0), V(.2f, .5f, .22f), .02f);
            m.box(V(s * .7f, .08f, 0), V(.25f, .05f, .27f), .015f);
        }
        for (int i = 0; i < 9; i++) { // the stones of the bow
            const float a = PI * i / 9 + .012f, b = PI * (i + 1) / 9 - .012f;
            const float r0 = .5f, r1 = .9f, d = .2f, y = .13f;
            const vec3 q[4] = { V(cosf(a) * r0, sinf(a) * r0 + y, 0), V(cosf(a) * r1, sinf(a) * r1 + y, 0), V(cosf(b) * r1, sinf(b) * r1 + y, 0), V(cosf(b) * r0, sinf(b) * r0 + y, 0) }, mid = (q[0] + q[1] + q[2] + q[3]) * .25f, D = V(0, 0, d);
            for (int e = 0; e < 4; e++) m.quad(q[e] - D, q[(e + 1) % 4] - D, q[(e + 1) % 4] + D, q[e] + D, mid);
            m.quad(q[0] + D, q[1] + D, q[2] + D, q[3] + D, mid);
            m.quad(q[0] - D, q[1] - D, q[2] - D, q[3] - D, mid);
        }
        break;
    case PS_DIAMOND: {
        const int n = 8;
        auto ring = [&](int i, float r, float y, float off) { return V(sinf((i + off) * T / n) * r, y, cosf((i + off) * T / n) * r); };
        const vec3 mid = V(0, 0, 0);
        for (int i = 0; i < n; i++) {
            const vec3 a = ring(i, .55f, .62f, 0), b = ring(i + 1, .55f, .62f, 0), g0 = ring(i, .95f, .28f, .5f), g1 = ring(i + 1, .95f, .28f, .5f), h0 = ring(i, .95f, .2f, .5f), h1 = ring(i + 1, .95f, .2f, .5f);
            m.tri(a, b, V(0, .62f, 0), mid);
            m.tri(a, b, g0, mid);
            m.tri(b, g0, g1, mid);
            m.quad(g0, g1, h1, h0, mid);
            m.tri(h0, h1, ring(i + 1, .4f, -.5f, 0), mid);
            m.tri(h0, ring(i, .4f, -.5f, 0), ring(i + 1, .4f, -.5f, 0), mid);
            m.tri(ring(i, .4f, -.5f, 0), ring(i + 1, .4f, -.5f, 0), V(0, -.95f, 0), mid);
        }
        break;
    }
    case PS_MONITOR:
        m.box(V(0, .2f, .3f), V(.85f, .7f, .12f), .04f); // the front, a bulging screen in it, the tube behind, the foot
        m.grid(40, 30, [&](float u, float w) {
            const float x = u * 2 - 1, y = w * 2 - 1;
            return V(x * .66f, .24f + y * .5f, .425f + .09f * (1 - x * x) * (1 - y * y));
        });
        for (int i = 0; i < 4; i++) {
            static const float X[4] = { 0, 0, -.72f, .72f }, Y[4] = { .8f, -.32f, .24f, .24f }, W[4] = { .78f, .78f, .06f, .06f }, H2[4] = { .06f, .06f, .5f, .5f };
            m.box(V(X[i], Y[i], .45f), V(W[i], H2[i], .05f), .02f);
        }
        m.box(V(0, .22f, -.1f), V(.66f, .55f, .3f), .1f);
        m.box(V(0, .22f, -.5f), V(.42f, .36f, .14f), .06f);
        m.lathe({ { .2f, -.72f }, { .16f, -.5f } }, 32);
        m.lathe({ { 0, -.95f }, { .5f, -.95f }, { .5f, -.88f }, { .44f, -.8f }, { .2f, -.72f } }, 48);
        for (int i = 0; i < 3; i++) m.box(V(.42f + i * .12f, -.4f, .43f), V(.035f, .035f, .02f), .008f);
        break;
    case PS_PALM: {
        auto trunk = [&](float u) { return V(.3f * u * u - .1f, -.98f + u * 1.45f, 0); };
        for (int i = 0; i < 10; i++) { // rings of bark, each a little wider at its top
            const float a = i / 10.0f, b = (i + 1) / 10.0f;
            m.tube(3, 14, lerpf(.115f, .065f, a), lerpf(.115f, .065f, a) * 1.22f, [&](float u) { return trunk(lerpf(a, b + .01f, u)); });
        }
        const vec3 top = trunk(1);
        for (int i = 0; i < 11; i++) { // leaves, folded along the middle
            const float an = i * T / 11 + (i & 1) * .15f, L = i & 1 ? .85f : .72f, up = i & 1 ? .16f : .46f;
            for (float s : { -1.0f, 1.0f })
                m.grid(18, 3, [&](float u, float w) {
                    const float r = u * L, y = up * u * 1.6f - 1.25f * u * u * (up < .3f ? .95f : .75f), wd = .15f * sinf(PI * (.06f + .92f * powf(u, .7f))) * (1 - .35f * (fmodf(u * 9, 1.0f) > .6f)), q = w * wd;
                    return top + V(sinf(an) * r + cosf(an) * q * s, y - q * .75f, cosf(an) * r - sinf(an) * q * s);
                });
        }
        for (int i = 0; i < 4; i++) m.ball(top + V(sinf(i * 1.7f) * .1f, -.08f, cosf(i * 1.7f) * .1f), V(.07f, .08f, .07f), 18, 12);
        break;
    }
    case PS_ROCKET:
        m.smooth({ { .2f, -.62f }, { .32f, -.35f }, { .35f, .05f }, { .27f, .5f }, { .1f, .88f }, { 0, 1 } }, 64);
        m.lathe({ { 0, -.62f }, { .2f, -.62f } }, 48);
        m.lathe({ { .13f, -.8f }, { .13f, -.62f } }, 40);
        m.lathe({ { .22f, -.82f }, { .13f, -.66f } }, 40);
        for (int i = 0; i < 3; i++) {
            const float a = i * T / 3;
            const vec3 x = V(sinf(a), 0, cosf(a)), s = V(cosf(a) * .03f, 0, -sinf(a) * .03f), Y = V(0, 1, 0);
            const vec3 q[5] = { x * .28f + Y * -.1f, x * .62f + Y * -.5f, x * .66f + Y * -.98f, x * .5f + Y * -.82f, x * .22f + Y * -.6f };
            vec3 mid = (q[0] + q[1] + q[2] + q[3] + q[4]) * .2f;
            for (int e = 0; e < 5; e++) m.quad(q[e] - s, q[(e + 1) % 5] - s, q[(e + 1) % 5] + s, q[e] + s, mid);
            for (float d : { -1.0f, 1.0f })
                for (int e = 0; e < 5; e++) m.tri(q[e] + s * d, q[(e + 1) % 5] + s * d, mid + s * d, mid);
        }
        m.grid(40, 14, [&](float u, float w) { return V(cosf(u * T) * (.13f + .03f * cosf(w * T)), .3f + sinf(u * T) * (.13f + .03f * cosf(w * T)), .3f + .03f * sinf(w * T)); });
        m.ball(V(0, .3f, .27f), V(.12f, .12f, .06f), 32, 16);
        break;
    case PS_VASE:
        m.lathe({ { 0, -.95f }, { .32f, -.95f }, { .34f, -.92f } }, 80);
        m.smooth({ { .34f, -.92f }, { .55f, -.55f }, { .62f, -.1f }, { .4f, .35f }, { .22f, .6f }, { .24f, .8f }, { .38f, .95f } }, 80);
        m.smooth({ { .35f, .95f }, { .2f, .8f }, { .18f, .6f }, { .3f, .35f }, { 0, .1f } }, 80);
        m.lathe({ { .38f, .95f }, { .35f, .95f } }, 80);
        break;
    case PS_SPIKES: {
        m.ball(V(0, 0, 0), V(.58f, .58f, .58f), 64, 40);
        for (int i = 0; i < 32; i++) {
            const float y = 1 - (i + .5f) / 16, r = sqrtf(tmax(0.0f, 1 - y * y)), a = i * 2.39996f;
            const vec3 d = V(cosf(a) * r, y, sinf(a) * r), x = norm(cross(d, fabsf(d.y) > .9f ? V(1, 0, 0) : V(0, 1, 0))), z = cross(d, x);
            for (int q = 0; q < 10; q++) {
                const float b = q * T / 10, c = (q + 1) * T / 10;
                m.tri(d * .54f + x * (cosf(b) * .1f) + z * (sinf(b) * .1f), d * .54f + x * (cosf(c) * .1f) + z * (sinf(c) * .1f), d, d * .7f);
            }
        }
        break;
    }
    case PS_TEAPOT: {
        m.lathe({ { 0, -.62f }, { .4f, -.62f }, { .42f, -.58f } }, 80);
        m.smooth({ { .42f, -.58f }, { .6f, -.38f }, { .66f, -.08f }, { .56f, .24f }, { .4f, .4f } }, 80);
        m.lathe({ { .4f, .4f }, { .42f, .43f }, { .38f, .45f } }, 80);
        m.smooth({ { .38f, .45f }, { .28f, .53f }, { .1f, .58f }, { .05f, .62f } }, 80);
        m.ball(V(0, .68f, 0), V(.09f, .08f, .09f), 32, 20);
        m.tube(40, 24, .15f, .075f, [&](float u) { return V(.5f + .5f * u, -.22f + .1f * u + .5f * u * u, 0); });
        m.tube(56, 18, .055f, .055f, [&](float u) {
            const float a = PI * .5f + u * PI;
            return V(-.5f + cosf(a) * .44f, .06f + sinf(a) * .28f, 0);
        });
        break;
    }
    case PS_DUCK:
        m.grid(72, 48, [&](float u, float w) { // the body rises into a tail behind
            const float a = u * T, r = sinf(w * PI), x = -cosf(a) * r * .68f, tail = tmax(0.0f, -x - .32f);
            return V(x, -.42f - cosf(w * PI) * .42f + tail * tail * 3.2f, sinf(a) * r * .52f * (1 - tail * .9f));
        });
        m.ball(V(.3f, .34f, 0), V(.38f, .38f, .36f));
        for (float s : { -1.0f, 1.0f }) {
            m.ball(V(-.08f, -.3f, s * .46f), V(.34f, .2f, .12f), 32, 20);
            m.ball(V(.57f, .44f, s * .17f), V(.05f, .075f, .05f), 20, 14);
        }
        m.ball(V(.7f, .27f, 0), V(.2f, .05f, .19f), 32, 16);
        m.ball(V(.68f, .2f, 0), V(.15f, .045f, .15f), 32, 16);
        break;
    }
}
