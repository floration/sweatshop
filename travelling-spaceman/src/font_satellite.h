// font_satellite.h - "Satellite", an original typeface for this game, after the signs on motels, diners and car washes of the space age.
// Every glyph is a few brush strokes that start fat and run out thin; crossbars hang low and shoot past their stems.
// Points are two characters, x then y. Corners bend unless a point is marked '!'. A trailing '*' closes the stroke (and keeps it even).
// Capitals run from y 0 to y 8, small letters from y 3, tails to y a.
#pragma once
#include "base.h"

struct GlyphDef { int ch; const char* s; };
static const GlyphDef SATELLITE[] = {
    {'A',"3008 3068 1686"},{'B',"!00!08685505 00504505"},{'C',"60000868"},{'D',"!00!086860*"},{'E',"60000868 0565"},{'F',"600008 0565"},{'G',"60000868 686535"},{'H',"0008 6058 0575"},
    {'I',"0008"},{'J',"50580806"},{'K',"0008 60!0568"},{'L',"000868"},{'M',"1008 10!4590 9098"},{'N',"08!00!68!60"},{'O',"10607808*"},{'P',"0008 00606505"},{'Q',"10607808* 4589"},{'R',"0008 00606505 3568"},
    {'S',"600005656808"},{'T',"0080 4038"},{'U',"00086860"},{'V',"00!3860"},{'W',"00!28!42!68!90"},{'X',"0068 6008"},{'Y',"00!3560 3538"},{'Z',"00!60!0868"},
    {'a',"43030848 4348"},{'b',"0008 03434808"},{'c',"43030848"},{'d',"5048 43030848"},{'e',"055553030858"},{'f',"401018 0434"},{'g',"43030848 434a0a"},{'h',"0008 05034348"},{'i',"0308 1010"},{'j',"131a0a 2020"},
    {'k',"0008 43!0548"},{'l',"000818"},{'m',"0308 05033338 35336368"},{'n',"0308 05034348"},{'o',"03434808*"},{'p',"030a 03434808"},{'q',"434a 43030848"},{'r',"0308 050333"},{'s',"430305454808"},{'t',"101838 0434"},
    {'u',"03084843 4348"},{'v',"03!2843"},{'w',"03!18!33!58!73"},{'x',"0348 4308"},{'y',"03!2643 431a"},{'z',"03!43!0848"},
    {'0',"10505808*"},{'1',"02!2028"},{'2',"02005055!0858"},{'3',"00!50!24545808"},{'4',"40!0666 4448"},{'5',"50!00!04545808"},{'6',"500008585504"},{'7',"00!5018"},{'8',"10404414* 04545808*"},{'9',"540400505808"},
    {'.',"0808"},{',',"1809"},{':',"0404 0808"},{';',"1414 1809"},{'!',"1005 0808"},{'?',"0050542425 2828"},{'-',"0535"},{'+',"0545 2327"},{'/',"0840"},{'%',"1860 00202303* 55777858*"},{'(',"10010718"},{')',"00111708"},{'\'',"0002"},{'"',"0002 2022"},{'=',"0444 0646"},{'>',"02!3507"},{'<',"32!0537"},
};

struct Font {
    static const int CW = 72, CH = 80, COLS = 14, ROWS = 8, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 5, OX = 2.2f, OY = 3.2f, RNG = 1.8f;
    float adv[128]; std::vector<u8> px; struct P2 { float x, y; }; struct Seg { P2 a, b; float ra, rb; };
    static int hexv(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
    static int slot(int ch) { return (ch - 32) % (COLS * ROWS); }
    void bake() {
        px.assign((size_t)AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = 3.6f;
        for (const GlyphDef& g : SATELLITE) {
            std::vector<Seg> segs; float mx = 0; std::vector<std::string> strokes; std::string cur; for (const char* s = g.s;; s++) { if (*s == ' ' || !*s) { if (!cur.empty()) strokes.push_back(cur); cur.clear(); if (!*s) break; } else cur += *s; }
            for (const std::string& st : strokes) {
                std::vector<P2> p; std::vector<bool> sharp; bool closed = false; for (size_t i = 0; i < st.size();) { if (st[i] == '*') { closed = true; i++; continue; } bool sh = st[i] == '!'; if (sh) i++; if (i + 1 >= st.size()) break; P2 q = { (float)hexv(st[i]), (float)hexv(st[i + 1]) }; i += 2; p.push_back(q); sharp.push_back(sh); mx = tmax(mx, q.x); }
                const int n = (int)p.size(); std::vector<P2> o;
                for (int i = 0; i < n; i++) {
                    if ((!closed && (i == 0 || i == n - 1)) || sharp[i]) { o.push_back(p[i]); continue; }
                    P2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n]; float la = hypotf(a.x - b.x, a.y - b.y), lc = hypotf(c.x - b.x, c.y - b.y), r = tmin(2.6f, tmin(la, lc) * 0.5f); if (r < 0.01f) { o.push_back(b); continue; }
                    P2 s0 = { b.x + (a.x - b.x) / la * r, b.y + (a.y - b.y) / la * r }, s1 = { b.x + (c.x - b.x) / lc * r, b.y + (c.y - b.y) / lc * r };
                    for (int k = 0; k <= 8; k++) { float t = k / 8.0f, u = 1 - t; P2 q = { u * u * s0.x + 2 * u * t * b.x + t * t * s1.x, u * u * s0.y + 2 * u * t * b.y + t * t * s1.y }; o.push_back(q); }
                }
                if (closed) o.push_back(o[0]); if (o.size() == 1) o.push_back(o[0]); float tot = 0, at = 0; for (size_t i = 0; i + 1 < o.size(); i++) tot += hypotf(o[i + 1].x - o[i].x, o[i + 1].y - o[i].y);
                auto wid = [&](float t) { if (closed) return 0.70f; if (tot < 0.1f) return 0.92f; return lerpf(0.94f, 0.46f, t * t * (1.6f - 0.6f * t)); }; for (size_t i = 0; i + 1 < o.size(); i++) { float l = hypotf(o[i + 1].x - o[i].x, o[i + 1].y - o[i].y), a = tot > 0 ? at / tot : 0; at += l; Seg q = { o[i], o[i + 1], wid(a), wid(tot > 0 ? at / tot : 0) }; segs.push_back(q); }
            }
            adv[g.ch] = mx + 2.15f; const int s = slot(g.ch), cx = s % COLS * CW, cy = s / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
                float X = (x + 0.5f) / U - OX, Y = (y + 0.5f) / U - OY, v = -9;
                for (const Seg& q : segs) { float dx = q.b.x - q.a.x, dy = q.b.y - q.a.y, l = dx * dx + dy * dy, t = l > 1e-9f ? clampf(((X - q.a.x) * dx + (Y - q.a.y) * dy) / l, 0, 1) : 0, ex = X - q.a.x - dx * t, ey = Y - q.a.y - dy * t; v = tmax(v, lerpf(q.ra, q.rb, t) - sqrtf(ex * ex + ey * ey)); }
                px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(0.5f + v / (2 * RNG), 0, 1) * 255 + 0.5f);
            }
        }
    }
    float width(const char* s, float size) const { float w = 0; for (; *s; s++) w += adv[(u8)*s & 127]; return tmax(0.0f, w - 2.15f) * size / 8; }
};
