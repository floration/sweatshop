// font_meniscus.h - "Meniscus", an original typeface for this game. Every glyph is one or more pen strokes given as grid
// points (two characters each: x, then y; a = 10). Corners flow round like liquid unless a point is marked '!' (sharp).
// A trailing '*' closes the stroke. Cap height runs from y 0 to y 8, small letters from y 3, tails to y a.
// The strokes are baked into a distance-field atlas at startup, so any size, weight or glow comes from the shader.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
enum { IC_DROP = 1, IC_FLASK, IC_SNOW, IC_INGOT, IC_CUP, IC_SLIDERS, IC_POWER, IC_LOCK, IC_PLAY, IC_MAGNET, IC_WARP, IC_CRACK, IC_CLOCK, IC_GEM, IC_FLAME, IC_STAR, IC_PENCIL };
static const GlyphDef MENISCUS[] = {
    {'A',"08005058 0555"},{'B',"!00404404 045458!08!00"},{'C',"50000858"},{'D',"!005058!08!00"},{'E',"50000858 0444"},{'F',"500008 0444"},{'G',"500008585434"},{'H',"0008 5058 0454"},
    {'I',"0008"},{'J',"40480806"},{'K',"0008 50!0458"},{'L',"000848"},{'M',"08006068 3038"},{'N',"08!00!5850"},{'O',"00505808*"},{'P',"!08!00505404"},{'Q',"00505808* 3669"},{'R',"!08!00505404 !3458"},
    {'S',"500004545808"},{'T',"0060 3038"},{'U',"00085850"},{'V',"00!3860"},{'W',"00086860 3238"},{'X',"0058 5008"},{'Y',"00!3460 3438"},{'Z',"00!50!0858"},
    {'a',"134348080545"},{'b',"0008484303"},{'c',"43030848"},{'d',"4048080343"},{'e',"054543030848"},{'f',"301018 0333"},{'g',"43030848 434a0a"},{'h',"0008 034348"},{'i',"0308 0101"},{'j',"131a0a 1111"},
    {'k',"0008 43!0548"},{'l',"000818"},{'m',"08036368 3338"},{'n',"08034348"},{'o',"03434808*"},{'p',"0a03434808"},{'q',"4a43030848"},{'r',"080333"},{'s',"430305454808"},{'t',"101838 0333"},
    {'u',"03084843 4348"},{'v',"03!2843"},{'w',"03086863 3438"},{'x',"0348 4308"},{'y',"03084843 434a0a"},{'z',"03!43!0848"},
    {'0',"00404808*"},{'1',"02!2028"},{'2',"005054040858"},{'3',"00505808 1454"},{'4',"000454 5058"},{'5',"50!00!04545808"},{'6',"500008585404"},{'7',"00!5018"},{'8',"10404414* 04545808*"},{'9',"540400505808"},
    {'.',"0808"},{',',"1809"},{':',"0404 0808"},{'!',"0005 0808"},{'?',"0050542425 2828"},{'-',"0535"},{'+',"0545 2347"},{'/',"0840"},{'%',"1860 00202303* 55777858*"},{'(',"10010718"},{')',"00111708"},{'\'',"0002"},{'=',"0343 0646"},
    {IC_DROP,"!4015187875*"},{IC_FLASK,"2060 303308785350 1666"},{IC_SNOW,"4048 1276 7216"},{IC_INGOT,"!23!63!88!08* 3050"},{IC_CUP,"!20!606525* 21010424 61818464 4548 2868"},{IC_SLIDERS,"0181 0484 0787 2022 6365 3638"},{IC_POWER,"311118787151 4044"},{IC_LOCK,"!14!74!78!18* 24206064"},{IC_PLAY,"!10!74!18*"},
    {IC_MAGNET,"10187870 0222 6282"},{IC_WARP,"10707818* 32525636*"},{IC_CRACK,"!00!80!88!08* !40!33!54!38"},{IC_CLOCK,"00808808* 42!4464"},
    {IC_GEM,"!20!60!83!48!03* 0383"},{IC_FLAME,"!40637658381633*"},{IC_STAR,"!40!53!84!55!48!35!04!33*"},{IC_PENCIL,"!60!82!28!08!06* 4264"},
};

struct Font {
    static const int CW = 64, CH = 80, COLS = 16, ROWS = 8, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 5, OX = 2.4f, OY = 3.5f, RNG = 2.2f;
    float adv[128]; std::vector<u8> px;
    struct P2 { float x, y; }; struct Seg { P2 a, b; };
    static int hexv(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    void bake() {
        px.assign(AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = 3.4f;
        for (const GlyphDef& g : MENISCUS) {
            std::vector<Seg> segs; float mx = 0; const char* s = g.s;
            while (*s) {
                std::vector<P2> p; std::vector<bool> sharp; bool closed = false;
                while (*s && *s != ' ') { if (*s == '*') { closed = true; s++; continue; } bool sh = *s == '!'; if (sh) s++; P2 q = { (float)hexv(s[0]), (float)hexv(s[1]) }; s += 2; p.push_back(q); sharp.push_back(sh); mx = tmax(mx, q.x); }
                while (*s == ' ') s++;
                int n = (int)p.size(); std::vector<P2> o;
                for (int i = 0; i < n; i++) {
                    if ((!closed && (i == 0 || i == n - 1)) || sharp[i]) { o.push_back(p[i]); continue; }
                    P2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n]; float la = hypotf(a.x - b.x, a.y - b.y), lc = hypotf(c.x - b.x, c.y - b.y), r = tmin(2.3f, tmin(la, lc) * 0.5f); if (r < 0.01f) { o.push_back(b); continue; }
                    P2 s0 = { b.x + (a.x - b.x) / la * r, b.y + (a.y - b.y) / la * r }, s1 = { b.x + (c.x - b.x) / lc * r, b.y + (c.y - b.y) / lc * r };
                    // a corner that sits between a quadratic curve and a true arc: a cubic with handles at 0.6
                    for (int k = 0; k <= 8; k++) { float t = k / 8.0f, u = 1 - t; const float h = 0.6f; P2 h0 = { lerpf(s0.x, b.x, h), lerpf(s0.y, b.y, h) }, h1 = { lerpf(s1.x, b.x, h), lerpf(s1.y, b.y, h) }; P2 q = { u * u * u * s0.x + 3 * u * u * t * h0.x + 3 * u * t * t * h1.x + t * t * t * s1.x, u * u * u * s0.y + 3 * u * u * t * h0.y + 3 * u * t * t * h1.y + t * t * t * s1.y }; o.push_back(q); }
                }
                if (closed) o.push_back(o[0]); if (o.size() == 1) o.push_back(o[0]);
                for (size_t i = 0; i + 1 < o.size(); i++) { Seg q = { o[i], o[i + 1] }; segs.push_back(q); }
            }
            adv[g.ch] = mx + 2.1f; int cx = g.ch % COLS * CW, cy = g.ch / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
                float X = (x + 0.5f) / U - OX, Y = (y + 0.5f) / U - OY, d = 1e9f;
                for (const Seg& q : segs) { float dx = q.b.x - q.a.x, dy = q.b.y - q.a.y, l = dx * dx + dy * dy, t = l > 1e-9f ? clampf(((X - q.a.x) * dx + (Y - q.a.y) * dy) / l, 0, 1) : 0, ex = X - q.a.x - dx * t, ey = Y - q.a.y - dy * t; d = tmin(d, ex * ex + ey * ey); }
                px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(1 - sqrtf(d) / RNG, 0, 1) * 255 + 0.5f);
            }
        }
    }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[(u8)*s & 127]; return tmax(0.0f, w - 2.1f) * size / 8; }
};
