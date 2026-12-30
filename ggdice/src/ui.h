// ui.h - what every theme is built from: a canvas with rough ink strokes, a pixel font, mouse and typing.
// How things look and where they stand is up to the theme (alchemy.h is the first one).
#pragma once
#include "art.h"

static const u8 FONT_TTF[] = {
#include "font_alkhemikal.inc"
};
static constexpr u32 rgb(u32 h, u32 a = 255) { return (h >> 16 & 255) | (h & 0xFF00) | (h & 255) << 16 | a << 24; }   // 0xRRGGBB to memory order
static u32 mixc(u32 a, u32 b, float t) { u32 o = 0; for (int s = 0; s < 24; s += 8) o |= (u32)(lerpf((float)(a >> s & 255), (float)(b >> s & 255), sat(t)) + .5f) << s; return o; }
static float luma(u32 c) { return ((c >> 16 & 255) * .3f + (c >> 8 & 255) * .59f + (c & 255) * .11f) / 255; }
static u32 hsvc(float h, float s, float v) { h = fractf(h) * 6; auto q = [&](float n) { float t = fmodf(n + h, 6.f); return v - v * s * std::max(0.f, std::min(std::min(t, 4 - t), 1.f)); }; return (u32)(q(5) * 255 + .5f) << 16 | (u32)(q(3) * 255 + .5f) << 8 | (u32)(q(1) * 255 + .5f); }
static void toHsv(u32 c, float& h, float& s, float& v) { float r = (c >> 16 & 255) / 255.f, g = (c >> 8 & 255) / 255.f, b = (c & 255) / 255.f, mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn; v = mx; s = mx > 0 ? d / mx : 0; if (d > 1e-5f) h = fractf((mx == r ? (g - b) / d : mx == g ? 2 + (b - r) / d : 4 + (r - g) / d) / 6); }

static std::string ttfFace(const u8* d, size_t N) {   // family name out of a font file
    auto b16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto b32 = [&](size_t o) { return b16(o) << 16 | b16(o + 2); }; std::wstring face; u32 nt = b16(4);
    for (u32 i = 0; i < nt; i++) { size_t r = 12 + 16 * (size_t)i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue; size_t t = b32(r + 8); u32 cnt = b16(t + 2), so = b16(t + 4); for (u32 k = 0; k < cnt; k++) { size_t e = t + 6 + 12 * (size_t)k; u32 plat = b16(e), nid = b16(e + 6), ln = b16(e + 8); size_t s = t + so + b16(e + 10); if (nid != 1 || s + ln > N || (plat != 3 && !face.empty())) continue; face.clear(); if (plat == 1) for (u32 q = 0; q < ln; q++) face.push_back(d[s + q]); else for (u32 q = 0; q + 1 < ln; q += 2) face.push_back((wchar_t)b16(s + q)); } }
    return narrow(face);
}
struct PixFont { bool ok = false; int top = 3, cap = 9, adv[95] = {}; u32 rows[95][28] = {}; } g_pf;   // Alkhemikal, 16 pixels, no smoothing
static bool loadPixFont() {
    std::string face = ttfFace(FONT_TTF, sizeof FONT_TTF); DWORD nf = 0; if (face.empty() || !AddFontMemResourceEx((void*)FONT_TTF, sizeof FONT_TTF, 0, &nf)) return false;
    HFONT f = CreateFontW(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, widen(face).c_str()); HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 32; bi.bmiHeader.biHeight = -32; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!f || !bm) return false;
    HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT); const u32* p = (const u32*)bits; int top = 99, low = 0;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 32 * 32 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); int right = 0; for (int y = 0; y < 28; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (p[y * 32 + x] & 0xFF00) { m |= 1u << x; right = std::max(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'E' - 32 && m) { top = std::min(top, y); low = y; } } g_pf.adv[c] = std::max((int)sz.cx, right ? right + 1 : 0); }
    g_pf.top = top < 28 ? top : 3; g_pf.cap = std::max(5, low - g_pf.top + 1); g_pf.ok = top < 28;
    // three signs that are easy to misread this small (T as C, 7 as T, 8 as S), drawn again in the same hand
    static const struct { char c; const char* r[10]; } FIX[3] = { { 'T', { "########", "#..##..#", "...##", "...##", "...##", "...##", "...##", "...##", "...##", "..####" } }, { '7', { "######", "#...##", "....##", "...##", "...##", "..##", "..##", ".##", ".##", ".##" } }, { '8', { "..###", ".#..##", "##..##", ".##.#", "..###", ".#.###", "##..##", "##..##", "##..#", ".###" } } };
    for (auto& f1 : FIX) { int c = f1.c - 32, wide = 0; memset(g_pf.rows[c], 0, sizeof g_pf.rows[c]); for (int y = 0; y < 10; y++) for (int x = 0; f1.r[y][x]; x++) if (f1.r[y][x] == '#') { g_pf.rows[c][std::min(27, g_pf.top + y)] |= 1u << x; wide = std::max(wide, x + 1); } g_pf.adv[c] = wide + 1; }
    SelectObject(dc, ob); SelectObject(dc, of); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); return g_pf.ok;
}
struct Input { int mx = 0, my = 0, wheel = 0; bool down = false, press = false, release = false, rdown = false, rpress = false, shift = false, ctrl = false; std::vector<int> keys; std::string chars; bool key(int k) const { return std::find(keys.begin(), keys.end(), k) != keys.end(); } };

static float g_grain[64 * 64];   // smooth noise, -1 to 1: how a stroke of ink swells and thins
static void makeGrain() { for (int i = 0; i < 64 * 64; i++) g_grain[i] = hashf(i, 17, 3) * 2 - 1; }
static float grain(float x, float y) { int ix = (int)floorf(x), iy = (int)floorf(y); x -= ix; y -= iy; auto g = [&](int i, int j) { return g_grain[((iy + j) & 63) * 64 + ((ix + i) & 63)]; }; return lerpf(lerpf(g(0, 0), g(1, 0), x), lerpf(g(0, 1), g(1, 1), x), y); }
static float segDist(float x, float y, float x0, float y0, float x1, float y1) { float dx = x1 - x0, dy = y1 - y0, l = dx * dx + dy * dy, t = l > 0 ? sat(((x - x0) * dx + (y - y0) * dy) / l) : 0; return len2(x - x0 - dx * t, y - y0 - dy * t); }

struct UI {
    std::vector<u32> px; int w = 0, h = 0; Input in; int active = 0, focus = 0; bool blocked = false, modal = false; std::vector<RECT> panels; RECT hole = {}; std::string tip; float jag = .3f;   // hole: where the dice show. jag: how rough the ink is
    int pop = 0, popId = 0, popX = 0, popY = 0, popW = 0, popAge = 0, popCur = 0, popRes = -1, resId = 0; std::vector<std::string> popItems; float hsv[3] = {}; u32 popCol = 0; RECT popBox = {};   // pop: 1 list, 2 color
    std::map<std::string, POINT> spots; bool note = false; void spot(const std::string& n, int x, int y) { if (note) spots[n] = { x, y }; }   // the self test finds things to click by name
    void begin(int W, int H) { if (w != W || h != H) { w = W; h = H; px.assign((size_t)W * H, 0); } panels.clear(); tip.clear(); if (note) spots.clear(); blocked = pop != 0 || modal; if (!in.down && !in.release) active = 0; }

    // ---- canvas ----
    void dot(int x, int y, u32 c, float a) {   // c 0xRRGGBB over what is there
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return; u32& d = px[(size_t)y * w + x]; if (a >= .999f) { d = rgb(c); return; } float da = (d >> 24) / 255.f, oa = a + da * (1 - a); u32 o = (u32)(oa * 255 + .5f) << 24; for (int s = 0; s < 3; s++) { float sc = (float)(c >> (16 - s * 8) & 255), dc = (float)(d >> (s * 8) & 255); o |= (u32)((sc * a + dc * da * (1 - a)) / oa + .5f) << (s * 8); } d = o;
    }
    void rect(int x, int y, int rw, int rh, u32 c, float a = 1) { for (int j = 0; j < rh; j++) for (int i = 0; i < rw; i++) dot(x + i, y + j, c, a); }
    template <class F> void shape(float x0, float y0, float x1, float y1, u32 c, float a, F dist) {   // dist: below zero is inside
        int ax = std::max(0, (int)floorf(x0 - 1.5f)), ay = std::max(0, (int)floorf(y0 - 1.5f)), bx = std::min(w - 1, (int)ceilf(x1 + 1.5f)), by = std::min(h - 1, (int)ceilf(y1 + 1.5f));
        for (int y = ay; y <= by; y++) for (int x = ax; x <= bx; x++) { float d = dist(x + .5f, y + .5f); if (d > 1.2f) continue; if (jag > 0) d += grain(x * .37f, y * .37f) * jag; float v = sat(.5f - d); if (v > 0) dot(x, y, c, a * v); }
    }
    void line(float x0, float y0, float x1, float y1, float lw, u32 c, float a = 1) { float r = lw / 2; shape(std::min(x0, x1) - r, std::min(y0, y1) - r, std::max(x0, x1) + r, std::max(y0, y1) + r, c, a, [&](float x, float y) { return segDist(x, y, x0, y0, x1, y1) - r; }); }
    void disc(float cx, float cy, float r, u32 c, float a = 1) { shape(cx - r, cy - r, cx + r, cy + r, c, a, [&](float x, float y) { return len2(x - cx, y - cy) - r; }); }
    void ring(float cx, float cy, float r, float lw, u32 c, float a = 1) { float q = r + lw / 2; shape(cx - q, cy - q, cx + q, cy + q, c, a, [&](float x, float y) { return fabsf(len2(x - cx, y - cy) - r) - lw / 2; }); }
    void fill(const std::vector<float>& p, u32 c, float a = 1) {   // any closed polygon, x y x y
        int n = (int)p.size() / 2; if (n < 3) return; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (int i = 0; i < n; i++) { x0 = std::min(x0, p[i * 2]); x1 = std::max(x1, p[i * 2]); y0 = std::min(y0, p[i * 2 + 1]); y1 = std::max(y1, p[i * 2 + 1]); }
        shape(x0, y0, x1, y1, c, a, [&](float x, float y) { float d = 1e9f; bool in_ = false; for (int i = 0, j = n - 1; i < n; j = i++) { float ax = p[i * 2], ay = p[i * 2 + 1], bx = p[j * 2], by = p[j * 2 + 1]; d = std::min(d, segDist(x, y, ax, ay, bx, by)); if ((ay > y) != (by > y) && x < (bx - ax) * (y - ay) / (by - ay) + ax) in_ = !in_; } return in_ ? -d : d; });
    }
    // small drawings, 100 units across: L line, B bezier (start, then triplets), O ring, D disc, P filled polygon, T thick stroke (x y x y width). - in front: paper color, # in front: fill color
    void glyph(const char* p, float cx, float cy, float s, float lw, u32 ink, u32 paper, u32 tint = 0, bool flip = false) {
        float k = s / 100; auto X = [&](float x) { return cx + (flip ? 50 - x : x - 50) * k; }; auto Y = [&](float y) { return cy + (y - 50) * k; };
        while (*p) {
            while (*p == ' ') p++; u32 c = ink; if (*p == '-' ) { c = paper; p++; } else if (*p == '#') { c = tint; p++; } char t = *p; if (!t) break; p++; float v[64]; int n = 0; for (;;) { while (*p == ' ') p++; if (!isdigit((u8)*p)) break; char* e; float q = strtof(p, &e); p = e; if (n < 64) v[n++] = q; }
            if (t == 'L') for (int i = 0; i + 3 < n; i += 2) line(X(v[i]), Y(v[i + 1]), X(v[i + 2]), Y(v[i + 3]), lw, c);
            if (t == 'T' && n == 5) line(X(v[0]), Y(v[1]), X(v[2]), Y(v[3]), v[4] * k, c); if (t == 'O' && n == 3) ring(X(v[0]), Y(v[1]), v[2] * k, lw, c); if (t == 'D' && n == 3) disc(X(v[0]), Y(v[1]), v[2] * k, c);
            if (t == 'P') { std::vector<float> q; for (int i = 0; i + 1 < n; i += 2) { q.push_back(X(v[i])); q.push_back(Y(v[i + 1])); } fill(q, c); }
            if (t == 'B') for (int i = 0; i + 7 < n; i += 6) { int m = std::max(4, (int)(s / 6)); float ox = v[i], oy = v[i + 1]; for (int j = 1; j <= m; j++) { float u = j / (float)m, z = 1 - u, b0 = z * z * z, b1 = 3 * z * z * u, b2 = 3 * z * u * u, b3 = u * u * u, nx = v[i] * b0 + v[i + 2] * b1 + v[i + 4] * b2 + v[i + 6] * b3, ny = v[i + 1] * b0 + v[i + 3] * b1 + v[i + 5] * b2 + v[i + 7] * b3; line(X(ox), Y(oy), X(nx), Y(ny), lw, c); ox = nx; oy = ny; } }
        }
    }
    void blit(const UI& s, int x, int y, float a = 1) { for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) if (u32 q = s.px[(size_t)j * s.w + i]) if (q >> 24) dot(x + i, y + j, (q & 255) << 16 | (q & 0xFF00) | (q >> 16 & 255), (q >> 24) / 255.f * a); }

    // ---- letters ----
    static int textW(const char* s, int k = 1) { int n = 0; for (; *s; s++) { int c = (u8)*s - 32; if (c >= 0 && c < 95) n += g_pf.adv[c]; } return n > 0 ? (n - 1) * k : 0; }
    int text(int x, int y, const char* s, u32 c, int maxW = 9999, int k = 1) { int x0 = x; for (; *s; s++) { int g = (u8)*s - 32; if (g < 0 || g >= 95) continue; if (x + g_pf.adv[g] * k - x0 > maxW + k) break; for (int j = 0; j < 28; j++) if (u32 m = g_pf.rows[g][j]) for (int i = 0; i < 32; i++) if (m >> i & 1) for (int q = 0; q < k * k; q++) dot(x + i * k + q % k, y + (j - g_pf.top) * k + q / k, c, 1); x += g_pf.adv[g] * k; } return x; }   // y: top of the capitals
    void textC(int cx, int y, const char* s, u32 c, int k = 1, int maxW = 9999) { int t = std::min(maxW, textW(s, k)); text(cx - t / 2, y, s, c, maxW, k); }
    void ringText(float cx, float cy, float r, const char* s, u32 c, float a0, float span) {   // letters standing on a circle, clockwise from a0, spread over span
        int total = 0; for (const char* p = s; *p; p++) total += g_pf.adv[(u8)*p - 32]; float at = 0; for (; *s; s++) {
            int g = (u8)*s - 32; float ad = (float)g_pf.adv[g], a = a0 + span * (at + ad / 2) / total, ca = cosf(a), sa = sinf(a), ox = cx + sa * r, oy = cy - ca * r; at += ad; int R = 13; for (int y = (int)oy - R; y <= (int)oy + R; y++) for (int x = (int)ox - R; x <= (int)ox + R; x++) { int n = 0; for (int q = 0; q < 9; q++) { float dx = x + (q % 3 + .5f) / 3 - ox, dy = y + (q / 3 + .5f) / 3 - oy, u = dx * ca + dy * sa + ad / 2, v = -dx * sa + dy * ca + g_pf.cap / 2.f + g_pf.top; int iu = (int)floorf(u), iv = (int)floorf(v); if (iu >= 0 && iu < 32 && iv >= 0 && iv < 28) n += g_pf.rows[g][iv] >> iu & 1; } if (n) dot(x, y, c, n / 9.f); }
        }
    }

    // ---- mouse ----
    bool over(int x, int y, int rw, int rh) const { return !blocked && in.mx >= x && in.my >= y && in.mx < x + rw && in.my < y + rh; }
    bool overPanel() const { if (pop) return true; for (auto& r : panels) if (in.mx >= r.left && in.my >= r.top && in.mx < r.right && in.my < r.bottom) return true; return false; }
    static int idOf(int x, int y) { return y * 8192 + x + 1; }
    bool hit(int x, int y, int rw, int rh) { if (!(in.press && over(x, y, rw, rh))) return false; active = idOf(x, y); focus = 0; return true; }
    std::string num; int numId = 0;   // the value being typed
    static std::string show(float v, float a, float b) { char c[32]; if (a >= -1 && b <= 1.0001f) snprintf(c, sizeof c, "%d", (int)floorf(v * 100 + .5f)); else if (b - a > 25) snprintf(c, sizeof c, "%d", (int)floorf(v + .5f)); else snprintf(c, sizeof c, b - a > 8 ? "%.1f" : "%.2f", v); return c; }
    void commit(int id, float& v, float a, float b) { char* z; float q = strtof(num.c_str(), &z); if (z != num.c_str() && q == q) v = clampf(a >= -1 && b <= 1.0001f ? q / 100 : q, a, b); numId = 0; if (focus == id) focus = 0; }
    // a round control: point anywhere around the rim, drag the middle up or down, or click the middle and type. Ranges up to 1 read as percent
    int dragY0 = 0; float drag0 = 0; bool dragged = false;
    bool turn(int cx, int cy, float r, float mid, float& v, float a, float b, bool& hot) {
        float was = v, dx = in.mx + .5f - cx, dy = in.my + .5f - cy, l = len2(dx, dy); int id = idOf(cx, cy), mi = id + (1 << 26), nid = id + (1 << 25); hot = (!blocked && l < r + 2 && !active) || active == id || active == mi; bool on = hot && !active;
        if (numId == nid) { if (in.press && !(l < mid)) commit(nid, v, a, b); else { for (char c : in.chars) { if (c == 8) { if (!num.empty()) num.pop_back(); } else if (((c >= '0' && c <= '9') || c == '.' || c == '-') && num.size() < 5) num += c; } if (in.key(VK_RETURN)) commit(nid, v, a, b); else if (in.key(VK_ESCAPE)) { numId = 0; focus = 0; } } }
        if (in.press && on) { focus = 0; if (l < mid) { active = mi; dragY0 = in.my; drag0 = v; dragged = false; } else active = id; }
        if (active == mi) { if (in.down && abs(in.my - dragY0) > 2) dragged = true; if (in.down && dragged) v = clampf(drag0 + (b - a) * (dragY0 - in.my) / 150.f, a, b); if (in.release && !dragged && numId != nid) { numId = focus = nid; num.clear(); } }
        if (active == id && in.down) { float f = fractf(atan2f(dx, -dy) / (2 * PI) + 1), o = (v - a) / (b - a); if (!in.press && fabsf(f - o) > .5f) f = o > .5f ? 1.f : 0.f; v = a + (b - a) * f; }
        if (on && in.wheel) v = clampf(v + (b - a) * .02f * in.wheel, a, b); return v != was;
    }
    std::string shown(int cx, int cy, float v, float a, float b) const { return numId == idOf(cx, cy) + (1 << 25) ? num + "_" : show(v, a, b); }
    bool typed(int id, int x, int y, int bw, int bh, std::string& s, int cap) { if (in.press) { if (over(x, y, bw, bh)) { focus = id; active = id; } else if (focus == id) focus = 0; } bool ch = false; if (focus == id) { for (char c : in.chars) { if (c == 8) { if (!s.empty()) { s.pop_back(); ch = true; } } else if (c >= 32 && c < 127 && (int)s.size() < cap) { s += c; ch = true; } } if (in.key(VK_RETURN) || in.key(VK_ESCAPE)) focus = 0; } return ch; }
} ui;
