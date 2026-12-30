// font.h - "Party Line", this game's own letters: one line of even width with round bends, like the labels on an old switchboard.
// Each letter is written down as the strokes that draw it. They are turned into distances at start-up, so text is sharp at any size.
#pragma once
#include "base.h"

struct Font {
    // the fourth face is typed: rounder, with feet, every letter equally wide
    static const int AW = 2048, AH = 2048, RNG = 7; struct G { short x, y, w, h; float ox, oy, adv; }; G g[4][96]; float cap[4] = { 1, 1, 1, 1 }; std::vector<u8> px; std::string wrong;
    static int faceOf(float sz) { return sz >= 30 ? 0 : sz >= 17 ? 1 : 2; }   // 0 heavy, 1 medium, 2 light
    static int up(int, char c) { int q = (u8)c; return q < 32 || q > 126 ? '?' - 32 : q - 32; }
    // a point is two digits, x and y: 0 the foot of a g, 2 the line, 7 the top of an x, 9 the top of a capital. ; lifts the pen, * is a hard corner, @ closes the loop
    static const char* strokes(char c) {
        switch (c) {
        case 'A': return "02 09 59 52;04 54"; case 'B': return "02 *09 49 46 06;36 56 52 02"; case 'C': return "57 59 09 02 52 54"; case 'D': return "02 *09 59 52 02"; case 'E': return "59 *09 *02 52;06 46"; case 'F': return "59 *09 02;06 46"; case 'G': return "57 59 09 02 52 *55 35"; case 'H': return "02 09;52 59;06 56"; case 'I': return "02 09";
        case 'J': return "49 42 02 04"; case 'K': return "02 09;59 *16 52;06 16"; case 'L': return "09 *02 42"; case 'M': return "02 *09 *35 *69 62"; case 'N': return "02 *09 *52 59"; case 'O': return "@02 09 59 52"; case 'P': return "02 *09 59 55 05"; case 'Q': return "@02 09 59 52;34 61"; case 'R': return "02 *09 59 55 05;25 52";
        case 'S': return "57 59 09 06 56 52 02 04"; case 'T': return "09 69;39 32"; case 'U': return "09 02 52 59"; case 'V': return "09 *32 69"; case 'W': return "09 *12 *36 *52 69"; case 'X': return "02 59;09 52"; case 'Y': return "09 05 65 69;35 32"; case 'Z': return "09 *59 *02 52";
        case 'a': return "07 47 42;45 05 02 42"; case 'b': return "09 *02 42 47 07"; case 'c': return "47 07 02 42"; case 'd': return "49 *42 02 07 47"; case 'e': return "05 *45 47 07 02 42"; case 'f': return "39 19 12;07 37"; case 'g': return "42 02 07 *47 40 00"; case 'h': return "09 02;07 47 42"; case 'i': return "02 07;09 09";
        case 'j': return "27 20 00;29 29"; case 'k': return "09 02;47 *14 42;04 14"; case 'l': return "09 02 22"; case 'm': return "02 *07 37 32;37 67 62"; case 'n': return "02 *07 47 42"; case 'o': return "@02 07 47 42"; case 'p': return "00 *07 47 42 02"; case 'q': return "40 *47 07 02 42"; case 'r': return "02 *07 37";
        case 's': return "47 07 05 45 42 02"; case 't': return "19 12 32;07 37"; case 'u': return "07 02 42;47 42"; case 'v': return "07 *22 47"; case 'w': return "07 02 32 36;32 62 67"; case 'x': return "07 42;02 47"; case 'y': return "07 02 42;47 40 00"; case 'z': return "07 *47 *02 42";
        case '0': return "@02 09 49 42"; case '1': return "07 *29 22"; case '2': return "07 09 49 45 *02 42"; case '3': return "09 49 46 16;36 46 42 02"; case '4': return "29 *04 54;46 42"; case '5': return "49 *09 *06 46 42 02"; case '6': return "49 09 02 42 46 06"; case '7': return "09 *49 12"; case '8': return "@02 06 46 42;@06 09 49 46"; case '9': return "02 42 49 09 05 45";
        case '.': return "02 02"; case ',': return "12 01"; case '\'': return "09 07"; case '"': return "09 07;29 27"; case '!': return "09 05;02 02"; case '?': return "07 09 49 45 25 24;22 22"; case ':': return "03 03;06 06"; case ';': return "13 02;16 16"; case '-': return "05 35"; case '+': return "05 45;23 27"; case '/': return "01 39"; case '(': return "29 07 04 21"; case ')': return "09 27 24 01"; case '=': return "04 44;06 46"; case '%': return "02 49;08 08;43 43"; case '&': return "52 07 09 39 37 04 02 42 55"; case '*': return "05 45;27 23"; case '>': return "03 35 07"; case '<': return "33 05 37";
        } return 0;
    }
    struct Seg { float ax, ay, bx, by; };
    // what the typed face writes differently: letters that would be thin get a wide foot
    static const char* typed(char c) { switch (c) { case 'i': return "17 *27 22;02 42;29 29"; case 'l': return "19 *29 22;02 42"; case 'I': return "09 49;29 22;02 42"; case 'j': return "17 *37 30 00;39 39"; case '1': return "07 *29 22;02 42"; case 'f': return "49 29 22;07 47;02 42"; case 't': return "19 12 42 43;07 47"; case 'r': return "07 *17 12;14 27 47 46;02 32"; case 'm': return "02 *07 27 22;27 47 42"; case 'w': return "07 *12 *26 *32 47"; case 'W': return "09 *12 *26 *32 49"; case 'M': return "02 *09 *25 *49 42"; case 'T': return "08 *09 *49 48;29 22;12 32"; case 'Y': return "09 *25 49;25 22;12 32"; case 'V': return "09 *22 49"; case '\'': return "29 27"; case '.': return "12 12"; case ',': return "12 01"; case ':': return "22 22;26 26"; case '!': return "29 25;22 22"; case '"': return "19 17;39 37"; } return 0; }
    static void trace(const char* s, std::vector<Seg>& out, float& width, bool feet = false) {
        const float RND = feet ? 2.4f : 1.75f; width = 0; while (*s) {
            struct Pt { float x, y; bool hard; }; std::vector<Pt> p; bool loop = false; for (; *s && *s != ';'; s++) { if (*s == '@') loop = true; else if (*s == '*' || (*s >= '0' && *s <= '9')) { bool h = *s == '*'; if (h) s++; p.push_back({ (float)(s[0] - '0'), (float)(s[1] - '0'), h }); width = tmax(width, p.back().x); s++; } } if (*s) s++;
            const int n = (int)p.size(); if (n == 1 || (n == 2 && p[0].x == p[1].x && p[0].y == p[1].y)) { out.push_back({ p[0].x, p[0].y, p[0].x, p[0].y }); continue; } std::vector<Pt> q; auto corner = [&](int i) {
                Pt a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n]; if (b.hard) { q.push_back(b); return; } float la = sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)), lc = sqrtf((c.x - b.x) * (c.x - b.x) + (c.y - b.y) * (c.y - b.y)), r = tmin(RND, tmin(la, lc) * .5f); Pt u = { b.x + (a.x - b.x) / la * r, b.y + (a.y - b.y) / la * r, false }, v = { b.x + (c.x - b.x) / lc * r, b.y + (c.y - b.y) / lc * r, false };
                for (int k = 0; k <= 8; k++) { float t = k / 8.f, w0 = (1 - t) * (1 - t), w1 = 2 * t * (1 - t) * 1.18f, w2 = t * t, w = w0 + w1 + w2; q.push_back({ (u.x * w0 + b.x * w1 + v.x * w2) / w, (u.y * w0 + b.y * w1 + v.y * w2) / w, false }); } };
            if (feet && !loop) for (int e = 0; e < 2; e++) { const Pt a = p[e ? n - 1 : 0], b = p[e ? n - 2 : 1]; if (fabsf(a.x - b.x) > .55f * fabsf(a.y - b.y) || (a.y != 2 && a.y != 9 && a.y != 7 && a.y != 0) || fabsf(a.y - b.y) < 2.5f) continue; if (a.y == 7 && b.y > 7) continue; out.push_back({ a.x - .75f, a.y, a.x + (a.y > 6 && a.x < 2 ? .2f : .75f), a.y }); }
            for (int i = 0; i < n; i++) if (!loop && (i == 0 || i == n - 1)) q.push_back(p[i]); else corner(i); if (loop) q.push_back(q[0]); for (size_t i = 0; i + 1 < q.size(); i++) out.push_back({ q[i].x, q[i].y, q[i + 1].x, q[i + 1].y });
        }
    }
    void bake() {
        px.assign((size_t)AW * AH, 0); memset(g, 0, sizeof g); int x = 0, y = 0, row = 0; static const float U[4] = { 11, 7.5f, 7.5f, 7.5f }, HALF[4] = { .66f, .47f, .35f, .44f };
        for (int s = 0; s < 4; s++) { const float u = U[s], hw = HALF[s]; cap[s] = (7 + 2 * hw) * u; for (int c = 33; c < 127; c++) {
            const char* d = strokes((char)c); G& q = g[s][c - 32]; if (!d) d = strokes('?'); std::vector<Seg> l; float w1; const bool ty = s == 3; if (ty && typed((char)c)) d = typed((char)c); trace(d, l, w1, ty && c != 'm'); if (ty) { const bool dot = c == '.' || c == ','; const float sq = c == 'm' || c == 'w' ? 1.12f : w1 > 4.5f ? 4.4f / w1 : 1.f, mv = dot ? .3f : (6.0f - w1 * sq) * .5f; for (Seg& k : l) { k.ax = k.ax * sq + mv; k.bx = k.bx * sq + mv; } w1 = 6.0f; } const int W = (int)ceilf((w1 + 2 * hw) * u) + 2 * RNG, H = (int)ceilf((9 + 2 * hw) * u) + 2 * RNG; if (x + W > AW) { x = 0; y += row; row = 0; } if (y + H > AH) { wrong = "the sheet of letters is full"; return; }
            for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { float fx = (i + .5f - RNG) / u - hw, fy = 9 + hw - (j + .5f - RNG) / u, best = 1e9f; for (const Seg& k : l) { float dx = k.bx - k.ax, dy = k.by - k.ay, m = dx * dx + dy * dy, t = m > 0 ? clampf(((fx - k.ax) * dx + (fy - k.ay) * dy) / m, 0, 1) : 0, ex = fx - k.ax - dx * t, ey = fy - k.ay - dy * t; best = tmin(best, ex * ex + ey * ey); } px[(size_t)(y + j) * AW + x + i] = (u8)(clampf(.5f - (sqrtf(best) - hw) * u / (2 * RNG), 0, 1) * 255 + .5f); }
            q.x = (short)x; q.y = (short)y; q.w = (short)W; q.h = (short)H; q.ox = .55f * u - RNG; q.oy = (7 + 2 * hw) * u + RNG; q.adv = s == 3 ? (c == '.' || c == ',' ? 3.9f : 6.3f) * u : (w1 + 2 * hw + 1.1f + (s == 2 ? .12f : 0)) * u; x += W; row = tmax(row, H);
        } g[s][0].adv = (s == 3 ? 5.0f : 3.1f) * u; }
    }
    float unit(float size, int face) const { return size * .7f / cap[face]; }   // size: capitals are .7 of it
    float width(const char* s, float size, int face = -1) const { if (face < 0) face = faceOf(size); float w = 0; for (; *s; s++) w += g[face][up(face, *s)].adv; return w * unit(size, face); }
};
