// scene.h - the scene file and everything derived from it.
// A scene has floors (levels at an elevation, each with its own floor-plan image), and on each floor rooms traced from the
// plan, doors (open passages or RE-style transition doors, optionally linked to a door elsewhere, e.g. stairs), windows,
// boxes (props), lights, cameras with switch zones, and the spawn. Every object has a name and a free-text description.
// Units are metres. x runs east, z runs south (down the floor plan), y is up. Rooms stand on their floor's elevation.
// Internally light and camera y values are absolute; the file stores them relative to their floor.
#pragma once
#include "base.h"
#include "model.h"
#include <map>

enum Kind { K_FLOOR, K_WALL, K_CEIL, K_BOX, K_DOOR };
enum Mat { M_PLASTER, M_PANEL, M_TILE, M_CHECKER, M_WOOD, M_CARPET, M_CONCRETE, M_BRICK, M_CRATE, M_METAL, M_CEIL, M_DOOR, M_CLOCK, M_MUD, M_SLAB, M_COUNT };
static const char* MAT_NAMES[M_COUNT] = { "plaster", "panel", "tile", "checker", "wood", "carpet", "concrete", "brick", "crate", "metal", "ceiling", "door", "clock", "mud", "slab" };
static int matByName(const std::string& s) { for (int i = 0; i < M_COUNT; i++) if (s == MAT_NAMES[i]) return i; return -1; }
static const int M_MODEL = 100;   // a prop model's triangle: textured from its image (img) by its UVs, never offered as a material

struct Face {
    int n = 4; vec3 p[4]; vec3 nrm; int kind = K_WALL, mat = M_PLASTER, room = -1, floor = 0; vec3 col;
    vec3 o, tu, tv; float su = 1, sv = 1;   // local frame: s = dot(p-o,tu) in [0,su], t = dot(p-o,tv) in [0,sv]
    int img = -1; float uv[3][2] = {}; vec3 vn[3] = {};   // M_MODEL only: image in g_models, per-corner UVs and normals
};
// barycentric weights of p on triangle f.p[0..2]
static inline void bary3(const Face& f, vec3 p, float& w0, float& w1, float& w2) {
    vec3 a = f.p[1] - f.p[0], b = f.p[2] - f.p[0], c = p - f.p[0]; float d00 = dot(a, a), d01 = dot(a, b), d11 = dot(b, b), d20 = dot(c, a), d21 = dot(c, b), den = d00 * d11 - d01 * d01;
    if (fabsf(den) < 1e-20f) { w0 = 1; w1 = w2 = 0; return; } w1 = (d11 * d20 - d01 * d21) / den; w2 = (d00 * d21 - d01 * d20) / den; w0 = 1 - w1 - w2;
}
static inline vec3 shadeNormal(const Face& f, vec3 p) { if (f.mat != M_MODEL) return f.nrm; float a, b, c; bary3(f, p, a, b, c); vec3 n = f.vn[0] * a + f.vn[1] * b + f.vn[2] * c; float l = len(n); return l > 1e-6f ? n * (1 / l) : f.nrm; }
struct Floor { std::string name = "1F", desc, plan; float elev = 0, planPPM = 50, planX = 0, planZ = 0; };
struct Room { std::string name, desc; int floor = 0; std::vector<P2> pts; float h = 3; int fmat = M_TILE, wmat = M_PLASTER, cmat = M_CEIL; vec3 fcol = { .6f, .58f, .52f }, wcol = { .6f, .58f, .52f }, ccol = { .7f, .7f, .68f };
    bool fog = false; float fogNear = 2, fogFar = 9; vec3 fogCol = { 0, 0, 0 };   // fog: own distance fog (else the scene's)
    bool sky = false; };   // sky: open to the night sky (no ceiling; rain falls in it)
enum { DOOR_OPEN = 0, DOOR_TRANSITION = 1 };
// swing: hinge 0 = auto (hinged on the viewer's left, pushed open), 1 = at end A, 2 = at end B; opens 1 = toward the right of A->B (+n), 2 = toward the left
struct Opening { std::string name, desc, link; int floor = 0, type = DOOR_TRANSITION, hinge = 0, opens = 1; P2 a, b; float lo = 0, hi = 2.2f, depth = .6f; bool door = true;
    bool glass = true; vec3 tint = { .22f, .30f, .34f };   // windows: a pane of glass (drawn live) in this colour
    float paneOff = 0; bool paneOk = false; };              // set by build(): where the pane sits across the wall
// look: what the player says when investigating it (first person, left click). pickup: an item - never baked, drawn live,
// investigating it puts it in the inventory
struct Box { std::string name, desc, look; int floor = 0; P2 c; float w = 1, d = 1, h = 1, yaw = 0, y = 0; int mat = M_CRATE; vec3 col = { .55f, .42f, .28f }; bool pickup = false;
    std::string model; float scale = 1; };   // model: a prop (.glb in the models folder) instead of a box; w/d/h then follow the model
// an enemy placed in the scene (kind: zombie). It is not part of the baked backgrounds; the game spawns it at play start.
// Awareness, three rings round it (m): inside senseR it notices you whatever you do; inside quietR you may walk but
// running or a loud noise (a gunshot) gives you away; inside loudR you may move freely but a loud noise still does.
struct Enemy { std::string name, desc, kind = "zombie"; int floor = 0; P2 p = { 0, 0 }; float yaw = 0; int hp = 5; float senseR = 3, quietR = 7, loudR = 14; };
// sentry: a watchtower searchlight with a laser sight instead of a lamp (never baked). It sweeps at random; inside aimD
// metres its laser locks onto you, inside warnD a siren sounds, inside killD it fires (one shot kills)
struct Light { std::string name, desc; int floor = 0; vec3 p, col = { 1, .88f, .72f }; float radius = 6, power = 1; bool sentry = false; float aimD = 54, warnD = 40, killD = 28;
    std::string scan;
    std::string cones;   /* sentry: the cameras that show its beam cone, space separated (empty: every camera). Its light falls everywhere */
    bool coneIn(const std::string& cam) const { if (cones.empty()) return true; size_t i = 0; while (i < cones.size()) { while (i < cones.size() && (cones[i] == ' ' || cones[i] == ',')) i++; size_t j = i; while (j < cones.size() && cones[j] != ' ' && cones[j] != ',') j++; if (j > i && cones.compare(i, j - i, cam) == 0) return true; i = j; } return false; } };   // sentry: the camera whose zone it sweeps while it isn't locked on (empty: anywhere it can reach)
struct Cam { std::string name, desc; int floor = 0; vec3 pos, tgt; float fov = 50; std::vector<P2> zone; };
struct Seg { P2 a, b; int floor; };
struct BakeCfg { int ss = 3; float mdec = 1.0f, exposure = 1.0f, grain = .015f; bool dither = true; int ao = 6; };

static inline float cross2(P2 a, P2 b) { return a.x * b.z - a.z * b.x; }
static inline P2 sub2(P2 a, P2 b) { return P(a.x - b.x, a.z - b.z); }
static inline P2 add2(P2 a, P2 b) { return P(a.x + b.x, a.z + b.z); }
static inline P2 mul2(P2 a, float s) { return P(a.x * s, a.z * s); }
static inline float dot2(P2 a, P2 b) { return a.x * b.x + a.z * b.z; }
static inline float len2d(P2 a) { return sqrtf(a.x * a.x + a.z * a.z); }
static inline P2 rot2(P2 p, P2 c, float a) { float s = sinf(a), co = cosf(a); P2 d = sub2(p, c); return P(c.x + d.x * co - d.z * s, c.z + d.x * s + d.z * co); }
static bool pointInPoly(const std::vector<P2>& p, P2 q) {
    if (p.size() < 3) return false; bool in = false; for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) { if ((p[i].z > q.z) != (p[j].z > q.z) && q.x < (p[j].x - p[i].x) * (q.z - p[i].z) / (p[j].z - p[i].z) + p[i].x) in = !in; } return in;
}
static float segDist(P2 p, P2 a, P2 b) { P2 ab = sub2(b, a); float t = clampf(dot2(sub2(p, a), ab) / tmax(1e-9f, dot2(ab, ab)), 0, 1); return len2d(sub2(p, P(a.x + ab.x * t, a.z + ab.z * t))); }
static float polyArea(const std::vector<P2>& p) { float a = 0; for (size_t i = 0; i < p.size(); i++) { P2 u = p[i], v = p[(i + 1) % p.size()]; a += u.x * v.z - v.x * u.z; } return a * .5f; }
static P2 centroid(const std::vector<P2>& p) { P2 c = P(0, 0); for (auto& q : p) c = add2(c, q); return p.empty() ? c : mul2(c, 1.0f / p.size()); }

// ear clipping
static void triangulate(std::vector<P2> p, std::vector<int>& out) {
    std::vector<int> idx; for (size_t i = 0; i < p.size(); i++) idx.push_back((int)i); bool ccw = polyArea(p) > 0; int guard = 0;
    while (idx.size() > 3 && guard++ < 10000) {
        bool cut = false;
        for (size_t i = 0; i < idx.size(); i++) {
            int a = idx[(i + idx.size() - 1) % idx.size()], b = idx[i], c = idx[(i + 1) % idx.size()];
            float cr = cross2(sub2(p[b], p[a]), sub2(p[c], p[b])); if (ccw ? cr <= 1e-7f : cr >= -1e-7f) continue;
            bool inside = false; for (int k : idx) { if (k == a || k == b || k == c) continue; std::vector<P2> t = { p[a], p[b], p[c] }; if (pointInPoly(t, p[k])) { inside = true; break; } }
            if (inside) continue; out.push_back(a); out.push_back(b); out.push_back(c); idx.erase(idx.begin() + i); cut = true; break;
        }
        if (!cut) break;
    }
    if (idx.size() == 3) { out.push_back(idx[0]); out.push_back(idx[1]); out.push_back(idx[2]); }
}

// ---- BVH over triangles, for the baker's rays ----
struct BTri { vec3 a, e1, e2; int face; };
struct BNode { vec3 mn, mx; int left, count; };
struct BVH {
    std::vector<BTri> tris; std::vector<BNode> nodes;
    void build() { nodes.clear(); if (tris.empty()) return; nodes.reserve(tris.size() * 2); nodes.push_back(BNode()); split(0, 0, (int)tris.size()); }
    void bounds(int s, int e, vec3& mn, vec3& mx) { mn = V(1e9f, 1e9f, 1e9f); mx = -mn; for (int i = s; i < e; i++) { vec3 p[3] = { tris[i].a, tris[i].a + tris[i].e1, tris[i].a + tris[i].e2 }; for (auto& q : p) { mn = V(tmin(mn.x, q.x), tmin(mn.y, q.y), tmin(mn.z, q.z)); mx = V(tmax(mx.x, q.x), tmax(mx.y, q.y), tmax(mx.z, q.z)); } } }
    void split(int ni, int s, int e) {
        vec3 mn, mx; bounds(s, e, mn, mx); nodes[ni].mn = mn; nodes[ni].mx = mx;
        if (e - s <= 4) { nodes[ni].left = s; nodes[ni].count = e - s; return; }
        vec3 ext = mx - mn; int ax = ext.x > ext.y ? (ext.x > ext.z ? 0 : 2) : (ext.y > ext.z ? 1 : 2);
        auto cen = [&](const BTri& t) { vec3 c = t.a + (t.e1 + t.e2) * (1.0f / 3); return ax == 0 ? c.x : ax == 1 ? c.y : c.z; };
        int m = (s + e) / 2; std::nth_element(tris.begin() + s, tris.begin() + m, tris.begin() + e, [&](const BTri& a, const BTri& b) { return cen(a) < cen(b); });
        int l = (int)nodes.size(); nodes.push_back(BNode()); nodes.push_back(BNode()); nodes[ni].left = l; nodes[ni].count = 0; split(l, s, m); split(l + 1, m, e);
    }
    static bool boxHit(const BNode& n, vec3 o, vec3 id, float tmax_) {
        float t0 = 0, t1 = tmax_; const float* mn = &n.mn.x; const float* mx = &n.mx.x; const float* oo = &o.x; const float* ii = &id.x;
        for (int a = 0; a < 3; a++) { float ta = (mn[a] - oo[a]) * ii[a], tb = (mx[a] - oo[a]) * ii[a]; if (ta > tb) std::swap(ta, tb); t0 = tmax(t0, ta); t1 = tmin(t1, tb); if (t0 > t1) return false; } return true;
    }
    int hit(vec3 o, vec3 d, float& t, bool any = false) const {
        if (nodes.empty()) return -1; vec3 id = V(1 / (fabsf(d.x) > 1e-9f ? d.x : 1e-9f), 1 / (fabsf(d.y) > 1e-9f ? d.y : 1e-9f), 1 / (fabsf(d.z) > 1e-9f ? d.z : 1e-9f));
        int stack[64], sp = 0, best = -1; stack[sp++] = 0;
        while (sp) { const BNode& n = nodes[stack[--sp]]; if (!boxHit(n, o, id, t)) continue;
            if (n.count) { for (int i = n.left; i < n.left + n.count; i++) { const BTri& tr = tris[i]; vec3 p = cross(d, tr.e2); float det = dot(tr.e1, p); if (fabsf(det) < 1e-12f) continue; float inv = 1 / det; vec3 s = o - tr.a;
                    float u = dot(s, p) * inv; if (u < 0 || u > 1) continue; vec3 q = cross(s, tr.e1); float v = dot(d, q) * inv; if (v < 0 || u + v > 1) continue; float tt = dot(tr.e2, q) * inv; if (tt > 1e-4f && tt < t) { t = tt; best = i; if (any) return best; } } }
            else if (sp < 62) { stack[sp++] = n.left; stack[sp++] = n.left + 1; } }
        return best;
    }
    bool occluded(vec3 o, vec3 d, float dist) const { float t = dist; return hit(o, d, t, true) >= 0; }
};

// ---- walkable-area mask per floor (5cm cells): inside a room or a doorway, away from walls, boxes and closed doors ----
struct WalkGrid {
    float x0 = 0, z0 = 0, cell = .05f; int nx = 0, nz = 0; std::vector<u8> m;
    bool ok(float x, float z) const { int i = (int)floorf((x - x0) / cell), k = (int)floorf((z - z0) / cell); if (i < 0 || k < 0 || i >= nx || k >= nz) return false; return m[k * nx + i] != 0; }
};

// tokens; quoted strings stay one token and are never mistaken for numbers or keywords
struct Tok { std::string s; bool q; };
static std::vector<Tok> tokenize(const std::string& l) {
    std::vector<Tok> t; std::string c; bool inq = false, had = false;
    for (size_t i = 0; i < l.size(); i++) { char ch = l[i];
        if (inq) { if (ch == '"') { inq = false; t.push_back({ c, true }); c.clear(); had = false; } else if (ch == '\\' && i + 1 < l.size()) c += l[++i]; else c += ch; continue; }
        if (ch == '#') break; if (ch == '"') { if (had) { t.push_back({ c, false }); c.clear(); had = false; } inq = true; continue; }
        if (ch == ' ' || ch == '\t' || ch == ',' || ch == '\r') { if (had) { t.push_back({ c, false }); c.clear(); had = false; } } else { c += ch; had = true; } }
    if (had || inq) t.push_back({ c, inq }); return t;
}
static bool isNum(const Tok& t) { if (t.q || t.s.empty()) return false; char c = t.s[0]; return isdigit((u8)c) || ((c == '-' || c == '.' || c == '+') && t.s.size() > 1); }
static std::string quote(const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"' || c == '\\') o += '\\'; if (c == '\n' || c == '\r') { o += ' '; continue; } o += c; } return o + "\""; }

// one parsed line: positional numbers, bare words, and keyword arguments (arity per keyword; -1 = rest of the line)
struct Args {
    std::vector<float> num; std::vector<std::string> words; std::map<std::string, std::vector<Tok>> kv;
    Args(const std::vector<Tok>& t, const std::map<std::string, int>& ar) {
        for (size_t i = 1; i < t.size(); i++) {
            auto it = t[i].q ? ar.end() : ar.find(t[i].s);
            if (it != ar.end()) { std::vector<Tok> v; size_t n = it->second < 0 ? t.size() - i - 1 : (size_t)it->second; for (size_t k = 0; k < n && i + 1 < t.size(); k++) v.push_back(t[++i]); kv[it->first] = v; }
            else if (isNum(t[i])) num.push_back((float)atof(t[i].s.c_str())); else words.push_back(t[i].s);
        }
    }
    bool has(const char* k) const { return kv.count(k) != 0; }
    float f(const char* k, float d, int i = 0) const { auto it = kv.find(k); if (it == kv.end() || (int)it->second.size() <= i) return d; return (float)atof(it->second[i].s.c_str()); }
    std::string s(const char* k, const std::string& d = "") const { auto it = kv.find(k); if (it == kv.end() || it->second.empty()) return d; return it->second[0].s; }
    float n(size_t i, float d = 0) const { return i < num.size() ? num[i] : d; }
};

struct Scene {
    std::string path, name = "untitled";
    vec3 ambient = { .10f, .10f, .12f }; vec3 fogCol = { 0, 0, 0 }; float fogNear = 7, fogFar = 18;
    std::vector<Floor> floors; std::vector<Room> rooms; std::vector<Opening> openings; std::vector<Box> boxes; std::vector<Light> lights; std::vector<Cam> cams; std::vector<Enemy> enemies;
    std::map<std::string, float> mobSpeed;   /* walk speed multiplier per enemy type (guard, clerk, ...): 1 when not listed */
    float speedOf(const std::string& type) const { auto it = mobSpeed.find(type); return it == mobSpeed.end() ? 1.0f : it->second; }
    std::map<std::string, float> mobTurn;    /* turning speed multiplier per enemy type: 1 when not listed */
    float turnOf(const std::string& type) const { auto it = mobTurn.find(type); return it == mobTurn.end() ? 1.0f : it->second; }
    /* stun buildup per enemy type: each hit adds the weapon's stun value; when it reaches the threshold (rolled between
       mn and mx at spawn and again after every stun) the enemy is stunned; it drains by decay per second meanwhile */
    struct MobStun { float mn, mx, decay; };
    static MobStun stunDefault(const std::string& type) {
        if (type == "crawler") return { 3, 5, .7f }; if (type == "worm") return { 2, 4, .5f };
        if (type == "guard" || type == "janitor") return { 2, 4, .6f }; return { 1, 3, .5f }; }
    std::map<std::string, MobStun> mobStun;  /* overrides of the defaults above */
    MobStun stunOf(const std::string& type) const { auto it = mobStun.find(type); return it == mobStun.end() ? stunDefault(type) : it->second; }
    void setStun(const std::string& type, MobStun s) { s.mn = clampf(s.mn, .5f, 99); s.mx = clampf(tmax(s.mx, s.mn), .5f, 99); s.decay = clampf(s.decay, 0, 20); MobStun d = stunDefault(type);
        if (fabsf(s.mn - d.mn) < .001f && fabsf(s.mx - d.mx) < .001f && fabsf(s.decay - d.decay) < .001f) mobStun.erase(type); else mobStun[type] = s; }
    P2 spawn = { 0, 0 }; float spawnYaw = 0; int spawnFloor = 0; BakeCfg bake; float wallT = .3f;   // the gap left between neighbouring rooms (= wall thickness)
    // derived
    std::vector<Face> faces; std::vector<Seg> solid; std::vector<std::vector<P2>> walkPolys, blockPolys; std::vector<int> walkFloor, blockFloor; BVH bvh; std::vector<WalkGrid> grids; u32 geoHash = 0;
    float minX = 0, minZ = 0, maxX = 10, maxZ = 10; std::string err;

    // ---- vertex paint: colour multipliers on a 25 cm lattice (128 = 1.0, up to 2x), sampled trilinearly wherever a
    // surface is shaded (the baked background, the real-time mesh's vertices, the flashlight pass). Unpainted = 1.0.
    static constexpr float PCELL = .25f;
    std::map<long long, u32> paint;
    static long long pkey(int i, int j, int k) { return ((long long)(i + (1 << 20)) << 42) | ((long long)(j + (1 << 20)) << 21) | (long long)(k + (1 << 20)); }
    static void punkey(long long key, int& i, int& j, int& k) { i = (int)((key >> 42) & 0x1fffff) - (1 << 20); j = (int)((key >> 21) & 0x1fffff) - (1 << 20); k = (int)(key & 0x1fffff) - (1 << 20); }
    vec3 paintNode(int i, int j, int k) const { auto it = paint.find(pkey(i, j, k)); if (it == paint.end()) return V(1, 1, 1); u32 c = it->second; return V((c & 255) / 128.0f, (c >> 8 & 255) / 128.0f, (c >> 16 & 255) / 128.0f); }
    vec3 paintAt(vec3 p) const {
        if (paint.empty()) return V(1, 1, 1); float fx = p.x / PCELL, fy = p.y / PCELL, fz = p.z / PCELL; int i = (int)floorf(fx), j = (int)floorf(fy), k = (int)floorf(fz); float ax = fx - i, ay = fy - j, az = fz - k; vec3 s = V(0, 0, 0);
        for (int c = 0; c < 8; c++) { int di = c & 1, dj = c >> 1 & 1, dk = c >> 2 & 1; float w = (di ? ax : 1 - ax) * (dj ? ay : 1 - ay) * (dk ? az : 1 - az); if (w > 0) s += paintNode(i + di, j + dj, k + dk) * w; } return s;
    }
    // one dab of the brush at c on a surface facing n: nodes within r (on the front side) move toward col by amt (with falloff)
    int brush(vec3 c, vec3 n, float r, vec3 col, float amt) {
        int changed = 0; int i0 = (int)floorf((c.x - r) / PCELL), i1 = (int)ceilf((c.x + r) / PCELL), j0 = (int)floorf((c.y - r) / PCELL), j1 = (int)ceilf((c.y + r) / PCELL), k0 = (int)floorf((c.z - r) / PCELL), k1 = (int)ceilf((c.z + r) / PCELL);
        for (int i = i0; i <= i1; i++) for (int j = j0; j <= j1; j++) for (int k = k0; k <= k1; k++) {
            vec3 q = V(i * PCELL, j * PCELL, k * PCELL); vec3 d = q - c; float dl = len(d); if (dl > r || dot(d, n) < -PCELL * .55f) continue; float w = 1 - (dl / r) * (dl / r); w *= w * amt;
            vec3 v = mix(paintNode(i, j, k), col, clampf(w, 0, 1)); int R = tclamp((int)lroundf(v.x * 128), 0, 255), G = tclamp((int)lroundf(v.y * 128), 0, 255), B = tclamp((int)lroundf(v.z * 128), 0, 255);
            long long key = pkey(i, j, k); if (abs(R - 128) <= 1 && abs(G - 128) <= 1 && abs(B - 128) <= 1) { changed += (int)paint.erase(key); continue; }
            u32 nc = (u32)(R | G << 8 | B << 16); auto it = paint.find(key); if (it == paint.end() || it->second != nc) { paint[key] = nc; changed++; } }
        return changed;
    }
    float elev(int f) const { return f >= 0 && f < (int)floors.size() ? floors[f].elev : 0; }
    bool walk(int f, float x, float z) const { return f >= 0 && f < (int)grids.size() && grids[f].ok(x, z); }

    bool load(const std::string& file) {
        FILE* f = fopen(file.c_str(), "rb"); if (!f) { err = "cannot open " + file; return false; }
        std::string all; char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0) all.append(buf, n); fclose(f);
        if (!parse(all)) return false; path = file; return true;
    }
    bool parse(const std::string& all) {
        std::string keepPath = path; *this = Scene(); path = keepPath;
        std::vector<std::string> lines; { std::string c; for (char ch : all) { if (ch == '\n') { lines.push_back(c); c.clear(); } else c += ch; } if (!c.empty()) lines.push_back(c); }
        Room* cur = 0; bool legacyPlan = false; Floor legacy;
        static const std::map<std::string, int> A_ROOM = { {"f",1},{"h",1},{"height",1},{"floor",4},{"wall",4},{"ceil",4},{"desc",1},{"fog",5},{"sky",0} };
        static const std::map<std::string, int> A_OPEN = { {"f",1},{"h",1},{"top",1},{"sill",1},{"depth",1},{"type",1},{"link",1},{"desc",1},{"swing",2},{"glass",3},{"noglass",0} };
        std::map<std::string, int> A_BOX = { {"f",1},{"yaw",1},{"y",1},{"desc",1},{"look",1},{"pickup",0} }; for (int m = 0; m < M_COUNT; m++) A_BOX[MAT_NAMES[m]] = 3;
        static const std::map<std::string, int> A_LIGHT = { {"f",1},{"desc",1},{"sentry",3},{"scan",1},{"cones",1} };
        static const std::map<std::string, int> A_CAM = { {"f",1},{"desc",1},{"zone",-1} };
        static const std::map<std::string, int> A_LEVEL = { {"elev",1},{"desc",1},{"plan",4} };
        static const std::map<std::string, int> A_SPAWN = { {"f",1} };
        std::vector<float> lightRelY, camRelY, camRelTY;
        for (auto& raw : lines) {
            std::vector<Tok> t = tokenize(raw); if (t.empty()) continue; std::string k = t[0].s;
            if (cur) { if (k == "end") { cur = 0; continue; } if (isNum(t[0])) { for (size_t i = 0; i + 1 < t.size(); i += 2) cur->pts.push_back(P((float)atof(t[i].s.c_str()), (float)atof(t[i + 1].s.c_str()))); continue; } cur = 0; }
            if (k == "name") { name = raw.substr(raw.find("name") + 4); while (!name.empty() && (name[0] == ' ' || name[0] == '\t' || name[0] == '"')) name.erase(0, 1); while (!name.empty() && (name.back() == '\r' || name.back() == ' ' || name.back() == '"')) name.pop_back(); }
            else if (k == "plan") { legacyPlan = true; legacy.plan = t.size() > 1 ? t[1].s : ""; legacy.planPPM = t.size() > 2 ? (float)atof(t[2].s.c_str()) : 50; legacy.planX = t.size() > 3 ? (float)atof(t[3].s.c_str()) : 0; legacy.planZ = t.size() > 4 ? (float)atof(t[4].s.c_str()) : 0; }
            else if (k == "walls") { Args a(t, {}); wallT = clampf(a.n(0, .3f), .02f, 2); }
            else if (k == "ambient") { Args a(t, {}); ambient = V(a.n(0), a.n(1), a.n(2)); }
            else if (k == "speed" && t.size() >= 3) { float v = clampf((float)atof(t[2].s.c_str()), .1f, 5); if (fabsf(v - 1) > .001f) mobSpeed[t[1].s] = v; }
            else if (k == "stun" && t.size() >= 5) setStun(t[1].s, { (float)atof(t[2].s.c_str()), (float)atof(t[3].s.c_str()), (float)atof(t[4].s.c_str()) });
            else if (k == "turn" && t.size() >= 3) { float v = clampf((float)atof(t[2].s.c_str()), .1f, 10); if (fabsf(v - 1) > .001f) mobTurn[t[1].s] = v; }
            else if (k == "fog") { Args a(t, {}); fogNear = a.n(0, 7); fogFar = a.n(1, 18); fogCol = V(a.n(2), a.n(3), a.n(4)); }
            else if (k == "bake") { for (size_t i = 1; i + 1 < t.size(); i += 2) { float v = (float)atof(t[i + 1].s.c_str()); const std::string& w = t[i].s; if (w == "ss") bake.ss = tclamp((int)v, 1, 6); else if (w == "mdec") bake.mdec = v; else if (w == "dither") bake.dither = v != 0; else if (w == "exposure") bake.exposure = v; else if (w == "grain") bake.grain = v; else if (w == "ao") bake.ao = (int)v; } }
            else if (k == "level") { Args a(t, A_LEVEL); Floor fl; fl.name = a.words.empty() ? "floor" : a.words[0]; fl.elev = a.f("elev", 0); fl.desc = a.s("desc");
                if (a.has("plan")) { fl.plan = a.s("plan"); fl.planPPM = a.f("plan", 50, 1); fl.planX = a.f("plan", 0, 2); fl.planZ = a.f("plan", 0, 3); } floors.push_back(fl); }
            else if (k == "room") {
                Args a(t, A_ROOM); rooms.push_back(Room()); cur = &rooms.back(); cur->name = a.words.empty() ? "room" : a.words[0]; cur->floor = (int)a.f("f", 0); cur->h = a.has("height") ? a.f("height", 3) : a.f("h", 3); cur->desc = a.s("desc");
                auto surf = [&](const char* key, int& m, vec3& c) { auto it = a.kv.find(key); if (it == a.kv.end()) return; int mm = it->second.size() ? matByName(it->second[0].s) : -1; if (mm >= 0) m = mm; c = V(a.f(key, .6f, 1), a.f(key, .6f, 2), a.f(key, .6f, 3)); };
                surf("floor", cur->fmat, cur->fcol); surf("wall", cur->wmat, cur->wcol); surf("ceil", cur->cmat, cur->ccol);
                if (a.has("fog")) { cur->fog = true; cur->fogNear = a.f("fog", 2, 0); cur->fogFar = a.f("fog", 9, 1); cur->fogCol = V(a.f("fog", 0, 2), a.f("fog", 0, 3), a.f("fog", 0, 4)); }
                cur->sky = a.has("sky");
            }
            else if (k == "door" || k == "window") {
                Args a(t, A_OPEN); Opening o; o.door = k == "door"; o.name = a.words.empty() ? (k + std::to_string(openings.size() + 1)) : a.words[0]; o.floor = (int)a.f("f", 0);
                o.a = P(a.n(0), a.n(1)); o.b = P(a.n(2), a.n(3)); if (!o.door) { o.lo = 1.0f; o.hi = 2.2f; o.type = DOOR_OPEN; }
                if (a.has("h")) o.hi = a.f("h", o.hi); if (a.has("top")) o.hi = a.f("top", o.hi); o.lo = a.f("sill", o.lo); o.depth = a.f("depth", o.depth); o.desc = a.s("desc"); o.link = a.s("link");
                if (a.has("type")) o.type = a.s("type") == "open" ? DOOR_OPEN : DOOR_TRANSITION; else if (o.door && !a.has("f") && !a.has("desc")) o.type = DOOR_TRANSITION;
                if (a.has("swing")) { auto& sv = a.kv["swing"]; if (sv.size() == 2) { o.hinge = sv[0].s == "b" || sv[0].s == "B" ? 2 : 1; o.opens = sv[1].s == "-" || sv[1].s == "left" ? 2 : 1; } }
                if (a.has("glass")) o.tint = V(a.f("glass", o.tint.x, 0), a.f("glass", o.tint.y, 1), a.f("glass", o.tint.z, 2)); if (a.has("noglass")) o.glass = false;
                if (!o.door) o.type = DOOR_OPEN; openings.push_back(o);
            }
            else if (k == "box") {
                Args a(t, A_BOX); Box b; b.name = a.words.empty() ? ("box" + std::to_string(boxes.size() + 1)) : a.words[0]; b.floor = (int)a.f("f", 0);
                b.c = P(a.n(0), a.n(1)); b.w = a.n(2, 1); b.d = a.n(3, 1); b.h = a.n(4, 1); b.yaw = a.f("yaw", 0); b.y = a.f("y", 0); b.desc = a.s("desc"); b.look = a.s("look"); b.pickup = a.has("pickup");
                for (int m = 0; m < M_COUNT; m++) if (a.has(MAT_NAMES[m])) { b.mat = m; if (a.kv[MAT_NAMES[m]].size() == 3) b.col = V(a.f(MAT_NAMES[m], .6f, 0), a.f(MAT_NAMES[m], .6f, 1), a.f(MAT_NAMES[m], .6f, 2)); }
                boxes.push_back(b);
            }
            else if (k == "prop") {   // prop <name> <model.glb> f <floor> x z yaw <deg> y <base> scale <s> [pickup] [look "line"] [desc]
                static const std::map<std::string, int> A_PROP = { {"f",1},{"yaw",1},{"y",1},{"scale",1},{"desc",1},{"look",1},{"pickup",0} }; Args a(t, A_PROP); Box b;
                b.name = a.words.empty() ? ("prop" + std::to_string(boxes.size() + 1)) : a.words[0]; b.model = a.words.size() > 1 ? a.words[1] : ""; b.floor = (int)a.f("f", 0);
                b.c = P(a.n(0), a.n(1)); b.yaw = a.f("yaw", 0); b.y = a.f("y", 0); b.scale = clampf(a.f("scale", 1), .01f, 100); b.desc = a.s("desc"); b.look = a.s("look"); b.pickup = a.has("pickup");
                b.mat = M_METAL; b.col = V(.75f, .3f, .7f); b.w = b.d = b.h = .3f; boxes.push_back(b);
            }
            else if (k == "light") { Args a(t, A_LIGHT); Light l; l.name = a.words.empty() ? ("light" + std::to_string(lights.size() + 1)) : a.words[0]; l.floor = (int)a.f("f", 0); l.p = V(a.n(0), a.n(1), a.n(2)); l.col = V(a.n(3, 1), a.n(4, 1), a.n(5, 1)); l.radius = a.n(6, 6); l.power = a.n(7, 1); l.desc = a.s("desc");
                if (a.has("sentry")) { l.sentry = true; l.aimD = a.f("sentry", 54, 0); l.warnD = a.f("sentry", 40, 1); l.killD = a.f("sentry", 28, 2); } if (a.has("scan")) l.scan = a.s("scan"); if (a.has("cones")) l.cones = a.s("cones"); lights.push_back(l); }
            else if (k == "camera") {
                Args a(t, A_CAM); Cam c; c.name = a.words.empty() ? "cam" : a.words[0]; c.floor = (int)a.f("f", 0); c.pos = V(a.n(0), a.n(1, 2.5f), a.n(2)); c.tgt = V(a.n(3), a.n(4, 1), a.n(5, 1)); c.fov = a.n(6, 50); c.desc = a.s("desc");
                auto it = a.kv.find("zone"); if (it != a.kv.end()) for (size_t i = 0; i + 1 < it->second.size(); i += 2) c.zone.push_back(P((float)atof(it->second[i].s.c_str()), (float)atof(it->second[i + 1].s.c_str())));
                cams.push_back(c);
            }
            else if (k == "paint") { if (t.size() >= 7) { int r = atoi(t[4].s.c_str()), g = atoi(t[5].s.c_str()), b = atoi(t[6].s.c_str()); paint[pkey(atoi(t[1].s.c_str()), atoi(t[2].s.c_str()), atoi(t[3].s.c_str()))] = (u32)(tclamp(r, 0, 255) | tclamp(g, 0, 255) << 8 | tclamp(b, 0, 255) << 16); } }
            else if (k == "paints") { if (t.size() >= 5) { int i0 = atoi(t[1].s.c_str()), j = atoi(t[2].s.c_str()), kk = atoi(t[3].s.c_str());
                for (size_t n = 4; n < t.size(); n++) { const std::string& h = t[n].s; u32 v = (u32)strtoul(h.c_str(), 0, 16); u32 c = h.size() <= 2 ? (v | v << 8 | v << 16) : ((v >> 16 & 255) | (v >> 8 & 255) << 8 | (v & 255) << 16); if (h != "-") paint[pkey(i0 + (int)n - 4, j, kk)] = c; } } }
            else if (k == "enemy") { static const std::map<std::string, int> A_EN = { {"f",1},{"desc",1},{"hp",1},{"kind",1},{"aware",3} }; Args a(t, A_EN); Enemy e; e.name = a.words.empty() ? "zombie" : a.words[0]; e.floor = (int)a.f("f", 0);
                e.p = P(a.n(0), a.n(1)); e.yaw = a.n(2) * PI / 180; e.hp = tclamp((int)a.f("hp", 5), 1, 99); e.kind = a.s("kind", "zombie"); e.desc = a.s("desc");
                if (a.has("aware")) { e.senseR = clampf(a.f("aware", 3, 0), 0, 200); e.quietR = clampf(a.f("aware", 7, 1), e.senseR, 200); e.loudR = clampf(a.f("aware", 14, 2), e.quietR, 200); } enemies.push_back(e); }
            else if (k == "spawn") { Args a(t, A_SPAWN); spawn = P(a.n(0), a.n(1)); spawnYaw = a.n(2) * PI / 180; spawnFloor = (int)a.f("f", 0); }
        }
        if (floors.empty()) floors.push_back(Floor());
        if (legacyPlan) { floors[0].plan = legacy.plan; floors[0].planPPM = legacy.planPPM; floors[0].planX = legacy.planX; floors[0].planZ = legacy.planZ; }
        auto clampF = [&](int& f) { f = tclamp(f, 0, (int)floors.size() - 1); };
        for (auto& r : rooms) clampF(r.floor); for (auto& o : openings) clampF(o.floor); for (auto& b : boxes) clampF(b.floor); for (auto& e : enemies) clampF(e.floor); clampF(spawnFloor);
        for (auto& l : lights) { clampF(l.floor); l.p.y += elev(l.floor); }
        for (auto& c : cams) { clampF(c.floor); c.pos.y += elev(c.floor); c.tgt.y += elev(c.floor); }
        rehash(); build(); return true;
    }

    static const char* f2(float v, char* b) { snprintf(b, 32, "%.2f", v); char* e = b + strlen(b) - 1; while (e > b && *e == '0') *e-- = 0; if (*e == '.') *e = 0; if (!strcmp(b, "-0")) strcpy(b, "0"); return b; }
    std::string text() const {
        // every number in one printf call needs its own buffer (they are all formatted before printing)
        std::string o; char b[1024], x1[32], x2[32], x3[32], x4[32], x5[32], x6[32], x7[32], x8[32], x9[32], x10[32];
        auto L = [&](const char* fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); o += b; };
        o += "# re scene. Metres: x east, z south (down the plan), y up. Made by the re editor; safe to edit by hand.\n";
        o += "# level <name> elev <y> [plan <image> <px/m> <x> <z>] [desc]          one per floor, in order (f 0, f 1, ...)\n";
        o += "# room <name> f <floor> h <height> floor|wall|ceil <material> r g b [fog near far r g b] [desc]   then corner points, then \"end\"\n";
        o += "#   fog: the room's own distance fog (metres from the camera), over the baked picture and the live figures alike\n";
        o += "# door <name> f <floor> x1 z1 x2 z2 h <top> depth <d> type transition|open [swing a|b +|-] [link <door>] [desc]\n";
        o += "#   swing: hinge at end a or b, opens to the right (+) or left (-) of a->b; no swing = hinged on your left, pushed open\n";
        o += "# window <name> f <floor> x1 z1 x2 z2 sill <y> top <y> depth <d> [glass r g b | noglass] [desc]   (glass: the pane's colour; it shines in the flashlight)\n";
        o += "# box <name> f <floor> x z width depth height <material> r g b yaw <deg> y <base> [pickup] [look \"line\"] [desc]\n";
        o += "# prop <name> <model.glb> f <floor> x z yaw <deg> y <base> scale <s> [look \"line\"] [desc]   a model from the models folder next to the exe\n";
        o += "#   room ... sky = open to the night sky: no ceiling, rain\n";
        o += "# light <name> f <floor> x y z r g b radius power [sentry <aim> <warn> <kill>] [desc]   (y above the floor)\n";
        o += "#   sentry: a watchtower searchlight + laser sight (not baked): aims at you inside <aim> m, siren inside <warn>, fires inside <kill>\n";
        o += "#   scan <camera>: while not locked on it only sweeps that camera's zone\n";
        o += "#   cones \"<cam> <cam>\": only those cameras show the beam's cone (its light still falls everywhere)\n";
        o += "# camera <name> f <floor> x y z  lookx looky lookz  fov [desc] zone x z x z ...\n";
        o += "# enemy <name> f <floor> x z facing hp <shots> [desc]   a zombie; facing in degrees, 0 = north\n";
        o += "#   aware <sense> <quiet> <loud>: rings (m) - always notices you / hears running and loud noises / hears loud noises\n";
        o += "# paints i j k c c ...   vertex paint along a row of 25 cm lattice nodes from (i j k); hex rrggbb or gray gg, 80 = unchanged, ff = twice as bright\n";
        o += "# walls <thickness>   the gap kept between neighbouring rooms, the same everywhere\n";
        o += "# Materials: plaster panel tile checker wood carpet concrete brick crate metal ceiling door clock mud slab\n\n";
        L("name %s\n", name.c_str()); L("fog %s %s %s %s %s\n", f2(fogNear, x1), f2(fogFar, x2), f2(fogCol.x, x3), f2(fogCol.y, x4), f2(fogCol.z, x5));
        L("bake ss %d mdec %s dither %d exposure %s grain %.3f ao %d\n", bake.ss, f2(bake.mdec, x1), bake.dither ? 1 : 0, f2(bake.exposure, x2), bake.grain, bake.ao);
        L("ambient %.3f %.3f %.3f\n", ambient.x, ambient.y, ambient.z); L("walls %s\n\n", f2(wallT, x1));
        for (auto& f : floors) { L("level %s elev %s", quote(f.name).c_str(), f2(f.elev, x1)); if (!f.plan.empty()) L(" plan %s %s %s %s", quote(f.plan).c_str(), f2(f.planPPM, x1), f2(f.planX, x2), f2(f.planZ, x3)); if (!f.desc.empty()) L(" desc %s", quote(f.desc).c_str()); o += "\n"; }
        o += "\n";
        for (auto& r : rooms) {
            L("room %s f %d h %s floor %s %s %s %s wall %s %s %s %s ceil %s %s %s %s", quote(r.name).c_str(), r.floor, f2(r.h, x1), MAT_NAMES[r.fmat], f2(r.fcol.x, x2), f2(r.fcol.y, x3), f2(r.fcol.z, x4), MAT_NAMES[r.wmat], f2(r.wcol.x, x5), f2(r.wcol.y, x6), f2(r.wcol.z, x7), MAT_NAMES[r.cmat], f2(r.ccol.x, x8), f2(r.ccol.y, x9), f2(r.ccol.z, x10));
            if (r.fog) L(" fog %s %s %s %s %s", f2(r.fogNear, x1), f2(r.fogFar, x2), f2(r.fogCol.x, x3), f2(r.fogCol.y, x4), f2(r.fogCol.z, x5));
            if (r.sky) o += " sky";
            if (!r.desc.empty()) L(" desc %s", quote(r.desc).c_str()); o += "\n "; for (auto& p : r.pts) L(" %s %s ", f2(p.x, x1), f2(p.z, x2)); o += "\nend\n";
        }
        o += "\n";
        for (auto& d : openings) {
            if (d.door) L("door %s f %d %s %s %s %s h %s depth %s type %s", quote(d.name).c_str(), d.floor, f2(d.a.x, x1), f2(d.a.z, x2), f2(d.b.x, x3), f2(d.b.z, x4), f2(d.hi, x5), f2(d.depth, x6), d.type == DOOR_OPEN ? "open" : "transition");
            else L("window %s f %d %s %s %s %s sill %s top %s depth %s", quote(d.name).c_str(), d.floor, f2(d.a.x, x1), f2(d.a.z, x2), f2(d.b.x, x3), f2(d.b.z, x4), f2(d.lo, x5), f2(d.hi, x6), f2(d.depth, x7));
            if (d.door && d.hinge) L(" swing %s %s", d.hinge == 2 ? "b" : "a", d.opens == 2 ? "-" : "+");
            if (!d.door) { if (!d.glass) L(" noglass"); else L(" glass %s %s %s", f2(d.tint.x, x1), f2(d.tint.y, x2), f2(d.tint.z, x3)); }
            if (!d.link.empty()) L(" link %s", quote(d.link).c_str()); if (!d.desc.empty()) L(" desc %s", quote(d.desc).c_str()); o += "\n";
        }
        o += "\n";
        for (auto& bx : boxes) { if (!bx.model.empty()) { L("prop %s %s f %d %s %s yaw %s y %s scale %s", quote(bx.name).c_str(), quote(bx.model).c_str(), bx.floor, f2(bx.c.x, x1), f2(bx.c.z, x2), f2(bx.yaw, x3), f2(bx.y, x4), f2(bx.scale, x5));
                if (bx.pickup) o += " pickup"; if (!bx.look.empty()) L(" look %s", quote(bx.look).c_str()); if (!bx.desc.empty()) L(" desc %s", quote(bx.desc).c_str()); o += "\n"; continue; }
            L("box %s f %d %s %s %s %s %s %s %s %s %s yaw %s y %s", quote(bx.name).c_str(), bx.floor, f2(bx.c.x, x1), f2(bx.c.z, x2), f2(bx.w, x3), f2(bx.d, x4), f2(bx.h, x5), MAT_NAMES[bx.mat], f2(bx.col.x, x6), f2(bx.col.y, x7), f2(bx.col.z, x8), f2(bx.yaw, x9), f2(bx.y, x10)); if (bx.pickup) o += " pickup"; if (!bx.look.empty()) L(" look %s", quote(bx.look).c_str()); if (!bx.desc.empty()) L(" desc %s", quote(bx.desc).c_str()); o += "\n"; }
        o += "\n";
        for (auto& l : lights) { L("light %s f %d %s %s %s %s %s %s %s %s", quote(l.name).c_str(), l.floor, f2(l.p.x, x1), f2(l.p.y - elev(l.floor), x2), f2(l.p.z, x3), f2(l.col.x, x4), f2(l.col.y, x5), f2(l.col.z, x6), f2(l.radius, x7), f2(l.power, x8)); if (l.sentry) L(" sentry %s %s %s", f2(l.aimD, x1), f2(l.warnD, x2), f2(l.killD, x3)); if (l.sentry && !l.scan.empty()) L(" scan %s", quote(l.scan).c_str()); if (l.sentry && !l.cones.empty()) L(" cones %s", quote(l.cones).c_str()); if (!l.desc.empty()) L(" desc %s", quote(l.desc).c_str()); o += "\n"; }
        o += "\n";
        for (auto& c : cams) { float e = elev(c.floor); L("camera %s f %d %s %s %s  %s %s %s  %s", quote(c.name).c_str(), c.floor, f2(c.pos.x, x1), f2(c.pos.y - e, x2), f2(c.pos.z, x3), f2(c.tgt.x, x4), f2(c.tgt.y - e, x5), f2(c.tgt.z, x6), f2(c.fov, x7));
            if (!c.desc.empty()) L(" desc %s", quote(c.desc).c_str()); if (!c.zone.empty()) { o += " zone"; for (auto& p : c.zone) L(" %s %s", f2(p.x, x1), f2(p.z, x2)); } o += "\n"; }
        L("\nspawn %s %s %s f %d\n", f2(spawn.x, x1), f2(spawn.z, x2), f2(roundf(spawnYaw * 180 / PI), x3), spawnFloor);
        if (!enemies.empty()) o += "\n";
        if (!paint.empty()) o += "\n# vertex paint: paints i j k c c c ... = colours of lattice nodes (25 cm steps) i, i+1, ... at height j, row k; hex, gray as 2 digits, 80 = unchanged\n";
        { std::map<std::tuple<int, int, int>, u32> rows; for (auto& pp : paint) { int i, j, k; punkey(pp.first, i, j, k); rows[std::make_tuple(j, k, i)] = pp.second; }
          int pj = 0, pk = 0, pi = 0, run = 0; for (auto& r : rows) { int j = std::get<0>(r.first), k = std::get<1>(r.first), i = std::get<2>(r.first); u32 c = r.second;
              if (!run || j != pj || k != pk || i != pi + 1 || run >= 16) { if (run) o += "\n"; L("paints %d %d %d", i, j, k); run = 0; }
              if ((c & 255) == (c >> 8 & 255) && (c & 255) == (c >> 16 & 255)) L(" %02x", c & 255); else L(" %02x%02x%02x", c & 255, c >> 8 & 255, c >> 16 & 255); pj = j; pk = k; pi = i; run++; }
          if (run) o += "\n"; }
        for (auto& e : enemies) { L("enemy %s f %d %s %s %s hp %d", quote(e.name).c_str(), e.floor, f2(e.p.x, x1), f2(e.p.z, x2), f2(roundf(e.yaw * 180 / PI), x3), e.hp); if (e.kind != "zombie") L(" kind %s", e.kind.c_str()); if (e.senseR != 3 || e.quietR != 7 || e.loudR != 14) L(" aware %s %s %s", f2(e.senseR, x1), f2(e.quietR, x2), f2(e.loudR, x3)); if (!e.desc.empty()) L(" desc %s", quote(e.desc).c_str()); o += "\n"; }
        for (auto& s : mobSpeed) if (fabsf(s.second - 1) > .001f) L("speed %s %.2f\n", s.first.c_str(), s.second);
        for (auto& s : mobTurn) if (fabsf(s.second - 1) > .001f) L("turn %s %.2f\n", s.first.c_str(), s.second);
        for (auto& s : mobStun) L("stun %s %.2f %.2f %.2f\n", s.first.c_str(), s.second.mn, s.second.mx, s.second.decay);
        return o;
    }
    bool save(const std::string& file) const { std::string t = text(); FILE* f = fopen(file.c_str(), "wb"); if (!f) return false; fwrite(t.data(), 1, t.size(), f); fclose(f); return true; }

    // backgrounds go stale when geometry, lighting or bake settings change (names and descriptions don't count)
    void rehash() {
        for (auto& x : boxes) fitProp(x);
        std::string s = "geo2|"; char b[256];   // bump when build() changes, so old bakes go stale
        for (auto& f : floors) { snprintf(b, sizeof b, "L%.2f|", f.elev); s += b; }
        for (auto& r : rooms) { snprintf(b, sizeof b, "R%d %.2f %d %d %d %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f|", r.floor, r.h, r.fmat, r.wmat, r.cmat, r.fcol.x, r.fcol.y, r.fcol.z, r.wcol.x, r.wcol.y, r.wcol.z, r.ccol.x, r.ccol.y, r.ccol.z); s += b; if (r.sky) s += "sky "; for (auto& p : r.pts) { snprintf(b, sizeof b, "%.2f %.2f ", p.x, p.z); s += b; } }
        for (auto& o : openings) { snprintf(b, sizeof b, "O%d %d %d %.2f %.2f %.2f %.2f %.2f %.2f %.2f|", o.floor, o.door, o.type, o.a.x, o.a.z, o.b.x, o.b.z, o.lo, o.hi, o.depth); s += b; }
        for (auto& x : boxes) { snprintf(b, sizeof b, "B%d %.2f %.2f %.2f %.2f %.2f %.2f %.2f %d %.2f %.2f %.2f|", x.floor, x.c.x, x.c.z, x.w, x.d, x.h, x.yaw, x.y, x.mat, x.col.x, x.col.y, x.col.z); s += b; if (!x.model.empty()) { snprintf(b, sizeof b, "M%s %.3f|", x.model.c_str(), x.scale); s += b; } }
        for (auto& l : lights) { if (l.sentry) continue; snprintf(b, sizeof b, "%.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f|", l.p.x, l.p.y, l.p.z, l.col.x, l.col.y, l.col.z, l.radius, l.power); s += b; }
        for (auto& pp : paint) { snprintf(b, sizeof b, "P%lld %u|", pp.first, pp.second); s += b; }
        snprintf(b, sizeof b, "amb %.3f %.3f %.3f", ambient.x, ambient.y, ambient.z); s += b; geoHash = fnv(s.data(), s.size());
    }
    u32 camHash(const Cam& c) const { int v[8] = { (int)lroundf(c.pos.x * 100), (int)lroundf(c.pos.y * 100), (int)lroundf(c.pos.z * 100), (int)lroundf(c.tgt.x * 100), (int)lroundf(c.tgt.y * 100), (int)lroundf(c.tgt.z * 100), (int)lroundf(c.fov * 10), bake.ss * 1000 + (int)(bake.mdec * 100) }; return fnv(v, sizeof v, geoHash); }
    void snapCam(Cam& c) { auto r = [](float& x) { x = roundf(x * 100) / 100; }; r(c.pos.x); r(c.pos.y); r(c.pos.z); r(c.tgt.x); r(c.tgt.y); r(c.tgt.z); c.fov = roundf(c.fov * 10) / 10; }

    void addQuad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 nrm, int kind, int mat, vec3 col, int room, int floor, vec3 o, vec3 tu, vec3 tv) {
        Face fc; fc.n = 4; fc.p[0] = a; fc.p[1] = b; fc.p[2] = c; fc.p[3] = d; fc.nrm = nrm; fc.kind = kind; fc.mat = mat; fc.col = col; fc.room = room; fc.floor = floor; fc.o = o; fc.tu = tu; fc.tv = tv;
        fc.su = 0; fc.sv = 0; for (int i = 0; i < 4; i++) { fc.su = tmax(fc.su, dot(fc.p[i] - o, tu)); fc.sv = tmax(fc.sv, dot(fc.p[i] - o, tv)); } faces.push_back(fc);
    }
    // a prop's box follows its model's size (a missing model keeps a small placeholder box)
    static const Model* fitProp(Box& b) {
        if (b.model.empty()) return nullptr; const Model* md = g_models.get(b.model); if (!md || !md->ok) return nullptr;
        auto r2 = [](float v) { return tmax(.01f, roundf(v * 1000) / 1000); }; b.w = r2((md->mx.x - md->mn.x) * b.scale); b.d = r2((md->mx.z - md->mn.z) * b.scale); b.h = r2(md->mx.y * b.scale); return md;
    }
    float roomHeightAt(int f, P2 p) const { for (auto& r : rooms) if (r.floor == f && pointInPoly(r.pts, p)) return r.h; return 3; }
    int roomAt(int f, P2 p) const { for (size_t i = 0; i < rooms.size(); i++) if (rooms[i].floor == f && pointInPoly(rooms[i].pts, p)) return (int)i; return -1; }
    int doorByName(const std::string& n) const { for (size_t i = 0; i < openings.size(); i++) if (openings[i].door && openings[i].name == n) return (int)i; return -1; }

    // where a door's passage lies: centre-line offsets of the walls it cuts (filled in by build)
    std::vector<float> doorMn, doorMx; std::vector<int> doorRoom, doorRoomA, doorRoomB;   // A: the room whose wall is at doorMn, B: at doorMx

    void build() {
        faces.clear(); solid.clear(); walkPolys.clear(); blockPolys.clear(); walkFloor.clear(); blockFloor.clear();
        struct Cut { float t0, t1, lo, hi; bool door; };
        doorMn.assign(openings.size(), 1e9f); doorMx.assign(openings.size(), -1e9f); doorRoom.assign(openings.size(), -1); doorRoomA.assign(openings.size(), -1); doorRoomB.assign(openings.size(), -1);
        for (size_t ri = 0; ri < rooms.size(); ri++) {
            Room& r = rooms[ri]; if (r.pts.size() < 3) continue; bool ccw = polyArea(r.pts) > 0; float E = elev(r.floor);
            for (size_t i = 0; i < r.pts.size(); i++) {
                P2 a = r.pts[i], b = r.pts[(i + 1) % r.pts.size()]; P2 ab = sub2(b, a); float L = len2d(ab); if (L < 1e-4f) continue; P2 d = P(ab.x / L, ab.z / L);
                P2 inw = ccw ? P(-d.z, d.x) : P(d.z, -d.x);
                std::vector<Cut> cuts;
                for (size_t oi = 0; oi < openings.size(); oi++) {
                    const Opening& o = openings[oi]; if (o.floor != r.floor) continue; P2 od = sub2(o.b, o.a); float ol = len2d(od); if (ol < 1e-4f) continue; od = P(od.x / ol, od.z / ol);
                    if (fabsf(cross2(d, od)) > .03f) continue; float off = cross2(d, sub2(o.a, a)); if (fabsf(off) > o.depth * .5f + 1e-3f) continue;
                    float t0 = dot2(sub2(o.a, a), d), t1 = dot2(sub2(o.b, a), d); if (t0 > t1) std::swap(t0, t1); t0 = tmax(t0, 0.0f); t1 = tmin(t1, L); if (t1 - t0 < .01f) continue;
                    cuts.push_back({ t0, t1, o.lo, tmin(o.hi, r.h), o.door && o.type == DOOR_OPEN });
                    P2 on = P(-od.z, od.x); float eo = dot2(sub2(a, o.a), on); if (eo < doorMn[oi]) { doorMn[oi] = eo; doorRoomA[oi] = (int)ri; } if (eo > doorMx[oi]) { doorMx[oi] = eo; doorRoomB[oi] = (int)ri; } if (doorRoom[oi] < 0) doorRoom[oi] = (int)ri;
                }
                std::vector<float> bp = { 0, L }; for (auto& c : cuts) { bp.push_back(c.t0); bp.push_back(c.t1); } std::sort(bp.begin(), bp.end());
                for (size_t k = 0; k + 1 < bp.size(); k++) {
                    float ta = bp[k], tb = bp[k + 1]; if (tb - ta < 1e-4f) continue; float tm = (ta + tb) * .5f;
                    std::vector<std::pair<float, float>> cov; bool pass = false; for (auto& c : cuts) if (tm > c.t0 && tm < c.t1) { cov.push_back(std::make_pair(c.lo, c.hi)); if (c.door) pass = true; }
                    std::sort(cov.begin(), cov.end()); float y = 0; std::vector<std::pair<float, float>> solidY;
                    for (auto& c : cov) { if (c.first > y + 1e-4f) solidY.push_back(std::make_pair(y, c.first)); y = tmax(y, c.second); } if (y < r.h - 1e-4f) solidY.push_back(std::make_pair(y, r.h));
                    P2 pa = P(a.x + d.x * ta, a.z + d.z * ta), pb = P(a.x + d.x * tb, a.z + d.z * tb);
                    for (auto& s : solidY) addQuad(V(pa.x, E + s.first, pa.z), V(pb.x, E + s.first, pb.z), V(pb.x, E + s.second, pb.z), V(pa.x, E + s.second, pa.z), V(inw.x, 0, inw.z), K_WALL, r.wmat, r.wcol, (int)ri, r.floor, V(a.x, E, a.z), V(d.x, 0, d.z), V(0, 1, 0));
                    bool anyCut = !cov.empty(); bool isDoorGap = false; for (auto& c : cuts) if (tm > c.t0 && tm < c.t1 && c.lo < .05f) isDoorGap = true;
                    if (!pass && !(anyCut && isDoorGap)) solid.push_back({ pa, pb, r.floor });
                }
            }
            std::vector<int> tri; triangulate(r.pts, tri);
            for (size_t k = 0; k + 2 < tri.size(); k += 3) {
                P2 p0 = r.pts[tri[k]], p1 = r.pts[tri[k + 1]], p2 = r.pts[tri[k + 2]];
                Face f; f.n = 3; f.p[0] = V(p0.x, E, p0.z); f.p[1] = V(p1.x, E, p1.z); f.p[2] = V(p2.x, E, p2.z); f.nrm = V(0, 1, 0); f.kind = K_FLOOR; f.mat = r.fmat; f.col = r.fcol; f.room = (int)ri; f.floor = r.floor; f.o = V(0, E, 0); f.tu = V(1, 0, 0); f.tv = V(0, 0, 1); f.su = f.sv = 1e3f; faces.push_back(f);
                if (!r.sky) { Face c = f; for (int j = 0; j < 3; j++) c.p[j].y = E + r.h; c.nrm = V(0, -1, 0); c.kind = K_CEIL; c.mat = r.cmat; c.col = r.ccol; faces.push_back(c); }
            }
            walkPolys.push_back(r.pts); walkFloor.push_back(r.floor);
        }
        // passages through thick walls, and door leaves for transition doors
        for (size_t oi = 0; oi < openings.size(); oi++) {
            openings[oi].paneOk = false; const Opening& o = openings[oi]; if (doorRoom[oi] < 0) continue; P2 od = sub2(o.b, o.a); float ol = len2d(od); if (ol < 1e-4f) continue; od = P(od.x / ol, od.z / ol); P2 on = P(-od.z, od.x);
            float mn = doorMn[oi], mx = doorMx[oi]; const Room& r = rooms[doorRoom[oi]]; float E = elev(o.floor); int fl = o.floor;
            openings[oi].paneOff = (mn + mx) * .5f; openings[oi].paneOk = true;
            if (o.door) { std::vector<P2> pr = { add2(o.a, mul2(on, mn - .02f)), add2(o.b, mul2(on, mn - .02f)), add2(o.b, mul2(on, mx + .02f)), add2(o.a, mul2(on, mx + .02f)) }; walkPolys.push_back(pr); walkFloor.push_back(fl); }
            if (o.door && o.type == DOOR_TRANSITION) {
                float mid = (mn + mx) * .5f; P2 p0 = add2(o.a, mul2(on, mid)), p1 = add2(o.b, mul2(on, mid)); float hi = o.hi;
                int rA = doorRoomA[oi] >= 0 ? doorRoomA[oi] : doorRoom[oi], rB = doorRoomB[oi] >= 0 ? doorRoomB[oi] : doorRoom[oi];
                for (int s = 0; s < 2; s++) { vec3 n = s ? V(-on.x, 0, -on.z) : V(on.x, 0, on.z); P2 q0 = add2(p0, mul2(on, s ? -.025f : .025f)), q1 = add2(p1, mul2(on, s ? -.025f : .025f)); P2 st = s ? q1 : q0, dirv = s ? P(-od.x, -od.z) : od;
                    addQuad(V(q0.x, E, q0.z), V(q1.x, E, q1.z), V(q1.x, E + hi, q1.z), V(q0.x, E + hi, q0.z), n, K_DOOR, M_DOOR, V(.46f, .30f, .19f), s ? rA : rB, fl, V(st.x, E, st.z), V(dirv.x, 0, dirv.z), V(0, 1, 0)); }
                solid.push_back({ p0, p1, fl });
            }
            if (mx - mn < .02f) continue;
            // the passage through the wall gap: each half (wall face to the midline, where the door leaf sits) is finished like the room it opens onto
            float mid = (mn + mx) * .5f; P2 e[2] = { o.a, o.b };
            for (int half = 0; half < 2; half++) {
                int rid = half ? (doorRoomB[oi] >= 0 ? doorRoomB[oi] : doorRoom[oi]) : (doorRoomA[oi] >= 0 ? doorRoomA[oi] : doorRoom[oi]); const Room& rr = rooms[rid];
                float h0 = half ? mid : mn, h1 = half ? mx : mid;
                for (int s = 0; s < 2; s++) {
                    P2 p0 = add2(e[s], mul2(on, h0)), p1 = add2(e[s], mul2(on, h1)); vec3 n = s == 0 ? V(od.x, 0, od.z) : V(-od.x, 0, -od.z);
                    addQuad(V(p0.x, E + o.lo, p0.z), V(p1.x, E + o.lo, p1.z), V(p1.x, E + o.hi, p1.z), V(p0.x, E + o.hi, p0.z), n, K_WALL, rr.wmat, rr.wcol, rid, fl, V(p0.x, E, p0.z), V(on.x, 0, on.z), V(0, 1, 0));
                    if (o.door) solid.push_back({ p0, p1, fl });
                }
                P2 c0 = add2(o.a, mul2(on, h0)), c1 = add2(o.b, mul2(on, h0)), c2 = add2(o.b, mul2(on, h1)), c3 = add2(o.a, mul2(on, h1));
                addQuad(V(c0.x, E + o.hi, c0.z), V(c1.x, E + o.hi, c1.z), V(c2.x, E + o.hi, c2.z), V(c3.x, E + o.hi, c3.z), V(0, -1, 0), K_WALL, rr.wmat, rr.wcol, rid, fl, V(c0.x, E, c0.z), V(od.x, 0, od.z), V(on.x, 0, on.z));
                addQuad(V(c0.x, E + o.lo, c0.z), V(c1.x, E + o.lo, c1.z), V(c2.x, E + o.lo, c2.z), V(c3.x, E + o.lo, c3.z), V(0, 1, 0), o.door ? K_FLOOR : K_WALL, o.door ? rr.fmat : rr.wmat, o.door ? rr.fcol : rr.wcol, rid, fl, V(0, E, 0), V(1, 0, 0), V(0, 0, 1));
                if (o.door) { faces.back().su = faces.back().sv = 1e3f; }
            }
        }
        for (auto& b : boxes) {
            if (b.pickup) continue;   // items are drawn live (they can be taken), never baked or collided with
            float c = cosf(b.yaw * PI / 180), s = sinf(b.yaw * PI / 180); P2 ax = P(c, s), az = P(-s, c); float E = elev(b.floor); int rm = roomAt(b.floor, b.c);
            P2 q[4]; float hw = b.w * .5f, hd = b.d * .5f; float sx[4] = { -hw, hw, hw, -hw }, sz[4] = { -hd, -hd, hd, hd };
            for (int i = 0; i < 4; i++) q[i] = P(b.c.x + ax.x * sx[i] + az.x * sz[i], b.c.z + ax.z * sx[i] + az.z * sz[i]);
            float y0 = E + b.y, y1 = E + b.y + b.h;
            if (const Model* md = fitProp(b)) {   // a prop: its triangles, placed and turned like the box it fills
                hw = b.w * .5f; hd = b.d * .5f; float px[4] = { -hw, hw, hw, -hw }, pz[4] = { -hd, -hd, hd, hd };
                for (int i = 0; i < 4; i++) q[i] = P(b.c.x + ax.x * px[i] + az.x * pz[i], b.c.z + ax.z * px[i] + az.z * pz[i]);
                auto W = [&](vec3 p) { p = p * b.scale; return V(b.c.x + ax.x * p.x + az.x * p.z, y0 + p.y, b.c.z + ax.z * p.x + az.z * p.z); };
                auto Wd = [&](vec3 n) { return V(ax.x * n.x + az.x * n.z, n.y, ax.z * n.x + az.z * n.z); };
                for (const MTri& t : md->tris) { Face f; f.n = 3; for (int j = 0; j < 3; j++) { f.p[j] = W(t.p[j]); f.vn[j] = Wd(t.n[j]); f.uv[j][0] = t.uv[j][0]; f.uv[j][1] = t.uv[j][1]; } f.p[3] = f.p[2];
                    vec3 n = cross(f.p[1] - f.p[0], f.p[2] - f.p[0]); float nl = len(n); if (nl < 1e-12f) continue; n = n * (1 / nl); if (dot(n, f.vn[0] + f.vn[1] + f.vn[2]) < 0) n = -n;
                    f.nrm = n; f.kind = K_BOX; f.mat = M_MODEL; f.col = t.tint; f.img = t.img; f.room = rm; f.floor = b.floor; f.o = f.p[0]; f.tu = V(1, 0, 0); f.tv = V(0, 1, 0); faces.push_back(f); }
                if (b.y < 1.5f && b.w * b.d > .02f) { for (int i = 0; i < 4; i++) solid.push_back({ q[i], q[(i + 1) % 4], b.floor }); std::vector<P2> bp(q, q + 4); blockPolys.push_back(bp); blockFloor.push_back(b.floor); }
                continue;
            }
            for (int i = 0; i < 4; i++) { P2 p0 = q[i], p1 = q[(i + 1) % 4]; P2 dd = sub2(p1, p0); float L = tmax(1e-4f, len2d(dd)); P2 d = P(dd.x / L, dd.z / L); P2 out = P(d.z, -d.x); if (dot2(out, sub2(p0, b.c)) < 0) out = P(-out.x, -out.z);
                addQuad(V(p0.x, y0, p0.z), V(p1.x, y0, p1.z), V(p1.x, y1, p1.z), V(p0.x, y1, p0.z), V(out.x, 0, out.z), K_BOX, b.mat, b.col, rm, b.floor, V(p0.x, y0, p0.z), V(d.x, 0, d.z), V(0, 1, 0)); if (b.y < 1.5f) solid.push_back({ p0, p1, b.floor }); }
            addQuad(V(q[0].x, y1, q[0].z), V(q[1].x, y1, q[1].z), V(q[2].x, y1, q[2].z), V(q[3].x, y1, q[3].z), V(0, 1, 0), K_BOX, b.mat, b.col, rm, b.floor, V(q[0].x, y1, q[0].z), V(ax.x, 0, ax.z), V(az.x, 0, az.z));
            if (b.y < 1.5f) { std::vector<P2> bp(q, q + 4); blockPolys.push_back(bp); blockFloor.push_back(b.floor); }
        }
        bvh.tris.clear();
        for (size_t i = 0; i < faces.size(); i++) { const Face& f = faces[i]; BTri t; t.face = (int)i; t.a = f.p[0]; t.e1 = f.p[1] - f.p[0]; t.e2 = f.p[2] - f.p[0]; bvh.tris.push_back(t); if (f.n == 4) { t.a = f.p[0]; t.e1 = f.p[2] - f.p[0]; t.e2 = f.p[3] - f.p[0]; bvh.tris.push_back(t); } }
        bvh.build();
        minX = minZ = 1e9f; maxX = maxZ = -1e9f; for (auto& r : rooms) for (auto& p : r.pts) { minX = tmin(minX, p.x); maxX = tmax(maxX, p.x); minZ = tmin(minZ, p.z); maxZ = tmax(maxZ, p.z); }
        if (minX > maxX) { minX = minZ = 0; maxX = maxZ = 10; }
        grids.assign(floors.size(), WalkGrid()); for (size_t f = 0; f < floors.size(); f++) buildGrid((int)f, .25f);
    }
    void buildGrid(int fl, float radius) {
        WalkGrid& g = grids[fl]; g.x0 = minX - .5f; g.z0 = minZ - .5f; g.nx = (int)((maxX - minX + 1) / g.cell) + 1; g.nz = (int)((maxZ - minZ + 1) / g.cell) + 1; g.m.assign((size_t)g.nx * g.nz, 0);
        auto cells = [&](float a, float b, float c, float d, auto fn) { for (int k = tmax(0, (int)((c - g.z0) / g.cell)); k < tmin(g.nz, (int)((d - g.z0) / g.cell) + 2); k++) for (int i = tmax(0, (int)((a - g.x0) / g.cell)); i < tmin(g.nx, (int)((b - g.x0) / g.cell) + 2); i++) fn(i, k, P(g.x0 + (i + .5f) * g.cell, g.z0 + (k + .5f) * g.cell)); };
        for (size_t pi = 0; pi < walkPolys.size(); pi++) { if (walkFloor[pi] != fl) continue; auto& poly = walkPolys[pi]; float a = 1e9f, b = -1e9f, c = 1e9f, d = -1e9f; for (auto& p : poly) { a = tmin(a, p.x); b = tmax(b, p.x); c = tmin(c, p.z); d = tmax(d, p.z); }
            cells(a, b, c, d, [&](int i, int k, P2 q) { if (pointInPoly(poly, q)) g.m[k * g.nx + i] = 1; }); }
        for (size_t pi = 0; pi < blockPolys.size(); pi++) { if (blockFloor[pi] != fl) continue; auto& poly = blockPolys[pi]; float a = 1e9f, b = -1e9f, c = 1e9f, d = -1e9f; for (auto& p : poly) { a = tmin(a, p.x); b = tmax(b, p.x); c = tmin(c, p.z); d = tmax(d, p.z); }
            cells(a, b, c, d, [&](int i, int k, P2 q) { if (pointInPoly(poly, q)) g.m[k * g.nx + i] = 0; }); }
        for (auto& s : solid) { if (s.floor != fl) continue; cells(tmin(s.a.x, s.b.x) - radius, tmax(s.a.x, s.b.x) + radius, tmin(s.a.z, s.b.z) - radius, tmax(s.a.z, s.b.z) + radius, [&](int i, int k, P2 q) { if (segDist(q, s.a, s.b) < radius) g.m[k * g.nx + i] = 0; }); }
    }
    P2 nearestWalkable(int f, P2 p) const { if (walk(f, p.x, p.z)) return p; for (float r = .05f; r < 8; r += .05f) for (int a = 0; a < 32; a++) { P2 q = P(p.x + cosf(a * PI / 16) * r, p.z + sinf(a * PI / 16) * r); if (walk(f, q.x, q.z)) return q; } return p; }
};

// ---- surface materials (the baker's "renderer textures"): sRGB albedo at a point on a face ----
static vec3 albedo(const Face& f, vec3 p) {
    if (f.mat == M_MODEL) { float a, b, c; bary3(f, p, a, b, c); vec3 s = g_models.sample(f.img, f.uv[0][0] * a + f.uv[1][0] * b + f.uv[2][0] * c, f.uv[0][1] * a + f.uv[1][1] * b + f.uv[2][1] * c); return V(s.x * f.col.x, s.y * f.col.y, s.z * f.col.z); }
    float s = dot(p - f.o, f.tu), t = dot(p - f.o, f.tv); vec3 c = f.col; float y = t;
    auto n2 = [&](float a, float b, u32 sd, float sc) { return fbm(a * sc, b * sc, sd, 3); };
    switch (f.mat) {
    case M_PLASTER: return c * (0.90f + 0.12f * n2(s, t, 11, 2.5f) + 0.04f * (hashf((int)(s * 90), (int)(t * 90), 3) - .5f));
    case M_CEIL: { float g = (fmodf(fabsf(s) + 100, .6f) < .012f || fmodf(fabsf(t) + 100, .6f) < .012f) ? .78f : 1.0f; return c * g * (0.93f + 0.08f * n2(s, t, 5, 3)); }
    case M_PANEL: {
        if (y < .12f) return V(.16f, .11f, .08f) * (0.9f + .2f * n2(s, y, 4, 8));
        if (y < .9f) { float px = fmodf(fabsf(s) + 100, .6f); float groove = (px < .02f || y < .16f || y > .86f) ? .7f : 1.0f; return V(.34f, .22f, .13f) * groove * (0.85f + .25f * n2(s * 6, y * .6f, 8, 3)); }
        if (y < .96f) return V(.26f, .17f, .10f) * (y > .93f ? 1.15f : .9f);
        return c * (0.90f + 0.12f * n2(s, t, 11, 2.5f)); }
    case M_BRICK: { float row = floorf(t / .075f); float sx = s + (fmodf(row, 2) ? .11f : 0); float mortar = (fmodf(t, .075f) < .01f || fmodf(fabsf(sx) + 100, .22f) < .01f) ? .55f : 1.0f; return c * mortar * (0.8f + .3f * hashf((int)floorf(sx / .22f), (int)row, 9)) * (0.92f + .1f * n2(s, t, 2, 9)); }
    case M_TILE: { float g = (fmodf(fabsf(s) + 100, .3f) < .008f || fmodf(fabsf(t) + 100, .3f) < .008f) ? .62f : 1.0f; return c * g * (0.94f + .1f * hashf((int)floorf(s / .3f), (int)floorf(t / .3f), 7)) * (0.95f + .07f * n2(s, t, 3, 4)); }
    case M_CHECKER: { int ix = (int)floorf(s / .4f), iz = (int)floorf(t / .4f); float g = (fmodf(fabsf(s) + 100, .4f) < .006f || fmodf(fabsf(t) + 100, .4f) < .006f) ? .5f : 1.0f; vec3 b = ((ix + iz) & 1) ? c * .28f : c; return b * g * (0.95f + .08f * n2(s, t, 3, 4)); }
    case M_WOOD: { float row = floorf(t / .14f); float off = hashf(0, (int)row, 5) * 1.2f; float seam = (fmodf(t + 100, .14f) < .006f || fmodf(s + off + 100, 1.2f) < .006f) ? .55f : 1.0f; float grain = .8f + .35f * fbm(s * 1.5f, t * 30 + row * 7, 13, 3);
        return c * seam * grain * (0.88f + .2f * hashf((int)floorf((s + off) / 1.2f), (int)row, 21)); }
    case M_CARPET: { float b = (fmodf(fabsf(s) + 100, 1.0f) < .05f || fmodf(fabsf(t) + 100, 1.0f) < .05f) ? .8f : 1.0f; return c * b * (0.86f + .22f * hashf((int)(s * 120), (int)(t * 120), 17)) * (0.92f + .12f * n2(s, t, 6, 1.5f)); }
    case M_CONCRETE: return c * (0.8f + .3f * n2(s, t, 19, 1.2f)) * (0.95f + .08f * hashf((int)(s * 80), (int)(t * 80), 1));
    case M_CRATE: { float e = tmin(tmin(s, f.su - s), tmin(t, f.sv - t)); float fr = e < .06f ? .62f : 1.0f; float pl = fmodf(t + 10, .15f) < .008f ? .7f : 1.0f; float br = fabsf((s / tmax(f.su, .01f)) - (t / tmax(f.sv, .01f))) < .05f ? .75f : 1.0f;
        return c * fr * (e < .06f ? 1.0f : pl * br) * (.85f + .25f * fbm(s * 2, t * 20, 31, 3)); }
    case M_METAL: { float e = tmin(tmin(s, f.su - s), tmin(t, f.sv - t)); return c * (e < .015f ? 1.25f : 1.0f) * (0.9f + .12f * n2(s, t, 41, 3)); }
    case M_MUD: {   // wet churned mud: furrows along the way, standing puddles that catch the sky
        float n = fbm(s * .4f, t * .4f, 51, 4), fur = fbm(s * 3.2f, t * .25f, 53, 3), g = hashf((int)floorf(s * 60), (int)floorf(t * 60), 55);
        vec3 b = c * (.72f + .4f * fur + .08f * g); if (n > .6f) { float w = smooth(.6f, .67f, n); b = mix(b, V(.06f, .065f, .075f) + c * .12f, w * .85f); } return b; }
    case M_SLAB: {  // precast concrete slabs 2.5 x 3 m: dark seams, lifting holes, rain streaks running down, grime at the foot
        float ps = fmodf(fabsf(s) + 1000, 2.5f), pt = fmodf(t + 1000, 3.0f); float seam = (ps < .03f || pt < .035f) ? .42f : 1.0f;
        float streak = .7f + .38f * fbm(s * 7, t * .12f, 61, 3), grime = t < .9f ? .55f + .45f * (t / .9f) : 1.0f;
        vec3 b = c * seam * streak * grime * (.88f + .14f * n2(s, t, 63, 2)) * (.9f + .2f * hashf((int)floorf(s / 2.5f), (int)floorf(t / 3), 65));
        auto hole = [&](float x, float y) { return (ps - x) * (ps - x) + (pt - y) * (pt - y) < .0028f; }; if (hole(.4f, 2.6f) || hole(2.1f, 2.6f)) b = b * .3f; return b; }
    case M_CLOCK: {   // a round wall clock on a wooden board: cream face, 12 ticks, hands stopped at 3:47
        float W = tmax(f.su, .05f), H = tmax(f.sv, .05f); float u = s / W * 2 - 1, v = t / H * 2 - 1; float r = sqrtf(u * u + v * v);
        if (r > 1) return c * (.8f + .25f * fbm(s * 3, t * 30, 61, 2));               // the board behind it
        if (r > .88f) return V(.12f, .1f, .08f);                                        // the black rim
        float a = atan2f(u, v); float tick = fmodf(a / (2 * PI) * 12 + 12.5f, 1.0f) - .5f; if (r > .7f && fabsf(tick) < (r > .8f ? .09f : .05f)) return V(.1f, .09f, .08f);
        auto hand = [&](float ang, float l, float wd) { float hx = sinf(ang), hy = cosf(ang); float al = u * hx + v * hy, pe = fabsf(u * hy - v * hx); return al > -.08f && al < l && pe < wd; };
        if (hand((3 + 47 / 60.0f) / 12 * 2 * PI, .48f, .07f) || hand(47 / 60.0f * 2 * PI, .72f, .05f) || r < .07f) return V(.08f, .07f, .06f);
        return V(.86f, .82f, .7f) * (.92f + .1f * fbm(s * 9, t * 9, 63, 2)) * (1 - .25f * r * r); }
    case M_DOOR: {   // a panelled wooden door with a brass knob, in face-local coordinates (s across, t up)
        float W = tmax(f.su, .3f), H = tmax(f.sv, 1.0f); float grain = .82f + .3f * fbm(s * 2, t * 25, 77, 3); vec3 w = c * grain;
        float e = tmin(tmin(s, W - s), tmin(t, H - t)); if (e < .05f) return w * .8f;
        bool inUpper = s > .14f && s < W - .14f && t > H * .52f && t < H - .14f, inLower = s > .14f && s < W - .14f && t > .16f && t < H * .46f;
        if (inUpper || inLower) { float ie = tmin(tmin(s - .14f, W - .14f - s), inUpper ? tmin(t - H * .52f, H - .14f - t) : tmin(t - .16f, H * .46f - t)); return w * (ie < .025f ? .62f : .9f); }
        float kx = W - .12f, ky = H * .49f; if ((s - kx) * (s - kx) + (t - ky) * (t - ky) < .028f * .028f) return V(.85f, .7f, .3f);
        return w; }
    }
    return c;
}
