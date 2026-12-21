// ui.h - the "Slipstream" typeface and the 2D drawing helpers, plus the baked textures (noise and foliage).
// Slipstream is drawn for this game: every glyph is a few strokes on a 10-unit grid with chamfered corners and mitres cut
// flat at the cap line. The strokes are turned into signed distances at start-up, so it stays sharp at any size.
#pragma once
#include "render.h"

struct GlyphDef { char c; int w; const char* s; };   // width in units; points are two hex digits (x, y up), ';' starts a stroke, 'c' closes it
static const GlyphDef GLYPHS[] = {
    {'A',8,"11 17 39 59 77 71;14 74"},{'B',8,"15 11 51 72 74 55 15 19 59 78 76 55"},{'C',8,"79 39 17 13 31 71"},{'D',8,"11 19 59 77 73 51 c"},{'E',8,"79 19 11 71;15 65"},{'F',8,"79 19 11;15 65"},
    {'G',8,"79 39 17 13 31 71 75 45"},{'H',8,"19 11;79 71;15 75"},{'I',2,"19 11"},{'J',7,"69 63 41 21 12"},{'K',8,"19 11;79 45 15;45 71"},{'L',7,"19 11 61"},{'M',10,"11 19 54 99 91"},{'N',8,"11 19 71 79"},
    {'O',8,"39 59 77 73 51 31 13 17 c"},{'P',8,"11 19 59 77 76 54 14"},{'Q',8,"39 59 77 73 51 31 13 17 c;54 71"},{'R',8,"11 19 59 77 76 54 14;44 71"},{'S',8,"79 39 18 16 35 55 74 72 51 11"},{'T',8,"19 79;49 41"},
    {'U',8,"19 13 31 51 73 79"},{'V',8,"19 41 79"},{'W',10,"19 31 57 71 99"},{'X',8,"19 71;79 11"},{'Y',8,"19 45 79;45 41"},{'Z',8,"19 79 11 71"},
    {'0',7,"39 49 67 63 41 31 13 17 c"},{'1',4,"18 39 31"},{'2',7,"18 29 49 67 66 12 11 61"},{'3',7,"19 49 68 66 45 25;45 64 62 41 11"},{'4',8,"51 59 13 73"},{'5',7,"69 19 15 45 64 62 41 11"},{'6',7,"59 39 17 13 31 41 63 64 45 15"},{'7',7,"19 69 31"},
    {'8',7,"29 49 68 66 45 25 16 18 c;25 45 64 62 41 21 12 14 c"},{'9',7,"21 41 63 67 49 39 17 16 35 65"},
    {'.',2,"11"},{',',2,"11 00"},{':',2,"13;17"},{'!',2,"19 14;11"},{'?',7,"18 29 49 68 66 34;31"},{'-',5,"15 45"},{'+',7,"15 65;47 43"},{'/',6,"11 59"},{'%',9,"28;72;11 89"},{'\'',2,"19 17"},{'"',5,"19 17;49 47"},
    {'(',4,"39 17 13 31"},{')',4,"19 37 33 11"},{'&',8,"71 27 28 39 48 47 14 12 21 41 74"},{'$',8,"79 39 18 16 35 55 74 72 51 11;4A 49;41 40"},{'>',6,"19 55 11"},{'<',6,"59 15 51"},{'=',7,"13 63;17 67"},{'_',7,"10 60"},{'#',8,"39 21;69 51;13 73;17 77"},{'[',4,"39 19 11 31"},{']',4,"19 39 31 11"},
};
static const int NGLYPH = sizeof GLYPHS / sizeof GLYPHS[0];

struct Font {
    static const int CELL = 88, COLS = 12; int rows, aw, ah; std::vector<u8> px; int index[128]; static constexpr float PPU = 6.0f, PAD = 2.0f, SPREAD = 1.5f;
    static float segd(float px, float py, float ax, float ay, float bx, float by) { float vx = bx - ax, vy = by - ay, l = vx * vx + vy * vy, t = l > 0 ? clampf(((px - ax) * vx + (py - ay) * vy) / l, 0, 1) : 0; float dx = px - ax - vx * t, dy = py - ay - vy * t; return sqrtf(dx * dx + dy * dy); }
    struct P2 { float x, y; };
    static bool inQuad(const P2* q, float x, float y) { bool in = false; for (int i = 0, j = 3; i < 4; j = i++) if ((q[i].y > y) != (q[j].y > y) && x < (q[j].x - q[i].x) * (y - q[i].y) / (q[j].y - q[i].y) + q[i].x) in = !in; return in; }
    void bake() {
        for (int i = 0; i < 128; i++) index[i] = -1; int n = NGLYPH * 2; rows = (n + COLS - 1) / COLS; aw = COLS * CELL; ah = rows * CELL; px.assign((size_t)aw * ah, 0);
        for (int g = 0; g < n; g++) { const GlyphDef& d = GLYPHS[g % NGLYPH]; if (g < NGLYPH) index[(int)d.c] = g; float hw = g < NGLYPH ? 1.0f : 0.70f;
            struct Stroke { std::vector<P2> l, r; bool closed; }; std::vector<Stroke> st; const char* s = d.s;
            while (*s) { std::vector<P2> p; bool cl = false; while (*s && *s != ';') { if (*s == ' ') { s++; continue; } if (*s == 'c') { cl = true; s++; continue; } auto hx = [](char c) { return c <= '9' ? c - '0' : c - 'A' + 10; }; P2 a = { (float)hx(s[0]), (float)hx(s[1]) }; p.push_back(a); s += 2; } if (*s) s++;
                Stroke k; k.closed = cl; int m = (int)p.size(); if (m == 1) { P2 a = p[0]; float e = hw * 1.12f; k.l = { { a.x - e, a.y - e }, { a.x - e, a.y + e } }; k.r = { { a.x + e, a.y - e }, { a.x + e, a.y + e } }; st.push_back(k); continue; }
                auto dir = [&](int i, int j) { float x = p[j].x - p[i].x, y = p[j].y - p[i].y, l = sqrtf(x * x + y * y); P2 r = { x / l, y / l }; return r; };
                if (!cl) { P2 a = dir(0, 1), b = dir(m - 2, m - 1); p[0].x -= a.x * hw; p[0].y -= a.y * hw; p[m - 1].x += b.x * hw; p[m - 1].y += b.y * hw; }
                for (int i = 0; i < m; i++) { P2 a, b; if (cl) { a = dir((i + m - 1) % m, i); b = dir(i, (i + 1) % m); } else { a = i ? dir(i - 1, i) : dir(0, 1); b = i < m - 1 ? dir(i, i + 1) : a; } float nx = -(a.y + b.y), ny = a.x + b.x, l = sqrtf(nx * nx + ny * ny); if (l < 1e-4f) { nx = -a.y; ny = a.x; l = 1; } nx /= l; ny /= l; float c = nx * -a.y + ny * a.x, q = hw / tmax(c, 0.16f); P2 L = { p[i].x + nx * q, p[i].y + ny * q }, R = { p[i].x - nx * q, p[i].y - ny * q }; k.l.push_back(L); k.r.push_back(R); }
                st.push_back(k); }
            int cx = (g % COLS) * CELL, cy = (g / COLS) * CELL;
            for (int y = 0; y < CELL; y++) for (int x = 0; x < CELL; x++) { float ux = (x + 0.5f) / PPU - PAD, uy = 12.2f - (y + 0.5f) / PPU; float best = 1e9f;
                for (auto& k : st) { int m = (int)k.l.size(); bool in = false; float dd = 1e9f; int e = k.closed ? m : m - 1; for (int i = 0; i < e; i++) { int j = (i + 1) % m; P2 q4[4] = { k.l[i], k.l[j], k.r[j], k.r[i] }; in |= inQuad(q4, ux, uy); dd = tmin(dd, tmin(segd(ux, uy, k.l[i].x, k.l[i].y, k.l[j].x, k.l[j].y), segd(ux, uy, k.r[i].x, k.r[i].y, k.r[j].x, k.r[j].y))); }
                    if (!k.closed) dd = tmin(dd, tmin(segd(ux, uy, k.l[0].x, k.l[0].y, k.r[0].x, k.r[0].y), segd(ux, uy, k.l[m - 1].x, k.l[m - 1].y, k.r[m - 1].x, k.r[m - 1].y))); best = tmin(best, in ? -dd : dd); }
                float in = 1 - hw; if (d.c != ',' && d.c != '$' && d.c != '_') { best = tmax(best, tmax(in - uy, uy - (10 - in))); best = tmax(best, tmax(in - ux, ux - (d.w - in))); }
                px[(size_t)(cy + y) * aw + cx + x] = (u8)clampf((0.5f - best / (2 * SPREAD)) * 255, 0, 255); } }
    }
};

struct Col { float r, g, b, a; };
static inline Col C4(float r, float g, float b, float a = 1) { Col c = { r, g, b, a }; return c; }
static inline Col fade(Col c, float a) { c.a *= a; return c; }
static inline Col mixc(Col a, Col b, float t) { return C4(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)); }
static const Col WHITE = { 0.96f, 0.97f, 1, 1 }, INK = { 0.030f, 0.036f, 0.052f, 1 }, AMBER = { 1, 0.62f, 0.10f, 1 }, HOT = { 1, 0.27f, 0.08f, 1 }, COPB = { 0.14f, 0.46f, 1, 1 }, REDC = { 1, 0.14f, 0.12f, 1 }, MINT = { 0.25f, 0.95f, 0.62f, 1 }, GREY = { 0.56f, 0.60f, 0.68f, 1 }, GOLD = { 1, 0.80f, 0.25f, 1 }, SILV = { 0.78f, 0.83f, 0.90f, 1 }, BRNZ = { 0.87f, 0.52f, 0.28f, 1 };

struct Ui {
    Font font; std::vector<UiV>* out; float k, w, h;      // k: pixels per unit; the canvas is always 1080 units high
    void begin(std::vector<UiV>* o, int ow, int oh) { out = o; h = 1080; k = oh / 1080.0f; w = ow / k; if (w < 1440) { k = ow / 1440.0f; w = 1440; h = oh / k; } }
    void v(float x, float y, Col c, float u = -1, float t = 0) { UiV q = { x * k, y * k, u, t, (u8)(clampf(c.r, 0, 1) * 255), (u8)(clampf(c.g, 0, 1) * 255), (u8)(clampf(c.b, 0, 1) * 255), (u8)(clampf(c.a, 0, 1) * 255) }; out->push_back(q); }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, Col c) { v(ax, ay, c); v(bx, by, c); v(cx, cy, c); }
    void quad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, Col a, Col b, Col c, Col d) { v(ax, ay, a); v(bx, by, b); v(cx, cy, c); v(ax, ay, a); v(cx, cy, c); v(dx, dy, d); }
    void rect(float x, float y, float ww, float hh, Col c) { quad(x, y, x + ww, y, x + ww, y + hh, x, y + hh, c, c, c, c); }
    void gradV(float x, float y, float ww, float hh, Col a, Col b) { quad(x, y, x + ww, y, x + ww, y + hh, x, y + hh, a, a, b, b); }
    void gradH(float x, float y, float ww, float hh, Col a, Col b) { quad(x, y, x + ww, y, x + ww, y + hh, x, y + hh, a, b, b, a); }
    static constexpr float SK = 0.22f;                    // the house slant: everything leans like the type does
    void para(float x, float y, float ww, float hh, Col c) { paraG(x, y, ww, hh, c, c); }
    void paraG(float x, float y, float ww, float hh, Col a, Col b) { float s = hh * SK; quad(x + s, y, x + ww + s, y, x + ww, y + hh, x, y + hh, a, b, b, a); }
    void paraL(float x, float y, float ww, float hh, float t, Col c) { float s = hh * SK; line(x + s, y, x + ww + s, y, t, c); line(x, y + hh, x + ww, y + hh, t, c); line(x + s, y, x, y + hh, t, c); line(x + ww + s, y, x + ww, y + hh, t, c); }
    void line(float ax, float ay, float bx, float by, float t, Col c) { float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return; dx *= t * 0.5f / l; dy *= t * 0.5f / l; quad(ax - dy - dx, ay + dx - dy, bx - dy + dx, by + dx + dy, bx + dy + dx, by - dx + dy, ax + dy - dx, ay - dx - dy, c, c, c, c); }
    void arc(float x, float y, float r0, float r1, float a0, float a1, Col c0, Col c1, int n = 48) { for (int i = 0; i < n; i++) { float t0 = i / (float)n, t1 = (i + 1) / (float)n, a = lerpf(a0, a1, t0), b = lerpf(a0, a1, t1); Col p = mixc(c0, c1, t0), q = mixc(c0, c1, t1); quad(x + cosf(a) * r0, y + sinf(a) * r0, x + cosf(a) * r1, y + sinf(a) * r1, x + cosf(b) * r1, y + sinf(b) * r1, x + cosf(b) * r0, y + sinf(b) * r0, p, p, q, q); } }
    void disc(float x, float y, float r, Col c, int n = 28) { for (int i = 0; i < n; i++) { float a = i * 2 * PI / n, b = (i + 1) * 2 * PI / n; tri(x, y, x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, c); } }
    static char up(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
    float width(const char* s, float size, float track = 0) { float x = 0, u = size / 10; for (; *s; s++) { int g = font.index[(int)(up(*s) & 127)]; x += (g < 0 ? 4.0f : GLYPHS[g].w + 1.6f + track) * u; } return x - (1.6f + track) * u; }
    // size is the cap height. align 0 left, 1 centre, 2 right. y is the top of the capitals
    float text(float x, float y, float size, Col c, const char* s, int align = 0, bool light = false, float track = 0, float slant = SK) {
        float u = size / 10, wd = width(s, size, track); if (align == 1) x -= wd / 2; if (align == 2) x -= wd; float x0 = x;
        for (; *s; s++) { int g = font.index[(int)(up(*s) & 127)]; if (g < 0) { x += 4.0f * u; continue; } int gi = g + (light ? NGLYPH : 0); float cx = (float)((gi % Font::COLS) * Font::CELL), cy = (float)((gi / Font::COLS) * Font::CELL); float gw = GLYPHS[g].w + 2 * 1.5f;
            float u0 = (cx + 0.5f * Font::PPU) / font.aw, u1 = (cx + (0.5f + gw) * Font::PPU) / font.aw, v0 = (cy + 0.7f * Font::PPU) / font.ah, v1 = (cy + 13.7f * Font::PPU) / font.ah;   // box: 1.5 units round the glyph, top at 11.5, bottom at -1.5
            float xl = x - 1.5f * u, xr = xl + gw * u, yt = y - 1.5f * u, yb = y + 11.5f * u, st = 11.5f * u * slant, sb = -1.5f * u * slant;
            v(xl + st, yt, c, u0, v0); v(xr + st, yt, c, u1, v0); v(xr + sb, yb, c, u1, v1); v(xl + st, yt, c, u0, v0); v(xr + sb, yb, c, u1, v1); v(xl + sb, yb, c, u0, v1); x += (GLYPHS[g].w + 1.6f + track) * u; }
        return x - x0; }
    void shadowText(float x, float y, float size, Col c, const char* s, int align = 0, bool light = false, float track = 0) { float o = tmax(2.0f, size * 0.07f); text(x + o, y + o, size, C4(0, 0, 0, 0.55f * c.a), s, align, light, track); text(x, y, size, c, s, align, light, track); }
    float textf(float x, float y, float size, Col c, int align, bool light, const char* f, ...) { char b[256]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return text(x, y, size, c, b, align, light); }
    void wrap(float x, float y, float ww, float size, float lead, Col c, const char* s, bool light = true) { std::string ln; const char* p = s; while (*p) { const char* e = p; while (*e && *e != ' ') e++; std::string wd(p, e - p), t = ln.empty() ? wd : ln + " " + wd; if (!ln.empty() && width(t.c_str(), size) > ww) { text(x, y, size, c, ln.c_str(), 0, light); y += lead; ln = wd; } else ln = t; p = *e ? e + 1 : e; } if (!ln.empty()) text(x, y, size, c, ln.c_str(), 0, light); }
};

// ------------------------------------------------------------------ baked textures
static float tileNoise(float x, float y, int per, u32 seed) { int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); auto h = [&](int a, int b) { return hashf(((a % per) + per) % per, ((b % per) + per) % per, seed); }; return lerpf(lerpf(h(ix, iy), h(ix + 1, iy), fx), lerpf(h(ix, iy + 1), h(ix + 1, iy + 1), fx), fy); }
static std::vector<u8> bakeNoise() {
    const int N = 512; std::vector<u8> p((size_t)N * N * 4); auto fb = [&](float u, float v, int p0, u32 seed) { float s = 0, a = 0.5f, n = 0; int per = p0; for (int o = 0; o < 6; o++) { s += a * tileNoise(u * per, v * per, per, seed + o * 17); n += a; a *= 0.55f; per *= 2; } return clampf((s / n - 0.5f) * 2.0f + 0.5f, 0, 1); };
    std::vector<float> cx(256), cy(256); for (int i = 0; i < 256; i++) { cx[i] = hashf(i, 1, 5); cy[i] = hashf(i, 2, 5); }
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float u = x / (float)N, v = y / (float)N; u8* o = &p[((size_t)y * N + x) * 4]; o[0] = (u8)(fb(u, v, 4, 11) * 255); o[3] = (u8)(fb(u, v, 5, 977) * 255); o[1] = (u8)(clampf(0.5f + (hashf(x, y, 3) - 0.5f) * 0.55f + (tileNoise(u * 128, v * 128, 128, 8) - 0.5f) * 0.7f, 0, 1) * 255);
        float f1 = 9, f2 = 9; int gx = (int)(u * 16), gy = (int)(v * 16); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int a = (gx + i + 16) % 16, b = (gy + j + 16) % 16; float dx = gx + i + cx[b * 16 + a] - u * 16, dy = gy + j + cy[b * 16 + a] - v * 16, d = sqrtf(dx * dx + dy * dy); if (d < f1) { f2 = f1; f1 = d; } else if (d < f2) f2 = d; } o[2] = (u8)(clampf(0.5f + (f2 - f1) * 0.9f, 0, 1) * 255); }
    return p;
}
static std::vector<u8> bakeLeaves() {   // four 256 px tiles: conifer branch, leaf cluster, palm frond, grass
    const int W = 1024, H = 256; std::vector<u8> p((size_t)W * H * 4, 0); for (size_t i = 0; i < p.size(); i += 4) p[i] = p[i + 1] = p[i + 2] = 110; u32 s = 77;
    auto stroke = [&](int tile, float x0, float y0, float x1, float y1, float r0, float r1, float lum) {   // coordinates 0..1 inside a tile
        float L = len2d(x1 - x0, y1 - y0) * 256; int n = (int)(L * 1.5f) + 1; for (int i = 0; i <= n; i++) { float t = i / (float)n, cx = lerpf(x0, x1, t) * 256, cy = lerpf(y0, y1, t) * 256, r = lerpf(r0, r1, t) * 256; int R = (int)ceilf(r + 1); for (int dy = -R; dy <= R; dy++) for (int dx = -R; dx <= R; dx++) { int X = (int)cx + dx, Y = (int)cy + dy; if (X < 2 || Y < 1 || X >= 254 || Y >= 255) continue; float d = len2d(X + 0.5f - cx, Y + 0.5f - cy); float a = clampf(r - d + 0.5f, 0, 1); if (a <= 0) continue; u8* o = &p[((size_t)Y * W + tile * 256 + X) * 4]; float l = clampf(lum * (0.85f + 0.3f * t), 0, 1); if (a * 255 >= o[3] * 0.6f) { o[0] = (u8)(l * 250); o[1] = (u8)(l * 255); o[2] = (u8)(l * 235); } o[3] = (u8)tmax((float)o[3], a * 255); } } };
    for (int side = 0; side < 2; side++) for (int i = 0; i < 26; i++) { float t = i / 26.0f, x = 0.02f + t * 0.9f, sg = side ? 1.0f : -1.0f, l = (0.46f * (1 - t * 0.8f)) * rndr(s, 0.75f, 1.05f), y = 0.5f; float ex = tmin(0.98f, x + l * 0.62f), ey = clampf(y + sg * l, 0.02f, 0.98f); stroke(0, x, y, ex, ey, 0.007f, 0.003f, 0.33f); for (int k = 0; k < 9; k++) { float q = (k + 1) / 10.0f, bx = lerpf(x, ex, q), by = lerpf(y, ey, q), nl = 0.075f * (1.15f - q * 0.6f); float lum = rndr(s, 0.38f, 0.68f); stroke(0, bx, by, bx + nl * 1.1f, by + sg * nl * 0.12f, 0.0085f, 0.004f, lum); stroke(0, bx, by, bx + nl * 0.15f, by + sg * nl * 1.0f, 0.0085f, 0.004f, lum * 0.9f); } }
    stroke(0, 0, 0.5f, 0.97f, 0.5f, 0.014f, 0.004f, 0.3f);
    for (int i = 0; i < 150; i++) { float a = rndr(s, 0, 2 * PI), r = sqrtf(rnd01(s)) * 0.40f, x = 0.5f + cosf(a) * r, y = 0.5f + sinf(a) * r, b = a + rndr(s, -0.9f, 0.9f), l = rndr(s, 0.05f, 0.09f); float lum = rndr(s, 0.34f, 0.74f); stroke(1, x, y, x + cosf(b) * l * 0.5f, y + sinf(b) * l * 0.5f, 0.012f, 0.027f, lum); stroke(1, x + cosf(b) * l * 0.5f, y + sinf(b) * l * 0.5f, x + cosf(b) * l, y + sinf(b) * l, 0.027f, 0.004f, lum); }
    for (int side = 0; side < 2; side++) for (int i = 0; i < 40; i++) { float t = i / 40.0f, x = 0.03f + t * 0.92f, sg = side ? 1.0f : -1.0f, l = 0.44f * sinf(PI * clampf(t * 0.85f + 0.12f, 0, 1)) + 0.03f; stroke(2, x, 0.5f, tmin(0.985f, x + l * 0.42f), 0.5f + sg * l, 0.0095f, 0.003f, rndr(s, 0.42f, 0.70f)); }
    stroke(2, 0, 0.5f, 0.98f, 0.5f, 0.016f, 0.006f, 0.6f);
    for (int i = 0; i < 46; i++) { float x = rndr(s, 0.25f, 0.75f), h = rndr(s, 0.45f, 0.95f), lean = (x - 0.5f) * 0.9f + rndr(s, -0.12f, 0.12f), lum = rndr(s, 0.40f, 0.72f); stroke(3, x, 0.995f, x + lean * 0.35f, 1 - h * 0.55f, 0.011f, 0.008f, lum * 0.8f); stroke(3, x + lean * 0.35f, 1 - h * 0.55f, clampf(x + lean, 0.02f, 0.98f), 1 - h, 0.008f, 0.002f, lum); }
    return p;
}
