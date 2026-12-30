// ui.h - what every theme is built from: a canvas with rough ink strokes, a pixel font, mouse and typing.
// How things look and where they stand is up to the theme (alchemy.h is the first one).
#pragma once
#include "art.h"
#include "fonts.h"

static constexpr u32 rgb(u32 h, u32 a = 255) { return (h >> 16 & 255) | (h & 0xFF00) | (h & 255) << 16 | a << 24; }   // 0xRRGGBB to memory order
static u32 mixc(u32 a, u32 b, float t) { u32 o = 0; for (int s = 0; s < 24; s += 8) o |= (u32)(lerpf((float)(a >> s & 255), (float)(b >> s & 255), sat(t)) + .5f) << s; return o; }
static float luma(u32 c) { return ((c >> 16 & 255) * .3f + (c >> 8 & 255) * .59f + (c & 255) * .11f) / 255; }
static u32 hsvc(float h, float s, float v) { h = fractf(h) * 6; auto q = [&](float n) { float t = fmodf(n + h, 6.f); return v - v * s * std::max(0.f, std::min(std::min(t, 4 - t), 1.f)); }; return (u32)(q(5) * 255 + .5f) << 16 | (u32)(q(3) * 255 + .5f) << 8 | (u32)(q(1) * 255 + .5f); }
static void toHsv(u32 c, float& h, float& s, float& v) { float r = (c >> 16 & 255) / 255.f, g = (c >> 8 & 255) / 255.f, b = (c & 255) / 255.f, mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn; v = mx; s = mx > 0 ? d / mx : 0; if (d > 1e-5f) h = fractf((mx == r ? (g - b) / d : mx == g ? 2 + (b - r) / d : 4 + (r - g) / d) / 6); }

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
    std::vector<std::string> cuts;   // while testing: texts that did not fit
    static int textW(const char* s, int k = 1) { bool big = g_pf.smooth && k == 2; int n = 0; for (; *s; s++) { int c = (u8)*s - 32; if (c >= 0 && c < 95) n += big ? g_pf.adv2[c] : g_pf.adv[c]; } return n > 0 ? (n - 1) * (big ? 1 : k) : 0; }
    int textS(int x, int y, const char* s, u32 c, int maxW, bool big) {   // smooth letters
        const int N = Raster::N, x0 = x, top = big ? g_pf.top2 : g_pf.top; const int* adv = big ? g_pf.adv2 : g_pf.adv; const u8* a = big ? g_pf.a2.data() : g_pf.a1.data();
        int over = std::max(0, textW(s, big ? 2 : 1) - maxW), len = (int)strlen(s), done = 0;   // a little too long: letters move closer, evenly
        for (const char* p = s; *p; p++) { int g = (u8)*p - 32; if (g < 0 || g >= 95) continue; if (over && p > s) { int want = std::min(over, len - 1) * (int)(p - s) / (len - 1); x -= want - done; done = want; } if (x + adv[g] - x0 > maxW + 2) { if (note) cuts.push_back(s); break; } const u8* q = a + (size_t)g * N * N; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) if (int v = q[j * N + i]) dot(x + i - 4, y + j - top, c, powf(v / 255.f, .8f)); x += adv[g]; } return x;
    }
    int text(int x, int y, const char* s, u32 c, int maxW = 9999, int k = 1) { if (g_pf.smooth) return textS(x, y, s, c, maxW, k == 2); int x0 = x; for (; *s; s++) { int g = (u8)*s - 32; if (g < 0 || g >= 95) continue; if (x + g_pf.adv[g] * k - x0 > maxW + k) break; for (int j = 0; j < 28; j++) if (u32 m = g_pf.rows[g][j]) for (int i = 0; i < 32; i++) if (m >> i & 1) for (int q = 0; q < k * k; q++) dot(x + i * k + q % k, y + (j - g_pf.top) * k + q / k, c, 1); x += g_pf.adv[g] * k; } return x; }   // y: top of the capitals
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
