// xtable.h - what the phone, keygen, text mode, teletext and cursor walls have in common: each is one table (XMode) of kinds, knobs and functions. Included by gen.h.
// To add a wall: a section of kinds in styles.h, a function that returns its XMode, one line in xmode() in xlist.h.
#pragma once

struct RollOpts;
struct XField { int f; const char* name; std::vector<std::string> v; };   // a knob; without names it is one of the shared ones (motif, palette, frames...)
struct XMode {
    int k0; const char *tab, *tip, *noun, *one, *folder, *say, *hint, *group; int gf; int sel[5]; std::vector<XField> f; std::vector<float> w; std::vector<std::vector<const char*>> opts;   // gf: the knob whose values are the second list on the left; sel: the knobs that are selects there
    bool (*used)(const Recipe&, int); bool (*moves)(const Recipe&); int (*words)(const Recipe&); bool (*roll)(Recipe&, int, Rng&); void (*text)(Recipe&, const RollOpts&, Rng&); Size (*size)(const Recipe&); Frames (*frames)(const Recipe&, int); std::string (*title)(const Recipe&);   // words: how many text fields it has; roll: false leaves it to plain chance
};
static const XMode& xmode(int m);   // 6 to 10
static const XMode& xOf(int k) { return xmode(kindMode(k)); }
static const XField* xField(int k, int f) { for (auto& q : xOf(k).f) if (q.f == f) return &q; return nullptr; }
static const std::vector<const char*>& xOpts(int k) { const XMode& m = xOf(k); return m.opts[k - m.k0]; }
static bool xUsed(const Recipe& r, int f) { const XMode& m = xOf(r[R_KIND]); if (f == R_KIND || f == R_SEED) return true; if (f == R_LAYOUT) return xOpts(r[R_KIND]).size() > 1; if (f >= R_N || !xField(r[R_KIND], f)) return false; if (f == R_FRAMES || f == R_DELAY) return m.moves(r); return m.used(r, f); }
template <int N> static std::vector<std::string> xs(const char* const (&a)[N]) { return std::vector<std::string>(a, a + N); }
static const char* fieldName(const Recipe& r, int f) { if (xKind(r[R_KIND])) if (const XField* q = xField(r[R_KIND], f)) if (*q->name) return q->name; return R_NAMES[f]; }
