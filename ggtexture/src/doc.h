// doc.h - what a texture is made of: plating (the base panels), a stack of elements on top, and a set of textures that share colors
#pragma once
#include "stamp.h"
#include "shape.h"

enum ColorSlot { C_PLATE, C_ALT, C_DARK, C_RECESS, C_ACCENT, C_ACCENT2, C_INK, C_GLOW, C_COUNT };
static const char* COLOR_NAME[C_COUNT] = { "Plate", "Second plate", "Dark plate", "Recess", "Accent", "Accent 2", "Ink", "Glow" };
struct Pal { vec3 c[C_COUNT]; float m[C_COUNT] = {}; };   // m: how much bare metal each color is

enum CornerStyle { CS_ROUND, CS_CHAMFER, CS_DIAGONAL, CS_NOTCH, CS_COUNT };
static const char* CORNER_NAME[CS_COUNT] = { "Round", "Chamfer", "Diagonal", "Notch" };

enum PlateDetail { PD_NONE, PD_LINE, PD_SCREWS, PD_STEP, PD_LINESCREWS, PD_PINSTRIPE, PD_COUNT };
static const char* DETAIL_NAME[PD_COUNT] = { "Plain", "Inner line", "Screws", "Raised middle", "Line + screws", "Pinstripe" };
struct Plate { float x, y, w, h; int tone, detail; float lift, shade; };

enum ElemType { ET_PANEL, ET_INSET, ET_TRIM, ET_SYMBOL, ET_TEXT, ET_LINE, ET_BOLTS, ET_SHAPE, ET_COUNT };
static const char* TYPE_NAME[ET_COUNT] = { "Panel", "Inset", "Trim", "Symbol", "Lettering", "Line", "Bolts", "Shape" };
enum Finish { FI_PAINT, FI_ENGRAVE, FI_RAISE, FI_CHROME, FI_GLOW, FI_SATIN, FI_HOLO, FI_COUNT };
static const char* FINISH_NAME[FI_COUNT] = { "Painted", "Engraved", "Raised", "Chrome", "Glowing", "Satin", "Holo foil" };

enum PanelKind { PK_RAISED, PK_OUTLINE, PK_STEPPED, PK_HATCH, PK_COUNT };
static const char* PANEL_NAME[PK_COUNT] = { "Raised plate", "Cut line", "Stepped plate", "Hatch" };
enum InsetKind { IK_FLAT, IK_SLATS, IK_RIBS, IK_PERF, IK_HEX, IK_LIGHT, IK_SCREEN, IK_FAN, IK_FINS, IK_ROLL, IK_CABLES, IK_GRATE, IK_HOLES, IK_GRILLE, IK_COUNT };
static const char* INSET_NAME[IK_COUNT] = { "Recess", "Vent slats", "Ribs", "Perforated", "Hex mesh", "Light panel", "Screen", "Fan", "Cooling fins", "Roll", "Cables", "Cut slots", "Cut holes", "Cut grille" };
enum TrimKind { TK_GROOVE, TK_RIDGE, TK_RAILS, TK_PIPE, TK_STRIPE, TK_TWIN, TK_HAZARD, TK_CHEVRONS, TK_LED, TK_TICKS, TK_TEETH, TK_RIVETS, TK_SLOTS, TK_COUNT };
static const char* TRIM_NAME[TK_COUNT] = { "Groove", "Ridge", "Rails", "Pipe", "Stripe", "Twin stripe", "Hazard", "Chevron tape", "LED line", "Ruler", "Teeth", "Rivet band", "Slots" };
enum LineKind { LK_PLAIN, LK_DOTS, LK_DASHED, LK_ELBOW, LK_FRAME, LK_BLOCK, LK_HAZARD, LK_COUNT };
static const char* LINE_NAME[LK_COUNT] = { "Line", "Callout", "Dashes", "Elbow", "Frame", "Block", "Hazard strip" };
enum BoltKind { BK_ROW, BK_CORNERS, BK_RING, BK_COUNT };
static const char* BOLT_NAME[BK_COUNT] = { "Bolt row", "Four bolts", "Bolt ring" };

// All sizes are in texture units; 1 unit is 1 pixel at 1x
struct Elem {
    int type = ET_PANEL, kind = 0; float x = 0, y = 0, w = 128, h = 128, rot = 0;
    int finish = FI_PAINT, color = C_ACCENT, style = CS_ROUND, count = 6, face = 0; float depth = 4, bevel = 4, corner = 12, rim = 6, weight = .5f, gap = 0;
    bool vert = false, flip = false, lock = false; char text[48] = "";
    int op = 0, edge = 0, mirror = 0; bool bare = false;   // shapes: what they do and their edge; mirror: 1 left-right, 2 up-down, 3 both; bare: keeps the color below
};
static float trimLen(const Elem& e, int W, int H) { return (float)(e.vert ? H : W); }

struct Tex {
    std::string name = "texture"; int role = 0, w = 1024, h = 1024; bool tileX = true, tileY = true;
    u32 seed = 1; int cols = 4, rows = 4; float merge = .6f, uneven = .5f, gap = 5, bevel = 4, corner = 10; int style = CS_CHAMFER; float variety = .5f, wear = .12f, density = .6f;
    int layout = 0;   // 0: a grid of plates, otherwise one of the theme's module layouts
    int var = 0; u32 base = 1;   // var: which version of a design; base: the plating shared by all clean and almost clean walls of a set
    std::vector<Plate> plates; std::vector<Elem> el;
};
static const int MAXT = 96;   // textures in one set
struct Set { int theme = 0; u32 seed = 1; Pal pal; std::vector<Tex> t; };

// ---- base panels: an uneven grid whose cells grow into bigger plates, across the edges too when that direction tiles
static std::vector<float> cutLine(Rng& r, float len, int n, float uneven) {
    std::vector<float> w(n), out(1, 0.f); float s = 0; for (auto& v : w) { v = lerpf(1, r.chance(.5f) ? .5f : 1.6f, uneven); s += v; } float at = 0;
    for (int i = 0; i < n; i++) { at += w[i] / s * len; out.push_back(i == n - 1 ? len : roundf(at / 16) * 16); }
    for (int i = 1; i < n; i++) if (out[i] < out[i - 1] + 32) out[i] = out[i - 1] + 32;
    return out;
}
static void genPlates(Tex& t) {
    if (t.layout) { t.plates.assign(1, Plate{ 0, 0, (float)t.w, (float)t.h, C_PLATE, PD_NONE, 0, 0 }); return; }
    Rng r(t.seed * 31u + 7); t.cols = std::max(1, std::min(t.cols, t.w / 48)); t.rows = std::max(1, std::min(t.rows, t.h / 48));
    std::vector<float> xs = cutLine(r, (float)t.w, t.cols, t.uneven), ys = cutLine(r, (float)t.h, t.rows, t.uneven); int C = t.cols, R = t.rows; std::vector<u8> used(C * R, 0); std::vector<int> order(C * R); for (int i = 0; i < C * R; i++) order[i] = i;
    for (int i = C * R - 1; i > 0; i--) std::swap(order[i], order[r.i(i + 1)]);
    t.plates.clear();
    for (int o : order) {
        int c = o % C, w0 = o / C; if (used[o]) continue; int sw = 1, sh = 1; if (r.chance(t.merge)) { sw = 1 + r.i(3); sh = 1 + r.i(3); }
        auto fits = [&](int a, int b) { if (a > C || b > R || (!t.tileX && c + a > C) || (!t.tileY && w0 + b > R)) return false; for (int j = 0; j < b; j++) for (int i = 0; i < a; i++) if (used[(w0 + j) % R * C + (c + i) % C]) return false; return true; };
        while (!fits(sw, sh)) { if (sw >= sh && sw > 1) sw--; else sh--; }
        for (int j = 0; j < sh; j++) for (int i = 0; i < sw; i++) used[(w0 + j) % R * C + (c + i) % C] = 1;
        Plate p; p.x = xs[c]; p.y = ys[w0]; p.w = p.h = 0; for (int i = 0; i < sw; i++) p.w += xs[(c + i) % C + 1] - xs[(c + i) % C]; for (int j = 0; j < sh; j++) p.h += ys[(w0 + j) % R + 1] - ys[(w0 + j) % R];
        float k = r.f(); p.tone = k < .07f * t.variety * 2 ? C_DARK : k < .22f * t.variety * 2 ? C_ALT : C_PLATE; p.shade = (r.f() - .5f) * .07f * t.variety; p.lift = r.chance(.25f) ? 2.f * t.variety : 0;
        float d = r.f(), m = std::min(p.w, p.h); p.detail = PD_NONE; if (m >= 90) p.detail = d < .34f ? PD_NONE : d < .5f ? PD_LINE : d < .68f ? PD_SCREWS : d < .8f ? PD_STEP : d < .94f ? PD_LINESCREWS : PD_PINSTRIPE;
        t.plates.push_back(p);
    }
}

// ---- files: plain text, one thing per line
static std::string saveText(const Set& s) {
    std::string o; char b[640]; auto add = [&](const char* f, ...) { va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); o += b; };
    add("ggtexture 1\nset %d %u\n", s.theme, s.seed); for (auto& c : s.pal.c) add("color %.4f %.4f %.4f\n", c.x, c.y, c.z); o += "metal"; for (float m : s.pal.m) add(" %.3f", m); o += "\n";
    for (auto& t : s.t) {
        add("texture %d %d %d %d %d %u %d %d %d %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %s\n", t.role, t.w, t.h, t.tileX, t.tileY, t.seed, t.cols, t.rows, t.style, t.merge, t.uneven, t.gap, t.bevel, t.corner, t.variety, t.wear, t.density, t.name.c_str());
        if (t.layout) add("layout %d %d %u\n", t.layout, t.var, t.base);
        for (auto& p : t.plates) add("plate %.3f %.3f %.3f %.3f %d %d %.3f %.4f\n", p.x, p.y, p.w, p.h, p.tone, p.detail, p.lift, p.shade);
        for (auto& e : t.el) { add("elem %d %d %.3f %.3f %.3f %.3f %.3f %d %d %d %d %.3f %.3f %.3f %.3f %.3f %.3f %d %d %d \"%s\" %s\n", e.type, e.kind, e.x, e.y, e.w, e.h, e.rot, e.finish, e.color, e.style, e.count, e.depth, e.bevel, e.corner, e.rim, e.weight, e.gap, e.vert, e.flip, e.lock, g_faces[std::max(0, std::min(e.face, (int)g_faces.size() - 1))].name.c_str(), e.text); if (e.op || e.edge || e.mirror || e.bare) add("more %d %d %d %d\n", e.op, e.edge, e.mirror, e.bare); }
    }
    return o;
}
static void cleanElem(Elem& e, int W, int H) {   // keeps values from a damaged file (or a wild drag) inside sane limits
    auto ok = [](float& v, float a, float b, float d) { if (!(v == v)) v = d; v = clampf(v, a, b); };
    static const int KN[ET_COUNT] = { PK_COUNT, IK_COUNT, TK_COUNT, SY_COUNT, 1, LK_COUNT, BK_COUNT, SH_COUNT };
    e.type = std::max(0, std::min(e.type, ET_COUNT - 1)); e.kind = std::max(0, std::min(e.kind, KN[e.type] - 1)); e.finish = std::max(0, std::min(e.finish, FI_COUNT - 1)); e.color = std::max(0, std::min(e.color, C_COUNT - 1)); e.style = std::max(0, std::min(e.style, CS_COUNT - 1));
    e.count = std::max(1, std::min(e.count, 128)); e.face = std::max(0, std::min(e.face, (int)g_faces.size() - 1)); ok(e.w, 4, (float)W, 64); ok(e.h, 4, (float)H, 64); ok(e.x, 0, (float)W, 0); ok(e.y, 0, (float)H, 0); ok(e.rot, -3600, 3600, 0); e.rot = wrapf(e.rot, 360);
    ok(e.depth, e.type == ET_SHAPE ? -48.f : 0.f, 48, 4); ok(e.bevel, .5f, 64, 4); e.op = std::max(0, std::min(e.op, OP_COUNT - 1)); e.edge = std::max(0, std::min(e.edge, EG_COUNT - 1)); e.mirror &= 3; ok(e.corner, 0, 512, 8); ok(e.rim, 0, 64, 6); ok(e.weight, 0, 1, .5f); ok(e.gap, 0, 1, 0);
}
static bool loadText(const std::string& s, Set& out) {
    if (s.compare(0, 11, "ggtexture 1") != 0) return false; Set S; S.pal = out.pal; for (float& m : S.pal.m) m = 0; size_t at = 0; int nc = 0;
    while (at < s.size()) {
        size_t e = s.find('\n', at); if (e == std::string::npos) e = s.size(); std::string l = s.substr(at, e - at); at = e + 1; if (!l.empty() && l.back() == '\r') l.pop_back();
        int tx, ty, n = 0;
        if (sscanf(l.c_str(), "set %d %u", &S.theme, &S.seed) == 2) continue;
        if (l.compare(0, 6, "color ") == 0) { if (nc < C_COUNT) { vec3 c; if (sscanf(l.c_str(), "color %f %f %f", &c.x, &c.y, &c.z) == 3) S.pal.c[nc++] = c; } continue; }
        if (l.compare(0, 8, "texture ") == 0) {
            Tex t; if (sscanf(l.c_str(), "texture %d %d %d %d %d %u %d %d %d %f %f %f %f %f %f %f %f %n", &t.role, &t.w, &t.h, &tx, &ty, &t.seed, &t.cols, &t.rows, &t.style, &t.merge, &t.uneven, &t.gap, &t.bevel, &t.corner, &t.variety, &t.wear, &t.density, &n) < 17) return false;
            t.tileX = tx != 0; t.tileY = ty != 0; t.name = n < (int)l.size() ? l.substr(n) : "texture"; for (auto& ch : t.name) if (strchr("\\/:*?\"<>|", ch)) ch = '_'; auto pw = [](int v) { return v >= 256 && v <= 2048 && !(v & (v - 1)); }; if (!pw(t.w) || !pw(t.h)) return false; t.style = std::max(0, std::min(t.style, CS_COUNT - 1)); t.role = std::max(0, std::min(t.role, 31)); t.base = S.seed;
            t.gap = clampf(t.gap, 0, 32); t.bevel = clampf(t.bevel, .5f, 32); t.corner = clampf(t.corner, 0, 128); if ((int)S.t.size() >= MAXT) return false; S.t.push_back(t); continue;
        }
        if (l.compare(0, 6, "metal ") == 0) { float* m = S.pal.m; sscanf(l.c_str(), "metal %f %f %f %f %f %f %f %f", m, m + 1, m + 2, m + 3, m + 4, m + 5, m + 6, m + 7); for (float& v : S.pal.m) v = v == v ? sat(v) : 0; continue; }
        if (S.t.empty()) continue; Tex& t = S.t.back();
        if (l.compare(0, 7, "layout ") == 0) { sscanf(l.c_str(), "layout %d %d %u", &t.layout, &t.var, &t.base); t.layout = std::max(0, std::min(t.layout, 63)); t.var = std::max(0, std::min(t.var, 9999)); continue; }
        if (l.compare(0, 5, "more ") == 0) { int b = 0; if (!t.el.empty()) { Elem& q = t.el.back(); if (sscanf(l.c_str(), "more %d %d %d %d", &q.op, &q.edge, &q.mirror, &b) == 4) q.bare = b != 0; cleanElem(q, t.w, t.h); } continue; }
        if (l.compare(0, 6, "plate ") == 0) { Plate p; if (sscanf(l.c_str(), "plate %f %f %f %f %d %d %f %f", &p.x, &p.y, &p.w, &p.h, &p.tone, &p.detail, &p.lift, &p.shade) == 8 && t.plates.size() < 2000) { p.tone = std::max(0, std::min(p.tone, C_COUNT - 1)); p.detail = std::max(0, std::min(p.detail, PD_COUNT - 1)); p.x = clampf(p.x, 0, (float)t.w); p.y = clampf(p.y, 0, (float)t.h); p.w = clampf(p.w, 1, (float)t.w); p.h = clampf(p.h, 1, (float)t.h); t.plates.push_back(p); } continue; }
        if (l.compare(0, 5, "elem ") == 0) {
            Elem q; int v = 0, f = 0, k = 0; char face[80] = ""; int g = sscanf(l.c_str(), "elem %d %d %f %f %f %f %f %d %d %d %d %f %f %f %f %f %f %d %d %d \"%79[^\"]\" %n", &q.type, &q.kind, &q.x, &q.y, &q.w, &q.h, &q.rot, &q.finish, &q.color, &q.style, &q.count, &q.depth, &q.bevel, &q.corner, &q.rim, &q.weight, &q.gap, &v, &f, &k, face, &n);
            if (g < 21) continue; q.vert = v != 0; q.flip = f != 0; q.lock = k != 0; if (n > 0 && n < (int)l.size()) snprintf(q.text, sizeof q.text, "%s", l.c_str() + n); q.face = 0; for (size_t i = 0; i < g_faces.size(); i++) if (g_faces[i].name == face) q.face = (int)i;
            cleanElem(q, t.w, t.h); if (t.el.size() < 1000) t.el.push_back(q);
        }
    }
    if (S.t.empty()) return false; out = S; return true;
}
