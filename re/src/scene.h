// scene.h - the scene file (rooms traced from a floor plan, doors, windows, boxes, lights, cameras and their zones),
// the plain geometry built from it, a BVH for the background baker, and the walkable-area grid used for collision.
// Units are metres. x runs east, z runs south (down the floor plan), y is up. Floors sit at y = 0.
#pragma once
#include "base.h"

enum Kind { K_FLOOR, K_WALL, K_CEIL, K_BOX };
enum Mat { M_PLASTER, M_PANEL, M_TILE, M_CHECKER, M_WOOD, M_CARPET, M_CONCRETE, M_BRICK, M_CRATE, M_METAL, M_CEIL, M_COUNT };
static const char* MAT_NAMES[M_COUNT] = { "plaster", "panel", "tile", "checker", "wood", "carpet", "concrete", "brick", "crate", "metal", "ceiling" };
static int matByName(const std::string& s) { for (int i = 0; i < M_COUNT; i++) if (s == MAT_NAMES[i]) return i; return -1; }

struct Face {
    int n = 4; vec3 p[4]; vec3 nrm; int kind = K_WALL, mat = M_PLASTER, room = -1; vec3 col;
    vec3 o, tu, tv; float su = 1, sv = 1;   // local frame: s = dot(p-o,tu) in [0,su], t = dot(p-o,tv) in [0,sv]
};
struct Room { std::string name; std::vector<P2> pts; float h = 3; int fmat = M_TILE, wmat = M_PLASTER, cmat = M_CEIL; vec3 fcol = { .6f, .58f, .52f }, wcol = { .6f, .58f, .52f }, ccol = { .7f, .7f, .68f }; };
struct Opening { P2 a, b; float lo = 0, hi = 2.2f, depth = .6f; bool door = true; };
struct Box { P2 c; float w = 1, d = 1, h = 1, yaw = 0, y = 0; int mat = M_CRATE; vec3 col = { .55f, .42f, .28f }; };
struct Light { vec3 p, col; float radius = 6, power = 1; };
struct Cam { std::string name; vec3 pos, tgt; float fov = 50; std::vector<P2> zone; };
struct Seg { P2 a, b; };
struct BakeCfg { int ss = 3; float mdec = 1.0f, exposure = 1.0f, grain = .015f; bool dither = true; int ao = 6; };

static inline float cross2(P2 a, P2 b) { return a.x * b.z - a.z * b.x; }
static inline P2 sub2(P2 a, P2 b) { return P(a.x - b.x, a.z - b.z); }
static inline float dot2(P2 a, P2 b) { return a.x * b.x + a.z * b.z; }
static inline float len2d(P2 a) { return sqrtf(a.x * a.x + a.z * a.z); }
static bool pointInPoly(const std::vector<P2>& p, P2 q) {
    bool in = false; for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) { if ((p[i].z > q.z) != (p[j].z > q.z) && q.x < (p[j].x - p[i].x) * (q.z - p[i].z) / (p[j].z - p[i].z) + p[i].x) in = !in; } return in;
}
static float segDist(P2 p, P2 a, P2 b) { P2 ab = sub2(b, a); float t = clampf(dot2(sub2(p, a), ab) / tmax(1e-9f, dot2(ab, ab)), 0, 1); return len2d(sub2(p, P(a.x + ab.x * t, a.z + ab.z * t))); }
static float polyArea(const std::vector<P2>& p) { float a = 0; for (size_t i = 0; i < p.size(); i++) { P2 u = p[i], v = p[(i + 1) % p.size()]; a += u.x * v.z - v.x * u.z; } return a * .5f; }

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
    // nearest hit; returns triangle index or -1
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

// ---- walkable-area mask (5cm cells): inside a room or a doorway, away from walls and boxes ----
struct WalkGrid {
    float x0 = 0, z0 = 0, cell = .05f; int nx = 0, nz = 0; std::vector<u8> m;
    bool ok(float x, float z) const { int i = (int)floorf((x - x0) / cell), k = (int)floorf((z - z0) / cell); if (i < 0 || k < 0 || i >= nx || k >= nz) return false; return m[k * nx + i] != 0; }
};

struct Scene {
    std::string path, name = "untitled", planPath; float planPPM = 50, planX = 0, planZ = 0;
    vec3 ambient = { .10f, .10f, .12f }; vec3 fogCol = { 0, 0, 0 }; float fogNear = 7, fogFar = 18;
    std::vector<Room> rooms; std::vector<Opening> openings; std::vector<Box> boxes; std::vector<Light> lights; std::vector<Cam> cams;
    P2 spawn = { 0, 0 }; float spawnYaw = 0; BakeCfg bake;
    std::vector<std::string> keep;     // the hand-written lines (rooms, doors...) kept verbatim when the editor saves
    // derived
    std::vector<Face> faces; std::vector<Seg> solid; std::vector<std::vector<P2>> walkPolys, blockPolys; BVH bvh; WalkGrid grid; u32 geoHash = 0;
    float minX = 0, minZ = 0, maxX = 10, maxZ = 10; std::string err;

    static std::vector<std::string> toks(const std::string& l) { std::vector<std::string> t; std::string c; for (char ch : l) { if (ch == '#') break; if (ch == ' ' || ch == '\t' || ch == ',' || ch == '\r') { if (!c.empty()) t.push_back(c), c.clear(); } else c += ch; } if (!c.empty()) t.push_back(c); return t; }
    static float F(const std::vector<std::string>& t, size_t i, float d = 0) { return i < t.size() ? (float)atof(t[i].c_str()) : d; }

    bool load(const std::string& file) {
        FILE* f = fopen(file.c_str(), "rb"); if (!f) { err = "cannot open " + file; return false; }
        std::string all; char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0) all.append(buf, n); fclose(f);
        *this = Scene(); path = file; std::vector<std::string> lines; { std::string c; for (char ch : all) { if (ch == '\n') { lines.push_back(c); c.clear(); } else c += ch; } if (!c.empty()) lines.push_back(c); }
        Room* cur = 0; std::string geoText;
        for (size_t li = 0; li < lines.size(); li++) {
            std::vector<std::string> t = toks(lines[li]); const std::string& raw = lines[li];
            std::string k = t.empty() ? "" : t[0];
            bool editorLine = k == "camera" || k == "light" || k == "spawn" || k == "ambient" || raw.find("# -- written by the editor") == 0;
            if (!editorLine) { keep.push_back(raw); geoText += raw; geoText += '\n'; }
            if (t.empty()) continue;
            if (cur) { if (k == "end") { cur = 0; continue; } if (isdigit((u8)k[0]) || k[0] == '-' || k[0] == '.') { for (size_t i = 0; i + 1 < t.size(); i += 2) cur->pts.push_back(P(F(t, i), F(t, i + 1))); continue; } cur = 0; }
            if (k == "name") { name = raw.substr(raw.find("name") + 4); while (!name.empty() && (name[0] == ' ' || name[0] == '\t')) name.erase(0, 1); while (!name.empty() && (name.back() == '\r' || name.back() == ' ')) name.pop_back(); }
            else if (k == "plan") { planPath = t.size() > 1 ? t[1] : ""; planPPM = F(t, 2, 50); planX = F(t, 3); planZ = F(t, 4); }
            else if (k == "ambient") ambient = V(F(t, 1), F(t, 2), F(t, 3));
            else if (k == "fog") { fogNear = F(t, 1, 7); fogFar = F(t, 2, 18); fogCol = V(F(t, 3), F(t, 4), F(t, 5)); }
            else if (k == "bake") { for (size_t i = 1; i + 1 < t.size(); i += 2) { if (t[i] == "ss") bake.ss = tclamp((int)F(t, i + 1), 1, 6); else if (t[i] == "mdec") bake.mdec = F(t, i + 1); else if (t[i] == "dither") bake.dither = F(t, i + 1) != 0; else if (t[i] == "exposure") bake.exposure = F(t, i + 1); else if (t[i] == "grain") bake.grain = F(t, i + 1); else if (t[i] == "ao") bake.ao = (int)F(t, i + 1); } }
            else if (k == "room") {
                rooms.push_back(Room()); cur = &rooms.back(); cur->name = t.size() > 1 ? t[1] : "room";
                for (size_t i = 2; i < t.size(); i++) {
                    if (t[i] == "h" || t[i] == "height") cur->h = F(t, ++i, 3);
                    else if (t[i] == "floor" || t[i] == "wall" || t[i] == "ceil") { std::string w = t[i]; int m = i + 1 < t.size() ? matByName(t[i + 1]) : -1; if (m >= 0) i++; vec3 c = V(F(t, i + 1, .6f), F(t, i + 2, .6f), F(t, i + 3, .6f)); i += 3;
                        if (w == "floor") { if (m >= 0) cur->fmat = m; cur->fcol = c; } else if (w == "wall") { if (m >= 0) cur->wmat = m; cur->wcol = c; } else { if (m >= 0) cur->cmat = m; cur->ccol = c; } }
                }
            }
            else if (k == "door" || k == "window") {
                Opening o; o.door = k == "door"; o.a = P(F(t, 1), F(t, 2)); o.b = P(F(t, 3), F(t, 4)); if (!o.door) { o.lo = 1.0f; o.hi = 2.2f; }
                for (size_t i = 5; i + 1 < t.size(); i += 2) { if (t[i] == "h" || t[i] == "top") o.hi = F(t, i + 1); else if (t[i] == "sill") o.lo = F(t, i + 1); else if (t[i] == "depth") o.depth = F(t, i + 1); }
                openings.push_back(o);
            }
            else if (k == "box") {
                Box b; b.c = P(F(t, 1), F(t, 2)); b.w = F(t, 3, 1); b.d = F(t, 4, 1); b.h = F(t, 5, 1); size_t i = 6;
                if (i < t.size() && matByName(t[i]) >= 0) { b.mat = matByName(t[i]); i++; if (i + 2 < t.size() + 0 && (isdigit((u8)t[i][0]) || t[i][0] == '.')) { b.col = V(F(t, i), F(t, i + 1), F(t, i + 2)); i += 3; } }
                for (; i + 1 < t.size(); i += 2) { if (t[i] == "yaw") b.yaw = F(t, i + 1); else if (t[i] == "y") b.y = F(t, i + 1); }
                boxes.push_back(b);
            }
            else if (k == "light") { Light l; l.p = V(F(t, 1), F(t, 2), F(t, 3)); l.col = V(F(t, 4, 1), F(t, 5, 1), F(t, 6, 1)); l.radius = F(t, 7, 6); l.power = F(t, 8, 1); lights.push_back(l); }
            else if (k == "camera") {
                Cam c; c.name = t.size() > 1 ? t[1] : "cam"; c.pos = V(F(t, 2), F(t, 3, 2.5f), F(t, 4)); c.tgt = V(F(t, 5), F(t, 6, 1), F(t, 7, 1)); c.fov = F(t, 8, 50);
                for (size_t i = 9; i < t.size(); i++) if (t[i] == "zone") { for (size_t j = i + 1; j + 1 < t.size(); j += 2) c.zone.push_back(P(F(t, j), F(t, j + 1))); break; }
                cams.push_back(c);
            }
            else if (k == "spawn") { spawn = P(F(t, 1), F(t, 2)); spawnYaw = F(t, 3) * PI / 180; }
        }
        while (!keep.empty() && keep.back().find_first_not_of(" \t\r") == std::string::npos) keep.pop_back();
        this->geoText = geoText; rehash(); build(); return true;
    }
    std::string geoText;
    // background hashes cover the hand-written geometry plus the editable lighting; a change makes bakes stale
    void rehash() {
        std::string s = geoText; char lb[256]; for (auto& l : lights) { snprintf(lb, sizeof lb, "%.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f|", l.p.x, l.p.y, l.p.z, l.col.x, l.col.y, l.col.z, l.radius, l.power); s += lb; }
        snprintf(lb, sizeof lb, "amb %.3f %.3f %.3f", ambient.x, ambient.y, ambient.z); s += lb; geoHash = fnv(s.data(), s.size());
    }
    u32 camHash(const Cam& c) const { int v[8] = { (int)lroundf(c.pos.x * 100), (int)lroundf(c.pos.y * 100), (int)lroundf(c.pos.z * 100), (int)lroundf(c.tgt.x * 100), (int)lroundf(c.tgt.y * 100), (int)lroundf(c.tgt.z * 100), (int)lroundf(c.fov * 10), bake.ss * 1000 + (int)(bake.mdec * 100) }; return fnv(v, sizeof v, geoHash); }
    // snap editable values to what the file stores, so a save/reload round trip keeps bakes fresh
    void snapCam(Cam& c) { auto r = [](float& x) { x = roundf(x * 100) / 100; }; r(c.pos.x); r(c.pos.y); r(c.pos.z); r(c.tgt.x); r(c.tgt.y); r(c.tgt.z); c.fov = roundf(c.fov * 10) / 10; }

    bool save(const std::string& file) const {
        FILE* f = fopen(file.c_str(), "wb"); if (!f) return false;
        for (auto& l : keep) fprintf(f, "%s\n", l.c_str());
        fprintf(f, "\n# -- written by the editor: ambient, lights, cameras (x y z  look-at x y z  fov  zone polygon), spawn --\n");
        fprintf(f, "ambient %.3f %.3f %.3f\n", ambient.x, ambient.y, ambient.z);
        for (auto& l : lights) fprintf(f, "light %.2f %.2f %.2f  %.2f %.2f %.2f  %.2f %.2f\n", l.p.x, l.p.y, l.p.z, l.col.x, l.col.y, l.col.z, l.radius, l.power);
        for (auto& c : cams) { fprintf(f, "camera %s  %.2f %.2f %.2f  %.2f %.2f %.2f  %.1f", c.name.c_str(), c.pos.x, c.pos.y, c.pos.z, c.tgt.x, c.tgt.y, c.tgt.z, c.fov); if (!c.zone.empty()) { fprintf(f, "  zone"); for (auto& p : c.zone) fprintf(f, " %.2f %.2f", p.x, p.z); } fprintf(f, "\n"); }
        fprintf(f, "spawn %.2f %.2f %.0f\n", spawn.x, spawn.z, spawnYaw * 180 / PI);
        fclose(f); return true;
    }

    void addQuad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 nrm, int kind, int mat, vec3 col, int room, vec3 o, vec3 tu, vec3 tv) {
        Face fc; fc.n = 4; fc.p[0] = a; fc.p[1] = b; fc.p[2] = c; fc.p[3] = d; fc.nrm = nrm; fc.kind = kind; fc.mat = mat; fc.col = col; fc.room = room; fc.o = o; fc.tu = tu; fc.tv = tv;
        fc.su = 0; fc.sv = 0; for (int i = 0; i < 4; i++) { fc.su = tmax(fc.su, dot(fc.p[i] - o, tu)); fc.sv = tmax(fc.sv, dot(fc.p[i] - o, tv)); } faces.push_back(fc);
    }
    float roomHeightAt(P2 p) const { for (auto& r : rooms) if (pointInPoly(r.pts, p)) return r.h; return 3; }

    void build() {
        faces.clear(); solid.clear(); walkPolys.clear(); blockPolys.clear();
        struct Cut { float t0, t1, lo, hi; bool door; };
        std::vector<float> offMin(openings.size(), 1e9f), offMax(openings.size(), -1e9f); std::vector<int> cutRoom(openings.size(), -1);
        for (size_t ri = 0; ri < rooms.size(); ri++) {
            Room& r = rooms[ri]; if (r.pts.size() < 3) continue; bool ccw = polyArea(r.pts) > 0;
            for (size_t i = 0; i < r.pts.size(); i++) {
                P2 a = r.pts[i], b = r.pts[(i + 1) % r.pts.size()]; P2 ab = sub2(b, a); float L = len2d(ab); if (L < 1e-4f) continue; P2 d = P(ab.x / L, ab.z / L);
                P2 inw = ccw ? P(-d.z, d.x) : P(d.z, -d.x);
                std::vector<Cut> cuts;
                for (size_t oi = 0; oi < openings.size(); oi++) {
                    const Opening& o = openings[oi]; P2 od = sub2(o.b, o.a); float ol = len2d(od); if (ol < 1e-4f) continue; od = P(od.x / ol, od.z / ol);
                    if (fabsf(cross2(d, od)) > .03f) continue; float off = cross2(d, sub2(o.a, a)); if (fabsf(off) > o.depth * .5f + 1e-3f) continue;
                    float t0 = dot2(sub2(o.a, a), d), t1 = dot2(sub2(o.b, a), d); if (t0 > t1) std::swap(t0, t1); t0 = tmax(t0, 0.0f); t1 = tmin(t1, L); if (t1 - t0 < .01f) continue;
                    cuts.push_back({ t0, t1, o.lo, tmin(o.hi, r.h), o.door });
                    P2 on = P(-od.z, od.x); float eo = dot2(sub2(a, o.a), on); offMin[oi] = tmin(offMin[oi], eo); offMax[oi] = tmax(offMax[oi], eo); if (cutRoom[oi] < 0) cutRoom[oi] = (int)ri;
                }
                std::vector<float> bp = { 0, L }; for (auto& c : cuts) { bp.push_back(c.t0); bp.push_back(c.t1); } std::sort(bp.begin(), bp.end());
                for (size_t k = 0; k + 1 < bp.size(); k++) {
                    float ta = bp[k], tb = bp[k + 1]; if (tb - ta < 1e-4f) continue; float tm = (ta + tb) * .5f;
                    std::vector<std::pair<float, float>> cov; bool door = false; for (auto& c : cuts) if (tm > c.t0 && tm < c.t1) { cov.push_back(std::make_pair(c.lo, c.hi)); if (c.door) door = true; }
                    std::sort(cov.begin(), cov.end()); float y = 0; std::vector<std::pair<float, float>> solidY;
                    for (auto& c : cov) { if (c.first > y + 1e-4f) solidY.push_back(std::make_pair(y, c.first)); y = tmax(y, c.second); } if (y < r.h - 1e-4f) solidY.push_back(std::make_pair(y, r.h));
                    P2 pa = P(a.x + d.x * ta, a.z + d.z * ta), pb = P(a.x + d.x * tb, a.z + d.z * tb);
                    for (auto& s : solidY) addQuad(V(pa.x, s.first, pa.z), V(pb.x, s.first, pb.z), V(pb.x, s.second, pb.z), V(pa.x, s.second, pa.z), V(inw.x, 0, inw.z), K_WALL, r.wmat, r.wcol, (int)ri, V(a.x, 0, a.z), V(d.x, 0, d.z), V(0, 1, 0));
                    if (!door) solid.push_back({ pa, pb });
                }
            }
            // floor and ceiling
            std::vector<int> tri; triangulate(r.pts, tri);
            for (size_t k = 0; k + 2 < tri.size(); k += 3) {
                P2 p0 = r.pts[tri[k]], p1 = r.pts[tri[k + 1]], p2 = r.pts[tri[k + 2]];
                Face f; f.n = 3; f.p[0] = V(p0.x, 0, p0.z); f.p[1] = V(p1.x, 0, p1.z); f.p[2] = V(p2.x, 0, p2.z); f.nrm = V(0, 1, 0); f.kind = K_FLOOR; f.mat = r.fmat; f.col = r.fcol; f.room = (int)ri; f.o = V(0, 0, 0); f.tu = V(1, 0, 0); f.tv = V(0, 0, 1); f.su = f.sv = 1e3f; faces.push_back(f);
                Face c = f; for (int j = 0; j < 3; j++) c.p[j].y = r.h; c.nrm = V(0, -1, 0); c.kind = K_CEIL; c.mat = r.cmat; c.col = r.ccol; faces.push_back(c);
            }
            walkPolys.push_back(r.pts);
        }
        // door / window passages through thick walls: jambs, lintel underside, threshold or sill
        for (size_t oi = 0; oi < openings.size(); oi++) {
            const Opening& o = openings[oi]; if (cutRoom[oi] < 0) continue; P2 od = sub2(o.b, o.a); float ol = len2d(od); if (ol < 1e-4f) continue; od = P(od.x / ol, od.z / ol); P2 on = P(-od.z, od.x);
            float mn = offMin[oi], mx = offMax[oi]; const Room& r = rooms[cutRoom[oi]];
            if (o.door) { std::vector<P2> pr = { P(o.a.x + on.x * (mn - .02f), o.a.z + on.z * (mn - .02f)), P(o.b.x + on.x * (mn - .02f), o.b.z + on.z * (mn - .02f)), P(o.b.x + on.x * (mx + .02f), o.b.z + on.z * (mx + .02f)), P(o.a.x + on.x * (mx + .02f), o.a.z + on.z * (mx + .02f)) }; walkPolys.push_back(pr); }
            if (mx - mn < .02f) continue;
            P2 e[2] = { o.a, o.b };
            for (int s = 0; s < 2; s++) {
                P2 p0 = P(e[s].x + on.x * mn, e[s].z + on.z * mn), p1 = P(e[s].x + on.x * mx, e[s].z + on.z * mx); vec3 n = s == 0 ? V(od.x, 0, od.z) : V(-od.x, 0, -od.z);
                addQuad(V(p0.x, o.lo, p0.z), V(p1.x, o.lo, p1.z), V(p1.x, o.hi, p1.z), V(p0.x, o.hi, p0.z), n, K_WALL, r.wmat, r.wcol, cutRoom[oi], V(p0.x, 0, p0.z), V(on.x, 0, on.z), V(0, 1, 0));
                if (o.door) solid.push_back({ p0, p1 });
            }
            P2 c0 = P(o.a.x + on.x * mn, o.a.z + on.z * mn), c1 = P(o.b.x + on.x * mn, o.b.z + on.z * mn), c2 = P(o.b.x + on.x * mx, o.b.z + on.z * mx), c3 = P(o.a.x + on.x * mx, o.a.z + on.z * mx);
            addQuad(V(c0.x, o.hi, c0.z), V(c1.x, o.hi, c1.z), V(c2.x, o.hi, c2.z), V(c3.x, o.hi, c3.z), V(0, -1, 0), K_WALL, r.wmat, r.wcol, cutRoom[oi], V(c0.x, 0, c0.z), V(od.x, 0, od.z), V(on.x, 0, on.z));
            addQuad(V(c0.x, o.lo, c0.z), V(c1.x, o.lo, c1.z), V(c2.x, o.lo, c2.z), V(c3.x, o.lo, c3.z), V(0, 1, 0), o.door ? K_FLOOR : K_WALL, o.door ? r.fmat : r.wmat, o.door ? r.fcol : r.wcol, cutRoom[oi], V(0, 0, 0), V(1, 0, 0), V(0, 0, 1));
            if (o.door) { faces.back().su = faces.back().sv = 1e3f; }
        }
        // boxes
        for (auto& b : boxes) {
            float c = cosf(b.yaw * PI / 180), s = sinf(b.yaw * PI / 180); P2 ax = P(c, s), az = P(-s, c);
            P2 q[4]; float hw = b.w * .5f, hd = b.d * .5f; float sx[4] = { -hw, hw, hw, -hw }, sz[4] = { -hd, -hd, hd, hd };
            for (int i = 0; i < 4; i++) q[i] = P(b.c.x + ax.x * sx[i] + az.x * sz[i], b.c.z + ax.z * sx[i] + az.z * sz[i]);
            float y0 = b.y, y1 = b.y + b.h;
            for (int i = 0; i < 4; i++) { P2 p0 = q[i], p1 = q[(i + 1) % 4]; P2 dd = sub2(p1, p0); float L = len2d(dd); P2 d = P(dd.x / L, dd.z / L); P2 out = P(d.z, -d.x); P2 tc = sub2(p0, b.c); if (dot2(out, tc) < 0) out = P(-out.x, -out.z);
                addQuad(V(p0.x, y0, p0.z), V(p1.x, y0, p1.z), V(p1.x, y1, p1.z), V(p0.x, y1, p0.z), V(out.x, 0, out.z), K_BOX, b.mat, b.col, -1, V(p0.x, y0, p0.z), V(d.x, 0, d.z), V(0, 1, 0)); solid.push_back({ p0, p1 }); }
            addQuad(V(q[0].x, y1, q[0].z), V(q[1].x, y1, q[1].z), V(q[2].x, y1, q[2].z), V(q[3].x, y1, q[3].z), V(0, 1, 0), K_BOX, b.mat, b.col, -1, V(q[0].x, y1, q[0].z), V(ax.x, 0, ax.z), V(az.x, 0, az.z));
            if (y0 < .3f) { std::vector<P2> bp(q, q + 4); blockPolys.push_back(bp); }
        }
        // BVH
        bvh.tris.clear();
        for (size_t i = 0; i < faces.size(); i++) { const Face& f = faces[i]; BTri t; t.face = (int)i; t.a = f.p[0]; t.e1 = f.p[1] - f.p[0]; t.e2 = f.p[2] - f.p[0]; bvh.tris.push_back(t); if (f.n == 4) { t.a = f.p[0]; t.e1 = f.p[2] - f.p[0]; t.e2 = f.p[3] - f.p[0]; bvh.tris.push_back(t); } }
        bvh.build();
        // bounds + walk grid
        minX = minZ = 1e9f; maxX = maxZ = -1e9f; for (auto& r : rooms) for (auto& p : r.pts) { minX = tmin(minX, p.x); maxX = tmax(maxX, p.x); minZ = tmin(minZ, p.z); maxZ = tmax(maxZ, p.z); }
        if (minX > maxX) { minX = minZ = 0; maxX = maxZ = 10; }
        buildGrid(.25f);
    }
    void buildGrid(float radius) {
        WalkGrid& g = grid; g.x0 = minX - .5f; g.z0 = minZ - .5f; g.nx = (int)((maxX - minX + 1) / g.cell) + 1; g.nz = (int)((maxZ - minZ + 1) / g.cell) + 1; g.m.assign((size_t)g.nx * g.nz, 0);
        for (auto& poly : walkPolys) { float a = 1e9f, b = -1e9f, c = 1e9f, d = -1e9f; for (auto& p : poly) { a = tmin(a, p.x); b = tmax(b, p.x); c = tmin(c, p.z); d = tmax(d, p.z); }
            for (int k = tmax(0, (int)((c - g.z0) / g.cell)); k < tmin(g.nz, (int)((d - g.z0) / g.cell) + 2); k++) for (int i = tmax(0, (int)((a - g.x0) / g.cell)); i < tmin(g.nx, (int)((b - g.x0) / g.cell) + 2); i++)
                if (pointInPoly(poly, P(g.x0 + (i + .5f) * g.cell, g.z0 + (k + .5f) * g.cell))) g.m[k * g.nx + i] = 1; }
        for (auto& poly : blockPolys) for (size_t k = 0; k < g.m.size(); k++) { if (!g.m[k]) continue; P2 c = P(g.x0 + (k % g.nx + .5f) * g.cell, g.z0 + (k / g.nx + .5f) * g.cell); if (pointInPoly(poly, c)) g.m[k] = 0; }
        for (auto& s : solid) { float a = tmin(s.a.x, s.b.x) - radius, b = tmax(s.a.x, s.b.x) + radius, c = tmin(s.a.z, s.b.z) - radius, d = tmax(s.a.z, s.b.z) + radius;
            for (int k = tmax(0, (int)((c - g.z0) / g.cell)); k < tmin(g.nz, (int)((d - g.z0) / g.cell) + 2); k++) for (int i = tmax(0, (int)((a - g.x0) / g.cell)); i < tmin(g.nx, (int)((b - g.x0) / g.cell) + 2); i++)
                if (segDist(P(g.x0 + (i + .5f) * g.cell, g.z0 + (k + .5f) * g.cell), s.a, s.b) < radius) g.m[k * g.nx + i] = 0; }
    }
    // nearest walkable point to p (spiral search), for spawns and test placement
    P2 nearestWalkable(P2 p) const { if (grid.ok(p.x, p.z)) return p; for (float r = .05f; r < 8; r += .05f) for (int a = 0; a < 32; a++) { P2 q = P(p.x + cosf(a * PI / 16) * r, p.z + sinf(a * PI / 16) * r); if (grid.ok(q.x, q.z)) return q; } return p; }
    int roomAt(P2 p) const { for (size_t i = 0; i < rooms.size(); i++) if (pointInPoly(rooms[i].pts, p)) return (int)i; return -1; }
};

// ---- surface materials (the baker's "renderer textures"): sRGB albedo at a point on a face ----
static vec3 albedo(const Face& f, vec3 p) {
    float s = dot(p - f.o, f.tu), t = dot(p - f.o, f.tv); vec3 c = f.col; float y = p.y;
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
    }
    return c;
}
