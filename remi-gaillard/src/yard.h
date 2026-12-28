// yard.h - the test yard: a pitch with two goals, a row of pads with other surfaces, and ramps, stairs, poles and walls.
// Nothing but boxes, capsules, cones and spheres. The same shapes are what the ball hits, what throws shadows and what is drawn.
#pragma once
#include "ball.h"
#include "render.h"

typedef std::vector<Vtx> Mesh;
static inline u8 b8(float x) { return (u8)(clampf(x, 0, 1) * 255 + 0.5f); }
static inline Vtx vtx(vec3 p, vec3 uv, vec3 c, int m, vec3 n) { Vtx v = { p.x, p.y, p.z, uv.x, uv.y, uv.z, b8(c.x), b8(c.y), b8(c.z), (u8)m, (i8)(n.x * 127), (i8)(n.y * 127), (i8)(n.z * 127), 0 }; return v; }
static void quad(Mesh& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int m, float u = 1, float v = 1) { Vtx A = vtx(a, V(0, 0, 0), col, m, n), B = vtx(b, V(u, 0, 0), col, m, n), C = vtx(c, V(u, v, 0), col, m, n), E = vtx(d, V(0, v, 0), col, m, n); o.push_back(A); o.push_back(B); o.push_back(C); o.push_back(A); o.push_back(C); o.push_back(E); }
// h: half sizes along the axes. uv: texture squares per meter
static void box(Mesh& o, vec3 c, const vec3* ax, vec3 h, vec3 col, int m = M_FLAT, float uv = 1) {
    const float hh[3] = { h.x, h.y, h.z };
    for (int k = 0; k < 3; k++) for (int s = -1; s <= 1; s += 2) { int a = k == 0 ? 2 : 0, b = k == 1 ? 2 : 1;      // upright faces keep v pointing up
        vec3 n = ax[k] * (float)s, f = c + n * hh[k], x = ax[a] * hh[a], y = ax[b] * hh[b]; quad(o, f - x - y, f + x - y, f + x + y, f - x + y, n, col, m, 2 * hh[a] * uv, 2 * hh[b] * uv); }
}
static void axesFor(vec3 up, vec3* ax) { ax[1] = up; ax[0] = norm(cross(fabsf(up.y) < 0.9f ? V(0, 1, 0) : V(0, 0, 1), up)); ax[2] = cross(ax[0], up); }
// a cylinder or a cone between two points
static void tube(Mesh& o, vec3 a, vec3 b, float ra, float rb, vec3 col, int seg = 8, int m = M_FLAT, bool caps = true) { seg *= 3;
    vec3 ax[3]; axesFor(norm(b - a), ax); float L = len(b - a), slope = (ra - rb) / tmax(L, 1e-4f); vec3 p[2], q[2];
    for (int i = 0; i <= seg; i++) { float t = i * 2 * PI / seg; vec3 d = ax[0] * cosf(t) + ax[2] * sinf(t), n = norm(d + ax[1] * slope); p[1] = a + d * ra; q[1] = b + d * rb;
        if (i) { static vec3 pn; float t0 = (i - 1) * 2 * PI / seg; pn = norm(ax[0] * cosf(t0) + ax[2] * sinf(t0) + ax[1] * slope); Vtx A = vtx(p[0], V(0, 0, 0), col, m, pn), B = vtx(p[1], V(1, 0, 0), col, m, n), C = vtx(q[1], V(1, 1, 0), col, m, n), E = vtx(q[0], V(0, 1, 0), col, m, pn);
            o.push_back(A); o.push_back(B); o.push_back(C); o.push_back(A); o.push_back(C); o.push_back(E);
            if (caps) { if (rb > 0.001f) { o.push_back(vtx(b, V(0, 0, 0), col, m, ax[1])); o.push_back(vtx(q[0], V(0, 0, 0), col, m, ax[1])); o.push_back(vtx(q[1], V(0, 0, 0), col, m, ax[1])); } if (ra > 0.001f) { o.push_back(vtx(a, V(0, 0, 0), col, m, -ax[1])); o.push_back(vtx(p[0], V(0, 0, 0), col, m, -ax[1])); o.push_back(vtx(p[1], V(0, 0, 0), col, m, -ax[1])); } } }
        p[0] = p[1]; q[0] = q[1]; }
}
// a round pipe along a line of points, in one piece: where it bends the two halves are cut to fit each other. soft: bent, not welded, so no edge to be seen
static void pipe(Mesh& o, const std::vector<vec3>& p, float r, vec3 col, int seg = 24, bool soft = false, int m = M_METAL) {
    const auto turned = [](vec3 a, vec3 b, vec3 v) { const vec3 c = cross(a, b); return v + cross(c, v) + cross(c, cross(c, v)) * (1 / (1 + dot(a, b))); }; const int n = (int)p.size(); vec3 ax[3], u = norm(p[1] - p[0]), was = u; axesFor(u, ax); vec3 X = ax[0], Z = ax[2];
    for (int k = 0; k + 1 < n; k++) { u = norm(p[k + 1] - p[k]); if (k) { X = turned(was, u, X); Z = turned(was, u, Z); } const vec3 next = k + 2 < n ? norm(p[k + 2] - p[k + 1]) : u, cut[2] = { k ? norm(was + u) : u, norm(u + next) }; Vtx last[2] = {};
        for (int i = 0; i <= seg; i++) { const float t = (i % seg) * 2 * PI / seg; const vec3 d = X * cosf(t) + Z * sinf(t); Vtx e[2]; for (int j = 0; j < 2; j++) { const vec3 nr = !soft ? d : norm(d + (j ? turned(u, next, d) : k ? turned(u, was, d) : d)); e[j] = vtx(p[k + j] + d * r - u * (r * dot(d, cut[j]) / dot(u, cut[j])), V(0, 0, 0), col, m, nr); }
            if (i) { o.push_back(last[0]); o.push_back(e[0]); o.push_back(e[1]); o.push_back(last[0]); o.push_back(e[1]); o.push_back(last[1]);
                for (int j = 0; j < 2; j++) if (j ? k + 2 == n : !k) { const vec3 nr = j ? u : -u; Vtx a = last[j], b = e[j], c = vtx(p[k + j], V(0, 0, 0), col, m, nr); a.nx = b.nx = c.nx; a.ny = b.ny = c.ny; a.nz = b.nz = c.nz; o.push_back(c); o.push_back(a); o.push_back(b); } }
            last[0] = e[0]; last[1] = e[1]; }
        was = u; }
}
// a sphere. at: takes a direction on the unit sphere to its place in the world, nrm: to its normal
template<class AT, class NR> static void sphere(Mesh& o, AT at, NR nrm, vec3 col, int m, int seg = 14, int rows = 9) {
    auto P = [&](int i, int j) { float a = i * 2 * PI / seg, e = j * PI / rows; vec3 d = V(sinf(e) * cosf(a), cosf(e), sinf(e) * sinf(a)); return vtx(at(d), d, col, m, nrm(d)); };
    for (int j = 0; j < rows; j++) for (int i = 0; i < seg; i++) { Vtx a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1); if (j) { o.push_back(a); o.push_back(b); o.push_back(c); } if (j < rows - 1) { o.push_back(a); o.push_back(c); o.push_back(d); } }
}

// one card of foliage: a square of leaves (leaf.glsl cuts them out), lit with the normal n of the whole crown
static void leafCard(Mesh& o, vec3 p, vec3 face, vec3 n, float s, vec3 col, u32& r) {
    vec3 ax[3]; axesFor(face, ax); float a = rnd01(r) * 2 * PI, w = rnd01(r); vec3 x = (ax[0] * cosf(a) + ax[2] * sinf(a)) * s, y = (ax[2] * cosf(a) - ax[0] * sinf(a)) * s; const float K[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } }; for (auto& k : K) o.push_back(vtx(p + x * k[0] + y * k[1], V(k[0], k[1], w), col, M_LEAF, n));
}
static vec3 rndDir(u32& r) { float y = rnd01(r) * 2 - 1, a = rnd01(r) * 2 * PI, q = sqrtf(tmax(0.0f, 1 - y * y)); return V(q * cosf(a), y, q * sinf(a)); }
// a round clump of foliage: dark inside, cards all over it
static void leaves(Mesh& o, vec3 c, float r, int seed, float dark = 1, float card = 0) {
    float k = hashf(seed, 5, 9); vec3 col = mix(V(0.27f, 0.47f, 0.16f), V(0.52f, 0.63f, 0.22f), k * k) * dark; if (card <= 0) card = clampf(r * 0.13f, 0.12f, 0.30f); sphere(o, [&](vec3 d) { return c + d * (r * 0.60f); }, [](vec3 d) { return d; }, col * 0.55f, M_SHADE, 16, 10);
    u32 s = 977u + (u32)seed * 7919u; for (int i = 0; i < 8; i++) rnd32(s); int n = (int)(4 * PI * r * r / (4 * card * card) * 2.7f); for (int i = 0; i < n; i++) { vec3 d = rndDir(s), t = rndDir(s); float in = rnd01(s); leafCard(o, c + d * (r * (0.66f + 0.38f * in)), norm(d + t * 0.75f), norm(d + V(0, 0.15f, 0)), card, col * (0.62f + 0.42f * in), s); }      // the deeper in the darker
}
// a clipped hedge
static void hedge(Mesh& o, vec3 c, const vec3* ax, vec3 h, vec3 col) {
    box(o, c, ax, h - V(0.12f, 0.12f, 0.12f), col * 0.55f, M_SHADE); const float hh[3] = { h.x, h.y, h.z }, card = 0.13f; u32 s = 4177u + (u32)(fabsf(c.x) * 31 + fabsf(c.z) * 57);
    for (int k = 0; k < 3; k++) for (int g = -1; g <= 1; g += 2) { if (k == 1 && g < 0) continue; int a = k == 0 ? 2 : 0, b = k == 1 ? 2 : 1; vec3 n = ax[k] * (float)g; int N = (int)(4 * hh[a] * hh[b] / (4 * card * card) * 3.2f);
        for (int i = 0; i < N; i++) { vec3 p = c + n * (hh[k] - 0.05f + 0.06f * rnd01(s)) + ax[a] * (hh[a] * (rnd01(s) * 2 - 1)) + ax[b] * (hh[b] * (rnd01(s) * 2 - 1)), t = rndDir(s); leafCard(o, p, norm(n + t * 0.8f), norm(n + t * 0.35f + V(0, 0.3f, 0)), card, col, s); } }
}
// a smooth skin over rings of points, seg to a ring. uv: once round, once along
static void skin(Mesh& o, const std::vector<vec3>& p, int seg, vec3 col, int m) {
    int R = (int)p.size() / seg; auto at = [&](int j, int i) { return p[tmax(0, tmin(R - 1, j)) * seg + (i % seg + seg) % seg]; }; std::vector<Vtx> v;
    for (int j = 0; j < R; j++) { vec3 mid = V(0, 0, 0); for (int k = 0; k < seg; k++) mid += at(j, k) * (1.0f / seg); for (int i = 0; i <= seg; i++) { vec3 n = norm(cross(at(j + 1, i) - at(j - 1, i), at(j, i + 1) - at(j, i - 1))); if (dot(n, at(j, i) - mid) < 0) n = -n; v.push_back(vtx(at(j, i), V(i / (float)seg, j / (float)(R - 1), 0), col, m, n)); } }
    for (int j = 0; j + 1 < R; j++) for (int i = 0; i < seg; i++) { int a = j * (seg + 1) + i, d = a + seg + 1; o.push_back(v[a]); o.push_back(v[a + 1]); o.push_back(v[d + 1]); o.push_back(v[a]); o.push_back(v[d + 1]); o.push_back(v[d]); }
}

// ------------------------------------------------------------------ the ground
struct Patch { int x0, z0, x1, z1, surf; float r, g, b; };
static const float GOAL_Z = 45, GOAL_W = 3.66f, GOAL_H = 2.44f, YARD_X = 70, YARD_Z = 60;
static const Patch PADS[] = {      // the first one that holds a place wins, whatever is left is asphalt
    { -34, -50, 34, 50, SF_GRASS, 0.31f, 0.52f, 0.22f },
    { 38, -48, 66, -34, SF_CONCRETE, 0.66f, 0.65f, 0.62f }, { 38, -32, 66, -18, SF_ICE, 0.72f, 0.86f, 0.94f }, { 38, -16, 66, -2, SF_SAND, 0.86f, 0.74f, 0.48f },
    { 38, 0, 66, 14, SF_MUD, 0.40f, 0.28f, 0.19f }, { 38, 16, 66, 30, SF_RUBBER, 0.72f, 0.27f, 0.22f }, { 38, 32, 66, 46, SF_WOOD, 0.74f, 0.53f, 0.31f } };
static const int NPADS = sizeof PADS / sizeof PADS[0];
static int padAt(double x, double z) { for (int i = 0; i < NPADS; i++) if (x >= PADS[i].x0 && x < PADS[i].x1 && z >= PADS[i].z0 && z < PADS[i].z1) return i; return -1; }
static int yardSurf(double x, double z) { int i = padAt(x, z); return i < 0 ? SF_CONCRETE : PADS[i].surf; }

struct Station { const char* name; float x, z, yaw; int level; };
static const Station STATIONS[] = { { "PITCH", 0, 24, 0, 0 }, { "SLALOM", -44, -20, 0, 0 }, { "RAMPS", -48, 6, 0, 0 }, { "KICK WALL", -52, 36, PI, 0 }, { "SURFACES", 52, -54, PI, 0 }, { "THREE BALLS", 0, 4, PI / 2, 0 }, { "SIDELINE", 31.8f, 12.2f, 1.107f, 0 },{ "PARK FIELD", 0, 8.5f, 0, 1 }, { "FAVELA COURT", 0, 8.0f, 0, 2 }, { "BIG PITCH", 0, 24, 0, 3 }, { "BIG PITCH, SIDELINE", 28.5f, 12.2f, 1.107f, 3 }, { "UNDERPASS", 0, 15.6f, 0, 4 }, { "GEMEINDEBAU", -4, 15, 0, 5 } };
static const int NSTATIONS = sizeof STATIONS / sizeof STATIONS[0];

struct Yard {
    static Shape& addBox(Phys& W, vec3 c, vec3 h, int surf, vec3 col, int mat = M_FLAT, float uv = 1, float pitch = 0, float yaw = 0) {
        Shape s; memset(&s, 0, sizeof s); s.type = SH_BOX; s.c = D(c); s.h = D(h); float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
        s.ax[0] = D(V(cy, 0, -sy)); s.ax[2] = D(V(sy * cp, -sp, cy * cp)); s.ax[1] = cross(s.ax[2], s.ax[0]); s.bound = len(s.h); s.surf = surf; s.col[0] = col.x; s.col[1] = col.y; s.col[2] = col.z; s.mat = mat; s.uv = uv; s.solid = s.shadow = true; W.shapes.push_back(s); return W.shapes.back();
    }
    static Shape& addPost(Phys& W, vec3 a, vec3 b, float r, int surf, vec3 col) {
        Shape s; memset(&s, 0, sizeof s); s.type = SH_CAPSULE; s.c = D((a + b) * 0.5f); vec3 ax[3]; axesFor(norm(b - a), ax); for (int i = 0; i < 3; i++) s.ax[i] = D(ax[i]); s.h = D(0, len(b - a) / 2, 0); s.r = r; s.bound = s.h.y + r; s.surf = surf; s.col[0] = col.x; s.col[1] = col.y; s.col[2] = col.z; s.solid = s.shadow = true; W.shapes.push_back(s); return W.shapes.back();
    }
    static void hide(Shape& s) { s.mat = -1; }      // only there for the ball; the frame below is what you see
    // the frame of a goal as it is drawn: posts and crossbar are one pipe R with mitred corners, a thinner one r goes back from each corner and down.
    // A wide goal has a bar along the back too, and a fitting where the three meet; without it the thin pipe is simply bent
    static void frame(Mesh& o, float w, float h, float z, int s, float d, float R, float r, vec3 col) {
        const vec3 dark = V(0.17f, 0.18f, 0.19f); pipe(o, { V(-w, -0.02f, z), V(-w, h, z), V(w, h, z), V(w, -0.02f, z) }, R, col, 32); const bool wide = w > 2; const float B = z + s * d, c = 0.075f;
        for (int k = -1; k <= 1; k += 2) { const float x = k * w; if (wide) { pipe(o, { V(x, h, z + s * R * 0.6f), V(x, h, B), V(x, -0.02f, B) }, r, col); const vec3 at = V(x, h, B); sphere(o, [&](vec3 q) { return at + q * (r * 1.45f); }, [](vec3 q) { return q; }, col, M_METAL, 24, 14); for (const vec3& e : { V(0, 0, (float)-s), V(0, -1, 0), V((float)-k, 0, 0) }) pipe(o, { at, at + e * (r * 2.6f) }, r * 1.22f, col); }
            else { std::vector<vec3> p; p.push_back(V(x, h, z + s * R * 0.6f)); for (int i = 0; i <= 8; i++) { const float a = i * PI / 16; p.push_back(V(x, h - c + c * cosf(a), B - s * c + s * c * sinf(a))); } p.push_back(V(x, -0.02f, B)); pipe(o, p, r, col, 24, true); }
            pipe(o, { V(x, h, z + s * R * 0.8f), V(x, h, z + s * (R + 0.022f)) }, r * 1.35f, col); pipe(o, { V(x, -0.02f, z), V(x, 0.045f, z) }, R + 0.009f, dark, 32); pipe(o, { V(x, -0.02f, B), V(x, 0.035f, B) }, r + 0.008f, dark); }
        if (wide) pipe(o, { V(-w, h, B), V(w, h, B) }, r, col);
    }
    // the net of a goal and what it hangs on: crossbar, posts, a bar back from the top of each post, an upright behind it, and the ground.
    // w: half as wide as the goal. s: which way is back. d: how deep. limZ: a fence behind it
    static void goalNet(Phys& W, float w, float h, float z, int s, float d, float r, vec3 col, float limZ = 0) {
        for (int k = -1; k <= 1; k += 2) { hide(addPost(W, V(k * w, h, z), V(k * w, h, z + s * d), r, SF_METAL, col)); hide(addPost(W, V(k * w, 0, z + s * d), V(k * w, h, z + s * d), r, SF_METAL, col)); Shape& b = addBox(W, V(k * w, h / 2, z + s * d / 2), V(0.02f, h / 2, d / 2), SF_NET, col, -1); b.solid = b.shadow = false; b.wall = true; }
        { Shape& b = addBox(W, V(0, h / 2, z + s * d), V(w, h / 2, 0.02f), SF_NET, col, -1); b.solid = b.shadow = false; b.wall = true; }
        const bool wide = w > 2; if (wide) hide(addPost(W, V(-w, h, z + s * d), V(w, h, z + s * d), r, SF_METAL, col));      // a wide one would hang down in the middle without a bar along the back too
        W.net.push_back(Net()); Net& N = W.net.back(); N.limZ = limZ; const int nx = (int)(w * 12 + 0.5f), nh = (int)(h * 6 + 0.5f), nd = (int)(d * 6 + 0.5f); std::vector<int> id; const int GROUND = 1, FRONT = 2, TOP = 3, BACK = 4;
        auto P = [&](float x, float y, float dz, int pin) { return N.knot(V(x, tmax(y, 0.012f), z + s * dz), pin); };
        auto sheet = [&](int n, int m, vec3 out, int ropeRow) { auto at = [&](int i, int j) { return id[j * (n + 1) + i]; }; for (int j = 0; j <= m; j++) for (int i = 0; i <= n; i++) { if (i < n) N.string(at(i, j), at(i + 1, j), j == ropeRow ? 1.0f : Net::SLACK); if (j < m) N.string(at(i, j), at(i, j + 1), Net::SLACK); if (i < n && j < m) N.mesh4(at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1), out); } };
        for (int j = 0; j <= nd + nh; j++) for (int i = 0; i <= nx; i++) { bool side = i == 0 || i == nx, roof = j <= nd; id.push_back(P(-w + 2 * w * i / nx, roof ? h : h * (nd + nh - j) / nh, roof ? d * j / nd : d, j == 0 ? FRONT : j == nd + nh ? GROUND : side ? (roof ? TOP : BACK) : wide && j == nd ? BACK + 1 : 0)); } sheet(nx, nd + nh, V(0, 1, (float)s), nd);
        for (int k = -1; k <= 1; k += 2) { id.clear(); for (int j = 0; j <= nh; j++) for (int i = 0; i <= nd; i++) id.push_back(P(k * w, h * j / nh, d * i / nd, j == 0 ? GROUND : i == 0 ? FRONT : j == nh ? TOP : i == nd ? BACK : 0)); sheet(nd, nh, V((float)k, 0, 0), -1); }
        N.finishBuild();
    }
    static void build(Phys& W) {
        W.net.clear(); W.shapes.clear(); W.groundAt = yardSurf; const vec3 white = V(0.93f, 0.93f, 0.90f), brick = V(0.66f, 0.38f, 0.30f), grey = V(0.62f, 0.62f, 0.60f), orange = V(0.95f, 0.50f, 0.14f), blue = V(0.24f, 0.42f, 0.70f), yellow = V(0.93f, 0.76f, 0.22f);
        // the wall around it all
        for (int s = -1; s <= 1; s += 2) { addBox(W, V(s * (YARD_X + 0.5f), 1.7f, 0), V(0.5f, 1.7f, YARD_Z + 1), SF_CONCRETE, V(0.72f, 0.70f, 0.64f), M_BRICK, 0.8f); addBox(W, V(0, 1.7f, s * (YARD_Z + 0.5f)), V(YARD_X, 1.7f, 0.5f), SF_CONCRETE, V(0.72f, 0.70f, 0.64f), M_BRICK, 0.8f); }
        for (int s = -1; s <= 1; s += 2) {      // goals
            float z = s * (GOAL_Z + 0.06f), back = 1.9f; hide(addPost(W, V(-GOAL_W, 0, z), V(-GOAL_W, GOAL_H, z), 0.06f, SF_METAL, white)); hide(addPost(W, V(GOAL_W, 0, z), V(GOAL_W, GOAL_H, z), 0.06f, SF_METAL, white)); hide(addPost(W, V(-GOAL_W, GOAL_H, z), V(GOAL_W, GOAL_H, z), 0.06f, SF_METAL, white));
            goalNet(W, GOAL_W, GOAL_H, z, s, back, 0.03f, white); }
        for (int i = 0; i < 9; i++) addPost(W, V(-44 + (i & 1 ? 0.35f : -0.35f), 0, -24 - i * 2.4f), V(-44 + (i & 1 ? 0.35f : -0.35f), 1.5f, -24 - i * 2.4f), 0.04f, SF_RUBBER, i & 1 ? orange : yellow);
        for (int i = 0; i < 5; i++) addPost(W, V(-56, 0, -26 - i * 4.0f), V(-56, 1.5f, -26 - i * 4.0f), 0.04f, SF_RUBBER, blue);
        // ramps: a gentle one, one up to a platform with stairs on the far side, a steep one
        const float A = 14 * PI / 180, L = 3; addBox(W, V(-48, L * sinf(A) - 0.1f * cosf(A), -4), V(2, 0.1f, L), SF_WOOD, V(0.74f, 0.53f, 0.31f), M_PLANKS, 2, A);
        const float top = 2 * L * sinf(A); addBox(W, V(-48, top / 2, -4 - L * cosf(A) - 2), V(2, top / 2, 2), SF_CONCRETE, grey, M_SPECK); for (int i = 0; i < 6; i++) { float h = top * (6 - i) / 7; addBox(W, V(-48, h / 2, -4 - L * cosf(A) - 4.2f - i * 0.4f), V(2, h / 2, 0.2f), SF_CONCRETE, grey, M_SPECK); }
        const float B = 30 * PI / 180; addBox(W, V(-56, 1.5f * sinf(B) - 0.1f * cosf(B), -4), V(2, 0.1f, 1.5f), SF_WOOD, V(0.74f, 0.53f, 0.31f), M_PLANKS, 2, B);
        for (int i = 0; i < 3; i++) addBox(W, V(-62, 0.05f + i * 0.05f, -8 + i * 3.0f), V(1.6f, 0.05f + i * 0.05f, 0.25f), SF_CONCRETE, yellow);
        addBox(W, V(-52, 1.5f, 47), V(7, 1.5f, 0.3f), SF_CONCRETE, brick, M_BRICK, 2); addBox(W, V(-62, 1, 42), V(0.2f, 1, 3), SF_WOOD, V(0.70f, 0.50f, 0.30f), M_PLANKS, 2, 0, 0.6f);
        // a bench by the touchline. Somebody sits on it, see guy.h
        addBox(W, V(36.21f, 0.355f, 10), V(0.27f, 0.025f, 0.85f), SF_WOOD, V(0.62f, 0.42f, 0.25f), M_PLANKS, 6); for (int i = -1; i <= 1; i += 2) addBox(W, V(36.21f, 0.165f, 10 + i * 0.70f), V(0.20f, 0.165f, 0.035f), SF_METAL, V(0.24f, 0.25f, 0.27f));
        for (int i = 1; i < NPADS; i++) { const Patch& p = PADS[i]; addBox(W, V(66.4f, 0.75f, (p.z0 + p.z1) * 0.5f), V(0.2f, 0.75f, 4), p.surf, V(p.r, p.g, p.b) * 0.9f, i == 1 ? M_SPECK : p.surf == SF_WOOD ? M_PLANKS : M_FLAT, 2); }
    }
    static void shapes(const Phys& W, Mesh& o) { for (const Shape& s : W.shapes) { if (s.mat < 0) continue; vec3 c = V(s.col[0], s.col[1], s.col[2]); vec3 ax[3] = { F(s.ax[0]), F(s.ax[1]), F(s.ax[2]) }; if (s.mat == M_LEAF) hedge(o, F(s.c), ax, F(s.h), c); else if (s.type == SH_BOX) box(o, F(s.c), ax, F(s.h), c, s.mat, s.uv); else { vec3 h = ax[1] * (float)s.h.y; tube(o, F(s.c) - h, F(s.c) + h, (float)s.r, (float)s.r, c, 8); } } }
    static void mesh(const Phys& W, Mesh& o) {
        for (int z = (int)-YARD_Z; z < (int)YARD_Z; z += 2) for (int x = (int)-YARD_X; x < (int)YARD_X; x += 2) { int i = padAt(x + 1, z + 1); vec3 c = i < 0 ? V(0.42f, 0.42f, 0.44f) : V(PADS[i].r, PADS[i].g, PADS[i].b); int m = i < 0 ? M_SPECK : PADS[i].surf == SF_GRASS ? M_PITCH : PADS[i].surf == SF_WOOD ? M_PLANKS : PADS[i].surf == SF_RUBBER ? M_CHECK : PADS[i].surf == SF_ICE ? M_ICE : M_SPECK;
            float X = (float)x, Z = (float)z; Vtx q[4]; const int e[4][2] = { { 0, 0 }, { 2, 0 }, { 2, 2 }, { 0, 2 } }; for (int k = 0; k < 4; k++) q[k] = vtx(V(X + e[k][0], 0, Z + e[k][1]), V(X + e[k][0], Z + e[k][1], 0), c, m, V(0, 1, 0)); o.push_back(q[0]); o.push_back(q[1]); o.push_back(q[2]); o.push_back(q[0]); o.push_back(q[2]); o.push_back(q[3]); }
        shapes(W, o); for (int s = -1; s <= 1; s += 2) frame(o, GOAL_W, GOAL_H, s * (GOAL_Z + 0.06f), s, 1.9f, 0.06f, 0.03f, V(0.95f, 0.95f, 0.93f));
        // big plain things behind the wall, so there is something to steer by
        const vec3 X[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }; for (int z = -400; z < 400; z += 20) for (int x = -410; x < 410; x += 20) { if (x >= -70 && x < 70 && z >= -60 && z < 60) continue; float a = (float)x, b = (float)z; quad(o, V(a, 0, b), V(a + 20, 0, b), V(a + 20, 0, b + 20), V(a, 0, b + 20), V(0, 1, 0), V(0.50f, 0.55f, 0.36f), M_LAWN); }
        u32 r = 77; for (int i = 0; i < 46; i++) { float a = i * 2 * PI / 46 + rnd01(r) * 0.1f, d = 105 + rnd01(r) * 60; vec3 p = V(cosf(a) * d * 1.1f, 0, sinf(a) * d); float k = rnd01(r); int t = (int)(rnd01(r) * 4);
            if (t < 2) { float R = 5 + k * 6; vec3 q = p + V(0, R * 0.9f, 0); leaves(o, q, R, i, 0.95f, 0.8f); leaves(o, q + V(R * 0.8f, -R * 0.2f, R * 0.3f), R * 0.7f, i + 90, 0.95f, 0.8f); leaves(o, q + V(-R * 0.3f, R * 0.7f, 0), R * 0.6f, i + 180, 0.95f, 0.8f); }
            else if (t == 2) { float h = 5 + k * 13; box(o, p + V(0, h, 0), X, V(5 + k * 3, h, 6), V(0.72f, 0.66f, 0.58f), M_CHECK, 0.25f); } else tube(o, p, p + V(0, 8 + k * 16, 0), 4, 4, V(0.62f, 0.58f, 0.60f), 8); }
    }
    // ---- for the player: how high the floor is here, and being pushed out of things
    static float floorAt(const Phys& W, vec3 p, float reach) {
        float best = 0; for (const Shape& s : W.shapes) { if (s.type != SH_BOX || !s.solid || s.ax[1].y < 0.6 || bush(s)) continue; d3 o = D(p) - s.c; if (fabs(o.x) > s.bound || fabs(o.z) > s.bound) continue; double h = s.c.y + (s.h.y - o.x * s.ax[1].x - o.z * s.ax[1].z) / s.ax[1].y; d3 q = D(p.x, h, p.z) - s.c; if (fabs(dot(q, s.ax[0])) > s.h.x + 1e-6 || fabs(dot(q, s.ax[2])) > s.h.z + 1e-6) continue; if (h <= p.y + reach && h > best) best = (float)h; } return best;
    }
    static bool bush(const Shape& s) { return s.surf == SF_HEDGE && s.c.y + s.h.y + s.r < 1.7; }      // you push through those, only slower. The tall hedges round the park stop you
    static float inBush(const Phys& W, vec3 p) { float k = 0; for (const Shape& s : W.shapes) { if (!bush(s)) continue; const d3 q = D(p.x, tmin((double)p.y + 0.45, s.c.y + s.h.y * 0.5), p.z), o = q - s.c; if (dot(o, o) > (s.bound + 0.3) * (s.bound + 0.3)) continue; d3 n; k = tmax(k, 1 - smooth(0.0f, 0.22f, (float)Phys::distTo(s, q, n))); } return k; }      // how deep in one: 0 to 1
    static void pushOut(const Phys& W, vec3& p, vec3& v, float r) {
        for (int it = 0; it < 3; it++) for (const Shape& s : W.shapes) { if ((!s.solid && !s.wall) || bush(s) || (s.type == SH_BOX && s.ax[1].y > 0.99 && s.c.y + s.h.y <= p.y + 0.42)) continue; for (float h : { 0.55f, 1.1f, 1.6f }) { d3 q = D(p.x, p.y + h, p.z), o = q - s.c; double far = s.bound + r; if (dot(o, o) > far * far) continue; d3 n; double d = Phys::distTo(s, q, n) - r; if (d >= 0) continue; vec3 m = V((float)n.x, 0, (float)n.z); float l = len(m); if (l < 0.3f) continue; m = m * (1 / l); p += m * (float)-d; float vn = dot(v, m); if (vn < 0) v = v - m * vn; } }
    }
};
