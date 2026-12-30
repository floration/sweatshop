// view.h - the editor's state, the camera, turning the map into triangles, and finding what the pointer is on
#pragma once
#include "vk.h"
#include "ui.h"
#include "sky.h"

enum Tool { T_SELECT, T_BOX, T_CYL, T_PRISM, T_STAIRS, T_CUTBOX, T_CUTCYL, T_CUTPRISM, T_CLIP, T_ENTITY, T_PREFAB, T_PIPE, T_CLIFF, T_COUNT };
enum SelMode { SM_BRUSH, SM_FACE, SM_VERT };
enum Tab { TAB_TEX, TAB_FACE, TAB_ENT, TAB_PREFAB, TAB_MAP, TAB_COUNT };
enum Modal { MO_NONE, MO_HELP, MO_HOTEDIT, MO_HOTPAL, MO_NEWTEX, MO_REPORT, MO_SETS, MO_AUTO, MO_SETTINGS, MO_MODELS, MO_SKY, MO_AI, MO_COMPILE };
static const char* const VIEWN[7] = { "3D", "Top", "Bottom", "Front", "Back", "Right", "Left" };

struct App {
    std::string dir, path, status; double statusT = 0; HWND hwnd = 0; bool wantFrame = true, noShell = false, quit = false; int k = 1;
    V3 pos{ -320, -320, 224 }, orthoC; double yaw = 45, pitch = -22, orthoZ = 1, fly = 420; int view = 0; bool look = true; V3 fwd, right, up; double fx = 1, fy = 1; int vx = 0, vy = 0, vw = 1, vh = 1;
    int tool = T_SELECT, mode = SM_BRUSH, tab = TAB_TEX, modal = MO_NONE; double grid = 16; bool snap = true, gridOn = true, faceGrid = false, lit = true, texLock = true, edgeLen = false, showOverlap = false, showFixed = false; V3 cursor;
    int mat = 0; struct { bool ok = false; FaceTex t; Plane p; } src; std::vector<V3> vsel; V3 mo, md; bool inView = false;
    std::vector<WVert> wv; std::vector<Batch> batches; std::vector<LVert> lv, wire; u32 builtRev = 0; int white = 0, gridFirst = 0; double gridZ = 0; bool gridDirty = true;
    std::vector<std::pair<int, int>> overlapsV; u32 overlapRev = 0; std::vector<std::string> report; std::string reportTitle;
    bool play = false; V3 pp, pv; bool ground = false; double playYaw = 0, playPitch = 0; double savedT = 0;
} A;

static void say(const char* f, ...) { char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); A.status = b; A.statusT = nowMs(); A.wantFrame = true; LOG("say: %s", b); }

// ---- camera ----
static void camAxes() {
    if (A.play) { double y = A.playYaw * DPI / 180, p = A.playPitch * DPI / 180; A.fwd = V3(cos(y) * cos(p), sin(y) * cos(p), sin(p)); A.right = V3(sin(y), -cos(y), 0); A.up = cross(A.right, A.fwd); }
    else if (A.view == 0) { double y = A.yaw * DPI / 180, p = A.pitch * DPI / 180; A.fwd = V3(cos(y) * cos(p), sin(y) * cos(p), sin(p)); A.right = V3(sin(y), -cos(y), 0); A.up = cross(A.right, A.fwd); }
    else { static const V3 F[7] = { {}, { 0, 0, -1 }, { 0, 0, 1 }, { 0, 1, 0 }, { 0, -1, 0 }, { -1, 0, 0 }, { 1, 0, 0 } }, R[7] = { {}, { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } }; A.fwd = F[A.view]; A.right = R[A.view]; A.up = cross(A.right, A.fwd); }
    double t = tan(45 * DPI / 180); A.fx = 1 / t; A.fy = A.fx * A.vw / std::max(1, A.vh);
}
static V3 eye() { return A.play ? A.pp + V3(0, 0, 24) : A.pos; }
static bool ortho() { return A.view != 0 && !A.play; }
static bool proj(V3 p, double& x, double& y) {
    if (ortho()) { V3 d = p - A.orthoC; x = A.vx + A.vw * .5 + dot(d, A.right) / A.orthoZ; y = A.vy + A.vh * .5 - dot(d, A.up) / A.orthoZ; return true; }
    V3 d = p - eye(); double w = dot(d, A.fwd); if (w < .5) return false; x = A.vx + A.vw * .5 * (1 + dot(d, A.right) * A.fx / w); y = A.vy + A.vh * .5 * (1 - dot(d, A.up) * A.fy / w); return true;
}
static bool projSeg(V3 a, V3 b, double& x0, double& y0, double& x1, double& y1) { if (!ortho()) { V3 e = eye(); double wa = dot(a - e, A.fwd), wb = dot(b - e, A.fwd); if (wa < 1 && wb < 1) return false; if (wa < 1) a = a + (b - a) * ((1 - wa) / (wb - wa)); else if (wb < 1) b = b + (a - b) * ((1 - wb) / (wa - wb)); } return proj(a, x0, y0) && proj(b, x1, y1); }
static void rayAt(double mx, double my, V3& o, V3& d) {
    double sx = (mx - A.vx + .5) / A.vw * 2 - 1, sy = 1 - (my - A.vy + .5) / A.vh * 2; if (ortho()) { o = A.orthoC + A.right * (sx * A.vw * .5 * A.orthoZ) + A.up * (sy * A.vh * .5 * A.orthoZ) - A.fwd * (30000 + dot(A.orthoC, A.fwd)); d = A.fwd; return; } o = eye(); d = norm(A.fwd + A.right * (sx / A.fx) + A.up * (sy / A.fy));
}
static double pixelAt(V3 p) { return ortho() ? A.orthoZ : std::max(1., dot(p - eye(), A.fwd)) / A.fx * 2 / std::max(1, A.vw); }   // size of one pixel at a point
static void pushMatrix(float* m) {
    V3 e = eye(); V3 r = A.right, u = A.up, f = A.fwd; double M4[4][4] = {}; if (ortho()) { double sx = 2 / (A.vw * A.orthoZ), sy = 2 / (A.vh * A.orthoZ); const double R = 70000; V3 c = A.orthoC; double rows[4][4] = { { r.x * sx, r.y * sx, r.z * sx, -dot(r, c) * sx }, { -u.x * sy, -u.y * sy, -u.z * sy, dot(u, c) * sy }, { -f.x / (2 * R), -f.y / (2 * R), -f.z / (2 * R), .5 }, { 0, 0, 0, 1 } }; memcpy(M4, rows, sizeof rows); }
    else { double rows[4][4] = { { r.x * A.fx, r.y * A.fx, r.z * A.fx, -dot(r, e) * A.fx }, { -u.x * A.fy, -u.y * A.fy, -u.z * A.fy, dot(u, e) * A.fy }, { 0, 0, 0, 1 }, { f.x, f.y, f.z, -dot(f, e) } }; memcpy(M4, rows, sizeof rows); }
    for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) m[c * 4 + i] = (float)M4[i][c];
}
static void setView(int v) {
    V3 look = A.view ? A.orthoC : A.pos + A.fwd * 400; if (v && !A.view) { A.orthoC = look; A.orthoZ = 1.2; } A.view = v; camAxes(); if (v) { A.look = false; } A.gridDirty = true; g_rev++; A.wantFrame = true;
}
static void frameBox(V3 a, V3 b) { V3 c = (a + b) * .5; double r = std::max(64., len(b - a) * .5); if (A.view) { A.orthoC = c; A.orthoZ = std::max((b - a).x, std::max((b - a).y, (b - a).z)) * 1.3 / std::max(100, std::min(A.vw, A.vh)); if (A.orthoZ < .02) A.orthoZ = 1; } else { camAxes(); A.pos = c - A.fwd * (r * 2.1); } A.wantFrame = true; }

// ---- triangles ----
static bool glassMat(const Material& m) { return m.glass || m.tool && m.name != "tools/sky" && m.name != "tools/nodraw" && m.name != "tools/lava"; }
static LVert lvert(V3 p, u32 c) { return { { (float)p.x, (float)p.y, (float)p.z }, c }; }
static void line3(V3 a, V3 b, u32 c) { A.lv.push_back(lvert(a, c)); A.lv.push_back(lvert(b, c)); }
static void poly3(const std::vector<V3>& w, u32 c) { for (size_t i = 0; i < w.size(); i++) line3(w[i], w[(i + 1) % w.size()], c); }
static void edges3(const Brush& b, u32 c) { for (auto& f : b.f) for (size_t i = 0; i < f.idx.size(); i++) { int a = f.idx[i], e = f.idx[(i + 1) % f.idx.size()]; if (a < e) line3(b.v[a], b.v[e], c); } }
static void box3(V3 a, V3 b, u32 c) { for (int i = 0; i < 4; i++) { double x = i & 1 ? b.x : a.x, y = i & 2 ? b.y : a.y; line3(V3(x, y, a.z), V3(x, y, b.z), c); x = i & 1 ? b.x : a.x; double z = i & 2 ? b.z : a.z; line3(V3(x, a.y, z), V3(x, b.y, z), c); y = i & 1 ? b.y : a.y; line3(V3(a.x, y, z), V3(b.x, y, z), c); } }
static WVert wvert(V3 p, V3 n, double u, double v, u32 t) { return { { (float)p.x, (float)p.y, (float)p.z }, { (float)n.x, (float)n.y, (float)n.z }, { (float)u, (float)v }, t }; }
typedef std::map<std::pair<int, int>, std::vector<WVert>> SceneMap;
static void drawModel(const Model& md, const Ent& e, const std::string& file, u32 col, SceneMap& by) {
    const Mat t = entMat(e), in = inverse(t); const bool mir = det(t) < 0; const u32 sel = rgb(0xE0503A, 110); std::vector<std::pair<std::string, std::string>> swap; for (auto& k : e.kv) if (k.first.compare(0, 6, "_remap") == 0) { size_t q = k.second.find(';'); if (q != std::string::npos) swap.push_back({ lower(noExt(slashes(k.second.substr(0, q)))), k.second.substr(q + 1) }); }
    for (size_t i = 0; i < md.s.size(); i++) {
        const MSurf& s = md.s[i]; int mat = s.mat; for (auto& r : swap) if (r.first == "*" || r.first == lower(noExt(slashes(s.tex)))) { int k = surfMat(file, i, r.second, nullptr); if (k >= 0) mat = k; } if (mat >= 0) loadMat(mat); const bool two = s.two || (mat >= 0 && g_mats[mat].two); auto& o = by[{ mat >= 0 && g_mats[mat].glass, mat >= 0 ? mat : A.white }]; const u32 tint = mat < 0 ? (e.sel ? rgb(0xFF4A34) : col) : e.sel ? sel : 0;
        for (size_t k = 0; k + 2 < s.v.size(); k += 3) { WVert w[3]; for (int c = 0; c < 3; c++) { const MV& v = s.v[k + c]; V3 n(v.n[0], v.n[1], v.n[2]); w[c] = wvert(t.pt(V3(v.p[0], v.p[1], v.p[2])), norm(V3(dot(in.x, n), dot(in.y, n), dot(in.z, n))), v.uv[0], v.uv[1], tint); } if (mir) std::swap(w[1], w[2]); o.insert(o.end(), w, w + 3); if (two) { std::swap(w[1], w[2]); for (auto& q : w) for (float& x : q.n) x = -x; o.insert(o.end(), w, w + 3); } }
    }
}
static const Patches& mapPatches(const Ent& e) {   // the curves of an opened map, which are kept as text. Read once
    static std::map<std::pair<u64, int>, Patches> have; u64 h = 14695981039346656037ull; for (char c : e.raw) h = (h ^ (u8)c) * 1099511628211ull; for (double v : { e.org.x, e.org.y, e.org.z }) h = (h ^ (u64)(int64_t)(v * 8)) * 1099511628211ull; const std::pair<u64, int> k = { h, e.rawFam * 100 + g_save.game }; auto q = have.find(k); if (q != have.end()) return q->second; if (have.size() > 2000) have.clear(); Patches& p = have[k]; if (hasPatches(e.rawFam)) readPatches(e.raw, e.rawFam, g_save.game, e.rawFam == F_DOOM3 && !e.point ? e.org : V3(), p); return p;
}
static void drawPatch(const Patch& p, u32 tint, SceneMap& by) {
    if (!g_mats[p.mat].loaded) loadMat(p.mat); const Material& m = g_mats[p.mat]; auto& o = by[{ glassMat(m), p.mat }]; std::vector<PatchP> t; patchTris(p, t); for (size_t i = 0; i + 2 < t.size(); i += 3) { WVert w[3]; for (int k = 0; k < 3; k++) w[k] = wvert(t[i + k].p, t[i + k].n, t[i + k].u, t[i + k].v, tint); o.insert(o.end(), w, w + 3); if (m.two) { std::swap(w[1], w[2]); for (auto& z : w) for (float& x : z.n) x = -x; o.insert(o.end(), w, w + 3); } }
}
static void curveLines(int group, u32 c, int seg = -1, int joint = -1) { if (auto q = curvesOf(group)) for (auto& p : *q) if (p.part != PP_IN && ((seg < 0 && joint < 0) || (seg >= 0 && p.seg == seg) || (joint >= 0 && p.joint == joint))) patchLines(p, [&](V3 a, V3 b) { line3(a, b, c); }); }
static void buildScene() {
    for (auto& e : M.en) if (!e->raw.empty()) mapPatches(*e); for (auto& e : M.en) if (!e->hidden) entModels(*e); /* reads new ones first, that can move the material table */ size_t corners = 0; skyList(); SS.used.clear(); const bool sky = g_skyOn && !ortho(); const int cur = sky ? skyCurrent() : -1; SS.back = skyUse(cur);
    A.builtRev = g_rev; A.gridDirty = false; SceneMap by; A.wire.clear();
    struct Curve { u32 part[PP_COUNT] = {}; bool sel = false; size_t at = 0; }; std::map<int, Curve> curved; auto wire = [&](const Patch& p, u32 c) { patchLines(p, [&](V3 a, V3 b) { A.wire.push_back(lvert(a, c)); A.wire.push_back(lvert(b, c)); }); };
    for (auto& e : M.en) if (!e->hidden && !e->raw.empty()) for (auto& p : mapPatches(*e)) { drawPatch(p, 0, by); if (A.view) wire(p, rgb(0xD8D6CC, 190)); }
    for (auto& bp : M.br) if (!bp->hidden && curvesOf(bp->group)) { Curve& c = curved[bp->group]; c.sel |= bp->sel; if (bp->sel) for (u32& t : c.part) t = rgb(0xE0503A, 78); else { const Pipe& p = M.pipes[bp->group]; if (c.at < p.bits.size()) for (size_t k = 0; k < bp->f.size() && k < p.bits[c.at].part.size(); k++) if (bp->f[k].sel && p.bits[c.at].part[k] < PP_COUNT) c.part[p.bits[c.at].part[k]] = rgb(0xFF7A5C, 105); } c.at++; }
    for (auto& q : curved) for (auto& p : *curvesOf(q.first)) { drawPatch(p, q.second.part[p.part], by); if (A.view) wire(p, q.second.sel ? rgb(0xFF5A44) : rgb(0xD8D6CC, 190)); }
    for (auto& bp : M.br) {
        const Brush& b = *bp; if (b.hidden || curved.count(b.group)) continue; bool trig = M.en[b.ent]->cls.compare(0, 8, "trigger_") == 0;
        for (auto& f : b.f) {
            if (!g_mats[f.t.mat].loaded) loadMat(f.t.mat); const Material& m = g_mats[f.t.mat]; const int show = sky && isSkyFace(f) ? skyUse(skyOfFace(f, cur)) : -1; if (show >= 0 && !A.play && !b.sel) for (size_t i = 0; i < f.idx.size(); i++) { A.wire.push_back(lvert(b.v[f.idx[i]], rgb(0x9CC4DE, 80))); A.wire.push_back(lvert(b.v[f.idx[(i + 1) % f.idx.size()]], rgb(0x9CC4DE, 80))); } auto& o = by[{ show >= 0 ? 2 + show : trig || glassMat(m), show >= 0 ? A.white : f.t.mat }]; u32 tint = 0; if (f.sel) tint = rgb(0xFF7A5C, 105); else if (b.sel) tint = b.group && M.cliffs.count(b.group) ? 0 : rgb(0xE0503A, 78); /* a selected cliff keeps its looks, its cubes show it */ else if (A.showFixed && hotOf(f.t.mat)) tint = f.t.fixed ? rgb(0x3FA0FF, 120) : rgb(0x40C060, 70); else if (badTex(b, f)) tint = rgb(0xFF00FF, 160);
            double u0 = floor(f.t.u(b.v[f.idx[0]]) / m.w), v0 = floor(f.t.v(b.v[f.idx[0]]) / m.h); WVert w[3]; for (size_t i = 0; i < f.idx.size(); i++) { V3 p = b.v[f.idx[i]]; WVert q = wvert(p, f.p.n, f.t.u(p) / m.w - u0, f.t.v(p) / m.h - v0, tint); if (i == 0) w[0] = q; else if (i == 1) w[1] = q; else { w[2] = q; o.insert(o.end(), w, w + 3); if (m.two) { WVert r[3] = { w[0], w[2], w[1] }; for (auto& z : r) for (float& x : z.n) x = -x; o.insert(o.end(), r, r + 3); } w[1] = q; } }
        }
        if (A.view) { u32 c = b.sel ? rgb(0xFF5A44) : b.ent ? rgb(0x7FA8E0) : rgb(0xD8D6CC, 190); for (auto& f : b.f) for (size_t i = 0; i < f.idx.size(); i++) { int p = f.idx[i], q = f.idx[(i + 1) % f.idx.size()]; if (p < q) { A.wire.push_back(lvert(b.v[p], c)); A.wire.push_back(lvert(b.v[q], c)); } } }
    }
    for (auto& ep : M.en) if (!ep->hidden) {
        std::string file; auto ms = entModels(*ep, &file); for (auto q : ms) corners += q->count; if (corners > 1200000) ms.clear(); /* enough for one picture, the rest are boxes */ if (!ep->point) { for (auto q : ms) drawModel(*q, *ep, file, rgb(0xB0B0B0), by); continue; }
        V3 a, b; entBox(*ep, a, b); const EntClass* c = classOf(ep->cls); u32 t = ep->sel ? rgb(0xFF4A34) : rgb(c ? c->col : 0xB0B0B0); if (!ms.empty()) { for (auto q : ms) drawModel(*q, *ep, file, t, by); u32 lc = rgb(c ? c->col : 0xB0B0B0, 130); for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) { int u = (k + 1) % 3, v = (k + 2) % 3; V3 p, q; p[k] = a[k]; q[k] = b[k]; p[u] = q[u] = i & 1 ? b[u] : a[u]; p[v] = q[v] = i & 2 ? b[v] : a[v]; A.wire.push_back(lvert(p, lc)); A.wire.push_back(lvert(q, lc)); } continue; } auto& o = by[{ 0, A.white }]; Brush bb = boxBrush(a, b, FaceTex(), 1); for (auto& f : bb.f) for (size_t i = 2; i < f.idx.size(); i++) for (int k : { 0, (int)i - 1, (int)i }) o.push_back(wvert(bb.v[f.idx[k]], f.p.n, 0, 0, t));
        double y = entAngle(*ep) * DPI / 180; V3 m = (a + b) * .5, d(cos(y), sin(y), 0), s(-d.y, d.x, 0); double r = std::max(b.x - a.x, 16.) * .9; u32 w = rgb(0xFFF6D8); if (!getKey(*ep, "angle").empty() || !getKey(*ep, "angles").empty()) for (V3 q : { m, m + d * (r * .7) + s * (r * .22), m + d * (r * .7) - s * (r * .22) }) { A.wire.push_back(lvert(q, w)); A.wire.push_back(lvert(m + d * r, w)); }
    }
    skyDone(); A.wv.clear(); A.batches.clear(); for (auto& p : by) { Batch b; b.mat = p.first.second; b.clear_ = p.first.first == 1; b.sky = p.first.first - 2; b.first = (u32)A.wv.size(); b.count = (u32)p.second.size(); A.wv.insert(A.wv.end(), p.second.begin(), p.second.end()); A.batches.push_back(b); }
    A.gridFirst = (int)A.wv.size(); V3 n, s, t, c; double R; if (A.view) { n = -A.fwd; s = A.right; t = A.up; c = A.orthoC + A.fwd * (30000 - dot(A.orthoC, A.fwd)); R = 60000; } else { n = V3(0, 0, 1); s = V3(1, 0, 0); t = V3(0, 1, 0); c = V3(snapTo(A.pos.x, 1024), snapTo(A.pos.y, 1024), A.gridZ); R = 12288; }
    V3 q[4] = { c - s * R - t * R, c + s * R - t * R, c + s * R + t * R, c - s * R + t * R }; for (int i : { 0, 1, 2, 0, 2, 3 }) A.wv.push_back(wvert(q[i], n, 0, 0, 0)); A.wv.resize(A.wv.size() + 6);   // room for the drawing grid
}
static bool syncTextures() { for (size_t i = 0; i < A.batches.size(); i++) { loadMat(A.batches[i].mat); Material& m = g_mats[A.batches[i].mat]; if (!m.dirty) continue; if (!uploadTex(A.batches[i].mat, m.w, m.h, m.pic.px.data(), g_nearest || m.nearest)) return false; m.dirty = false; } return true; }

// ---- picking ----
struct Hit { double t = 1e30; int b = -1, f = -1, e = -1; V3 p, n; bool any() const { return b >= 0 || e >= 0; } };
static bool brushLive(const Brush& b) { return !b.hidden; }
static Hit pick(V3 o, V3 d, bool selOnly = false, bool ents = true) {
    Hit h; for (size_t i = 0; i < M.br.size(); i++) { const Brush& b = *M.br[i]; if (!brushLive(b) || (selOnly && !b.sel)) continue; double t0 = -1e30, t1 = 1e30; bool ok = true; for (int k = 0; k < 3 && ok; k++) { if (fabs(d[k]) < 1e-12) { ok = o[k] >= b.mn[k] - .01 && o[k] <= b.mx[k] + .01; continue; } double a = (b.mn[k] - .01 - o[k]) / d[k], c = (b.mx[k] + .01 - o[k]) / d[k]; t0 = std::max(t0, std::min(a, c)); t1 = std::min(t1, std::max(a, c)); } if (!ok || t0 > t1 || t1 < 0 || t0 > h.t) continue; double t; int f; if (rayBrush(b, o, d, t, f) && t < h.t) { h.t = t; h.b = (int)i; h.f = f; h.e = -1; h.n = b.f[f].p.n; } }
    if (ents) for (size_t i = 1; i < M.en.size(); i++) { const Ent& e = *M.en[i]; if (!e.point || e.hidden || (selOnly && !e.sel)) continue; V3 a, b; entBox(e, a, b); double t0 = -1e30, t1 = 1e30; int ax = 0; bool ok = true; for (int k = 0; k < 3 && ok; k++) { if (fabs(d[k]) < 1e-12) { ok = o[k] >= a[k] && o[k] <= b[k]; continue; } double u = (a[k] - o[k]) / d[k], v = (b[k] - o[k]) / d[k]; if (u > v) std::swap(u, v); if (u > t0) { t0 = u; ax = k; } t1 = std::min(t1, v); } if (!ok || t0 > t1 || t0 < 1e-4 || t0 >= h.t) continue; h.t = t0; h.e = (int)i; h.b = -1; h.f = -1; h.n = V3(); h.n[ax] = d[ax] > 0 ? -1 : 1; }
    h.p = o + d * std::min(h.t, 1e9); return h;
}
static bool rayPlane(V3 o, V3 d, V3 n, double dist, double& t) { double a = dot(n, d); if (fabs(a) < 1e-5) return false; t = (dist - dot(n, o)) / a; return t > 0; }
static double onLine(V3 p, V3 n, V3 o, V3 d) { double b = dot(n, d), q = 1 - b * b; V3 w = p - o; if (q < 1e-5) return 0; return (b * dot(d, w) - dot(n, w)) / q; }   // where the line p + n*s passes closest to the ray
static V3 snapOnPlane(V3 p, V3 n, double g) {   // grid points of the two flat directions, kept on the plane
    if (!A.snap) return p; int k = fabs(n.z) >= std::max(fabs(n.x), fabs(n.y)) - 1e-9 ? 2 : fabs(n.x) >= fabs(n.y) ? 0 : 1; double dist = dot(n, p); V3 q = snapV(p, g); q[k] = 0; q[k] = (dist - dot(n, q)) / n[k]; if (fabs(fabs(n[k]) - 1) < 1e-9) q[k] = p[k]; return q;
}
static double gs() { return A.snap ? A.grid : 0; }
