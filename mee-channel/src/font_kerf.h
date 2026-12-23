// font_kerf.h - "Kerf", an original typeface for this game. Every letter is made of axe cuts: each stroke starts wide where
// the blade went in and runs out to a point. No curves, because an axe can't make one.
// A stroke is four digits: x and y where the cut starts, x and y where it ends. y 0 is the top, y 8 the baseline.
// Small letters are the capitals, cut smaller. The cuts are baked into a signed distance atlas at startup.
#pragma once
#include "base.h"

enum { IC_DEG = 1, IC_ARROW, IC_AXE, IC_TREE };
struct GlyphDef { int ch; const char* s; };
static const GlyphDef KERF[] = {
    {'A',"3008 3068 1555"},{'B',"0008 0030 3052 5234 3404 3456 5638 3808"},{'C',"6130 3003 0305 0538 3867"},{'D',"0008 0030 3053 5355 5538 3808"},{'E',"0008 0050 0444 0858"},{'F',"0008 0050 0444"},{'G',"6130 3003 0305 0538 3865 6564 6434"},
    {'H',"0008 5058 0454"},{'I',"0008"},{'J',"4046 4628 2806"},{'K',"0008 5004 1358"},{'L',"0008 0848"},{'M',"0008 0035 6035 6068"},{'N',"0008 0058 5058"},{'O',"3003 0305 0538 3865 6563 6330"},{'P',"0008 0030 3052 5234 3404"},{'Q',"3003 0305 0538 3865 6563 6330 3668"},
    {'R',"0008 0030 3052 5234 3404 2458"},{'S',"5120 2002 0256 5638 3807"},{'T',"0060 3038"},{'U',"0005 0538 6065 6538"},{'V',"0038 6038"},{'W',"0028 4028 4068 8068"},{'X',"0058 5008"},{'Y',"0034 6034 3438"},{'Z',"0050 5008 0858"},
    {'0',"2002 0206 0628 4628 4246 2042"},{'1',"2002 2028"},{'2',"0220 2042 4208 0848"},{'3',"0040 4023 2345 4528 2807"},{'4',"3005 0555 4248"},{'5',"0040 0004 0433 3345 4528 2807"},{'6',"4003 0306 0628 2846 4634 3404"},{'7',"0050 5018"},{'8',"2002 0224 2442 4220 2406 0628 2846 4624"},{'9',"2002 0224 2442 4220 4228"},
    {'.',"0808"},{',',"0719"},{':',"0404 0808"},{'!',"0005 0808"},{'?',"0120 2042 4224 2425 2828"},{'-',"0434"},{'+',"0444 2226"},{'/',"4008"},{'%',"5008 1111 4747"},{'\'',"0002"},{'(',"2003 0305 0528"},{')',"0023 2325 2508"},{'=',"0343 0545"},
    {'$',"5120 2002 0256 5638 3807 3009"},{IC_DEG,"1001 0112 1221 2110"},{IC_ARROW,"0464 6442 6446"},{IC_AXE,"5108 3042 4264 3064"},{IC_TREE,"3003 3063 3206 3266 3438"},
};

struct Font {
    static const int CW = 64, CH = 80, COLS = 16, ROWS = 8, AW = CW * COLS, AH = CH * ROWS; static constexpr float U = 5.6f, OX = 1.6f, OY = 2.9f, RNG = 4.4f;
    float adv[128]; std::vector<u8> px;
    void bake() {
        px.assign((size_t)AW * AH, 0); for (float& a : adv) a = 0; adv[' '] = 3.2f; struct Seg { float ax, ay, bx, by; };
        for (const GlyphDef& g : KERF) {
            std::vector<Seg> segs; float mx = 0; for (const char* s = g.s; *s;) { Seg q = { (float)(s[0] - '0'), (float)(s[1] - '0'), (float)(s[2] - '0'), (float)(s[3] - '0') }; mx = tmax(mx, tmax(q.ax, q.bx)); segs.push_back(q); s += 4; while (*s == ' ') s++; }
            adv[g.ch] = mx + 1.95f; int cx = g.ch % COLS * CW, cy = g.ch / COLS * CH;
            for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
                float X = (x + 0.5f) / U - OX, Y = (y + 0.5f) / U - OY, d = 1e9f;
                for (const Seg& q : segs) {
                    float dx = q.bx - q.ax, dy = q.by - q.ay, l2 = dx * dx + dy * dy, l = sqrtf(l2); if (l < 0.1f) { d = tmin(d, (fabsf(X - q.ax) + fabsf(Y - q.ay + 0.1f)) * 0.75f - 0.52f); continue; }
                    // a kerf: flat where the blade went in, a point where it ran out, a little longer than drawn so joints close
                    float t = ((X - q.ax) * dx + (Y - q.ay) * dy) / l, s = fabsf(((X - q.ax) * dy - (Y - q.ay) * dx) / l), e0 = -0.34f, e1 = l + 0.42f, u = clampf((t - e0) / (e1 - e0), 0, 1), hw = lerpf(0.60f, 0.20f, u); d = tmin(d, tmax(s - hw, tmax(e0 - t, t - e1)));
                }
                px[(size_t)(cy + y) * AW + cx + x] = (u8)(clampf(0.5f - d / RNG, 0, 1) * 255 + 0.5f);
            }
        }
    }
    static float cut(char& c) { if (c >= 'a' && c <= 'z') { c -= 32; return 0.80f; } return 1; }
    float width(const char* s, float size, float track = 0) const { float w = 0; for (; *s; s++) { char c = *s; float k = cut(c); w += (adv[(u8)c & 127] + track) * k; } return tmax(0.0f, w - 1.95f) * size / 8; }
};
