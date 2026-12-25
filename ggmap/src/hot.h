// hot.h - hotspot textures: a texture cut into rectangles by lines, and faces that pick the rectangle that fits them best
#pragma once
#include "map.h"

struct KV { std::string k, v; std::vector<KV> c; bool block = false; const KV* find(const char* n) const { for (auto& x : c) if (lower(x.k) == n) return &x; return nullptr; } std::string get(const char* n) const { const KV* q = find(n); return q ? q->v : ""; } };

enum { HO_ANY, HO_UP, HO_FLOOR, HO_CEIL, HO_COUNT }; enum { HT_NONE, HT_VERT, HT_HORZ };
static const char* const HO_NAME[] = { "Any", "Upwards", "Floor", "Ceiling" }; static const char* const HT_NAME[] = { "None", "Vertical", "Horizontal" };
struct HLine { bool vert; int pos, a, b; }; struct HCell { int x, y, w, h, orient = HO_ANY, tile = HT_NONE; };
struct HotTex { int w = 0, h = 0; std::vector<HLine> lines; std::vector<HCell> cells; };
static std::map<std::string, HotTex> g_hot;   // by lower case texture name
static struct { bool autoHot = false, combine = true; float angle = 33, sizeWeight = .1f; } g_hotOpt;
static HotTex* hotOf(int mat) { auto it = g_hot.find(lower(g_mats[mat].name)); return it == g_hot.end() ? nullptr : &it->second; }

static void hotCells(HotTex& t) {   // a cell keeps the settings of the old cell that lies under its middle
    std::set<int> xs = { 0, t.w }, ys = { 0, t.h }; for (auto& l : t.lines) { (l.vert ? xs : ys).insert(l.pos); (l.vert ? ys : xs).insert(l.a); (l.vert ? ys : xs).insert(l.b); } std::vector<int> X(xs.begin(), xs.end()), Y(ys.begin(), ys.end()); int nx = (int)X.size() - 1, ny = (int)Y.size() - 1; std::vector<int> id(std::max(0, nx * ny)); for (size_t i = 0; i < id.size(); i++) id[i] = (int)i;
    std::function<int(int)> root = [&](int i) { while (id[i] != i) i = id[i]; return i; }; auto cut = [&](bool vert, int pos, int a, int b) { for (auto& l : t.lines) if (l.vert == vert && l.pos == pos && l.a <= a && l.b >= b) return true; return false; };
    for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) { if (x + 1 < nx && !cut(true, X[x + 1], Y[y], Y[y + 1])) id[root(y * nx + x + 1)] = root(y * nx + x); if (y + 1 < ny && !cut(false, Y[y + 1], X[x], X[x + 1])) id[root((y + 1) * nx + x)] = root(y * nx + x); }
    std::map<int, HCell> m; for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) { int r = root(y * nx + x); auto it = m.find(r); if (it == m.end()) { HCell c; c.x = X[x]; c.y = Y[y]; c.w = X[x + 1]; c.h = Y[y + 1]; m[r] = c; } else { HCell& c = it->second; c.x = std::min(c.x, X[x]); c.y = std::min(c.y, Y[y]); c.w = std::max(c.w, X[x + 1]); c.h = std::max(c.h, Y[y + 1]); } }
    std::vector<HCell> n; for (auto& p : m) { HCell c = p.second; c.w -= c.x; c.h -= c.y; int cx = c.x + c.w / 2, cy = c.y + c.h / 2; for (auto& o : t.cells) if (cx >= o.x && cy >= o.y && cx < o.x + o.w && cy < o.y + o.h) { c.orient = o.orient; c.tile = o.tile; } if ((c.tile == HT_VERT && c.h != t.h) || (c.tile == HT_HORZ && c.w != t.w)) c.tile = HT_NONE; n.push_back(c); }
    std::sort(n.begin(), n.end(), [](const HCell& a, const HCell& b) { return a.y != b.y ? a.y < b.y : a.x < b.x; }); t.cells = n;
}
static HotTex& hotAdd(int mat) { loadMat(mat); HotTex& t = g_hot[lower(g_mats[mat].name)]; if (!t.w) { t.w = g_mats[mat].w; t.h = g_mats[mat].h; hotCells(t); } return t; }
static void defaultHotspots() {
    int m = matFind("base/trimsheet"); if (m < 0) return; g_hot.erase("base/trimsheet"); HotTex& t = hotAdd(m); t.lines = { { false, 128, 0, 256 }, { false, 192, 0, 256 }, { false, 224, 0, 256 }, { false, 240, 0, 256 }, { true, 128, 0, 128 }, { true, 64, 128, 192 }, { true, 128, 128, 192 } }; hotCells(t); for (auto& c : t.cells) if (c.y >= 224) c.tile = HT_HORZ;
}
static void hotMoveLine(HotTex& t, int i, int pos) {
    HLine& l = t.lines[i]; int lo = 1, hi = (l.vert ? t.w : t.h) - 1, old = l.pos; for (size_t k = 0; k < t.lines.size(); k++) { auto& o = t.lines[k]; if ((int)k == i || o.vert != l.vert || o.a >= l.b || l.a >= o.b) continue; if (o.pos < l.pos) lo = std::max(lo, o.pos + 1); else if (o.pos > l.pos) hi = std::min(hi, o.pos - 1); }
    pos = std::max(lo, std::min(hi, pos)); if (pos == old) return; bool v = l.vert; l.pos = pos; for (auto& o : t.lines) if (o.vert != v) { if (o.a == old) o.a = pos; if (o.b == old) o.b = pos; } hotCells(t);
}
static void hotAnchors(const HotTex& t, bool vert, int x, int y, int& a, int& b) { int along = vert ? y : x, across = vert ? x : y; a = 0; b = vert ? t.h : t.w; for (auto& l : t.lines) if (l.vert != vert && l.a <= across && l.b >= across) { if (l.pos <= along) a = std::max(a, l.pos); else b = std::min(b, l.pos); } }

// ---- applying ----
struct FaceRef { int b, f; bool operator<(const FaceRef& o) const { return b != o.b ? b < o.b : f < o.f; } bool operator==(const FaceRef& o) const { return b == o.b && f == o.f; } };
static bool sharedEdge(const Brush& a, const Face& fa, const Brush& b, const Face& fb, V3* p = nullptr, V3* q = nullptr) {   // also true when the edges only overlap for a part
    for (size_t i = 0; i < fa.idx.size(); i++) { V3 a0 = a.v[fa.idx[i]], a1 = a.v[fa.idx[(i + 1) % fa.idx.size()]], d = a1 - a0; double l = len(d); if (l < .01) continue; d = d * (1 / l); for (size_t j = 0; j < fb.idx.size(); j++) { V3 b0 = b.v[fb.idx[j]] - a0, b1 = b.v[fb.idx[(j + 1) % fb.idx.size()]] - a0; if (len(b0 - d * dot(b0, d)) > .05 || len(b1 - d * dot(b1, d)) > .05) continue; double s = std::max(0., std::min(dot(b0, d), dot(b1, d))), e = std::min(l, std::max(dot(b0, d), dot(b1, d))); if (e - s < .1) continue; if (p) *p = a0 + d * s; if (q) *q = a0 + d * e; return true; } } return false;
}
static Rng g_rng(20261225);
static bool hotIsland(const std::vector<FaceRef>& isl, const HotTex& t, double density, int forced) {
    if (isl.empty() || t.cells.empty()) return false; { Brush& b = ed(isl[0].b); Face& f = b.f[isl[0].f]; faceProject(f.t, f.p.n, 1); if (fabs(f.p.n.z) > .985) { double bl = 0; V3 bd; for (size_t i = 0; i < f.idx.size(); i++) { V3 d = b.v[f.idx[(i + 1) % f.idx.size()]] - b.v[f.idx[i]]; if (len(d) > bl + .01) { bl = len(d); bd = d; } } f.t.U = norm(bd); f.t.V = norm(cross(f.t.U, f.p.n)); } }
    std::vector<char> done(isl.size(), 0); done[0] = 1; for (bool go = true; go;) { go = false; for (size_t i = 0; i < isl.size(); i++) if (done[i]) for (size_t j = 0; j < isl.size(); j++) if (!done[j]) { const Brush &A = *M.br[isl[i].b], &B = *M.br[isl[j].b]; if (!sharedEdge(A, A.f[isl[i].f], B, B.f[isl[j].f])) continue; FaceTex w = wrapTex(A.f[isl[i].f].t, A.f[isl[i].f].p, B.f[isl[j].f].p); Face& f = ed(isl[j].b).f[isl[j].f]; f.t.U = w.U; f.t.V = w.V; f.t.uo = w.uo; f.t.vo = w.vo; done[j] = 1; go = true; } }
    UVBox bx; for (auto& r : isl) { UVBox k = uvBox(*M.br[r.b], M.br[r.b]->f[r.f]); bx.add(k.u0, k.v0); bx.add(k.u1, k.v1); } double bw = bx.w(), bh = bx.h(); if (bw < .01 || bh < .01) return false; double nz = M.br[isl[0].b]->f[isl[0].f].p.n.z; bool floor_ = nz > .985, ceil_ = nz < -.985;
    struct C { double s; int i; bool rot; }; std::vector<C> cs; double wgt = g_hotOpt.sizeWeight; for (size_t i = 0; i < t.cells.size(); i++) { const HCell& c = t.cells[i]; if (forced >= 0 ? forced != (int)i : ((c.orient == HO_FLOOR && !floor_) || (c.orient == HO_CEIL && !ceil_) || (c.orient == HO_UP && (floor_ || ceil_)))) continue; for (int r = 0; r < 2; r++) { if (r && c.orient == HO_UP) continue; double pw = (r ? bh : bw) * density, ph = (r ? bw : bh) * density, cw = c.w, ch = c.h; if (c.tile == HT_HORZ) cw = std::max(cw, pw * ch / ph); if (c.tile == HT_VERT) ch = std::max(ch, ph * cw / pw); cs.push_back({ (1 - wgt) * fabs(log((pw / ph) / (cw / ch))) + wgt * .5 * fabs(log((pw * ph) / (cw * ch))), (int)i, r != 0 }); } }
    if (cs.empty()) return false; double best = 1e30; for (auto& c : cs) best = std::min(best, c.s); std::vector<C> top; for (auto& c : cs) if (c.s < best + .04) top.push_back(c); C pick = top[g_rng.i((int)top.size())]; const HCell& c = t.cells[pick.i]; bool turn = c.orient != HO_UP && g_rng.chance(.5f);
    for (auto& r : isl) {
        Face& f = ed(r.b).f[r.f]; FaceTex o = f.t; V3 A = o.U * (1 / bw), B = o.V * (1 / bh); double a = (o.uo - bx.u0) / bw, b = (o.vo - bx.v0) / bh; if (pick.rot) { V3 q = A; double qo = a; A = B; a = b; B = -q; b = 1 - qo; } if (turn) { A = -A; a = 1 - a; B = -B; b = 1 - b; } double iw = pick.rot ? bh : bw, ih = pick.rot ? bw : bh, cw = c.w, ch = c.h; if (c.tile == HT_HORZ) cw = iw * ch / ih; if (c.tile == HT_VERT) ch = ih * cw / iw;
        f.t.U = A * cw; f.t.uo = a * cw + c.x; f.t.V = B * ch; f.t.vo = b * ch + c.y; f.t.fixed = forced >= 0 ? true : f.t.fixed;
    } return true;
}
static int hotApply(std::vector<FaceRef> fs, double density, int forced = -1) {   // forced: one cell for every face, which then stays put
    int n = 0; std::map<int, std::vector<FaceRef>> by; for (auto& r : fs) { const Face& f = M.br[r.b]->f[r.f]; if (hotOf(f.t.mat) && (forced >= 0 || !f.t.fixed)) by[f.t.mat].push_back(r); } double lim = cos(g_hotOpt.angle * DPI / 180);
    for (auto& g : by) { auto& v = g.second; const HotTex& t = *hotOf(g.first); std::vector<char> used(v.size(), 0); for (size_t i = 0; i < v.size(); i++) { if (used[i]) continue; std::vector<FaceRef> isl = { v[i] }; used[i] = 1; if (g_hotOpt.combine) for (size_t a = 0; a < isl.size(); a++) for (size_t j = 0; j < v.size(); j++) { if (used[j]) continue; const Brush &A = *M.br[isl[a].b], &B = *M.br[v[j].b]; const Face &fa = A.f[isl[a].f], &fb = B.f[v[j].f]; if (dot(fa.p.n, fb.p.n) < lim - 1e-9 || !sharedEdge(A, fa, B, fb)) continue; used[j] = 1; isl.push_back(v[j]); } if (hotIsland(isl, t, density, forced)) n += (int)isl.size(); } } return n;
}

// ---- JSON, the same layout Anvil writes ----
static bool parseJson(const char*& p, KV& o) {
    auto ws = [&]() { while (*p && (u8)*p <= 32) p++; }; auto str = [&](std::string& s) { if (*p != '"') return false; p++; while (*p && *p != '"') { if (*p == '\\' && p[1]) { p++; s += *p == 'n' ? '\n' : *p == 't' ? '\t' : *p; } else s += *p; p++; } if (*p) p++; return true; }; ws();
    if (*p == '{' || *p == '[') { bool ob = *p == '{'; o.block = true; p++; for (;;) { ws(); if (*p == '}' || *p == ']') { p++; return true; } if (*p == ',') { p++; continue; } if (!*p) return false; KV c; if (ob) { if (!str(c.k)) return false; ws(); if (*p++ != ':') return false; } if (!parseJson(p, c)) return false; o.c.push_back(c); } }
    if (*p == '"') return str(o.v); const char* s = p; while (*p && !strchr(",]} \r\n\t", *p)) p++; o.v.assign(s, p); return p > s;
}
static bool hotSaveJson(const std::string& path) {
    std::string o = "{\n  \"version\": \"1.0\",\n  \"textures\": {"; char b[256]; bool first = true;
    for (auto& h : g_hot) { int k = matFind(h.first); std::string n = k >= 0 && !g_mats[k].builtin && g_mats[k].wadOff < 0 && !g_mats[k].file.empty() ? g_mats[k].file.substr(g_mats[k].file.find_last_of('\\') + 1) : h.first; const HotTex& t = h.second; snprintf(b, sizeof b, "%s\n    \"%s\": {\n      \"image_width\": %d,\n      \"image_height\": %d,\n      \"lines\": [", first ? "" : ",", n.c_str(), t.w, t.h); o += b; first = false; bool f = true; for (auto& l : t.lines) { snprintf(b, sizeof b, "%s\n        {\"axis\": \"%s\", \"pos\": %d, \"start\": %d, \"end\": %d}", f ? "" : ",", l.vert ? "v" : "h", l.pos, l.a, l.b); o += b; f = false; } o += "],\n      \"cell_orientations\": {"; f = true; for (auto& c : t.cells) { snprintf(b, sizeof b, "%s\n        \"%d_%d_%d_%d\": \"%s\"", f ? "" : ",", c.x, c.y, c.w, c.h, HO_NAME[c.orient]); o += b; f = false; } o += "},\n      \"cell_tiling\": {"; f = true; for (auto& c : t.cells) if (c.tile) { snprintf(b, sizeof b, "%s\n        \"%d_%d_%d_%d\": \"%s\"", f ? "" : ",", c.x, c.y, c.w, c.h, HT_NAME[c.tile]); o += b; f = false; } o += "}\n    }"; }
    o += "\n  }\n}\n"; return writeFile(path, o.data(), o.size());
}
static int hotLoadJson(const std::string& path) {
    std::vector<u8> d; if (!readFile(path, d)) return 0; d.push_back(0); const char* p = (const char*)d.data(); if ((u8)p[0] == 0xEF) p += 3; KV r; if (!parseJson(p, r)) return 0; const KV* ts = r.find("textures"); int n = 0; if (!ts) return 0;
    for (auto& t : ts->c) { HotTex h; h.w = atoi(t.get("image_width").c_str()); h.h = atoi(t.get("image_height").c_str()); if (h.w < 1 || h.h < 1) continue; if (const KV* ls = t.find("lines")) for (auto& l : ls->c) h.lines.push_back({ l.get("axis") == "v", atoi(l.get("pos").c_str()), atoi(l.get("start").c_str()), atoi(l.get("end").c_str()) }); hotCells(h);
        for (int pass = 0; pass < 2; pass++) if (const KV* os = t.find(pass ? "cell_tiling" : "cell_orientations")) for (auto& c : os->c) { int x, y, w, hh; if (sscanf(c.k.c_str(), "%d_%d_%d_%d", &x, &y, &w, &hh) != 4) continue; for (auto& q : h.cells) if (q.x == x && q.y == y && q.w == w && q.h == hh) for (int i = 0; i < (pass ? 3 : 4); i++) if (c.v == (pass ? HT_NAME[i] : HO_NAME[i])) (pass ? q.tile : q.orient) = i; }
        std::string nm = lower(t.k); if (g_matIx.find(nm) == g_matIx.end()) { size_t dt = nm.find_last_of('.'); std::string b = dt == std::string::npos ? nm : nm.substr(0, dt); for (auto& m : g_mats) { std::string q = lower(m.name); size_t s = q.find_last_of('/'); if (q == b || (s != std::string::npos && q.substr(s + 1) == b)) { nm = q; break; } } } g_hot[nm] = h; n++; } return n;
}
