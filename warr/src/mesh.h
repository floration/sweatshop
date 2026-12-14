// mesh.h - chunky low-poly shapes, emitted as plain triangles, and a 5x7 pixel font for the screen.
#pragma once
#include "render.h"

struct Mesh {
    std::vector<Vtx>* o; float tex = 0;   // tex: texture for lit surfaces; 0 leaves them plain
    void v(vec3 p, vec3 n, vec3 c, float a) { if (tex > 0 && a > 0.75f && a < 7.5f) a = tex; Vtx x = { { p.x, p.y, p.z }, { n.x, n.y, n.z }, { c.x, c.y, c.z, a } }; o->push_back(x); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 n, vec3 col, float m) { v(a, n, col, m); v(b, n, col, m); v(c, n, col, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, float m) { tri(a, b, c, n, col, m); tri(a, c, d, n, col, m); }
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
        quad(p[1], p[3], p[7], p[5], ax, col * 0.9f, m); quad(p[0], p[2], p[6], p[4], ax * -1, col * 0.9f, m);
        quad(p[4], p[5], p[7], p[6], az, col * 0.95f, m); quad(p[0], p[1], p[3], p[2], az * -1, col * 0.85f, m);
    }
    // n-sided upright cylinder / cone, flat shaded
    void cyl(vec3 c, float r, float h, int n, vec3 top, vec3 side, float rot = 0, float m = 1, float r2 = -1) {
        if (r2 < 0) r2 = r;
        for (int i = 0; i < n; i++) {
            float a0 = rot + 2 * PI * i / n, a1 = rot + 2 * PI * (i + 1) / n, am = (a0 + a1) * 0.5f;
            vec3 b0 = c + V(cosf(a0) * r, 0, sinf(a0) * r), b1 = c + V(cosf(a1) * r, 0, sinf(a1) * r), t0 = c + V(cosf(a0) * r2, h, sinf(a0) * r2), t1 = c + V(cosf(a1) * r2, h, sinf(a1) * r2);
            vec3 nn = norm(V(cosf(am), (r - r2) / tmax(h, 0.01f), sinf(am)));
            quad2(t0, t1, b1, b0, nn, side, side * 0.8f, m); if (r2 > 0.001f) tri(c + V(0, h, 0), t1, t0, V(0, 1, 0), top, m);
        }
    }
    void gem(vec3 c, float r, float hUp, float hDown, int n, vec3 col, float rot, float m) {
        for (int i = 0; i < n; i++) {
            float a0 = rot + 2 * PI * i / n, a1 = rot + 2 * PI * (i + 1) / n; vec3 p0 = c + V(cosf(a0) * r, 0, sinf(a0) * r), p1 = c + V(cosf(a1) * r, 0, sinf(a1) * r);
            vec3 top = c + V(0, hUp, 0), bot = c - V(0, hDown, 0); vec3 n1 = norm(cross(p1 - top, p0 - top)), n2 = norm(cross(p0 - bot, p1 - bot));
            float k = 0.85f + 0.15f * (i & 1); tri(top, p0, p1, n1, col * k, m); tri(bot, p1, p0, n2, col * (k * 0.8f), m);
        }
    }
    // flat ribbon on the ground (for arrows and lines on the map), from a to b, width w, at height y
    void strip(vec3 a, vec3 b, float w, vec3 col, float m) {
        vec3 d = b - a; d.y = 0; vec3 s = norm(V(-d.z, 0, d.x)) * (w * 0.5f);
        quad(a - s, a + s, b + s, b - s, V(0, 1, 0), col, m);
    }
};

// A local frame for building models: origin, axes, scale.
struct Fr {
    vec3 o, ax, ay, az; float s;
    vec3 P(float x, float y, float z) const { return o + ax * (x * s) + ay * (y * s) + az * (z * s); }
    vec3 D(float x, float y, float z) const { return ax * x + ay * y + az * z; }
    // a child frame at local point (x,y,z), pitched by `pitch` around the local x axis
    Fr pitched(float x, float y, float z, float pitch) const { Fr f = *this; f.o = P(x, y, z); float c = cosf(pitch), sn = sinf(pitch); f.ay = ay * c + az * sn; f.az = az * c - ay * sn; return f; }
    Fr rolled(float roll) const { Fr f = *this; float c = cosf(roll), sn = sinf(roll); f.ax = ax * c + ay * sn; f.ay = ay * c - ax * sn; return f; }
    Fr yawed(float x, float y, float z, float yaw) const { Fr f = *this; f.o = P(x, y, z); float c = cosf(yaw), sn = sinf(yaw); f.ax = ax * c - az * sn; f.az = az * c + ax * sn; return f; }
};
static inline Fr frameAt(vec3 o, float yaw, float s) { Fr f; f.o = o; f.s = s; float c = cosf(yaw), sn = sinf(yaw); f.az = V(sn, 0, c); f.ax = V(c, 0, -sn); f.ay = V(0, 1, 0); return f; }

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
    {'%',{24,25,2,4,8,19,3}},{'#',{10,31,10,10,10,31,10}},{'[',{14,8,8,8,8,8,14}},{']',{14,2,2,2,2,2,14}},{'"',{10,10,0,0,0,0,0}},{'_',{0,0,0,0,0,0,31}},
    {'&',{12,18,20,8,21,18,13}},{';',{0,12,12,0,12,4,8}},{'|',{4,4,4,4,4,4,4}},{'^',{4,10,17,0,0,0,0}},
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
    void frame(float x, float y, float w, float h, vec3 col, float a) { rect(x, y, w, 1, col, a); rect(x, y + h - 1, w, 1, col, a); rect(x, y, 1, h, col, a); rect(x + w - 1, y, 1, h, col, a); }
    void line(float x0, float y0, float x1, float y1, vec3 col, float a, float wd = 1) {
        float dx = x1 - x0, dy = y1 - y0; float l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) return; float nx = -dy / l * wd * 0.5f, ny = dx / l * wd * 0.5f;
        auto P = [&](float x, float y) { return V(x / W * 2 - 1, y / H * 2 - 1, 0); }; vec3 pc = col * a;
        vec3 p0 = P(x0 + nx, y0 + ny), p1 = P(x1 + nx, y1 + ny), p2 = P(x1 - nx, y1 - ny), p3 = P(x0 - nx, y0 - ny);
        Vtx q[6] = { {{p0.x,p0.y,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{p1.x,p1.y,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{p2.x,p2.y,0},{0,0,1},{pc.x,pc.y,pc.z,a}},
                     {{p0.x,p0.y,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{p2.x,p2.y,0},{0,0,1},{pc.x,pc.y,pc.z,a}}, {{p3.x,p3.y,0},{0,0,1},{pc.x,pc.y,pc.z,a}} };
        o->insert(o->end(), q, q + 6);
    }
    static float textW(const char* s, float px) { return strlen(s) * 6 * px - px; }
    void text(const char* s, float x, float y, float px, vec3 col, float a = 1, bool shadow = true) {
        if (shadow) text(s, x + px, y + px, px, V(0.03f, 0.03f, 0.04f), a * 0.7f, false);
        for (const char* p = s; *p; p++, x += 6 * px) { const u8* g = glyphOf(*p); if (!g) continue; for (int r = 0; r < 7; r++) { int c = 0; while (c < 5) { if (g[r] >> (4 - c) & 1) { int c2 = c; while (c2 < 5 && (g[r] >> (4 - c2) & 1)) c2++; rect(x + c * px, y + r * px, px * (c2 - c), px, col, a); c = c2; } else c++; } } }
    }
    void textC(const char* s, float cx, float y, float px, vec3 col, float a = 1) { text(s, cx - textW(s, px) * 0.5f, y, px, col, a); }
    void textR(const char* s, float rx, float y, float px, vec3 col, float a = 1) { text(s, rx - textW(s, px), y, px, col, a); }
    // word-wrapped text; returns the height used
    float para(const char* s, float x, float y, float w, float px, vec3 col, float a = 1) {
        int cols = tmax(1, (int)(w / (6 * px))); std::string line, word; float yy = y; const char* p = s;
        auto flush = [&]() { if (!line.empty()) { text(line.c_str(), x, yy, px, col, a); } yy += 9 * px; line.clear(); };
        while (true) {
            char ch = *p;
            if (ch == ' ' || ch == '\n' || ch == 0) {
                if (!word.empty()) { if ((int)(line.size() + (line.empty() ? 0 : 1) + word.size()) > cols) flush(); if (!line.empty()) line += ' '; line += word; word.clear(); }
                if (ch == '\n') flush(); if (ch == 0) { if (!line.empty()) flush(); break; }
            } else word += ch;
            p++;
        }
        return yy - y;
    }
};
