// ggtex.cpp - ggtexture as a module. Its headers are used exactly as they are, inside a namespace of their own.
// Everything they could want from the system has to be included before that namespace opens.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <functional>
#include <initializer_list>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>
#include "ggtex.h"
#ifdef _MSC_VER
#pragma warning(disable : 4505)   // the parts that only ggtexture itself uses
#endif

namespace ggt {
#include "ggtexture/compose.h"
#include "ggtexture/theme.h"
}

namespace ggtex {
using namespace ggt;
struct SetData { ggt::Set s; std::vector<Info> info; };
static std::mutex g_lock;   // ggtexture keeps a cache of drawn symbols that only one thread at a time may touch
static const float LIGHT = 2.2f;   // the angle of the light ggtexture starts with
static const char* const SHEETNAME = "trimsheet";

const Cell CELLS[] = { { 0, 0, 1024, 256, true }, { 0, 256, 1024, 128, true }, { 0, 384, 1024, 128, true }, { 0, 512, 1024, 64, true }, { 0, 576, 1024, 64, true }, { 0, 640, 1024, 64, true }, { 0, 704, 1024, 32, true }, { 0, 736, 1024, 32, true }, { 0, 768, 256, 256, false }, { 256, 768, 256, 256, false }, { 512, 768, 256, 256, false }, { 768, 768, 256, 256, false } };
const int NCELL = (int)(sizeof CELLS / sizeof *CELLS);

static bool isSheet(const Tex& t) { return t.w == SHEET && t.h == SHEET && t.name.compare(0, strlen(SHEETNAME), SHEETNAME) == 0; }
static int kindOf(const ggt::Set& s, const Tex& t) {   // by the name of the role, so new themes only have to use the usual words
    if (isSheet(t)) return K_SHEET; const Theme& th = THEMES[s.theme]; std::string n = t.role < th.nrole ? th.roles[t.role].name : t.name; for (auto& c : n) c = (char)tolower((unsigned char)c); auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    return has("floor") || has("ground") ? K_FLOOR : has("ceil") ? K_CEILING : has("trim") ? K_TRIM : has("pillar") || has("column") ? K_PILLAR : has("light") || has("lamp") ? K_LIGHTS : has("graphic") || has("mural") ? K_GRAPHIC : has("clean") ? K_CLEAN : has("plain") ? K_PLAIN : has("tech") ? K_TECH : K_WALL;
}
static ggtex::Set wrap(ggt::Set&& s) { auto d = std::make_shared<SetData>(); d->s = std::move(s); for (auto& t : d->s.t) d->info.push_back({ t.name, kindOf(d->s, t), t.w, t.h, t.tileX, t.tileY }); return d; }

std::vector<std::string> themes() { std::vector<std::string> r; for (int i = 0; i < NTHEME; i++) r.push_back(THEMES[i].name); return r; }
std::vector<std::string> palettes(int t) { std::vector<std::string> r; if (t >= 0 && t < NTHEME) for (int i = 0; i < THEMES[t].npal; i++) r.push_back(THEMES[t].pals[i].name); return r; }
std::vector<std::string> sizes() { return std::vector<std::string>(SIZE_NAME, SIZE_NAME + NSIZE); }
ggtex::Set make(int theme, int pal, uint32_t seed, int size) { std::lock_guard<std::mutex> l(g_lock); ggt::Set s; theme = std::max(0, std::min(theme, NTHEME - 1)); makeSet(s, theme, seed, std::max(0, std::min(size, (int)NSIZE - 1))); setPalette(s, std::max(0, std::min(pal, THEMES[theme].npal - 1))); return wrap(std::move(s)); }
ggtex::Set parse(const std::string& txt) { std::lock_guard<std::mutex> l(g_lock); ggt::Set s; setPalette(s, 0); if (!loadText(txt, s)) return nullptr; if (s.theme < 0 || s.theme >= NTHEME) s.theme = 0; return wrap(std::move(s)); }
std::string text(const ggtex::Set& s) { return s ? saveText(s->s) : std::string(); }
ggtex::Set recolor(const ggtex::Set& s, int pal) { ggt::Set n = s->s; if (pal >= 0 && pal < THEMES[n.theme].npal) setPalette(n, pal); return wrap(std::move(n)); }
int theme(const ggtex::Set& s) { return s->s.theme; }
uint32_t seed(const ggtex::Set& s) { return s->s.seed; }
const std::vector<Info>& list(const ggtex::Set& s) { return s->info; }

// ---- the trim sheet: an ordinary ggtexture texture made of bands, so ggtexture can open and change it too
static void sheetTex(Tex& t, uint32_t seed, uint32_t base) {
    t = Tex(); t.name = SHEETNAME; t.w = t.h = SHEET; t.tileX = true; t.tileY = false; t.role = R_TRIM; t.seed = seed; t.base = base; t.cols = 4; t.rows = 8; t.gap = 4; t.bevel = 4; t.wear = .14f; Rng r(seed * 31u + 5); t.style = r.i(CS_COUNT); t.corner = r.range(5, 12);
    auto plate = [&](float x, float y, float w, float h, int tone, int detail = PD_NONE) { Plate p = { x, y, w, h, tone, detail, 0, (r.f() - .5f) * .04f }; t.plates.push_back(p); };
    auto put = [&](Elem e) { cleanElem(e, t.w, t.h); t.el.push_back(e); };
    auto trim = [&](int kind, float y, float h, int color = -1) { Elem e = mk(ET_TRIM, kind, 0, y, 64, h); if (kind == TK_LED) e.style = CS_ROUND; if (color >= 0) e.color = color; put(e); };
    auto inset = [&](int kind, float x, float y, float w, float h, int count = 0) { Elem e = mk(ET_INSET, kind, x, y, w, h); e.style = t.style; e.corner = std::min(e.corner, std::min(w, h) * .2f); if (count) e.count = count; put(e); };
    auto band = [&](int c, int n, int tone, int detail = PD_NONE) { for (int i = 0; i < n; i++) plate(i * (float)SHEET / n, (float)CELLS[c].y, (float)SHEET / n, (float)CELLS[c].h, tone, detail); };
    // wide panels with a line of something along the foot
    int n = pickOf(r, { 2, 4, 4 }); band(CE_WIDE, n, C_PLATE, pickOf(r, { PD_SCREWS, PD_LINESCREWS, PD_STEP })); trim(pickOf(r, { TK_GROOVE, TK_SLOTS, TK_RIDGE }), 204, 22); if (r.chance(.6f)) trim(pickOf(r, { TK_STRIPE, TK_TWIN }), 40, 14);
    // vents between short plates
    band(CE_VENTS, 4, C_ALT); { int k = pickOf(r, { IK_SLATS, IK_RIBS, IK_PERF, IK_FINS }); for (int i = 0; i < 4; i++) inset(k, i * 256 + 128.f, 320, 176, 72); }
    // pipes or cables in a channel
    band(CE_PIPES, 1, C_DARK); trim(TK_PIPE, 424, r.range(34, 44)); trim(pickOf(r, { TK_PIPE, TK_RAILS }), 472, r.range(24, 34));
    band(CE_HAZARD, 1, C_PLATE); trim(pickOf(r, { TK_HAZARD, TK_HAZARD, TK_CHEVRONS }), 544, 40);
    band(CE_BEAM, 2, C_ALT); trim(pickOf(r, { TK_RIVETS, TK_RAILS, TK_TEETH }), 608, 30);
    band(CE_LED, 1, C_DARK); trim(TK_LED, 672, 30);
    band(CE_RAIL, 1, C_PLATE); trim(pickOf(r, { TK_RIDGE, TK_GROOVE }), 720, 14);
    band(CE_EDGE, 4, C_DARK);
    // four squares: a panel, a hatch, a light and a fan or grille
    plate(0, 768, 256, 256, C_PLATE, PD_LINESCREWS); { Elem s = sfSymbol(r, sfSmallSym(r), 128, 896, 110, 110); s.finish = pickOf(r, { FI_ENGRAVE, FI_PAINT }); s.color = r.chance(.5f) ? C_ACCENT : C_INK; put(s); }
    plate(256, 768, 256, 256, C_ALT); { Elem h = mk(ET_PANEL, PK_HATCH, 384, 896, 184, 184); put(h); Elem b = mk(ET_BOLTS, BK_CORNERS, 384, 896, 222, 222); put(b); }
    plate(512, 768, 256, 256, C_ALT, PD_SCREWS); inset(IK_LIGHT, 640, 896, 176, 176, 2);
    plate(768, 768, 256, 256, C_PLATE); { int k = pickOf(r, { IK_FAN, IK_GRILLE, IK_SLATS }); Elem e = mk(ET_INSET, k, 896, 896, 186, 186); if (k != IK_FAN) e.style = t.style; put(e); }
}
ggtex::Set withoutSheet(const ggtex::Set& s) { ggt::Set n = s->s; std::vector<Tex> k; for (auto& t : n.t) if (!isSheet(t)) k.push_back(t); n.t.swap(k); return n.t.empty() ? s : wrap(std::move(n)); }
ggtex::Set withSheet(const ggtex::Set& s, uint32_t seed) { std::lock_guard<std::mutex> l(g_lock); ggt::Set n = s->s; Tex t; sheetTex(t, seed, n.seed); bool done = false; for (auto& q : n.t) if (isSheet(q) && !done) { q = t; done = true; } if (!done) { if ((int)n.t.size() >= MAXT) n.t.pop_back(); n.t.push_back(t); } return wrap(std::move(n)); }
ggtex::Set another(const ggtex::Set& s, int i, uint32_t seed) { if (i < 0 || i >= (int)s->s.t.size()) return s; if (isSheet(s->s.t[i])) return withSheet(s, seed); std::lock_guard<std::mutex> l(g_lock); ggt::Set n = s->s; redoTex(THEMES[n.theme], n.t[i], seed, true); return wrap(std::move(n)); }

bool render(const ggtex::Set& s, int i, float scale, bool maps, Shot& o) {
    std::lock_guard<std::mutex> l(g_lock); if (!s || i < 0 || i >= (int)s->s.t.size()) return false; Maps m; compose(s->s.t[i], s->s.pal, scale, m); size_t n = (size_t)m.w * m.h; o.w = m.w; o.h = m.h; o.lit.resize(n); size_t g = 0;
    parallelFor(m.h, 16, [&](int a, int b) { for (size_t k = (size_t)a * m.w; k < (size_t)b * m.w; k++) o.lit[k] = litPacked(m, k, LIGHT); });
    for (size_t k = 0; k < n; k++) { uint32_t c = m.c[k]; g += std::max(std::max(c & 255, c >> 8 & 255), c >> 16 & 255) > 90; } o.glowing = n ? (float)g / n : 0;
    if (maps) { o.color = m.a; o.normal = m.b; o.glow = m.c; for (auto& c : o.glow) c |= 0xFF000000u; } return true;
}
}
