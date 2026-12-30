// ui.h - 2D drawing on a 900-line virtual screen: letters, panels, buttons and sliders, each in the manner of the theme being worn (themes.h).
// Everything here is drawn; what is pressed is decided in game.h.
#pragma once
#include "themes.h"
#include "font_baguette.h"
#include "marks.h"

// The stroke font. The interface is not written with it, but whatever gets engraved is
struct Stroke { std::vector<vec2> p; };
struct Glyph { float w; std::vector<Stroke> s; };
static Glyph g_font[128];
static void loadFont() {
    for (const BagGlyph& B : BAGUETTE) { Glyph& G = g_font[(int)B.c]; G.w = B.w; Stroke cur; const char* p = B.s;
        while (true) {
            if (*p == ';' || !*p) { if (!cur.p.empty()) G.s.push_back(cur); cur.p.clear(); if (!*p) break; p++; continue; }
            if (*p == ' ') { p++; continue; }
            bool arc = *p == '@'; if (arc) p++; float v[6]; int n = arc ? 6 : 2; for (int i = 0; i < n; i++) { char* e; v[i] = strtof(p, &e); p = e; if (*p == ',') p++; }
            if (!arc) cur.p.push_back(V2(v[0], v[1])); else { int k = tmax(4, (int)(fabsf(v[5] - v[4]) / 15)); for (int i = 0; i <= k; i++) { float a = lerpf(v[4], v[5], i / (float)k) * PI / 180; cur.p.push_back(V2(v[0] + cosf(a) * v[2], v[1] + sinf(a) * v[3])); } }
        } }
    g_font[' '].w = 2.2f;
}
static inline float glyphOf(char ch, const Glyph*& G) { u8 c = (u8)ch; if (c >= 128) c = '?'; float k = 1; if (c >= 'a' && c <= 'z') { c -= 32; k = .77f; } G = &g_font[c]; return k; }
static inline Col scoreCol(float s) { return s >= 80 ? GOOD : s >= 55 ? WARN : BAD; }

enum { KEY_ACT = -1, KEY_OFF, KEY_ON, KEY_MAIN };   // a button that does something, one of several choices (not taken, taken), and the one button that matters most
struct Ui {
    std::vector<UiV>* v; float s, W, H; float ex = 0, ghost = 1; bool loose = false, paraIn = false;   // loose: buttons stand in front of the work instead of on a panel, and need something under them. s: real pixels per virtual unit; H is always 900. ex: the extra number some shapes want. ghost: how much of everything drawn is there
    void put(float x, float y, const float* a, float r, float th, float kind, Col c) { UiV q; q.x = x; q.y = y; memcpy(q.a, a, 16); q.b[0] = r; q.b[1] = th; q.b[2] = kind; q.b[3] = ex; q.c[0] = (u8)(clampf(c.r, 0, 1) * 255 + .5f); q.c[1] = (u8)(clampf(c.g, 0, 1) * 255 + .5f); q.c[2] = (u8)(clampf(c.b, 0, 1) * 255 + .5f); q.c[3] = (u8)(clampf(c.a * ghost, 0, 1) * 255 + .5f); v->push_back(q); }
    void quad(float x0, float y0, float x1, float y1, const float* a, float r, float th, float kind, Col c, Col c2) { put(x0, y0, a, r, th, kind, c); put(x1, y0, a, r, th, kind, c); put(x1, y1, a, r, th, kind, c2); put(x0, y0, a, r, th, kind, c); put(x1, y1, a, r, th, kind, c2); put(x0, y1, a, r, th, kind, c2); }
    void line(float x0, float y0, float x1, float y1, float w, Col c) {   // a round-ended line, in virtual units; drawn as an oriented quad
        x0 *= s; y0 *= s; x1 *= s; y1 *= s; float r = w * s * .5f, e = r + 1.5f, dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) { dx = 1; dy = 0; } else { dx /= l; dy /= l; } float a[4] = { x0, y0, x1, y1 };
        float ax = x0 - dx * e, ay = y0 - dy * e, bx = x1 + dx * e, by = y1 + dy * e, nx = -dy * e, ny = dx * e; put(ax + nx, ay + ny, a, r, 0, 1, c); put(bx + nx, by + ny, a, r, 0, 1, c); put(bx - nx, by - ny, a, r, 0, 1, c); put(ax + nx, ay + ny, a, r, 0, 1, c); put(bx - nx, by - ny, a, r, 0, 1, c); put(ax - nx, ay - ny, a, r, 0, 1, c);
    }
    void shape(float x, float y, float w, float h, float r, float th, float kind, Col c, float pad = 0) { float a[4] = { (x + w / 2) * s, (y + h / 2) * s, w / 2 * s, h / 2 * s }; const float p = pad * s + 1; quad(x * s - p, y * s - p, (x + w) * s + p, (y + h) * s + p, a, tmin(r, tmin(w, h) / 2) * s, th * s, kind, c, c); }
    void box(float x, float y, float w, float h, float r, Col c) { box2(x, y, w, h, r, c, c); }
    void box2(float x, float y, float w, float h, float r, Col c, Col c2) { float a[4] = { (x + w / 2) * s, (y + h / 2) * s, w / 2 * s, h / 2 * s }; quad(x * s - 1, y * s - 1, (x + w) * s + 1, (y + h) * s + 1, a, tmin(r, tmin(w, h) / 2) * s, 0, 2, c, c2); }
    void frame(float x, float y, float w, float h, float r, float t, Col c) { shape(x, y, w, h, r, tmax(t, 1 / s), 3, c); }
    void glow(float cx, float cy, float rx, float ry, Col c) { float a[4] = { cx * s, cy * s, rx * s, ry * s }; quad((cx - rx) * s, (cy - ry) * s, (cx + rx) * s, (cy + ry) * s, a, 0, 0, 4, c, c); }
    void disc(float cx, float cy, float r, Col c) { line(cx, cy, cx, cy, r * 2, c); }
    void ring(float cx, float cy, float r, float t, Col c) { frame(cx - r, cy - r, r * 2, r * 2, r, t, c); }
    void tri(vec2 p, vec2 q, vec2 r, Col c) { float a[4] = { 0 }; put(p.x * s, p.y * s, a, 0, 0, 0, c); put(q.x * s, q.y * s, a, 0, 0, 0, c); put(r.x * s, r.y * s, a, 0, 0, 0, c); }
    void arc(float cx, float cy, float r, float a0, float a1, float w, Col c) { int n = tmax(1, (int)(fabsf(a1 - a0) / .12f)); for (int i = 0; i < n; i++) { float p = lerpf(a0, a1, i / (float)n), q = lerpf(a0, a1, (i + 1) / (float)n); line(cx + cosf(p) * r, cy + sinf(p) * r, cx + cosf(q) * r, cy + sinf(q) * r, w, c); } }
    // the materials the themes are made of
    void shadow(float x, float y, float w, float h, float r, float blur, float dx, float dy, Col c) { shape(x + dx, y + dy, w, h, r, blur, 6, c, blur); }
    void inner(float x, float y, float w, float h, float r, float blur, float dx, float dy, Col c) { ex = floorf(clampf(dx * s, -31, 31) * 4 + 128) + 256 * floorf(clampf(dy * s, -31, 31) * 4 + 128); shape(x, y, w, h, r, blur, 7, c); ex = 0; }
    void marble(float x, float y, float w, float h, float r, float seed, Col c) { ex = seed; shape(x, y, w, h, r, 0, 8, c); ex = 0; }
    void brass(float x, float y, float w, float h, float r, Col c) { shadow(x, y, w, h, r, 5, 0, 2, C(0, 0, 0, .35f)); shape(x, y, w, h, r, 0, 9, c); }
    void steps(float x, float y, float w, float h, float st, Col body, Col rim, float t) { shape(x, y, w, h, st, 0, 12, body); shape(x, y, w, h, st, tmax(t, 1 / s), 13, rim); }
    void pearl(float cx, float cy, float r, bool lit) { shadow(cx - r, cy - r, 2 * r, 2 * r, r, r * .6f, 0, r * .25f, C(0, 0, 0, .35f)); float a[4] = { cx * s, cy * s, r * s, r * s }; const float e = r * s + 1; ex = lit ? 1.f : 0.f; quad(a[0] - e, a[1] - e, a[0] + e, a[1] + e, a, 0, 0, 14, C(1, 1, 1), C(1, 1, 1)); ex = 0; }
    void star(float cx, float cy, float r, Col c) { float a[4] = { cx * s, cy * s, r * .78f * s, r * s }; const float e = r * s + 1; quad(a[0] - e, a[1] - e, a[0] + e, a[1] + e, a, 0, 0, 15, c, c); }
    void glass(float x, float y, float w, float h, float r, Col tint) { shape(x, y, w, h, r, 0, 16, tint); }
    void ribbon(float x, float y, float w, float h, Col c) { shape(x, y, w, h, 0, 0, 17, c, 17); }
    void gem(float x, float y, float r, Col c) { tri(V2(x, y - r), V2(x + r, y), V2(x, y + r), c); tri(V2(x, y - r), V2(x, y + r), V2(x - r, y), c); }
    void sprig(float x, float y, float sx, float sy, Col c) {   // a twig of cobalt leaves for a corner
        auto P = [&](float a, float b) { return V2(x + a * sx, y + b * sy); }; auto curve = [&](vec2 a, vec2 b, vec2 d, vec2 e) { vec2 p = a; for (int i = 1; i <= 10; i++) { const float t = i / 10.f, u = 1 - t, A = u * u * u, B = 3 * u * u * t, D = 3 * u * t * t, E = t * t * t; const vec2 q = V2(a.x * A + b.x * B + d.x * D + e.x * E, a.y * A + b.y * B + d.y * D + e.y * E); line(p.x, p.y, q.x, q.y, 1.2f, c); p = q; } };
        curve(P(6, 6), P(24, 8), P(40, 16), P(54, 8)); curve(P(6, 6), P(8, 24), P(16, 40), P(8, 54)); for (int i = 0; i < 2; i++) for (int k = 0; k < 4; k++) { const float t = 16 + k * 11.f, o = 9.5f + 3.5f * sinf(t * .11f) + (k & 1 ? 5.f : -4.f); const vec2 m = i ? P(o, t) : P(t, o); if (i) line(m.x, m.y - 1.6f, m.x, m.y + 1.6f, 3.4f, c); else line(m.x - 1.6f, m.y, m.x + 1.6f, m.y, 3.4f, c); } const vec2 f = P(12, 12); for (int k = 0; k < 6; k++) disc(f.x + cosf(k * 1.0472f) * 3.6f, f.y + sinf(k * 1.0472f) * 3.6f, 2.2f, c); disc(f.x, f.y, 1.5f, solid());
    }

    // ---- writing. sz is the height of the capitals, y their top
    static bool shouts(const char* t) { if (!strcmp(t, "CUT")) return true; int n = 0; for (; *t; t++) { if (*t >= 'a' && *t <= 'z') return false; n += *t >= 'A' && *t <= 'Z'; } return n >= 4; }
    static int letter(const Script& w, const char* t, int i, bool calm) { int c = (u8)t[i]; if (c < 32 || c > 127) c = '?'; if (w.caps) { if (c >= 'a' && c <= 'z') c -= 32; } else if (calm && i && c >= 'A' && c <= 'Z') c += 32; return c; }   // calm: a label that shouts, in a theme that does not
    static float width(const char* t, float sz, const Script& w) { const bool calm = !w.caps && sz < 11.6f && shouts(t); float a = 0; for (int i = 0; t[i]; i++) { const int c = letter(w, t, i, calm), f = FACE_AT[w.face * 96 + c - 32] < 0 ? FC_LIB : w.face; a += FACE_ADV[f * 96 + c - 32] / (float)FACE_CAP[f] + w.track * 1000 / FACE_CAP[w.face]; } return tmax(0.f, a - (*t ? w.track * 1000 / FACE_CAP[w.face] : 0)) * sz * w.k; }
    static float width(const char* t, float sz) { return width(t, sz, g_th->body); }
    void text(float x, float y, const char* t, float sz, Col c, const Script& w, const u32* each = 0) {
        const bool calm = !w.caps && sz < 11.6f && shouts(t); const float cap = sz * w.k, base = floorf((y + sz * .5f + cap * .5f) * s + .5f), air = w.track * cap * 1000 / FACE_CAP[w.face] * s; float X = x * s; if (c.a * ghost <= .002f) return; if (!paraIn) saidText(x, y, t);
        for (int i = 0; t[i]; i++) { const int ch = letter(w, t, i, calm), f = FACE_AT[w.face * 96 + ch - 32] < 0 ? FC_LIB : w.face; const float em = cap * 1000 / FACE_CAP[f] * s; if (ch != ' ') { const int q = (int)floorf(X * 4 + .5f), px = q >> 2; const Letter& L = letterOf(f, ch, em, q & 3); if (L.w) { const float a[4] = { (float)(px + L.left), base + L.top, (float)L.at, (float)L.w }; const Col k = each ? HX(each[i % 5], c.a) : c; quad(a[0], a[1], a[0] + L.w, a[1] + L.h, a, (float)L.h, f == FC_CHOPIN ? clampf(.45f + em * .012f, .58f, 1) : 1.f, 5, k, k);   /* hairline letters are helped along when they are small */ } } X += FACE_ADV[f * 96 + ch - 32] * em / 1000 + air; }
    }
    void text(float x, float y, const char* t, float sz, Col c) { text(x, y, t, sz, c, g_th->body); }
    void textf(float x, float y, float sz, int align, Col c, const char* f, ...) {
        char b[400]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); const bool head = sz >= 13 && c.r == BRASS.r && c.g == BRASS.g && c.b == BRASS.b; const Script& k = head ? g_th->head : g_th->body; const float w = align ? width(b, sz, k) : 0; text(x - (align == 1 ? w / 2 : align == 2 ? w : 0), y, b, sz, c, k);
    }
    void heading(float x, float y, float w, float sz, const char* t) { const Script& k = g_th->head; float q = sz; while (q > 7 && width(t, q, k) > w) q -= .25f; text(x, y + (sz - q) / 2, t, q, BRASS, k); }   // made smaller until it fits into w
    void title(float cx, float y, const char* t, float sz) { title(cx, y, t, sz, g_look.title); }
    void title(float cx, float y, const char* t, float sz, Col c) { const Script& k = g_th->disp; text(cx - width(t, sz, k) / 2, y, t, sz, c, k, g_st == ST_CAMP && sz >= 40 ? PLAY : 0); }
    float para(float x, float y, float w, const char* t, float sz, float lh, Col c, int align = 0) {
        saidText(x, y, t); paraIn = true; struct Out { bool& b; ~Out() { b = false; } } out{ paraIn }; std::string ln, wd; auto flush = [&]() { float ww = align ? width(ln.c_str(), sz) : 0; text(align == 1 ? x + (w - ww) / 2 : x, y, ln.c_str(), sz, c); y += lh; ln.clear(); };
        for (const char* p = t;; p++) { if (*p == ' ' || *p == '\n' || !*p) { std::string q = ln.empty() ? wd : ln + " " + wd; if (!wd.empty()) { if (!ln.empty() && width(q.c_str(), sz) > w) { flush(); ln = wd; } else ln = q; } wd.clear(); if (*p == '\n') flush(); if (!*p) break; } else wd += *p; }
        if (!ln.empty()) flush(); return y;
    }
    static float strokes(const char* t, float sz) { float w = 0; for (; *t; t++) { const Glyph* G; float k = glyphOf(*t, G); w += (G->w * k + 2.5f) * sz * .1f; } return tmax(0.f, w - .25f * sz); }   // how wide an engraving comes out

    // ---- panels
    static Col solid() { return g_st == ST_VITRINE ? (g_dark ? HX(0x1D2A31) : HX(0xF4F8FA)) : HX(skinNow().panel); }   // the color of a panel, with nothing shining through
    static Col white(float a) { return C(1, 1, 1, a); }
    static Col dusk(float a) { return g_st == ST_ECRIN ? HX(0x1A0008, a) : g_st == ST_PORCELAIN ? HX(0x08123A, a) : g_st == ST_VITRINE ? HX(0x0A1418, a) : g_st == ST_TRAVERTINE && !g_dark ? HX(0x4A331A, a) : C(0, 0, 0, a); }   // what the theme's shadows are made of
    static Col play(int i, float a = 1) { return HX(PLAY[((i % 5) + 5) % 5], a); }
    void panel(float x, float y, float w, float h, int kind = 0) {   // kind: 0 a panel, 1 a list that pops up, 2 a big one over everything else, with all the trimmings
        const Col L = LINE, B = solid(), P = kind ? fade(B, .985f) : FELT; const bool big = kind == 2, d = g_dark; const float R = g_th->corner;
        switch (g_st) {
        case ST_VERNISSAGE: if (kind) shadow(x, y, w, h, 0, 26, 0, 8, dusk(d ? .5f : .18f)); box(x, y, w, h, 0, P); box(x, y, w, 1, 0, fade(L, .75f)); box(x, y + h - 1, w, 1, 0, fade(L, .75f)); break;
        case ST_ONYX: shadow(x, y, w, h, 2, 24, 0, 10, dusk(d ? .70f : .26f)); marble(x, y, w, h, 2, x * .0021f + (big ? 3.7f : 1), B); frame(x, y, w, h, 2, 1, fade(L, .35f)); if (big) brass(x + w / 2 - 46, y - 5, 92, 10, 5, BRASS); break;
        case ST_NOCTURNE: shadow(x, y, w, h, 0, 28, 0, 12, dusk(d ? .65f : .20f)); box(x, y, w, h, 0, P); frame(x, y, w, h, 0, 1.2f, L); { const float g = big ? 8.f : 5.f; frame(x + g, y + g, w - 2 * g, h - 2 * g, 0, 1, fade(L, .40f)); } break;
        case ST_NACRE: shadow(x, y, w, h, 4, 30, 0, 9, dusk(d ? .55f : .18f)); box(x, y, w, h, 4, P); { const float g = big ? 24.f : 14.f; box(x + 18, y, w / 2 - 18 - g, 1.2f, 0, L); box(x + w / 2 + g, y, w / 2 - 18 - g, 1.2f, 0, L); star(x + w / 2, y + .5f, big ? 13.f : 7.f, BRASS); } break;
        case ST_ATELIER: shadow(x, y, w, h, 1, 16, 3, 7, dusk(d ? .45f : .18f)); box(x, y, w, h, 1, P); if (d) frame(x, y, w, h, 1, 1, fade(L, .55f)); else if (big) box(x + w / 2 - 44, y - 12, 88, 24, 0, HX(0xE4D3A8, .85f)); break;
        case ST_VITRINE: shadow(x, y, w, h, R, 30, 0, 10, dusk(d ? .50f : .18f)); glass(x, y, w, h, R, kind ? fade(B, d ? .88f : .90f) : FELT); inner(x, y, w, h, R, 5, 0, 2, white(d ? .20f : .85f)); frame(x, y, w, h, R, 1.2f, white(d ? .26f : .85f)); break;
        case ST_ECRIN: { shadow(x, y, w, h, R, 24, 0, 10, dusk(d ? .65f : .25f)); shape(x, y, w, h, R, 0, 10, B); const float g = big ? 13.f : 7.f, e = R + 4; const Col t = fade(L, .60f); for (float u = x + e; u < x + w - e; u += 9) { box(u, y + g, 4.5f, 1.2f, 0, t); box(u, y + h - g - 1, 4.5f, 1.2f, 0, t); } for (float u = y + e; u < y + h - e; u += 9) { box(x + g, u, 1.2f, 4.5f, 0, t); box(x + w - g - 1, u, 1.2f, 4.5f, 0, t); } } break;
        case ST_ZIEGFELD: { const float t = big ? 11.f : 5.f; shadow(x, y, w, h, 0, 26, 0, 10, dusk(d ? .55f : .18f)); steps(x, y, w, h, t, P, L, big ? 2.f : 1.5f); const float g = big ? 7.f : 4.5f; shape(x + g, y + g, w - 2 * g, h - 2 * g, t, tmax(1.f, 1 / s), 13, fade(L, .55f)); } break;
        case ST_PORCELAIN: shadow(x, y, w, h, R, 24, 0, 9, dusk(d ? .55f : .18f)); box(x, y, w, h, R, P); inner(x, y, w, h, R, 7, 0, 3, white(d ? .16f : .9f)); frame(x + 4, y + 4, w - 8, h - 8, R - 4, 1.7f, L); if (big) { frame(x + 10, y + 10, w - 20, h - 20, 4, .9f, fade(L, .6f)); for (int i = 0; i < 4; i++) { const bool r = i & 1, b = i & 2; const float cx = r ? x + w - 8 : x + 8, cy = b ? y + h - 8 : y + 8; box(cx - (r ? 34 : 0) - 1, cy - (b ? 34 : 0) - 1, 36, 36, 0, B); sprig(cx, cy, r ? -.75f : .75f, b ? -.75f : .75f, L); } } break;
        case ST_TRAVERTINE: shadow(x, y, w, h, R, 34, 5, 16, dusk(d ? .65f : .34f)); shape(x, y, w, h, R, 0, 11, B); inner(x, y, w, h, R, 5, 2, 3, white(d ? .14f : .7f)); inner(x, y, w, h, R, 6, -2, -3, C(0, 0, 0, d ? .40f : .14f)); break;
        default: box(x, y + 7, w, h, R, d ? HX(0x1C1540) : HX(0xF2B98F)); box(x, y, w, h, R, B); if (big) { int i = 0; for (float u = x + 34; u < x + w - 24; u += 19) gem(u, y + 15, 6.5f, play(i++)); } break;
        }
    }
    void paper(float x, float y, float w, float h) { panel(x, y, w, h); }
    void tag(float x, float y, float w, float h) {   // a quiet patch for a line of text to stand on, in front of whatever
        const float r = g_th->corner <= 2 ? g_th->corner : h / 2; if (g_st == ST_VITRINE) glass(x, y, w, h, r, fade(solid(), .60f)); else box(x, y, w, h, r, fade(solid(), .88f)); if (g_st == ST_VERNISSAGE) box(x, y + h - 1, w, 1, 0, fade(LINE, .5f)); else if (g_st != ST_TRAVERTINE && g_st != ST_CAMP) frame(x, y, w, h, r, 1, fade(LINE, .35f));
    }
    void note(float cx, float y, float sz, Col c, const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); const float w = width(b, sz); if (g_themed) tag(cx - w / 2 - 12, y - 6, w + 24, sz + 12); text(cx - w / 2, y, b, sz, c); }   // a line of text over the work, which may be any color
    void bar(float h) { const Col B = solid(); if (g_st == ST_ONYX) marble(0, 0, W, h, 0, 5, B); else if (g_st == ST_VITRINE) glass(0, 0, W, h, 0, fade(B, .55f)); else box(0, 0, W, h, 0, fade(B, g_st == ST_VERNISSAGE ? .90f : .97f)); if (g_st == ST_CAMP) { int i = 0; for (float u = 12; u < W; u += 24) tri(V2(u - 9, h), V2(u + 9, h), V2(u, h + 11), play(i++)); } else if (g_st == ST_TRAVERTINE) shadow(0, h - 2, W, 4, 0, 8, 0, 2, dusk(.35f)); else { box(0, h, W, g_st == ST_ONYX ? 2.f : 1.2f, 0, fade(LINE, .7f)); if (g_st == ST_ZIEGFELD || g_st == ST_PORCELAIN) box(0, h + 4, W, 1, 0, fade(LINE, .5f)); } }

    // ---- things to press
    void arrow(float x, float y, float w, Col c) { line(x, y, x + w, y, 1.3f, c); line(x + w - 4, y - 4, x + w, y, 1.3f, c); line(x + w - 4, y + 4, x + w, y, 1.3f, c); }
    void chevron(float x, float y, float w, float h, int way, bool hot) { const float cx = x + w / 2, cy = y + h / 2, q = tmin(w, h) * .17f, r = tmin(w, h) / 2; const Col c = hot ? CREAM : BRASS; if (hot) box(cx - r, cy - r, 2 * r, 2 * r, g_th->corner <= 2 ? g_th->corner : r, HOVER); line(cx - way * q * .5f, cy - q, cx + way * q * .5f, cy, 1.7f, c); line(cx + way * q * .5f, cy, cx - way * q * .5f, cy + q, 1.7f, c); }
    void under(float x, float y, float w, float h) {   // what a loose button stands on, in the shape that the theme's buttons have
        const Col B = fade(solid(), .86f); switch (g_st) {
        case ST_VITRINE: glass(x, y, w, h, h / 2, fade(solid(), g_dark ? .72f : .80f)); break; case ST_ZIEGFELD: shape(x, y, w, h, tmin(4.f, h * .10f), 0, 12, B); break; default: { const float r = g_st == ST_VERNISSAGE ? tmin(h / 2, 17.f) : g_st == ST_ECRIN ? tmin(h / 2, 15.f) : g_st == ST_TRAVERTINE ? tmin(9.f, h / 2) : g_st == ST_NACRE || g_st == ST_PORCELAIN || g_st == ST_CAMP ? h / 2 : g_th->corner; box(x, y, w, h, r, B); } }
    }
    void key(float x, float y, float w, float h, const char* t, int kind, bool on, bool hot) {
        if (loose && kind != KEY_MAIN) under(x, y, w, h);
        ghost = on ? 1.f : .42f; const float was = ghost; const UiLook& K = g_look; const bool main = kind == KEY_MAIN, sel = kind == KEY_ON, d = g_dark, act = kind == KEY_ACT, wide = w >= 84; const Col L = K.line; const float cy = y + h / 2; const Script* sc = &g_th->body; float cx = x + w / 2, room = w - 10, sz = tmin(h * .36f, main ? 13.5f : 11.5f); Col tc = main ? K.primText : sel ? K.selText : K.text; int al = 1; const float lift = hot ? .16f : 0;
        const Col S = lerpc(main ? K.prim : K.sel, d ? white(1) : lerpc(main ? K.prim : K.sel, white(1), .6f), lift); const bool solid_ = main || sel; auto disp = [&](float k) { if (main) { sc = &g_th->disp; sz *= k; } };
        switch (g_st) {
        case ST_VERNISSAGE: { const float r = tmin(h / 2, 17.f); if (solid_) box(x, y, w, h, r, S); else { if (hot) box(x, y, w, h, r, K.hover); frame(x, y, w, h, r, 1, fade(L, act ? .60f : .28f)); } if (main && w >= 200) { const float tw = width(t, sz); cx -= 16; arrow(cx + tw / 2 + 12, cy, 20, tc); room -= 50; } break; }
        case ST_ONYX: if (solid_) brass(x, y, w, h, 1.5f, S); else { if (hot) box(x, y, w, h, 1, K.hover); if (act) frame(x, y, w, h, 1.5f, 1, fade(L, .75f)); else box(x, y + h - 1, w, 1, 0, fade(L, .45f)); } break;
        case ST_NOCTURNE: box(x, y, w, h, 0, solid_ ? S : hot ? K.hover : fade(K.text, .035f)); frame(x, y, w, h, 0, 1, fade(L, solid_ ? 1 : act ? .70f : .32f)); if (main) frame(x + 3.5f, y + 3.5f, w - 7, h - 7, 0, 1, fade(L, .55f)); disp(1.12f); break;
        case ST_NACRE: { const float r = h / 2; if (main) { box(x, y, w, h, r, S); if (d) frame(x, y, w, h, r, 1, white(.4f)); else frame(x + 3, y + 3, w - 6, h - 6, r - 3, 1, HX(0xD4AF37, .8f)); const float tw = width(t, sz) / 2 + 16; if (tw < w / 2 - 14) { const Col g = d ? tc : HX(0xD4AF37); star(cx - tw, cy, 6.5f, g); star(cx + tw, cy, 6.5f, g); } }
            else if (act) { if (hot) box(x, y, w, h, r, K.hover); frame(x, y, w, h, r, 1, fade(L, .8f)); } else if (wide) { if (hot || sel) box(x, y, w, h, r, sel ? fade(K.sel, d ? .55f : .12f) : K.hover); const float pr = tmin(7.f, h * .29f); pearl(x + 12, cy, sel ? pr : pr * .66f, sel); al = 0; cx = x + 23; room = w - 27; tc = sel ? K.text : lerpc(K.text, K.dim, hot ? 0 : .55f); } else { if (sel) box(x, y, w, h, r, S); else { if (hot) box(x, y, w, h, r, K.hover); frame(x, y, w, h, r, 1, fade(L, .4f)); } } break; }
        case ST_ATELIER: if (main) { box(x, y, w, h, 2, S); frame(x + 3.5f, y + 3.5f, w - 7, h - 7, 1, 1, fade(tc, .55f)); disp(1.12f); } else if (act) { if (hot) box(x, y, w, h, 2, K.hover); frame(x, y, w, h, 2, 1, fade(L, .75f)); } else if (wide) { if (hot) box(x, y, w, h, 1, K.hover); const float q = tmin(11.f, h * .44f), bx = x + 4; frame(bx, cy - q / 2, q, q, 0, 1.1f, fade(L, .8f)); if (sel) { line(bx + 1.5f, cy - 1, bx + q * .42f, cy + q * .36f, 2.2f, K.accent); line(bx + q * .42f, cy + q * .36f, bx + q + 3.5f, cy - q * .82f, 2.2f, K.accent); } al = 0; cx = x + q + 11; room = w - q - 14; tc = K.text; } else { if (sel) box(x, y, w, h, 1, S); else if (hot) box(x, y, w, h, 1, K.hover); frame(x, y, w, h, 1, 1, fade(L, .45f)); } break;
        case ST_VITRINE: { const float r = h / 2; if (solid_) { shadow(x, y, w, h, r, main ? 12.f : 8.f, 0, 3, dusk(.32f)); box(x, y, w, h, r, S); if (main) inner(x, y, w, h, r, 6, 0, 3, white(d ? .9f : .28f)); } else { box(x, y, w, h, r, d ? white(hot ? .20f : .08f) : fade(K.text, hot ? .16f : .06f)); if (act) frame(x, y, w, h, r, 1.1f, d ? white(.30f) : fade(K.text, .30f)); } break; }
        case ST_ECRIN: { const float r = tmin(h / 2, 15.f); if (main && w >= 120) { shadow(x, y, w, h, 2, 9, 0, 5, dusk(.45f)); ribbon(x, y, w, h, S); box(x - 4, y + 4, w + 8, 1, 0, fade(tc, .32f)); box(x - 4, y + h - 5, w + 8, 1, 0, fade(tc, .32f)); disp(1.14f); } else if (solid_) { shadow(x, y, w, h, r, 7, 0, 3, dusk(.40f)); box(x, y, w, h, r, S); inner(x, y, w, h, r, 8, 0, 4, white(.35f)); inner(x, y, w, h, r, 8, 0, -4, C(0, 0, 0, .14f)); } else if (act) { box(x, y, w, h, r, hot ? K.hover : fade(K.hover, .3f)); frame(x, y, w, h, r, 1, fade(L, .65f)); } else { box(x, y, w, h, r, hot ? K.hover : C(0, 0, 0, d ? .16f : .035f)); inner(x, y, w, h, r, 7, 0, 3, HX(0x200008, d ? .45f : .15f)); } break; }
        case ST_ZIEGFELD: { const float q = tmin(4.f, h * .10f); steps(x, y, w, h, main ? q + 1 : q, solid_ ? S : hot ? K.hover : fade(K.sel, d ? .16f : .06f), fade(L, solid_ ? 1 : act ? .75f : .40f), 1.2f); if (main) { shape(x + 4.5f, y + 4.5f, w - 9, h - 9, q, 1, 13, fade(tc, .5f)); sc = &g_th->head; } else if (sel && w >= 70) { line(x + 7, cy - 3, x + 4.5f, cy, 1.1f, L); line(x + 4.5f, cy, x + 7, cy + 3, 1.1f, L); line(x + w - 7, cy - 3, x + w - 4.5f, cy, 1.1f, L); line(x + w - 4.5f, cy, x + w - 7, cy + 3, 1.1f, L); room -= 8; } break; }
        case ST_PORCELAIN: { const float r = main || act ? h / 2 : 5.f; if (solid_) { box(x, y, w, h, r, S); inner(x, y, w, h, r, 6, 0, 3, white(main && d ? .8f : .28f)); frame(x + 3, y + 3, w - 6, h - 6, tmax(r - 3, 0.f), 1, fade(tc, .5f)); disp(1.14f); } else { if (hot) box(x, y, w, h, r, K.hover); frame(x, y, w, h, r, 1.1f, fade(L, act ? .85f : .38f)); } break; }
        case ST_TRAVERTINE: { const float r = tmin(9.f, h / 2); if (main || act) { shadow(x, y, w, h, r, 9, 2, 5, dusk(d ? .60f : .38f)); box(x, y, w, h, r, main ? S : lerpc(solid(), white(1), hot ? .14f : .03f)); inner(x, y, w, h, r, 4, 1.5f, 2, white(main ? .30f : d ? .16f : .8f)); inner(x, y, w, h, r, 5, -1.5f, -2, C(0, 0, 0, .16f)); disp(.90f); } else if (sel) { box(x, y, w, h, r, K.sel); inner(x, y, w, h, r, 7, 2, 4, dusk(d ? .75f : .42f)); inner(x, y, w, h, r, 3, -1, -1.5f, white(d ? .14f : .7f)); } else if (hot) box(x, y, w, h, r, K.hover); break; }
        default: { const float r = h / 2, dn = tmin(4.f, h * .12f); if (solid_ || act) { const Col b = act ? HX(0xFFC94D) : S; box(x, y + dn, w, h - dn, r, lerpc(b, C(0, 0, 0), .24f)); box(x, y, w, h - dn, r, act && hot ? lerpc(b, white(1), .3f) : b); if (act) tc = HX(0x5A3410); y -= dn / 2; if (main || act) sc = &g_th->head; } else { if (hot) box(x, y, w, h, r, K.hover); frame(x, y, w, h, r, 1.7f, fade(play((int)(x * .013f + y * .031f)), .85f)); } break; }
        }
        while (width(t, sz, *sc) > room && sz > 6) sz -= .25f; const float tw = al ? width(t, sz, *sc) : 0; ghost = was; text(cx - tw / 2, y + (h - sz) / 2, t, sz, tc, *sc); ghost = 1;
    }
    void field(float x, float y, float w, float h, bool hot, bool open = false) {   // where a value stands between two arrows, or where one types
        const Col L = LINE; const float r = tmin(g_th->corner, h / 2); switch (g_st) {
        case ST_VERNISSAGE: case ST_NACRE: case ST_ATELIER: if (hot) box(x, y, w, h, 0, HOVER); box(x, y + h - 1, w, 1, 0, fade(L, open ? 1 : hot ? .8f : .38f)); break;
        case ST_VITRINE: box(x, y, w, h, h / 2, g_dark ? white(hot ? .20f : .10f) : fade(CREAM, hot ? .16f : .08f)); if (open) frame(x, y, w, h, h / 2, 1.2f, BRASS); break;
        case ST_ECRIN: case ST_TRAVERTINE: { const float q = g_st == ST_ECRIN ? h / 2 : 8.f; box(x, y, w, h, q, g_st == ST_ECRIN ? C(0, 0, 0, g_dark ? .18f : .04f) : g_look.sel); if (hot) box(x, y, w, h, q, HOVER); inner(x, y, w, h, q, 7, 1, 3, dusk(g_dark ? .55f : .26f)); if (open) frame(x, y, w, h, q, 1.2f, BRASS); break; }
        case ST_CAMP: box(x, y, w, h, h / 2, fade(CREAM, g_dark ? .10f : .08f)); if (hot || open) frame(x, y, w, h, h / 2, 1.8f, BRASS); break;
        case ST_ZIEGFELD: steps(x, y, w, h, 3, hot ? HOVER : FELT2, fade(L, open ? 1 : hot ? .8f : .35f), 1); break;
        default: box(x, y, w, h, r, hot ? HOVER : FELT2); frame(x, y, w, h, r, 1, fade(L, open ? 1 : hot ? .8f : .32f)); }
    }
    void track(float x, float y, float w, float t, bool hot) {   // a slider along y, t of the way to the right
        const Col L = LINE, A = BRASS; const float k = x + w * t, g = hot ? 1.18f : 1; const bool d = g_dark; switch (g_st) {
        case ST_VERNISSAGE: box(x, y - .5f, w, 1, 0, fade(L, .40f)); box(x, y - .9f, k - x, 1.8f, 0, CREAM); star(k, y, 9.5f * g, CREAM); break;
        case ST_ONYX: box(x, y - 1.5f, w, 3, 1.5f, SINK); box(x, y - 1.5f, tmax(3.f, k - x), 3, 1.5f, A); brass(k - 4 * g, y - 8.5f * g, 8 * g, 17 * g, 2, A); break;
        case ST_NOCTURNE: box(x, y - .5f, w, 1, 0, fade(L, .6f)); gem(k, y, 9 * g, L); gem(k, y, 7.2f * g, g_look.sel); break;
        case ST_NACRE: box(x, y - .6f, w, 1.2f, 0, fade(L, .7f)); pearl(k, y, 7.5f * g, true); break;
        case ST_ATELIER: box(x, y - .5f, w, 1.1f, 0, L); for (int i = 0; i <= 30; i++) { const float q = i % 10 == 0 ? 7.f : i % 5 == 0 ? 5.f : 3.f; box(x + w * i / 30 - .5f, y - q, 1, q, 0, fade(L, .65f)); } tri(V2(k, y), V2(k + 6 * g, y + 10 * g), V2(k - 6 * g, y + 10 * g), A); break;
        case ST_VITRINE: box(x, y - 3.5f, w, 7, 3.5f, d ? white(.16f) : fade(CREAM, .16f)); box(x, y - 3.5f, k - x + 3, 7, 3.5f, fade(A, .85f)); shadow(k - 7.5f, y - 7.5f, 15, 15, 7.5f, 6, 0, 2, dusk(.4f)); disc(k, y, 7.5f * g, HX(0xFBFEFF)); break;
        case ST_ECRIN: box(x, y - 2.5f, w, 5, 2.5f, SINK); box(x, y - 2.5f, tmax(5.f, k - x), 5, 2.5f, A); { const float r = 8 * g; shadow(k - r, y - r, 2 * r, 2 * r, r, 6, 0, 2, dusk(.5f)); box(k - r, y - r, 2 * r, 2 * r, r, g_look.sel); inner(k - r, y - r, 2 * r, 2 * r, r, 7, 1, 4, white(.5f)); } break;
        case ST_ZIEGFELD: for (int i = 0; i < 25; i++) { const float u = x + (w - 3.5f) * i / 24; const bool a = u <= k; const float q = a ? 7 * g : 4.f; box(u, y - q, 3.5f, 2 * q, 0, a ? A : fade(L, .30f)); } break;
        case ST_PORCELAIN: box(x, y - 2, w, 1, 0, fade(L, .6f)); box(x, y + 1, w, 1, 0, fade(L, .6f)); disc(k, y, 8 * g, solid()); ring(k, y, 7.5f * g, 1.6f, L); disc(k, y, 3.8f * g, L); break;
        case ST_TRAVERTINE: box(x, y - 4, w, 8, 4, g_look.sel); inner(x, y - 4, w, 8, 4, 5, 1.5f, 2, dusk(d ? .8f : .45f)); { const float r = 8.5f * g; shadow(k - r, y - r, 2 * r, 2 * r, r, 6, 1.5f, 4, dusk(.5f)); box(k - r, y - r, 2 * r, 2 * r, r, A); inner(k - r, y - r, 2 * r, 2 * r, r, 7, 2, 4, white(.42f)); } break;
        default: { const int n = 17; for (int i = 0; i < n; i++) { const float u = x + 5 + (w - 10) * i / (n - 1); disc(u, y, 4.3f, u <= k ? play(i) : fade(DIM, .35f)); } disc(k, y, 9 * g, white(1)); disc(k, y, 6 * g, A); } }
    }
    void pick(float x, float y, float w, float h, bool on) {   // behind a row or a tile that is chosen, or that the pointer is on
        const float r = tmin(g_th->corner, 6.f); if (!on) { box(x, y, w, h, r, HOVER); return; } if (g_st == ST_ONYX) shape(x, y, w, h, 1, 0, 9, g_look.sel); else box(x, y, w, h, r, g_look.sel); if (g_st == ST_NOCTURNE || g_st == ST_ZIEGFELD) frame(x, y, w, h, 0, 1, LINE);
    }
    void swatch(float x, float y, float r, Col c) { disc(x, y, r + 1, fade(CREAM, .35f)); disc(x, y, r, c); }
};
