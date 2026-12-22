// fontsmith: builds the sweatshop genre font library.
// A glyph starts as a stroke skeleton. The style picks the alphabet, pen, proportions and stroke ends; the strokes are
// rendered into a signed field on a fine grid, effects are applied to the field, and its zero contour is traced and
// fitted with quadratic curves. Spacing and kerning are measured from the finished shapes. ttf.h writes the font.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <map>
#include <thread>
#include <atomic>
#include <algorithm>
#include <filesystem>
#include <chrono>
#include "styles.h"
#include "styles2.h"
#include "skeletons.h"
#include "alternates.h"
#include "alternates2.h"
#include "glyphs.h"
#include "bitmaps.h"
#include "geom.h"
#include "ttf.h"

namespace fs = std::filesystem;

// ------------------------------------------------------------------ skeletons
struct Path {
    std::vector<V2> p; std::vector<float> rad; std::vector<char> arc;
    bool dot = false, idot = false, free = false, closed = false, fS = false, fE = false;   // free: not tied to the guide lines
};

static float radial(float c, float s, const Style& st) {
    float ac = std::fabs(c), as = std::fabs(s);
    if (st.oct > 0) {
        float r = 1e9f;
        if (ac > 1e-6f) r = std::min(r, 1.f / ac);
        if (as > 1e-6f) r = std::min(r, 1.f / as);
        return std::min(r, (2.f - st.oct) / (ac + as));
    }
    if (st.sq > 0) { float n = 2.f / (1.f - 0.85f * st.sq); return std::pow(std::pow(ac, n) + std::pow(as, n), -1.f / n); }
    return 1.f;
}
static bool isAngle(float a, float target) { float d = std::fmod(a - target, 360.f); if (d < 0) d += 360; return d < 1 || d > 359; }

// Round shapes that peak on a guide line overshoot it slightly so they look as tall as flat ones.
static void samplePaths(const char* sk, const Style& st, bool lower, std::vector<Path>& out) {
    const float OS = st.oct > 0 ? 0.f : 11.f * (1 - st.sq);
    Path cur;
    auto flush = [&] { if (!cur.p.empty()) out.push_back(cur); cur = Path(); };
    const char* p = sk;
    auto num = [&]() -> float {
        while (*p == ' ' || *p == ',') p++;
        char* e; float v = strtof(p, &e);
        if (e == p) { fprintf(stderr, "bad number in skeleton %s\n", sk); exit(1); }
        p = e; return v;
    };
    while (*p) {
        char c = *p++;
        if (c == ' ' || c == ',') continue;
        if (c == '|') flush();
        else if (c == 'M') { flush(); float x = num(), y = num(); cur.p.push_back({ x, y }); cur.arc.push_back(0); }
        else if (c == 'L') { float x = num(), y = num(); cur.p.push_back({ x, y }); cur.arc.push_back(0); }
        else if (c == 'D') { flush(); Path d; d.p.push_back({ num(), 0 }); d.arc.push_back(0); d.dot = d.idot = true; out.push_back(d); }
        else if (c == 'A') {
            float cx = num(), cy = num(), rx = num(), ry = num(), a0 = num(), a1 = num();
            float top = cy + ry, bot = cy - ry, ot = 0, ob = 0;
            bool gt = std::fabs(top - 700) < 8 || std::fabs(top - 750) < 8 || (lower && std::fabs(top - 500) < 8);
            bool gb = std::fabs(bot) < 8 || std::fabs(bot + 200) < 8;
            if (gt && !isAngle(a0, 90) && !isAngle(a1, 90)) ot = OS;
            if (gb && !isAngle(a0, 270) && !isAngle(a1, 270)) ob = OS;
            float step = (st.sq > 0 || st.oct > 0) ? 1.f : 3.f;
            int n = std::max(2, (int)std::ceil(std::fabs(a1 - a0) / step));
            std::vector<V2> q;
            for (int i = 0; i <= n; i++) {
                float a = (a0 + (a1 - a0) * i / n) * PI / 180.f, cs = std::cos(a), sn = std::sin(a), rr = radial(cs, sn, st);
                q.push_back({ cx + rx * rr * cs, cy + (sn > 0 ? ry + ot : ry + ob) * rr * sn });
            }
            q = simplifyOpen(q, 0.25f);
            for (V2 v : q) { if (!cur.p.empty() && vlen(cur.p.back() - v) < 0.6f) { cur.arc.back() = 1; continue; } cur.p.push_back(v); cur.arc.push_back(1); }
        } else { fprintf(stderr, "bad skeleton token '%c' in %s\n", c, sk); exit(1); }
    }
    flush();
    for (Path& q : out) {
        if (!q.dot && q.p.size() == 2 && vlen(q.p[0] - q.p[1]) < 3) { q.p.resize(1); q.arc.resize(1); }
        if (q.p.size() == 1) q.dot = true;
        else q.closed = vlen(q.p.front() - q.p.back()) < 1.5f;
        q.rad.assign(q.p.size(), 1.f);
    }
}
static void resample(Path& p, float step) {
    if (p.p.size() < 2) return;
    Path o = p; o.p.clear(); o.rad.clear(); o.arc.clear();
    for (size_t i = 0; i + 1 < p.p.size(); i++) {
        int k = std::max(1, (int)std::ceil(vlen(p.p[i + 1] - p.p[i]) / step));
        for (int m = 0; m < k; m++) {
            float t = (float)m / k;
            o.p.push_back(p.p[i] + (p.p[i + 1] - p.p[i]) * t);
            o.rad.push_back(p.rad[i] + (p.rad[i + 1] - p.rad[i]) * t);
            o.arc.push_back(p.arc[i] && (m == 0 || p.arc[i + 1]));
        }
    }
    o.p.push_back(p.p.back()); o.rad.push_back(p.rad.back()); o.arc.push_back(p.arc.back());
    p = o;
}

// ------------------------------------------------------------------ the five cuts
static const char* VARN[5] = { "Regular", "Bold", "Light", "Condensed", "Loose" };
struct Ctx {
    Style s; int v; float r, X, track, heavy; uint32_t seed; int pixSub;
    float ca, sa, ex, ey;
};
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

static Ctx makeCtx(const Style& base, int v) {
    Ctx c; c.s = base; c.v = v; c.r = base.w; c.X = base.wid; c.track = 0; c.seed = strHash(base.name); c.pixSub = 0;
    Style& s = c.s;
    float r0 = base.w;
    if (v == 1) { c.r = std::max(r0 + 11, std::min(r0 * 1.5f, r0 + 26)); c.X *= 1 + (c.r - r0) / 420.f; }
    if (v == 2) { c.r = std::max(8.f, r0 * 0.5f); c.X *= 0.97f; }
    if (v == 3) { c.r = r0 * 0.84f; c.X *= 0.7f; if (s.oct == 0) s.sq = std::max(s.sq, 0.38f); }   // condensed rounds get straight sides
    if (v == 4) { c.X *= 1.04f; c.track = 130; }
    c.heavy = clampf((c.r - 35) / 50.f, 0, 1.2f);
    c.X *= 1 + std::max(0.f, r0 - 42) / 460.f;
    // Horizontals may not grow past what the counters of a and e can take.
    float lim = s.caps == 2 ? 78.f : 0.112f * s.xh;
    if (!s.pen) s.nay = std::min(s.nay, lim / c.r);
    if (s.nax == 1 && !s.pen && s.nay < 0.55f) s.nang = 13 * PI / 180;     // contrast faces: thick downstrokes, thin upstrokes
    c.ca = std::cos(s.nang); c.sa = std::sin(s.nang);
    c.ex = std::sqrt(s.nax * c.ca * s.nax * c.ca + s.nay * c.sa * s.nay * c.sa);
    c.ey = std::sqrt(s.nax * c.sa * s.nax * c.sa + s.nay * c.ca * s.nay * c.ca);
    return c;
}

static const GDef* findDef(int cp) { for (const GDef& d : g_defs) if (d.cp == cp) return &d; return nullptr; }
static bool inStr(int c, const char* s) { return c > 0 && c < 128 && strchr(s, c); }

// Crowded letters are drawn a little lighter and wider as the weight goes up.
static float weightFactor(const Ctx& c, int cp) {
    if (inStr(cp, "MWmw")) return 1 - 0.12f * c.heavy;
    if (inStr(cp, "&@%#$") || cp == 0xA9 || cp == 0xAE || cp == 0xA7 || cp == 0xB6 || cp == 0x2030 || cp == 0x2122 || cp == 0x20AC || cp == 0xA3 || cp == 0xA5 || cp == 0xA4 || cp == 0xDF || cp == 0xE6 || cp == 0xC6 || cp == 0x152 || cp == 0x153) return 1 - 0.3f * c.heavy;
    if (cp == 0xAA || cp == 0xBA || cp == 0xB2 || cp == 0xB3 || cp == 0xB9 || (cp >= 0xBC && cp <= 0xBE)) return 1 - 0.45f * c.heavy;
    return 1;
}
static float widthFactor(const Ctx& c, int cp) {
    if (cp == 'T' && c.s.serif && c.X < 0.95f) return 1.18f;
    if (inStr(cp, "MWmw")) return 1 + 0.24f * c.heavy;
    if (cp == 0xE6 || cp == 0x153 || cp == 0xC6 || cp == 0x152 || inStr(cp, "&@%")) return 1 + 0.12f * c.heavy;
    return 1;
}

static const char* altLookup(const Style& s, int cp) {
    const AltSet* a = s.alt == AB_BLACK ? &ALT_BLACK : s.alt == AB_RUNE ? &ALT_RUNE : s.alt == AB_TECH ? &ALT_TECH : s.alt == AB_SHIP ? &ALT_SHIP :
        s.alt == AB_SCRIPT ? &ALT_SCRIPT : s.alt == AB_DECO ? &ALT_DECO : s.alt == AB_UNI ? &ALT_UNI : s.alt == AB_FLOW ? &ALT_FLOW : nullptr;
    if (!a) return nullptr;
    auto it = a->find(cp);
    return it == a->end() ? nullptr : it->second;
}
// Script lowercase: these letters touch their neighbours, so their spacing comes from the strokes and they are not kerned.
static bool joined(const Style& s, int cp) {
    if (s.alt != AB_SCRIPT) return false;
    const GDef* d = findDef(cp);
    return altLookup(s, d && d->kind == K_ACC ? d->base : cp) != nullptr;
}
static float pw(float y, const float* G, const float* T) {
    int k = y <= G[1] ? 0 : (y <= G[2] ? 1 : 2);
    return T[k] + (T[k + 1] - T[k]) * (y - G[k]) / (G[k + 1] - G[k]);
}
static void bbox(const std::vector<Path>& P, float& x0, float& x1) {
    x0 = 1e9f; x1 = -1e9f;
    for (const Path& p : P) for (V2 q : p.p) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); }
}
static void place(std::vector<Path>& P, float sx, float sy, float dx, float dy) {
    for (Path& p : P) { for (V2& q : p.p) q = { q.x * sx + dx, q.y * sy + dy }; p.free = true; }
}

// Collects the strokes of a glyph in final units. cls: 'U' cap height, 'L' lowercase, 'S' small capital.
static void strokes(const Ctx& c, int cp, float r, std::vector<Path>& out, char& cls, int& letter) {
    const Style& s = c.s;
    const GDef* d = findDef(cp);
    float rv = r * c.ey;
    if (d && d->kind == K_COPY) { strokes(c, d->base, r, out, cls, letter); return; }
    if (d && d->kind == K_ACC) {
        cls = 'L'; letter = 0;
        if (d->base) strokes(c, d->base, r, out, cls, letter);
        float x0 = 0, x1 = 0;
        if (d->base) bbox(out, x0, x1);
        float cx = (x0 + x1) / 2, top = cls == 'U' ? 700.f : s.xh, m = 1 - 0.3f * c.heavy, sc = cls == 'U' ? 0.85f : 1.f;
        if (d->base == 'j' || d->base == 0x131) cx = x0;
        std::vector<Path> A; samplePaths(ACC[d->acc], s, false, A);
        for (Path& p : A) {
            for (V2& q : p.p) {
                float ax = q.x * std::min(1.15f, c.X) * sc;
                if (d->acc == A_DIER) {                                  // the two dots never touch
                    float need = std::max(r * c.ex * 0.55f + rv * 0.55f, 14.f) * m + 16;
                    ax = (ax < 0 ? -1 : 1) * std::max(std::fabs(ax), need);
                }
                q.x = cx + ax;
                if (d->acc == A_CEDIL) q.y = rv + q.y; else q.y = top + 34 + rv * m + q.y * sc;
            }
            for (float& v : p.rad) v = m;
            p.free = true;
            out.push_back(p);
        }
        return;
    }
    if (d && d->kind == K_SUP) {
        strokes(c, d->base, r, out, cls, letter);
        bool low = d->base >= 'a';
        float sy = low ? 0.62f : 0.56f, dy = low ? 700 - s.xh * sy : 308;
        if (s.caps) { sy = 0.56f; dy = 308; }
        place(out, 0.62f, sy, 0, dy);
        if (d->acc) { float x0, x1; bbox(out, x0, x1); Path u; u.p = { {x0, dy - 70}, {x1, dy - 70} }; u.rad = { 1, 1 }; u.arc = { 0, 0 }; u.free = true; out.push_back(u); }
        cls = 'U'; letter = 0; return;
    }
    if (d && d->kind == K_FRAC) {
        std::vector<Path> a, b; char k; int l; float x0, x1;
        strokes(c, d->base, r, a, k, l); strokes(c, d->acc, r, b, k, l);
        place(a, 0.58f, 0.52f, 0, 336); bbox(a, x0, x1);
        float gap = 70 + 2.2f * r * c.ex;
        Path sl; sl.p = { {x1 + gap - 110, 0}, {x1 + gap + 110, 700} }; sl.rad = { 1, 1 }; sl.arc = { 0, 0 }; sl.free = true;
        place(b, 0.58f, 0.52f, x1 + 2 * gap, 0);
        out = a; out.push_back(sl); for (Path& p : b) out.push_back(p);
        cls = 'U'; letter = 0; return;
    }
    int cc = cp;
    bool az = cp >= 'a' && cp <= 'z', up = false;
    if (s.caps) {
        if (az) { cc = cp - 32; up = true; }
        else if (cp == 0xE6) { cc = 0xC6; up = true; } else if (cp == 0xF8) { cc = 0xD8; up = true; } else if (cp == 0xF0) { cc = 0xD0; up = true; }
        else if (cp == 0xFE) { cc = 0xDE; up = true; } else if (cp == 0x153) { cc = 0x152; up = true; } else if (cp == 0x131) { cc = 'I'; up = true; }
        else if (cp == 0xDF) {
            strokes(c, 's', r, out, cls, letter);
            std::vector<Path> b = out; float x0, x1; bbox(out, x0, x1);
            for (Path& p : b) { for (V2& q : p.p) q.x += x1 - x0 + 2 * r * c.ex + 60; out.push_back(p); }
            return;
        }
        d = findDef(cc);
    }
    const char* sk = altLookup(s, cc);
    bool alt = sk != nullptr;
    if (!sk) {
        if (cc == 'a' && (s.fx & SA)) sk = SK_A_SINGLE;
        else if (cc == '0' && (s.fx & Z0)) sk = SK_ZERO_SLASH;
        else if (d && d->sk) sk = d->sk;
        else sk = SK[cc - 32];
    }
    letter = cc;
    bool lc = (cc >= 'a' && cc <= 'z') || (d && d->cls == 'L');
    cls = lc ? 'L' : (up && s.caps == 1 ? 'S' : 'U');
    samplePaths(sk, s, lc, out);
    float wf = widthFactor(c, cc) * c.X, xh = s.xh;
    float G[4] = { -200, 0, cls == 'U' ? 700.f : xh, 750 };
    float T[4] = { -200 + rv, rv, G[2] - rv, 750 - rv };
    bool waist = !alt && !lc && s.waist != 0.5f && inStr(cc, "ABEFHKPRSY");
    float rDot = std::max(r * c.ex * 0.55f + rv * 0.55f, 14.f), zone = G[2];
    for (Path& p : out) {
        if (s.pinch != 0) resample(p, 40);
        for (V2& q : p.p) {
            if (p.idot) { q.y = xh + std::max(30.f, rDot * 0.65f) + rDot; q.x *= wf; continue; }
            if (waist) { float w = s.waist * 700; q.y = q.y <= 360 ? q.y * w / 360 : w + (q.y - 360) * (700 - w) / 340; }
            if (cls == 'S') { q.y *= xh / 700; q.x *= 0.86f; }
            else if (lc && q.y > 0) q.y = q.y <= 500 ? q.y * xh / 500 : xh + (q.y - 500) * (750 - xh) / 250;
            q.x *= wf;
            q.y = pw(q.y, G, T) + (p.dot ? rDot - rv : 0);
        }
    }
    if (s.trap != 0 || s.pinch != 0) {
        float x0, x1; bbox(out, x0, x1); float cx = (x0 + x1) / 2;
        for (Path& p : out) for (V2& q : p.p) {
            float t = clampf(q.y / zone, -0.3f, 1.3f) * 2 - 1;
            q.x = cx + (q.x - cx) * (1 + s.trap * t) * (1 - s.pinch * std::max(0.f, 1 - t * t));
        }
    }
}

// ------------------------------------------------------------------ stroke elements
struct El {
    int t = 0;                                      // 0 stroke, 1 mitre corner, 2 convex polygon
    V2 a{}, b{}; float ra = 0, rb = 0;
    bool plain = false, arc = false, fA = false, fB = false;   // plain: ignore the pen shape (dots, drips)
    V2 dA{}, dB{};                                  // outward normals of the flat ends
    float xLo = -1e9f, xHi = 1e9f, yLo = -1e9f, yHi = 1e9f, lim = 0, cut = 1e9f;
    std::vector<V2> poly;
};

struct Grid { int NX = 0, NY = 0; float x0 = 0, y0 = 0, h = 4; std::vector<float> F; float& at(int i, int j) { return F[(size_t)j * NX + i]; } };

static void drawEls(const Ctx& c, const std::vector<El>& E, Grid& g, float sgap) {
    float iax = 1 / c.s.nax, iay = 1 / c.s.nay;
    auto tf = [&](V2 v) -> V2 { return { (v.x * c.ca + v.y * c.sa) * iax, (-v.x * c.sa + v.y * c.ca) * iay }; };
    for (const El& e : E) {
        float bx0, bx1, by0, by1, rr = std::max(e.ra, e.rb);
        if (e.t == 2) {
            bx0 = by0 = 1e9f; bx1 = by1 = -1e9f;
            for (V2 q : e.poly) { bx0 = std::min(bx0, q.x); bx1 = std::max(bx1, q.x); by0 = std::min(by0, q.y); by1 = std::max(by1, q.y); }
        } else {
            float k = e.t == 1 ? std::max(1.f, e.lim) : 1.f;
            bx0 = std::min(e.a.x, e.b.x) - rr * k; bx1 = std::max(e.a.x, e.b.x) + rr * k;
            by0 = std::min(e.a.y, e.b.y) - rr * k; by1 = std::max(e.a.y, e.b.y) + rr * k;
        }
        by0 = std::max(by0, e.yLo); by1 = std::min(by1, e.yHi);
        const float m = 2 * g.h;
        int i0 = std::max(0, (int)std::floor((bx0 - m - g.x0) / g.h)), i1 = std::min(g.NX - 1, (int)std::ceil((bx1 + m - g.x0) / g.h));
        int j0 = std::max(0, (int)std::floor((by0 - m - g.y0) / g.h)), j1 = std::min(g.NY - 1, (int)std::ceil((by1 + m - g.y0) / g.h));
        V2 ab = e.plain ? e.b - e.a : tf(e.b - e.a), cen{ 0, 0 }, u1{}, u2{}, bis{};
        float L2 = dot(ab, ab);
        if (e.t == 1) { u1 = unit(tf(e.dA)); u2 = unit(tf(e.dB)); bis = unit(u1 - u2); }
        if (e.t == 2) { for (V2 q : e.poly) cen = cen + q; cen = cen * (1.f / e.poly.size()); }
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
            V2 p{ g.x0 + i * g.h, g.y0 + j * g.h };
            float v;
            if (e.t == 0) {
                V2 q = e.plain ? p - e.a : tf(p - e.a);
                float t = L2 > 0 ? clampf(dot(q, ab) / L2, 0, 1) : 0;
                v = e.ra + (e.rb - e.ra) * t - vlen(q - ab * t);
                if (e.fA) v = std::min(v, -dot(p - e.a, e.dA));
                if (e.fB) v = std::min(v, -dot(p - e.b, e.dB));
                if (e.cut < 1e8f) v = std::min(v, std::fabs(p.x - e.cut) - sgap);
            } else if (e.t == 1) {
                V2 q = tf(p - e.a);
                v = std::min({ e.ra - std::fabs(cross(q, u1)), e.ra - std::fabs(cross(q, u2)), dot(q, u1) + 2 * g.h, 2 * g.h - dot(q, u2), e.ra * e.lim - dot(q, bis) });
            } else {
                v = 1e9f; size_t n = e.poly.size();
                for (size_t k = 0; k < n; k++) {
                    V2 A = e.poly[k], d = unit(e.poly[(k + 1) % n] - A), nn{ -d.y, d.x };
                    if (dot(cen - A, nn) < 0) nn = nn * -1.f;
                    v = std::min(v, dot(p - A, nn));
                }
            }
            v = std::min({ v, p.x - e.xLo, e.xHi - p.x, p.y - e.yLo, e.yHi - p.y });
            float& f = g.at(i, j);
            if (v > f) f = v;
        }
    }
}

struct Made { TTGlyph g; Prof pf; };

// Side bearings by shape: the more open space a side already has inside its own box, the less it gets outside.
static void setSpacing(const Ctx& c, Prof& pf, char cls, float& shift, int& adv) {
    float zt = cls == 'U' ? 700.f : c.s.xh;
    int b0 = Prof::band(0), b1 = Prof::band(zt - 1), ink = 0, m0 = 999, m1 = -1;
    for (int b = 0; b < Prof::N; b++) if (pf.has(b)) { m0 = std::min(m0, b); m1 = std::max(m1, b); if (b >= b0 && b <= b1) ink++; }
    if (ink * 2 < b1 - b0 + 1) { b0 = m0; b1 = m1; }
    float mn = 1e9f, mx = -1e9f;
    for (int b = b0; b <= b1; b++) if (pf.has(b)) { mn = std::min(mn, pf.L[b]); mx = std::max(mx, pf.R[b]); }
    float D = 0.22f * zt, dl = 0, dr = 0;
    for (int b = b0; b <= b1; b++) { dl += pf.has(b) ? std::min(D, pf.L[b] - mn) : D; dr += pf.has(b) ? std::min(D, mx - pf.R[b]) : D; }
    int n = b1 - b0 + 1;
    float sb = (34 + 0.3f * std::min(c.r, 90.f)) * std::sqrt(c.X) * (cls == 'U' ? 1.08f : 1.f);
    if (c.s.serif) sb *= 0.72f;
    if (c.r < 30) sb += (30 - c.r) * 0.7f;
    float sl = std::max(4.f, sb - 0.42f * dl / n), sr = std::max(4.f, sb - 0.42f * dr / n);
    shift = sl - mn;
    adv = (int)std::lround(mx - mn + sl + sr + c.track);
    for (int b = 0; b < Prof::N; b++) if (pf.has(b)) { pf.L[b] += shift; pf.R[b] += shift; }
}

static Made vectorGlyph(const Ctx& c, int cp) {
    Made M; const Style& s = c.s;
    std::vector<Path> P; char cls = 'U'; int ch = 0;
    int wcp = s.caps && cp >= 'a' && cp <= 'z' ? cp - 32 : (s.caps && cp == 0xDF ? 'S' : cp);
    float r = c.r * weightFactor(c, wcp), rv = r * c.ey, rh = r * c.ex;
    strokes(c, cp, r, P, cls, ch);
    uint32_t seed = c.seed, gs = seed ^ (uint32_t)(cp * 2654435761u);
    const bool flat = !s.round;
    float zt = cls == 'U' ? 700.f : s.xh;
    const float guides[4] = { -200, 0, zt, 750 };
    int NP = (int)P.size();
    const bool join = joined(s, cp); float joinAdv = 0;
    if (join) {
        for (const Path& p : P) if (!p.dot && !p.free) for (V2 q : p.p) joinAdv = std::max(joinAdv, q.x);
        if (c.track > 0) for (Path& p : P) if (!p.dot && !p.free && std::fabs(p.p.back().x - joinAdv) < 0.5f) {      // the loose cut stretches the joins
            p.p.push_back({ joinAdv + c.track * 0.6f, p.p.back().y + 4 }); p.rad.push_back(p.rad.back()); p.arc.push_back(0); joinAdv += c.track * 0.6f; break;
        }
    }

    // A stroke end is free when it does not land on another stroke.
    auto ends = [&](int k, bool start) -> bool {
        V2 q = start ? P[k].p.front() : P[k].p.back(); float best = 1e9f;
        for (int m = 0; m < NP; m++) {
            const Path& o = P[m]; int n = (int)o.p.size();
            for (int i = 0; i + 1 < n; i++) {
                if (m == k && (start ? i < 2 : i > n - 4)) continue;
                best = std::min(best, segDist(q, o.p[i], o.p[i + 1]));
            }
        }
        return best > r * 0.45f + 8;
    };
    for (int k = 0; k < NP; k++) if (!P[k].dot && !P[k].closed) { P[k].fS = ends(k, true); P[k].fE = ends(k, false); }

    // Stroke modulation: brush taper, chiselled flare, and thinning where an arch leaves a stem.
    for (Path& p : P) {
        if (p.dot || p.closed) continue;
        bool jS = !p.fS && p.arc.front(), jE = !p.fE && p.arc.back(), any = (s.fx & (TA | FL)) || jS || jE;
        if (!any) continue;
        resample(p, (s.fx & (TA | FL)) ? 24.f : 36.f);
        int n = (int)p.p.size(); std::vector<float> cum(n, 0.f);
        for (int i = 1; i < n; i++) cum[i] = cum[i - 1] + vlen(p.p[i] - p.p[i - 1]);
        float tot = cum[n - 1];
        for (int i = 0; i < n; i++) {
            float dS = cum[i], dE = tot - cum[i], fr = std::min(p.fS ? dS : 1e9f, p.fE ? dE : 1e9f);
            if ((s.fx & TA) && tot > 60) p.rad[i] *= 0.34f + 0.74f * smooth(fr / std::min(tot * 0.5f, 260.f));
            if (s.fx & FL) p.rad[i] *= 0.86f + 0.5f * (1 - smooth(fr / std::min(tot * 0.45f, 210.f)));
            float jd = std::min(jS ? dS : 1e9f, jE ? dE : 1e9f);
            if (jd < 1e8f && !s.pen) p.rad[i] *= 1 - (0.12f + 0.24f * std::min(1.f, c.heavy)) * (1 - smooth(jd / (60 + 1.6f * r)));
        }
    }

    std::vector<El> E;
    auto poly = [&](std::vector<V2> v) { El e; e.t = 2; e.poly = v; E.push_back(e); };
    float cx, x0, x1; bbox(P, x0, x1); cx = (x0 + x1) / 2;
    float sgap = 9 + r * 0.17f;
    float ext = (30 + 0.36f * r) * std::sqrt(c.X);
    if (cls != 'U') ext = std::min(ext, 0.47f * (ch == 'm' ? 320 : 420) * c.X * widthFactor(c, ch) - rh);
    if (ch == 'M' || ch == 'W' || ch == 'N') ext = std::min(ext, 90.f);
    float narrow = ch == 'T' ? clampf((x1 - x0) / 2 / (rh * 2.6f + 40), 0.3f, 1) : 1;      // keep room under the arms of a narrow T
    if (narrow < 1) ext *= 0.45f * narrow;                                                 // and a small foot, so it never reads as an I

    for (Path& p : P) {
        int n = (int)p.p.size();
        if (p.dot) {
            float rd = std::max(r * c.ex * 0.55f + rv * 0.55f, 14.f) * p.rad[0];
            V2 q = p.p[0];
            if (flat && !(s.fx & TA) && (s.sq >= 0.4f || s.oct > 0 || (s.nay > 0.5f && s.alt == AB_PLAIN && s.nax == 1))) poly({ {q.x - rd, q.y - rd}, {q.x + rd, q.y - rd}, {q.x + rd, q.y + rd}, {q.x - rd, q.y + rd} });
            else { El e; e.a = e.b = q; e.ra = e.rb = rd; e.plain = true; E.push_back(e); }
            continue;
        }
        if (s.fx & BB) {                                          // evenly spaced beads instead of a stroke
            float len = 0, rb = std::max(9.f, std::min(rv, rh)), at = 0; for (int i = 0; i + 1 < n; i++) len += vlen(p.p[i + 1] - p.p[i]);
            int k = std::max(1, (int)std::lround(len / (2.12f * rb))), j = 0;
            for (int m = 0; m <= k - (p.closed ? 1 : 0); m++) {
                float t = len * m / k; while (j + 2 < n && at + vlen(p.p[j + 1] - p.p[j]) < t) { at += vlen(p.p[j + 1] - p.p[j]); j++; }
                V2 dv = p.p[j + 1] - p.p[j]; float sl = vlen(dv); V2 q = p.p[j] + dv * (sl > 0 ? std::min(1.f, (t - at) / sl) : 0);
                bool hit = false; for (const El& o : E) if (o.plain && vlen(o.a - q) < 1.25f * rb) hit = true;       // no double beads where strokes meet
                if (hit) continue;
                El e; e.plain = true; e.a = e.b = q; e.ra = e.rb = rb * 0.95f; E.push_back(e);
            }
            continue;
        }
        if (s.fx & TH) {                                          // thorns on alternating sides
            float run = 60, side = (cp & 1) ? 1.f : -1.f;
            for (int i = 0; i + 1 < n; i++) {
                V2 dv = p.p[i + 1] - p.p[i]; float sl = vlen(dv); V2 d = unit(dv), nn{ -d.y, d.x };
                for (; run < sl; run += 125 + r * 0.8f, side = -side) {
                    V2 q = p.p[i] + d * run; float w = std::sqrt(nn.x * nn.x * rh * rh + nn.y * nn.y * rv * rv), b = 12 + r * 0.3f;
                    poly({ q - d * b + nn * (side * w * 0.6f), q + d * b + nn * (side * w * 0.6f), q + d * (b * 1.5f) + nn * (side * (w + 20 + r * 0.45f)) });
                }
                run -= sl;
            }
        }
        size_t first = E.size();
        for (int i = 0; i + 1 < n; i++) {
            El e; e.a = p.p[i]; e.b = p.p[i + 1]; e.ra = r * p.rad[i]; e.rb = r * p.rad[i + 1]; e.arc = p.arc[i] && p.arc[i + 1];
            if (s.fx & ST) {
                float dx = std::fabs(e.b.x - e.a.x), dy = std::fabs(e.b.y - e.a.y);
                if (s.alt == AB_RUNE) { if (dx > 0.3f * (dx + dy)) e.cut = cx; }
                else if (dx > dy) {
                    if (e.arc || inStr(ch, "HAGe4")) e.cut = cx;
                    else if (inStr(ch, "BDEFLPR")) e.cut = x0 + rh + sgap + 5;
                }
            }
            E.push_back(e);
        }
        if (s.fx & TU) for (int i = 0; i + 1 < n; i++) {
            V2 d = p.p[i + 1] - p.p[i];
            if (std::fabs(d.x) > 8 || std::fabs(d.y) < 0.55f * zt || p.free) continue;
            float ym = (p.p[i].y + p.p[i + 1].y) / 2, w = rh + 0.4f * r + 16, hh = 0.75f * r + 22, x = p.p[i].x;
            poly({ {x - w, ym}, {x, ym - hh}, {x + w, ym}, {x, ym + hh} });
        }
        // corners are mitred, and squared off at the guide lines
        if (flat) for (int i = p.closed ? 0 : 1; i < n - 1; i++) {
            V2 pv = i == 0 ? p.p[n - 2] : p.p[i - 1], V = p.p[i], d1 = unit(V - pv), d2 = unit(p.p[i + 1] - V);
            if (dot(d1, d2) > 0.93f) continue;
            El e; e.t = 1; e.a = e.b = V; e.ra = e.rb = r * p.rad[i]; e.dA = d1; e.dB = d2; e.lim = 1.5f;
            float by = d1.y - d2.y;
            if (!p.free) for (float gy : guides) {
                if (by > 0.05f && gy > 0 && std::fabs(V.y - (gy - rv)) < 4) { e.yHi = gy; e.lim = 7; }
                if (by < -0.05f && gy <= 0 && std::fabs(V.y - (gy + rv)) < 4) { e.yLo = gy; e.lim = 7; }
            }
            if (std::fabs(d1.y) < 0.02f && std::fabs(d2.y) > 0.05f) { if (d1.x > 0) e.xHi = V.x + rh; else e.xLo = V.x - rh; }
            if (std::fabs(d2.y) < 0.02f && std::fabs(d1.y) > 0.05f) { if (d2.x < 0) e.xHi = V.x + rh; else e.xLo = V.x - rh; }
            if (e.lim > 2 && (s.fx & SP)) { e.yHi = 1e9f; e.yLo = -1e9f; e.lim = 2.4f; }
            E.push_back(e);
        }
        if (p.closed) continue;
        for (int end = 0; end < 2; end++) {
            bool st = end == 0;
            if (!(st ? p.fS : p.fE)) continue;
            V2 q = st ? p.p.front() : p.p.back(), d{ 0, 1 };
            for (int m = 1; m < n; m++) { V2 o = st ? p.p[m] : p.p[n - 1 - m]; d = unit(q - o); if (vlen(q - o) > 12) break; }
            float re = r * (st ? p.rad.front() : p.rad.back());
            if ((s.fx & BT) && !p.free) {
                float R = 14 + rh * 1.35f, up = q.y > zt - rv - 5 ? zt - R - q.y : q.y < rv + 5 && q.y > -5 ? R - q.y : 0;
                El e; e.plain = true; e.a = e.b = { q.x, q.y + (up != 0 && std::fabs(d.y) > 0.45f ? up : 0) }; e.ra = e.rb = R; E.push_back(e);
            }
            if (s.fx & SP) { El e; e.a = q; e.b = q + d * (34 + re * 1.7f); e.ra = re; e.rb = re * 0.05f; E.push_back(e); continue; }
            float guide = 1e9f, sg = d.y > 0 ? 1.f : -1.f;
            if (!p.free && std::fabs(d.y) > 0.45f) for (float gy : guides) if ((gy > 0) == (sg > 0) && std::fabs(q.y - (gy - sg * rv)) < 5) guide = gy;
            El& e = E[st ? first : first + n - 2];
            if (flat && guide < 1e8f) {
                V2 nq = q + d * ((rv + 1.4f * re) / std::fabs(d.y));
                if (st) e.a = nq; else e.b = nq;
                if (sg > 0) e.yHi = std::min(e.yHi, guide); else e.yLo = std::max(e.yLo, guide);
            } else if (flat && !(s.fx & TA)) { if (st) { e.fA = true; e.dA = d; } else { e.fB = true; e.dB = d; } }
            if (!s.serif || s.pen) continue;
            if (guide < 1e8f) {
                float gx = q.x + d.x / d.y * (guide - q.y), xl = ext, xr = ext, th = std::max(9.f, s.serT * rv) * 2, in = -sg;
                bool vert = std::fabs(d.x) < 0.08f;
                if (cls == 'L' && vert && sg > 0 && s.serif != 1) xr = 0;       // bookish lowercase: one-sided top serifs
                if (cls == 'L' && vert && sg > 0 && s.serif == 1) xr *= inStr(ch, "ijl") ? 0.f : 0.35f;
                float rw = rh / std::max(0.5f, std::fabs(d.y));
                if (s.serif == 2) {
                    float H = 26 + rv * 0.5f + r * 0.7f, tip = 10;
                    poly({ {gx - rw - xl, guide}, {gx + rw + xr, guide}, {gx + rw + xr, guide + in * tip}, {gx + rw, guide + in * H}, {gx - rw, guide + in * H}, {gx - rw - xl, guide + in * tip} });
                } else {
                    if (s.round) { El b; b.a = { gx - xl, guide + in * th / 2 }; b.b = { gx + xr, guide + in * th / 2 }; b.ra = b.rb = th / 2; b.plain = true; E.push_back(b); }
                    else poly({ {gx - rw - xl, guide}, {gx + rw + xr, guide}, {gx + rw + xr, guide + in * th}, {gx - rw - xl, guide + in * th} });
                    if (s.serif == 3) for (int k = 0; k < 6; k++) {              // bracket: a quarter-round fillet built from trapezoids
                        float a0 = k / 6.f * PI / 2, a1 = (k + 1) / 6.f * PI / 2, B = 0.62f * ext;
                        float w0 = 1 - std::sin(a0), w1 = 1 - std::sin(a1), h0 = 1 - std::cos(a0), h1 = 1 - std::cos(a1);
                        float br = xr > 0 ? B : 0;
                        poly({ {gx - rw - B * w0, guide + in * (th - 6 + B * h0)}, {gx + rw + br * w0, guide + in * (th - 6 + B * h0)}, {gx + rw + br * w1, guide + in * (th - 2 + B * h1)}, {gx - rw - B * w1, guide + in * (th - 2 + B * h1)} });
                    }
                }
            } else if (!p.free && std::fabs(d.x) > 0.95f && !p.arc[st ? 0 : n - 1]) {      // beaks on the arms of E F L T Z
                for (float gy : guides) {
                    float so = gy > 0 ? 1.f : -1.f;
                    if (std::fabs(q.y - (gy - so * rv)) > 5) continue;
                    float dx = d.x > 0 ? 1.f : -1.f, Hh = 2 * rv + (34 + 0.55f * r) * narrow, tw = std::max(12.f, s.serT * rv * 1.2f * narrow);
                    poly({ {q.x, gy}, {q.x, gy - so * Hh}, {q.x - dx * tw, gy - so * Hh}, {q.x - dx * (tw + 0.6f * Hh), gy} });
                }
            }
        }
    }
    if (s.fx & DR) {
        std::vector<V2> cand;
        for (const Path& p : P) if (!p.dot) { Path q = p; resample(q, 30); for (V2 v : q.p) if (v.y < rv + 7 && v.y > 0) cand.push_back(v); }
        std::sort(cand.begin(), cand.end(), [](V2 a, V2 b) { return a.x < b.x; });
        float last = -1e9f;
        for (V2 q : cand) {
            if (q.x - last < 70 + r * 0.5f) continue;
            last = q.x;
            uint32_t hh = hsh((int)q.x, cp, seed);
            if ((hh & 255) < 105) continue;
            float L = 50 + ((hh >> 8) & 255) / 255.f * 150, w = std::max(7.f, std::min(r * 0.34f, 22.f));
            El e; e.plain = true; e.a = q; e.b = { q.x, q.y - L - rv }; e.ra = std::min(w * 1.7f, rh); e.rb = w * 0.6f; E.push_back(e);
            El b; b.plain = true; b.a = { q.x, q.y - L - rv }; b.b = { q.x, q.y - L - rv - 6 }; b.ra = w * 0.7f; b.rb = w * 1.05f; E.push_back(b);
        }
    }

    // render
    Grid g;
    float bx0 = 1e9f, bx1 = -1e9f, by0 = 1e9f, by1 = -1e9f;
    for (const El& e : E) {
        float k = (e.t == 1 ? std::max(1.f, std::min(e.lim, 3.5f)) : 1.f) * std::max(e.ra, e.rb);
        auto add = [&](V2 q, float m) { bx0 = std::min(bx0, q.x - m); bx1 = std::max(bx1, q.x + m); by0 = std::min(by0, std::max(q.y - m, e.yLo)); by1 = std::max(by1, std::min(q.y + m, e.yHi)); };
        if (e.t == 2) for (V2 q : e.poly) add(q, 0); else { add(e.a, k); add(e.b, k); }
    }
    float off = (s.fx & EX) ? 34 + r * 0.62f : (s.fx & SH) ? 24 + r * 0.3f : (s.fx & SO) ? 22 + r * 0.5f : 0;
    float mg = 24 + ((s.fx & RO) ? s.rough : 0) + ((s.fx & (GL | SPL)) ? 44 : 0) + ((s.fx & ZZ) ? 12 : 0);
    float tx = (bx0 + bx1) / 2, ty = 350, tw = 0, th = 0;            // tile half size
    if (s.tile) {
        tw = std::max(110.f, (bx1 - bx0) / 2 + 58); th = 440;
        float hi = ty + th, lo = ty - th; if (by1 > hi - 30) hi = by1 + 45; if (by0 < lo + 30) lo = by0 - 45;      // room for accents and tails
        ty = (hi + lo) / 2; th = (hi - lo) / 2;
        if (s.tile == 3) { th += 80; tw = std::max(430.f, tw + 70); }
        bx0 = tx - tw; bx1 = tx + tw; by0 = std::min(by0, ty - th); by1 = std::max(by1, ty + th);
    }
    g.x0 = std::floor((bx0 - mg) / g.h) * g.h; g.y0 = std::floor((by0 - mg - off) / g.h) * g.h;
    g.NX = (int)std::ceil((bx1 + mg + off - g.x0) / g.h) + 1; g.NY = (int)std::ceil((by1 + mg - g.y0) / g.h) + 1;
    g.F.assign((size_t)g.NX * g.NY, -1e4f);
    drawEls(c, E, g, sgap);

    // effects
    const int NX = g.NX, NY = g.NY; const float h = g.h;
    std::vector<float>& F = g.F;
    if (s.fx & (RO | DI)) for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
        float X = g.x0 + i * h, Y = g.y0 + j * h; float& f = g.at(i, j);
        if (f < -60) continue;
        if (s.fx & RO) f += std::min(s.rough, 5 + r * 0.3f) * (0.65f * vnoise(X / 38, Y / 38, gs) + 0.35f * vnoise(X / 13, Y / 13, gs + 3) - 0.5f) * 2;
        if (s.fx & DI) { float n = 0.55f * vnoise(X / 26, Y / 26, gs + 11) + 0.45f * vnoise(X / 11, Y / 11, gs + 12); f = std::min(f, (s.dist - 0.03f - n) * 260); }
    }
    if (s.fx & CL) {
        float gap = 6 + r * (s.slashes == 1 ? 0.13f : 0.1f), ang = s.slashes == 1 ? 0.42f : 1.12f;
        V2 d{ std::cos(ang), std::sin(ang) }; float sp = 62 + 0.35f * r, o0 = s.slashes == 1 ? 0 : (h01(cp, 5, seed) - 0.5f) * 60;
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            V2 p{ g.x0 + i * h - cx, g.y0 + j * h - zt * 0.52f }; float m = 1e9f, al = dot(p, d);
            for (int k = 0; k < s.slashes; k++) {
                float o = o0 + (k - (s.slashes - 1) / 2.f) * sp, len = s.slashes == 1 ? 2000.f : zt * (0.62f - 0.09f * std::fabs((float)k - 1));
                m = std::min(m, std::fabs(cross(d, p) - o) - gap * (1 - std::pow(std::min(1.f, std::fabs(al) / len), 3.f)));
            }
            float& f = g.at(i, j); f = std::min(f, m);
        }
    }
    auto each = [&](auto fn) { for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) { float& f = g.at(i, j); if (f > -40) f = fn(f, g.x0 + i * h, g.y0 + j * h); } };
    auto wave = [](float x, float per) { return std::fabs(x - per * std::round(x / per)); };                       // distance to the nearest multiple of per
    if (s.fx & ZZ) each([&](float f, float X, float Y) { return f + (wave(X + Y, 46) + wave(X - Y, 46) - 23) * 0.55f; });
    if (s.fx & SPL) {
        std::vector<float> o = F; int sh = (int)std::lround((14 + r * 0.24f) / h); float mid = zt * 0.5f;
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            float X = g.x0 + i * h, Y = g.y0 + j * h, cut = Y - mid - (X - cx) * 0.22f; int a = i - (cut > 0 ? sh : -sh);
            g.at(i, j) = std::min(a >= 0 && a < NX ? o[(size_t)j * NX + a] : -1e4f, std::fabs(cut) - 6 - r * 0.06f);
        }
    }
    if (s.fx & CR) each([&](float f, float X, float Y) {
        float x = X / 118, y = Y / 118, a = 9, b = 9; int ix = (int)std::floor(x), iy = (int)std::floor(y);
        for (int v = -1; v <= 1; v++) for (int u = -1; u <= 1; u++) { float dx = ix + u + h01(ix + u, iy + v, gs) - x, dy = iy + v + h01(ix + u, iy + v, gs + 5) - y, q = std::sqrt(dx * dx + dy * dy); if (q < a) { b = a; a = q; } else if (q < b) b = q; }
        return std::min(f, (b - a) * 60 - 3.5f - 5 * vnoise(X / 60, Y / 60, gs + 9)); });
    std::vector<float> solid;
    if (s.fx & (EX | SH | SO)) solid = F;
    float rin = std::min(r, rv + (r - rv) * 0.5f);
    if (s.fx & IN) { float w = std::max(7.f, rin * 0.2f); for (float& f : F) f = std::min(f, (rin - w) - f + 0 * w); }
    if (s.fx & VA) { float t1 = std::max(6.f, rin * 0.2f), t2 = t1 + std::max(7.f, rin * 0.2f); for (float& f : F) f = std::max(std::min(f, t1 - f), f - t2); }
    if (s.fx & OU) { float t = std::max(7.f, 11 + r * 0.27f + (c.v == 1 ? 5.f : 0.f)); for (float& f : F) f = std::min(f, t - f); }
    if (s.fx & LL) { float per = std::max(17.f, rin / 2.1f); each([&](float f, float, float) { return std::min(f, per * 0.29f - std::fabs(f - per * std::floor(f / per) - per * 0.29f)); }); }
    if (s.fx & HF) { float t = std::max(8.f, 10 + r * 0.16f); each([&](float f, float, float Y) { return std::max(std::min(f, t - f), std::min(f, zt * 0.5f - Y)); }); }
    if (s.fx & HA) { float t = std::max(6.f, 6 + r * 0.09f); each([&](float f, float X, float Y) { return std::max(std::min(f, t - f), std::min(f, 6.5f - wave(X - Y, 40) * 0.7f)); }); }
    if (s.fx & GS) each([&](float f, float, float Y) { float k = clampf(Y / zt, 0, 1); return std::min(f, wave(Y - 24, 48) - 2 - 15 * k); });
    if (s.fx & BR) each([&](float f, float X, float Y) { int row = (int)std::floor(Y / 70); return std::min({ f, wave(Y, 70) - 4.5f, wave(X - x0 + (row & 1) * 62, 124) - 4.5f }); });
    if (s.fx & HT) each([&](float f, float X, float Y) {
        float u = (X + Y) * 0.7071f, v = (X - Y) * 0.7071f, C = 34, R = C * (0.30f + 0.52f * clampf(Y / zt, 0, 1)), a = wave(u, C), b = wave(v, C);
        return std::min(f, R - std::sqrt(a * a + b * b)); });
    if (s.holes) for (const Path& p : P) {                      // shapes punched out of the straight stems
        if (p.dot) continue;
        for (size_t i = 0; i + 1 < p.p.size(); i++) {
            V2 a = p.p[i], b = p.p[i + 1]; float L = vlen(b - a); if (L < 150 || p.arc[i + 1] * p.arc[i]) continue;
            V2 q = (a + b) * 0.5f; float R = std::min(rv, rh) * (s.holes == 3 ? 0.42f : 0.62f);
            if (std::min(rv, rh) - R < 7) R = std::min(rv, rh) - 7;
            if (R < 7) continue;
            each([&](float f, float X, float Y) {
                float dx = (X - q.x) / R, dy = (Y - q.y) / R, m;
                if (std::fabs(dx) > 3 || std::fabs(dy) > 3) return f;
                if (s.holes == 1) m = std::fabs(dx) + std::fabs(dy) * 0.72f - 1;
                else if (s.holes == 2) { dy = dy * 1.05f + 0.12f; float k = dy - 0.75f * std::sqrt(std::fabs(dx)); m = std::sqrt(dx * dx + k * k) - 0.92f; }
                else m = std::sqrt(dx * dx + dy * dy) - 1;
                return std::min(f, m * R); });
        }
    }
    if (s.tile) for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
        float dx = std::fabs(g.x0 + i * h - tx), dy = std::fabs(g.y0 + j * h - ty), b;
        if (s.tile == 3) { float k = std::sqrt(dx * dx / (tw * tw) + dy * dy / (th * th)); b = (1 - k) * th; b = std::min(b, std::max(std::fabs(b - 48) - 7, -1e3f)); }
        else { float R = s.tile == 2 ? 95.f : 4.f, qx = std::max(dx - tw + R, 0.f), qy = std::max(dy - th + R, 0.f); b = R - std::sqrt(qx * qx + qy * qy); if (qx == 0 && qy == 0) b = std::min(tw - dx, th - dy); }
        float& f = g.at(i, j); f = std::min(b, -f);
    }
    if (s.fx & SO) {
        int steps = std::max(1, (int)std::lround(off / h));
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            float m = -1e4f; for (int k = 1; k <= steps; k++) { int a = i - k, b = j + k; if (a >= 0 && b < NY) m = std::max(m, solid[(size_t)b * NX + a]); }
            size_t id = (size_t)j * NX + i; F[id] = std::max(std::min(m, -solid[id] - 2), std::min(solid[id], 7 - solid[id]));      // the hairline keeps M and N readable
        }
    }
    if (s.fx & CK) {
        const float C = 52; float lim = zt * 0.5f;
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            float X = g.x0 + i * h - x0 + 2000 * C, Y = g.y0 + j * h; if (Y > lim + 20) continue;
            float yy = Y - lim + 2000 * C; int a = (int)std::floor(X / C), b = (int)std::floor(yy / C);
            float dx = X - a * C, dy = yy - b * C, m = std::min({ dx, C - dx, dy, C - dy });
            float sgn = ((a + b) & 1) ? m : -m; if (Y > lim) sgn = std::max(sgn, Y - lim);
            float& f = g.at(i, j); f = std::max(std::min(f, sgn), std::min(f, 11 - f));
        }
    }
    if (s.fx & (EX | SH)) {
        std::vector<float> top = F; int steps = (s.fx & EX) ? std::max(1, (int)std::lround(off / h)) : 1;
        float gap = (s.fx & OU) && !(s.fx & SH) ? 0.f : 8 + r * 0.1f;
        for (int j = 0; j < NY; j++) for (int i = 0; i < NX; i++) {
            float m = -1e4f;
            for (int k = 1; k <= steps; k++) { int o = (int)std::lround(off * k / steps / h), a = i - o, b = j + o; if (a >= 0 && b < NY) m = std::max(m, solid[(size_t)b * NX + a]); }
            size_t id = (size_t)j * NX + i;
            F[id] = std::max(top[id], std::min(m, -(solid[id] + gap) + (gap == 0 ? 4 : 0)));
        }
    }
    if (s.fx & SC) for (int j = 0; j < NY; j++) {
        float Y = g.y0 + j * h; if (Y >= s.scL) continue;
        float gp = std::min(s.scG, 4 + rv * 0.5f), dd = std::fabs(Y - s.scO - s.scP * std::round((Y - s.scO) / s.scP)) - gp / 2;
        for (int i = 0; i < NX; i++) { float& f = g.at(i, j); f = std::min(f, dd); }
    }
    if (s.fx & GL) {
        std::vector<float> o = F;
        for (int j = 0; j < NY; j++) {
            int band = (int)std::floor((g.y0 + j * h + 1000) / 58); float q = h01(band, 9, seed);
            int sh = q < 0.45f ? 0 : (int)std::lround((h01(band, 10, seed) - 0.5f) * 84 / h);
            for (int i = 0; i < NX; i++) { int a = i - sh; g.at(i, j) = a >= 0 && a < NX ? o[(size_t)j * NX + a] : -1e4f; }
        }
    }

    // profile, spacing, outline
    Prof& pf = M.pf;
    for (int j = 0; j < NY; j++) {
        int a = 0, b = NX - 1;
        while (a < NX && g.at(a, j) <= 0) a++;
        if (a == NX) continue;
        while (g.at(b, j) <= 0) b--;
        pf.add(g.y0 + j * h, g.x0 + a * h - h / 2, g.x0 + b * h + h / 2);
    }
    float shift = 0;
    if (join) M.g.adv = (int)std::lround(joinAdv);
    else if (s.tile) {                                          // tiles sit side by side with an even gap
        shift = 14 - (tx - tw); M.g.adv = (int)std::lround(2 * tw + 28 + c.track);
        for (int b = 0; b < Prof::N; b++) if (pf.has(b)) { pf.L[b] += shift; pf.R[b] += shift; }
    } else setSpacing(c, pf, cls, shift, M.g.adv);
    std::vector<std::vector<V2>> loops;
    march(F, NX, NY, g.x0, g.y0, h, loops);
    float ph = h01(cp, 1, seed) * 2 * PI, ang = (h01(cp, 2, seed) - 0.5f) * 0.2f, dy = (h01(cp, 3, seed) - 0.5f) * 80, cs = std::cos(ang), sn = std::sin(ang);
    if (!((cp >= '0' && cp <= '9') || (cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') || cp >= 0xC0)) { ang = dy = 0; cs = 1; sn = 0; }
    for (auto& L : loops) for (V2& q : L) {
        if (s.fx & WO) {
            float nx = vnoise(q.x / 105, q.y / 105, gs) - 0.5f, ny = vnoise(q.x / 105 + 31.7f, q.y / 105, gs + 7) - 0.5f;
            q.x += nx * 2 * s.wob; q.y += ny * 2 * s.wob;
        }
        if (s.fx & WA) q.y += 24 * std::sin(q.x * 2 * PI / 460 + ph);
        if (s.fx & BO) { V2 d{ q.x - cx, q.y - zt / 2 }; q = { cx + d.x * cs - d.y * sn, zt / 2 + d.x * sn + d.y * cs + dy }; }
        q.x += shift + (q.y - 250) * s.slant;
    }
    addOutline(loops, (s.fx & (RO | DI)) ? 2.2f : 1.1f, h, M.g);
    return M;
}

// ------------------------------------------------------------------ pixel glyphs
static bool bitmapFor(const Style& s, int cp, std::vector<std::string>& rows) {
    int cc = cp;
    if (s.caps) {
        if (cp >= 'a' && cp <= 'z') cc = cp - 32;
        else if (cp == 0x131) cc = 'I'; else if (cp == 0xE6) cc = 0xC6; else if (cp == 0xF8) cc = 0xD8; else if (cp == 0xF0) cc = 0xD0; else if (cp == 0xFE) cc = 0xDE; else if (cp == 0x153) cc = 0x152;
    }
    const char* t = nullptr;
    auto it = PIXELS.find(cc);
    if (it != PIXELS.end()) t = it->second; else for (const BM& b : BITS) if (b.cp == cc) t = b.rows;
    if (!t) return false;
    rows.assign(1, "");
    for (; *t; t++) if (*t == '/') rows.push_back(""); else rows.back() += *t;
    return true;
}
static Made pixelGlyph(const Ctx& c, int cp) {
    Made M; const Style& s = c.s;
    struct Cell { int x, y; }; std::vector<Cell> cells;      // y counts up from the baseline row
    const GDef* d = findDef(cp); std::vector<std::string> rows;
    if (d->kind == K_COPY) return pixelGlyph(c, d->base);
    int base = d->kind == K_ACC ? d->base : cp, w = 3, topRow = 4;
    if (d->kind != K_ACC || base) {
        if (!bitmapFor(s, base, rows)) { fprintf(stderr, "no bitmap for U+%04X\n", cp); exit(1); }
        w = 0; topRow = -9;
        for (int j = 0; j < (int)rows.size(); j++) for (int i = 0; i < (int)rows[j].size(); i++) if (rows[j][i] == '#') { cells.push_back({ i, 6 - j }); w = std::max(w, i + 1); topRow = std::max(topRow, 6 - j); }
    }
    if (d->kind == K_ACC) {
        std::string t = PIXACC[d->acc]; std::vector<std::string> a(1);
        for (char k : t) if (k == '/') a.push_back(""); else a.back() += k;
        int aw = 0; for (auto& q : a) aw = std::max(aw, (int)q.size());
        int ox = (int)std::floor((w - aw) / 2.f + 0.5f), oy = d->acc == A_CEDIL ? -1 : topRow + 1 + (int)a.size();
        for (int j = 0; j < (int)a.size(); j++) for (int i = 0; i < aw && i < (int)a[j].size(); i++) if (a[j][i] == '#') cells.push_back({ i + ox, oy - j });
    }
    const float h = 5; float cw = s.pcw, chh = s.pch;
    if (c.v == 3) cw = std::max(40.f, std::round(cw * 0.65f / 10) * 10);
    const float lean = s.pmode >= 5 ? s.slant * chh : 0;          // shapes slide by exact amounts, solid pixels by whole cells
    if (s.slant != 0 && lean == 0) for (Cell& q : cells) q.x +=(int)std::floor(q.y * s.slant * chh / cw + 0.5f);
    int mx = 99, Mx = -99, my = 99, My = -99;
    for (Cell& q : cells) { mx = std::min(mx, q.x); Mx = std::max(Mx, q.x); my = std::min(my, q.y); My = std::max(My, q.y); }
    for (Cell& q : cells) q.x -= mx;
    Mx -= mx;
    auto lit = [&](int x, int y) { for (Cell& q : cells) if (q.x == x && q.y == y) return true; return false; };
    float extra = s.pmode == 3 || s.pmode == 4 ? 0.4f : 0.f;       // heavy pixels run on to the right
    if (c.v == 1) extra += s.pmode == 0 ? 0.5f : 0.3f;
    float thin = c.v == 2 && (s.pmode == 0 || s.pmode == 3) ? (s.pmode == 0 ? 0.28f : 0.34f) : 0;
    if (thin > 0) extra = 0;
    extra = std::round(extra * cw / h) * h;
    Grid g; g.h = h; g.x0 = -30 + h / 2; g.y0 = my * chh - 30 + h / 2;
    g.NX = (int)std::ceil(((Mx + 1) * cw + (My - my) * lean + extra + 60) / h) + 1; g.NY = (int)std::ceil(((My - my + 1) * chh + 60) / h) + 1;
    g.F.assign((size_t)g.NX * g.NY, -1.f);
    auto box = [&](float ax, float ay, float bx, float by) {
        for (int j = std::max(0, (int)((ay - g.y0) / h)); j < g.NY; j++) { float Y = g.y0 + j * h; if (Y > by) break; if (Y < ay) continue;
            for (int i = std::max(0, (int)((ax - g.x0) / h)); i < g.NX; i++) { float X = g.x0 + i * h; if (X > bx) break; if (X >= ax) g.at(i, j) = 1; } }
    };
    if (s.pmode >= 5) {
        float k = c.v == 1 ? 1.16f : c.v == 2 ? 0.66f : 1.f, m = std::min(cw, chh);
        for (float& f : g.F) f = -0.2f * cw;
        for (Cell& q : cells) {
            V2 o{ (q.x + 0.5f) * cw + (q.y - my) * lean, (q.y + 0.5f) * chh };
            bool rt = lit(q.x + 1, q.y), up = lit(q.x, q.y + 1), ur = lit(q.x + 1, q.y + 1) && !rt && !up, ul = lit(q.x - 1, q.y + 1) && !lit(q.x - 1, q.y) && !up;
            for (int j = 0; j < g.NY; j++) for (int i = 0; i < g.NX; i++) {
                float X = g.x0 + i * h - o.x, Y = g.y0 + j * h - o.y, dx = std::fabs(X), dy = std::fabs(Y), v; if (dx > cw * 1.5f || dy > chh * 1.5f) continue;
                if (s.pmode == 5) v = (0.5f * std::min(1.f, 0.94f * k) - dx / cw - dy / chh) * m * 0.7f;
                else if (s.pmode == 6) v = std::min(0.115f * k * m - std::fabs(dx - dy) * 0.7071f, 0.46f * m - std::max(dx, dy));
                else if (s.pmode == 7) { float rr = std::sqrt(dx * dx + dy * dy); v = 0.095f * k * m - std::fabs(rr - 0.37f * m); }
                else {                                          // blobs: a disc per cell and thinner bridges to its neighbours
                    float R = 0.44f * m * std::min(1.12f, k), B = R * 0.62f; V2 p{ X, Y }; v = R - vlen(p);
                    if (rt) v = std::max(v, B - segDist(p, { 0, 0 }, { cw, 0 }));
                    if (up) v = std::max(v, B - segDist(p, { 0, 0 }, { lean, chh }));
                    if (ur) v = std::max(v, B - segDist(p, { 0, 0 }, { cw + lean, chh }));
                    if (ul) v = std::max(v, B - segDist(p, { 0, 0 }, { lean - cw, chh }));
                }
                g.at(i, j) = std::max(g.at(i, j), v);
            }
        }
    } else if (s.pmode == 1 || s.pmode == 2) {
        float k = c.v == 1 ? 0.49f : c.v == 2 ? 0.27f : 0.4f;
        for (float& f : g.F) f = -0.2f * cw;
        for (Cell& q : cells) {
            V2 m{ (q.x + 0.5f) * cw, (q.y + 0.5f) * chh };
            for (int j = 0; j < g.NY; j++) for (int i = 0; i < g.NX; i++) {
                float dx = std::fabs(g.x0 + i * h - m.x), dy = std::fabs(g.y0 + j * h - m.y); if (dx > cw || dy > chh) continue;
                float v = s.pmode == 1 ? k * std::min(cw, chh) - std::sqrt(dx * dx + dy * dy) : std::min(std::min(k + 0.04f, 0.47f) * cw - dx, std::min(k + 0.04f, 0.47f) * chh - dy);
                g.at(i, j) = std::max(g.at(i, j), v);
            }
        }
    } else if (thin > 0) {
        float tx = std::round(thin * cw / h) * h, ty = std::round(thin * chh / h) * h;
        for (Cell& q : cells) {
            float X = std::round((q.x + 0.5f) * cw / h) * h, Y = std::round((q.y + 0.5f) * chh / h) * h;
            box(X - tx, Y - ty, X + tx, Y + ty);
            if (lit(q.x + 1, q.y)) box(X - tx, Y - ty, X + cw + tx, Y + ty);
            if (lit(q.x, q.y + 1)) box(X - tx, Y - ty, X + tx, Y + chh + ty);
            for (int sx = -1; sx <= 1; sx += 2) if (lit(q.x + sx, q.y + 1) && !lit(q.x + sx, q.y) && !lit(q.x, q.y + 1)) {
                float xx = X + sx * cw / 2;                         // a small step joins diagonal neighbours
                box(std::min(X, xx) - tx, Y + chh / 2 - ty, std::max(X, xx) + tx, Y + chh / 2 + ty);
                box(std::min(X + sx * cw, xx) - tx, Y + chh / 2 - ty, std::max(X + sx * cw, xx) + tx, Y + chh / 2 + ty);
                box(X - tx, Y, X + tx, Y + chh / 2 + ty); box(X + sx * cw - tx, Y + chh / 2 - ty, X + sx * cw + tx, Y + chh);
            }
        }
    } else for (Cell& q : cells) box(q.x * cw, q.y * chh, (q.x + 1) * cw + extra, (q.y + 1) * chh);
    if (s.pmode == 4 && thin == 0) {
        int k = c.v == 1 ? 6 : c.v == 2 ? 2 : 4; std::vector<float> o = g.F;
        for (int j = k; j < g.NY - k; j++) for (int i = k; i < g.NX - k; i++) {
            bool in = true; for (int b = -k; b <= k && in; b++) for (int a = -k; a <= k; a++) if (o[(size_t)(j + b) * g.NX + i + a] < 0) { in = false; break; }
            if (in) g.at(i, j) = -1;
        }
    }
    for (Cell& q : cells) for (float y = q.y * chh + 5; y < (q.y + 1) * chh; y += 10) M.pf.add(y, q.x * cw, (q.x + 1) * cw + extra);
    M.g.adv = (int)std::lround((Mx + 2) * cw + extra + (c.v == 4 ? 2 * cw : 0));
    std::vector<std::vector<V2>> loops; march(g.F, g.NX, g.NY, g.x0, g.y0, h, loops);
    addOutline(loops, 1.0f, h, M.g);
    return M;
}

// ------------------------------------------------------------------ kerning
static bool kernable(int cp) {
    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') || inStr(cp, ".,'\"-:;/")) return true;
    if (cp >= 0xC0 && cp <= 0xFF && cp != 0xD7 && cp != 0xF7) return true;
    return (cp >= 0x152 && cp <= 0x17E) || (cp >= 0x2013 && cp <= 0x201E) || cp == 0x2026 || cp == 0xAB || cp == 0xBB;
}
// Closest distance between two neighbours, looking one band up and down as well.
static float pairGap(const Made& a, const Made& b) {
    float m = 1e9f;
    for (int k = 1; k + 1 < Prof::N; k++) {
        if (!a.pf.has(k)) continue;
        float l = std::min({ b.pf.L[k - 1], b.pf.L[k], b.pf.L[k + 1] });
        if (l < 1e8f) m = std::min(m, a.g.adv - a.pf.R[k] + l);
    }
    return m;
}
static std::vector<KernPair> makeKerns(const Ctx& c, const std::vector<Made>& G) {
    std::vector<KernPair> K; int iH = 0, in = 0;
    if (c.s.tile) return K;
    std::vector<char> jn; for (const GDef& d : g_defs) jn.push_back(joined(c.s, d.cp));
    for (size_t i = 0; i < g_defs.size(); i++) { if (g_defs[i].cp == 'H') iH = (int)i; if (g_defs[i].cp == 'n') in = (int)i; }
    float rU = pairGap(G[iH], G[iH]), rL = pairGap(G[in], G[in]);
    if (c.s.alt == AB_SCRIPT) rL = rU;
    auto low = [&](int cp) { return c.s.caps != 2 && ((cp >= 'a' && cp <= 'z') || cp >= 0xDF); };
    for (size_t i = 0; i < G.size(); i++) if (kernable(g_defs[i].cp)) for (size_t j = 0; j < G.size(); j++) if (kernable(g_defs[j].cp)) {
        if (jn[i] && jn[j]) continue;
        if (g_defs[i].kind == K_ACC && g_defs[j].kind == K_ACC) continue;        // two accented letters in a row: not worth the bytes
        float gap = pairGap(G[i], G[j]), ref = ((low(g_defs[i].cp) ? rL : rU) + (low(g_defs[j].cp) ? rL : rU)) / 2, k = 0;
        if (gap > 1e8f) continue;
        if (gap > ref) k = -std::min({ 0.62f * (gap - ref), 130.f, 0.16f * std::min(G[i].g.adv, G[j].g.adv) + 10 });   // narrow letters move less
        else if (gap < 0.4f * ref) k = 0.4f * ref - gap;
        if (c.s.pix) k = std::ceil(k / c.s.pcw - 0.01f) * c.s.pcw;
        int v = (int)std::lround(k);
        if (std::abs(v) >= 18) K.push_back({ (int)i + 1, (int)j + 1, v });
    }
    if (K.size() > 9000) { std::stable_sort(K.begin(), K.end(), [](const KernPair& a, const KernPair& b) { return std::abs(a.v) > std::abs(b.v); }); K.resize(9000); }
    std::sort(K.begin(), K.end(), [](const KernPair& a, const KernPair& b) { return a.l != b.l ? a.l < b.l : a.r < b.r; });
    return K;
}

// ------------------------------------------------------------------ driver
static std::string compact(const std::string& s) { std::string o; for (char ch : s) if (isalnum((unsigned char)ch)) o += ch; return o; }
static std::string genreDir(int g) {
    char b[64]; snprintf(b, sizeof b, "%02d-", g + 1); std::string o = b;
    for (const char* p = GENRES[g]; *p; p++) o += (*p == ' ') ? '-' : (char)tolower((unsigned char)*p);
    return o;
}
static std::string fileFor(const Style& s, int v) { return "ttf/" + genreDir(s.genre) + "/" + compact(s.name) + "-" + VARN[v] + ".ttf"; }
static Names namesFor(const Style& s, int v) {
    Names n; n.ps = compact(s.name) + "-" + VARN[v]; n.full = s.name + " " + VARN[v];
    n.typo = v > 1; n.fam = v > 1 ? s.name + " " + VARN[v] : s.name; n.sub = v > 1 ? "Regular" : VARN[v]; n.tfam = s.name; n.tsub = VARN[v];
    return n;
}
static std::atomic<int> g_kerns{ 0 };

static bool buildFamily(int si) {
    const Style& s = g_styles[si];
    std::vector<TTGlyph> G[5]; std::vector<KernPair> K[5];
    int yMax = 900, yMin = -250;
    for (int v = 0; v < 5; v++) {
        Ctx c = makeCtx(s, v); std::vector<Made> M;
        for (const GDef& d : g_defs) {
            if (d.kind == K_SPACE) { Made m; m.g.adv = (int)std::lround(s.pix ? 4 * s.pcw * (v == 3 ? 0.65f : 1) + (v == 4 ? 2 * s.pcw : 0) : 235 * std::sqrt(c.X) + c.r * 0.3f + c.track); M.push_back(m); }
            else M.push_back(s.pix ? pixelGlyph(c, d.cp) : vectorGlyph(c, d.cp));
        }
        K[v] = makeKerns(c, M); g_kerns += (int)K[v].size();
        TTGlyph nd; nd.adv = 500;
        nd.c.push_back({ {50, 0, true}, {50, 700, true}, {450, 700, true}, {450, 0, true} });
        nd.c.push_back({ {100, 50, true}, {400, 50, true}, {400, 650, true}, {100, 650, true} });
        G[v].push_back(nd);
        for (Made& m : M) { for (auto& ct : m.g.c) for (auto& p : ct) { yMax = std::max(yMax, p.y); yMin = std::min(yMin, p.y); } G[v].push_back(std::move(m.g)); }
    }
    std::vector<int> cps; for (const GDef& d : g_defs) cps.push_back(d.cp);
    for (int v = 0; v < 5; v++) {
        FontInfo fi; fi.names = namesFor(s, v); fi.weight = v == 1 ? 700 : v == 2 ? 300 : 400; fi.width = v == 3 ? 3 : v == 4 ? 7 : 5;
        fi.bold = v == 1; fi.xh = (int)s.xh; fi.slant = s.slant; fi.asc = yMax; fi.desc = -yMin;     // one set of line metrics per family
        if (!writeTTF(fileFor(s, v), G[v], cps, K[v], fi)) return false;
    }
    return true;
}

static void writeIndex() {
    FILE* f = fopen("index.html", "wb"); if (!f) return;
    fprintf(f, "<!doctype html>\n<html lang=\"en\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n<title>Genre Fonts</title>\n<style>\n");
    for (size_t i = 0; i < g_styles.size(); i++) for (int v = 0; v < 5; v++)
        fprintf(f, "@font-face{font-family:'f%d_%d';src:url('%s') format('truetype');font-display:swap}\n", (int)i, v, fileFor(g_styles[i], v).c_str());
    fprintf(f, ":root{--bg:#15151b;--fg:#eeeae2;--dim:#8a8a96;--acc:#ffc440;--card:#1e1e27}\n"
        "body{margin:0;background:var(--bg);color:var(--fg);font-family:system-ui,sans-serif;padding:24px 16px}\nh1{margin:0 0 4px}nav a{color:var(--acc);margin-right:12px;text-decoration:none;white-space:nowrap}\n"
        "h2{color:var(--acc);margin:40px 0 12px;border-bottom:1px solid #333;padding-bottom:6px}\n.card{background:var(--card);border-radius:8px;padding:14px 16px;margin:10px 0;overflow:hidden}\n"
        ".big{font-size:52px;line-height:1.25;overflow-wrap:anywhere;font-kerning:normal}.row{display:flex;flex-wrap:wrap;gap:8px 28px;margin-top:8px}.row div{font-size:30px}.row small{display:block;font:12px system-ui;color:var(--dim)}\n"
        "input{background:#0e0e13;color:var(--fg);border:1px solid #444;border-radius:6px;padding:8px 10px;font-size:16px;width:min(420px,90%%)}\n</style></head><body>\n"
        "<h1>Genre Fonts</h1><p style=\"color:var(--dim)\">%d fonts, 10 for each genre and look, each in Regular, Bold, Light, Condensed and Loose. <a style=\"color:inherit\" href=\"effects.html\">See them with effects</a></p>\n"
        "<p><input id=\"t\" aria-label=\"Sample text\" placeholder=\"Type a sample...\" oninput=\"document.querySelectorAll('.s').forEach(e=>e.textContent=this.value||e.dataset.d)\"></p>\n<nav>", (int)g_styles.size());
    for (int g = 0; g < NG; g++) fprintf(f, "%s<a href=\"#g%d\">%s</a> ", g == NGEN ? "<br>By look, for anything: " : g == 0 ? "By genre: " : "", g, GENRES[g]);
    fprintf(f, "</nav>\n");
    for (int g = 0; g < NG; g++) {
        fprintf(f, "<h2 id=\"g%d\">%s</h2>\n", g, GENRES[g]);
        for (size_t i = 0; i < g_styles.size(); i++) if (g_styles[i].genre == g) {
            const char* nm = g_styles[i].name.c_str();
            fprintf(f, "<div class=\"card\"><div class=\"big s\" style=\"font-family:'f%d_0'\" data-d=\"%s\">%s</div><div class=\"row\">", (int)i, nm, nm);
            for (int v = 0; v < 5; v++) fprintf(f, "<div style=\"font-family:'f%d_%d'\"><span class=\"s\" data-d=\"Wave 7 Boss!\">Wave 7 Boss!</span><small>%s</small></div>", (int)i, v, VARN[v]);
            fprintf(f, "</div></div>\n");
        }
    }
    fprintf(f, "</body></html>\n"); fclose(f);
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    defineStyles(); defineLooks(); defineGlyphs();
    std::sort(g_defs.begin(), g_defs.end(), [](const GDef& a, const GDef& b) { return a.cp < b.cp; });
    int counts[NG] = {}; std::map<std::string, int> names;
    for (auto& s : g_styles) { counts[s.genre]++; if (names[compact(s.name)]++) { fprintf(stderr, "font name used twice: %s\n", s.name.c_str()); return 1; } }
    for (int g = 0; g < NG; g++) if (counts[g] != 10) { fprintf(stderr, "genre %s has %d fonts, want 10\n", GENRES[g], counts[g]); return 1; }
    std::error_code ec; fs::remove_all("ttf", ec);
    for (int g = 0; g < NG; g++) fs::create_directories("ttf/" + genreDir(g));
    std::atomic<int> next{ 0 }, failed{ 0 }; std::vector<std::thread> th;
    for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); t++) th.emplace_back([&] {
        for (;;) { int j = next++; if (j >= (int)g_styles.size()) break; if (!buildFamily(j)) { fprintf(stderr, "failed: %s\n", g_styles[j].name.c_str()); failed++; } }
    });
    for (auto& t : th) t.join();
    if (failed) return 1;
    FILE* m = fopen("manifest.tsv", "wb"); if (!m) return 1;
    fprintf(m, "genre\tgenreName\tidx\tname\tvariant\tfile\tfamily\tstyle\tdir\n");
    for (size_t i = 0; i < g_styles.size(); i++) for (int v = 0; v < 5; v++) {
        const Style& s = g_styles[i];
        fprintf(m, "%d\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\n", s.genre, GENRES[s.genre], (int)i, s.name.c_str(), VARN[v], fileFor(s, v).c_str(), namesFor(s, v).fam.c_str(), v == 1 ? "Bold" : "Regular", genreDir(s.genre).c_str());
    }
    fclose(m); writeIndex();
    printf("fontsmith: %d families, %d files, %d glyphs each, %d kerning pairs, %.1fs\n", (int)g_styles.size(), (int)g_styles.size() * 5, (int)g_defs.size(), (int)g_kerns, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return 0;
}
