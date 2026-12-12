// mesh.h - chunky low-poly shapes, emitted as plain triangles, and a 5x7 pixel font for the screen.
#pragma once
#include "render.h"

struct Mesh {
    std::vector<Vtx>* o; float tex = 0;   // tex: texture for lit surfaces (2 grass, 3 dirt, 4 stone, 5 wood, 6 leaves); 0 leaves them plain
    void v(vec3 p, vec3 n, vec3 c, float a) { if (tex > 0 && a > 0.75f) a = tex; Vtx x = { { p.x, p.y, p.z }, { n.x, n.y, n.z }, { c.x, c.y, c.z, a } }; o->push_back(x); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 n, vec3 col, float m) { v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, float m) { tri(a, b, c, n, col, m); tri(a, c, d, n, col, m); }
    // a,b along the top edge, c,d bottom; colours top/bottom for a little ambient occlusion
    void quad2(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 ct, vec3 cb, float m) { v(a, n, ct, m); v(b, n, ct, m); v(c, n, cb, m); v(a, n, ct, m); v(c, n, cb, m); v(d, n, cb, m); }
    void box(vec3 lo, vec3 hi, vec3 top, vec3 side, float m = 1, float ao = 0.75f, bool bottom = false) {
        vec3 sb = side * ao;
        quad(V(lo.x, hi.y, lo.z), V(hi.x, hi.y, lo.z), V(hi.x, hi.y, hi.z), V(lo.x, hi.y, hi.z), V(0, 1, 0), top, m);
        quad2(V(lo.x, hi.y, hi.z), V(hi.x, hi.y, hi.z), V(hi.x, lo.y, hi.z), V(lo.x, lo.y, hi.z), V(0, 0, 1), side, sb, m);
        quad2(V(hi.x, hi.y, lo.z), V(lo.x, hi.y, lo.z), V(lo.x, lo.y, lo.z), V(hi.x, lo.y, lo.z), V(0, 0, -1), side, sb, m);
        quad2(V(hi.x, hi.y, hi.z), V(hi.x, hi.y, lo.z), V(hi.x, lo.y, lo.z), V(hi.x, lo.y, hi.z), V(1, 0, 0), side, sb, m);
        quad2(V(lo.x, hi.y, lo.z), V(lo.x, hi.y, hi.z), V(lo.x, lo.y, hi.z), V(lo.x, lo.y, lo.z), V(-1, 0, 0), side, sb, m);
        if (bottom) quad(V(lo.x, lo.y, lo.z), V(hi.x, lo.y, lo.z), V(hi.x, lo.y, hi.z), V(lo.x, lo.y, hi.z), V(0, -1, 0), side * 0.5f, m);
    }
    void cube(vec3 c, float hx, float hy, float hz, vec3 col, float m = 1) { box(c - V(hx, hy, hz), c + V(hx, hy, hz), col, col * 0.92f, m, 0.85f, true); }
    // oriented box: centre, unit axes, half sizes
    void obox(vec3 c, vec3 ax, vec3 ay, vec3 az, float hx, float hy, float hz, vec3 col, float m = 1) {
        vec3 X = ax * hx, Y = ay * hy, Z = az * hz; vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = c + X * ((i & 1) ? 1.f : -1.f) + Y * ((i & 2) ? 1.f : -1.f) + Z * ((i & 4) ? 1.f : -1.f);
        quad(p[2], p[3], p[7], p[6], ay, col, m); quad(p[0], p[1], p[5], p[4], ay * -1, col * 0.6f, m);
        quad(p[1], p[3], p[7], p[5], ax, col * 0.95f, m); quad(p[0], p[2], p[6], p[4], ax * -1, col * 0.95f, m);
        quad(p[4], p[5], p[7], p[6], az, col * 0.95f, m); quad(p[0], p[1], p[3], p[2], az * -1, col * 0.95f, m);
    }
    // n-sided upright cylinder, flat shaded
    void cyl(vec3 c, float r, float h, int n, vec3 top, vec3 side, float rot = 0, float m = 1, float r2 = -1) {
        if (r2 < 0) r2 = r;
        for (int i = 0; i < n; i++) {
            float a0 = rot + 2 * PI * i / n, a1 = rot + 2 * PI * (i + 1) / n, am = (a0 + a1) * 0.5f;
            vec3 b0 = c + V(cosf(a0) * r, 0, sinf(a0) * r), b1 = c + V(cosf(a1) * r, 0, sinf(a1) * r), t0 = c + V(cosf(a0) * r2, h, sinf(a0) * r2), t1 = c + V(cosf(a1) * r2, h, sinf(a1) * r2);
            vec3 nn = norm(V(cosf(am), (r - r2) / tmax(h, 0.01f), sinf(am)));
            quad2(t0, t1, b1, b0, nn, side, side * 0.8f, m); tri(c + V(0, h, 0), t1, t0, V(0, 1, 0), top, m);
        }
    }
    // two cones back to back: a crystal
    void gem(vec3 c, float r, float hUp, float hDown, int n, vec3 col, float rot, float m) {
        for (int i = 0; i < n; i++) {
            float a0 = rot + 2 * PI * i / n, a1 = rot + 2 * PI * (i + 1) / n; vec3 p0 = c + V(cosf(a0) * r, 0, sinf(a0) * r), p1 = c + V(cosf(a1) * r, 0, sinf(a1) * r);
            vec3 top = c + V(0, hUp, 0), bot = c - V(0, hDown, 0); vec3 n1 = norm(cross(p1 - top, p0 - top)), n2 = norm(cross(p0 - bot, p1 - bot));
            float k = 0.85f + 0.15f * (i & 1); tri(top, p0, p1, n1, col * k, m); tri(bot, p1, p0, n2, col * (k * 0.8f), m);
        }
    }
};

// ---------------------------------------------------------------- font
struct Glyph { char c; u8 r[7]; };
static const Glyph FONT[] = {
    {'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},
    {'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},{'J',{7,2,2,2,2,18,12}},
    {'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},{'M',{17,27,21,21,17,17,17}},{'N',{17,17,25,21,19,17,17}},{'O',{14,17,17,17,17,17,14}},
    {'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},
    {'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},{'Y',{17,17,17,10,4,4,4}},
    {'Z',{31,1,2,4,8,16,31}},{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},{'3',{31,2,4,2,1,17,14}},
    {'4',{2,6,10,18,31,2,2}},{'5',{31,16,30,1,1,17,14}},{'6',{6,8,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},
    {'9',{14,17,17,15,1,2,12}},{'.',{0,0,0,0,0,12,12}},{',',{0,0,0,0,12,4,8}},{'!',{4,4,4,4,4,0,4}},{'?',{14,17,1,2,4,0,4}},
    {':',{0,12,12,0,12,12,0}},{'\'',{4,4,8,0,0,0,0}},{'-',{0,0,0,31,0,0,0}},{'/',{0,1,2,4,8,16,0}},{'(',{2,4,8,8,8,4,2}},
    {')',{8,4,2,2,2,4,8}},{'+',{0,4,4,31,4,4,0}},{'<',{2,4,8,16,8,4,2}},{'>',{8,4,2,1,2,4,8}},{'=',{0,0,31,0,31,0,0}},{'*',{0,4,21,14,21,4,0}},
};
static const u8* glyphOf(char c) { if (c >= 'a' && c <= 'z') c -= 32; for (const Glyph& g : FONT) if (g.c == c) return g.r; return 0; }

struct Ui {
    std::vector<Vtx>* o; float W, H;
    void rect(float x, float y, float w, float h, vec3 col, float a) {   // pixels, top-left origin
        float x0 = x / W * 2 - 1, y0 = y / H * 2 - 1, x1 = (x + w) / W * 2 - 1, y1 = (y + h) / H * 2 - 1; vec3 pc = col * a;
        Vtx q[6] = { {{x0,y0,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{x1,y0,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{x1,y1,0},{0,0,1},{pc.x,pc.y,pc.z,a}},
                     {{x0,y0,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{x1,y1,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{x0,y1,0},{0,0,1},{pc.x,pc.y,pc.z,a}} };
        o->insert(o->end(), q, q + 6);
    }
    static float textW(const char* s, float px) { return strlen(s) * 6 * px - px; }
    void text(const char* s, float x, float y, float px, vec3 col, float a = 1, bool shadow = true) {
        if (shadow) text(s, x + px * 0.7f, y + px * 0.7f, px, V(0.05f, 0.08f, 0.12f), a * 0.55f, false);
        for (const char* p = s; *p; p++, x += 6 * px) { const u8* g = glyphOf(*p); if (!g) continue; for (int r = 0; r < 7; r++) for (int c = 0; c < 5; c++) if (g[r] >> (4 - c) & 1) rect(x + c * px, y + r * px, px, px, col, a); }
    }
    void textC(const char* s, float cx, float y, float px, vec3 col, float a = 1) { text(s, cx - textW(s, px) * 0.5f, y, px, col, a); }
};
