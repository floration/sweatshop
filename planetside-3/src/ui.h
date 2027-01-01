// ui.h - letters (Hardpoint and Tidepool from ../fonts, drawn into one sheet at the size they are needed) and a pen for panels, buttons and marks.
// The interface is laid out on a page 1080 high; `s` is what a unit of it measures in pixels.
#pragma once
#include "render.h"

enum { T_LOGO, T_TITLE, T_HEAD, T_TEXT, T_SMALL, T_STYLES };
struct Rgba {
    float r, g, b, a;
};
static Rgba operator*(Rgba c, float a) { return { c.r, c.g, c.b, c.a * a }; }
static Rgba rgba(vec3 c, float a = 1) { return { c.x, c.y, c.z, a }; }
static const Rgba INK = { .97f, .94f, .88f, 1 }, DIM = { .74f, .71f, .65f, 1 }, SEA = { .05f, .10f, .12f, .86f }, LINE = { .97f, .90f, .78f, .20f }, GOLD = { 1, .78f, .40f, 1 }, BAD = { 1, .38f, .28f, 1 }, FOAM = { .48f, .93f, .84f, 1 };

struct Letters {
    static const int SW = 2048, SH = 1024;
    struct Glyph {
        short x, y, w, h, ox, oy;
        float adv;
    };
    std::vector<u8> pix;
    Glyph g[T_STYLES][96];
    float up[T_STYLES], line[T_STYLES], made = 0;
    char face[3][64];
    static bool nameOf(const u8* d, u32 n, char* out) { // the font's full name, out of its name table
        auto s = [&](u32 o) { return o + 1 < n ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
        u32 k = s(4), at = 0;
        for (u32 i = 0; i < k; i++)
            if (!memcmp(d + 12 + i * 16, "name", 4)) at = s(12 + i * 16 + 8) << 16 | s(12 + i * 16 + 10);
        if (!at) return false;
        u32 m = s(at + 2), str = at + s(at + 4);
        for (int want : { 4, 1 })
            for (u32 i = 0; i < m; i++) {
                u32 r = at + 6 + i * 12;
                if (s(r) != 3 || (int)s(r + 6) != want) continue;
                u32 l = tmin(s(r + 8) / 2, 31u), o = str + s(r + 10);
                for (u32 c = 0; c < l; c++) out[c] = (char)d[o + c * 2 + 1];
                out[l] = 0;
                return true;
            }
        return false;
    }
    void load() {
        for (int i = 0; i < 3; i++) {
            strcpy(face[i], "Arial");
            HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(101 + i), (LPCSTR)RT_RCDATA);
            if (!r) { LOG("font %d is missing", i); continue; }
            DWORD n = SizeofResource(0, r), got = 0;
            void* p = LockResource(LoadResource(0, r));
            AddFontMemResourceEx(p, n, 0, &got);
            if (!nameOf((const u8*)p, n, face[i])) LOG("font %d has no name", i);
            LOG("font: %s", face[i]);
        }
    }
    void make(float scale) {
        made = scale;
        static const struct { int face; float px; } ST[T_STYLES] = { { 1, 165 }, { 1, 56 }, { 1, 31 }, { 2, 24 }, { 2, 19 } };
        pix.assign(SW * SH, 0);
        HDC dc = CreateCompatibleDC(0);
        int x = 1, y = 1, row = 0;
        for (int s = 0; s < T_STYLES; s++) {
            HFONT f = CreateFontA(-(int)tmax(9.0f, ST[s].px * scale + .5f), 0, 0, 0, FW_DONTCARE, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, ANTIALIASED_QUALITY, 0, face[ST[s].face]);
            HGDIOBJ old = SelectObject(dc, f);
            TEXTMETRICA tm;
            GetTextMetricsA(dc, &tm);
            up[s] = (float)tm.tmAscent, line[s] = (float)tm.tmHeight;
            for (int c = 32; c < 127; c++) {
                Glyph& q = g[s][c - 32];
                memset(&q, 0, sizeof q);
                if (s == T_LOGO && c != ' ' && !strchr("LASTCEN", c)) continue;
                GLYPHMETRICS m;
                MAT2 id = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } };
                DWORD n = GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &m, 0, 0, &id);
                if (n == GDI_ERROR) continue;
                q.adv = (float)m.gmCellIncX;
                if (!n) continue;
                std::vector<u8> b(n);
                GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &m, n, b.data(), &id);
                int w = m.gmBlackBoxX, h = m.gmBlackBoxY, st = (w + 3) & ~3;
                if (x + w + 2 > SW) x = 1, y += row + 2, row = 0;
                if (y + h + 2 > SH) { LOG("the sheet of letters is full at scale %.2f", scale); break; }
                for (int j = 0; j < h; j++)
                    for (int i = 0; i < w; i++) pix[(size_t)(y + j) * SW + x + i] = (u8)tmin(255, b[(size_t)j * st + i] * 255 / 64);
                q.x = (short)x, q.y = (short)y, q.w = (short)w, q.h = (short)h, q.ox = (short)m.gmptGlyphOrigin.x, q.oy = (short)m.gmptGlyphOrigin.y;
                x += w + 2, row = tmax(row, h);
            }
            SelectObject(dc, old);
            DeleteObject(f);
        }
        DeleteDC(dc);
    }
};
struct Pen {
    std::vector<UiV>* o = 0;
    Letters* l = 0;
    float s = 1, W = 1920, H = 1080; // the page; W follows the window's shape
    float mx = 0, my = 0;
    bool click = false, heard = false, over = false;

    void v(float x, float y, float u, float w, Rgba c, float k) { o->push_back({ x * s, y * s, u, w, c.r, c.g, c.b, c.a, k }); }
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, Rgba c, float k) {
        v(x, y, u0, v0, c, k), v(x + w, y, u1, v0, c, k), v(x + w, y + h, u1, v1, c, k);
        v(x, y, u0, v0, c, k), v(x + w, y + h, u1, v1, c, k), v(x, y + h, u0, v1, c, k);
    }
    void rect(float x, float y, float w, float h, Rgba c) { quad(x, y, w, h, 0, 0, 0, 0, c, 0); }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, Rgba c) { v(ax, ay, 0, 0, c, 0), v(bx, by, 0, 0, c, 0), v(cx, cy, 0, 0, c, 0); }
    void line(float ax, float ay, float bx, float by, float w, Rgba c) {
        float dx = bx - ax, dy = by - ay, q = tmax(sqrtf(dx * dx + dy * dy), 1e-3f), nx = -dy / q * w / 2, ny = dx / q * w / 2;
        tri(ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, c), tri(ax + nx, ay + ny, bx - nx, by - ny, ax - nx, ay - ny, c);
    }
    void disc(float x, float y, float r, Rgba c) { quad(x - r, y - r, r * 2, r * 2, -1, -1, 1, 1, c, 5); }
    void ring(float x, float y, float r, Rgba c) { quad(x - r, y - r, r * 2, r * 2, -1, -1, 1, 1, c, 6); }
    void arc(float x, float y, float r, float wide, float a0, float a1, Rgba c) {
        int n = tmax(2, (int)(fabsf(a1 - a0) * 14));
        for (int i = 0; i < n; i++) {
            float a = lerpf(a0, a1, (float)i / n), b = lerpf(a0, a1, (i + 1.0f) / n), q = r + wide;
            tri(x + sinf(a) * r, y - cosf(a) * r, x + sinf(a) * q, y - cosf(a) * q, x + sinf(b) * q, y - cosf(b) * q, c), tri(x + sinf(a) * r, y - cosf(a) * r, x + sinf(b) * q, y - cosf(b) * q, x + sinf(b) * r, y - cosf(b) * r, c);
        }
    }
    void frame(float x, float y, float w, float h, Rgba c, float t = 2) { rect(x, y, w, t, c), rect(x, y + h - t, w, t, c), rect(x, y + t, t, h - 2 * t, c), rect(x + w - t, y + t, t, h - 2 * t, c); }
    void panel(float x, float y, float w, float h, Rgba c) { // two corners are cut off
        const float k = 14;
        rect(x + k, y, w - k, h - k, c), rect(x, y + k, k, h - k, c), tri(x + k, y, x + k, y + k, x, y + k, c);
        rect(x + k, y + h - k, w - 2 * k, k, c), tri(x + w - k, y + h - k, x + w, y + h - k, x + w - k, y + h, c);
    }
    float width(int st, const char* t) const {
        float w = 0;
        for (; *t; t++)
            if (*t >= 32 && *t < 127) w += l->g[st][*t - 32].adv;
        return w / s;
    }
    // al: 0 left, .5 middle, 1 right. y is the top of the line. A soft shadow keeps it readable over the land
    float fit(int st, float x, float y, const char* t, Rgba c, float al, float most, bool shade = true) { // shrinks what would be wider than `most`
        const float k = tmin(1.0f, most / tmax(1.0f, width(st, t)));
        return text(st, x, y + l->line[st] / s * (1 - k) * .5f, t, c, al, shade, k);
    }
    float text(int st, float x, float y, const char* t, Rgba c, float al = 0, bool shade = true, float k_ = 1) {
        float w = width(st, t) * k_;
        for (int pass = shade ? 0 : 1; pass < 2; pass++) {
            float px = floorf((x - w * al) * s + .5f), py = floorf(y * s + .5f) + l->up[st] * k_;
            const float off = pass ? 0 : tmax(1.0f, floorf(2 * s + .5f));
            Rgba k = pass ? c : Rgba{ .02f, .04f, .05f, c.a * .75f };
            for (const char* p = t; *p; p++) {
                if (*p < 32 || *p > 126) continue;
                const Letters::Glyph& g = l->g[st][*p - 32];
                if (g.w) quad((px + g.ox * k_ + off) / s, (py - g.oy * k_ + off) / s, g.w * k_ / s, g.h * k_ / s,(float)g.x / Letters::SW, (float)g.y / Letters::SH, (float)(g.x + g.w) / Letters::SW, (float)(g.y + g.h) / Letters::SH, k, 1);
                px += g.adv * k_;
            }
        }
        return w;
    }
    float wrap(int st, float x, float y, float w, const char* t, Rgba c) { // returns how high it came out
        char b[256];
        float y0 = y, h = l->line[st] / s;
        while (*t) {
            int n = 0, cut = 0;
            while (t[n] && n < 250) {
                b[n] = t[n], b[n + 1] = 0;
                if (width(st, b) > w) break;
                n++;
                if (!t[n] || t[n] == ' ') cut = n;
            }
            if (!cut) cut = tmax(1, n);
            memcpy(b, t, cut), b[cut] = 0;
            text(st, x, y, b, c), y += h, t += cut;
            while (*t == ' ') t++;
        }
        return y - y0;
    }
    bool in(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h; }
    bool button(float x, float y, float w, float h, const char* t, bool on = true, Rgba hue = GOLD, bool lit = false) {
        bool hot = on && in(x, y, w, h);
        panel(x, y, w, h, lit ? hue * (hot ? 1.0f : .85f) : hot ? Rgba{ .24f, .36f, .38f, .97f } : on ? Rgba{ .14f, .22f, .245f, .95f } : SEA); // lighter than a panel, so it shows on one
        if (on && !lit) rect(x + 14, y, w - 14, 2, { .97f, .90f, .78f, .34f }); // an edge of light: this can be pressed
        if (hot && !lit) rect(x, y + 14, 4, h - 14, hue);
        float th = l->line[T_HEAD] / s;
        fit(T_HEAD, x + w / 2, y + (h - th) / 2, t, lit ? Rgba{ .05f, .07f, .08f, 1 } : on ? INK : DIM * .5f, .5f, w - 36, !lit);
        over = over || hot;
        if (hot && click) { click = false, heard = true; return true; }
        return false;
    }
    void bar(float x, float y, float w, float h, float k, Rgba c, Rgba back = { .03f, .06f, .07f, .7f }) { rect(x, y, w, h, back), rect(x, y, w * clampf(k, 0, 1), h, c); }
};
