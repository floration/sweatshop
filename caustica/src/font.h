// font.h - "Waterline", the hand-made pixel face of CAUSTICA. 5x7 glyphs; the bottom three rows of every glyph sit
// half a pixel to the right and take a cyan tint, like a straw standing in a glass of water. Plus quad/line/disc helpers.
#pragma once
#include "base.h"
#include "render.h"

struct GlyphDef { char c; const char* rows; };
static const GlyphDef GLYPHS[] = {
    {'A', ".###." "#...#" "#...#" "#####" "#...#" "#...#" "#...#"},
    {'B', "####." "#...#" "#...#" "####." "#...#" "#...#" "####."},
    {'C', ".####" "#...." "#...." "#...." "#...." "#...." ".####"},
    {'D', "###.." "#..#." "#...#" "#...#" "#...#" "#..#." "###.."},
    {'E', "#####" "#...." "#...." "####." "#...." "#...." "#####"},
    {'F', "#####" "#...." "#...." "####." "#...." "#...." "#...."},
    {'G', ".####" "#...." "#...." "#..##" "#...#" "#...#" ".###."},
    {'H', "#...#" "#...#" "#...#" "#####" "#...#" "#...#" "#...#"},
    {'I', "#####" "..#.." "..#.." "..#.." "..#.." "..#.." "#####"},
    {'J', "..###" "...#." "...#." "...#." "...#." "#..#." ".##.."},
    {'K', "#...#" "#..#." "#.#.." "##..." "#.#.." "#..#." "#...#"},
    {'L', "#...." "#...." "#...." "#...." "#...." "#...." "#####"},
    {'M', "#...#" "##.##" "#.#.#" "#.#.#" "#...#" "#...#" "#...#"},
    {'N', "#...#" "##..#" "#.#.#" "#..##" "#...#" "#...#" "#...#"},
    {'O', ".###." "#...#" "#...#" "#...#" "#...#" "#...#" ".###."},
    {'P', "####." "#...#" "#...#" "####." "#...." "#...." "#...."},
    {'Q', ".###." "#...#" "#...#" "#...#" "#.#.#" "#..#." ".##.#"},
    {'R', "####." "#...#" "#...#" "####." "#.#.." "#..#." "#...#"},
    {'S', ".####" "#...." "#...." ".###." "....#" "....#" "####."},
    {'T', "#####" "..#.." "..#.." "..#.." "..#.." "..#.." "..#.."},
    {'U', "#...#" "#...#" "#...#" "#...#" "#...#" "#...#" ".###."},
    {'V', "#...#" "#...#" "#...#" "#...#" ".#.#." ".#.#." "..#.."},
    {'W', "#...#" "#...#" "#...#" "#.#.#" "#.#.#" "##.##" "#...#"},
    {'X', "#...#" "#...#" ".#.#." "..#.." ".#.#." "#...#" "#...#"},
    {'Y', "#...#" "#...#" ".#.#." "..#.." "..#.." "..#.." "..#.."},
    {'Z', "#####" "....#" "...#." "..#.." ".#..." "#...." "#####"},
    {'0', ".###." "#...#" "#..##" "#.#.#" "##..#" "#...#" ".###."},
    {'1', "..#.." ".##.." "..#.." "..#.." "..#.." "..#.." ".###."},
    {'2', ".###." "#...#" "....#" "...#." "..#.." ".#..." "#####"},
    {'3', "####." "....#" "....#" ".###." "....#" "....#" "####."},
    {'4', "...#." "..##." ".#.#." "#..#." "#####" "...#." "...#."},
    {'5', "#####" "#...." "####." "....#" "....#" "#...#" ".###."},
    {'6', ".###." "#...." "#...." "####." "#...#" "#...#" ".###."},
    {'7', "#####" "....#" "...#." "..#.." "..#.." "..#.." "..#.."},
    {'8', ".###." "#...#" "#...#" ".###." "#...#" "#...#" ".###."},
    {'9', ".###." "#...#" "#...#" ".####" "....#" "....#" ".###."},
    {'.', "....." "....." "....." "....." "....." "....." "..#.."},
    {',', "....." "....." "....." "....." "....." "..#.." ".#..."},
    {':', "....." "....." "..#.." "....." "....." "..#.." "....."},
    {';', "....." "....." "..#.." "....." "....." "..#.." ".#..."},
    {'!', "..#.." "..#.." "..#.." "..#.." "..#.." "....." "..#.."},
    {'?', ".###." "#...#" "....#" "...#." "..#.." "....." "..#.."},
    {'-', "....." "....." "....." ".###." "....." "....." "....."},
    {'+', "....." "....." "..#.." ".###." "..#.." "....." "....."},
    {'=', "....." "....." "#####" "....." "#####" "....." "....."},
    {'_', "....." "....." "....." "....." "....." "....." "#####"},
    {'/', "....#" "....#" "...#." "..#.." ".#..." "#...." "#...."},
    {'(', "...#." "..#.." ".#..." ".#..." ".#..." "..#.." "...#."},
    {')', ".#..." "..#.." "...#." "...#." "...#." "..#.." ".#..."},
    {'[', "..##." "..#.." "..#.." "..#.." "..#.." "..#.." "..##."},
    {']', ".##.." "..#.." "..#.." "..#.." "..#.." "..#.." ".##.."},
    {'<', "...#." "..#.." ".#..." "#...." ".#..." "..#.." "...#."},
    {'>', ".#..." "..#.." "...#." "....#" "...#." "..#.." ".#..."},
    {'\'', "..#.." "..#.." "....." "....." "....." "....." "....."},
    {'"', ".#.#." ".#.#." "....." "....." "....." "....." "....."},
    {'%', "##..#" "##..#" "...#." "..#.." ".#..." "#..##" "#..##"},
    {'*', "....." "#.#.#" ".###." "#####" ".###." "#.#.#" "....."},
    {'|', "..#.." "..#.." "..#.." "..#.." "..#.." "..#.." "..#.."},
    {'#', ".#.#." "#####" ".#.#." ".#.#." ".#.#." "#####" ".#.#."},
};
static const char* g_glyph[128];
static void initFont() { for (size_t i = 0; i < sizeof GLYPHS / sizeof GLYPHS[0]; i++) g_glyph[(int)GLYPHS[i].c] = GLYPHS[i].rows; }

static inline void quad(std::vector<LV>& o, float x0, float y0, float x1, float y1, c3 c, float a) {
    LV v0 = { x0, y0, c.r, c.g, c.b, a }, v1 = { x1, y0, c.r, c.g, c.b, a }, v2_ = { x1, y1, c.r, c.g, c.b, a }, v3 = { x0, y1, c.r, c.g, c.b, a };
    o.push_back(v0); o.push_back(v1); o.push_back(v2_); o.push_back(v0); o.push_back(v2_); o.push_back(v3);
}
static inline void tri(std::vector<LV>& o, v2 a, v2 b, v2 c, c3 col, float al) { LV x = { a.x, a.y, col.r, col.g, col.b, al }, y = { b.x, b.y, col.r, col.g, col.b, al }, z = { c.x, c.y, col.r, col.g, col.b, al }; o.push_back(x); o.push_back(y); o.push_back(z); }
static inline void triG(std::vector<LV>& o, v2 a, c3 ca, float aa, v2 b, c3 cb, float ab, v2 c, c3 cc, float ac) { LV x = { a.x, a.y, ca.r, ca.g, ca.b, aa }, y = { b.x, b.y, cb.r, cb.g, cb.b, ab }, z = { c.x, c.y, cc.r, cc.g, cc.b, ac }; o.push_back(x); o.push_back(y); o.push_back(z); }
static inline void line(std::vector<LV>& o, v2 a, v2 b, float w, c3 c, float al) {
    v2 d = b - a; float L = len(d); if (L < 1e-4f) return; v2 n = perp(d * (1 / L)) * (w * 0.5f);
    tri(o, a + n, b + n, b - n, c, al); tri(o, a + n, b - n, a - n, c, al);
}
static inline void disc(std::vector<LV>& o, v2 c, float r, c3 col, float al, int seg = 28) {
    for (int i = 0; i < seg; i++) { float a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg; tri(o, c, c + dirOf(a0) * r, c + dirOf(a1) * r, col, al); }
}
static inline void glowDisc(std::vector<LV>& o, v2 c, float r, c3 col, int seg = 28) {   // additive soft blob
    for (int i = 0; i < seg; i++) { float a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg; triG(o, c, col, 1, c + dirOf(a0) * r, C(0, 0, 0), 0, c + dirOf(a1) * r, C(0, 0, 0), 0); }
}
static inline void ring(std::vector<LV>& o, v2 c, float r, float w, c3 col, float al, float a0 = 0, float a1 = 2 * PI, int seg = 40) {
    int n = tmax(2, (int)(seg * fabsf(a1 - a0) / (2 * PI)) + 1);
    for (int i = 0; i < n; i++) { float t0 = a0 + (a1 - a0) * i / n, t1 = a0 + (a1 - a0) * (i + 1) / n; v2 d0 = dirOf(t0), d1 = dirOf(t1);
        tri(o, c + d0 * (r - w * 0.5f), c + d0 * (r + w * 0.5f), c + d1 * (r + w * 0.5f), col, al); tri(o, c + d0 * (r - w * 0.5f), c + d1 * (r + w * 0.5f), c + d1 * (r - w * 0.5f), col, al); }
}

static float textW(const char* s, float sc) { int n = (int)strlen(s); return n ? (n * 6 - 1) * sc + tmax(1.0f, floorf(sc * 0.5f)) : 0; }
// align: 0 left, 1 centre, 2 right
static void text(std::vector<LV>& o, float x, float y, float sc, const char* s, c3 col, float al, int align = 0, bool shadow = true) {
    sc = floorf(sc + 0.5f); if (sc < 2) sc = 2; x = floorf(x - (align == 1 ? textW(s, sc) * 0.5f : (align == 2 ? textW(s, sc) : 0))); y = floorf(y);
    float sh = tmax(1.0f, floorf(sc * 0.5f)); c3 wet = mulc(col, C(0.62f, 0.93f, 1.0f)); wet = wet + C(0.0f, 0.04f, 0.1f) * al;
    for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
        float px = x + (pass ? 0 : sc * 0.5f + 1), py = y + (pass ? 0 : sc * 0.5f + 1);
        for (const char* p = s; *p; p++, px += 6 * sc) {
            int ch = (unsigned char)*p; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch >= 128 || !g_glyph[ch]) continue; const char* g = g_glyph[ch];
            for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (g[r * 5 + k] == '#') {
                float dx = r >= 4 ? sh : 0; float X = px + k * sc + dx, Y = py + r * sc;
                if (pass == 0) quad(o, X, Y, X + sc, Y + sc, C(0.0f, 0.01f, 0.03f), al * 0.65f);
                else quad(o, X, Y, X + sc, Y + sc, r >= 4 ? wet : col, al);
            }
        }
    }
}
