// themes.h - the clothes of the interface. Ten themes and a playful eleventh, each for the dark and for the light: colors, lettering, and which wall is
// behind the bench. How each of them draws a panel, a button or a slider is in ui.h, by its ST_ number.
// To add one: a row here, a wall in shaders/wall.glsl if it wants its own, and whatever it draws differently in ui.h. To have a theme put itself on for
// some pieces, as Summer Camp does for friendship bracelets, see dress() in main.cpp.
#pragma once
#include "render.h"
#include "fonts.inc"
#include <unordered_map>
static bool g_quiet;   // the self tests are running

struct Col { float r, g, b, a; };
static inline Col C(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col lerpc(Col a, Col b, float t) { return C(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static inline Col HX(u32 h, float a = 1) { return C((h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f, a); }
static inline float unS(float c) { return c <= .04045f ? c / 12.92f : powf((c + .055f) / 1.055f, 2.4f); }
static inline vec3 linOf(u32 h) { return V(unS((h >> 16 & 255) / 255.f), unS((h >> 8 & 255) / 255.f), unS((h & 255) / 255.f)); }

enum { FC_GLAM, FC_LIBD, FC_LIB, FC_LIBI, FC_BIO, FC_AMIRI, FC_AMIRII, FC_GENI, FC_GEN, FC_PARK, FC_CHOPIN, FC_RUBIK, FC_RUBIKB };   // as in fonts.inc
enum { ST_VERNISSAGE, ST_ONYX, ST_NOCTURNE, ST_NACRE, ST_ATELIER, ST_VITRINE, ST_ECRIN, ST_ZIEGFELD, ST_PORCELAIN, ST_TRAVERTINE, ST_CAMP, NTHEME };
struct Script { int face; float k, track; bool caps; };   // how something is written. k: how big next to the size asked for. track: air between the letters, in type sizes
struct ThemeSkin { u32 wallT, wallB, floor, stand, vein, text, soft, line, panel, sel, selText, prim, primText, accent, title; float panelA; };
struct Theme { const char *name, *say; Script body, head, disp; float corner, gloss; ThemeSkin k[2]; };   // k: dark, light
static const Theme THEMES[NTHEME] = {
    { "Vernissage", "A gallery catalog: hairlines, pill buttons, no boxes.", { FC_BIO, 1, .012f, false }, { FC_GLAM, 1.05f, .02f, false }, { FC_GLAM, 1.1f, .02f, false }, 0, 0,
      { { 0x35302B, 0x26221E, 0x2B2622, 0xB9B0A3, 0xEFE8DC, 0xEFE8DC, 0xAA9F91, 0xEFE8DC, 0x2D2824, 0xEFE8DC, 0x1D1A17, 0xEFE8DC, 0x1D1A17, 0xD9C3A0, 0xF1EADF, .90f }, { 0xDDD6CB, 0xC6BDB0, 0xCDC4B7, 0xF2EDE5, 0x2A2622, 0x2A2622, 0x675E54, 0x2A2622, 0xD5CDC1, 0x211E1B, 0xF6F2EA, 0x211E1B, 0xF6F2EA, 0x7A5D3B, 0x211E1B, .90f } } },
    { "Onyx", "Veined marble, brushed brass, capitals set wide.", { FC_BIO, .84f, .06f, true }, { FC_LIBD, .92f, .10f, true }, { FC_LIBD, 1, .16f, true }, 2, .22f,
      { { 0x17171A, 0x0D0D0D, 0x0F0F10, 0x26262A, 0x9B8F80, 0xDCCDB0, 0x958C80, 0xB08D57, 0x141416, 0xB08D57, 0x15110C, 0xB08D57, 0x15110C, 0xC9A468, 0xD8B67C, .97f }, { 0xF4F2EE, 0xE3DFD9, 0xE9E5DF, 0xF1EEE9, 0x8E857B, 0x2B2520, 0x7B7167, 0xA98549, 0xF6F4F0, 0xA98549, 0xFFFFFF, 0xA98549, 0xFFFFFF, 0x8E6C38, 0x3A2F2A, .97f } } },
    { "Nocturne", "Candlelight, thin gold frames, emerald and plum.", { FC_LIB, 1, .012f, false }, { FC_LIBI, 1.06f, .01f, false }, { FC_LIBI, 1.08f, .01f, false }, 0, 0,
      { { 0x12100F, 0x0B0B0A, 0x0E1310, 0x1C4430, 0xC2A163, 0xEADFC8, 0x9C9079, 0xC2A163, 0x0F1110, 0x1B4230, 0xF1E6CC, 0x4A1F36, 0xF3E4C6, 0xC8A96A, 0xD9BC80, .93f }, { 0xEFE5DA, 0xDCCDBF, 0xD6C7B8, 0x235A40, 0xA8843F, 0x2E2024, 0x806E68, 0xA8843F, 0xFAF5EE, 0x214D37, 0xF7EFE0, 0x5A2440, 0xF9EEDD, 0x8A6A2C, 0x4A1D34, .95f } } },
    { "Nacre", "Silk and olive. Pearls for switches, stars for what matters.", { FC_LIB, 1, .012f, false }, { FC_LIBD, .92f, .09f, true }, { FC_LIBD, 1, .10f, true }, 4, .10f,
      { { 0x27311D, 0x161C10, 0x1A2113, 0x11130F, 0xD4AF37, 0xF3EDDF, 0xA8A68F, 0xC9A544, 0x1A2114, 0x3C4B2F, 0xF5F2EB, 0xD4AF37, 0x1A1A10, 0xD4AF37, 0xF0E3BE, .92f }, { 0xF7F3EC, 0xE9E0D3, 0xE6DCCE, 0x2A2C25, 0xD4AF37, 0x2B2C22, 0x857B6A, 0xC09A35, 0xFBF9F4, 0x2E3A23, 0xF5F2EB, 0x2E3A23, 0xF5F2EB, 0x96731A, 0x2E3A23, .93f } } },
    { "Atelier", "The goldsmith's drawing. In the dark it is a blueprint.", { FC_BIO, 1, .012f, false }, { FC_LIBI, 1.08f, .01f, false }, { FC_LIBI, 1.10f, .01f, false }, 1, 0,
      { { 0x1C3850, 0x162D42, 0x193248, 0x274B68, 0x9CC0D8, 0xE6EDF0, 0x9DB4C4, 0xBBD0DD, 0x15293C, 0xE6EDF0, 0x15293C, 0xE8B98A, 0x1B2B3A, 0xF0BE8C, 0xF2F6F8, .97f }, { 0xF4EFE4, 0xEAE3D4, 0xEFE9DC, 0xDCCDB4, 0x7F93A8, 0x2C3340, 0x79786F, 0x2C3340, 0xFCF9F2, 0x2C3340, 0xFCF9F2, 0xA9452F, 0xFFF8EE, 0xA9452F, 0x2C3340, .98f } } },
    { "Vitrine", "A display case: ribbed and frosted glass, thin letters.", { FC_CHOPIN, 1, .025f, false }, { FC_CHOPIN, 1.08f, .02f, false }, { FC_CHOPIN, 1.08f, .02f, false }, 18, .20f,
      { { 0x24343C, 0x10181C, 0x141D22, 0x5F7B86, 0x9DC0CC, 0xEAF3F6, 0x9DB1BA, 0xCFE3EA, 0x1D2C34, 0xDDEDF2, 0x16242B, 0xDDEDF2, 0x16242B, 0xA9D0DE, 0xF2F9FB, .74f }, { 0xEDF3F5, 0xC9D6DC, 0xD5DFE4, 0xEAF3F6, 0xFFFFFF, 0x22323A, 0x4B5E65, 0x4B6570, 0xFFFFFF, 0x2D4650, 0xF4FAFC, 0x2D4650, 0xF4FAFC, 0x345666, 0x2D4650, .76f } } },
    { "\x7f" "crin", "Inside a ring box. Padded velvet, a satin ribbon to press.", { FC_GEN, 1, .012f, false }, { FC_GENI, 1.08f, .01f, false }, { FC_GENI, 1.10f, .01f, false }, 22, 0,
      { { 0x4A1222, 0x24060F, 0x2E0914, 0x6B1A30, 0xE0AE96, 0xF6E1D8, 0xC79B97, 0xE0AE96, 0x3A0D1A, 0xE0AE96, 0x3A0D1A, 0xE6B9A2, 0x43101F, 0xE8B79F, 0xF7DCCF, 1 }, { 0xF3DEDA, 0xDDBBB6, 0xE3C5BF, 0xE9C3BE, 0xA24B5E, 0x4F1B2A, 0x8F5B60, 0xA24B5E, 0xF6E4E0, 0x8E2F45, 0xFFF1EC, 0x8E2F45, 0xFFF1EC, 0x9A3A50, 0x6F1F35, 1 } } },
    { "Ziegfeld", "Art deco theater: stepped corners, a fan of gold rays, jade.", { FC_BIO, .84f, .06f, true }, { FC_BIO, .90f, .12f, true }, { FC_PARK, 1, .05f, true }, 0, .20f,
      { { 0x123B37, 0x071615, 0x091B1A, 0x17403A, 0xD3B15F, 0xF1E7CE, 0x9DB0A3, 0xD3B15F, 0x081716, 0x1F6B5E, 0xF6EDD6, 0xD3B15F, 0x0B1A19, 0xD3B15F, 0xE7CB82, .95f }, { 0xF6EEDB, 0xDDE2CD, 0xD8D9C2, 0xF8F2E2, 0xA9822F, 0x15332E, 0x6C7D70, 0xA9822F, 0xFBF6E8, 0x1D5A4E, 0xFBF3DD, 0x1D5A4E, 0xFBF3DD, 0x876414, 0x15443C, .95f } } },
    { "Porcelain", "White glaze and cobalt brushwork, like good china.", { FC_AMIRI, 1, .01f, false }, { FC_AMIRII, 1.08f, .01f, false }, { FC_AMIRII, 1.10f, .01f, false }, 12, .16f,
      { { 0x1D3273, 0x101D4B, 0x121F50, 0xD5DEF2, 0x8FA9E8, 0xEEF3FF, 0xA3B4E2, 0xC9D7FF, 0x13225A, 0xE9EFFF, 0x16296B, 0xE9EFFF, 0x16296B, 0xC9D7FF, 0xF4F7FF, .97f }, { 0xFBFCFD, 0xEAEFF5, 0xE4EAF2, 0xFCFDFE, 0x3558B4, 0x1D2F66, 0x6070A0, 0x2B4BA3, 0xFEFEFE, 0x24439A, 0xF7F9FF, 0x24439A, 0xF7F9FF, 0x2B4BA3, 0x1F3A8A, .97f } } },
    { "Travertine", "Carved stone. No lines, only shadows. The dark one is basalt.", { FC_BIO, 1, .012f, false }, { FC_GEN, .86f, .12f, true }, { FC_GEN, .94f, .14f, true }, 14, 0,
      { { 0x3B3733, 0x272422, 0x2C2927, 0x4A4540, 0xA89C8D, 0xEDE3D4, 0xA89C8D, 0x8A8074, 0x35312D, 0x262320, 0xE9B187, 0xC98B5E, 0x211B17, 0xDDA075, 0xF0E6D8, 1 }, { 0xEADFCD, 0xD3C3AB, 0xD8C9B3, 0xE8DAC3, 0x8B7860, 0x4A3B2C, 0x7D6B54, 0x9C8A70, 0xE9DDCA, 0xDACBB4, 0x9A5030, 0xA85A38, 0xFDF3E6, 0x9C4F2E, 0x54432F, 1 } } },
    { "Summer Camp", "Friendship bracelets and scraped knees.", { FC_RUBIK, .96f, .012f, false }, { FC_RUBIKB, .98f, .01f, false }, { FC_RUBIKB, 1, .01f, false }, 22, .05f,
      { { 0x3A2F6B, 0x2A2152, 0x2F2559, 0x4B3E86, 0xFFC94D, 0xFFF4E4, 0xB9ACE0, 0xFFC94D, 0x352A66, 0xFFC94D, 0x352A66, 0xFF7BA5, 0x3A1230, 0x57D3B6, 0xFFF4E4, 1 }, { 0xFFEBD3, 0xFFDDBE, 0xFFD9B8, 0xFFF6E8, 0xFF7BA5, 0x4A3468, 0x8A6F92, 0xFF7BA5, 0xFFFAF2, 0x57D3B6, 0x1E4A44, 0xFF6C9A, 0xFFFFFF, 0xD94A7B, 0x4A3468, 1 } } } };
static const u32 PLAY[5] = { 0xFF7BA5, 0xFFC94D, 0x57D3B6, 0x6EA8FF, 0xB98BFF };

// The colors everything on the screen asks for by name
struct UiLook { Col text, dim, accent, line, body, body2, sink, hover, sel, selText, prim, primText, title, ink, paper, rust, good, bad, warn, veil; };
static UiLook g_look; static int g_st; static bool g_dark = true; static const Theme* g_th = &THEMES[0]; static bool g_themed;   // g_themed: the wall and bench belong to the theme too. Off in the self tests, which measure some pictures
static Col &CREAM = g_look.text, &BRASS = g_look.accent, &FELT = g_look.body, &FELT2 = g_look.body2, &DIM = g_look.dim, &INK = g_look.ink, &PAPER = g_look.paper, &GOOD = g_look.good, &BAD = g_look.bad, &WARN = g_look.warn, &RUST = g_look.rust, &SINK = g_look.sink, &HOVER = g_look.hover, &LINE = g_look.line;
static inline const ThemeSkin& skinNow() { return g_th->k[g_dark ? 0 : 1]; }
static void wearTheme(int th, bool dark) {
    g_st = clampi(th, 0, NTHEME - 1); g_dark = dark; g_th = &THEMES[g_st]; const ThemeSkin& k = skinNow(); UiLook& L = g_look; L.text = HX(k.text); L.dim = HX(k.soft); L.accent = HX(k.accent); L.line = HX(k.line); L.body = HX(k.panel, k.panelA); L.body2 = fade(L.text, dark ? .05f : .045f); L.sink = dark ? C(0, 0, 0, .30f) : fade(L.text, .10f); L.hover = fade(L.accent, dark ? .20f : .16f);
    L.sel = HX(k.sel); L.selText = HX(k.selText); L.prim = HX(k.prim); L.primText = HX(k.primText); L.title = HX(k.title); L.ink = L.text; L.paper = L.body; L.rust = L.accent; L.veil = HX(k.wallB, dark ? .74f : .66f);
    if (dark) { L.good = HX(0x86D9A0); L.bad = HX(0xF2796A); L.warn = HX(0xF4C35C); } else { L.good = HX(0x2C7A48); L.bad = HX(0xB93A2A); L.warn = HX(0x9A6608); }
}
static void themeFrame(FrameDesc& f) {   // what the shaders have to know
    const ThemeSkin& k = skinNow(); memset(f.skin, 0, sizeof f.skin); f.uline[0] = (k.vein >> 16 & 255) / 255.f; f.uline[1] = (k.vein >> 8 & 255) / 255.f; f.uline[2] = (k.vein & 255) / 255.f; f.uline[3] = g_dark ? 1.f : 0.f; if (!g_themed) return;
    const u32 q[4] = { k.wallT, k.wallB, k.vein, k.floor }; for (int i = 0; i < 4; i++) { const vec3 c = linOf(q[i]); memcpy(f.skin + i * 4, &c, 12); } f.skin[3] = 1.f + g_st; f.skin[7] = g_dark ? 1.f : 0.f; f.skin[11] = g_th->gloss;
}

// Letters are drawn from their outlines at the very size they are wanted in, once for each of four places between two pixels, and kept
struct Letter { u32 at; int w, h, left, top; };
static const Letter& letterOf(int face, int c, float px, int sub) {
    static std::unordered_map<u64, Letter> kept; static u32 gen = 0; if (gen != g_letters.gen) { gen = g_letters.gen; kept.clear(); }
    const int q = tmax(4, (int)(px * 4 + .5f)); const u64 key = (u64)face << 40 | (u64)c << 32 | (u64)q << 4 | (u64)sub; auto it = kept.find(key); if (it != kept.end()) return it->second; Letter& L = kept[key]; memset(&L, 0, sizeof L);
    const int at = FACE_AT[face * 96 + c - 32]; if (at < 0) return L; const float k = q * .25f / 1000; const short* d = FACE_D + at; int n = *d++; static std::vector<vec2> pts; static std::vector<int> ends; pts.clear(); ends.clear(); float x = 0, y = 0;
    for (; n > 0; n--) { int m = *d++; auto next = [&]() { x += (float)(d[0] >> 1); y += (float)d[1]; d += 2; return V2(x * k + sub * .25f, y * k); }; const vec2 first = next(); pts.push_back(first); vec2 p = first;
        for (; m > 0; m--) { if (d[0] & 1) { const vec2 a = next(), b = next(), e = next(); const int s = clampi((int)(sqrtf(fabsf(p.x - 2 * a.x + b.x) + fabsf(p.y - 2 * a.y + b.y) + fabsf(a.x - 2 * b.x + e.x) + fabsf(a.y - 2 * b.y + e.y)) * 2.2f) + 1, 1, 24); for (int i = 1; i <= s; i++) { const float t = i / (float)s, u = 1 - t, A = u * u * u, B = 3 * u * u * t, D = 3 * u * t * t, E = t * t * t; pts.push_back(V2(p.x * A + a.x * B + b.x * D + e.x * E, p.y * A + a.y * B + b.y * D + e.y * E)); } p = e; } else { p = next(); pts.push_back(p); } }
        pts.push_back(first); ends.push_back((int)pts.size()); }
    if (pts.empty()) return L; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (vec2 p : pts) { x0 = tmin(x0, p.x); y0 = tmin(y0, p.y); x1 = tmax(x1, p.x); y1 = tmax(y1, p.y); } L.left = (int)floorf(x0); L.top = (int)floorf(y0); L.w = (int)ceilf(x1) - L.left + 1; L.h = (int)ceilf(y1) - L.top + 1; const int W = L.w + 2; static std::vector<float> a; a.assign((size_t)W * L.h, 0);
    int from = 0; for (int e : ends) { for (int i = from; i + 1 < e; i++) {   // how much of every pixel is inside, exactly: each edge adds its area to the right of it
            vec2 p = V2(pts[i].x - L.left, pts[i].y - L.top), r = V2(pts[i + 1].x - L.left, pts[i + 1].y - L.top); if (p.y == r.y) continue; float dir = 1; if (p.y > r.y) { std::swap(p, r); dir = -1; } const float dx = (r.x - p.x) / (r.y - p.y); float X = p.x;
            for (int Y = tmax(0, (int)p.y); Y < L.h && Y < r.y; Y++) { float* o = &a[(size_t)Y * W]; const float dy = tmin(Y + 1.f, r.y) - tmax((float)Y, p.y), X2 = X + dx * dy, D = dy * dir, l = tmin(X, X2), h = tmax(X, X2); const int li = (int)floorf(l), hi = (int)ceilf(h); if (hi <= li + 1) { const float m = .5f * (X + X2) - li; o[li] += D - D * m; o[li + 1] += D * m; } else { const float s = 1 / (h - l), lf = l - li, a0 = .5f * s * (1 - lf) * (1 - lf), hf = h - hi + 1, am = .5f * s * hf * hf; o[li] += D * a0; if (hi == li + 2) o[li + 1] += D * (1 - a0 - am); else { const float a1 = s * (1.5f - lf); o[li + 1] += D * (a1 - a0); for (int q2 = li + 2; q2 < hi - 1; q2++) o[q2] += D * s; o[hi - 1] += D * (1 - (a1 + (hi - li - 3) * s) - am); } o[hi] += D * am; } X = X2; } }
        from = e; }
    std::vector<u8>& out = g_letters.px; L.at = (u32)out.size(); for (int Y = 0; Y < L.h; Y++) { float s = 0; for (int i = 0; i < L.w; i++) { s += a[(size_t)Y * W + i]; out.push_back((u8)(tmin(fabsf(s), 1.f) * 255 + .5f)); } } return L;
}
static void tidyLetters(float s) {   // between frames: start over when the size of the window changes or a lot has piled up. Never in the self tests, whose pictures wait for the end
    static float was = 0; if (g_quiet) return; if ((was != s && was != 0) || g_letters.px.size() > Renderer::LBYTES * 3 / 4) { g_letters.px.clear(); g_letters.gen++; } was = s;
}
