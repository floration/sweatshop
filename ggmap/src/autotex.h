// autotex.h - puts a texture set on the map by itself: looks at what every side is (floor, ceiling, wall, column, edge, step) and
// lays a fitting texture on it, lined up with its neighbors
#pragma once
#include "sets.h"

static struct { std::string set; bool floors = true, ceilings = true, walls = true, small_ = true, stairs = true; double mix = .4; u32 seed = 1; size_t undo = 0; std::vector<FaceRef> on; } AT;   // small_: thin and small sides from the trim sheet. mix: how many walls are more than plain. undo, on: to notice whether the last thing done was this, on the same sides

struct AutoSet {   // the textures of a set, sorted by what they are for
    const TSet* s; double den; std::vector<int> of[ggtex::K_COUNT]; int sheet = -1; double k = 1; u32 seed;   // den: pixels per unit. k: pixels of the sheet per unit of its plan
    AutoSet(const TSet& t, u32 sd) : s(&t), den(t.px / t.units), seed(sd) { const auto& li = ggtex::list(t.set); for (size_t i = 0; i < li.size(); i++) of[li[i].kind].push_back(t.mats[i]); if (!of[ggtex::K_SHEET].empty()) { sheet = of[ggtex::K_SHEET][0]; k = g_mats[sheet].w / (double)ggtex::SHEET; } }
    int pick(std::initializer_list<int> kinds, u32 h) const { for (int q : kinds) if (!of[q].empty()) return of[q][hash2((int)h, q, seed) % of[q].size()]; for (auto& v : of) if (!v.empty()) return v[0]; return 0; }   // the first kind the set has
};
struct Band { int mat = 0; double y = 0, h = 1; };   // a strip that repeats sideways, in pixels
static Band bandFor(const AutoSet& a, double size, u32 h) {   // the strip whose real height comes closest
    Band b; double px = size * a.den, best = 1e30; if (a.sheet < 0) { b.mat = a.pick({ ggtex::K_TRIM, ggtex::K_CLEAN, ggtex::K_PLAIN }, h); b.h = g_mats[b.mat].h; return b; }
    static const int C[] = { ggtex::CE_EDGE, ggtex::CE_RAIL, ggtex::CE_BEAM, ggtex::CE_VENTS, ggtex::CE_PIPES, ggtex::CE_WIDE, ggtex::CE_LED, ggtex::CE_HAZARD }; for (int c : C) { const auto& q = ggtex::CELLS[c]; double d = fabs(log(px / (q.h * a.k))) + (hash2(c, (int)h, a.seed) % 100) * .003 + (c == ggtex::CE_LED ? .22 : c == ggtex::CE_HAZARD ? .3 : 0); if (d < best) { best = d; b.y = q.y * a.k; b.h = q.h * a.k; } } b.mat = a.sheet; return b;
}

static bool autoSkips(const Material& m) { return m.tool || m.alpha || m.name == "editor/glass" || m.name == "editor/door" || m.name == "editor/wallbangable" || m.name[0] == '*' || m.name[0] == '!'; }   // these mean something to the game
struct Region { std::vector<FaceRef> f; V3 n, U, V; double u0 = 1e30, u1 = -1e30, v0 = 1e30, v1 = -1e30; bool lamp = false; };   // sides that lie in one plane and touch. u, v: its extent, in units
static std::vector<Region> regions(const std::vector<FaceRef>& fs) {
    std::vector<Region> out; std::map<std::array<long long, 4>, std::vector<int>> pl; for (size_t i = 0; i < fs.size(); i++) { const Plane& p = M.br[fs[i].b]->f[fs[i].f].p; auto q = [](double v, double g) { return (long long)floor(v * g + .5); }; pl[{ q(p.n.x, 1000), q(p.n.y, 1000), q(p.n.z, 1000), q(p.d, 8) }].push_back((int)i); }
    for (auto& g : pl) {
        auto& v = g.second; std::vector<char> used(v.size(), 0); for (size_t i = 0; i < v.size(); i++) { if (used[i]) continue; Region r; used[i] = 1; r.f.push_back(fs[v[i]]);
            for (size_t a = 0; a < r.f.size(); a++) for (size_t j = 0; j < v.size(); j++) { if (used[j]) continue; const FaceRef x = r.f[a], y = fs[v[j]]; const Brush &A = *M.br[x.b], &B = *M.br[y.b]; bool far_ = false; for (int k = 0; k < 3; k++) far_ |= A.mn[k] > B.mx[k] + .1 || B.mn[k] > A.mx[k] + .1; if (far_ || !sharedEdge(A, A.f[x.f], B, B.f[y.f])) continue; used[j] = 1; r.f.push_back(y); }
            r.n = M.br[r.f[0].b]->f[r.f[0].f].p.n; if (fabs(r.n.z) > .985) { r.U = V3(1, 0, 0); r.V = V3(0, r.n.z > 0 ? -1 : 1, 0); } else faceAxes(r.n, r.U, r.V); for (auto& q : r.f) { const Brush& b = *M.br[q.b]; const std::string l = lower(g_mats[b.f[q.f].t.mat].name); size_t sl = l.find_last_of('/'); r.lamp |= l.find("light", sl == std::string::npos ? 0 : sl) != std::string::npos; for (int ix : b.f[q.f].idx) { V3 p = b.v[ix]; double u = dot(r.U, p), w = dot(r.V, p); r.u0 = std::min(r.u0, u); r.u1 = std::max(r.u1, u); r.v0 = std::min(r.v0, w); r.v1 = std::max(r.v1, w); } } out.push_back(r);
        }
    } return out;
}
static double fitScale(double size, double tile, double den, double most) { double n = std::max(1., floor(size * den / tile + .5)), want = n * tile / size; return fabs(want / den - 1) < most ? want : den; }   // pixels per unit so that whole tiles fit, if that only takes a little stretching
static int autoRegion(const AutoSet& a, const Region& r) {
    const double w = r.u1 - r.u0, h = r.v1 - r.v0, lo = std::min(w, h), hi = std::max(w, h), tile = a.s->units; const bool floor_ = r.n.z > .7, ceil_ = r.n.z < -.7, flat = floor_ || ceil_; if (!(floor_ ? AT.floors : ceil_ ? AT.ceilings : AT.walls)) return 0;
    const V3 c = r.U * ((r.u0 + r.u1) / 2) + r.V * ((r.v0 + r.v1) / 2) + r.n * dot(r.n, M.br[r.f[0].b]->v[M.br[r.f[0].b]->f[r.f[0].f].idx[0]]); const u32 id = hash2((int)floor(c.x), (int)floor(c.y), (u32)(int)floor(c.z) * 31u + a.seed); const double roll = (id >> 8 & 0xFFFF) / 65536.;
    FaceTex t; auto lay = [&](int mat, V3 U, double su, double uo, V3 V, double sv, double vo) { t.mat = mat; t.U = U * su; t.uo = uo; t.V = V * sv; t.vo = vo; };
    auto strip = [&](Band b) { bool up = h > w; double s = b.h / lo; if (!up) lay(b.mat, r.U, s, 0, r.V, s, b.y - r.v0 * s); else lay(b.mat, r.V, s, 0, -r.U, s, b.y + r.u1 * s); };   // the long way counts from the origin of the map, so strips in line run on
    auto fill = [&](int mat, double x, double y, double pw, double ph) { double su = pw / w, sv = ph / h; lay(mat, r.U, su, x - r.u0 * su, r.V, sv, y - r.v0 * sv); };
    const bool squarish = hi < lo * 1.6, sm = AT.small_; const double thin = tile * .11;
    if (r.lamp && !a.of[ggtex::K_LIGHTS].empty()) { int m = a.pick({ ggtex::K_LIGHTS }, id); const double mw = g_mats[m].w, mh = g_mats[m].h, tw = mw / a.den, nu = std::max(1., floor(w / tw + .5)), nv = std::max(1., floor(h / tw + .5)); fill(m, 0, 0, nu * mw, nv * mh); }
    else if (sm && lo <= thin && hi > lo * 1.6) strip(bandFor(a, lo, id));
    else if (sm && !flat && w <= tile * .32 && h >= w * 2 && !a.of[ggtex::K_PILLAR].empty()) { int m = a.pick({ ggtex::K_PILLAR }, id); double s = g_mats[m].w / w; lay(m, r.U, s, -r.u0 * s, r.V, s, -r.v1 * s); }
    else if (sm && !flat && lo <= tile * .3 && hi > lo * 1.6) strip(bandFor(a, lo, id));
    else if (sm && squarish && hi <= tile * .4 && a.sheet >= 0 && (!floor_ || hi <= tile * .3)) { static const int Q[] = { ggtex::CE_PANEL, ggtex::CE_HATCH, ggtex::CE_FAN }; const auto& q = ggtex::CELLS[Q[flat ? id % 2 : id % 3]]; fill(a.sheet, q.x * a.k, q.y * a.k, q.w * a.k, q.h * a.k); }
    else if (flat) {   // on the grid of the map, so rooms next to each other line up
        int m = a.pick({ floor_ ? ggtex::K_FLOOR : ggtex::K_CEILING, ggtex::K_PLAIN, ggtex::K_CLEAN, ggtex::K_WALL }, (u32)(int)floor(c.z) + (hi > tile * 1.5 ? 0 : id % 3)); lay(m, r.U, a.den, 0, r.V, a.den, 0);
    } else {
        const bool big = lo >= tile * .45; int m = !big ? a.pick({ ggtex::K_CLEAN, ggtex::K_PLAIN, ggtex::K_WALL }, id) : roll < AT.mix * .12 && lo >= tile * .8 && hi < tile * 2 ? a.pick({ ggtex::K_GRAPHIC, ggtex::K_WALL }, id) : roll < AT.mix * .4 ? a.pick({ ggtex::K_TECH, ggtex::K_WALL }, id) : roll < AT.mix ? a.pick({ ggtex::K_WALL, ggtex::K_PLAIN }, id) : a.pick({ ggtex::K_PLAIN, ggtex::K_CLEAN, ggtex::K_WALL }, id);
        const double mw = g_mats[m].w, mh = g_mats[m].h, su = fitScale(w, mw, a.den, .13), sv = fitScale(h, mh, a.den, .13); lay(m, r.U, su, su == a.den ? -r.u0 * su + floor((mw - fmod(w * su, mw)) / 2) : -r.u0 * su, r.V, sv, -r.v1 * sv);   // stands on the floor, and centered when it can not fit
    }
    for (auto& q : r.f) { Face& f = ed(q.b).f[q.f]; const FaceTex o = f.t; f.t = t; f.t.contents = o.contents; f.t.flags = o.flags; f.t.value = o.value; } return (int)r.f.size();
}
static void autoStair(const AutoSet& a, Stair& s) {   // only one step has to be textured
    const StairPlan p = stairPlan(s); double r = p.r; for (auto& f : p.fl) if (f.ok) r = std::max(r, f.r); auto set = [&](int i, int mat) { if (s.part[i].t.mat == caulkMat()) return; u32 co = s.part[i].t.contents, fl = s.part[i].t.flags; int v = s.part[i].t.value; partReset(s.part[i], i, mat, 1 / a.den); s.part[i].t.contents = co; s.part[i].t.flags = fl; s.part[i].t.value = v; };
    set(SP_TREAD, a.pick({ ggtex::K_CLEAN, ggtex::K_FLOOR, ggtex::K_PLAIN }, 7)); for (int i : { SP_SIDE, SP_FSIDE, SP_BACK, SP_WALL }) set(i, a.pick({ ggtex::K_CLEAN, ggtex::K_PLAIN, ggtex::K_WALL }, 3)); Band b = bandFor(a, r, 11); set(SP_RISER, b.mat); FaceTex& t = s.part[SP_RISER].t; if (t.mat == b.mat) { double k = b.h / std::max(1., r); t.U = V3(0, -k, 0); t.V = V3(0, 0, -k); t.uo = 0; t.vo = b.y; } s.dirty = true;
}
static int autoTexture() {   // the selection, or the whole map. Pressing it again right away replaces the last try
    int si = setFind(AT.set); if (si < 0) { say("Pick a saved texture set first"); return 0; } stairSync(true); const std::vector<FaceRef> on = selF(); if (AT.undo && AT.undo == g_undo.size() && AT.on == on && g_undoName.back() == "auto texture") { doUndo(); g_redo.clear(); AT.seed++; stairSync(true); }
    std::vector<FaceRef> fs = on, use; const bool part = !fs.empty(); if (!part) for (size_t i = 0; i < M.br.size(); i++) for (size_t k = 0; k < M.br[i]->f.size(); k++) fs.push_back({ (int)i, (int)k }); std::set<int> st; for (auto& r : fs) { const Brush& b = *M.br[r.b]; if (b.hidden) continue; if (isMade(b)) { st.insert(b.group); continue; } const FaceTex& t = b.f[r.f].t; if (!t.fixed && !autoSkips(g_mats[t.mat])) use.push_back(r); }
    if (!AT.stairs) st.clear(); if (use.empty() && st.empty()) { say("Nothing here to texture"); return 0; } pushUndo("auto texture"); AutoSet a(g_sets[si], AT.seed); int n = 0; for (auto& r : regions(use)) n += autoRegion(a, r); for (int id : st) { if (M.pipes.count(id)) { Pipe& p = M.pipes[id]; for (auto& t : p.t) if (t.mat != caulkMat()) { t.mat = a.pick({ ggtex::K_CLEAN, ggtex::K_PLAIN }, 5); t.su = t.sv = a.den; t.ou = t.ov = 0; } p.dirty = true; } else if (M.cliffs.count(id)) { Cliff& p = M.cliffs[id]; for (int i = 0; i < CP_COUNT; i++) if (p.t[i].mat != caulkMat()) { PipeTex& t = p.t[i]; t.mat = a.pick({ ggtex::K_PLAIN, ggtex::K_CLEAN }, 5 + (i == CP_TOP)); t.su = t.sv = a.den; t.ou = t.ov = 0; } p.dirty = true; } else autoStair(a, M.stairs[id]); n++; }
    g_density = a.den; g_rev++; stairSync(true); AT.undo = g_undo.size(); AT.on = on; say("%d sides textured with %s%s", n, AT.set.c_str(), part ? "" : ". Again: another try"); return n;
}
