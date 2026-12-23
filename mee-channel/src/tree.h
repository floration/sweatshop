// tree.h - the wood. No drawing in here.
//
// The lower trunk is a voxel grid. Every vertical column of it is a bundle of fibers. The axe is a wedge with a real
// amount of energy: it cuts across fibers (hard), at a slant (easier, Hankinson's formula) and stops when the energy is gone.
// A piece of wood only comes loose when its fibers are cut at BOTH ends, so chips need two cuts that meet.
//
// What is left of the trunk carries the tree (graph.h): which wood is joined to which, and how much force runs through it. Wood
// that hangs on nothing falls. The weakest slice of what carries becomes the hinge, a set of fiber bundles with stiffness,
// tension and crushing strength. Overloaded ones snap, the load moves to the rest, and at some point the tree goes.
// It goes where the leftover wood and the weight send it. Nothing is scripted.
#pragma once
#include "base.h"

enum { SP_BIRCH, SP_ASPEN, SP_HICKORY, SP_PINE, SP_OAK, SP_FIR, SP_SPRUCE, SP_REDWOOD, SP_COUNT };
struct Species {
    const char* name;
    float dens;            // green wood, kg per cubic meter
    float tens, comp;      // strength along the grain, MPa
    float E;               // stiffness, GPa
    float cutP, cutQ;      // work to cut across and along the grain, kJ per square meter
    float split;           // how long a chip can be and still split off, relative
    float crownFrac;       // crown weight relative to the trunk
    float crownBase;       // where the crown starts, fraction of height
    float crownR;          // crown radius, fraction of height
    float bark;            // bark thickness, fraction of radius
    float flare;           // how much the base swells
    bool conifer;
};
static const Species SPEC[SP_COUNT] = {
    { "PAPER BIRCH",   800, 44, 17,  8.5f, 30, 13, 1.00f, 0.22f, 0.32f, 0.17f, 0.045f, 0.10f, false },
    { "QUAKING ASPEN", 750, 36, 15,  7.0f, 25, 11, 1.10f, 0.20f, 0.45f, 0.14f, 0.050f, 0.10f, false },
    { "HICKORY",      1020, 76, 31, 11.0f, 46, 20, 0.80f, 0.24f, 0.42f, 0.18f, 0.060f, 0.16f, false },
    { "RED PINE",      780, 40, 19,  8.8f, 30, 13, 1.10f, 0.15f, 0.55f, 0.13f, 0.070f, 0.12f, true  },
    { "WHITE OAK",    1000, 57, 25,  8.6f, 40, 17, 1.00f, 0.32f, 0.33f, 0.26f, 0.070f, 0.28f, false },
    { "DOUGLAS FIR",   640, 53, 26, 10.8f, 33, 14, 1.15f, 0.14f, 0.42f, 0.10f, 0.085f, 0.22f, true  },
    { "SITKA SPRUCE",  560, 39, 18,  8.5f, 27, 12, 1.15f, 0.13f, 0.36f, 0.10f, 0.030f, 0.30f, true  },
    { "COAST REDWOOD", 800, 52, 29,  8.1f, 28, 11, 1.45f, 0.07f, 0.42f, 0.07f, 0.085f, 0.30f, true  },
};

struct TreeDef { int sp; float D, H; float leanX, leanZ; u32 seed; float hollow, hollowDir; };   // lean: how far the center of mass hangs out, meters

// surface radius of a trunk, shared by the voxels, the upper trunk and the distant trees
static inline float trunkRadius(const TreeDef& t, float phi, float y) {
    const Species& s = SPEC[t.sp]; float f = clampf(1 - y / t.H, 0.0f, 1.0f), r = t.D * 0.5f * powf(f, 0.75f);
    float k = (float)(3 + t.seed % 4), lob = 0.55f + 0.30f * sinf(phi * k + t.seed % 7) + 0.15f * sinf(phi * (k * 2 + 1) + t.seed % 11);
    float yy = tmax(y, -0.3f) / (0.35f * t.D + 0.10f); r *= 1 + s.flare * 2.0f * lob * expf(-yy * 1.6f);
    r *= 1 + 0.012f * sinf(phi * 5 + y * 1.7f / tmax(0.3f, t.D)) + 0.010f * sinf(phi * 3 - y * 0.9f / tmax(0.3f, t.D) + t.seed % 5);
    return r;
}
// how far behind the edge the middle of the haft lies, at x along it (geom.h draws the same line)
static inline float haftZ(float L, float x) { float t = clampf(x / L, 0, 1); return -0.125f + 0.018f * sinf(t * PI * 1.1f) - 0.030f * smooth(0.72f, 1.0f, t); }

struct Chip { vec3 p, v, size; };
struct Piece { int lo[3], n[3]; std::vector<u8> g; vec3 com; float vol; int count; };   // wood that came off in one lump: its own bit of the grid
struct Strike {
    float energy = 0, depth = 0, vol = 0;   // J, m, cubic meters set free
    bool hit = false, stuck = false, glance = false, wide = false, haft = false; vec3 p = { 0,0,0 }; float surf = 0, ground = 0;   // haft: the handle ran into wood and stopped the bit
    std::vector<Chip> chips;
};

struct CutTree {
    TreeDef d; vec3 base = { 0,0,0 };
    // ---- voxels: 0 empty, 255 solid, surface at 128
    int nx = 0, ny = 0, nz = 0; float vx = 0, vy = 0, half = 0, y0 = -0.25f, top = 0; std::vector<u8> g; std::vector<float> Rtab;
    bool quickT = false; float scale = 1, wscale = 1;          // size of a stroke against a real one (depth, width). Always 1 in the game; only quick test trees use more
    std::vector<float> colA, colR;          // per column: angle as a place in Rtab, distance from the middle
    int dirtyLo[3], dirtyHi[3]; u32 version = 1;
    // ---- load above the cut
    float mass = 0, comH = 0, J = 0, L0 = 0; float comX = 0, comZ = 0;
    // ---- what is joined to what (graph.h)
    static const int CN = 26, LH = 8;
    struct Lev { float n = 0, x = 0, z = 0, xx = 0, zz = 0, xz = 0; };   // one level of voxels in a node: count and sums over their places
    struct Node { Lev lv[LH]; float cnt = 0, x = 0, z = 0, wide = 0, neck = 0, eta = 0, v[3] = {}; bool top = false, bot = false; u8 anch = 0; };   // eta: how much of it carries, anch: 1 joined to the crown, 2 to the ground, 3 both
    struct Link { u8 a, b, dir; float area; };
    struct Cell { std::vector<Node> n; std::vector<Link> l; u8 crack = 0; };
    std::vector<Cell> cells; std::vector<u8> lab; std::vector<int> first; int cl = 0, cLo[3], cHi[3], solveIts = 0, cracks = 0; bool joined = true; float shearMax = 0; std::vector<Piece> pieces; u8 snapCol[CN * CN] = {};
    int cellId(int cx, int cy, int cz) const { return (cy * CN + cz) * CN + cx; } int colLo(int c) const { return (c * nx + CN - 1) / CN; }
    int above(size_t col, int j) const { return breakH.empty() ? 0 : Y((float)j) >= breakH[col]; }
    void touch(const int* lo, const int* hi); void touchAll(); bool beside(int x, int y, int z, int x2, int z2) const; void labelCell(int cx, int cy, int cz); void linkCell(int cx, int cy, int cz); int settleGraph(std::vector<int>* rel); bool solveLoad(); int analyze(std::vector<int>* rel = nullptr); bool gapNear(int i, int k, int j, int& a, int& b) const; const Node* nodeAt(int i, int j, int k) const; void setHinge(int j); void makeBreak();
    // ---- hinge
    struct Bundle { float x, z, a, gap; bool dead; float s; };
    std::vector<Bundle> bun; std::vector<u8> snapped;   // snapped: per column, fibers that already tore
    int hs = -1; float Lh = 0.05f, u = 0, tx = 0, tz = 0, wx = 0, wz = 0, damp = 0, ratio = 0, areaLeft = 1, area0 = 1, hingeArea = 0, sevT = 0;
    float snapEv = 0, groan = 0, wind = 0, windDir = 0;
    enum { STAND, GOING, FREE, DOWN } state = STAND;
    float goT = 0, downT = 0;
    // ---- free fall: a rigid pole
    vec3 p = { 0,0,0 }, v = { 0,0,0 }, w = { 0,0,0 }; mat3 R = ident(); float lb = 0, still = 0, freeT = 0; int hung = -1; float thud = 0, brush = 0;
    std::vector<float> breakH;              // per column: height where the wood finally tore
    float cutY = 0;
    // ---- tools and hands
    float bitW = 0.062f;                    // half the width of the axe's edge
    float pushN = 0, pushDir = 0, pushH = 1.55f;   // someone leaning on the trunk: newtons, which way, how high up
    struct Wedge { float x, z, y, lift; }; std::vector<Wedge> wedges; std::vector<float> kerfs;   // wedges driven into a kerf, heights of level saw cuts
    float chordAt(vec3 P, vec3 dr, vec3 e, float s, float a0, float a1, float* lo = 0, float* hi = 0) const; float kerfCut(vec3 P, vec3 dr, vec3 e, float s0, float s1, float a0, float a1, std::vector<int>* rel); float pinch() const;

    size_t id(int x, int y, int z) const { return ((size_t)y * nz + z) * nx + x; }
    float X(float i) const { return (i + 0.5f) * vx - half; } float Y(float j) const { return y0 + (j + 0.5f) * vy; }
    u8 at(int x, int y, int z) const { return x < 0 || z < 0 || x >= nx || z >= nz || y >= ny ? 0 : y < 0 ? 255 : g[id(x, y, z)]; }
    bool solid(vec3 q) const { return at(ifloor((q.x + half) / vx), ifloor((q.y - y0) / vy), ifloor((q.z + half) / vx)) >= 128; }
    bool standing(vec3 q) const { // solid, and part of what still stands once the trunk has parted
        int i = ifloor((q.x + half) / vx), j = ifloor((q.y - y0) / vy), k = ifloor((q.z + half) / vx); return at(i, j, k) >= 128 && (breakH.empty() || j < 0 || !above((size_t)k * nx + i, j)); }
    float Rat(float phi, float y) const {   // table lookup, the real function is slow
        float a = phi / (2 * PI) * 128; if (a < 0) a += 128; int i = (int)a; float f = a - i; int j = clampi(ifloor((y - y0) / vy), 0, ny - 1); const float* r = &Rtab[(size_t)j * 128]; return lerpf(r[i & 127], r[(i + 1) & 127], f);
    }

    float RatC(size_t c, int j) const { float a = colA[c]; int i = (int)a; const float* r = &Rtab[(size_t)j * 128]; return lerpf(r[i & 127], r[(i + 1) & 127], a - i); }

    void init(const TreeDef& def, vec3 at0, bool quick = false) {
        d = def; base = at0; float D = d.D; top = clampf(1.35f + D * 0.55f, 1.4f, 2.9f); float rm = 0; for (int i = 0; i < 64; i++) rm = tmax(rm, trunkRadius(d, i / 64.0f * 2 * PI, y0)); half = rm * 1.03f + 0.01f;
        nx = nz = (int)clampf(46 + 150 * powf(D / 3.7f, 0.42f), 48, 196); if (!quick) nx = nz = clampi((int)(2 * half / 0.0115f), nx, 520); vx = 2 * half / nx; vy = tmax(vx, (top - y0) / 250); ny = (int)ceilf((top - y0) / vy); top = y0 + ny * vy;
        quickT = quick; scale = quick ?3.4f * powf(D, 0.55f) : 1.0f; wscale = powf(scale, 0.8f);
        colA.resize((size_t)nx * nz); colR.resize((size_t)nx * nz); for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) { float x = X((float)i), z = X((float)k), a = atan2f(z, x) / (2 * PI) * 128; colA[(size_t)k * nx + i] = a < 0 ? a + 128 : a; colR[(size_t)k * nx + i] = sqrtf(x * x + z * z); }
        Rtab.resize((size_t)ny * 128); for (int j = 0; j < ny; j++) for (int i = 0; i < 128; i++) Rtab[(size_t)j * 128 + i] = trunkRadius(d, i / 128.0f * 2 * PI, Y((float)j));
        g.assign((size_t)nx * ny * nz, 0); snapped.assign((size_t)nx * nz, 0); lab.assign(g.size(), 0); cl = (ny + LH - 1) / LH; cells.assign((size_t)CN * CN * cl, Cell()); for (int i = 0; i < 3; i++) { cLo[i] = 1 << 28; cHi[i] = -1; }
        for (int j = 0; j < ny; j++) for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) {
            size_t c0 = (size_t)k * nx + i; float s = (RatC(c0, j) - colR[c0]) / vx;
            if (d.hollow > 0 && s > -1) { // a fire-scarred hollow at the foot, as old redwoods have
                float x = X((float)i), z = X((float)k), R0 = D * 0.5f, cx = cosf(d.hollowDir) * R0 * 0.72f, cz = sinf(d.hollowDir) * R0 * 0.72f, ex = (x - cx) / (R0 * d.hollow), ez = (z - cz) / (R0 * d.hollow), ey = (Y((float)j) + 0.2f) / 1.75f, q = sqrtf(ex * ex + ey * ey + ez * ez);
                if (q < 1.3f) q += 0.05f * sinf(x * 9 + z * 5) + 0.04f * sinf(Y((float)j) * 7 + z * 8); s = tmin(s, (q - 1) * R0 * d.hollow / vx);
            }
            g[id(i, j, k)] = (u8)(clampf(0.5f + s * 0.5f, 0, 1) * 255);
        }
        // weight, center of mass and inertia from the taper
        const Species& sp = SPEC[d.sp]; float m = 0, mh = 0, mj = 0; for (int i = 0; i < 200; i++) { float y = (i + 0.5f) / 200 * d.H, r = D * 0.5f * powf(1 - y / d.H, 0.75f), dm = PI * r * r * d.H / 200 * sp.dens; m += dm; mh += dm * y; mj += dm * y * y; }
        float cm = m * sp.crownFrac, ch = d.H * lerpf(sp.crownBase, 1, 0.42f); m += cm; mh += cm * ch; mj += cm * (ch * ch + d.H * d.H * 0.02f); mass = m; comH = mh / m; J = mj; comX = d.leanX; comZ = d.leanZ;
        area0 = 0; { int j = clampi((int)((1.0f - y0) / vy), 0, ny - 1); for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) if (g[id(i, j, k)] >= 128) area0 += vx * vx; }
        dirtyAll(); touchAll(); analyze(); pieces.clear(); dirtyAll();
    }
    void dirtyAll() { for (int i = 0; i < 3; i++) { dirtyLo[i] = 0; dirtyHi[i] = i == 1 ? ny : nx; } version++; }
    void reloaded() { /* the voxels were replaced from a save */ touchAll(); for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) if (snapped[(size_t)k * nx + i]) snapCol[k * CN / nz * CN + i * CN / nx] = 1; analyze(); pieces.clear(); }

    // ---- first wood along a line, in tree space. Returns distance, or -1
    float raycast(vec3 o, vec3 dir, float maxD) const { float st = tmin(vx, vy) * 0.5f; for (float t = 0; t < maxD; t += st) { vec3 q = o + dir * t; if (q.y < top && q.y > y0 && fabsf(q.x) < half && fabsf(q.z) < half && solid(q)) return t; } return -1; }
    vec3 surfNormal(vec3 q) const {
        int i = ifloor((q.x + half) / vx), j = ifloor((q.y - y0) / vy), k = ifloor((q.z + half) / vx); vec3 n = V(0, 0, 0);
        for (int c = -2; c <= 2; c++) for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) { float v = at(i + a, j + b, k + c) / 255.0f; n -= V((float)a * vx, (float)b * vy, (float)c * vx) * v; }
        return norm(n);
    }
    static float hankinson(float P, float Q, float s2) { return P * Q / (P * s2 + Q * (1 - s2)); }
    // Does the haft touch wood, with the middle of the edge at P? he: along the haft to the hands, fw: the way the bit points
    bool haftIn(vec3 P, vec3 fw, vec3 he, float L) const { for (float x = 0.07f; x < L; x += 0.015f) { vec3 q = P + he * x + fw * (haftZ(L, x) + 0.017f); if (q.y < top && q.y > y0 && solid(q)) return true; } return false; }

    // One blow. aim: a point on the wood, dir: which way the bit travels, E: energy in the head, sharp: 0..1. dry: only report.
    // hand: 1 or -1 for the side the haft points to, 0 for a bit without one; hl: how long the haft is
    Strike strike(vec3 aim, vec3 dir, float E, float sharp, bool dry = false, int hand = 0, float hl = 0) {
        Strike r; r.energy = E; const Species& sp = SPEC[d.sp]; vec3 vh = norm(V(dir.x, 0, dir.z)), e = V(-vh.z, 0, vh.x), n = norm(cross(e, dir)); if (n.y < 0) n = -n; const float hw = bitW * wscale, bitArc = 0.012f * scale; const int NS = 9;
        // the head comes in from outside: whatever it meets first is what it hits
        // (only the last bit of its way: before that it comes round in an arc, not down this line)
        float back = quickT ? d.D + 0.6f : 0.45f, st = vx * 0.5f, t0 = -1; if (!quickT) while (back > 0.05f && (aim - dir * back).y < top && solid(aim - dir * back)) back -= 0.02f; vec3 o = aim - dir * back;
        for (float t = 0; t < back + 0.25f * scale && t0 < 0; t += st) for (int k = -2; k <= 2; k++) { vec3 q = o + dir * t + e * (hw * 0.45f * k); if (q.y < top && solid(q)) { t0 = t; break; } }
        if (t0 < 0) return r; vec3 P = o + dir * t0; r.hit = true; r.p = P; if (P.y < y0 + 0.28f) { r.ground = 1; }
        vec3 sn = surfNormal(P); r.surf = -dot(sn, dir); if (r.surf < 0.20f) { r.glance = true; E *= 0.25f; }
        // cut until the energy is spent, or until the haft runs into wood
        float s2 = dir.y * dir.y, res = hankinson(sp.cutP, sp.cutQ, s2) * 1000 / (0.45f + 0.55f * sharp), left = E * 0.92f, dep = 0; float ds = vx * 0.5f, maxDep = 0.17f * scale; const vec3 he = e * (float)-hand;
        while (left > 0 && dep < maxDep) {
            if (hand && !quickT && haftIn(P + dir * dep, dir, he, hl)) { r.haft = true; break; }
            int c = 0; for (int k = 0; k < NS; k++) { float a = (k + 0.5f) / NS * 2 - 1; vec3 q = P + dir * (dep - a * a * bitArc) + e * (a * hw); if (solid(q)) c++; }
            float f = c / (float)NS; float dphys = dep / scale; left -= res * 0.55f * f * 2 * bitW * (ds / scale) * (1 + dphys / 0.055f); if (f < 0.01f) left -= 0.3f; dep += ds;
        }
        r.depth = dep; if (dry && r.glance) return r; if (r.haft && dep < 0.004f) return r;
        // ---- the kerf
        const float tb = tmax(vy * 1.1f, 0.0f); int lo[3], hi[3]; vec3 mn = V(1e9f, 1e9f, 1e9f), mx = V(-1e9f, -1e9f, -1e9f);
        for (int c = 0; c < 8; c++) { vec3 q = P + dir * (c & 1 ? dep + vx : -0.03f * scale) + e * ((c & 2 ? 1.0f : -1.0f) * hw * 1.35f) + V(0, (c & 4) ? 0.03f * scale : -0.03f * scale, 0); mn = V(tmin(mn.x, q.x), tmin(mn.y, q.y), tmin(mn.z, q.z)); mx = V(tmax(mx.x, q.x), tmax(mx.y, q.y), tmax(mx.z, q.z)); }
        lo[0] = clampi(ifloor((mn.x + half) / vx) - 1, 0, nx - 1); hi[0] = clampi(ifloor((mx.x + half) / vx) + 2, 1, nx); lo[2] = clampi(ifloor((mn.z + half) / vx) - 1, 0, nz - 1); hi[2] = clampi(ifloor((mx.z + half) / vx) + 2, 1, nz); lo[1] = clampi(ifloor((mn.y - y0) / vy) - 1, 0, ny - 1); hi[1] = clampi(ifloor((mx.y - y0) / vy) + 2, 1, ny);
        int glo[3] = { lo[0], lo[1], lo[2] }, ghi[3] = { hi[0], hi[1], hi[2] };
        if (!dry) for (int j = lo[1]; j < hi[1]; j++) for (int k = lo[2]; k < hi[2]; k++) for (int i = lo[0]; i < hi[0]; i++) {
            vec3 q = V(X((float)i), Y((float)j), X((float)k)) - P; float s = dot(q, dir), a = dot(q, e), h = fabsf(dot(q, n)); float ae = a / hw, tip = dep - ae * ae * bitArc, th = tb * 0.5f + tmax(0.0f, tip - s) * 0.10f; float sd = tmax(tmax(fabsf(a) - hw, s - tip), tmax(h - th, -s - 0.03f * scale));
            u8 nv = (u8)(clampf(0.5f + sd / vx * 0.6f, 0, 1) * 255); u8& c = g[id(i, j, k)]; if (nv < c) c = nv;
        }
        // ---- chips: fibers cut at both ends and short enough to split off
        const float maxL = (quickT ? 0.11f + 0.0014f * E * (0.5f + 0.5f * sharp) : 0.06f + 0.0011f * E *(0.5f + 0.5f * sharp)) * sp.split * scale, spread = hw * 1.18f; u32 rs = hash2((int)(P.x * 900), (int)(P.y * 900) + (int)(P.z * 700)); int nfree = 0; int tooLong = 0, cols = 0;
        std::vector<int> rel;
        for (int k = lo[2]; k < hi[2]; k++) for (int i = lo[0]; i < hi[0]; i++) {
            float x = X((float)i) - P.x, z = X((float)k) - P.z, a = x * e.x + z * e.z, s = (x * vh.x + z * vh.z); float jag = 1 + 0.12f * (hashf(i, k, d.seed) - 0.5f); if (fabsf(a) > spread * jag) continue;
            float vhl = sqrtf(tmax(0.02f, 1 - s2)), along = s / vhl, tip = dep - (a / hw) * (a / hw) * bitArc; if (along > tip + vx * 0.5f || along < -0.03f * scale) continue;
            float yk = P.y + along * dir.y; int jk = ifloor((yk - y0) / vy); if (jk < 1 || jk >= ny - 1) continue; int hb = 1 + (int)((tb * 0.5f + (tip - along) * 0.1f) / vy); cols++;
            for (int up = 0; up < 2; up++) {
                int j = jk, step = up ? 1 : -1, skip = 0; while (skip <= hb && j > 0 && j < ny - 1 && (dry ? skip < 1 : g[id(i, j, k)] < 128)) { j += step; skip++; }
                if (g[id(i, j, k)] < 128) continue; int j1 = j, L = 0; bool open = false; while (true) { if (j1 < 0 || j1 >= ny) break; if (g[id(i, j1, k)] < 128) { open = true; break; } L++; j1 += step; if (L * vy > maxL * 1.6f) break; }
                if (!open) continue; if (L * vy > maxL * jag) { tooLong++; continue; }
                for (int q = j; q != j1; q += step) { nfree++; if (!dry) { g[id(i, q, k)] = 0; glo[1] = tmin(glo[1], q); ghi[1] = tmax(ghi[1], q + 1); if (nfree % 7 == 0) rel.push_back((int)id(i, q, k)); } }
            }
        }
        r.vol = nfree * vx * vx * vy; r.wide = tooLong > cols / 3 && r.vol < 1e-6f; if (dry) return r;
        for (int a = 0; a < 3; a++) { int m = a == 1 ? ny : nx; dirtyLo[a] = tmin(dirtyLo[a], tmax(0, glo[a] - 2)); dirtyHi[a] = tmax(dirtyHi[a], tmin(m, ghi[a] + 2)); }
        version++; touch(glo, ghi); size_t was = pieces.size(); r.vol += analyze(&rel) * vx * vx * vy; for (size_t i = was; i < pieces.size(); i++) r.vol += pieces[i].vol;
        // the bit wedges in when it went deep and nothing gave way
        float dphys = dep / scale; float freeNorm = r.vol / (scale * scale * scale); r.stuck = !r.glance && dphys > 0.024f && freeNorm < 0.000022f;
        float chipV = tmin(r.vol, 0.004f * scale * scale * scale); int nc = r.vol > 0 ? clampi((int)(freeNorm * 60000) + 1, 1, 14) : (r.glance ? 1 : 2); float each = chipV / nc, sz = clampf(powf(tmax(each, 1e-7f) * 2.2f, 1 / 3.0f), 0.008f, 0.5f);
        for (int c = 0; c < nc; c++) { Chip ch; ch.p = rel.empty() ? P : cellPos(rel[rnd32(rs) % rel.size()]); vec3 out = norm(sn + V(0, 0.55f, 0) - dir * 0.3f); float sp2 = rnds(rs, 1.0f, 3.4f) * (0.6f + E * 0.006f); ch.v = out * sp2 + V(rnds(rs, -1, 1), rnds(rs, 0, 1.4f), rnds(rs, -1, 1)) * 0.9f; float q = rnds(rs, 0.6f, 1.35f); ch.size = V(sz * 0.75f * q, sz * 1.5f * q, sz * 0.32f * q); r.chips.push_back(ch); }
        return r;
    }
    vec3 cellPos(int i) const { int x = i % nx, z = i / nx % nz, y = i / nx / nz; return V(X((float)x), Y((float)y), X((float)z)); }

    // vertical force and moments from the hinge at a given stretch u and lean (tx,tz)
    float hingeForce(float uu, float* mx, float* mz, float* k) const {
        const Species& sp = SPEC[d.sp]; const float E = sp.E * 1e9f, T = sp.tens * 1e6f, Cc = sp.comp * 1e6f, sq = seat(); double F = 0, Mx = 0, Mz = 0, K = 0;
        for (const Bundle& b : bun) { const float bx = b.x * sq, bz = b.z * sq; float st = (uu - tx * bx - tz * bz + b.gap) / Lh; float s; if (b.dead) { if (st >= 0) continue; s = E * 0.5f * st; } else s = E * st; if (s > T) s = T; else if (s < -Cc) { s = -Cc + (s + Cc) * 0.02f; K += E * 0.02f * b.a / Lh; } else K += E * b.a / Lh; F += s * b.a; Mx += s * b.a * bx; Mz += s * b.a * bz; }
        if (mx) { *mx = (float)Mx; *mz = (float)Mz; } if (k) *k = (float)K; return (float)F;
    }
    float seat() const { return clampf(1 - 0.3f * sevT, 0.02f, 1); }   // cut right through, a trunk rocks on its stump and rounds off the rim it stands on
    float tilt() const { return state >= FREE ? acosf(clampf(R.y.y, -1, 1)) : sqrtf(tx * tx + tz * tz); }
    bool severed() const { for (const Bundle& b : bun) if (!b.dead) return false; return true; }

    void stepHinge(float dt, float time) {
        if (state <= GOING && severed()) sevT += dt;
        const Species& sp = SPEC[d.sp]; const float E = sp.E * 1e9f, W = mass * GRAV, bs = 0.016f, sq = seat(); float lo = -1.5f * d.D - 0.3f, hi = 0.4f * d.D + 0.1f, uu = clampf(u, lo, hi), mx, mz, k;
        for (int it = 0; it < 26; it++) { float F = hingeForce(uu, &mx, &mz, &k) + W; if (fabsf(F) < W * 1e-4f + 0.01f) break; if (F > 0) hi = uu; else lo = uu; float nu = k > 1 ? uu - F / k : 1e9f; if (!(nu > lo && nu < hi)) nu = 0.5f * (lo + hi); uu = nu; } u = uu; hingeForce(u, &mx, &mz, &k);
        float a = sqrtf(tx * tx + tz * tz), sa = a > 1e-6f ? sinf(a) / a : 1, h = comH - cutY; float gust = 0.35f + 0.35f * sinf(time * 0.7f) + 0.3f * sinf(time * 1.9f + 1); float area = d.H * d.H * sp.crownR * 0.9f, wf = 0.5f * 1.2f * 0.25f * area * wind * wind * gust;
        float ax = W * (comX + h * sa * tx) + mx + wf * h * cosf(windDir), az = W * (comZ + h * sa * tz) + mz + wf * h * sinf(windDir); if (pushN > 0) { ax += pushN * (pushH - cutY) * cosf(pushDir); az += pushN * (pushH - cutY) * sinf(pushDir); } float sp0 = sqrtf(wx * wx + wz * wz), drag = 0.5f * 1.2f * 0.30f * area * powf(comH * 1.2f, 3) * sp0; float dm = a < 0.05f ? damp : damp * 0.03f;
        ax -= (dm + drag) * wx; az -= (dm + drag) * wz; wx += ax / J * dt; wz += az / J * dt; tx += wx * dt; tz += wz * dt;
        // fibers past their limit let go
        float torn = 0, total = 0, act = 0; for (Bundle& b : bun) { float st = (u - tx * b.x * sq - tz * b.z * sq + b.gap) / Lh; b.s = b.dead ? (st < 0 ? tmax(E * 0.5f * st / (sp.comp * 1e6f), -1.0f) : 0) : clampf(st > 0 ? E * st / (sp.tens * 1e6f) : E * st / (sp.comp * 1e6f), -1, 1); if (b.gap > 0) continue; total += b.a; if (!b.dead && st > bs) { b.dead = true; torn += b.a; markSnap(b); } act = tmax(act, fabsf(b.s)); }
        if (torn > 0) snapEv += torn / tmax(area0, 1e-6f); groan = act > 0.7f ? clampf((act - 0.7f) * 1.5f + sp0 * 4, 0, 1) : 0;
        /* sitting back until a saw cut closes is not falling yet: a wedge or a push can still turn it round */ if (state == STAND && a > tmax(0.025f, tmin(0.10f, 2.2f * vy / d.D))) { state = GOING; goT = 0; makeBreak(); } if (state == GOING) goT += dt;
    }
    void markSnap(const Bundle& b) { int bi = clampi((int)((b.x + half) / vx) * CN / nx, 0, CN - 1), bk = clampi((int)((b.z + half) / vx) * CN / nz, 0, CN - 1); snapCol[bk * CN + bi] = 1; for (int k = 0; k < nz; k++) if (k * CN / nz == bk) for (int i = 0; i < nx; i++) if (i * CN / nx == bi) snapped[(size_t)k * nx + i] = 1; }

    // ---- let go of the stump: from here it is a pole with weight
    void release() {
        if (breakH.empty()) makeBreak(); state = FREE; freeT = still = 0; float a = sqrtf(tx * tx + tz * tz); vec3 dir = a > 1e-5f ? V(tx / a, 0, tz / a) : V(1, 0, 0), ax = V(dir.z, 0, -dir.x); R = rotm(ax, a); w = ax * ((wx * dir.x + wz * dir.z));
        vec3 piv = base + V(0, cutY, 0) + V(0, u, 0); lb = comH - cutY; p = piv + R * V(comX * 0, lb, comZ * 0); v = cross(w, p - piv);
    }
    float radAt(float s) const { return d.D * 0.5f * powf(clampf(1 - (s + cutY) / d.H, 0, 1), 0.75f); }   // s: along the log from the cut
    void stepFree(float dt, const std::function<float(float, float)>& ground, const std::function<float(CutTree&, vec3 a, vec3 b, vec3* f, vec3* at)>& others) {
        const Species& sp = SPEC[d.sp]; float L = d.H - cutY; vec3 F = V(0, -mass * GRAV, 0), T = V(0, 0, 0); vec3 ax = R.y, butt = p - ax * lb; const int N = 18; float k = mass * 330, c = mass * 14, Ip = tmax(1e-6f, J - mass * comH * comH * 0.98f); float imp = 0, br = 0;
        auto add = [&](vec3 f, vec3 q) { F += f; T += cross(q - p, f); };
        for (int i = 0; i < N; i++) {
            float s = L * i / (N - 1), r = radAt(s), h = s + cutY; vec3 q = butt + ax * s, vq = v + cross(w, q - p); float gy = ground(q.x, q.z), pen = gy + r - q.y; float sh = (i == 0 || i == N - 1) ? 0.7f : 1;
            if (pen > 0) { float fn = tmax(0.0f, k * tmin(pen, 1.0f) * sh * (vq.y > 0 ? 0.25f : 1.0f) - c * vq.y * sh); /* dirt gives way, it doesn't throw the log back */ vec3 vt = V(vq.x, 0, vq.z); float vl = len(vt); vec3 f = V(0, fn, 0); if (vl > 1e-4f) f -= vt * (tmin(fn * 0.55f, c * 2 * vl) / vl); add(f, q); imp += tmax(0.0f, -vq.y) * mass / N; }
            if (h > d.H * sp.crownBase) { // limbs: springy, they crush and brake
                float t = (h / d.H - sp.crownBase) / (1 - sp.crownBase), rc = sp.crownR * d.H * 0.42f * sinf(PI * clampf(0.15f + 0.8f * t, 0, 1)); float pc = gy + r + rc - q.y; if (pc > 0) { float f = mass * (4.0f * tmin(pc / rc, 1.0f)) / 5 * (vq.y < 0 ? 1.0f : 0.25f) + tmax(0.0f, -vq.y) * mass * 0.10f; add(V(-vq.x * mass * 0.05f, f, -vq.z * mass * 0.05f), q); br += tmax(0.0f, -vq.y) * 0.05f; }
                float A = rc * 2 * L / N * 0.5f, vl = len(vq); add(vq * (-0.5f * 1.2f * 0.6f * A * vl), q);
            }
        }
        // resting on its own stump
        float Rs = d.D * 0.5f, ys = base.y + cutY; for (int i = 0; i < 24; i++) { float s = tmin(L, 5 * d.D + 1) * i / 23; vec3 q = butt + ax * s; float dx = q.x - base.x, dz = q.z - base.z, r = radAt(s) * sqrtf(tmax(0.0f, 1 - ax.y * ax.y)); if (dx * dx + dz * dz < Rs * Rs) { float pen = ys + r - q.y; if (pen > 0 && pen < d.D * 0.8f + 0.1f) { vec3 vq = v + cross(w, q - p); float fn = tmax(0.0f, k * tmin(pen, 0.12f) * (vq.y > 0 ? 0.05f : 0.25f) - c * vq.y * 0.25f); vec3 f = V(0, fn, 0), vt = V(vq.x, 0, vq.z); float vl = len(vt); if (vl > 1e-4f) f -= vt * (tmin(fn * 0.35f, c * vl) / vl); add(f, q); } } }
        if (others) { vec3 f = V(0, 0, 0), q = p; brush += others(*this, butt, butt + ax * L, &f, &q); if (dot(f, f) > 0) add(f, q); }
        v += F * (dt / mass); T = T - ax * dot(T, ax); w += T * (dt / Ip); w = w - ax * dot(w, ax); float damp0 = 1 - 0.05f * dt; v = v * damp0; w = w * damp0; p += v * dt; float wl = len(w); if (wl > 1e-6f) R = orth(rotm(w * (1 / wl), wl * dt) * R);
        thud = tmax(thud, imp / mass); brush += br * dt; freeT += dt; float sp1 = len(v) + wl * L * 0.5f; if (sp1 < 0.35f && freeT > 0.5f) still += dt; else still = tmax(0.0f, still - dt * 2); if (still > 0.7f || freeT > 22) { state = DOWN; downT = 0; v = w = V(0, 0, 0); }
    }
    // the log's frame in the world. Local coordinates are the standing tree's
    void logFrame(mat3& m, vec3& o) const {
        if (state >= FREE) { m = R; o = p - R * V(0, comH, 0); return; } float a = sqrtf(tx * tx + tz * tz); vec3 dir = a > 1e-6f ? V(tx / a, 0, tz / a) : V(1, 0, 0); a *= smooth(-0.15f, 0.7f, goT); m = rotm(V(dir.z, 0, -dir.x), a); vec3 piv = V(0, cutY, 0); o = base + piv + V(0, u, 0) - m * piv;
    }
    float bearing() const { if (state >= FREE) return atan2f(R.y.z, R.y.x); return atan2f(tz, tx); }
};
#include "graph.h"

// ---- a lump of wood that came off: a rigid body that lands, slides and comes to rest on the ground or on the stump
struct Lump {
    int wi = -1, sp = 0; vec3 p = { 0,0,0 }, v = { 0,0,0 }, w = { 0,0,0 }, com = { 0,0,0 }, inv = { 0,0,0 }; mat3 R = ident(); float m = 1, still = 0, age = 0, hitV = 0; bool rest = false; std::vector<vec3> pts;
    void init(const CutTree& t, const Piece& c) {
        com = c.com; p = t.base + com; sp = t.d.sp; m = c.vol * SPEC[sp].dens; std::vector<vec3> s; vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo; const int A = c.n[0], B = c.n[1], C = c.n[2]; auto S = [&](int x, int y, int z) { return x >= 0 && y >= 0 && z >= 0 && x < A && y < B && z < C && c.g[((size_t)y * C + z) * A + x] >= 128; };
        for (int y = 0; y < B; y++) for (int z = 0; z < C; z++) for (int x = 0; x < A; x++) { if (!S(x, y, z)) continue; if (S(x - 1, y, z) && S(x + 1, y, z) && S(x, y - 1, z) && S(x, y + 1, z) && S(x, y, z - 1) && S(x, y, z + 1)) continue; vec3 q = V(t.X((float)(x + c.lo[0])), t.Y((float)(y + c.lo[1])), t.X((float)(z + c.lo[2]))) - com; s.push_back(q); lo = V(tmin(lo.x, q.x), tmin(lo.y, q.y), tmin(lo.z, q.z)); hi = V(tmax(hi.x, q.x), tmax(hi.y, q.y), tmax(hi.z, q.z)); }
        vec3 e = hi - lo + V(0.01f, 0.01f, 0.01f); inv = V(12 / (m * (e.y * e.y + e.z * e.z)), 12 / (m * (e.x * e.x + e.z * e.z)), 12 / (m * (e.x * e.x + e.y * e.y)));
        for (int i = 0; i < 26; i++) { static const float G = 2.39996f; float y = 1 - (i + 0.5f) / 13, r = sqrtf(1 - y * y); vec3 dr = V(cosf(i * G) * r, y, sinf(i * G) * r); float b = -1e9f; vec3 q = s[0]; for (const vec3& z : s) { float f = dot(z, dr); if (f > b) { b = f; q = z; } } pts.push_back(q); } size_t st = tmax((size_t)1, s.size() / 30); for (size_t i = st / 2; i < s.size(); i += st) pts.push_back(s[i]);
    }
    vec3 iw(vec3 t) const { vec3 l = tmul(R, t); return R * V(l.x * inv.x, l.y * inv.y, l.z * inv.z); }
    void kick(vec3 dv, vec3 at) { v += dv; w += iw(cross(at - p, dv * m)) * 0.5f; float l = len(w); if (l > 9) w = w * (9 / l); rest = false; still = age = 0; }
    void step(float dt, const CutTree* t, const std::function<float(float, float)>& ground, const std::function<bool(vec3, vec3&, float&)>* other = 0) { // other: more wood it can lie on. Which way is out, and how deep
        if (rest) return; age += dt; v.y -= GRAV * dt; p += v * dt; float wl = len(w); if (wl > 1e-5f) R = orth(rotm(w * (1 / wl), wl * dt) * R); vec3 fix = V(0, 0, 0); int n = 0;
        for (const vec3& c : pts) {
            vec3 r = R * c, q = p + r, nr = V(0, 1, 0); float pen = ground(q.x, q.z) - q.y; if (pen <= 0 && other) { if (!(*other)(q, nr, pen)) continue; } else if (pen <= 0) { if (!t || !t->standing(q - t->base)) continue; nr = t->surfNormal(q - t->base); pen = t->vx * 0.8f; }
            n++; if (pen > len(fix)) fix = nr * tmin(pen, 0.05f); vec3 vq = v + cross(w, r); float vn = dot(vq, nr); if (vn >= 0) continue; hitV = tmax(hitV, -vn); vec3 rn = cross(r, nr); float j = -vn * (vn < -0.6f ? 1.18f : 1.0f) / (1 / m + dot(rn, iw(rn))); v += nr * (j / m); w += iw(rn * j);
            vq = v + cross(w, r); vec3 vt = vq - nr * dot(vq, nr); float vl = len(vt); if (vl > 1e-4f) { vt = vt * (1 / vl); vec3 rt = cross(r, vt); float jt = -tmin(vl / (1 / m + dot(rt, iw(rt))), 0.5f * j); v += vt * (jt / m); w += iw(rt * jt); }
        }
        p += fix * 0.25f; if (n) { w = w * (1 - 1.5f * dt); float s = len(v) + len(w) * 0.1f; if (s < 0.16f) still += dt; else still = tmax(0.0f, still - dt); if (still > 0.35f || age > 15) { rest = true; v = w = V(0, 0, 0); } }
    }
};
