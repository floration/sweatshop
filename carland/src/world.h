// world.h - building and streaming the endless world. Everything is a pure function of the seed and the position, so any
// place you drive away from comes back exactly the same: it is all regenerated on demand.
//   maps.h   the noise maps: land and sea, mountains, climate, towns, and the zoning inside them
//   roads.h  the road network laid over those maps, and its graph
//   here     160 m chunks, meshed on worker threads at two levels of detail, with collision and physics data. Roads ride a
//            smooth "base" height and the terrain is cut and filled to meet them; motorways run above on their own decks
#pragma once
#include "town.h"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>

// ------------------------------------------------------------------ meshing helpers
struct C3 { u8 r, g, b; };
static inline C3 col3(float r, float g, float b) { C3 c = { (u8)clampf(r * 255 + 0.5f, 0, 255), (u8)clampf(g * 255 + 0.5f, 0, 255), (u8)clampf(b * 255 + 0.5f, 0, 255) }; return c; }
static inline C3 colv(vec3 c) { return col3(c.x, c.y, c.z); }
struct MB {
    std::vector<Vtx>* v; float tc = 1, ts = 0, tx = 0, tz = 0;   // everything added is first turned about (tx,tz), so buildings can face their streets
    void turn(float cx, float cz, float yaw) { tc = cosf(yaw); ts = sinf(yaw); tx = cx; tz = cz; } void unturn() { tc = 1; ts = 0; }
    void vert(vec3 p, vec3 n, C3 c, u8 m) { if (ts != 0) { float dx = p.x - tx, dz = p.z - tz; p.x = tx + dx * tc - dz * ts; p.z = tz + dx * ts + dz * tc; n = V(n.x * tc - n.z * ts, n.y, n.x * ts + n.z * tc); } Vtx x; x.x = p.x; x.y = p.y; x.z = p.z; x.nx = (i8)clampf(n.x * 127, -127, 127); x.ny = (i8)clampf(n.y * 127, -127, 127); x.nz = (i8)clampf(n.z * 127, -127, 127); x.pad = 0; x.r = c.r; x.g = c.g; x.b = c.b; x.m = m; v->push_back(x); }
    void kind(int back, float k) { (*v)[v->size() - back].pad = (i8)clampf(k * 127, -127, 127); }   // the ground: 1 grass, 0 earth, -1 paved. A road: half lanes from its middle
    void quadK(vec3 a, vec3 b, vec3 c, vec3 d, C3 ca, C3 cb, C3 cc, C3 cd, u8 m, float ka, float kb, float kc, float kd) { vec3 n = V(0, 1, 0); vert(a, n, ca, m); vert(b, n, cb, m); vert(c, n, cc, m); vert(a, n, ca, m); vert(c, n, cc, m); vert(d, n, cd, m); kind(6, ka); kind(5, kb); kind(4, kc); kind(3, ka); kind(2, kc); kind(1, kd); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 n, C3 col, u8 m) { vert(a, n, col, m); vert(b, n, col, m); vert(c, n, col, m); }
    void triA(vec3 a, vec3 b, vec3 c, C3 col, u8 m) { tri(a, b, c, norm(cross(b - a, c - a)), col, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, C3 col, u8 m) { vec3 n = norm(cross(b - a, c - a)); tri(a, b, c, n, col, m); tri(a, c, d, n, col, m); }
    void quadN(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, C3 col, u8 m) { tri(a, b, c, n, col, m); tri(a, c, d, n, col, m); }
    void quadS(vec3 a, vec3 b, vec3 c, vec3 d, vec3 na, vec3 nb, vec3 nc, vec3 nd, C3 col, u8 m) { vert(a, na, col, m); vert(b, nb, col, m); vert(c, nc, col, m); vert(a, na, col, m); vert(c, nc, col, m); vert(d, nd, col, m); }   // smooth shaded
    // a box from y0 to y1, half sizes hx/hz, turned by yaw about its centre
    void box(float cx, float cz, float y0, float y1, float hx, float hz, float yaw, C3 col, u8 m, C3 tc, u8 tm, bool bottom = false) {
        float c = cosf(yaw), s = sinf(yaw); vec3 ax = V(c, 0, s), az = V(-s, 0, c), ctr = V(cx, 0, cz);
        vec3 p[8]; for (int i = 0; i < 8; i++) { float sx = (i & 1) ? hx : -hx, sz = (i & 2) ? hz : -hz; p[i] = ctr + ax * sx + az * sz; p[i].y = (i & 4) ? y1 : y0; }
        quadN(p[0], p[1], p[5], p[4], -az, col, m); quadN(p[3], p[2], p[6], p[7], az, col, m); quadN(p[2], p[0], p[4], p[6], -ax, col, m); quadN(p[1], p[3], p[7], p[5], ax, col, m);
        quadN(p[4], p[5], p[7], p[6], V(0, 1, 0), tc, tm); if (bottom) quadN(p[0], p[2], p[3], p[1], V(0, -1, 0), col, m);
    }
    void prism(vec3 base, float h, float r0, float r1, int sides, C3 col, u8 m, bool cap, float rot = 0) {
        for (int i = 0; i < sides; i++) {
            float a0 = rot + i * 2 * PI / sides, a1 = rot + (i + 1) * 2 * PI / sides; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 nn = norm(d0 + d1 + V(0, (r0 - r1) / tmax(h, 0.01f), 0));
            vec3 a = base + d0 * r0, b = base + d1 * r0, c = base + d1 * r1 + V(0, h, 0), d = base + d0 * r1 + V(0, h, 0);
            if (r1 > 0.001f) quadN(a, b, c, d, nn, col, m); else tri(a, b, c, nn, col, m);
            if (cap && r1 > 0.001f) tri(base + V(0, h, 0), d, c, V(0, 1, 0), col, m);
        }
    }
    // a gabled roof over a w x d footprint; the ridge runs along x when alongX
    void gable(float cx, float cz, float y0, float y1, float hx, float hz, bool alongX, C3 col, u8 m, C3 endCol, u8 endM) {
        float o = 0.5f;
        if (alongX) {
            vec3 a = V(cx - hx - o, y0, cz - hz - o), b = V(cx + hx + o, y0, cz - hz - o), c = V(cx + hx + o, y1, cz), d = V(cx - hx - o, y1, cz);
            vec3 e = V(cx - hx - o, y0, cz + hz + o), f = V(cx + hx + o, y0, cz + hz + o);
            quad(a, b, c, d, col, m); quad(f, e, d, c, col, m);
            tri(V(cx - hx, y0, cz - hz), V(cx - hx, y0, cz + hz), V(cx - hx, y1, cz), V(-1, 0, 0), endCol, endM); tri(V(cx + hx, y0, cz - hz), V(cx + hx, y0, cz + hz), V(cx + hx, y1, cz), V(1, 0, 0), endCol, endM);
        } else {
            vec3 a = V(cx - hx - o, y0, cz - hz - o), b = V(cx - hx - o, y0, cz + hz + o), c = V(cx, y1, cz + hz + o), d = V(cx, y1, cz - hz - o);
            vec3 e = V(cx + hx + o, y0, cz - hz - o), f = V(cx + hx + o, y0, cz + hz + o);
            quad(a, b, c, d, col, m); quad(f, e, d, c, col, m);
            tri(V(cx - hx, y0, cz - hz), V(cx + hx, y0, cz - hz), V(cx, y1, cz - hz), V(0, 0, -1), endCol, endM); tri(V(cx - hx, y0, cz + hz), V(cx + hx, y0, cz + hz), V(cx, y1, cz + hz), V(0, 0, 1), endCol, endM);
        }
    }
    void blob(vec3 c, float rx, float ry, float rz, C3 col, u8 m, u32& s) {   // a lumpy octahedron (a tree crown, a bush)
        vec3 p[6] = { V(rx, 0, 0), V(-rx, 0, 0), V(0, ry, 0), V(0, -ry * 0.7f, 0), V(0, 0, rz), V(0, 0, -rz) };
        for (int i = 0; i < 6; i++) p[i] = c + p[i] * (0.8f + 0.4f * rnd01(s));
        int f[8][3] = { {0,2,4},{4,2,1},{1,2,5},{5,2,0},{4,3,0},{1,3,4},{5,3,1},{0,3,5} };
        for (int i = 0; i < 8; i++) { vec3 a = p[f[i][0]], b = p[f[i][1]], d = p[f[i][2]]; vec3 n = norm((a + b + d) * (1.0f / 3) - c); tri(a, b, d, n, col, m); }
    }
};

// ------------------------------------------------------------------ chunk data
struct RSeg { float ax, az, bx, bz, ay, by, hw; u8 kind; float ta, tb, ca = 0, cb = 0;
    float sax = 0, saz = 0, sbx = 0, sbz = 0, in0 = 1e9f, in1 = 1e9f; bool e0 = false, e1 = false; };   // sax..sbz: the way across the road at each end, as it's drawn. in0, in1: metres from each end to where the whole road stops. e0, e1: it stops right here, on a junction's slope.  ta, tb: how high the ground should come up to meet it (well below a bridge). ca, cb: how much it tilts across, per metre
struct Box2 { float x0, z0, x1, z1, y1; float c = 1, s = 0, y0 = -1e9f; };   // turned about its own centre by the angle with cosine c and sine s. y0: its ground floor
struct Circ { float x, z, r; float y1 = 1e9f; };
struct Wall { float ax, az, bx, bz, y; };                                 // a crash barrier standing on a deck at height y
struct Lamp { float x, y, z; u8 kind; };   // kind 0 street light (warm), 1 neon/shop (cool)
struct Pad { float x, z, r, y; };
// the graded ground of a building plot: a rectangle (turned by c, s) of nearly level land, at height y in the middle and
// sloping by ga along the street and gb back from it, with banks round it down or up to the land as it was
struct Grade { float x, z, c, s, hx, hz, y, ga, gb;
    float at(float lx, float lz, float& out) const { float dx = lx - x, dz = lz - z, a = dx * c + dz * s, b = -dx * s + dz * c, ea = tmax(0.0f, fabsf(a) - hx), eb = tmax(0.0f, fabsf(b) - hz); out = sqrtf(ea * ea + eb * eb); return y + ga * clampf(a, -hx - 4, hx + 4) + gb * clampf(b, -hz - 4, hz + 4); } };
static const float GRADE_REACH = 26;   // no bank runs further out from its plot than this
struct MapTile { u32 col[16]; std::vector<float> roads; };   // roads: x0 z0 x1 z1 kind, chunk-local
struct ChunkData {
    int cx, cz, lod; u32 gen;
    std::vector<Vtx> verts;
    std::vector<float> hgrid; std::vector<u8> surf;   // (FINE_N+1)^2, fine level only
    std::vector<RSeg> segs; std::vector<std::vector<u16>> bucket;   // 8x8 buckets of 20 m
    std::vector<Box2> boxes; std::vector<Circ> circs; std::vector<Wall> walls; std::vector<Lamp> lamps;
    struct RampRef { float x, z, dx, dz, y, len, wid, hgt; u8 kind; }; std::vector<RampRef> ramps;
    struct Prop { float x, y, z, yaw; u8 kind; }; std::vector<Prop> props;   // knockable cones, barrels, hay bales (drawn and simulated by the game)
    // trees near the player are billboard sprites, drawn by the game facing the camera each frame
    struct Spr { float x, y, z, h, w; u8 kind, r, g, b, seed; }; std::vector<Spr> sprites;
    struct Mover { float x, y, z, yaw; u8 kind; }; std::vector<Mover> movers;   // windpump wheels, boats, buoys (MV_* in details.h), also drawn by the game
    struct GrassPt { float x, y, z; i8 gx, gz; u8 h, r, g, b, seed; }; std::vector<GrassPt> grass; u32 grassAt[401];   // one a metre, in 20x20 squares of 8 m: where each square starts. gx, gz: the slope in 64ths, h in cm
    struct FlowerPt { float x, y, z; i8 gx, gz; u8 kind, color, n, grass, seed; }; std::vector<FlowerPt> flowers;   // a clump of n; grass: how tall it is there, in cm, so they stand above it
    std::vector<vec3> vents;   // manholes that steam
    MapTile tile; bool hasWater;
};
typedef ChunkData::GrassPt GrassP;
typedef ChunkData::Mover Mover;
typedef ChunkData::Spr Sprite;
static thread_local std::vector<Sprite>* t_spr;   // set while a fine chunk is being built
enum Surf { SF_ROAD, SF_GRASS, SF_DIRT, SF_SAND, SF_SNOW, SF_ROCK, SF_CONCRETE };

// ------------------------------------------------------------------ stunt ramps beside the country roads
// (x,z) is the middle of the run-up edge, (dx,dz) the way you drive up it, y its base height. Heights are a pure
// function of the local position, so the mesh and the physics agree exactly.
typedef ChunkData::RampRef Ramp;
enum { RP_KICKER, RP_CURL, RP_TWIST_L, RP_TWIST_R, RP_TABLE, RP_COUNT };
static const char* RAMP_NAME[RP_COUNT] = { "KICKER", "CURL", "CORKSCREW", "CORKSCREW", "TABLE TOP" };
static const float RAMP_TAPER = 1.8f;
typedef ChunkData::Prop Prop;
enum { PR_CONE, PR_BARREL, PR_HAY, PR_HYDRANT, PR_BIN, PR_MAIL, PR_METER, PR_BENCH, PR_STOP, PR_HBOX, PR_FENCE, PR_RAIL, PR_SCARE, PR_SPEED, PR_SPEED2, PR_CURVE, PR_CHEVL, PR_CHEVR, PR_NEWS, PR_BAGS, PR_BLOCK, PR_COUNT };   // PR_HBOX: a house's own mailbox. PR_FENCE: a length of picket fence. PR_RAIL: of farm fence. PR_SPEED, PR_SPEED2: speed limits, in town and out of it. PR_CHEVL, PR_CHEVR: which way a bend goes. PR_BLOCK: a roadworks barrier
static float rampProfile(const Ramp& r, float s, float t) {   // height above r.y, or -1 off the ramp
    float hw = r.wid * 0.5f, at = fabsf(t); if (s < 0 || s > r.len || at > hw + RAMP_TAPER) return -1;
    float u = s / r.len, h;
    switch (r.kind) {
    case RP_KICKER: h = r.hgt * powf(u, 1.5f); break;
    case RP_CURL: h = r.hgt * powf(u, 2.2f); break;   // a steep curled lip: about one backflip at 90 km/h
    case RP_TWIST_L: case RP_TWIST_R: { float side = (r.kind == RP_TWIST_L ? -1.0f : 1.0f) * clampf(t / hw, -1, 1); h = r.hgt * powf(u, 1.7f) * (1 + 0.75f * side); break; }   // banked lip: a barrel roll
    default: h = r.hgt * smooth(0, 0.32f, u) * (1 - smooth(0.68f, 1.0f, u)); break;
    }
    if (at > hw) h *= 1 - (at - hw) / RAMP_TAPER;
    return tmax(h, 0.0f);
}
static inline void rampLocal(const Ramp& r, float lx, float lz, float& s, float& t) { float ex = lx - r.x, ez = lz - r.z; s = ex * r.dx + ez * r.dz; t = -ex * r.dz + ez * r.dx; }
static float rampTop(const std::vector<Ramp>& rs, float lx, float lz) {
    float best = -1e9f; for (const Ramp& r : rs) { float s, t; rampLocal(r, lx, lz, s, t); float h = rampProfile(r, s, t); if (h >= 0) best = tmax(best, r.y + h); } return best;
}
static void rampMesh(MB& mb, const Ramp& r) {
    float hw = r.wid * 0.5f, T = RAMP_TAPER; vec3 D = V(r.dx, 0, r.dz), S = V(-r.dz, 0, r.dx), O = V(r.x, r.y, r.z);
    auto P = [&](float s, float t) { float h = rampProfile(r, s, t); return O + D * s + S * t + V(0, tmax(h, 0.0f) + 0.02f, 0); };
    auto Q = [&](vec3 a, vec3 b, vec3 c, vec3 d, C3 col, u8 m) { vec3 n = norm(cross(b - a, c - a)); if (n.y < 0) n = -n; mb.quadN(a, b, c, d, n, col, m); };
    C3 wood = col3(0.7f, 0.53f, 0.33f), wood2 = col3(0.6f, 0.44f, 0.27f), side = col3(0.42f, 0.32f, 0.22f), haz = col3(0.95f, 0.72f, 0.08f), blk = col3(0.08f, 0.08f, 0.08f);
    int ns = r.kind == RP_TABLE ? 18 : 12; float lipS = r.kind == RP_TABLE ? -1.0f : r.len - 0.7f;
    for (int i = 0; i < ns; i++) {
        float s0 = r.len * i / ns, s1 = r.len * (i + 1) / ns; bool lip = s1 > lipS && lipS > 0;
        for (int k = 0; k < 4; k++) {   // four planks across the top
            float t0 = -hw + r.wid * k / 4, t1 = -hw + r.wid * (k + 1) / 4; C3 c = lip ? (((k + i) & 1) ? haz : blk) : ((k + i) & 1 ? wood : wood2);
            Q(P(s0, t0), P(s1, t0), P(s1, t1), P(s0, t1), c, lip ? 22 : 16);
        }
        for (int sd = -1; sd <= 1; sd += 2) { float a = hw * sd, b = (hw + T) * sd; Q(P(s0, a), P(s1, a), P(s1, b), P(s0, b), side, 16); }
    }
    if (r.kind != RP_TABLE) {   // the drop at the back, down into the ground
        for (int k = 0; k < 6; k++) { float t0 = -hw - T + (r.wid + 2 * T) * k / 6, t1 = -hw - T + (r.wid + 2 * T) * (k + 1) / 6; vec3 a = P(r.len - 0.001f, t0), b = P(r.len - 0.001f, t1);
            mb.quadN(a, b, V(b.x, r.y - 1.5f, b.z), V(a.x, r.y - 1.5f, a.z), D, side, 16); }
        for (int sd = -1; sd <= 1; sd += 2) { vec3 a = O + D * (r.len - 0.3f) + S * (sd * (hw + 0.2f)); mb.box(a.x, a.z, r.y - 1, rampProfile(r, r.len - 0.001f, sd * hw) + r.y + 0.9f, 0.12f, 0.12f, 0, blk, 22, haz, 22); }   // marker posts
    }
}

static inline float segDist(float px, float pz, const RSeg& s, float& t) {
    float dx = s.bx - s.ax, dz = s.bz - s.az, l2 = dx * dx + dz * dz; t = l2 > 1e-6f ? clampf(((px - s.ax) * dx + (pz - s.az) * dz) / l2, 0, 1) : 0;
    float qx = s.ax + dx * t - px, qz = s.az + dz * t - pz; return sqrtf(qx * qx + qz * qz);
}
// how much higher than its centre line a road is beside the point t along it, where px, pz is. The slope carries on for 8 m
// past the edge, so that at a junction the ground beside one road doesn't stand proud of the next
static inline float segTilt(float px, float pz, const RSeg& s, float t) {
    if (s.ca == 0 && s.cb == 0) return 0; float dx = s.bx - s.ax, dz = s.bz - s.az, l = tmax(sqrtf(dx * dx + dz * dz), 0.01f); return clampf((dx * (pz - s.az) - dz * (px - s.ax)) / l, -s.hw - 8, s.hw + 8) * lerpf(s.ca, s.cb, t);
}

// the road's height at a point, exactly as it's drawn: each piece is a four-cornered patch between the lines across the road at its
// two ends. False if the point isn't on the patch. in: how many metres in from the road's edges and ends it is
static bool segPatch(float px, float pz, const RSeg& s, float& t, float& y, float& in) {
    float ux = s.bx - s.ax, uz = s.bz - s.az, wx = px - s.ax, wz = pz - s.az, dx = s.sbx - s.sax, dz = s.sbz - s.saz, l2 = ux * ux + uz * uz; if (l2 < 1e-6f) return false; t = (wx * ux + wz * uz) / l2; if (t < -2 || t > 3) return false;
    /* the line across at t goes through the point where A t^2 + B t + C = 0 */
    float A = -(ux * dz - uz * dx), B = (wx * dz - wz * dx) - (ux * s.saz - uz * s.sax), C = wx * s.saz - wz * s.sax;
    for (int k = 0; k < 6; k++) { float f = (A * t + B) * t + C, g = 2 * A * t + B; if (fabsf(g) < 1e-6f) return false; float d = f / g; t -= d; if (fabsf(d) < 1e-6f) break; }
    if (!(t >= -1e-4f && t <= 1.0001f)) return false; float cx = s.sax + dx * t, cz = s.saz + dz * t, o = ((wx - ux * t) * cx + (wz - uz * t) * cz) / tmax(cx * cx + cz * cz, 0.01f); if (fabsf(o) >= s.hw) return false;
    float wide = 1 + (dx * ux + dz * uz) * o / l2; if (wide <= 0) return false;   /* on the inside of a sharp bend the patch narrows until it folds over: it counts for less and less toward there */
    float l = sqrtf(l2); y = lerpf(s.ay, s.by, t) + lerpf(s.ca, s.cb, t) * o; in = tmin(s.hw - fabsf(o), tmin(s.in0 + l * t, s.in1 + l * (1 - t))) * clampf(wide * 2 - 1, 0, 1); return true;
}
// the way across a road at each of its points
static void roadSides(const RoadLine& r, std::vector<vec3>& side) {
    size_t n = r.p.size(); side.resize(n); for (size_t i = 0; i < n; i++) { const DP &a = r.p[i ? i - 1 : r.ring ? n - 2 : 0], &b = r.p[i + 1 < n ? i + 1 : r.ring ? 1 : n - 1]; vec3 d = norm(V((float)(b.x - a.x), 0, (float)(b.z - a.z))); side[i] = V(-d.z, 0, d.x); }
}

static vec3 groundColor(double x, double z, const Bio& b, float h, float base, float roadD, int* surf) {
    vec3 grass = mix(V(0.29f, 0.45f, 0.15f), V(0.55f, 0.52f, 0.27f), smooth(0.47f, 0.6f, b.temp));
    vec3 c = grass; int sf = SF_GRASS;
    c = mix(c, V(0.17f, 0.29f, 0.09f), b.forest);
    if (b.farm > 0.4f) {
        double wx = x, wz = z; x += (vnoise(wx / 340.0, wz / 340.0, g_seed + 62) - 0.5) * 120; z += (vnoise(wx / 340.0, wz / 340.0, g_seed + 63) - 0.5) * 120;   // hedges wander: the field grid is bent by noise
        int fi = (int)floor(x / 72.0), fj = (int)floor(z / 48.0); u32 hh = hash2(fi, fj, g_seed + 60); vec3 crops[6] = { V(0.8f, 0.68f, 0.32f), V(0.34f, 0.55f, 0.16f), V(0.42f, 0.31f, 0.2f), V(0.68f, 0.62f, 0.3f), V(0.46f, 0.6f, 0.2f), V(0.55f, 0.42f, 0.25f) };
        vec3 crop = crops[hh % 6]; float edge = (float)tmin(tmin(fmod(fabs(x), 72.0), 72 - fmod(fabs(x), 72.0)), tmin(fmod(fabs(z), 48.0), 48 - fmod(fabs(z), 48.0)));
        if (edge > 2.5f) c = mix(c, crop, smooth(0.4f, 0.6f, b.farm)); if ((hh % 6) == 2) sf = SF_DIRT;
        x = wx; z = wz;
    }
    if (b.desert > 0.01f) { vec3 sand = V(0.84f, 0.65f, 0.43f); vec3 red = V(0.7f, 0.39f, 0.25f); vec3 d = mix(sand, red, smooth(6, 18, h - base)); c = mix(c, d, smooth(0.2f, 0.6f, b.desert)); if (b.desert > 0.5f) sf = SF_SAND; }
    float alp = smooth(base + 60, base + 160, h) * b.mount; c = mix(c, V(0.44f, 0.42f, 0.39f), alp * 0.85f); if (alp > 0.5f) sf = SF_ROCK;
    float snowLo = SNOWLINE - 15 + vnoise(x / 60.0, z / 60.0, g_seed + 61) * 40, snow = smooth(snowLo, tmax(SNOWLINE + 15.0f, snowLo + 8), h);   /* the top must stay above the bottom, or it snows on the lowlands */
    if (snow > 0.01f) { c = mix(c, V(0.93f, 0.95f, 0.98f), snow); if (snow > 0.5f) sf = SF_SNOW; }
    if (h < 3.5f && base < 12 && b.desert < 0.5f) { c = mix(c, V(0.86f, 0.79f, 0.6f), smooth(3.5f, 1.5f, h)); if (h < 2.5f) sf = SF_SAND; }
    if (h < 0) c = mix(c, V(0.45f, 0.42f, 0.33f), smooth(0, -3, h));
    float uw = urbanW(b);
    if (uw > 0.01f) {
        // town blocks are bright play-mat lawns between the roads
        vec3 u = mix(V(0.1f, 0.3f, 0.2f), V(0.14f, 0.36f, 0.22f), vnoise(x / 30.0, z / 30.0, g_seed + 71));   // deep green lawns
        // and the busy districts are paved, each in its own shade
        Zone zn = townZone(x, z, b); float gr = 0.9f + 0.2f * vnoise(x / 18.0, z / 18.0, g_seed + 72);
        if (zn == Z_DOWNTOWN) { u = V(0.33f, 0.33f, 0.34f) * gr; sf = SF_CONCRETE; } else if (zn == Z_SHOPS) { u = V(0.42f, 0.38f, 0.33f) * gr; sf = SF_CONCRETE; } else if (zn == Z_WORKS) { u = V(0.31f, 0.28f, 0.24f) * gr; sf = SF_DIRT; }
        else if (zn == Z_FLATS) u = mix(u, V(0.33f, 0.34f, 0.27f), 0.45f);
        c = mix(c, u, uw);
    }
    if (roadD < 7) { c = mix(c, V(0.45f, 0.4f, 0.33f), smooth(7, 2, roadD) * 0.5f); }
    if (surf) *surf = sf; return c;
}

// ------------------------------------------------------------------ props
static C3 jitterC(vec3 c, u32& s, float k) { float f = 1 + (rnd01(s) - 0.5f) * k; return colv(c * f); }
#include "trees.h"
static void cactus(MB& mb, float x, float y, float z, u32& s, std::vector<Circ>* cc) {
    C3 g = jitterC(V(0.3f, 0.48f, 0.22f), s, 0.2f); float h = 3 + rnd01(s) * 3;
    mb.prism(V(x, y - 0.2f, z), h, 0.35f, 0.3f, 6, g, 15, true);
    for (int k = 0; k < 2; k++) { if (rnd01(s) < 0.3f) continue; float side = k ? 1.0f : -1.0f, ay = y + 1 + rnd01(s) * (h - 2); float ex = x + side * 0.9f;
        mb.box(x + side * 0.5f, z, ay, ay + 0.45f, 0.5f, 0.2f, 0, g, 15, g, 15); mb.prism(V(ex, ay, z), 1.2f + rnd01(s), 0.22f, 0.2f, 5, g, 15, true); }
    if (cc) { Circ c = { x, z, 0.4f }; cc->push_back(c); }
}
static void rock(MB& mb, float x, float y, float z, float sc, vec3 tint, u32& s, std::vector<Circ>* cc) {
    C3 c = jitterC(tint, s, 0.25f); mb.blob(V(x, y + sc * 0.3f, z), sc * 1.3f, sc, sc * 1.1f, c, 17, s);
    if (cc && sc > 0.8f) { Circ k = { x, z, sc * 1.0f }; cc->push_back(k); }
}
static void streetLamp(MB& mb, float x, float y, float z, float dirx, float dirz, std::vector<Circ>* cc, std::vector<Lamp>* lamps) {
    C3 pole = col3(0.3f, 0.31f, 0.33f);
    mb.prism(V(x, y, z), 7.5f, 0.12f, 0.09f, 5, pole, 12, false);
    vec3 a = V(x, y + 7.4f, z), b = V(x + dirx * 1.8f, y + 7.6f, z + dirz * 1.8f);
    mb.box((a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f, y + 7.38f, y + 7.5f, fabsf(dirx) * 0.9f + 0.06f, fabsf(dirz) * 0.9f + 0.06f, 0, pole, 12, pole, 12);
    mb.box(b.x, b.z, y + 7.2f, y + 7.38f, 0.35f, 0.35f, 0, col3(1.0f, 0.82f, 0.55f), 18, pole, 12);
    if (cc) { Circ c = { x, z, 0.2f }; cc->push_back(c); }
    if (lamps) { Lamp l = { b.x, y + 7.0f, b.z, 0 }; lamps->push_back(l); }
}
static const vec3 FACADES[] = { {0.72f,0.7f,0.66f}, {0.62f,0.6f,0.58f}, {0.78f,0.74f,0.66f}, {0.5f,0.52f,0.55f}, {0.68f,0.62f,0.55f}, {0.82f,0.8f,0.76f} };
static const vec3 GLASS[] = { {0.35f,0.5f,0.62f}, {0.3f,0.55f,0.5f}, {0.55f,0.45f,0.32f}, {0.4f,0.42f,0.48f} };
static const vec3 BRICK[] = { {0.58f,0.3f,0.22f}, {0.66f,0.42f,0.3f}, {0.5f,0.36f,0.3f}, {0.72f,0.6f,0.45f} };
static const vec3 HOUSE[] = { {0.92f,0.9f,0.82f}, {0.78f,0.84f,0.9f}, {0.95f,0.85f,0.65f}, {0.75f,0.85f,0.72f}, {0.88f,0.72f,0.66f}, {0.8f,0.78f,0.74f}, {0.98f,0.95f,0.92f}, {0.65f,0.72f,0.8f} };
static const vec3 ROOFS[] = { {0.35f,0.22f,0.18f}, {0.25f,0.25f,0.28f}, {0.45f,0.3f,0.22f}, {0.3f,0.35f,0.4f}, {0.5f,0.25f,0.2f} };
static void tower(MB& mb, float cx, float cz, float y, float hx, float hz, float h, u32& s, std::vector<Box2>* bx, std::vector<Lamp>* lamps, bool low, int walls = 0, float signP = 0.55f) {
    int kind = walls ? walls : h > 45 ? (rnd01(s) < 0.55f ? 7 : 6) : (h < 22 && rnd01(s) < 0.6f ? 21 : 6);
    vec3 base = kind == 7 ? GLASS[rnd32(s) % 4] : kind == 21 ? BRICK[rnd32(s) % 4] : FACADES[rnd32(s) % 6]; C3 col = jitterC(base, s, 0.12f), roof = col3(0.2f, 0.2f, 0.21f);
    mb.box(cx, cz, y - 2, y + h, hx, hz, 0, col, (u8)kind, roof, 5);
    if (bx) { Box2 b = { cx - hx, cz - hz, cx + hx, cz + hz, y + h }; bx->push_back(b); }
    if (low) return;
    float top = y + h;
    if (h > 50 && rnd01(s) < 0.6f) {   // a setback tier and a spire
        float h2 = h * (0.15f + rnd01(s) * 0.3f), sx = hx * (0.55f + rnd01(s) * 0.25f), sz = hz * (0.55f + rnd01(s) * 0.25f);
        mb.box(cx, cz, top, top + h2, sx, sz, 0, col, (u8)kind, roof, 5); top += h2;
        if (rnd01(s) < 0.6f) { mb.prism(V(cx, top, cz), 8 + rnd01(s) * 18, 0.4f, 0.05f, 4, col3(0.6f, 0.6f, 0.62f), 12, false); mb.box(cx, cz, top + 6, top + 6.6f, 0.4f, 0.4f, 0, col3(1, 0.1f, 0.05f), 14, col3(1, 0.1f, 0.05f), 14); }
    } else {
        mb.box(cx, cz, top, top + 1.1f, hx, hz, 0, col3(0.55f, 0.55f, 0.55f), 5, roof, 5);   // parapet
        for (int k = 0; k < 2; k++) { float ax = cx + (rnd01(s) - 0.5f) * hx, az = cz + (rnd01(s) - 0.5f) * hz; mb.box(ax, az, top, top + 1.8f + rnd01(s) * 2, 1.2f + rnd01(s) * 1.5f, 1 + rnd01(s), 0, col3(0.62f, 0.63f, 0.64f), 12, col3(0.5f, 0.5f, 0.52f), 12); }
    }
    // stone bands at the top and over the ground floor of the brick ones, and a front door with a canopy
    C3 stone = col3(0.5f, 0.47f, 0.42f); if (kind == 21) { mb.box(cx, cz, top - 0.55f, top - 0.05f, hx + 0.22f, hz + 0.22f, 0, stone, 5, stone, 5, true); mb.box(cx, cz, top - 0.8f, top - 0.55f, hx + 0.1f, hz + 0.1f, 0, stone, 5, stone, 5, true); if (h > 7) mb.box(cx, cz, y + 3.62f, y + 3.84f, hx + 0.09f, hz + 0.09f, 0, stone, 5, stone, 5, true); }
    { float dz = cz - hz; mb.box(cx, dz - 0.03f, y - 0.3f, y + 2.62f, 1.12f, 0.05f, 0, stone, 5, stone, 5); for (int k = -1; k <= 1; k += 2) { mb.quadN(V(cx + k * 0.5f - 0.44f, y, dz - 0.095f), V(cx + k * 0.5f + 0.44f, y, dz - 0.095f), V(cx + k * 0.5f + 0.44f, y + 2.4f, dz - 0.095f), V(cx + k * 0.5f - 0.44f, y + 2.4f, dz - 0.095f), V(0, 0, -1), col3(0.12f, 0.16f, 0.17f), 11); mb.box(cx + k * 0.12f, dz - 0.12f, y + 0.8f, y + 1.35f, 0.02f, 0.02f, 0, col3(0.6f, 0.5f, 0.28f), 12, col3(0.6f, 0.5f, 0.28f), 12); } }
    // a lit shop sign at street level on one face
    if (rnd01(s) < signP) { static const vec3 NE[] = { {1,0.2f,0.5f}, {0.2f,0.9f,1}, {1,0.6f,0.1f}, {0.5f,1,0.3f}, {0.9f,0.3f,1} }; C3 nc = colv(NE[rnd32(s) % 5]); int f = signP > 0.9f ? 0 : rnd32(s) % 4; float w = tmin(3 + rnd01(s) * 4, (f < 2 ? hx : hz) - 0.5f);
        float sx = f < 2 ? cx : cx + (f == 2 ? -hx - 0.15f : hx + 0.15f), sz = f >= 2 ? cz : cz + (f == 0 ? -hz - 0.15f : hz + 0.15f);
        mb.box(sx, sz, y + 4.2f, y + 5.4f, f < 2 ? w : 0.1f, f < 2 ? 0.1f : w, 0, nc, 20, nc, 20);
        if (lamps) { Lamp l = { sx, y + 4.8f, sz, 1 }; lamps->push_back(l); } }
}
static void house(MB& mb, float cx, float cz, float y, float hx, float hz, int face, u32& s, std::vector<Box2>* bx, bool low) {
    // face: which side looks at the street, 0 -z, 1 +z, 2 -x, 3 +x
    C3 wall = jitterC(HOUSE[rnd32(s) % 8], s, 0.08f), roof = jitterC(ROOFS[rnd32(s) % 5], s, 0.15f);
    float h = rnd01(s) < 0.4f ? 6.0f : 3.2f, rh = 2.2f + rnd01(s);
    mb.box(cx, cz, y - 2, y + h, hx, hz, 0, wall, 8, wall, 8);
    bool alongX = hx > hz; mb.gable(cx, cz, y + h, y + h + rh, hx, hz, alongX, roof, 9, wall, 8);
    if (bx) { Box2 b = { cx - hx, cz - hz, cx + hx, cz + hz, y + h + rh }; bx->push_back(b); }
    if (low) return;
    // door and windows on the street side, windows on the others
    vec3 fn = face == 0 ? V(0, 0, -1) : face == 1 ? V(0, 0, 1) : face == 2 ? V(-1, 0, 0) : V(1, 0, 0); vec3 ax = V(fabsf(fn.z), 0, fabsf(fn.x));
    float half = (face < 2) ? hx : hz, dep = (face < 2) ? hz : hx; vec3 fc = V(cx, y, cz) + fn * (dep + 0.03f);
    auto win = [&](vec3 c, float w, float hh, C3 col, u8 m) { mb.quadN(c - ax * w + V(0, -hh, 0), c + ax * w + V(0, -hh, 0), c + ax * w + V(0, hh, 0), c - ax * w + V(0, hh, 0), fn, col, m); };
    win(fc + V(0, 1.1f, 0), 0.55f, 1.1f, col3(0.35f, 0.22f, 0.15f), 16);
    for (int k = -1; k <= 1; k += 2) { win(fc + ax * (half * 0.55f * k) + V(0, 1.6f, 0), 0.75f, 0.6f, col3(0.1f, 0.1f, 0.1f), 23); if (h > 5) win(fc + ax * (half * 0.55f * k) + V(0, 4.6f, 0), 0.75f, 0.6f, col3(0.1f, 0.1f, 0.1f), 23); }
    if (rnd01(s) < 0.5f) { mb.box(cx + hx * 0.5f, cz + hz * 0.3f, y + h, y + h + rh + 1.2f, 0.4f, 0.4f, 0, col3(0.5f, 0.32f, 0.26f), 21, col3(0.3f, 0.3f, 0.3f), 5); mb.box(cx + hx * 0.5f, cz + hz * 0.3f, y + h + rh + 1.2f, y + h + rh + 1.32f, 0.5f, 0.5f, 0, col3(0.45f, 0.43f, 0.4f), 5, col3(0.45f, 0.43f, 0.4f), 5, true); for (int k = -1; k <= 1; k += 2) mb.prism(V(cx + hx * 0.5f + 0.18f * k, y + h + rh + 1.32f, cz + hz * 0.3f), 0.35f, 0.12f, 0.1f, 7, col3(0.42f, 0.22f, 0.15f), 13, false); }
    // ---- the joinery: frames, sills and shutters, a porch or a step light, gutters and downpipes, windows round the other sides
    C3 trim = jitterC(V(0.62f, 0.6f, 0.56f), s, 0.1f), dark = col3(0.1f, 0.1f, 0.1f); static const vec3 SHUT[5] = { { 0.12f, 0.2f, 0.16f }, { 0.13f, 0.18f, 0.28f }, { 0.36f, 0.1f, 0.08f }, { 0.12f, 0.12f, 0.13f }, { 0.33f, 0.24f, 0.15f } }; C3 shut = colv(SHUT[rnd32(s) % 5]); bool shutters = rnd01(s) < 0.6f; float rl = rnd01(s), rs2 = rnd01(s);
    auto slab = [&](vec3 o, vec3 u, vec3 n, float w, float y0, float y1, float d, C3 c, u8 m) { /* a flat board on a wall: o on the wall, u along it, n out of it */ vec3 a = o - u * w + V(0, y0, 0), b = o + u * w + V(0, y0, 0), c1 = o + u * w + V(0, y1, 0), d1 = o - u * w + V(0, y1, 0), k = n * d; mb.quadN(a + k, b + k, c1 + k, d1 + k, n, c, m); mb.quadN(d1, c1, c1 + k, d1 + k, V(0, 1, 0), c, m); mb.quadN(a, b, b + k, a + k, V(0, -1, 0), c, m); mb.quadN(a, d1, d1 + k, a + k, -u, c, m); mb.quadN(b, c1, c1 + k, b + k, u, c, m); };
    auto frame = [&](vec3 o, vec3 u, vec3 n, float yc, float w, float hh, bool sh) { slab(o, u, n, w + 0.1f, yc + hh, yc + hh + 0.12f, 0.08f, trim, 13); slab(o, u, n, w + 0.16f, yc - hh - 0.1f, yc - hh, 0.14f, trim, 13); for (int k = -1; k <= 1; k += 2) slab(o + u * ((w + 0.05f) * k), u, n, 0.05f, yc - hh, yc + hh, 0.07f, trim, 13); slab(o, u, n, 0.02f, yc - hh, yc + hh, 0.045f, trim, 13); slab(o, u, n, w, yc - 0.02f, yc + 0.02f, 0.045f, trim, 13);
        if (sh) for (int k = -1; k <= 1; k += 2) slab(o + u * ((w + 0.34f) * k), u, n, 0.21f, yc - hh - 0.04f, yc + hh + 0.06f, 0.06f, shut, 8); };
    for (int fl = 0; fl < (h > 5 ? 2 : 1); fl++) for (int k = -1; k <= 1; k += 2) frame(fc + ax * (half * 0.55f * k), ax, fn, fl ? 4.6f : 1.6f, 0.75f, 0.6f, shutters);
    slab(fc, ax, fn, 0.68f, 2.2f, 2.34f, 0.1f, trim, 13); for (int k = -1; k <= 1; k += 2) slab(fc + ax * (0.61f * k), ax, fn, 0.06f, 0.03f, 2.2f, 0.075f, trim, 13); slab(fc + ax * 0.4f, ax, fn, 0.035f, 0.98f, 1.05f, 0.09f, col3(0.6f, 0.5f, 0.25f), 12); slab(fc, ax, fn, 0.3f, 1.45f, 1.9f, 0.015f, col3(0.25f, 0.3f, 0.32f), 11);
    slab(fc + ax * 0.92f, ax, fn, 0.07f, 1.85f, 2.08f, 0.14f, col3(1.0f, 0.78f, 0.45f), 18);
    if (rl < 0.55f) { /* a porch: two posts and a little pitched roof */ float w = 1.25f, d = 1.5f; for (int k = -1; k <= 1; k += 2) { vec3 p = fc + ax * (w * k) + fn * (d - 0.1f); mb.box(p.x, p.z, y - 1.6f, y + 2.5f, 0.07f, 0.07f, 0, trim, 13, trim, 13); }
        vec3 e = V(0, 2.5f, 0), a = fc + e - ax * (w + 0.2f), b = fc + e + ax * (w + 0.2f), o = fn * (d + 0.1f), top = fc + V(0, 3.12f, 0); if (h < 5) top.y = y + 3.05f; slab(fc, ax, fn, w + 0.2f, 2.42f, 2.5f, d + 0.1f, trim, 13); mb.quad(a, top, top + o, a + o, roof, 9); mb.quad(b + o, top + o, top, b, roof, 9); mb.tri(a + o, b + o, top + o, fn, trim, 8); }
    // the sides without the front door
    for (int q = 0; q < 3; q++) { vec3 n = q == 0 ? ax : q == 1 ? -ax : -fn, u = q < 2 ? V(fabsf(fn.x), 0, fabsf(fn.z)) : ax; float dist = q < 2 ? half : dep, wide = q < 2 ? dep : half; vec3 o = V(cx, y, cz) + n * (dist + 0.03f); for (int fl = 0; fl < (h > 5 ? 2 : 1); fl++) for (int k = -1; k <= 1; k += 2) { if (((int)(rs2 * 64) >> (q * 2 + (k > 0)) & 1) && fl == 0) continue; float yc = fl ? 4.6f : 1.7f; vec3 c = o + u * (wide * 0.45f * k) + V(0, yc, 0); mb.quadN(c - u * 0.55f - V(0, 0.5f, 0), c + u * 0.55f - V(0, 0.5f, 0), c + u * 0.55f + V(0, 0.5f, 0), c - u * 0.55f + V(0, 0.5f, 0), n, dark, 23); frame(o + u * (wide * 0.45f * k), u, n, yc, 0.55f, 0.5f, false); } }
    // gutters along the eaves, and a pipe down one corner of each
    for (int k = -1; k <= 1; k += 2) { float o = (alongX ? hz : hx) + 0.52f, l = (alongX ? hx : hz) + 0.5f; if (alongX) mb.box(cx, cz + o * k, y + h - 0.1f, y + h + 0.03f, l, 0.07f, 0, trim, 13, dark, 13, true); else mb.box(cx + o * k, cz, y + h - 0.1f, y + h + 0.03f, 0.07f, l, 0, trim, 13, dark, 13, true);
        vec3 p = alongX ? V(cx + (hx - 0.12f) * k, 0, cz + (hz + 0.07f) * k) : V(cx + (hx + 0.07f) * k, 0, cz + (hz - 0.12f) * k); mb.box(p.x, p.z, y - 0.6f, y + h - 0.05f, 0.045f, 0.045f, 0, trim, 13, trim, 13); }
    if (rs2 > 0.55f) { /* a TV aerial on the ridge */ float ty = y + h + rh, tx = cx - hx * 0.35f; mb.box(tx, cz, ty - 0.4f, ty + 1.6f, 0.02f, 0.02f, 0, dark, 12, dark, 12); mb.box(tx, cz, ty + 1.45f, ty + 1.48f, 0.02f, 0.6f, 0, dark, 12, dark, 12, true); for (int k = -2; k <= 2; k++) mb.box(tx, cz + k * 0.25f, ty + 1.48f, ty + 1.5f, 0.42f - 0.05f * k, 0.014f, 0, dark, 12, dark, 12, true); }
}
static void garageBuilding(MB& mb, float cx, float cz, float y, std::vector<Box2>* bx, std::vector<Lamp>* lamps) {
    // a tuning shop: a big shed with a lit roller door facing the pad, and a sign on a pole
    C3 wall = col3(0.25f, 0.27f, 0.3f), trim = col3(1.0f, 0.4f, 0.1f);
    mb.box(cx, cz, y - 1, y + 7, 9, 7, 0, wall, 5, col3(0.2f, 0.2f, 0.22f), 5);
    mb.box(cx, cz, y + 6.5f, y + 7.4f, 9.2f, 7.2f, 0, trim, 14, trim, 14);
    mb.quadN(V(cx - 5, y, cz - 7.05f), V(cx + 5, y, cz - 7.05f), V(cx + 5, y + 5, cz - 7.05f), V(cx - 5, y + 5, cz - 7.05f), V(0, 0, -1), col3(0.9f, 0.85f, 0.7f), 18);
    mb.quadN(V(cx - 7.05f, y, cz - 4), V(cx - 7.05f, y, cz + 4), V(cx - 7.05f, y + 5, cz + 4), V(cx - 7.05f, y + 5, cz - 4), V(-1, 0, 0), col3(0.9f, 0.85f, 0.7f), 18);
    mb.prism(V(cx - 12, y, cz - 10), 9, 0.2f, 0.2f, 5, col3(0.4f, 0.4f, 0.42f), 12, false);
    mb.box(cx - 12, cz - 10, y + 9, y + 11.5f, 3.2f, 0.3f, 0, trim, 20, trim, 20);
    if (bx) { Box2 b = { cx - 9, cz - 7, cx + 9, cz + 7, y + 7, 1, 0, y }; bx->push_back(b); }
    if (lamps) { Lamp l = { cx, y + 4, cz - 9, 1 }; lamps->push_back(l); Lamp l2 = { cx - 12, y + 10, cz - 10, 1 }; lamps->push_back(l2); }
}
// a works: a big shed with a pitched or flat roof, loading doors on the street side (-z), and maybe a chimney or silos
static void warehouse(MB& mb, float cx, float cz, float y, float hx, float hz, u32& s, std::vector<Box2>* bx, bool low) {
    static const vec3 SHED[5] = { {0.42f,0.44f,0.46f}, {0.5f,0.36f,0.27f}, {0.35f,0.42f,0.45f}, {0.55f,0.52f,0.44f}, {0.4f,0.28f,0.24f} };
    C3 wall = jitterC(SHED[rnd32(s) % 5], s, 0.12f), roof = col3(0.27f, 0.27f, 0.28f); float h = 6 + rnd01(s) * 6; bool pitched = rnd01(s) < 0.6f; float rh = pitched ? 2.5f + rnd01(s) * 2 : 0.8f;
    mb.box(cx, cz, y - 3, y + h, hx, hz, 0, wall, 8, roof, 5);
    if (pitched) mb.gable(cx, cz, y + h, y + h + rh, hx, hz, hx > hz, roof, 9, wall, 8); else mb.box(cx, cz, y + h, y + h + rh, hx, hz, 0, roof, 5, roof, 5);
    if (bx) { Box2 b = { cx - hx, cz - hz, cx + hx, cz + hz, y + h + rh }; bx->push_back(b); }
    if (rnd01(s) < 0.45f) { float px = cx + hx * 0.6f, pz = cz + hz * 0.55f, ch = 20 + rnd01(s) * 14; mb.prism(V(px, y + h - 1, pz), ch - h, 1.5f, 1.0f, low ? 5 : 9, col3(0.5f, 0.3f, 0.24f), 21, true); mb.box(px, pz, y + ch - 1, y + ch - 0.4f, 1.1f, 1.1f, 0, col3(1, 0.1f, 0.05f), 14, col3(1, 0.1f, 0.05f), 14); }
    if (low) return;
    int nd = tmax(1, (int)(hx / 6)); for (int k = 0; k < nd; k++) { float dx = cx + (k + 0.5f) * 2 * hx / nd - hx; mb.quadN(V(dx - 1.9f, y, cz - hz - 0.04f), V(dx + 1.9f, y, cz - hz - 0.04f), V(dx + 1.9f, y + 3.8f, cz - hz - 0.04f), V(dx - 1.9f, y + 3.8f, cz - hz - 0.04f), V(0, 0, -1), col3(0.62f, 0.6f, 0.54f), 5); }
}
static void vistaSign(MB& mb, float x, float y, float z) {
    mb.prism(V(x - 1.2f, y, z), 2.5f, 0.1f, 0.1f, 4, col3(0.4f, 0.3f, 0.2f), 16, false); mb.prism(V(x + 1.2f, y, z), 2.5f, 0.1f, 0.1f, 4, col3(0.4f, 0.3f, 0.2f), 16, false);
    mb.box(x, z, y + 1.6f, y + 2.6f, 1.5f, 0.08f, 0, col3(0.2f, 0.4f, 0.25f), 22, col3(0.3f, 0.3f, 0.3f), 16);
    mb.box(x, z + 3, y - 0.5f, y + 0.5f, 1.6f, 0.5f, 0, col3(0.45f, 0.33f, 0.22f), 16, col3(0.45f, 0.33f, 0.22f), 16);
}

#include "details.h"

// ------------------------------------------------------------------ building one chunk
static void buildChunk(ChunkData& cd) {
    syncRoads(); t_cx = cd.cx; t_cz = cd.cz;
    const int cx = cd.cx, cz = cd.cz; const bool fine = cd.lod == 0; const double ox = cx * (double)CHUNK, oz = cz * (double)CHUNK;
    cd.sprites.clear(); cd.grass.clear(); cd.flowers.clear(); t_spr = fine ? &cd.sprites : 0;
    const float M = 90, step0 = (float)CHUNK / COARSE_N;  // how far a road can reach to cut the terrain; and the widest grid cell
    std::vector<RoadLine> lines; gatherRoads(ox - M, oz - M, ox + CHUNK + M, oz + CHUNK + M, lines);
    // segments (chunk-local), with base heights
    std::vector<RSeg> segs; std::vector<const RoadLine*> segOf;
    // the ground comes up to a motorway while it's low (an embankment) and drops away to its own level once it's a bridge
    auto groundFor = [](const RoadLine& r, const DP& p) { if (!isRaised(r.kind)) return p.y; float g = roadY(p.x, p.z), up = p.y - g; return g + up * smooth(4.5f, 2.2f, up); };
    std::vector<vec3> across; std::vector<float> along;
    for (const RoadLine& r : lines) { roadSides(r, across); size_t np = r.p.size(); along.assign(np, 0.0f); for (size_t i = 1; i < np; i++) along[i] = along[i - 1] + (float)dist2d(r.p[i], r.p[i - 1]); for (size_t i = r.ghost ? 1 : 0; i + 1 < np - (r.ghost ? 1 : 0); i++) {
        RSeg s; s.sax = across[i].x; s.saz = across[i].z; s.sbx = across[i + 1].x; s.sbz = across[i + 1].z; if (!r.ghost && !r.ring) { s.in0 = along[i]; s.in1 = along[np - 1] - along[i + 1]; s.e0 = i == 0 && !r.tilt.empty(); s.e1 = i + 2 == np && !r.tilt.empty(); } s.ax = (float)(r.p[i].x - ox); s.az = (float)(r.p[i].z - oz); s.bx = (float)(r.p[i + 1].x - ox); s.bz = (float)(r.p[i + 1].z - oz);
        if (tmax(s.ax, s.bx) < -M || tmin(s.ax, s.bx) > CHUNK + M || tmax(s.az, s.bz) < -M || tmin(s.az, s.bz) > CHUNK + M) continue;
        s.ay = r.p[i].y; s.by = r.p[i + 1].y; s.ta = groundFor(r, r.p[i]); s.tb = groundFor(r, r.p[i + 1]); s.hw = r.hw; s.kind = (u8)r.kind; if (!r.tilt.empty()) { s.ca = r.tilt[i]; s.cb = r.tilt[i + 1]; } segs.push_back(s); segOf.push_back(&r);
    } }
    // the islands in the middle of roundabouts and turning circles. ir: the island's radius
    struct Isle { float x, z, R, ir; Corner c; float y(float lx, float lz) const { double wx = c.p.x + (lx - x), wz = c.p.z + (lz - z); return planeY(c, wx, wz); } }; std::vector<Isle> isles;
    for (const RoadLine& r : lines) if (r.ring) { Isle k; k.c = cornerOf(r.at); k.x = (float)(k.c.p.x - ox); k.z = (float)(k.c.p.z - oz); k.R = k.c.R; k.ir = k.R - r.hw - 0.3f; isles.push_back(k); }
    // pads: flat ground around the points of interest that sit beside the road
    std::vector<Pad> pads; std::vector<Poi> pois;
    for (int ci = (int)floor(ox / CELL) - 1; ci <= (int)floor((ox + CHUNK) / CELL) + 1; ci++) for (int cj = (int)floor(oz / CELL) - 1; cj <= (int)floor((oz + CHUNK) / CELL) + 1; cj++) {
        Poi p; if (!poiAt(ci, cj, p)) continue; pois.push_back(p);
        if (p.type == POI_GARAGE || p.type == POI_VISTA) { Pad d = { (float)(p.x - ox), (float)(p.z - oz), p.type == POI_GARAGE ? 34.0f : 14.0f, p.y }; pads.push_back(d); }
    }
    // ---- the lots around here, from every superblock that reaches into this chunk
    std::vector<Face*> faces; piecesIn(ox - 100, oz - 100, ox + CHUNK + 100, oz + CHUNK + 100, &faces, 0); std::vector<const Lot*> lots; std::vector<Grade> grades;
    for (Face* f : faces) { makeLots(*f); for (const Lot& l : f->lots) { float lx = (float)(l.c.x - ox), lz = (float)(l.c.z - oz), r = len2d(l.hx, l.hz) + GRADE_REACH + step0; if (lx < -r || lz < -r || lx > CHUNK + r || lz > CHUNK + r) continue;
        bool ok = true; for (const Pad& p : pads) if (len2d(lx - p.x, lz - p.z) < p.r + len2d(l.hx, l.hz) * 0.8f) ok = false; if (!ok) continue; lots.push_back(&l);
        // graded to meet its street along the front, and only a little uphill or down from there back. Where the buildings stand
        // wall to wall the plots climb with the street; where there's room between them each is its own terrace
        double ax = cos(l.yaw), az = sin(l.yaw); auto Y = [&](double a, double b) { return roadY(l.c.x + ax * a - az * b, l.c.z + az * a + ax * b); };
        float yl = Y(-l.hx, -l.hz), yr = Y(l.hx, -l.hz), yb = Y(0, l.hz), yf = (yl + yr) * 0.5f, k = l.kind == LT_TOWER || l.kind == LT_SHOP ? 1.0f : l.kind == LT_FLATS ? 0.45f : 0.35f;
        Grade g = { lx, lz, (float)ax, (float)az, l.hx, l.hz, 0, (yr - yl) / (2 * l.hx) * k, (yb - yf) / (2 * l.hz) * 0.3f }; g.y = yf + g.gb * l.hz; grades.push_back(g); } }
    for (const Poi& p : pois) if (p.type == POI_GARAGE) { Grade g = { (float)(p.x - ox) + 12, (float)(p.z - oz) + 14, 1, 0, 9, 7, p.y, 0, 0 }; grades.push_back(g); }   // and the garages, where a road runs close by
    // the finished ground height: the raw land, cut and filled to the nearest road, then to the building plots and any pad (but a road always wins).
    // It stays level for 5.7 m beside a road, the diagonal of a grid cell, so a cell going up a bank never cuts across the pavement
    auto shapeLand = [&](float lx, float lz, float raw, float& roadD) { float best = 1e9f, ry = 0;
        for (const RSeg& s : segs) { if (lx < tmin(s.ax, s.bx) - M || lx > tmax(s.ax, s.bx) + M || lz < tmin(s.az, s.bz) - M || lz > tmax(s.az, s.bz) + M) continue; float t, d = segDist(lx, lz, s, t) - s.hw; if (d < best) { best = d; ry = lerpf(s.ta, s.tb, t) + segTilt(lx, lz, s, t);
                if ((s.e0 && t <= 0) || (s.e1 && t >= 1)) { float dx = s.bx - s.ax, dz = s.bz - s.az, l2 = tmax(dx * dx + dz * dz, 0.01f), l = sqrtf(l2), u = ((lx - s.ax) * dx + (lz - s.az) * dz) / l2, past = (u < 0 ? u : u - 1) * l; ry += (s.tb - s.ta) / l * clampf(past, -8, 8); } } }   /* past the end of a road the junction's slope carries on */
        float h = raw; if (best < M) { float w = 5 + tmin(fabsf(raw - ry), 75.0f) * 1.1f; h = lerpf(ry, raw, smooth(5.7f, 5.7f + w, best)) - 0.15f * smooth(-0.3f, -1.4f, best); }   // a touch low under the tarmac so it never pokes through
        if (best > 0.5f && !grades.empty()) { float sw = 0, sy = 0, top = 0;   // between two plots the land runs evenly from one to the other
            for (const Grade& g : grades) { float r = g.hx + g.hz + GRADE_REACH; if (fabsf(lx - g.x) > r || fabsf(lz - g.z) > r) continue; float out, y = g.at(lx, lz, out); if (out > GRADE_REACH) continue;
                float w = 1 - smooth(4, tmin(8 + fabsf(y - h) * 2.2f, GRADE_REACH), out); if (w <= 0) continue; float v = w / ((0.2f + out) * (0.2f + out)); sw += v; sy += v * y; top = tmax(top, w); }
            if (sw > 0) h = lerpf(h, sy / sw, top * smooth(0.5f, 5.7f, best)); }
        for (const Pad& p : pads) { float d = len2d(lx - p.x, lz - p.z) - p.r; if (d < 14) h = lerpf(h, p.y, (1 - smooth(0, 14, d)) * smooth(2, 9, best)); }
        for (const Isle& k : isles) if (k.R > 11 && len2d(lx - k.x, lz - k.z) < k.R) h = k.y(lx, lz) - 0.15f;   // under a roundabout's lawn
        roadD = best; return h; };
    // ---- stunt ramps: out in the open country, a short hop off the side of a road, pointing along it. Chosen before
    // the terrain is built so the ground under each one (and its run-up) can be levelled.
    auto terrainH = [&](float lx, float lz) { double wx = ox + lx, wz = oz + lz; Bio b = bioAt(wx, wz); float d; return shapeLand(lx, lz, baseH(wx, wz, b) + detailH(wx, wz, b), d); };
    const float RUNUP = 14, FLAT = 7;   // levelled run-up length, and the blend back into the land around it
    std::vector<Ramp> ramps;
    {
        Bio bc = bioAt(ox + 80, oz + 80); u32 qs = hash2(cx, cz, g_seed + 313) | 1;
        int want = urbanW(bc) > 0.3f ? 0 : (rnd01(qs) < 0.7f ? 1 : 0) + (rnd01(qs) < (bc.desert > 0.5f || bc.farm > 0.5f ? 0.5f : 0.25f) ? 1 : 0);
        if (segs.empty() && rnd01(qs) > 0.3f) want = 0;   // far from any road they're rarer
        for (int tries = 0; tries < 40 && (int)ramps.size() < want; tries++) {
            RSeg sg; if (segs.empty()) { float a = rnd01(qs) * 2 * PI, px = 30 + rnd01(qs) * 100, pz = 30 + rnd01(qs) * 100; sg.ax = px; sg.az = pz; sg.bx = px + cosf(a) * 20; sg.bz = pz + sinf(a) * 20; sg.hw = -12; }   // open country
            else { sg = segs[(size_t)(rnd01(qs) * segs.size()) % segs.size()]; if (sg.kind != RD_COUNTRY) continue; }
            float L = len2d(sg.bx - sg.ax, sg.bz - sg.az); if (L < 8) continue;
            float tt = 0.2f + rnd01(qs) * 0.6f, mx = sg.ax + (sg.bx - sg.ax) * tt, mz = sg.az + (sg.bz - sg.az) * tt;
            float dx = (sg.bx - sg.ax) / L, dz = (sg.bz - sg.az) / L; if (rnd01(qs) < 0.5f) { dx = -dx; dz = -dz; }
            Ramp r; float kr = rnd01(qs); r.kind = (u8)(kr < 0.3f ? RP_KICKER : kr < 0.55f ? RP_CURL : kr < 0.7f ? RP_TWIST_L : kr < 0.85f ? RP_TWIST_R : RP_TABLE);
            r.len = r.kind == RP_TABLE ? 28.0f : r.kind == RP_KICKER ? 10.0f : r.kind == RP_CURL ? 9.0f : 10.0f;
            r.hgt = r.kind == RP_TABLE ? 2.4f : r.kind == RP_KICKER ? 1.8f : r.kind == RP_CURL ? 2.6f : 2.0f; r.wid = r.kind == RP_TABLE ? 7.0f : 5.0f;
            r.dx = dx; r.dz = dz; float sd = rnd01(qs) < 0.5f ? -1.0f : 1.0f, off = sg.hw + 12 + r.wid * 0.5f + RAMP_TAPER;
            r.x = mx - dz * sd * off - dx * r.len * 0.5f; r.z = mz + dx * sd * off - dz * r.len * 0.5f;
            bool ok = true; float lo = 1e9f, hi = -1e9f, ht = r.wid * 0.5f + RAMP_TAPER + 1;
            for (int k = 0; k < 9 && ok; k++) { float s = k % 3 == 0 ? -RUNUP : k % 3 == 1 ? r.len * 0.5f : r.len + 2, t = ht * ((k / 3) - 1);   // footprint and run-up
                float px = r.x + dx * s - dz * t, pz = r.z + dz * s + dx * t; if (px < FLAT + 2 || pz < FLAT + 2 || px > CHUNK - FLAT - 2 || pz > CHUNK - FLAT - 2) { ok = false; break; }
                for (const RSeg& q : segs) { float tq; if (segDist(px, pz, q, tq) < q.hw + 3) { ok = false; break; } }
                for (const Pad& p : pads) if (len2d(px - p.x, pz - p.z) < p.r + 6) ok = false;
                float h = terrainH(px, pz); lo = tmin(lo, h); hi = tmax(hi, h); }
            for (int k = 0; k < 4 && ok; k++) { float s = r.len + 15.0f * k; Bio bb = bioAt(ox + r.x + dx * s, oz + r.z + dz * s); if (bb.urban > SUB_T - 0.06f) ok = false;   // nothing to land on but open country
                for (const RSeg& q : segs) { float tq; if (isRaised(q.kind) && segDist(r.x + dx * s, r.z + dz * s, q, tq) < q.hw + 8) { ok = false; break; } } }
            for (const Ramp& o : ramps) if (len2d(o.x - r.x, o.z - r.z) < 60) ok = false;
            r.y = terrainH(r.x, r.z);
            for (int k = 1; k <= 3 && ok; k++) { float s = r.len + 9.0f * k, h0 = terrainH(r.x + dx * s, r.z + dz * s);   // a landing that isn't a cliff or an embankment
                float hl = terrainH(r.x + dx * s - dz * 6, r.z + dz * s + dx * 6), hr = terrainH(r.x + dx * s + dz * 6, r.z + dz * s - dx * 6);
                if (fabsf(hl - hr) > 2.2f || h0 < r.y - 5 - 2.0f * k || h0 > r.y + 2.0f) ok = false; }
            if (!ok || hi - lo > 6.0f || lo < 1.5f) continue;
            r.y = terrainH(r.x, r.z); ramps.push_back(r);
        }
    }
    auto rampFlat = [&](float lx, float lz, float h) { for (const Ramp& r : ramps) { float s, t; rampLocal(r, lx, lz, s, t);
            float ds = s < -RUNUP ? -RUNUP - s : s > r.len + 2 ? s - r.len - 2 : 0, dtt = tmax(0.0f, fabsf(t) - (r.wid * 0.5f + RAMP_TAPER + 1)), dd = sqrtf(ds * ds + dtt * dtt);
            if (dd < FLAT) h = lerpf(r.y, h, smooth(0, FLAT, dd)); } return h; };
    auto roadClear = [&](float lx, float lz, float m) { for (const Ramp& r : ramps) { float s, t; rampLocal(r, lx, lz, s, t); if (s > -m - 40 && s < r.len + m + 45 && fabsf(t) < r.wid * 0.5f + RAMP_TAPER + m + 2) return false; }
        for (const RSeg& s : segs) { if (lx < tmin(s.ax, s.bx) - s.hw - m || lx > tmax(s.ax, s.bx) + s.hw + m || lz < tmin(s.az, s.bz) - s.hw - m || lz > tmax(s.az, s.bz) + s.hw + m) continue; float t; if (segDist(lx, lz, s, t) < s.hw + m) return false; }
        for (const Isle& k : isles) if (len2d(lx - k.x, lz - k.z) < k.R) return false;
        for (const Pad& p : pads) if (len2d(lx - p.x, lz - p.z) < p.r + m) return false; return true; };
    // ---- a farmhouse with a barn now and then, on a levelled yard. It keeps far enough from the edges that no bank leaves this chunk
    u32 farmS = hash2(cx, cz, g_seed + 78) | 1; bool farm = false, barn = false, farmSilo = false; float farmX = 0, farmZ = 0;   /* its own dice, so it's the same farm at every detail level */
    { Bio bc = bioAt(ox + 80, oz + 80); if (bc.farm > 0.45f && urbanW(bc) < 0.1f && rnd01(farmS) < 0.35f) {
        farmX = 40 + rnd01(farmS) * 55; farmZ = 35 + rnd01(farmS) * 85; farm = roadClear(farmX, farmZ, 16); barn = farm && roadClear(farmX + 20, farmZ + 4, 10); farmSilo = barn && roadClear(farmX + 30, farmZ + 2, 4);
        if (farm) { float x0 = farmX - 7, x1 = farmX + (farmSilo ? 33.0f : barn ? 28.0f : 7.0f), z0 = farmZ - 6, z1 = farmZ + (barn ? 10 : 6), y = 0; for (int k = 0; k < 9; k++) y += terrainH(lerpf(x0, x1, (k % 3) * 0.5f), lerpf(z0, z1, (k / 3) * 0.5f)) / 9;
            Grade g = { (x0 + x1) * 0.5f, (z0 + z1) * 0.5f, 1, 0, (x1 - x0) * 0.5f, (z1 - z0) * 0.5f, y, 0, 0 }; grades.push_back(g); } } }
    auto inLot = [&](const Lot& l, float lx, float lz, float m, float* v = 0) { float dx = lx - (float)(l.c.x - ox), dz = lz - (float)(l.c.z - oz), c = cosf(l.yaw), s = sinf(l.yaw), a = dx * c + dz * s, b = -dx * s + dz * c; if (v) *v = b; return fabsf(a) < l.hx + m && fabsf(b) < l.hz + m; };
    // ---- terrain grid (with a one-cell border for normals)
    const int N = fine ? FINE_N : COARSE_N; const float step = (float)CHUNK / N; const int G = N + 3;
    std::vector<float> hh(G * G), rd(G * G); std::vector<vec3> colg(G * G); std::vector<u8> sfg(G * G); std::vector<float> kg(G * G); float minH = 1e9f;   // kg: grass, earth or paving, for the shader
    for (int j = 0; j < G; j++) for (int i = 0; i < G; i++) {
        float lx = (i - 1) * step, lz = (j - 1) * step; double wx = ox + lx, wz = oz + lz;
        Bio b = bioAt(wx, wz); float base = baseH(wx, wz, b), raw = base + detailH(wx, wz, b);
        float d, h = shapeLand(lx, lz, raw, d);
        if (!ramps.empty()) h = rampFlat(lx, lz, h);
        hh[j * G + i] = h; rd[j * G + i] = d; int sf; colg[j * G + i] = groundColor(wx, wz, b, h, base, d, &sf);
        for (const Lot* l : lots) if (l->kind == LT_STORE && inLot(*l, lx, lz, 1.5f)) { colg[j * G + i] = V(0.21f, 0.21f, 0.22f); sf = SF_CONCRETE; break; }   // a car park
        sfg[j * G + i] = (u8)sf; kg[j * G + i] = sf == SF_GRASS ? 0.55f + 0.45f * smooth(1.5f, 6, d) : sf == SF_CONCRETE ? -1.0f : 0.0f;   // thin beside a road
        if (i >= 1 && j >= 1 && i <= N + 1 && j <= N + 1) minH = tmin(minH, h);
    }
    // the grid is too coarse to follow every bend and crest, so wherever its triangles would show through a road they're let down
    // just enough. Every drop is measured from the ground as it was, so two chunks always agree along the edge between them
    { std::vector<float> drop(G * G, 0.0f); const float every = fine ? 1.0f : 4.0f, spare = fine ? 0.0f : 0.15f;   // distant roads are drawn 0.3 m up, so the ground there may come half that far
        for (const RSeg& s : segs) { if (tmax(s.ax, s.bx) < -step - s.hw || tmin(s.ax, s.bx) > CHUNK + step + s.hw || tmax(s.az, s.bz) < -step - s.hw || tmin(s.az, s.bz) > CHUNK + step + s.hw) continue; if (isRaised(s.kind) && fabsf(s.ay - s.ta) + fabsf(s.by - s.tb) > 0.1f) continue;
            float dx = s.bx - s.ax, dz = s.bz - s.az, L = sqrtf(dx * dx + dz * dz); if (L < 0.01f) continue; int nl = (int)ceilf(L / every), nw = (int)ceilf(s.hw * 2 / every); float cw = s.hw - roadEdgeW(s.kind) + 0.2f;
            for (int a = 0; a <= nl; a++) for (int b = 0; b <= nw; b++) { float t = a / (float)nl, o = -s.hw + 2 * s.hw * b / nw, fi = (s.ax + dx * t - dz / L * o) / step + 1, fj = (s.az + dz * t + dx / L * o) / step + 1; int i = (int)floorf(fi), j = (int)floorf(fj); if (i < 0 || j < 0 || i > G - 2 || j > G - 2) continue;
                float fx = fi - i, fz = fj - j; int k0 = j * G + i, k1 = (j + 1) * G + i + 1, k2 = fx > fz ? k0 + 1 : k0 + G; float g = fx > fz ? hh[k0] + (hh[k2] - hh[k0]) * fx + (hh[k1] - hh[k2]) * fz : hh[k0] + (hh[k1] - hh[k2]) * fx + (hh[k2] - hh[k0]) * fz;
                float over = g - (lerpf(s.ay, s.by, t) + o * lerpf(s.ca, s.cb, t) - (fabsf(o) < cw ? 0.03f : 0.0f) + spare); if (over <= 0) continue; drop[k0] = tmax(drop[k0], over); drop[k1] = tmax(drop[k1], over); drop[k2] = tmax(drop[k2], over); } }
        for (int k = 0; k < G * G; k++) hh[k] -= drop[k]; }
    MB mb; mb.v = &cd.verts;
    auto P = [&](int i, int j) { return V((i - 1) * step, hh[j * G + i], (j - 1) * step); };
    auto Nn = [&](int i, int j) { float dx = hh[j * G + i + 1] - hh[j * G + i - 1], dz = hh[(j + 1) * G + i] - hh[(j - 1) * G + i]; return norm(V(-dx, 2 * step, -dz)); };
    for (int j = 1; j <= N; j++) for (int i = 1; i <= N; i++) {
        int a[4][2] = { {i, j}, {i + 1, j}, {i + 1, j + 1}, {i, j + 1} };
        int tri[6] = { 0, 1, 2, 0, 2, 3 };
        for (int k = 0; k < 6; k++) { int ii = a[tri[k]][0], jj = a[tri[k]][1]; mb.vert(P(ii, jj), Nn(ii, jj), colv(colg[jj * G + ii]), 1); mb.kind(1, kg[jj * G + ii]); }
    }
    // skirts hide cracks against a neighbour at the other detail level
    for (int e = 0; e < 4; e++) for (int k = 1; k <= N; k++) {
        int i0, j0, i1, j1; if (e == 0) { i0 = k; j0 = 1; i1 = k + 1; j1 = 1; } else if (e == 1) { i0 = k; j0 = N + 1; i1 = k + 1; j1 = N + 1; } else if (e == 2) { i0 = 1; j0 = k; i1 = 1; j1 = k + 1; } else { i0 = N + 1; j0 = k; i1 = N + 1; j1 = k + 1; }
        vec3 p0 = P(i0, j0), p1 = P(i1, j1); C3 c0 = colv(colg[j0 * G + i0] * 0.8f);
        mb.quadN(p0, p1, p1 - V(0, 12, 0), p0 - V(0, 12, 0), Nn(i0, j0), c0, 1);
    }
    if (fine) { cd.hgrid.resize((N + 1) * (N + 1)); cd.surf.resize((N + 1) * (N + 1)); for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) { cd.hgrid[j * (N + 1) + i] = hh[(j + 1) * G + i + 1]; cd.surf[j * (N + 1) + i] = sfg[(j + 1) * G + i + 1]; } }
    cd.hasWater = minH < 0.3f;
    if (cd.hasWater) { float o = -4; mb.quadN(V(o, 0, o), V(CHUNK - o, 0, o), V(CHUNK - o, 0, CHUNK - o), V(o, 0, CHUNK - o), V(0, 1, 0), col3(0.1f, 0.3f, 0.35f), 2); }
    // ---- road surfaces and markings
    const float lift = fine ? 0.0f : 0.3f;
    // is a spot on a deck already part of another raised road at the same level? (where a slip road joins, so no edge there)
    auto shared = [&](vec3 p, const RoadLine& self, float m) { for (const RoadLine& o : lines) { if (&o == &self || !isRaised(o.kind) || (o.kind == self.kind && o.kind == RD_MOTORWAY)) continue;
            for (size_t i = o.ghost ? 1 : 0; i + 1 < o.p.size() - (o.ghost ? 1 : 0); i++) { RSeg s; s.ax = (float)(o.p[i].x - ox); s.az = (float)(o.p[i].z - oz); s.bx = (float)(o.p[i + 1].x - ox); s.bz = (float)(o.p[i + 1].z - oz); float t; if (segDist(p.x, p.z, s, t) < o.hw + m && fabsf(lerpf(o.p[i].y, o.p[i + 1].y, t) - p.y) < 1.4f) return true; } } return false; };
    struct Deck { vec3 a, b, sa, sb; float up; const RoadLine* r; size_t i; }; std::vector<Deck> decks;   // the raised pieces in this chunk, for the barriers and piers
    for (const RoadLine& r : lines) {
        size_t n = r.p.size(); std::vector<vec3> lp(n); std::vector<vec3> side(n); std::vector<float> sAcc(n);
        for (size_t i = 0; i < n; i++) { lp[i] = V((float)(r.p[i].x - ox), r.p[i].y, (float)(r.p[i].z - oz)); }
        bool any = false; for (size_t i = 0; i + 1 < n; i++) { float mx = (lp[i].x + lp[i + 1].x) * 0.5f, mz = (lp[i].z + lp[i + 1].z) * 0.5f; if (mx >= 0 && mx < CHUNK && mz >= 0 && mz < CHUNK) { any = true; break; } }
        if (!any) continue;
        roadSides(r, side); for (size_t i = 0; i < n; i++) { sAcc[i] = i ? sAcc[i - 1] + len2d(lp[i].x - lp[i - 1].x, lp[i].z - lp[i - 1].z) : 0; }
        bool street = hasPavement(r.kind), raised = isRaised(r.kind); float hw = r.hw, edge = roadEdgeW(r.kind);
        C3 asph = raised ? col3(0.2f, 0.2f, 0.21f) : col3(0.24f, 0.24f, 0.25f), sh = r.kind == RD_LANE ? col3(0.33f, 0.47f, 0.2f) : street ? col3(0.62f, 0.61f, 0.58f) : raised ? col3(0.3f, 0.3f, 0.3f) : col3(0.4f, 0.38f, 0.34f);
        bool verge = r.kind == RD_LANE || (!street && !raised);   // a verge is earth and gravel by the road, and whatever grows there at its far side
        // how marked by traffic the road is at each point: not where another road shares its surface, as the two would show different marks
        std::vector<float> wear(n, 0.0f); if (fine && !r.ring) for (size_t i = 0; i < n; i++) { if (sAcc[i] < r.skip0 || sAcc[i] > sAcc[n - 1] - r.skip1 || (raised && shared(lp[i], r, hw + 1))) continue; wear[i] = r.kind == RD_LANE ? 0.6f : 1.0f; }
        if (fine && !r.ring) for (size_t i = 0; i + 1 < n; i++) { if (wear[i] == 0 && wear[i + 1] == 0) continue; vec3 a = lp[i], b = lp[i + 1]; float gap = (sAcc[i + 1] - sAcc[i]) * 0.13f + 0.5f; bool hit = false;
            for (size_t k = 0; k < segs.size() && !hit; k++) { const RSeg& s = segs[k]; if (segOf[k] == &r || isRaised(s.kind) != raised) continue; float m = hw + s.hw + gap; if (tmin(s.ax, s.bx) - m > tmax(a.x, b.x) || tmax(s.ax, s.bx) + m < tmin(a.x, b.x) || tmin(s.az, s.bz) - m > tmax(a.z, b.z) || tmax(s.az, s.bz) + m < tmin(a.z, b.z)) continue;
                for (int q = 0; q <= 4 && !hit; q++) { vec3 p = a + (b - a) * (q * 0.25f); float t; hit = segDist(p.x, p.z, s, t) < m && fabsf(lerpf(s.ay, s.by, t) - p.y) < 2.5f; } }
            if (hit) wear[i] = wear[i + 1] = 0; }
        // the ground's own colour and kind at a spot, so a verge can run into it
        auto groundBy = [&](vec3 p, C3& c, float& k) { float fi = clampf(p.x / step + 1, 0, G - 1.001f), fj = clampf(p.z / step + 1, 0, G - 1.001f); int i = (int)fi, j = (int)fj, q = j * G + i; float fx = fi - i, fz = fj - j; c = colv(mix(mix(colg[q], colg[q + 1], fx), mix(colg[q + G], colg[q + G + 1], fx), fz)); k = lerpf(lerpf(kg[q], kg[q + 1], fx), lerpf(kg[q + G], kg[q + G + 1], fx), fz); };
        // where two kinds of road overlap, each kind's surface has a level of its own (6 mm apart), so one always covers the other cleanly
        const float asphY = (raised ? 0.054f : 0.06f) + lift, edgeY = (r.kind == RD_LANE ? 0.028f : raised ? 0.034f : street ? 0.046f : 0.04f) + lift;
        float total = sAcc[n - 1]; std::vector<u32> cross;
        // a point beside the road: off metres to its +90 degree side of the way from point i to the next, up metres above it
        auto on = [&](size_t i, float t, float off, float up) { vec3 p = lp[i] + (lp[i + 1] - lp[i]) * t + (side[i] + (side[i + 1] - side[i]) * t) * off; p.y += up + (r.tilt.empty() ? 0.0f : lerpf(r.tilt[i], r.tilt[i + 1], t) * off); return p; };
        for (size_t i = r.ghost ? 1 : 0; i + 1 < n - (r.ghost ? 1 : 0); i++) {
            float mx = (lp[i].x + lp[i + 1].x) * 0.5f, mz = (lp[i].z + lp[i + 1].z) * 0.5f; if (!(mx >= 0 && mx < CHUNK && mz >= 0 && mz < CHUNK)) continue;
            vec3 a = lp[i] + V(0, lift, 0), b = lp[i + 1] + V(0, lift, 0), sa = side[i], sb = side[i + 1];
            float w0 = hw - edge;
            // where the tilt changes along a piece the surface is twisted: split it finely enough that its flat triangles never rise over the paint
            float twist = r.tilt.empty() ? 0.0f : fabsf(r.tilt[i + 1] - r.tilt[i]) * w0; int na = !fine || twist < 0.01f ? 1 : 4, nl = na == 1 ? 1 : tmin(8, 1 + (int)(twist / na * 0.5f / 0.006f));
            for (int u = 0; u < na; u++) for (int v = 0; v < nl; v++) { float o0 = -w0 + 2 * w0 * u / na, o1 = -w0 + 2 * w0 * (u + 1) / na, t0 = v / (float)nl, t1 = (v + 1) / (float)nl;
                C3 c0 = asph, c1 = asph; c0.b = (u8)(asph.b + 50 * lerpf(wear[i], wear[i + 1], t0)); c1.b = (u8)(asph.b + 50 * lerpf(wear[i], wear[i + 1], t1)); float hl = r.kind == RD_AVENUE ? 1.0f : 0.5f, k0 = o0 / w0 * hl, k1 = o1 / w0 * hl;   // the shader reads the wear out of the blue
                mb.quadK(on(i, t0, o0, asphY), on(i, t1, o0, asphY), on(i, t1, o1, asphY), on(i, t0, o1, asphY), c0, c1, c1, c0, 3, k0, k0, k1, k1); }
            // the pavement or shoulder stops at the kerb of any street that comes through it
            cross.clear(); for (size_t k = 0; k < segs.size(); k++) { const RSeg& s = segs[k]; if (segOf[k] == &r || (raised && isRaised(s.kind))) continue; float m = hw + s.hw; if (tmin(s.ax, s.bx) - m < tmax(a.x, b.x) && tmax(s.ax, s.bx) + m > tmin(a.x, b.x) && tmin(s.az, s.bz) - m < tmax(a.z, b.z) && tmax(s.az, s.bz) + m > tmin(a.z, b.z) && fabsf(s.ay - lp[i].y) < 2.5f) cross.push_back((u32)k); }
            for (int k = -1; k <= 1; k += 2) { float f = (float)k; if (raised) { /* no shoulder out in the lanes of the road it's joining */ bool in = true; for (int q = 0; q < 3 && in; q++) in = shared(on(i, q * 0.5f, f * (hw - edge * 0.5f), 0), r, -edge * 1.2f); if (in) continue; }
                auto strip = [&](float t0, float t1) { vec3 p0 = on(i, t0, f * hw, edgeY), p1 = on(i, t1, f * hw, edgeY), q0 = on(i, t0, f * w0, edgeY), q1 = on(i, t1, f * w0, edgeY); if (!verge) { mb.quadN(q0, q1, p1, p0, V(0, 1, 0), sh, 5); return; }
                    C3 g0, g1, dirt = r.kind == RD_LANE ? col3(0.35f, 0.34f, 0.26f) : col3(0.4f, 0.38f, 0.33f); float k0, k1; groundBy(p0, g0, k0); groundBy(p1, g1, k1); mb.quadK(q0, q1, p1, p0, dirt, dirt, g1, g0, 1, 0, 0, k1, k0); };
                auto open = [&](float t) { vec3 p = on(i, t, f * (hw - edge * 0.5f), 0); for (u32 q : cross) { const RSeg& s = segs[q]; float dx = s.bx - s.ax, dz = s.bz - s.az, l = tmax(sqrtf(dx * dx + dz * dz), 0.01f), u = ((p.x - s.ax) * dx + (p.z - s.az) * dz) / l; if (u >= 0 && u <= l && fabsf((p.x - s.ax) * dz - (p.z - s.az) * dx) / l < s.hw - roadEdgeW(s.kind)) return true; } return false; };
                if (cross.empty()) { strip(0, 1); continue; } int ns = tmax(2, (int)((sAcc[i + 1] - sAcc[i]) / 0.6f)); bool was = open(0); float from = 0;
                for (int q = 1; q <= ns; q++) { float t = q / (float)ns; bool now = open(t); if (now != was) { float lo = (q - 1) / (float)ns, hi = t; for (int z = 0; z < 6; z++) { float m = (lo + hi) * 0.5f; if (open(m) == was) lo = m; else hi = m; } if (!was) strip(from, lo); from = hi; was = now; } }
                if (!was) strip(from, 1); }
            if (raised) {   // the deck's edge beams and underside
                float ga = roadY(ox + a.x, oz + a.z), gb = roadY(ox + b.x, oz + b.z), up = tmin(a.y - ga, b.y - gb); C3 conc = col3(0.5f, 0.49f, 0.46f), dark = col3(0.3f, 0.3f, 0.29f);
                Deck dk = { a, b, sa, sb, up, &r, i }; decks.push_back(dk);
                if (tmax(a.y - ga, b.y - gb) > 0.8f) { vec3 dn = V(0, -1.0f, 0); for (int k = -1; k <= 1; k += 2) { vec3 p0 = a + sa * (hw * k), p1 = b + sb * (hw * k); mb.quadN(p0 + V(0, 0.05f, 0), p1 + V(0, 0.05f, 0), p1 + dn, p0 + dn, sa * (float)k, conc, 5); }
                    mb.quadN(a - sa * hw + dn, a + sa * hw + dn, b + sb * hw + dn, b - sb * hw + dn, V(0, -1, 0), dark, 5); }
            }
            if (!fine) continue;
            // markings
            float s0 = sAcc[i], s1 = sAcc[i + 1], sm = (s0 + s1) * 0.5f, sl = tmax(s1 - s0, 0.01f);
            for (int e = 0; e < 2; e++) { float c0 = e ? r.cross1 : r.cross0; if (c0 <= 0) continue; C3 wht = col3(0.92f, 0.92f, 0.9f); auto part = [&](float in, float w, float o0, float o1) { float a0 = tmax(e ? total - in - w : in, s0), a1 = tmin(e ? total - in : in + w, s1); if (a1 - a0 < 0.01f) return; float ta = (a0 - s0) / sl, tb = (a1 - s0) / sl; mb.quadN(on(i, ta, o0, 0.087f), on(i, tb, o0, 0.087f), on(i, tb, o1, 0.087f), on(i, ta, o1, 0.087f), V(0, 1, 0), wht, 4); };
                for (float o = -w0 + 0.3f; o + 0.55f < w0; o += 1.1f) part(c0, 2.8f, o, o + 0.55f);   // a crosswalk, and the line to stop at before it, across the lanes that come up to it
                if (e) part(c0 + 3.5f, 0.4f, 0.35f, w0 - 0.2f); else part(c0 + 3.5f, 0.4f, -w0 + 0.2f, -0.35f);
                float at = e ? total - c0 - 1.4f : c0 + 1.4f; if (at >= s0 && at < s1) { vec3 d = norm(lp[i + 1] - lp[i]); detail(DT_CROSS, on(i, (at - s0) / sl, 0, 0), e ? -d : d); } }
            // arrows in the lanes that come up to a crossroads on a main road: left from the middle lane, straight on or right from the outer one
            if (r.kind == RD_AVENUE && sl > 3.8f) for (int e = 0; e < 2; e++) { float c0 = e ? r.cross1 : r.cross0; if (c0 <= 0 || total < 90) continue; float want = e ? total - c0 - 13 : c0 + 13; if (want < s0 || want >= s1) continue; float at = clampf(want, s0 + 1.75f, s1 - 1.75f), dir = e ? 1.0f : -1.0f; C3 wht = col3(0.92f, 0.92f, 0.9f);
                for (int ln = 0; ln < 2; ln++) { float mid = ln ? w0 * 0.75f : w0 * 0.25f + 0.1f; auto A = [&](float u, float v) { return on(i, (at + dir * u - s0) / sl, dir * (mid + v), 0.087f); }; auto quad = [&](float u0, float v0, float u1, float v1) { mb.quadN(A(u0, v0), A(u1, v0), A(u1, v1), A(u0, v1), V(0, 1, 0), wht, 4); }; float side = ln ? 1.0f : -1.0f;
                    quad(-1.6f, -0.08f, ln ? 0.9f : 0.75f, 0.08f); if (ln) mb.tri(A(0.9f, -0.32f), A(0.9f, 0.32f), A(1.7f, 0), V(0, 1, 0), wht, 4); float u = ln ? -0.55f : 0.67f; quad(u - 0.08f, side * 0.08f, u + 0.08f, side * 0.5f); mb.tri(A(u - 0.4f, side * 0.5f), A(u + 0.4f, side * 0.5f), A(u, side * 1.05f), V(0, 1, 0), wht, 4); }
                detail(DT_ARROW, on(i, (at - s0) / sl, dir * w0 * 0.5f, 0), norm(lp[i + 1] - lp[i]) * -dir); }
            if (sm < r.skip0 || sm > total - r.skip1) continue;
            // storm drains in the gutter
            if (street && r.kind != RD_LANE && !r.ring && sl > 2.4f && twist < 0.01f) { u32 ds = hash2((int)floor(r.p[i].x * 4), (int)floor(r.p[i].z * 4), g_seed + 611) | 1; if (rnd01(ds) < 0.22f) { float sd = rnd01(ds) < 0.5f ? -1.0f : 1.0f, o = sd * (w0 - 0.36f), hl = 0.5f / sl; auto flat = [&](float ta, float tb, float a, float b, float y, C3 c, u8 m) { mb.quadN(on(i, ta, a, y), on(i, tb, a, y), on(i, tb, b, y), on(i, ta, b, y), V(0, 1, 0), c, m); };
                    flat(0.5f - hl * 1.25f, 0.5f + hl * 1.25f, o - 0.3f, o + 0.3f, 0.072f, col3(0.42f, 0.41f, 0.38f), 5); flat(0.5f - hl, 0.5f + hl, o - 0.2f, o + 0.2f, 0.08f, col3(0.03f, 0.03f, 0.03f), 13); for (int k = 0; k < 7; k++) { float t = 0.5f + hl * ((k + 0.5f) / 3.5f - 1); flat(t - 0.03f / sl, t + 0.03f / sl, o - 0.2f, o + 0.2f, 0.088f, col3(0.24f, 0.23f, 0.22f), 12); } detail(DT_DRAIN, on(i, 0.5f, o, 0.08f), norm(sa + sb) * -sd); } }
            // manholes in town, and patches where the road's been dug up or has cracked
            if (!raised && !r.ring && twist < 0.01f && sl > 3) { u32 ds = hash2((int)floor(r.p[i].x * 4), (int)floor(r.p[i].z * 4), g_seed + 610) | 1; float roll = rnd01(ds), t = 0.3f + rnd01(ds) * 0.4f, sd = rnd01(ds) < 0.5f ? -1.0f : 1.0f;
                if (street && roll < 0.1f) { float o = sd * (r.kind == RD_AVENUE ? 2.1f : w0 * 0.5f), rr = 0.42f; C3 iron = col3(0.13f, 0.12f, 0.12f), mid = col3(0.22f, 0.21f, 0.2f); for (int q = 0; q < 2; q++) for (int k = 0; k < 10; k++) { float a0 = k * PI / 5, a1 = a0 + PI / 5, R = q ? rr * 0.72f : rr, y = q ? 0.082f : 0.073f; auto at = [&](float a) { return on(i, t + cosf(a) * R / sl, o + sinf(a) * R, y); }; mb.tri(on(i, t, o, y), at(a0), at(a1), V(0, 1, 0), q ? mid : iron, 3); }
                    vec3 c = on(i, t, o, 0.08f); if (rnd01(ds) < 0.12f) cd.vents.push_back(c); detail(DT_MANHOLE, c, norm(lp[i + 1] - lp[i])); }
                else if (roll > 0.72f) { float hl = tmin(0.6f + rnd01(ds) * 1.3f, sl * 0.28f), hwd = 0.4f + rnd01(ds) * 0.7f, o = sd * w0 * (0.3f + rnd01(ds) * 0.3f), g = rnd01(ds) < 0.6f ? 0.16f : 0.3f; C3 tar = col3(g, g, g + 0.005f);
                    if (rnd01(ds) < 0.6f) mb.quadN(on(i, t - hl / sl, o - hwd, 0.070f), on(i, t + hl / sl, o - hwd, 0.070f), on(i, t + hl / sl, o + hwd, 0.070f), on(i, t - hl / sl, o + hwd, 0.070f), V(0, 1, 0), tar, 3);
                    else { float u = t - 2 * hl / sl, v = o; u = tmax(u, 0.02f); for (int k = 0; k < 7; k++) { float u1 = tmin(u + (0.3f + rnd01(ds) * 0.5f) / sl, 0.98f), v1 = v + (rnd01(ds) - 0.5f) * 0.7f; mb.quadN(on(i, u, v - 0.045f, 0.070f), on(i, u1, v1 - 0.045f, 0.070f), on(i, u1, v1 + 0.045f, 0.070f), on(i, u, v + 0.045f, 0.070f), V(0, 1, 0), col3(0.1f, 0.1f, 0.1f), 3); u = u1; v = v1; } }   /* a crack, sealed with tar */
                    detail(DT_PATCH, on(i, t, o, 0.06f), norm(lp[i + 1] - lp[i])); } }
            auto stripe = [&](float off, float w, float ta, float tb, C3 c) { float y = 0.08f + lift; mb.quadN(on(i, ta, off - w, y), on(i, tb, off - w, y), on(i, tb, off + w, y), on(i, ta, off + w, y), V(0, 1, 0), c, 4); };
            auto dashed = [&](float off, float w, float period, float on, C3 c) { float L = s1 - s0; if (L < 0.01f) return; for (float d0 = floorf(s0 / period) * period; d0 < s1; d0 += period) { float a0 = tmax(d0, s0), a1 = tmin(d0 + on, s1); if (a1 > a0) stripe(off, w, (a0 - s0) / L, (a1 - s0) / L, c); } };
            C3 yel = col3(0.95f, 0.75f, 0.15f), wht = col3(0.92f, 0.92f, 0.9f);
            if (r.ring) dashed(0, 0.08f, 7, 2.5f, wht);   // one way round, so no yellow
            else if (r.kind == RD_COUNTRY) { dashed(0, 0.1f, 9, 4, yel); stripe(-(w0 - 0.35f), 0.1f, 0, 1, wht); stripe(w0 - 0.35f, 0.1f, 0, 1, wht); }
            else if (raised) { float e = w0 - 0.3f; if (r.kind == RD_MOTORWAY) dashed(0, 0.1f, 12, 4, wht);
                for (int k = -1; k <= 1; k += 2) if (!shared((a + b) * 0.5f + (sa + sb) * (0.5f * k * e), r, 0.4f)) stripe(k * e, 0.12f, 0, 1, k < 0 ? yel : wht); }
            else if (r.kind == RD_AVENUE) { stripe(-0.25f, 0.1f, 0, 1, yel); stripe(0.25f, 0.1f, 0, 1, yel); dashed(-(w0 * 0.5f), 0.09f, 10, 4, wht); dashed(w0 * 0.5f, 0.09f, 10, 4, wht); }
            else if (r.kind == RD_STREET) { stripe(-0.12f, 0.07f, 0, 1, yel); stripe(0.12f, 0.07f, 0, 1, yel); }
            else dashed(0, 0.08f, 8, 3, wht);
        }
    }
    // ---- physics data and the map tile (fine level)
    std::vector<RSeg> mine; for (const RSeg& s : segs) { if (tmax(s.ax, s.bx) < -s.hw - 1 || tmin(s.ax, s.bx) > CHUNK + s.hw + 1 || tmax(s.az, s.bz) < -s.hw - 1 || tmin(s.az, s.bz) > CHUNK + s.hw + 1) continue; mine.push_back(s); }
    if (fine) {
        cd.segs = mine; cd.bucket.assign(64, std::vector<u16>());
        for (size_t k = 0; k < cd.segs.size() && k < 65535; k++) { const RSeg& s = cd.segs[k]; int i0 = (int)floorf((tmin(s.ax, s.bx) - s.hw - 1) / 20), i1 = (int)floorf((tmax(s.ax, s.bx) + s.hw + 1) / 20), j0 = (int)floorf((tmin(s.az, s.bz) - s.hw - 1) / 20), j1 = (int)floorf((tmax(s.az, s.bz) + s.hw + 1) / 20);
            for (int j = tmax(j0, 0); j <= tmin(j1, 7); j++) for (int i = tmax(i0, 0); i <= tmin(i1, 7); i++) cd.bucket[j * 8 + i].push_back((u16)k); }
    }
    for (int k = 0; k < 16; k++) { int i = k % 4, j = k / 4; int gi = 1 + (int)((i + 0.5f) * N / 4), gj = 1 + (int)((j + 0.5f) * N / 4); vec3 c = colg[gj * G + gi]; if (hh[gj * G + gi] < 0) c = V(0.12f, 0.3f, 0.42f); cd.tile.col[k] = (u32)(c.x * 255) | (u32)(c.y * 255) << 8 | (u32)(c.z * 255) << 16; }
    for (const RSeg& s : mine) { float mx = (s.ax + s.bx) * 0.5f, mz = (s.az + s.bz) * 0.5f; if (mx < 0 || mx >= CHUNK || mz < 0 || mz >= CHUNK) continue; float t[5] = { s.ax, s.az, s.bx, s.bz, (float)s.kind }; cd.tile.roads.insert(cd.tile.roads.end(), t, t + 5); }
    // ---- things standing on the ground
    u32 rs = hash2(cx, cz, g_seed + 77) | 1;
    auto groundAtL = [&](float lx, float lz) { if (lx < -step || lz < -step || lx > CHUNK + step || lz > CHUNK + step) return terrainH(lx, lz); float fi = lx / step + 1, fj = lz / step + 1; int i = (int)clampf(floorf(fi), 0, (float)G - 2), j = (int)clampf(floorf(fj), 0, (float)G - 2); float fx = clampf(fi - i, 0, 1), fz = clampf(fj - j, 0, 1);
        float h00 = hh[j * G + i], h10 = hh[j * G + i + 1], h01 = hh[(j + 1) * G + i], h11 = hh[(j + 1) * G + i + 1]; return fx > fz ? h00 + (h10 - h00) * fx + (h11 - h10) * fz : h00 + (h11 - h01) * fx + (h01 - h00) * fz; };
    // what a building stands on: its floor is level with the highest ground along its walls, so nothing is ever buried, and a concrete
    // foundation fills the gap under the low side. yaw is the building's own
    auto footing = [&](vec3 c, float hx, float hz, float yaw) { float lo = 1e9f, hi = -1e9f, co = cosf(yaw), sn = sinf(yaw); int nx = (int)ceilf(hx * 2 / 0.5f), nz = (int)ceilf(hz * 2 / 0.5f);
        auto see = [&](float a, float b) { float g = groundAtL(c.x + a * co - b * sn, c.z + a * sn + b * co); lo = tmin(lo, g); hi = tmax(hi, g); };
        for (int k = 0; k <= nx; k++) { float a = -hx + 2 * hx * k / nx; see(a, -hz); see(a, hz); } for (int k = 1; k < nz; k++) { float b = -hz + 2 * hz * k / nz; see(-hx, b); see(hx, b); }
        if (hi - lo > 0.12f) mb.box(c.x, c.z, lo - 0.6f, hi + 0.02f, hx + 0.12f, hz + 0.12f, yaw, col3(0.5f, 0.49f, 0.46f), 5, col3(0.5f, 0.49f, 0.46f), 5); return hi; };
    // concrete steps up to a front door (on the -z side of a building turned by yaw) from the ground outside
    auto steps = [&](vec3 c, float hz, float yaw, float y) { float co = cosf(yaw), sn = sinf(yaw), g = 0; auto at = [&](float b) { return V(c.x - b * sn, 0, c.z + b * co); }; int n = 0;
        for (; n < 12; n++) { vec3 p = at(-hz - 0.3f - n * 0.32f); g = groundAtL(p.x, p.z); if (y - n * 0.19f <= g + 0.12f) break; mb.box(p.x, p.z, g - 0.6f, y - n * 0.19f, 0.95f, 0.21f, yaw, col3(0.6f, 0.59f, 0.55f), 5, col3(0.66f, 0.65f, 0.61f), 5); } };
    // may a post stand here? (on a pavement, but off every carriageway and out from under the bridges)
    auto kerbClear = [&](float lx, float lz, float m) { for (const RSeg& s : segs) { float t, d = segDist(lx, lz, s, t); if (d < (isRaised(s.kind) ? s.hw + 1 : s.hw - roadEdgeW(s.kind) + m)) return false; } return true; };
    for (const Ramp& r : ramps) { rampMesh(mb, r); float t[5] = { r.x, r.z, r.x + r.dx * r.len, r.z + r.dz * r.len, 9.0f }; cd.tile.roads.insert(cd.tile.roads.end(), t, t + 5); }   // kind 9: a ramp on the map
    if (fine) cd.ramps = ramps;
    std::vector<Box2>* bx = fine ? &cd.boxes : 0; std::vector<Circ>* cc = fine ? &cd.circs : 0; std::vector<Lamp>* lamps = fine ? &cd.lamps : 0;
    // ---- the motorways' furniture: crash barriers, piers, lamps down the middle, a sign at each exit
    for (const Deck& d : decks) {
        const RoadLine& r = *d.r; vec3 dir = norm(V(d.b.x - d.a.x, 0, d.b.z - d.a.z)), mid = (d.a + d.b) * 0.5f, sm = norm(d.sa + d.sb); float hw = r.hw; C3 conc = col3(0.62f, 0.61f, 0.57f), cap = col3(0.7f, 0.69f, 0.65f);
        for (int k = -1; k <= 1; k += 2) {
            bool median = r.kind == RD_MOTORWAY && k < 0; if (!median && d.up < 1.5f) continue; float o = hw - 0.2f; vec3 a = d.a + d.sa * (o * k), b = d.b + d.sb * (o * k), m = (a + b) * 0.5f; if (!median && shared(m, r, 0.9f)) continue;
            for (int q = -1; q <= 1; q += 2) { vec3 oa = d.sa * (0.16f * q), ob = d.sb * (0.16f * q); mb.quadN(a + oa, b + ob, b + ob + V(0, 0.95f, 0), a + oa + V(0, 0.95f, 0), sm * (float)q, conc, 5); }
            mb.quadN(a - d.sa * 0.16f + V(0, 0.95f, 0), b - d.sb * 0.16f + V(0, 0.95f, 0), b + d.sb * 0.16f + V(0, 0.95f, 0), a + d.sa * 0.16f + V(0, 0.95f, 0), V(0, 1, 0), cap, 5);
            if (fine) { Wall w = { a.x, a.z, b.x, b.z, m.y }; cd.walls.push_back(w); }
        }
        if (d.up > 3.6f && d.i % 4 == 2) {   // a pier, unless a road runs underneath just here
            bool clear = true; for (const RSeg& s : segs) { float t; if (segDist(mid.x, mid.z, s, t) < s.hw + 1.7f && lerpf(s.ay, s.by, t) < mid.y - 3) { clear = false; break; } }
            if (clear) { float g = tmin(groundAtL(mid.x, mid.z), mid.y) - 2; mb.prism(V(mid.x, g, mid.z), mid.y - 1.9f - g, 1.0f, 1.0f, fine ? 8 : 4, conc, 5, false); mb.box(mid.x, mid.z, mid.y - 2, mid.y - 0.95f, hw - 0.8f, 0.9f, atan2f(sm.z, sm.x), conc, 5, conc, 5, true); if (cc) { Circ c = { mid.x, mid.z, 1.05f, mid.y - 2 }; cc->push_back(c); } }
        }
        if (fine && r.kind == RD_MOTORWAY && d.i == 5 && urbanW(bioAt(ox + mid.x, oz + mid.z)) > 0.3f) streetLamp(mb, mid.x - sm.x * (hw - 0.2f), mid.y, mid.z - sm.z * (hw - 0.2f), sm.x, sm.z, 0, lamps);
        if (r.kind == RD_SLIP && d.i == 1 && r.p[0].y - roadY(r.p[0].x, r.p[0].z) > 0.8f) {   // a slip road leaving the motorway: the green sign beside it
            vec3 p = mid + sm * (hw + 1.6f); float yw = atan2f(sm.z, sm.x), g = groundAtL(p.x, p.z); C3 post = col3(0.45f, 0.45f, 0.46f); for (int k = -1; k <= 1; k += 2) mb.prism(p + sm * (k * 1.6f) + V(0, tmin(g, p.y) - 0.5f - p.y, 0), 5.5f + p.y - tmin(g, p.y), 0.12f, 0.12f, 4, post, 12, false);
            mb.box(p.x, p.z, p.y + 3.0f, p.y + 5.4f, 2.4f, 0.08f, yw, col3(0.9f, 0.9f, 0.88f), 22, post, 12); vec3 f = p - dir * 0.1f; mb.box(f.x, f.z, p.y + 3.12f, p.y + 5.28f, 2.28f, 0.05f, yw, col3(0.05f, 0.34f, 0.2f), 22, post, 12);
        }
    }
    // POI buildings
    for (const Poi& p : pois) {
        float lx = (float)(p.x - ox), lz = (float)(p.z - oz);
        if (p.type == POI_GARAGE) { float gx = lx + 12, gz = lz + 14; if (gx >= 0 && gx < CHUNK && gz >= 0 && gz < CHUNK) garageBuilding(mb, gx, gz, footing(V(gx, 0, gz), 9, 7, 0), bx, lamps); }
        if (p.type == POI_VISTA && lx >= 0 && lx < CHUNK && lz >= 0 && lz < CHUNK) vistaSign(mb, lx + 4, p.y, lz + 4);
    }
    // ---- towns: whatever stands on each lot whose middle is in this chunk
    std::vector<float> lotY(lots.size(), NOY);   // each one's floor, for the details
    for (size_t li = 0; li < lots.size(); li++) {
        const Lot& l = *lots[li]; vec3 lc = V((float)(l.c.x - ox), 0, (float)(l.c.z - oz)); if (lc.x < 0 || lc.x >= CHUNK || lc.z < 0 || lc.z >= CHUNK) continue;
        u32 s = l.seed | 1; vec3 AX = V(cosf(l.yaw), 0, sinf(l.yaw)), AZ = V(-sinf(l.yaw), 0, cosf(l.yaw));   // along the street, and back from it
        // anything built between begin and end is turned to match the lot: mesh, collision boxes and lights alike
        size_t bn = 0, ln = 0; float cyaw = 0, floorY = 0; vec3 cpos = V(0, 0, 0);
        auto begin = [&](vec3 c, float yaw, float y) { floorY = y; mb.turn(c.x, c.z, yaw); cyaw = yaw; cpos = c; bn = cd.boxes.size(); ln = cd.lamps.size(); };
        auto end = [&]() { mb.unturn(); float c = cosf(cyaw), sn = sinf(cyaw); auto rot = [&](float& x, float& z) { float dx = x - cpos.x, dz = z - cpos.z; x = cpos.x + dx * c - dz * sn; z = cpos.z + dx * sn + dz * c; };
            for (size_t k = bn; k < cd.boxes.size(); k++) { Box2& q = cd.boxes[k]; float hx = (q.x1 - q.x0) * 0.5f, hz = (q.z1 - q.z0) * 0.5f, x = (q.x0 + q.x1) * 0.5f, z = (q.z0 + q.z1) * 0.5f; rot(x, z); q.x0 = x - hx; q.x1 = x + hx; q.z0 = z - hz; q.z1 = z + hz; q.c = c; q.s = sn; q.y0 = floorY; }
            for (size_t k = ln; k < cd.lamps.size(); k++) rot(cd.lamps[k].x, cd.lamps[k].z); };
        static const vec3 BOXC[5] = { {0.62f,0.2f,0.14f}, {0.15f,0.33f,0.5f}, {0.72f,0.5f,0.15f}, {0.2f,0.42f,0.3f}, {0.55f,0.55f,0.53f} };
        if (l.kind == LT_STORE) {   // a big shop at the back of the lot, its sign over the doors, and painted bays out front
            float bd = storeDepth(l); vec3 c = lc + AZ * (l.hz - bd); float y = footing(c, l.hx, bd, l.yaw); C3 wall = jitterC(FACADES[rnd32(s) % 6], s, 0.15f), trim = jitterC(BOXC[rnd32(s) % 5], s, 0.2f), roof = col3(0.26f, 0.26f, 0.27f);
            begin(c, l.yaw, y); mb.box(c.x, c.z, y - 3, y + l.h, l.hx, bd, 0, wall, 5, roof, 5); mb.box(c.x, c.z - bd - 0.6f, y + l.h - 1.7f, y + l.h + 0.5f, l.hx + 0.06f, 0.66f, 0, trim, 5, trim, 5, true); mb.quadN(V(c.x - l.hx * 0.7f, y + 0.1f, c.z - bd - 0.05f), V(c.x + l.hx * 0.7f, y + 0.1f, c.z - bd - 0.05f), V(c.x + l.hx * 0.7f, y + 3, c.z - bd - 0.05f), V(c.x - l.hx * 0.7f, y + 3, c.z - bd - 0.05f), V(0, 0, -1), col3(0.9f, 0.8f, 0.58f), 18);
            mb.box(c.x, c.z - bd - 1.3f, y + l.h - 1.4f, y + l.h + 0.1f, l.hx * 0.4f, 0.1f, 0, col3(1, 0.6f, 0.2f), 20, trim, 5); if (bx) { Box2 k = { c.x - l.hx, c.z - bd, c.x + l.hx, c.z + bd, y + l.h }; bx->push_back(k); } if (lamps) { Lamp k = { c.x, y + 4.5f, c.z - bd - 3, 1 }; lamps->push_back(k); } end();
            if (fine) { float z0 = -l.hz + 2, z1 = l.hz - 2 * bd - 6; int n = (int)(l.hx * 2 / 2.9f); for (int k = 0; k <= n; k++) for (int q = 0; q < 2; q++) { float u = -l.hx + 0.3f + k * 2.9f, v0 = q ? z1 - 4.6f : z0, v1 = q ? z1 : z0 + 4.6f; if (u > l.hx - 0.2f || (q && z1 - z0 < 14)) continue; if (!q && fabsf(u) < 4) continue;   /* a gap to drive in by */
                for (int g = 0; g < 4; g++) {   /* in short lengths, so the line follows the ground instead of dipping into it */
                    vec3 a = lc + AX * u + AZ * (v0 + (v1 - v0) * g * 0.25f), b2 = lc + AX * u + AZ * (v0 + (v1 - v0) * (g + 1) * 0.25f); a.y = groundAtL(a.x, a.z) + 0.13f; b2.y = groundAtL(b2.x, b2.z) + 0.13f; vec3 w = AX * 0.1f; mb.quadN(a - w, b2 - w, b2 + w, a + w, V(0, 1, 0), col3(0.85f, 0.85f, 0.82f), 24); } } }
        }
        else if (l.kind == LT_SILO) { float y = footing(lc, l.hx, l.hz, l.yaw); mb.prism(V(lc.x, y - 1, lc.z), l.h + 1, 2.7f, 2.7f, fine ? 12 : 6, col3(0.72f, 0.71f, 0.67f), 12, false); mb.prism(V(lc.x, y + l.h, lc.z), 1.6f, 2.8f, 0.3f, fine ? 12 : 6, col3(0.55f, 0.55f, 0.55f), 12, true); if (cc) { Circ c = { lc.x, lc.z, 2.7f }; cc->push_back(c); } }
        else { float y = footing(lc, l.hx, l.hz, l.yaw); lotY[li] = y; if (fine && l.kind == LT_HOUSE) steps(lc, l.hz, l.yaw, y); begin(lc, l.yaw, y);
            if (l.kind == LT_HOUSE) house(mb, lc.x, lc.z, y, l.hx, l.hz, 0, s, bx, !fine);
            else if (l.kind == LT_SHED) warehouse(mb, lc.x, lc.z, y, l.hx, l.hz, s, bx, !fine);
            else if (l.kind == LT_BOXES) { int n = 1 + (int)(rnd01(s) * 2.6f); for (int m = 0; m < n; m++) { C3 bc2 = jitterC(BOXC[rnd32(s) % 5], s, 0.15f); mb.box(lc.x, lc.z, y + m * 2.6f - (m ? 0 : 1), y + m * 2.6f + 2.55f, 6.1f, 1.22f, 0, bc2, 8, bc2, 5); } if (bx) { Box2 k = { lc.x - 6.1f, lc.z - 1.22f, lc.x + 6.1f, lc.z + 1.22f, y + n * 2.6f }; bx->push_back(k); } }
            else if (l.kind == LT_TOWER) tower(mb, lc.x, lc.z, y, l.hx, l.hz, l.h, s, bx, lamps, !fine);
            else { int wall = l.kind == LT_FLATS || rnd01(s) < 0.6f ? 21 : 6; tower(mb, lc.x, lc.z, y, l.hx, l.hz, l.h, s, bx, lamps, !fine, wall, l.kind == LT_SHOP ? 1.0f : 0.06f); }
            end(); }
    }
    // ---- trees in town: clumps in the parks and beside the motorways, back gardens in the suburbs, the odd one elsewhere
    if (urbanW(bioAt(ox + 80, oz + 80)) > 0 || !lots.empty()) for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
        u32 s = hash2(cx * 16 + i, cz * 16 + j, g_seed + 81) | 1; float lx = (i + rnd01(s)) * 10, lz = (j + rnd01(s)) * 10, r1 = rnd01(s), r2 = rnd01(s), sc = 0.8f + rnd01(s) * 0.6f; if (!fine && r2 * 7 - floorf(r2 * 7) > 0.5f) continue; if (r1 > 0.75f) continue;
        Bio b = bioAt(ox + lx, oz + lz); if (b.urban <= SUB_T) continue; Zone zn = townZone(ox + lx, oz + lz, b); float clump = smooth(0.42f, 0.6f, mapAt(MAP_GROVE, ox + lx, oz + lz, b.w)), dens = zn == Z_PARK ? 0.05f + 0.7f * clump : zn == Z_SUBURB ? 0.16f + 0.2f * clump : zn == Z_FLATS ? 0.12f : 0.03f; if (mwKeepOut(ox + lx, oz + lz)) dens = 0.45f * clump;
        if (r1 > dens || !roadClear(lx, lz, 2.5f)) continue; bool ok = true; for (const Lot* l : lots) if (inLot(*l, lx, lz, 1.6f)) { ok = false; break; } if (!ok) continue; float gy = groundAtL(lx, lz); if (gy < 1.2f) continue;
        plant(mb, pickTree(zn == Z_PARK || mwKeepOut(ox + lx, oz + lz) ? GROW_PARK : GROW_GARDEN, b, ox + lx, oz + lz, gy, (u32)(r2 * 65536)), lx, gy, lz, sc, cc);
    }
    // more of them where people live and in the parks: rows along both sides of the streets, and plenty between the houses.
    // Close up this waits until the drives, pools and parked cars are down and goes round them; far off nothing's in the way
    // what sort of place it is for planting: the zone, except that anywhere right by a house counts as suburb, whatever its block is zoned as
    auto leafy = [&](float x, float z) { Zone zn = townZone(ox + x, oz + z, bioAt(ox + x, oz + z)); if (zn == Z_PARK || zn == Z_SUBURB || zn == Z_FLATS) return zn; for (const Lot* l : lots) if ((l->kind == LT_HOUSE || l->kind == LT_FLATS) && inLot(*l, x, z, 13)) return l->kind == LT_HOUSE ? Z_SUBURB : Z_FLATS; return zn; };
    auto greenery = [&](auto freeAt) {
        if (urbanW(bioAt(ox + 80, oz + 80)) <= 0 && lots.empty()) return;
        auto spot = [&](float x, float z, float road, float lot, float gap) { if (x < 0 || x >= CHUNK || z < 0 || z >= CHUNK || !roadClear(x, z, road)) return false; for (const Lot* l : lots) if (inLot(*l, x, z, lot)) return false; return groundAtL(x, z) > 1.2f && freeAt(x, z, gap); };
        for (const RoadLine& r : lines) {
            if (!hasPavement(r.kind) || r.ring || isRaised(r.kind) || r.p.size() < 2) continue; float every = r.kind == RD_LANE ? 13.0f : 16.0f, next = every, acc = 0; int sort = pickTree(GROW_STREET, bioAt(r.p[0].x, r.p[0].z), r.p[0].x, r.p[0].z, 20, hash2((int)floor(r.p[0].x), (int)floor(r.p[0].z), g_seed + 650));   // a street keeps to one sort
            for (size_t k = 1; k < r.p.size(); k++) { float L = (float)dist2d(r.p[k - 1], r.p[k]); if (L < 1e-3f) continue; vec3 S = V(-(float)(r.p[k].z - r.p[k - 1].z) / L, 0, (float)(r.p[k].x - r.p[k - 1].x) / L);
                for (; next < acc + L; next += every) { DP p = mixDP(r.p[k - 1], r.p[k], (next - acc) / L); float px = (float)(p.x - ox), pz = (float)(p.z - oz); if (px < -20 || pz < -20 || px > CHUNK + 20 || pz > CHUNK + 20) continue; Bio b = bioAt(p.x, p.z); if (b.urban <= SUB_T) continue; 
                    for (int sd = -1; sd <= 1; sd += 2) { Zone zn = leafy(px + S.x * sd * (r.hw + 2), pz + S.z * sd * (r.hw + 2)); float share = zn == Z_PARK ? 0.85f : zn == Z_SUBURB ? 0.8f : zn == Z_FLATS ? 0.6f : 0; u32 s = hash2((int)floor(p.x * 4), (int)floor(p.z * 4), g_seed + 651 + sd) | 1; float roll = rnd01(s), sc = 0.72f + rnd01(s) * 0.35f, o = sd * (r.hw + 1.9f + rnd01(s) * 0.4f), x = px + S.x * o, z = pz + S.z * o; if (roll > share) continue;
                        bool ok = false; float x0 = x, z0 = z; for (float al : { 0.0f, 2.5f, -2.5f, 5.0f, -5.0f }) { x = x0 - S.z * al; z = z0 + S.x * al; if (spot(x, z, 1.2f, 0.8f, 0.7f)) { ok = true; break; } }   /* a drive or a lamp in the way: shuffle along a bit */
                        if (ok) plant(mb, sort, x, groundAtL(x, z), z, sc, cc); } }
                acc += L; } }
        const int GN = 20; const float gs = CHUNK / (float)GN;
        for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) { u32 s = hash2(cx * GN + i, cz * GN + j, g_seed + 654) | 1; float x = (i + rnd01(s)) * gs, z = (j + rnd01(s)) * gs, r1 = rnd01(s), r2 = rnd01(s), sc = 0.7f + rnd01(s) * 0.7f; if (r1 > 0.65f || (!fine && rnd01(s) > 0.6f)) continue;
            double wx = ox + x, wz = oz + z; Bio b = bioAt(wx, wz); if (b.urban <= SUB_T || mwKeepOut(wx, wz)) continue; Zone zn = leafy(x, z); float clump = smooth(0.38f, 0.6f, mapAt(MAP_GROVE, wx, wz, b.w)), dens = zn == Z_PARK ? 0.22f + 0.43f * clump : zn == Z_SUBURB ? 0.26f + 0.2f * clump : zn == Z_FLATS ? 0.16f : 0;
            if (r1 > dens || !spot(x, z, 2.5f, 1.8f, 1.8f)) continue; float gy = groundAtL(x, z); plant(mb, pickTree(zn == Z_PARK ? GROW_PARK : GROW_GARDEN, b, wx, wz, gy, (u32)(r2 * 65536)), x, gy, z, sc, cc); }
    };
    if (!fine) greenery([](float, float, float) { return true; });
    if (fine) for (const RoadLine& r : lines) {   // street lights along the pavement, one side then the other
        if (!hasPavement(r.kind) || r.ring) continue; float step2 = r.kind == RD_LANE ? 58.0f : 40.0f, next = 24, acc = 0; int sd = 1;
        for (size_t k = 1; k < r.p.size(); k++) { float L = (float)dist2d(r.p[k - 1], r.p[k]); while (next < acc + L) { DP p = mixDP(r.p[k - 1], r.p[k], (next - acc) / L); vec3 T = V((float)(r.p[k].x - r.p[k - 1].x) / L, 0, (float)(r.p[k].z - r.p[k - 1].z) / L), N = V(-T.z, 0, T.x) * (float)sd; next += step2; sd = -sd;
                vec3 l = V((float)(p.x - ox), 0, (float)(p.z - oz)) + N * (r.kind == RD_LANE ? r.hw + 0.7f : r.hw - 1.2f); if (l.x < 0 || l.x >= CHUNK || l.z < 0 || l.z >= CHUNK || !kerbClear(l.x, l.z, 0.4f)) continue; bool ok = true; for (const Lot* q : lots) if (inLot(*q, l.x, l.z, 0.2f)) { ok = false; break; } if (ok) streetLamp(mb, l.x, groundAtL(l.x, l.z), l.z, -N.x, -N.z, cc, lamps); }
            acc += L; }
    }
    // roundabout islands: a kerbed lawn with flowers round a fountain (or one big tree). A cul-de-sac's turning circle has a small one
    for (const Isle& isle : isles) {
        DP c = isle.c.p; float lx = isle.x, lz = isle.z; if (lx < 0 || lx >= CHUNK || lz < 0 || lz >= CHUNK) continue;
        int i = (int)floor(c.x), j = (int)floor(c.z); float ir = isle.ir, y = isle.y(lx, lz), big = ir > 13 ? 1.7f : 1.0f; u32 s = hash2(i, j, g_seed + 46) | 1; const int SG = 28;
        // the kerb and lawn follow the road's slope round the ring (towns are hilly)
        float ry[SG + 1]; for (int k = 0; k <= SG; k++) { float a = k * 2 * PI / SG; ry[k] = isle.y(lx + cosf(a) * ir, lz + sinf(a) * ir); }
        for (int k = 0; k < SG; k++) { float a0 = k * 2 * PI / SG, a1 = (k + 1) * 2 * PI / SG; vec3 p0 = V(lx + cosf(a0) * ir, 0, lz + sinf(a0) * ir), p1 = V(lx + cosf(a1) * ir, 0, lz + sinf(a1) * ir);
            vec3 nO = V(cosf((a0 + a1) / 2), 0, sinf((a0 + a1) / 2)); C3 kerb = col3(0.9f, 0.9f, 0.88f);
            mb.tri(V(p0.x, ry[k] - 0.5f, p0.z), V(p1.x, ry[k + 1] - 0.5f, p1.z), V(p1.x, ry[k + 1] + 0.22f, p1.z), nO, kerb, 5); mb.tri(V(p0.x, ry[k] - 0.5f, p0.z), V(p1.x, ry[k + 1] + 0.22f, p1.z), V(p0.x, ry[k] + 0.22f, p0.z), nO, kerb, 5);
            mb.tri(V(lx, y + 0.22f, lz), V(p1.x, ry[k + 1] + 0.22f, p1.z), V(p0.x, ry[k] + 0.22f, p0.z), V(0, 1, 0), col3(0.13f, 0.34f, 0.22f), 13); }
        if (cc) { Circ k = { lx, lz, ir }; cc->push_back(k); }
        static const vec3 FL[4] = { { 0.9f, 0.2f, 0.2f }, { 0.95f, 0.8f, 0.15f }, { 0.95f, 0.5f, 0.75f }, { 0.95f, 0.95f, 0.95f } };
        /* close by, two rings of real ones */ if (fine) for (int ring = 0; ring < 2; ring++) { u8 col = 0; int kind = pickFlower(FW_GARDEN, Bio(), 0, 0, 0, hash2(i, j, g_seed + 695 + ring) >> 3, col); float rr = ir * 0.68f + ring * 0.9f; int n = (int)(rr * 2 * PI / 0.85f); for (int k = 0; k < n; k++) { float a = (k + 0.5f * ring) * 2 * PI / n, px = lx + cosf(a) * rr, pz = lz + sinf(a) * rr; ChunkData::FlowerPt f = { px, isle.y(px, pz) + 0.2f, pz, 0, 0, (u8)kind, col, 5, 5, (u8)rnd32(s) }; cd.flowers.push_back(f); } }
        int nf = fine ? 0 : 4 * (big > 1 ? 2 : 1); for (int k = 0; k < nf; k++) { float a = k * 2 * PI / nf + rnd01(s) * 0.3f, rr = ir * (0.62f + rnd01(s) * 0.2f), px = lx + cosf(a) * rr, pz = lz + sinf(a) * rr; mb.blob(V(px, isle.y(px, pz) + 0.45f, pz), 0.7f, 0.45f, 0.7f, colv(FL[k % 4]), 15, s); }
        int sort = pickTree(GROW_STREET, bioAt(c.x, c.z), c.x, c.z, 20, hash2(i, j, g_seed + 48));
        if (big > 1) for (int k = 0; k < 5; k++) { float a = (k +rnd01(s) * 0.4f) * 2 * PI / 5, px = lx + cosf(a) * ir * 0.45f, pz = lz + sinf(a) * ir * 0.45f; plant(mb, sort, px, isle.y(px, pz) + 0.2f, pz, 0.6f + rnd01(s) * 0.25f, 0); }
        if (ir < 5) plant(mb, sort, lx, y + 0.2f, lz, 0.9f, 0);
        else if (hash2(i, j, g_seed + 47) % 3) {   // the fountain
            mb.prism(V(lx, y + 0.2f, lz), 0.6f, 3.2f, 3.2f, 16, col3(0.75f, 0.74f, 0.7f), 5, true);
            mb.prism(V(lx, y + 0.72f, lz), 0.02f, 2.9f, 2.9f, 16, col3(0.25f, 0.55f, 0.8f), 2, true);
            mb.prism(V(lx, y + 0.7f, lz), 1.8f, 0.35f, 0.25f, 8, col3(0.75f, 0.74f, 0.7f), 5, false);
            mb.prism(V(lx, y + 2.4f, lz), 0.35f, 0.4f, 1.3f, 12, col3(0.75f, 0.74f, 0.7f), 5, true);
            mb.prism(V(lx, y + 2.76f, lz), 0.9f, 0.5f, 0.0f, 8, col3(0.6f, 0.85f, 1.0f), 2, false);
        } else plant(mb, SP_PALM, lx, y + 0.2f, lz, 1.4f, 0);
    }
    // countryside scatter
    {
        float gstep = fine ? 9.0f : 22.0f; int gn = (int)(CHUNK / gstep);
        for (int j = 0; j < gn; j++) for (int i = 0; i < gn; i++) {
            float lx = (i + rnd01(rs)) * gstep, lz = (j + rnd01(rs)) * gstep; float r1 = rnd01(rs), r2 = rnd01(rs), sc = 0.8f + rnd01(rs) * 0.6f;
            double wx = ox + lx, wz = oz + lz; Bio b = bioAt(wx, wz); float uw = urbanW(b); if (uw > 0.3f) continue;
            float h = groundAtL(lx, lz); if (h < 1.2f) continue; float base = baseH(wx, wz, b);
            float grove = mapAt(MAP_GROVE, wx, wz, b.w), clump = smooth(0.4f, 0.62f, grove);   // trees gather in groves, with clearings between
            float dens = 0.01f + clump * 0.1f + b.forest * (0.12f + 0.75f * clump) + b.mount * (0.08f + 0.3f * clump); if (b.farm > 0.5f) dens *= 0.25f; if (b.desert > 0.5f) dens = 0.05f;
            float snowy = smooth(SNOWLINE - 40, SNOWLINE + 10, h); if (h > SNOWLINE + 30) dens *= 0.2f;
            float alp = smooth(base + 80, base + 170, h) * b.mount; dens *= 1 - alp * 0.8f;
            if (!fine) dens *= 0.6f;
            if (r1 > dens) { if (r2 < 0.02f + b.mount * 0.05f + b.desert * 0.04f && roadClear(lx, lz, 3)) rock(mb, lx, h, lz, 0.6f + rnd01(rs) * (fine ? 2.2f : 3.0f), b.desert > 0.5f ? V(0.66f, 0.42f, 0.3f) : V(0.48f, 0.46f, 0.43f), rs, cc); continue; }
            if (!roadClear(lx, lz, 2.5f)) continue;
            if (b.desert > 0.5f && r2 < 0.35f) { if (fine) cactus(mb, lx, h, lz, rs, cc); }
            else if (b.desert > 0.5f && r2 > 0.75f) rock(mb, lx, h, lz, 0.5f + rnd01(rs), V(0.62f, 0.45f, 0.32f), rs, cc);
            else { int sp = pickTree(GROW_WILD, b, wx, wz, h, (u32)(r2 * 65536)); if (snowy > 0.5f && sp != SP_DEAD) sp = SP_SNOWSPRUCE; plant(mb, sp, lx, h, lz, sc, cc); }
        }
        // the farm chosen earlier
        if (farm) { float lx = farmX, lz = farmZ;
            { float y = footing(V(lx, 0, lz), 6, 5, 0); if (fine) steps(V(lx, 0, lz), 5, 0, y); house(mb, lx, lz, y, 6, 5, 0, farmS, bx, !fine); if (bx) bx->back().y0 = y;
                float bxl = lx + 20, bzl = lz + 4; if (barn) { float by = footing(V(bxl, 0, bzl), 7, 5, 0); C3 red = col3(0.58f, 0.16f, 0.12f); mb.box(bxl, bzl, by - 1, by + 7, 7, 5, 0, red, 8, red, 8); mb.gable(bxl, bzl, by + 7, by + 11, 7, 5, false, col3(0.3f, 0.3f, 0.32f), 9, red, 8); if (bx) { Box2 b = { bxl - 7, bzl - 5, bxl + 7, bzl + 5, by + 11, 1, 0, by }; bx->push_back(b); }
                    if (fine && farmSilo) { mb.prism(V(bxl + 10, by - 0.5f, bzl - 2), 13, 2.6f, 2.6f, 10, col3(0.75f, 0.75f, 0.72f), 12, false); mb.prism(V(bxl + 10, by + 12.5f, bzl - 2), 2.2f, 2.7f, 0.3f, 10, col3(0.6f, 0.6f, 0.62f), 12, false); if (cc) { Circ c = { bxl + 10, bzl - 2, 2.6f }; cc->push_back(c); } } } }
        }
    }
    // ---- the small stuff (details.h). All of it is close-up only
    if (fine) {
        auto mineP = [&](vec3 p) { return p.x >= 0 && p.x < CHUNK && p.z >= 0 && p.z < CHUNK; };
        std::vector<Circ> taken;   // spots used so far that aren't solid
        auto freeAt = [&](float x, float z, float r) { for (const Circ& c : cd.circs) if (len2d(c.x - x, c.z - z) < c.r + r) return false; for (const Circ& c : taken) if (len2d(c.x - x, c.z - z) < c.r + r) return false; return true; };
        auto take = [&](float x, float z, float r) { Circ c = { x, z, r }; taken.push_back(c); };
        auto segClear = [&](float x, float z, float m) { for (const RSeg& s : segs) { float t; if (segDist(x, z, s, t) < s.hw + m) return false; } for (const Isle& k : isles) if (len2d(x - k.x, z - k.z) < k.R) return false; return true; };
        auto offLots = [&](float x, float z, float m, const Lot* self) { for (const Lot* l : lots) if (l != self && inLot(*l, x, z, m)) return false; return true; };
        auto offPads = [&](float x, float z, float m) { for (const Pad& p : pads) if (len2d(x - p.x, z - p.z) < p.r + m) return false; return true; };
        auto offRamps = [&](float x, float z) { for (const Ramp& r : ramps) { float s, t; rampLocal(r, x, z, s, t); if (s > -70 && s < r.len + 60 && fabsf(t) < 26) return false; } return true; };
        auto put = [&](vec3 p, float a, int kind, int dt) { Prop q = { p.x, p.y, p.z, -a, (u8)kind }; cd.props.push_back(q); detail(dt, p, V(sinf(a), 0, -cosf(a))); };   // a: turned the way MB::turn does, so it faces (sin a, -cos a)
        auto facing = [](vec3 f) { return atan2f(f.x, -f.z); };   // the turn that makes something face along f
        auto dice = [&](vec3 p, int salt) { return hash2((int)floor((ox + p.x) * 4), (int)floor((oz + p.z) * 4), g_seed + salt) | 1; };
        // every so often along a road: its surface there, the way it runs, its +90 degree side, how much it tilts, and how far along that is
        auto walk = [&](const RoadLine& r, float from, float every, auto fn) { float acc = 0, next = from; for (size_t k = 1; k < r.p.size(); k++) { const DP &a = r.p[k - 1], &b = r.p[k]; float L = (float)dist2d(a, b); if (L < 1e-3f) continue; vec3 T = V((float)(b.x - a.x) / L, 0, (float)(b.z - a.z) / L), S = V(-T.z, 0, T.x);
                while (next < acc + L) { float t = (next - acc) / L; fn(V((float)(a.x + (b.x - a.x) * t - ox), lerpf(a.y, b.y, t), (float)(a.z + (b.z - a.z) * t - oz)), T, S, r.tilt.empty() ? 0.0f : lerpf(r.tilt[k - 1], r.tilt[k], t), next); next += every; } acc += L; } };
        for (const RoadLine& r : lines) {
            if (r.ring || isRaised(r.kind)) continue; float total = (float)lineLen(r.p), hw = r.hw, edge = roadEdgeW(r.kind); if (total < 24) continue; u32 lineH = hash2((int)floor(r.p[0].x), (int)floor(r.p[0].z), g_seed + 620) | 1;
            if (hasPavement(r.kind)) {
                // stop signs, facing whoever comes up to the main road
                for (int e = 0; e < 2; e++) { float at = e ? r.stop1 : r.stop0; if (at <= 0 || at > total * 0.45f) continue; walk(r, e ? total - at : at, 1e9f, [&](vec3 p, vec3 T, vec3 S, float tl, float) { float o = (e ? 1.0f : -1.0f) * (hw - edge + 0.55f); vec3 q = p + S * o + V(0, 0.046f + tl * o, 0); if (!mineP(q) || !kerbClear(q.x, q.z, 0.3f) || !freeAt(q.x, q.z, 0.8f)) return; put(q, facing(e ? -T : T), PR_STOP, DT_STOP); take(q.x, q.z, 0.4f); }); }
                // the street's name, across from the stop sign
                for (int e = 0; e < 2; e++) { float at = e ? r.stop1 : r.stop0; if (at <= 0 || at > total * 0.45f || (lineH >> (9 + e)) % 3 == 0) continue; walk(r, e ? total - at : at, 1e9f, [&](vec3 p, vec3 T, vec3 S, float tl, float) { float o = (e ? -1.0f : 1.0f) * (hw - edge + 0.7f); vec3 q = p + S * o + V(0, 0.046f + tl * o, 0); if (!mineP(q) || !kerbClear(q.x, q.z, 0.35f) || !freeAt(q.x, q.z, 0.8f)) return; u32 s = dice(q, 627); vec3 f = e ? -T : T; mb.turn(q.x, q.z, facing(f)); nameSign(mb, q.x, q.z, q.y, s); mb.unturn(); Circ c = { q.x, q.z, 0.06f, q.y + 3 }; cd.circs.push_back(c); take(q.x, q.z, 0.4f); detail(DT_NAMES, q, f); }); }
                // speed limits, on the right as you drive in
                if (total > 110) for (int e = 0; e < 2; e++) { if ((lineH >> (12 + e * 2)) % 5 > 1) continue; walk(r, e ? total - 42 : 42, 1e9f, [&](vec3 p, vec3 T, vec3 S, float tl, float) { float o = (e ? -1.0f : 1.0f) * (hw - edge + 0.55f); vec3 q = p + S * o + V(0, 0.046f + tl * o, 0); if (!mineP(q) || !kerbClear(q.x, q.z, 0.3f) || !freeAt(q.x, q.z, 0.8f)) return; put(q, facing(e ? T : -T), PR_SPEED, DT_SPEED); take(q.x, q.z, 0.4f); }); }
                // a piece of a main road dug up at the kerb, coned off, with a barrier facing the traffic
                if (r.kind == RD_AVENUE && total > 150 && (lineH >> 17) % 6 == 0) { float sd = (lineH >> 21) & 1 ? 1.0f : -1.0f, w0 = hw - edge, at0 = total * 0.42f; bool any = false; vec3 mid = V(0, 0, 0), way = V(1, 0, 0);
                    static const float CA[9] = { -5.0f, -3.4f, -1.8f, 0.5f, 3.0f, 5.5f, 8.0f, 9.6f, 10.8f }, CO[9] = { 0.2f, 0.8f, 1.4f, 1.75f, 1.75f, 1.75f, 1.75f, 1.2f, 0.4f };   /* along it, and how far out from the kerb */
                    for (int k = 0; k < 9; k++) walk(r, at0 + CA[k] * sd, 1e9f, [&](vec3 p, vec3, vec3 S, float tl, float) { float o = sd * (w0 - CO[k]); vec3 q = p + S * o + V(0, 0.06f + tl * o, 0); if (!mineP(q)) return; Prop c = { q.x, q.y, q.z, 0, PR_CONE }; cd.props.push_back(c); any = true; });
                    walk(r, at0 + 0.2f * sd, 1e9f, [&](vec3 p, vec3 T, vec3 S, float tl, float) { float o = sd * (w0 - 0.95f); vec3 q = p + S * o + V(0, 0.06f + tl * o, 0); way = T * -sd; mid = q; if (mineP(q)) put(q, facing(T * -sd), PR_BLOCK, DT_WORKS); });
                    for (int k = 0; k < 6; k++) walk(r, at0 + (1.6f + k * 1.05f) * sd, 1e9f, [&](vec3 p, vec3 T, vec3 S, float tl, float) { auto P = [&](float a, float out, float up) { float o = sd * (w0 - out); return p + T * a + S * o + V(0, up + tl * o, 0); }; vec3 q = P(0, 0.8f, 0); if (!mineP(q)) return; u32 s = dice(q, 628); mb.quadN(P(-0.53f, 0.3f, 0.071f), P(0.53f, 0.3f, 0.071f), P(0.53f, 1.3f, 0.071f), P(-0.53f, 1.3f, 0.071f), V(0, 1, 0), jitterC(V(0.2f, 0.14f, 0.09f), s, 0.3f), 13); if (k == 2 || k == 4) mb.blob(P(0, 0.75f, 0.1f), 0.6f, 0.45f, 0.5f, jitterC(V(0.25f, 0.18f, 0.12f), s, 0.3f), 17, s); }); (void)any; (void)mid; (void)way; }
                // a bus stop on some stretches of avenue, a phone booth on some corners
                if (r.kind != RD_LANE && total > 60) { float roll = rnd01(lineH), sd = rnd01(lineH) < 0.5f ? -1.0f : 1.0f, at = total * (0.35f + 0.3f * rnd01(lineH)); bool bus = r.kind == RD_AVENUE ? roll < 0.45f : roll < 0.1f, phone = !bus && roll < 0.42f;
                    if (bus || phone) walk(r, at, 1e9f, [&](vec3 p, vec3, vec3 S, float tl, float) { float o = sd * (hw - (bus ? 0.85f : 0.7f)), rad = bus ? 2.6f : 0.6f; vec3 q = p + S * o + V(0, 0.046f + tl * o, 0); if (!mineP(q) || !offPads(q.x, q.z, 3)) return; if (urbanW(bioAt(ox + q.x, oz + q.z)) < 0.9f || !freeAt(q.x, q.z, rad)) return; float a = facing(S * -sd), c = cosf(a), sn = sinf(a);
                            for (int k = -2; k <= 2; k++) for (int w = -1; w <= 1; w += 2) { float u = k * rad * 0.5f, v = w * (bus ? 0.6f : 0.5f); if (!kerbClear(q.x + u * c - v * sn, q.z + u * sn + v * c, 0.15f)) return; }
                            u32 s = dice(q, 621); mb.turn(q.x, q.z, a); if (bus) busShelter(mb, q.x, q.z, q.y, s); else phoneBooth(mb, q.x, q.z, q.y); mb.unturn(); Box2 b = bus ? Box2{ q.x - 1.75f, q.z + 0.38f, q.x + 1.75f, q.z + 0.56f, q.y + 2.5f } : Box2{ q.x - 0.47f, q.z - 0.47f, q.x + 0.47f, q.z + 0.47f, q.y + 2.5f };
                            if (bus) { float mx = 0, mz = 0.47f; float dx = mx * c - mz * sn, dz = mx * sn + mz * c - mz; b.x0 += dx; b.x1 += dx; b.z0 += dz; b.z1 += dz; } b.c = c; b.s = sn; cd.boxes.push_back(b); take(q.x, q.z, rad); Lamp l = { q.x, q.y + 2.2f, q.z, 0 }; if (!bus) cd.lamps.push_back(l); detail(bus ? DT_BUS : DT_PHONE, q, S * -sd); }); }
                // what stands along the pavement depends on the part of town
                walk(r, 9, 7.5f, [&](vec3 p, vec3, vec3 S, float tl, float at) { if (at < tmax(r.skip0, 12.0f) || at > total - tmax(r.skip1, 12.0f) || p.x < -12 || p.z < -12 || p.x > CHUNK + 12 || p.z > CHUNK + 12) return; Bio b = bioAt(ox + p.x, oz + p.z); if (urbanW(b) < 0.9f) return; Zone zn = townZone(ox + p.x, oz + p.z, b);
                    for (int sd = -1; sd <= 1; sd += 2) { u32 s = dice(p, 622 + sd); float roll = rnd01(s), kerb = hw - edge + 0.5f, back = hw - 0.55f; int kind = -1, dt = 0; float o = kerb;
                        auto pick = [&](float share, int k, int d, float off) { if (kind >= 0) return; if (roll < share) { kind = k; dt = d; o = off; } else roll -= share; }; if (r.kind == RD_LANE) kerb = back = hw - 0.6f;
                        if (zn == Z_DOWNTOWN || zn == Z_SHOPS) { pick(0.32f, PR_METER, DT_METER, kerb); pick(0.07f, PR_HYDRANT, DT_HYDRANT, kerb); pick(0.11f, PR_BIN, DT_BIN, kerb); pick(0.06f, PR_MAIL, DT_MAIL, kerb); pick(0.1f, PR_BENCH, DT_BENCH, back); pick(0.05f, PR_NEWS, DT_NEWS, kerb); pick(0.09f, PR_COUNT, DT_PLANTER, back - 0.25f); pick(0.05f, PR_BAGS, DT_BAGS, kerb); }
                        else if (zn == Z_FLATS) { pick(0.09f, PR_BAGS, DT_BAGS, kerb); pick(0.03f, PR_NEWS, DT_NEWS, kerb); pick(0.07f, PR_HYDRANT, DT_HYDRANT, kerb); pick(0.1f, PR_BIN, DT_BIN, kerb); pick(0.05f, PR_MAIL, DT_MAIL, kerb); pick(0.07f, PR_BENCH, DT_BENCH, back); } else if (zn == Z_PARK) { pick(0.22f, PR_BENCH, DT_BENCH, back); pick(0.1f, PR_BIN, DT_BIN, back); }
                        else { pick(0.05f, PR_HYDRANT, DT_HYDRANT, kerb); pick(0.03f, PR_MAIL, DT_MAIL, kerb); pick(zn == Z_WORKS ? 0.05f : 0.01f, PR_BIN, DT_BIN, kerb); } if (kind < 0) continue;
                        vec3 q = p + S * (o * sd) + V(0, 0.046f + tl * o * sd, 0); if (!mineP(q) || !kerbClear(q.x, q.z, kind == PR_BENCH ? 0.9f : 0.3f) || !freeAt(q.x, q.z, kind == PR_BENCH ? 1.3f : 0.7f)) continue;
                        if (kind == PR_COUNT) { if (!kerbClear(q.x, q.z, 0.75f)) continue; planter(mb, q.x, q.z, q.y, s); Circ c = { q.x, q.z, 0.58f, q.y + 0.8f }; cd.circs.push_back(c); detail(dt, q, S * (float)-sd); continue; }   /* too heavy to knock over */
                        put(q, facing(S * (float)-sd), kind, dt); take(q.x, q.z, 0.4f); } });
            } else if (r.kind == RD_COUNTRY) {
                // guard rails round the outside of bends and along drops, and signs to say which way a bend goes
                { std::vector<float> sa(r.p.size(), 0.0f); for (size_t k = 1; k < r.p.size(); k++) sa[k] = sa[k - 1] + (float)dist2d(r.p[k], r.p[k - 1]);
                    auto spot = [&](float s, vec3& p, vec3& T, float& tl) { size_t k = std::upper_bound(sa.begin(), sa.end(), s) - sa.begin(); k = tmin(tmax(k, (size_t)1), r.p.size() - 1); float l = tmax(sa[k] - sa[k - 1], 0.01f), t = clampf((s - sa[k - 1]) / l, 0, 1); const DP &a = r.p[k - 1], &b = r.p[k]; p = V((float)(a.x + (b.x - a.x) * t - ox), lerpf(a.y, b.y, t), (float)(a.z + (b.z - a.z) * t - oz)); T = V((float)(b.x - a.x) / l, 0, (float)(b.z - a.z) / l); tl = r.tilt.empty() ? 0.0f : lerpf(r.tilt[k - 1], r.tilt[k], t); };
                    auto turnAt = [&](float s) { vec3 p, a, b; float tl; spot(s - 14, p, a, tl); spot(s + 14, p, b, tl); return atan2f(a.x * b.z - a.z * b.x, a.x * b.x + a.z * b.z); };   /* over 28 m; more than 0 turns toward the +90 degree side */
                    auto sign = [&](float s, float side, float dir, int kind) { if (s < 22 || s > total - 22) return; vec3 p, T; float tl; spot(s, p, T, tl); vec3 S = V(-T.z, 0, T.x), q = p + S * (side * (hw + 1.5f)); if (!mineP(q) || !segClear(q.x, q.z, 1) || !offRamps(q.x, q.z) || !freeAt(q.x, q.z, 0.6f)) return; q.y = groundAtL(q.x, q.z); if (q.y < 0.8f) return; put(q, facing(T * -dir), kind, kind == PR_SPEED2 ? DT_SPEED : DT_BEND); take(q.x, q.z, 0.4f); };   /* dir: which way the traffic it's for is going */
                    if (total > 160) for (int e = 0; e < 2; e++) if ((lineH >> (12 + e * 2)) % 5 < 3) sign(e ? total - 55 : 55, e ? -1.0f : 1.0f, e ? -1.0f : 1.0f, PR_SPEED2);
                    float was = 0, last[2] = { -1e9f, -1e9f }; int nth = 0; const float ST = 3; for (float s = 24; s < total - 24; s += ST, nth++) { float tn = turnAt(s); bool hard = fabsf(tn) > 0.42f; if (hard && was == 0) { sign(s - 40, 1, 1, PR_CURVE); } if (!hard && was != 0) sign(s + 40, -1, -1, PR_CURVE); was = hard ? tn : 0;
                        if (hard && nth % 4 == 0) { float out = tn > 0 ? -1.0f : 1.0f, dir = nth % 8 ? 1.0f : -1.0f; sign(s, out, dir, (tn > 0) == (dir > 0) ? PR_CHEVR : PR_CHEVL); }
                        for (int k = 0; k < 2; k++) { float side = k ? 1.0f : -1.0f; vec3 p, T, p1, T1; float tl, tl1; spot(s, p, T, tl); vec3 S = V(-T.z, 0, T.x); if (p.x < -12 || p.z < -12 || p.x > CHUNK + 12 || p.z > CHUNK + 12) continue; bool bend = fabsf(tn) > 0.26f && (tn > 0) == (side < 0); if (bend) last[k] = s; if (!bend && s - last[k] > 9) { vec3 f = p + S * (side * (hw + 9)); if (terrainH(f.x, f.z) > p.y - 3.0f) continue; }   /* it runs on a little past the bend */
                            spot(s + ST, p1, T1, tl1); vec3 S1 = V(-T1.z, 0, T1.x); float o = side * (hw + 0.45f); vec3 a = p + S * o + V(0, tl * side * hw, 0), b = p1 + S1 * o + V(0, tl1 * side * hw, 0); if (!mineP(a) || !segClear(a.x, a.z, 0.3f) || !segClear(b.x, b.z, 0.3f) || !offRamps(a.x, a.z) || !offPads(a.x, a.z, 0) || !offLots(a.x, a.z, 0.5f, 0)) continue;
                            guardRail(mb, a, b, norm(S + S1) * side, true); Wall w = { a.x, a.z, b.x, b.z, a.y }; cd.walls.push_back(w); detail(DT_GUARD, a, norm(S + S1) * -side); } } }
                // power lines: a row of poles down one side
                if (total > 90 && rnd01(lineH) < 0.65f) { float sd = rnd01(lineH) < 0.5f ? -1.0f : 1.0f; struct Pole { vec3 p, S; bool ok; }; std::vector<Pole> po;
                    walk(r, 14, 42, [&](vec3 p, vec3, vec3 S, float, float) { Pole q = { p + S * (sd * (hw + 4.6f)), S, false }; if (q.p.x > -46 && q.p.z > -46 && q.p.x < CHUNK + 46 && q.p.z < CHUNK + 46) { q.p.y = terrainH(q.p.x, q.p.z); q.ok = q.p.y > 0.8f && segClear(q.p.x, q.p.z, 2) && offPads(q.p.x, q.p.z, 0) && urbanW(bioAt(ox + q.p.x, oz + q.p.z)) < 0.2f; } po.push_back(q); });
                    for (size_t k = 0; k < po.size(); k++) { if (!po[k].ok || !mineP(po[k].p)) continue; const Pole& q = po[k]; C3 wood = col3(0.3f, 0.22f, 0.15f); vec3 top = q.p + V(0, 8.7f, 0), foot = V(q.p.x, tmin(groundAtL(q.p.x, q.p.z), q.p.y) - 0.6f, q.p.z); beam(mb, foot, top, 0.16f, 0.11f, 6, wood, 16, true); vec3 arm = q.p + V(0, 8.1f, 0); beam(mb, arm - q.S * 1.15f, arm + q.S * 1.15f, 0.08f, 0.08f, 4, wood, 16, true); for (int w = -1; w <= 1; w++) mb.prism(arm + q.S * (w * 1.0f) + V(0, 0.05f, 0), 0.2f, 0.06f, 0.04f, 5, col3(0.55f, 0.62f, 0.6f), 13, true);
                        Circ c = { q.p.x, q.p.z, 0.17f, top.y }; cd.circs.push_back(c); detail(DT_WIRES, q.p, q.S * -sd); if (k + 1 >= po.size() || !po[k + 1].ok) continue; vec3 a = arm, b = po[k + 1].p + V(0, 8.1f, 0); bool under = false; for (int w = 1; w < 6 && !under; w++) { vec3 m = a + (b - a) * (w / 6.0f); for (const RSeg& s : segs) { float t; if (isRaised(s.kind) && segDist(m.x, m.z, s, t) < s.hw + 2) { under = true; break; } } } if (under) continue;
                        for (int w = -1; w <= 1; w++) wire(mb, a + q.S * (w * 1.0f) + V(0, 0.24f, 0), b + po[k + 1].S * (w * 1.0f) + V(0, 0.24f, 0), 0.8f); } }
                // a hoarding, turned toward whoever drives up to it
                if (total > 130 && rnd01(lineH) < 0.6f) { float sd = rnd01(lineH) < 0.5f ? -1.0f : 1.0f, at = total * (0.3f + 0.4f * rnd01(lineH)); walk(r, at, 1e9f, [&](vec3 p, vec3 T, vec3 S, float, float) { vec3 q = p + S * (sd * (hw + 10.5f)); if (!mineP(q) || !segClear(q.x, q.z, 5.5f) || !offRamps(q.x, q.z) || !offPads(q.x, q.z, 6) || !offLots(q.x, q.z, 6, 0) || !freeAt(q.x, q.z, 4.8f)) return; if (urbanW(bioAt(ox + q.x, oz + q.z)) > 0.5f || (farm && len2d(q.x - farmX - 13, q.z - farmZ) < 30)) return;
                        vec3 f = norm(T * -sd - S * (sd * 0.4f)); float a = facing(f), c = cosf(a), sn = sinf(a), hi = -1e9f, lo = 1e9f; for (int k = -1; k <= 1; k++) { float g = groundAtL(q.x + c * 2.9f * k, q.z + sn * 2.9f * k); hi = tmax(hi, g); lo = tmin(lo, g); } if (lo < 1.2f || hi - lo > 2.0f) return; u32 s = dice(q, 625); mb.turn(q.x, q.z, a); billboard(mb, q.x, q.z, hi, s); mb.unturn();
                        for (int k = -1; k <= 1; k++) { Circ z = { q.x + c * 2.9f * k, q.z + sn * 2.9f * k, 0.25f, hi + 6 }; cd.circs.push_back(z); } take(q.x, q.z, 4.5f); Lamp l = { q.x + f.x * 2.5f, hi + 2.6f, q.z + f.z * 2.5f, 0 }; cd.lamps.push_back(l); detail(DT_BOARD, V(q.x, hi, q.z), f); }); }
                // post and rail along the fields
                { int sect = -999; bool on2[2] = {}; walk(r, 10, 3, [&](vec3 p, vec3 T, vec3 S, float, float at) { if (at > total - 10 || p.x < -10 || p.z < -10 || p.x > CHUNK + 10 || p.z > CHUNK + 10) return; int q = (int)(at / 84); if (q != sect) { sect = q; Bio b = bioAt(ox + p.x, oz + p.z); u32 s = hash2((int)lineH, q, g_seed + 626) | 1; bool f = b.farm > 0.42f && urbanW(b) < 0.05f; on2[0] = f && rnd01(s) < 0.6f; on2[1] = f && rnd01(s) < 0.6f; }
                    for (int k = 0; k < 2; k++) { if (!on2[k]) continue; vec3 o = p + S * ((k ? 1.0f : -1.0f) * (hw + 2.7f)); if (!mineP(o) || !segClear(o.x, o.z, 2.2f) || !offPads(o.x, o.z, 2) || !offRamps(o.x, o.z) || !freeAt(o.x, o.z, 0.5f)) continue; o.y = groundAtL(o.x, o.z); if (o.y < 1.2f) continue; put(o, facing(S * (k ? -1.0f : 1.0f)), PR_RAIL, DT_RAIL); } (void)T; }); }
            }
        }
        // ---- round the buildings
        auto plantFlowers = [&](vec3 p, int kind, u8 color, int n, float grass, u32 seed) { ChunkData::FlowerPt f = { p.x, p.y, p.z, (i8)clampf((groundAtL(p.x + 0.6f, p.z) - p.y) / 0.6f * 64, -127, 127), (i8)clampf((groundAtL(p.x, p.z + 0.6f) - p.y) / 0.6f * 64, -127, 127), (u8)kind, color, (u8)n, (u8)(grass * 100), (u8)seed }; cd.flowers.push_back(f); };
        for (size_t li = 0; li < lots.size(); li++) {
            const Lot& l = *lots[li]; vec3 lc = V((float)(l.c.x - ox), 0, (float)(l.c.z - oz)); if (!mineP(lc)) continue; u32 s = (l.seed ^ 0x5bd1e995u) | 1; vec3 AX = V(cosf(l.yaw), 0, sinf(l.yaw)), AZ = V(-sinf(l.yaw), 0, cosf(l.yaw)); float fl = lotY[li];
            auto at = [&](float u, float v, float up) { vec3 p = lc + AX * u + AZ * v; p.y = groundAtL(p.x, p.z) + up; return p; };
            // a car standing on the ground at (u, v), nose to or from the street
            auto park = [&](float u, float v) { float f = rnd01(s) < 0.6f ? 1.0f : -1.0f; vec3 a = at(u, v - 1.3f, 0), b = at(u, v + 1.3f, 0), c = at(u - 0.8f, v, 0), d = at(u + 0.8f, v, 0), o = (a + b + c + d) * 0.25f; if (!freeAt(o.x, o.z, 1.6f) || !roadClear(o.x, o.z, 2.3f)) return false; vec3 B = norm(b - a) * f, U0 = norm(cross(B, (d - c) * f)); if (U0.y < 0) U0 = -U0; vec3 Rt = norm(cross(U0, B)); o.y = tmax(o.y, tmax((a.y + b.y) * 0.5f, (c.y + d.y) * 0.5f)) + 0.04f;
                parkedCar(mb, o, Rt, U0, B, s); Box2 k = { o.x - 0.88f, o.z - 2.2f, o.x + 0.88f, o.z + 2.2f, o.y + 1.3f, cosf(l.yaw), sinf(l.yaw) }; cd.boxes.push_back(k); take(o.x, o.z, 2.3f); detail(DT_CARS, o, AZ * -1.0f); return true; };
            if (l.kind == LT_STORE) {   // the same bays the lines were painted for
                float z0 = -l.hz + 2, z1 = l.hz - 2 * storeDepth(l) - 6; int n = (int)(l.hx * 2 / 2.9f), got = 0; for (int q = 0; q < 2; q++) for (int k = 0; k < n; k++) { float u = -l.hx + 0.3f + (k + 0.5f) * 2.9f; if (q && z1 - z0 < 14) continue; if (u > l.hx - 1.5f || (!q && fabsf(u) < 5.5f)) continue; if (rnd01(s) < 0.36f && got < 9 && park(u, q ? z1 - 2.3f : z0 + 2.4f)) got++; }
                continue; }
            if (fl == NOY) continue;
            // bushes and flowers along the front, either side of the door, and often down the sides
            auto beds = [&]() { u32 g = (l.seed ^ 0x2545f491u) | 1; u8 fcol = 0; int flower = pickFlower(FW_GARDEN, Bio(), 0, 0, 0, rnd32(g) >> 3, fcol); bool sides = rnd01(g) < 0.6f; int nth = 0, kindA = pickBush(BED_GARDEN, Bio(), 0, 0, 0, rnd32(g) >> 8), kindB = pickBush(BED_GARDEN, Bio(), 0, 0, 0, rnd32(g) >> 8);   // two kinds to a house, two of one to one of the other
                auto one = [&](float u, float v) { float roll = rnd01(g), size = 0.75f + rnd01(g) * 0.3f; vec3 p = at(u, v, 0); if (roll < 0.15f || p.y < 1.2f || !roadClear(p.x, p.z, 0.5f) || !offLots(p.x, p.z, 0.5f, &l) || !freeAt(p.x, p.z, 0.5f)) return; if (roll < 0.5f) plantFlowers(p, flower, fcol, flower == FL_SUNFLOWER ? 2 : 6, 0.1f, rnd32(g) >> 5); else bush(mb, nth++ % 3 == 2 ? kindB : kindA, p, size, g); };
                for (float u = -l.hx + 0.5f; u < l.hx - 0.3f; u += 1.15f) if (fabsf(u) > 1.3f) one(u, -l.hz - 0.8f); if (sides) for (int sd = -1; sd <= 1; sd += 2) for (float v = -l.hz + 0.6f; v < l.hz; v += 1.5f) one(sd * (l.hx + 0.8f), v); };
            if (l.kind == LT_FLATS) beds();
            if (l.kind == LT_HOUSE) {
                auto gapAt = [&](float u, float v) { vec3 p = lc + AX * u + AZ * v; float g = 1e9f; for (const RSeg& q : segs) { if (isRaised(q.kind)) continue; float t; g = tmin(g, segDist(p.x, p.z, q, t) - q.hw); } return g; };   // from here to the pavement
                auto strip = [&](float u, float w, C3 col) { float v = -l.hz - 0.3f, far_ = v; while (far_ > -l.hz - 13 && gapAt(u - w, far_ - 0.5f) > 0.05f && gapAt(u + w, far_ - 0.5f) > 0.05f) far_ -= 0.5f; if (far_ < -l.hz - 12.5f || v - far_ < 2) return 0.0f; int n = (int)ceilf((v - far_) / 0.8f);
                    for (int k = 0; k < n; k++) { float v0 = lerpf(v, far_, k / (float)n), v1 = lerpf(v, far_, (k + 1) / (float)n); int m = w > 1 ? 2 : 1; for (int j = 0; j < m; j++) { float u0 = u - w + 2 * w * j / m, u1 = u - w + 2 * w * (j + 1) / m; mb.quadN(at(u0, v0, 0.07f), at(u1, v0, 0.07f), at(u1, v1, 0.07f), at(u0, v1, 0.07f), V(0, 1, 0), col, 5); } vec3 p = at(u, (v0 + v1) * 0.5f, 0); take(p.x, p.z, w); } return v - far_; };
                float set = strip(0, 0.55f, col3(0.56f, 0.54f, 0.5f)), ud = (rnd01(s) < 0.5f ? -1.0f : 1.0f) * (l.hx - 1.5f); bool drive = set > 4.9f && rnd01(s) < 0.6f; if (drive) { std::vector<Circ> was; was.swap(taken); float dl = strip(ud, 1.3f, col3(0.5f, 0.49f, 0.47f)); std::vector<Circ> mineC; mineC.swap(taken); taken.swap(was);
                    if (dl > 0) { detail(DT_DRIVE, at(ud, -l.hz - 3, 0), AZ * -1.0f); if (dl > 5 && rnd01(s) < 0.6f) park(ud, -l.hz - 2.85f); for (const Circ& c : mineC) taken.push_back(c); } else drive = false; }
                if (set > 3) { vec3 mbx = at(1.15f, -l.hz - set + 0.1f, 0); if (rnd01(s) < 0.8f && roadClear(mbx.x, mbx.z, 0.1f) && freeAt(mbx.x, mbx.z, 0.15f)) { put(mbx, facing(AZ * -1.0f), PR_HBOX, DT_MAIL); }
                    float roll = rnd01(s), v = -l.hz - set + 0.35f; C3 leaf = jitterC(V(0.12f, 0.27f, 0.13f), s, 0.25f); if (roll < 0.62f) for (int k = -4; k <= 4; k++) { float u = k * 1.9f; if (k == 0 || fabsf(u) > l.hx + 1.2f || (drive && fabsf(u - ud) < 2.35f)) continue; vec3 p = at(u, v, 0); if (!roadClear(p.x, p.z, 0.15f) || !offLots(p.x, p.z, 0.8f, &l) || !freeAt(p.x, p.z, 0.45f)) continue;
                        if (roll < 0.38f) put(p, facing(AZ * -1.0f), PR_FENCE, DT_FENCE); else { mb.box(p.x, p.z, p.y - 0.5f, p.y + 0.85f + 0.15f * rnd01(s), 0.96f, 0.32f, l.yaw, leaf, 15, dimC(leaf, 1.2f), 15); detail(DT_FENCE, p, AZ * -1.0f); } } }
                if (rnd01(s) < 0.3f) {   // a pool out the back, if there's level room for it
                    float v = l.hz + 4.2f; bool ok = true; float lo = 1e9f, hi = -1e9f; for (int k = 0; k < 9 && ok; k++) { vec3 p = at(((k % 3) - 1) * 3.6f, v + ((k / 3) - 1) * 2.4f, 0); lo = tmin(lo, p.y); hi = tmax(hi, p.y); ok = roadClear(p.x, p.z, 1) && offLots(p.x, p.z, 0.6f, &l) && freeAt(p.x, p.z, 0.8f); } if (ok && lo > 1.2f && hi - lo < 1.3f) { vec3 p = lc + AZ * v; mb.box(p.x, p.z, lo - 0.6f, hi + 0.12f, 3.5f, 2.3f, l.yaw, col3(0.72f, 0.69f, 0.62f), 5, col3(0.72f, 0.69f, 0.62f), 5); float y = hi + 0.15f; auto W = [&](float a, float b) { vec3 q = p + AX * a + AZ * b; q.y = y; return q; }; mb.quadN(W(-2.7f, -1.5f), W(2.7f, -1.5f), W(2.7f, 1.5f), W(-2.7f, 1.5f), V(0, 1, 0), col3(0.16f, 0.6f, 0.68f), 10);
                        take(p.x - AX.x * 1.7f, p.z - AX.z * 1.7f, 2.9f); take(p.x + AX.x * 1.7f, p.z + AX.z * 1.7f, 2.9f); detail(DT_POOL, V(p.x, hi, p.z), AZ); } }
                beds(); if (rnd01(s) < 0.5f) { C3 leaf = jitterC(V(0.12f, 0.27f, 0.13f), s, 0.25f); float h = 1.1f + rnd01(s) * 0.5f, v = l.hz + 8.2f; for (int k = -4; k <= 4; k++) { vec3 p = at(k * 1.9f, v, 0); if (fabsf(k * 1.9f) > l.hx + 2.5f || p.y < 1.2f || !roadClear(p.x, p.z, 1.2f) || !offLots(p.x, p.z, 1.6f, &l) || !freeAt(p.x, p.z, 0.9f)) continue; mb.box(p.x, p.z, p.y - 0.5f, p.y + h, 0.96f, 0.36f, l.yaw, leaf, 15, dimC(leaf, 1.2f), 15); take(p.x, p.z, 0.85f); } }   // a hedge across the bottom of the garden
                continue; }
            if (l.kind != LT_FLATS && l.kind != LT_SHOP && l.kind != LT_TOWER) continue; mb.turn(lc.x, lc.z, l.yaw);
            if (l.kind == LT_SHOP && rnd01(s) < 0.75f) { awning(mb, lc.x, lc.z - l.hz, fl, l.hx * (0.6f + 0.3f * rnd01(s)), s); detail(DT_AWNING, V(lc.x - AZ.x * l.hz, fl, lc.z - AZ.z * l.hz), AZ * -1.0f); }
            if (l.h > 8.5f && l.h < 34 && ((l.kind == LT_FLATS && rnd01(s) < 0.55f) || (l.kind == LT_SHOP && rnd01(s) < 0.3f))) { float u = l.hx * 0.45f * (rnd01(s) < 0.5f ? -1.0f : 1.0f); if (l.kind == LT_FLATS) { fireEscape(mb, lc.x + u, lc.z - l.hz, fl, l.h); vec3 p = lc + AX * u - AZ * l.hz; p.y = fl + 4; detail(DT_ESCAPE, p, AZ * -1.0f); } }
            if (l.h > 9 && l.h < 45 && rnd01(s) < 0.4f) { /* in a corner, clear of the air conditioning */ float u = tmax(l.hx - 2.2f, 0.0f) * (rnd01(s) < 0.5f ? -1.0f : 1.0f), v = tmax(l.hz - 2.2f, 0.0f) * (rnd01(s) < 0.5f ? -1.0f : 1.0f); waterTank(mb, lc.x + u, lc.z + v, fl + l.h + 1.1f, s); vec3 p = lc + AX * u + AZ * v; p.y = fl + l.h; detail(DT_TANK, p, AZ * -1.0f); }
            mb.unturn();
        }
        greenery(freeAt);
        // ---- out in the country
        Bio bc =bioAt(ox + 80, oz + 80); u32 ds = hash2(cx, cz, g_seed + 640) | 1; bool country = urbanW(bc) < 0.1f; auto farOff = [&](float x, float z) { return !farm || len2d(x - farmX - 13, z - farmZ) > 34; };
        if (country && bc.farm > 0.42f) for (int what = 0; what < 2; what++) { if (rnd01(ds) > (what ? 0.35f : 0.2f)) continue; for (int k = 0; k < 6; k++) { float x = 12 + rnd01(ds) * 136, z = 12 + rnd01(ds) * 136, yaw = rnd01(ds) * 2 * PI, y = groundAtL(x, z); if (y < 1.5f || !roadClear(x, z, what ? 4.0f : 9.0f) || !farOff(x, z) || !offLots(x, z, 4, 0) || !freeAt(x, z, what ? 1.5f : 4.0f)) continue; vec3 p = V(x, y, z);
                if (what) put(p, yaw, PR_SCARE, DT_MILL); else { float h = 8 + rnd01(ds) * 3; windpump(mb, p, h, yaw); Mover m = { x + sinf(yaw) * 0.35f, y + h + 0.15f, z - cosf(yaw) * 0.35f, yaw, MV_WHEEL }; cd.movers.push_back(m); Circ c = { x, z, 1.5f, y + h }; cd.circs.push_back(c); take(x + 1.9f, z, 1.3f); detail(DT_MILL, p, V(sinf(yaw), 0, -cosf(yaw))); } take(x, z, 2); break; } }
        if (country && bc.forest > 0.35f) { int n = (int)(rnd01(ds) * 5); for (int k = 0; k < n; k++) { float x = 8 + rnd01(ds) * 144, z = 8 + rnd01(ds) * 144, a = rnd01(ds) * PI, L = 1.6f + rnd01(ds) * 1.2f, r = 0.24f + rnd01(ds) * 0.16f; if (!roadClear(x, z, 4) || !freeAt(x, z, 2.4f) || groundAtL(x, z) < 1.5f || !offLots(x, z, 3, 0)) continue; C3 bark = jitterC(V(0.32f, 0.22f, 0.14f), ds, 0.25f), cut = col3(0.68f, 0.52f, 0.33f); vec3 d = V(cosf(a), 0, sinf(a)), A = V(x, 0, z) - d * L, B = V(x, 0, z) + d * L; A.y = groundAtL(A.x, A.z) + r * 0.75f; B.y = groundAtL(B.x, B.z) + r * 0.75f; float my = groundAtL(x, z) + r * 0.5f - (A.y + B.y) * 0.5f; if (my > 0) { A.y += my; B.y += my; }
                    beam(mb, A, B, r, r * 0.8f, 8, bark, 16); vec3 ax = norm(B - A); beam(mb, A - ax * 0.02f, A, r * 0.98f, r * 0.98f, 8, cut, 13, true); beam(mb, B, B + ax * 0.02f, r * 0.78f, r * 0.78f, 8, cut, 13, true); for (int q = -1; q <= 1; q++) { Circ c = { x + d.x * L * 0.75f * q, z + d.z * L * 0.75f * q, r + 0.1f, tmax(A.y, B.y) + r }; cd.circs.push_back(c); }
                    vec3 st = V(x, 0, z) - d * (L + 1.3f); st.y = groundAtL(st.x, st.z); if (roadClear(st.x, st.z, 2) && freeAt(st.x, st.z, 0.5f)) { mb.prism(st - V(0, 0.4f, 0), 0.85f, r * 1.5f, r * 1.15f, 8, bark, 16, false); mb.prism(st + V(0, 0.44f, 0), 0.02f, r * 1.13f, r * 1.13f, 8, cut, 13, true); Circ c = { st.x, st.z, r * 1.4f, st.y + 0.5f }; cd.circs.push_back(c); } detail(DT_LOGS, V(x, A.y, z), V(-d.z, 0, d.x)); } }
        if (cd.hasWater) for (int k = 0; k < 5; k++) { float x = 10 + rnd01(ds) * 140, z = 10 + rnd01(ds) * 140, yaw = rnd01(ds) * 2 * PI, roll = rnd01(ds); if (roll > 0.16f || groundAtL(x, z) > -3.5f || !segClear(x, z, 9)) continue; Mover m = { x, 0, z, yaw, (u8)(roll < 0.09f ? MV_BOAT : MV_BUOY) }; cd.movers.push_back(m); Circ c = { x, z, 1.4f, 2 }; cd.circs.push_back(c); if (m.kind == MV_BOAT) detail(DT_BOAT, V(x, 0, z), V(cosf(yaw), 0, sinf(yaw))); }
        // bushes wherever the ground is green, and dry tufts in the desert
        { u8 zg[8][8] = {}; if (!country) for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) zg[j][i] = (u8)leafy(i * 20.0f + 10, j * 20.0f + 10);
            const int GN = 38; const float gs = CHUNK / (float)GN; for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) { float x = (i + rnd01(ds)) * gs, z = (j + rnd01(ds)) * gs, r1 = rnd01(ds), r2 = rnd01(ds); u32 s = rnd32(ds) | 1; double wx = ox + x, wz = oz + z; float fi = x / step + 1, fj = z / step + 1; int a = (int)fi, b = (int)fj; float fx = fi - a, fz = fj - b; int k = b * G + a;
                float dr = lerpf(lerpf(rd[k], rd[k + 1], fx), lerpf(rd[k + G], rd[k + G + 1], fx), fz); if (dr < 0.9f) continue; int sf = sfg[(b + (fz > 0.5f)) * G + a + (fx > 0.5f)]; bool sand = sf == SF_SAND && bc.desert > 0.5f; if (sf != SF_GRASS && !sand) continue; float patch = vnoise(wx / 23.0, wz / 23.0, g_seed + 641), dens = country ? (bc.farm > 0.5f ? 0.12f + (dr < 5 ? 0.4f : 0.0f) : 0.25f + 0.55f * patch) : 0.16f; int zn = country ? Z_WILD : zg[tmin((int)(z / 20), 7)][tmin((int)(x / 20), 7)]; bool pk = zn == Z_PARK, hm = zn == Z_SUBURB || zn == Z_FLATS; if (pk) dens = 0.4f + 0.35f * patch; else if (hm) dens = 0.36f; if (sand) dens = 0.07f; if (r1 > dens) continue;
                float y = groundAtL(x, z); if (y < 1.3f || !freeAt(x, z, 0.25f)) continue; bool in = false; for (const Lot* l : lots) if (inLot(*l, x, z, 0.4f)) { in = true; break; } if (in || !segClear(x, z, 0.3f) || !offPads(x, z, 0)) continue; vec3 gc = colg[k], p = V(x, y, z); C3 leaf = jitterC(sand ? V(0.5f, 0.45f, 0.25f) : gc * 1.12f, s, 0.25f);
                float thick = smooth(0.5f, 0.75f, vnoise(wx / 19.0, wz / 19.0, g_seed + 670));   // thickets
                bool bushy = r2 < (sand ? 0.35f : pk ? 0.08f + 0.3f * thick : hm ? 0.15f : !country ? 0.03f : (bc.forest > 0.5f ? 0.06f : 0.02f) + 0.14f * thick); if (bushy) { bush(mb, pickBush(pk || hm ? BED_PARK : BED_WILD, bc, wx, wz, y, rnd32(s) >> 8), p, 0.85f + rnd01(s) * (hm ? 0.35f : 0.7f), s); } else if (sand) tuft(mb, p, 0.3f + rnd01(s) * 0.3f, leaf, s); } }
        // the grass itself: short on the lawns, longer in the parks, long in the meadows and longest in the wheat fields.
        // First everything standing on the ground is marked off on a one-metre grid, then it's sown on what's left
        { const int M = (int)CHUNK; std::vector<u8> no(M * M, 0); auto mark = [&](float x, float z, float r, auto hit) { for (int j = tmax(0, (int)(z - r)); j <= tmin(M - 1, (int)(z + r)); j++) for (int i = tmax(0, (int)(x - r)); i <= tmin(M - 1, (int)(x + r)); i++) if (hit(i + 0.5f, j + 0.5f)) no[j * M + i] = 1; };
            for (const Circ& c : cd.circs) if (c.r > 0.6f) mark(c.x, c.z, c.r + 0.6f, [&](float x, float z) { return len2d(x - c.x, z - c.z) < c.r + 0.6f; });
            for (const Circ& c : taken) if (c.r > 0.5f && c.r < 4) mark(c.x, c.z, c.r + 0.7f, [&](float x, float z) { return len2d(x - c.x, z - c.z) < c.r + 0.7f; });
            for (const Pad& c : pads) mark(c.x, c.z, c.r + 0.6f, [&](float x, float z) { return len2d(x - c.x, z - c.z) < c.r + 0.6f; });
            for (const Isle& c : isles) mark(c.x, c.z, c.R + 0.6f, [&](float x, float z) { return len2d(x - c.x, z - c.z) < c.R + 0.6f; });
            for (const Lot* l : lots) mark((float)(l->c.x - ox), (float)(l->c.z - oz), len2d(l->hx, l->hz) + 1, [&](float x, float z) { return inLot(*l, x, z, 0.75f); });
            for (const Ramp& r : ramps) mark(r.x + r.dx * r.len * 0.5f, r.z + r.dz * r.len * 0.5f, r.len + r.wid, [&](float x, float z) { float s, t; rampLocal(r, x, z, s, t); return s > -1 && s < r.len + 1.5f && fabsf(t) < r.wid * 0.5f + RAMP_TAPER + 0.8f; });
            u8 zn8[20][20] = {}; if (!country) for (int j = 0; j < 20; j++) for (int i = 0; i < 20; i++) zn8[j][i] = (u8)leafy(i * 8.0f + 4, j * 8.0f + 4);
            u32 s = hash2(cx, cz, g_seed + 680) | 1; cd.grass.reserve(12000);
            for (int cj = 0; cj < 20; cj++) for (int ci = 0; ci < 20; ci++) { cd.grassAt[cj * 20 + ci] = (u32)cd.grass.size(); int zn = country ? Z_WILD : zn8[cj][ci]; double mx = ox + ci * 8 + 4, mz = oz + cj * 8 + 4; float tall = zn == Z_PARK ? 0.24f + 0.24f * vnoise(mx / 23.0, mz / 23.0, g_seed + 681) : country ? 0.26f + 0.34f * vnoise(mx / 31.0, mz / 31.0, g_seed + 681) : 0.18f;
                for (int j = cj * 8; j < cj * 8 + 8; j++) for (int i = ci * 8; i < ci * 8 + 8; i++) { u32 roll = rnd32(s); if (no[j * M + i]) continue; float x = i + 0.2f + 0.6f * ((roll >> 8) & 255) / 255.0f, z = j + 0.2f + 0.6f * ((roll >> 16) & 255) / 255.0f, fi = x / step + 1, fj = z / step + 1; int a = (int)fi, b = (int)fj; float fx = fi - a, fz = fj - b; int k = b * G + a;
                    float dr = lerpf(lerpf(rd[k], rd[k + 1], fx), lerpf(rd[k + G], rd[k + G + 1], fx), fz); if (dr < 0.95f || sfg[(b + (fz > 0.5f)) * G + a + (fx > 0.5f)] != SF_GRASS) continue; float y = groundAtL(x, z); if (y < 1.6f || (dr < 6 && !segClear(x, z, 0.75f))) continue;
                    vec3 c = mix(mix(colg[k], colg[k + 1], fx), mix(colg[k + G], colg[k + G + 1], fx), fz); float h = tall; if (country && bc.farm > 0.4f) h = c.x > 0.64f ? 0.7f : 0.24f; h *= 0.85f + 0.3f * (roll >> 24) / 255.0f; C3 q = colv(c);
                    GrassP g = { x, y, z, (i8)clampf((groundAtL(x + 0.6f, z) - y) / 0.6f * 64, -127, 127), (i8)clampf((groundAtL(x, z + 0.6f) - y) / 0.6f * 64, -127, 127), (u8)(h * 100), q.r, q.g, q.b, (u8)rnd32(s) }; cd.grass.push_back(g); } }
            cd.grassAt[400] = (u32)cd.grass.size(); cd.grass.shrink_to_fit();
            // and the flowers: in drifts through the meadows, parks and woods, a few on the lawns, poppies along the field edges, and now and then a whole field of sunflowers
            const int FN = 72; const float fs = CHUNK / (float)FN; s = hash2(cx, cz, g_seed + 690) | 1;
            for (int j = 0; j < FN; j++) for (int i = 0; i < FN; i++) { float x = (i + rnd01(s)) * fs, z = (j + rnd01(s)) * fs, r = rnd01(s); u32 roll = rnd32(s) >> 2; if (no[tmin(M - 1, (int)z) * M + tmin(M - 1, (int)x)]) continue; double wx = ox + x, wz = oz + z; float fi = x / step + 1, fj = z / step + 1; int a = (int)fi, b = (int)fj; float fx = fi - a, fz = fj - b; int k = b * G + a;
                float dr = lerpf(lerpf(rd[k], rd[k + 1], fx), lerpf(rd[k + G], rd[k + G + 1], fx), fz); if (dr < 1.3f) continue; int sf = sfg[(b + (fz > 0.5f)) * G + a + (fx > 0.5f)]; bool sand = sf == SF_SAND && bc.desert > 0.5f; if (sf != SF_GRASS && !sand) continue;
                int zn = country ? Z_WILD : zn8[tmin(19, (int)(z / 8))][tmin(19, (int)(x / 8))]; bool pk = zn == Z_PARK, hm = zn == Z_SUBURB || zn == Z_FLATS, farmland = country && bc.farm > 0.4f; float drift = smooth(0.5f, 0.7f, vnoise(wx / 27.0, wz / 27.0, g_seed + 642)); vec3 gc = colg[k]; bool wheat = farmland && gc.x > 0.64f;
                bool sunny = farmland && gc.y > 0.57f && gc.x < 0.52f && hash2((int)floor(wx / 400), (int)floor(wz / 400), g_seed + 694) % 2 == 0;
                float share = sunny ? 0.8f : sand ? 0.16f * drift : pk ? 0.05f + 0.6f * drift : hm ? 0.03f + 0.12f * drift : wheat ? 0.02f : farmland ? (dr < 7 ? 0.35f : 0.02f) : country ? 0.02f + (bc.mount > 0.3f ? 0.3f : 0.6f) * drift : 0; if (r > share) continue;
                float y = groundAtL(x, z); if (y < 1.6f || (dr < 6 && !segClear(x, z, 0.9f))) continue;
                float grass = sand ? 0 : pk ? 0.24f + 0.24f * vnoise(wx / 23.0, wz / 23.0, g_seed + 681) : wheat ? 0.7f : farmland ? 0.24f : country ? 0.26f + 0.34f * vnoise(wx / 31.0, wz / 31.0, g_seed + 681) : 0.18f;
                u8 color = 0; int kind = sunny ? FL_SUNFLOWER : hm && roll % 3 ? (roll % 2 ? FL_DAISY : FL_DANDELION) : pickFlower(pk || hm ? FW_PARK : FW_WILD, bc, wx, wz, y, roll, color); plantFlowers(V(x, y, z), kind, color, kind == FL_SUNFLOWER ? 3 : 4 + roll / 7 % 4, grass, roll >> 9); if (roll % 16 == 0) detail(DT_FLOWERS, V(x, y, z), V(1, 0, 0)); } }
    }
    // ---- knockable props (fine level only; the game draws and simulates them)
    if (fine) {
        u32 ps = hash2(cx, cz, g_seed + 515) | 1; std::vector<Prop>& pr = cd.props;
        auto add = [&](float x, float z, float y, int kind) { if (x < 1 || z < 1 || x > CHUNK - 1 || z > CHUNK - 1) return; Prop p = { x, y, z, rnd01(ps) * 2 * PI, (u8)kind }; pr.push_back(p); };
        for (const Ramp& r : ramps) {   // cone lanes into each ramp, hay bales by the lip
            float hw = r.wid * 0.5f + RAMP_TAPER + 0.7f;
            for (int k = 0; k < 5; k++) for (int sd = -1; sd <= 1; sd += 2) { float s = -RUNUP + 1.5f + k * 3.0f, t = sd * hw; float x = r.x + r.dx * s - r.dz * t, z = r.z + r.dz * s + r.dx * t; add(x, z, groundAtL(x, z), PR_CONE); }
            for (int sd = -1; sd <= 1; sd += 2) { float s = r.len - 1.5f, t = sd * (hw + 1.3f); float x = r.x + r.dx * s - r.dz * t, z = r.z + r.dz * s + r.dx * t; add(x, z, groundAtL(x, z), r.kind == RP_TABLE ? PR_BARREL : PR_HAY); }
        }
        Bio bc = bioAt(ox + 80, oz + 80);
        if (bc.farm > 0.5f && urbanW(bc) < 0.1f) {   // round bales out in the fields
            int nc = (int)(rnd01(ps) * 3);
            for (int c = 0; c < nc; c++) { float x = 20 + rnd01(ps) * 120, z = 20 + rnd01(ps) * 120; if (!roadClear(x, z, 6)) continue; int n = 3 + (int)(rnd01(ps) * 4);
                for (int k = 0; k < n; k++) { float bx2 = x + (k % 3) * 2.1f, bz2 = z + (k / 3) * 2.3f; if (roadClear(bx2, bz2, 2)) add(bx2, bz2, groundAtL(bx2, bz2), PR_HAY); } }
        }
        if (bc.desert > 0.5f && rnd01(ps) < 0.3f) { float x = 20 + rnd01(ps) * 120, z = 20 + rnd01(ps) * 120; if (roadClear(x, z, 4)) for (int k = 0; k < 5; k++) { float bx2 = x + rnd01(ps) * 4, bz2 = z + rnd01(ps) * 4; add(bx2, bz2, groundAtL(bx2, bz2), PR_BARREL); } }
        if (!mine.empty() && rnd01(ps) < 0.16f) {   // road works: a row of cones down the edge of a lane, a barrel at the head
            const RSeg& s = mine[(size_t)(rnd01(ps) * mine.size()) % mine.size()]; float L = len2d(s.bx - s.ax, s.bz - s.az);
            if (L > 30 && !isRaised(s.kind)) { float dx = (s.bx - s.ax) / L, dz = (s.bz - s.az) / L, sd = rnd01(ps) < 0.5f ? -1.0f : 1.0f, off = s.hw - roadEdgeW(s.kind) - 0.6f, t0 = rnd01(ps) * (L - 26);
                for (int k = 0; k < 7; k++) { float tt = t0 + k * 4.0f, x = s.ax + dx * tt - dz * off * sd, z = s.az + dz * tt + dx * off * sd; add(x, z, lerpf(s.ay, s.by, tt / L) + 0.06f, k == 0 ? PR_BARREL : PR_CONE); } }
        }
    }
    t_spr = 0;
}

// ------------------------------------------------------------------ streaming: workers build chunks, the main thread uploads them
struct Chunk { int cx, cz, lod; GpuMesh mesh; ChunkData* data; };
struct World {
    static const int FINE_R = 2, COARSE_R = 8;
    std::unordered_map<u64, Chunk> chunks;
    std::unordered_map<u64, MapTile> tiles;    // the explored map
    std::unordered_set<u64> explored;
    // job system
    struct Job { int cx, cz, lod; u32 gen; };
    std::vector<Job> jobs; std::vector<ChunkData*> done; std::unordered_set<u64> pendingFine, pendingCoarse, pendingTile;
    std::mutex mx; std::condition_variable cv, idle; int active = 0; std::vector<std::thread> threads; std::atomic<bool> quit; std::atomic<int> pcx, pcz; u32 gen;
    Renderer* R;
    void start(Renderer* r, int most = 6) {
        R = r; quit = false; gen = 1; pcx = pcz = 0; int n = (int)std::thread::hardware_concurrency(); n = tmax(1, tmin(n - 1, most));
        for (int i = 0; i < n; i++) threads.push_back(std::thread([this]() { work(); }));
        LOG("world: %d worker threads", n);
    }
    void stop() { { std::lock_guard<std::mutex> l(mx); quit = true; } cv.notify_all(); for (auto& t : threads) t.join(); threads.clear(); }
    void work() {
        while (true) {
            Job j;
            { std::unique_lock<std::mutex> l(mx); cv.wait(l, [this]() { return quit || !jobs.empty(); }); if (quit) return;
              int bi = 0; float bd = 1e9f; int px = pcx, pz = pcz; for (size_t i = 0; i < jobs.size(); i++) { float d = (float)((jobs[i].cx - px) * (jobs[i].cx - px) + (jobs[i].cz - pz) * (jobs[i].cz - pz)) + (jobs[i].lod == 0 ? -6.0f : 0) + (jobs[i].lod == 2 ? 40.0f : 0); if (d < bd) { bd = d; bi = (int)i; } }
              j = jobs[bi]; jobs[bi] = jobs.back(); jobs.pop_back(); active++; }
            ChunkData* cd = new ChunkData(); cd->cx = j.cx; cd->cz = j.cz; cd->lod = j.lod; cd->gen = j.gen;
            if (j.lod == 2) { cd->lod = 0; buildChunk(*cd); cd->lod = 2; cd->verts.clear(); cd->verts.shrink_to_fit(); }
            else buildChunk(*cd);
            { std::lock_guard<std::mutex> l(mx); done.push_back(cd); active--; } idle.notify_all();
        }
    }
    // drop the queue and wait for the chunks being built right now. Call before changing g_seed: half a chunk from each of two worlds crashes
    void settle() { std::unique_lock<std::mutex> l(mx); jobs.clear(); idle.wait(l, [this]() { return active == 0; }); }
    void enqueue(int cx, int cz, int lod) { Job j = { cx, cz, lod, gen }; { std::lock_guard<std::mutex> l(mx); jobs.push_back(j); } cv.notify_one(); }
    void clearAll() {
        { std::lock_guard<std::mutex> l(mx); jobs.clear(); for (ChunkData* d : done) delete d; done.clear(); gen++; }
        for (auto& kv : chunks) { R->retire(kv.second.mesh); delete kv.second.data; } chunks.clear(); pendingFine.clear(); pendingCoarse.clear(); pendingTile.clear(); tiles.clear(); explored.clear();
    }
    void requestTile(u64 k) { if (tiles.count(k) || pendingTile.count(k)) return; pendingTile.insert(k); enqueue(ckx(k), ckz(k), 2); }
    // keep the right chunks loaded around (px,pz); returns how many fine chunks near the player are still missing
    int update(double px, double pz, int maxUploads) {
        int cx = (int)floor(px / CHUNK), cz = (int)floor(pz / CHUNK); pcx = cx; pcz = cz;
        // collect finished work
        std::vector<ChunkData*> got; { std::lock_guard<std::mutex> l(mx); size_t keep = 0; std::sort(done.begin(), done.end(), [&](ChunkData* a, ChunkData* b) { return (a->lod == 0) > (b->lod == 0); });
            for (size_t i = 0; i < done.size(); i++) { if ((int)got.size() < maxUploads || done[i]->lod == 2) got.push_back(done[i]); else done[keep++] = done[i]; } done.resize(keep); }
        for (ChunkData* d : got) {
            u64 k = ckey(d->cx, d->cz);
            if (d->gen != gen) { delete d; continue; }
            if (d->lod == 2) { pendingTile.erase(k); tiles[k] = d->tile; delete d; continue; }
            (d->lod == 0 ? pendingFine : pendingCoarse).erase(k);
            int dist = tmax(abs(d->cx - cx), abs(d->cz - cz)); if (dist > COARSE_R + 1) { delete d; continue; }
            if (d->lod == 0) { tiles[k] = d->tile; if (dist <= 1) explored.insert(k); }
            auto it = chunks.find(k);
            if (it != chunks.end()) { if (it->second.lod == 0 && d->lod == 1 && dist <= FINE_R) { delete d; continue; } R->retire(it->second.mesh); delete it->second.data; chunks.erase(it); }
            Chunk c; c.cx = d->cx; c.cz = d->cz; c.lod = d->lod; c.mesh = R->upload(d->verts); d->verts.clear(); d->verts.shrink_to_fit(); c.data = d; chunks[k] = c;
        }
        // drop far chunks
        for (auto it = chunks.begin(); it != chunks.end();) { int dx = it->second.cx - cx, dz = it->second.cz - cz; if (dx * dx + dz * dz > (COARSE_R + 2) * (COARSE_R + 2)) { R->retire(it->second.mesh); delete it->second.data; it = chunks.erase(it); } else ++it; }
        // ask for what's missing
        int missing = 0;
        for (int dz = -COARSE_R; dz <= COARSE_R; dz++) for (int dx = -COARSE_R; dx <= COARSE_R; dx++) {
            if (dx * dx + dz * dz > COARSE_R * COARSE_R + 1) continue;
            int x = cx + dx, z = cz + dz; u64 k = ckey(x, z); int want = (abs(dx) <= FINE_R && abs(dz) <= FINE_R) ? 0 : 1;
            auto it = chunks.find(k); bool have = it != chunks.end() && (it->second.lod == want || (want == 1 && it->second.lod == 0));
            if (have) continue; if (want == 0 && abs(dx) <= 1 && abs(dz) <= 1) missing++;
            if (want == 0) { if (!pendingFine.count(k)) { pendingFine.insert(k); enqueue(x, z, 0); } }
            else if (!pendingCoarse.count(k) && it == chunks.end()) { pendingCoarse.insert(k); enqueue(x, z, 1); }
        }
        // a fine chunk that has fallen back into the coarse ring can stay until it's swapped
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) explored.insert(ckey(cx + dx, cz + dz));
        return missing;
    }
    const ChunkData* fineAt(double x, double z) const { int cx = (int)floor(x / CHUNK), cz = (int)floor(z / CHUNK); auto it = chunks.find(ckey(cx, cz)); if (it == chunks.end() || it->second.lod != 0) return 0; return it->second.data; }
};

// ground under a world point: height, normal, surface. Exact on roads, the mesh's own triangles elsewhere.
struct GroundHit { float h; vec3 n; int surf; bool road; };
static float gridH(const ChunkData* c, float lx, float lz) {
    const float st = (float)CHUNK / FINE_N; float fi = clampf(lx / st, 0, FINE_N - 0.0001f), fj = clampf(lz / st, 0, FINE_N - 0.0001f); int i = (int)fi, j = (int)fj; float fx = fi - i, fz = fj - j; const int S = FINE_N + 1;
    float h00 = c->hgrid[j * S + i], h10 = c->hgrid[j * S + i + 1], h01 = c->hgrid[(j + 1) * S + i], h11 = c->hgrid[(j + 1) * S + i + 1];
    return fx > fz ? h00 + (h10 - h00) * fx + (h11 - h10) * fz : h00 + (h11 - h01) * fx + (h01 - h00) * fz;
}
// the road surface at a point, for something at height y: the highest one that isn't a bridge overhead. Where several overlap
// at that level (a junction) it runs smoothly from one to the next, each counting for less toward its own edges, so there's
// never a ledge to hit
static bool roadAt(const ChunkData* c, float lx, float lz, float y, float& h, vec3& n) {
    int bi = (int)clampf(floorf(lx / 20), 0, 7), bj = (int)clampf(floorf(lz / 20), 0, 7); float top = -1e9f; const std::vector<u16>& bk = c->bucket[bj * 8 + bi]; struct On { const RSeg* s; float t, y, in; } on[24]; int m = 0;
    for (u16 k : bk) { On o; o.s = &c->segs[k]; if (!segPatch(lx, lz, *o.s, o.t, o.y, o.in) || (isRaised(o.s->kind) && o.y > y + 1.2f)) continue; top = tmax(top, o.y); if (m < 24) on[m++] = o; }
    if (!m) return false; float sw = 0, sy = 0; vec3 sn = V(0, 0, 0);
    for (int k = 0; k < m; k++) { const RSeg& s = *on[k].s; if (on[k].y < top - 1.0f) continue; float w = tmin(on[k].in, 2.0f) + 0.001f; sw += w; sy += w * on[k].y;
        float L = tmax(len2d(s.bx - s.ax, s.bz - s.az), 0.01f); vec3 dir = V((s.bx - s.ax) / L, 0, (s.bz - s.az) / L); sn = sn + (V(0, 1, 0) - dir * ((s.by - s.ay) / L) - V(-dir.z, 0, dir.x) * lerpf(s.ca, s.cb, on[k].t)) * w; }
    h = sy / sw + 0.06f; n = norm(sn); return true;
}
// y: the height of whatever is asking, which decides between a bridge and what's under it. Leave it out for street level
static float g_farRoad = NOY;   // the road height under the distant car being moved, from its route, where the chunk isn't loaded in full
static bool groundAt(const World& w, double x, double z, GroundHit& g, float y = NOY) {
    const ChunkData* c = w.fineAt(x, z);
    if (!c) { g.h = (g_farRoad != NOY ? g_farRoad : roadY(x, z)) + 0.06f; g.n = V(0, 1, 0); g.surf = SF_ROAD; g.road = true; return false; }
    float lx = (float)(x - c->cx * (double)CHUNK), lz = (float)(z - c->cz * (double)CHUNK);
    if (y == NOY) y = roadY(x, z) + 2;
    if (roadAt(c, lx, lz, y, g.h, g.n)) { g.surf = SF_ROAD; g.road = true; return true; }
    g.road = false; float e = 0.6f; g.h = gridH(c, lx, lz);
    float hx = gridH(c, tmin(lx + e, (float)CHUNK - 0.01f), lz) - gridH(c, tmax(lx - e, 0.0f), lz), hz = gridH(c, lx, tmin(lz + e, (float)CHUNK - 0.01f)) - gridH(c, lx, tmax(lz - e, 0.0f));
    g.n = norm(V(-hx, 2 * e, -hz));
    const float st = (float)CHUNK / FINE_N; int i = (int)clampf(floorf(lx / st + 0.5f), 0, FINE_N), j = (int)clampf(floorf(lz / st + 0.5f), 0, FINE_N); g.surf = c->surf[j * (FINE_N + 1) + i];
    if (!c->ramps.empty()) {   // on a ramp: its own height, and a normal from the combined surface
        float rh = rampTop(c->ramps, lx, lz);
        if (rh > g.h) {
            auto H = [&](float x, float z) { return tmax(gridH(c, clampf(x, 0, CHUNK - 0.01f), clampf(z, 0, CHUNK - 0.01f)), rampTop(c->ramps, x, z)); };
            float e2 = 0.3f; g.h = rh; g.n = norm(V(-(H(lx + e2, lz) - H(lx - e2, lz)), 2 * e2, -(H(lx, lz + e2) - H(lx, lz - e2)))); g.surf = SF_CONCRETE; g.road = true;
        }
    }
    return true;
}
