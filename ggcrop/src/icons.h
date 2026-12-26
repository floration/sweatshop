// icons.h - the two icons of ggcrop, drawn in whole pixels with the sixteen Windows colors, and the writer of the .ico files in assets\.
// Only the self test uses this ("icons" in obj\autotest). It writes the .ico files, the next build puts them into the exe.
// Parts are split by '|' and get their own outline: black at the bottom right, dark gray at the top left. "!n" in front: no outline, "!k": all black.
//   R c x0 y0 x1 y1 box    E c x0 y0 x1 y1 disc    Z x0 y0 x1 y1 punches a round hole    L c x y x y.. line    P c x y x y.. filled polygon    X c x y.. pixels
// Colors: k w s d r m y o g e c t b n p v = black white silver gray red maroon yellow olive lime green cyan teal blue navy pink violet; two letters are a checkerboard.
#pragma once
#include "media.h"

// 32 x 32, for the exe and its shortcuts: scissors on a window with a video
static const char kIconApp[] =
    "R s 0 1 27 25;L w 0 24 0 1 27 1;R n 2 3 25 6;R s 23 4 24 5;R s 20 4 21 5;R c 2 8 25 23;E y 4 10 8 14;P g 2 23 2 20 9 15 16 19 25 16 25 23;L e 2 21 9 16 16 20 25 17"
    "|E r 11 22 19 30;Z 14 25 16 27;L w 13 24 15 23|P s 18 23 27 10 28 9 28 13 21 24;L w 19 22 27 11"
    "|E r 22 22 30 30;Z 25 25 27 27;L w 24 24 26 23|P s 23 23 14 10 13 9 13 13 20 24;L w 14 11 22 22;L d 13 13 20 23|!n X k 20 20 21 20 20 21 21 21";

// 16 x 16, for the title bar: only the scissors
static const char* const kIconTitle[16] = {
    "..kk........kk..", "..kwk......kwk..", "..kwsk....kswk..", "...kwsk..kswk...", "....kwskkswk....", ".....kwsswk.....", "......kssk......", "......kddk......",
    "...kkkksskkkk...", "..krrrrkkrrrrk..", ".krrkkrkkrkkrrk.", ".krk..krrk..krk.", ".krk..krrk..krk.", ".krrkkrkkrkkrrk.", "..krrrk..krrrk..", "...kkk....kkk..." };

static const char kIconKeys[] = "kwsdrmyogectbnpv";
static const uint32_t kIconColors[16] = { 0x000000, 0xFFFFFF, 0xC0C0C0, 0x808080, 0xFF0000, 0x800000, 0xFFFF00, 0x808000, 0x00FF00, 0x008000, 0x00FFFF, 0x008080, 0x0000FF, 0x000080, 0xFF00FF, 0x800080 };

struct IconPaint {
    int n; std::vector<uint32_t> cv, ly;                                  // 0 = nothing there
    static uint32_t col(char c) { const char* p = strchr(kIconKeys, c); return 0xFF000000u | kIconColors[p && *p ? p - kIconKeys : 0]; }
    void set(int x, int y, const std::string& c) { if (x >= 0 && y >= 0 && x < n && y < n) ly[(size_t)y * n + x] = c.empty() ? 0 : col(c[c.size() > 1 ? (x + y) & 1 : 0]); }
    void line(int x0, int y0, int x1, int y1, const std::string& c) {
        int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
        for (;;) { set(x0, y0, c); if (x0 == x1 && y0 == y1) return; int q = 2 * e; if (q >= dy) { e += dy; x0 += sx; } if (q <= dx) { e += dx; y0 += sy; } }
    }
    void disc(int a, int e, int b, int f, const std::string& c) {
        float cx = (a + b) / 2.f, cy = (e + f) / 2.f, rx = (b - a + 1) / 2.f, ry = (f - e + 1) / 2.f;
        for (int y = e; y <= f; y++) for (int x = a; x <= b; x++) { float u = (x - cx) / rx, v = (y - cy) / ry; if (u * u + v * v <= 1.f) set(x, y, c); }
    }
    void poly(const std::vector<int>& v, const std::string& c) {
        int m = (int)v.size() / 2;
        for (int y = 0; y < n; y++) {
            std::vector<float> h; for (int i = 0; i < m; i++) { int j = (i + 1) % m, ya = v[i * 2 + 1], yb = v[j * 2 + 1]; if ((ya <= y) != (yb <= y)) h.push_back(v[i * 2] + (float)(y - ya) * (v[j * 2] - v[i * 2]) / (yb - ya)); }
            std::sort(h.begin(), h.end()); for (size_t i = 0; i + 1 < h.size(); i += 2) for (int x = (int)ceilf(h[i]); x <= (int)floorf(h[i + 1]); x++) set(x, y, c);
        }
        for (int i = 0; i < m; i++) { int j = (i + 1) % m; line(v[i * 2], v[i * 2 + 1], v[j * 2], v[j * 2 + 1], c); }
    }
    static std::vector<std::string> split(const std::string& s, char by) { std::vector<std::string> o; std::string c; for (char k : s) if (k == by) { if (!c.empty()) o.push_back(c); c.clear(); } else c += k; if (!c.empty()) o.push_back(c); return o; }
    std::vector<uint32_t> draw(const char* art, int size) {
        n = size; cv.assign((size_t)n * n, 0);
        for (std::string part : split(art, '|')) {
            char edge = 0; if (part[0] == '!') { edge = part[1]; part = part.substr(3); }
            ly.assign((size_t)n * n, 0);
            for (auto& o : split(part, ';')) {
                auto a = split(o, ' '); char op = a[0][0]; std::string c = op == 'Z' ? "" : a[1];
                std::vector<int> v; for (size_t i = op == 'Z' ? 1 : 2; i < a.size(); i++) v.push_back(atoi(a[i].c_str()));
                if (op == 'R') { for (int y = v[1]; y <= v[3]; y++) for (int x = v[0]; x <= v[2]; x++) set(x, y, c); }
                if (op == 'E' || op == 'Z') disc(v[0], v[1], v[2], v[3], c);
                if (op == 'L') for (size_t i = 0; i + 3 < v.size(); i += 2) line(v[i], v[i + 1], v[i + 2], v[i + 3], c);
                if (op == 'P') poly(v, c);
                if (op == 'X') for (size_t i = 0; i + 1 < v.size(); i += 2) set(v[i], v[i + 1], c);
            }
            auto on = [&](int x, int y) { return x >= 0 && y >= 0 && x < n && y < n && ly[(size_t)y * n + x]; };
            for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
                if (on(x, y)) cv[(size_t)y * n + x] = ly[(size_t)y * n + x];
                else if (edge != 'n') { bool lu = on(x - 1, y) || on(x, y - 1), rd = on(x + 1, y) || on(x, y + 1); if (lu || rd) cv[(size_t)y * n + x] = col(lu || edge == 'k' ? 'k' : 'd'); }
            }
        }
        return cv;
    }
};

static std::vector<uint32_t> iconApp() { IconPaint p; return p.draw(kIconApp, 32); }
static std::vector<uint32_t> iconTitle() { std::vector<uint32_t> o(256); for (int i = 0; i < 256; i++) if (kIconTitle[i / 16][i % 16] != '.') o[i] = IconPaint::col(kIconTitle[i / 16][i % 16]); return o; }

// one .ico with several sizes, 4 bits per pixel. Windows would blur a size that is missing, so each one holds the picture in whole multiples, centered.
struct IconSize { const std::vector<uint32_t>* art; int from, size; };
static Bytes icoFile(const std::vector<IconSize>& sizes) {
    Bytes head, body; auto le = [](Bytes& f, uint32_t v, int n) { for (int i = 0; i < n; i++) f.push_back((uint8_t)(v >> 8 * i)); };
    le(head, 0, 2); le(head, 1, 2); le(head, (uint32_t)sizes.size(), 2);
    for (auto& s : sizes) {
        int n = s.size, z = n / s.from, at = (n - z * s.from) / 2, row = (n * 4 + 31) / 32 * 4, mask = (n + 31) / 32 * 4; size_t start = body.size();
        auto px = [&](int x, int y) -> uint32_t { x -= at; y -= at; return x < 0 || y < 0 || x >= z * s.from || y >= z * s.from ? 0 : (*s.art)[(size_t)(y / z) * s.from + x / z]; };
        le(body, 40, 4); le(body, n, 4); le(body, n * 2, 4); le(body, 1, 2); le(body, 4, 2); le(body, 0, 4); le(body, (row + mask) * n, 4); for (int i = 0; i < 4; i++) le(body, 0, 4);
        for (uint32_t c : kIconColors) le(body, c, 4);
        for (int y = n - 1; y >= 0; y--) { Bytes r(row, 0); for (int x = 0; x < n; x++) if (uint32_t c = px(x, y)) r[x / 2] |= (uint8_t)((std::find(kIconColors, kIconColors + 16, c & 0xFFFFFF) - kIconColors) << (x & 1 ? 0 : 4)); body.insert(body.end(), r.begin(), r.end()); }
        for (int y = n - 1; y >= 0; y--) { Bytes r(mask, 0); for (int x = 0; x < n; x++) if (!px(x, y)) r[x / 8] |= (uint8_t)(0x80 >> (x & 7)); body.insert(body.end(), r.begin(), r.end()); }
        head.push_back((uint8_t)n); head.push_back((uint8_t)n); head.push_back(16); head.push_back(0); le(head, 1, 2); le(head, 4, 2); le(head, (uint32_t)(body.size() - start), 4); le(head, (uint32_t)(6 + 16 * sizes.size() + start), 4);
    }
    head.insert(head.end(), body.begin(), body.end()); return head;
}
