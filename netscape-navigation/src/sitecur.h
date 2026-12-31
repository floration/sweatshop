// sitecur.h - the pointers that websites give you. "Things that point" and the arrow shapes come from the cursor generator of ggeocities
// (cursors.h and cursors2.h there), redrawn here into the 32 x 32 dots of cursor.h. A page names one in Doc::mouse; the browser asks
// for it while the mouse is over the page: CU_SITE + 2 * n is the arrow, one more is what it becomes over a link.
//
// In web\zone*.txt a site says   cur=sword gold     thing or arrow, then colors, then a pattern (or "with frog": a gif sits next to it)
#pragma once
#include "gfx.h"

static const int CUS = 32;
struct CurImg { u32 p[CUS * CUS]; int hx, hy; };           // 0 is see-through, everything else has 0xFF on top
static u32 hueOf(float h) { auto f = [&](float o) { float k = h + o; k -= floorf(k); return (int)(255 * sat(fabsf(k * 6 - 3) - 1)); }; return (u32)(f(0) << 16 | f(2 / 3.f) << 8 | f(1 / 3.f)); }

enum { CU_SITE = 1000 };
struct SiteCur { int thing = -1, arrow = 0, cols = 0, fill = 0; str pet; };   // thing -1: an arrow
struct SiteCols { const char* name; u32 a, b, line, ac; };   // light, dark, outline, accent
static const SiteCols SITE_COLS[] = {
    { "white", 0xFFFFFF, 0xC0C0C0, 0x000000, 0x0000FF }, { "black", 0x303030, 0x000000, 0xFFFFFF, 0xFF4040 }, { "bubblegum", 0xFFC0E0, 0xF05098, 0x601038, 0xFFFFFF }, { "gold", 0xFFF090, 0xD08810, 0x402000, 0xE02020 },
    { "chrome", 0xF8FCFF, 0x6880A0, 0x101828, 0x40B0FF }, { "lava", 0xFFE040, 0xE02000, 0x300000, 0xFF8000 }, { "ice", 0xF0FFFF, 0x50B0F0, 0x103060, 0xFFFFFF }, { "toxic", 0xE0FF60, 0x40B000, 0x082000, 0xFF20C0 },
    { "royal", 0xC8A0FF, 0x5020B0, 0x180040, 0xFFD840 }, { "mint", 0xD8FFE8, 0x30C088, 0x083828, 0xFF7090 }, { "denim", 0x90B8E8, 0x305088, 0x101830, 0xF0A830 }, { "blood", 0xD05060, 0x601828, 0x200008, 0xF8E8D0 },
    { "banana", 0xFFF480, 0xE8C020, 0x403000, 0x70A020 }, { "ocean", 0x60C8F0, 0x1858A8, 0x041838, 0xFFE878 }, { "forest", 0x80C060, 0x286030, 0x081808, 0xF0D080 }, { "paper", 0xF8ECC8, 0xC8A870, 0x403018, 0xA03020 } };
static const int NSITECOL = cnt(SITE_COLS);
static const char* const SITE_THINGS[] = { "sword", "pencil", "wand", "rocket", "carrot", "feather", "lightning", "brush", "icecream", "dart", "fish", "key", "screwdriver", "fork", "banana", "pen", "lipstick", "candle", "flashlight", "broom", "wrench", "bone", "match", "pizza", "crayon", "partyhorn" };
static const char* const SITE_ARROWS[] = { "arrow", "fat", "sharp", "block", "corner", "hook", "fishtail", "plane", "stairs", "claw" };
static const char* const SITE_FILLS[] = { "flat", "fading", "stripes", "dots", "rainbow", "leopard", "checkers", "glitter" };

static std::vector<SiteCur>& siteCurs() { static std::vector<SiteCur> v; return v; }
static int siteCurId(const SiteCur& c) {                   // 1 and up, for Doc::mouse. The same wish has the same number
    auto& v = siteCurs();
    for (int i = 0; i < (int)v.size(); i++) if (v[i].thing == c.thing && v[i].arrow == c.arrow && v[i].cols == c.cols && v[i].fill == c.fill && v[i].pet == c.pet) return i + 1;
    v.push_back(c); return (int)v.size();
}
static int siteCurNamed(const str& wish, bool* ok = nullptr) {
    SiteCur c; bool pet = false, all = true;
    auto in = [](const char* const* a, int n, const str& w) { for (int i = 0; i < n; i++) if (w == a[i]) return i; return -1; };
    for (auto& w : split(wish, ' ')) {
        if (w == "with") { pet = true; continue; }
        if (pet) { c.pet = w; all &= motifId(w) >= 0; continue; }
        int i = in(SITE_THINGS, cnt(SITE_THINGS), w); if (i >= 0) { c.thing = i; continue; }
        i = in(SITE_ARROWS, cnt(SITE_ARROWS), w); if (i >= 0) { c.arrow = i; continue; }
        i = in(SITE_FILLS, cnt(SITE_FILLS), w); if (i >= 0) { c.fill = i; continue; }
        bool hit = false; for (int k = 0; k < NSITECOL; k++) if (w == SITE_COLS[k].name) c.cols = k, hit = true;
        all &= hit;
    }
    if (ok) *ok = all; return siteCurId(c);
}
static int siteCurRolled(Rng& g, const str& pet) {         // for the pages that are made up
    SiteCur c; c.cols = g.i(NSITECOL); if (g.ch(.45f)) c.thing = g.i(cnt(SITE_THINGS)); else { c.arrow = g.i(cnt(SITE_ARROWS)); c.fill = g.i(cnt(SITE_FILLS)); if (g.ch(.4f)) c.pet = pet, c.arrow = 0; } return siteCurId(c);
}

// ------------------------------------------------------------------ the shapes. 0 nothing, 1 fill, 2 dark side, 3 accent, 4 light, 5 the outline color
// u runs from the tip backwards, v across
static int siteThing(int it, float u, float v) {
    const float a = fabsf(v); if (u < 0) return 0; auto blob = [](float x, float y, float r) { return x * x + y * y < r * r; };
    switch (it) {
    case 0: if (u < 22 && a < std::min(u * .7f + .4f, 2.9f)) return v > 0 ? 4 : 1; if (u >= 21 && u < 24.2f && a < 7) return 3; if (u < 30 && a < 1.7f) return (int)u & 2 ? 5 : 2; return blob(u - 31, v, 2.4f) ? 3 : 0;
    case 1: if (u < 3.4f) return a < u * .55f + .4f ? 5 : 0; if (u < 9) return a < u * .46f ? 4 : 0; if (u < 26) return a < 4 ? (v > 1.3f ? 4 : v < -1.3f ? 2 : 1) : 0; if (u < 28.4f) return a < 4 ? 5 : 0; return u < 33 && a < 4 ? 3 : 0;
    case 2: { const float x = u - 8, d = sqrtf(x * x + v * v), an = fractf(atan2f(v, -x) / TAU * 5 + .5f) - .5f; if (d < 8.4f - 10 * fabsf(an) * 1.05f) return 3; return u > 9 && u < 33 && a < 1.7f ? (u > 29 ? 4 : v > 0 ? 1 : 2) : 0; }
    case 3: if (blob(u - 14, v, 2)) return 4; if (u < 9) return a < 1.75f * sqrtf(u) ? 3 : 0; if (u > 16 && u < 25 && a > 4 && a < 4 + (u - 16) * .6f) return 3; if (u < 23) return a < 5.2f ? (v < -2 ? 2 : 1) : 0; return a < (31.5f - u) * .45f ? (a < (28 - u) * .3f ? 4 : 3) : 0;
    case 4: if (u < 23) return a < u * .23f + 1 ? (fmodf(u + 3, 5) < 1.1f && v > 0 ? 2 : v > u * .1f ? 4 : 1) : 0; return u < 33 && a < 2 + (u - 23) * .55f && (fractf(a / 2.6f + (u > 30 ? .5f : 0)) < .72f) ? 3 : 0;
    case 5: { if (a < .9f && u < 33) return 5; if (u < 6) return 0; const float q = 5.4f * powf(std::max(0.f, sinf((u - 5) / 28 * TAU / 2)), .6f); if (a > q || (v > 0 && fractf(u / 9.3f) < .1f) || (v < 0 && fractf(u / 7.7f + .3f) < .1f)) return 0; return v > 0 ? 1 : 2; }
    case 6: { static const V2 P[] = { { 0, -1 }, { 14, -8 }, { 13.5f, -1.5f }, { 33, -1.2f }, { 17, 8 }, { 17.5f, 2 }, { 0, 1.5f } }; bool in = false; for (int i = 0, j = 6; i < 7; j = i++) if ((P[i].y > v) != (P[j].y > v) && u < (P[j].x - P[i].x) * (v - P[i].y) / (P[j].y - P[i].y) + P[i].x) in = !in; return in ? v > 1 ? 4 : 1 : 0; }
    case 7: if (u < 9) return a < .6f + 3.6f * sinf(std::min(1.f, u / 8) * TAU / 4) ? 3 : 0; if (u < 13) return a < 3.8f ? (v > 0 ? 4 : 2) : 0; return u < 33 && a < 2.7f - (u - 13) * .05f ? (v > .4f ? 4 : 1) : 0;
    case 8: if (blob(u - 30, v, 2.6f)) return 3; if (blob(u - 22, v, 7.7f)) return v > 3 && u < 24 ? 4 : v < -4 ? 2 : 1; return u < 18 && a < u * .38f + .5f ? (fractf((u + v) / 4) < .28f || fractf((u - v) / 4) < .28f ? 5 : 4) : 0;
    case 9: if (u < 9) return a < u * .6f + .4f ? (v > 0 ? 4 : 1) : 0; if (u > 24 && u < 33 && a < 4.4f && a > 1 && fractf((u - a) / 3) > .25f) return 3; return u < 32 && a < 1.3f ? 2 : 0;
    case 10: if (blob(u - 6, v - 2, 1.5f)) return 5; if (u < 23 && a < 7 * powf(std::max(0.f, sinf(u / 25 * TAU / 2)), .75f)) return u > 9 && fractf(u / 4) < .25f ? 2 : v > 3 ? 4 : 1; return u > 20 && u < 31 && a < (u - 19) * .65f && a > (u - 27) * .8f ? 3 : 0;
    case 11: if (blob(u - 27, v, 6)) return blob(u - 27, v, 2.4f) ? 0 : v > 1 ? 4 : 1; if (u < 22 && a < 1.5f) return v > 0 ? 1 : 2; return u > 1 && u < 9 && v < 0 && v > -5.4f && fmodf(u, 4) < 2.4f ? 2 : 0;
    case 12: if (u < 3) return a < 1 + u * .3f ? 4 : 0; if (u < 16) return a < 1.4f ? 4 : 0; if (u < 18) return a < 2.6f ? 5 : 0; return u < 32 && a < 4.2f - (u < 20 ? 20 - u : 0) * .6f ? (fmodf(a + .8f, 2.6f) < .9f ? 2 : 3) : 0;
    case 13: if (u < 10) return a < 4.8f && fmodf(a + 1.f, 3.2f) < 1.9f ? 4 : 0; if (u < 14) return a < 4.8f - (u - 10) * .7f ? 1 : 0; return u < 33 && a < 1.3f + (u > 26 ? .9f : 0) ? (v > 0 ? 1 : 2) : 0;
    case 14: { const float c = 5 * sinf((u + 1) / 31 * TAU / 2) - 1.5f, w = 4.2f * powf(std::max(0.f, sinf((u + .5f) / 32 * TAU / 2)), .5f); if (u < 1.6f && fabsf(v - c) < 1.6f) return 5; if (u > 30) return fabsf(v - c) < 1.6f && u < 32.5f ? 5 : 0; return fabsf(v - c) < w ? (v - c < -w * .3f ? 2 : v - c > w * .45f ? 4 : 1) : 0; }
    case 15: if (u < 9) return a < u * .42f + .3f ? (a < .6f && u < 6 ? 5 : 4) : 0; if (u < 11.5f) return a < 4.4f ? 3 : 0; return u < 33 && a < 3.4f ? (v > 1.4f ? 4 : v < -1.2f ? 2 : 1) : 0;
    case 16: if (u < 11) return a < 3.1f && v < u * .9f - 1.6f ? (v > .8f ? 4 : 3) : 0; if (u < 16) return a < 3.4f ? 4 : 0; return u < 32 && a < 4.6f ? (v > 1.6f ? 1 : 2) : 0;
    case 17: if (u < 8) { const float q = 2.6f * powf(std::max(0.f, sinf(u / 8 * TAU / 2)), .8f) + .5f; return a < q ? (a < q * .45f && u > 3 ? 4 : 3) : 0; } if (u < 10) return a < .7f ? 5 : 0; return u < 32 && a < 3.6f ? (u < 13 + 2 * sinf(v * 2) ? 4 : v < -1 ? 2 : 1) : 0;
    case 18: if (u < 9) return a < 7 - u * .42f ? (u < 2 ? 4 : 3) : 0; if (u < 11) return a < 3.8f ? 5 : 0; return u < 33 && a < 2.9f ? (u > 17 && u < 21 && a < 1.2f ? 3 : v > 1 ? 1 : 2) : 0;
    case 19: if (u < 13) return a < 6.4f - u * .3f + .5f * sinf(u * 2 + v * 3) && fmodf(v + 12 + u * .1f, 2.1f) < 1.6f ? 1 : 0; if (u < 15) return a < 2.6f ? 3 : 0; return u < 33 && a < 1.2f ? 2 : 0;
    case 20: if (blob(u - 6, v, 6.2f)) return u < 3.6f && a < 2 ? 0 : v > 1.6f ? 4 : 1; if (blob(u - 28, v, 4.4f)) return blob(u - 28, v, 1.7f) ? 0 : 1; return u > 6 && u < 27 && a < 2.4f ? (a < .8f ? 2 : 1) : 0;
    case 21: { const bool k = blob(u - 3.6f, v - 2.6f, 3.4f) || blob(u - 3.6f, v + 2.6f, 3.4f) || blob(u - 28, v - 2.6f, 3.4f) || blob(u - 28, v + 2.6f, 3.4f); return k || (u > 4 && u < 28 && a < 2) ? (v > .8f ? 4 : v < -1.6f ? 2 : 1) : 0; }
    case 22: if (u < 6) return blob(u - 3, v, 3.1f) ? (v > .8f ? 4 : 3) : 0; return u < 33 && a < 1.3f ? (u < 9 ? 5 : v > 0 ? 1 : 2) : 0;
    case 23: { const float q = 7.4f * powf(std::max(0.f, u / 25), .9f); if (u < 23) return a < q ? (blob(u - 13, v - .5f, 2) || blob(u - 19, v + 3.4f, 1.9f) || blob(u - 20, v - 3.8f, 1.8f) ? 3 : 4) : 0; return u < 27 && a < 8 ? (u > 25.4f ? 2 : 1) : 0; }
    case 24: if (u < 12) return a < u * .3f + .7f ? (v > 0 ? 4 : 3) : 0; if (u < 26) return a < 4.4f ? (fmodf(u, 5) < 1.4f ? 3 : v > 1.4f ? 4 : 1) : 0; return u < 32 && a < 4.4f - (u - 26) * .55f ? 2 : 0;
    default: { const float w = (u < 24 ? .24f * u : 5.8f) * (.8f + .2f * cosf(u * 1.2f)); return u < 26 && a < w ? (fmodf(u + v * .5f, 6.5f) < 2.2f ? 3 : v > w * .3f ? 4 : 1) : u >= 26 && u < 30 && a < 2 ? 5 : 0; }
    }
}
static const std::vector<V2>& siteArrow(int st) {
    static const std::vector<std::vector<V2>> A = {
        { { 1, 1 }, { 1, 17 }, { 5, 13 }, { 8, 20 }, { 11, 19 }, { 8, 12 }, { 13, 12 } }, { { 1, 1 }, { 1, 22 }, { 6.5f, 17.5f }, { 11, 27 }, { 17, 24 }, { 12.5f, 15.5f }, { 20, 15 } }, { { 1, 1 }, { 8, 25 }, { 12.5f, 12.5f }, { 25, 8 } },
        { { 1, 1 }, { 1, 17 }, { 6, 12 }, { 17, 23 }, { 23, 17 }, { 12, 6 }, { 17, 1 } }, { { 1, 1 }, { 19, 1 }, { 19, 7 }, { 7, 7 }, { 7, 19 }, { 1, 19 } }, { { 1, 1 }, { 1, 20 }, { 5.5f, 15.5f }, { 11, 23 }, { 21, 23 }, { 21, 18 }, { 13.5f, 18 }, { 9.5f, 12.5f }, { 15, 12 } },
        { { 1, 1 }, { 3, 17 }, { 7.5f, 12.5f }, { 16, 21 }, { 16, 28 }, { 21, 21 }, { 28, 16 }, { 21, 16 }, { 12.5f, 7.5f }, { 17, 3 } }, { { 1, 1 }, { 3, 25 }, { 11, 11 }, { 25, 3 } },
        { { 1, 1 }, { 1, 21 }, { 5, 21 }, { 5, 17 }, { 9, 17 }, { 9, 13 }, { 13, 13 }, { 13, 9 }, { 17, 9 }, { 17, 5 }, { 21, 5 }, { 21, 1 } }, { { 1, 1 }, { 2, 14 }, { 7, 22 }, { 15, 26 }, { 10, 19 }, { 10, 13 }, { 13, 10 }, { 19, 10 }, { 26, 15 }, { 22, 7 }, { 14, 2 } } };
    return A[st % A.size()];
}
static bool insideOf(const std::vector<V2>& v, float px, float py) { bool in = false; for (size_t i = 0, j = v.size() - 1; i < v.size(); j = i++) if ((v[i].y > py) != (v[j].y > py) && px < (v[j].x - v[i].x) * (py - v[i].y) / (v[j].y - v[i].y) + v[i].x) in = !in; return in; }

// The pet is made at once and not by the pool: the flat monitor asks for a pointer only one time
static const Gif* siteCurPet(const SiteCur& c) {
    if (c.pet.empty()) return nullptr;
    static std::map<str, std::unique_ptr<Gif>> had; auto& q = had[c.pet];
    if (!q) q = std::make_unique<Gif>(makeGif(iconPic(c.pet.c_str(), 24, 8)->r));
    return q.get();
}
// over: the pointer is on a link. The thing lights up then, and an arrow turns its colors around
static CurImg siteCurImg(int kind, int frame) {
    const bool over = (kind - CU_SITE) & 1; const size_t n = (kind - CU_SITE) / 2; CurImg o = {}; if (n >= siteCurs().size()) return o;
    const SiteCur& s = siteCurs()[n]; const SiteCols& c = SITE_COLS[clampv(s.cols, 0, NSITECOL - 1)]; u8 m[CUS][CUS] = {};
    for (int y = 0; y < CUS; y++) for (int x = 0; x < CUS; x++) m[y][x] = (u8)(s.thing < 0 ? insideOf(siteArrow(s.arrow), x + .5f, y + .5f) : siteThing(s.thing, ((x + .5f) + (y + .5f)) * .7071f - 1.2f, ((x + .5f) - (y + .5f)) * .7071f));
    const float t = frame / 12.f;
    auto fill = [&](int x, int y) -> u32 {
        const u32 A = over ? c.b : c.a, B = over ? c.a : c.b; const float d = sat((x + y) / 36.f);
        switch (s.fill) {
        case 1: return mixu(A, B, floorf(d * 7) / 6); case 2: return imod(x - y - frame, 6) < 3 ? A : B; case 3: return imod(x, 4) + imod(y + (x / 4 % 2) * 2, 4) == 2 ? B : A; case 4: return hueOf(floorf(fractf(d - t) * 9) / 9);
        case 5: { const u32 h = hash2(x / 2, y / 2, 7) % 9; return h < 2 ? mixu(B, 0, .5f) : h < 4 ? B : A; } case 6: return (x / 3 + y / 3) & 1 ? B : A; case 7: return hash2(x, y, frame / 3) % 7 == 0 ? 0xFFFFFF : mixu(A, B, (hash2(x, y, 3) % 4) / 4.f);
        }
        return s.thing < 0 ? A : c.a;
    };
    auto put = [&](int x, int y, u32 q) { if (x >= 0 && y >= 0 && x < CUS && y < CUS) o.p[y * CUS + x] = 0xFF000000 | (q & 0xFFFFFF); };
    for (int y = 0; y < CUS; y++) for (int x = 0; x < CUS; x++) {
        const int q = m[y][x];
        if (q) { u32 k = q == 1 ? fill(x, y) : q == 2 ? c.b : q == 3 ? c.ac : q == 4 ? mixu(c.a, 0xFFFFFF, .75f) : c.line; if (over && s.thing >= 0) k = mixu(k, 0xFFFFFF, .4f); put(x, y, k); continue; }
        auto at = [&](int i, int j) { return i >= 0 && j >= 0 && i < CUS && j < CUS && m[j][i]; };
        if (at(x - 1, y) || at(x + 1, y) || at(x, y - 1) || at(x, y + 1)) put(x, y, over && s.thing >= 0 ? c.ac : c.line);
    }
    if (const Gif* g = siteCurPet(s)) {   // 24 dots small, two thirds of it, hopping when there is something to click
        static const u32 HOLE = 0x01FF02; u32 px[24 * 24]; std::fill_n(px, 24 * 24, HOLE); Surf q = { px, 24, 24, { 0, 0, 24, 24 } }; Surf* const was = SF; SF = &q; blit(*g, frameOf(*g, frame * 90.), 0, 0); SF = was;
        const int hop = over && frame / 2 % 2 ? 2 : 0; for (int y = 0; y < 18; y++) for (int x = 0; x < 18; x++) { const u32 k = px[(y * 4 / 3) * 24 + x * 4 / 3]; if (k != HOLE) put(x + 13, y + 14 - hop, k); }
    }
    return o;
}
static bool siteCurMoves(int kind) { const size_t n = (kind - CU_SITE) / 2; if (n >= siteCurs().size()) return false; const SiteCur& s = siteCurs()[n]; return s.fill == 2 || s.fill == 4 || s.fill == 7 || !s.pet.empty(); }
