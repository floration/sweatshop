// meshes.h - every model is built from code at startup: a handful of unit shapes that get stretched by instance transforms.
#pragma once
#include "base.h"

struct Vtx { float p[3]; float n[3]; u32 c; };
enum Mesh { M_CUBE, M_SPHERE, M_CYL, M_CONE, M_PRISM, M_MUSCLE, M_SKULL, M_HEART, M_BLADE, M_COUNT };
struct MeshRange { u32 first, count; };

struct MeshBuilder {
    std::vector<Vtx> v; MeshRange range[M_COUNT];
    void tri(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc, u32 ca, u32 cb, u32 cc) {
        Vtx t[3] = { { {a.x,a.y,a.z}, {na.x,na.y,na.z}, ca }, { {b.x,b.y,b.z}, {nb.x,nb.y,nb.z}, cb }, { {c.x,c.y,c.z}, {nc.x,nc.y,nc.z}, cc } };
        v.insert(v.end(), t, t + 3);
    }
    void flatTri(vec3 a, vec3 b, vec3 c, u32 col) { vec3 n = norm(cross(b - a, c - a)); tri(a, b, c, n, n, n, col, col, col); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, u32 col) { flatTri(a, b, c, col); flatTri(a, c, d, col); }
    void box(vec3 lo, vec3 hi, u32 col) {
        vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = V(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z);
        quad(p[0], p[4], p[6], p[2], col); quad(p[1], p[3], p[7], p[5], col);   // -x, +x
        quad(p[0], p[1], p[5], p[4], col); quad(p[2], p[6], p[7], p[3], col);   // -y, +y
        quad(p[0], p[2], p[3], p[1], col); quad(p[4], p[5], p[7], p[6], col);   // -z, +z
    }
    template<class F> void sphere(vec3 c, vec3 r, int lat, int lon, F colf) {
        auto P = [&](int i, int j) { float th = PI * i / lat, ph = 2 * PI * j / lon; return V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); };
        for (int i = 0; i < lat; i++) for (int j = 0; j < lon; j++) {
            vec3 a = P(i, j), b = P(i + 1, j), cc = P(i + 1, j + 1), d = P(i, j + 1);
            auto W = [&](vec3 u) { return c + vmul(u, r); }; auto N = [&](vec3 u) { return norm(V(u.x / r.x, u.y / r.y, u.z / r.z)); };
            if (i != 0) tri(W(a), W(d), W(cc), N(a), N(d), N(cc), colf(a), colf(d), colf(cc));
            if (i != lat - 1) tri(W(a), W(cc), W(b), N(a), N(cc), N(b), colf(a), colf(cc), colf(b));
        }
    }
    void begin(int m) { range[m].first = (u32)v.size(); }
    void end(int m) { range[m].count = (u32)v.size() - range[m].first; }
    void build() {
        u32 W = rgba(1, 1, 1);
        begin(M_CUBE); box(V(-.5f, -.5f, -.5f), V(.5f, .5f, .5f), W); end(M_CUBE);
        begin(M_SPHERE); sphere(V(0, 0, 0), V(.5f, .5f, .5f), 8, 12, [&](vec3) { return W; }); end(M_SPHERE);
        begin(M_CYL);
        { const int S = 10; for (int i = 0; i < S; i++) { float a0 = 2 * PI * i / S, a1 = 2 * PI * (i + 1) / S; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 p0 = d0 * .5f, p1 = d1 * .5f; tri(p0, p1 + V(0, 1, 0), p1, d0, d1, d1, W, W, W); tri(p0, p0 + V(0, 1, 0), p1 + V(0, 1, 0), d0, d0, d1, W, W, W);
            flatTri(V(0, 1, 0), p1 + V(0, 1, 0), p0 + V(0, 1, 0), W); flatTri(V(0, 0, 0), p0, p1, W); } }
        end(M_CYL);
        begin(M_CONE);
        { const int S = 10; for (int i = 0; i < S; i++) { float a0 = 2 * PI * i / S, a1 = 2 * PI * (i + 1) / S; vec3 d0 = V(cosf(a0), .5f, sinf(a0)), d1 = V(cosf(a1), .5f, sinf(a1));
            vec3 p0 = V(cosf(a0), 0, sinf(a0)) * .5f, p1 = V(cosf(a1), 0, sinf(a1)) * .5f; vec3 nt = norm(d0 + d1);
            tri(p0, V(0, 1, 0), p1, norm(d0), nt, norm(d1), W, rgba(.85f, .85f, .85f), W); flatTri(V(0, 0, 0), p0, p1, W); } }
        end(M_CONE);
        begin(M_PRISM);   // roof: ridge along z
        { vec3 a = V(-.5f, 0, -.5f), b = V(.5f, 0, -.5f), c = V(0, 1, -.5f), d = V(-.5f, 0, .5f), e = V(.5f, 0, .5f), f = V(0, 1, .5f);
          flatTri(a, c, b, W); flatTri(d, e, f, W); quad(a, d, f, c, W); quad(b, c, f, e, W); quad(a, b, e, d, W); }
        end(M_PRISM);
        begin(M_MUSCLE);   // a slab of striated meat: alternating fibre bands, slightly pinched in the middle
        { const int S = 6; for (int i = 0; i < S; i++) { float y0 = -.5f + i / (float)S, y1 = y0 + 1.0f / S; float w0 = .5f - .06f * sinf(PI * (i / (float)S)), w1 = .5f - .06f * sinf(PI * ((i + 1) / (float)S));
            u32 c = (i & 1) ? rgba(.78f, .78f, .78f) : W; vec3 p[8] = { V(-w0, y0, -w0), V(w0, y0, -w0), V(w1, y1, -w1), V(-w1, y1, -w1), V(-w0, y0, w0), V(w0, y0, w0), V(w1, y1, w1), V(-w1, y1, w1) };
            quad(p[0], p[3], p[2], p[1], c); quad(p[4], p[5], p[6], p[7], c); quad(p[0], p[4], p[7], p[3], c); quad(p[1], p[2], p[6], p[5], c);
            if (i == 0) quad(p[0], p[1], p[5], p[4], c); if (i == S - 1) quad(p[3], p[7], p[6], p[2], c); } }
        end(M_MUSCLE);
        begin(M_SKULL);    // cranium with sockets facing -z, a jaw with teeth
        { u32 dark = rgba(.08f, .05f, .05f);
          sphere(V(0, .08f, 0), V(.42f, .4f, .46f), 8, 12, [&](vec3 u) {
              vec3 e1 = norm(V(.42f, .15f, -1)), e2 = norm(V(-.42f, .15f, -1)), ns = norm(V(0, -.25f, -1));
              if (dot(u, e1) > .93f || dot(u, e2) > .93f || dot(u, ns) > .97f) return dark; return W; });
          box(V(-.26f, -.38f, -.38f), V(.26f, -.16f, .05f), rgba(.92f, .9f, .85f));
          for (int i = 0; i < 5; i++) { float x = -.2f + i * .1f; box(V(x - .03f, -.2f, -.42f), V(x + .03f, -.1f, -.36f), W); } }
        end(M_SKULL);
        begin(M_HEART);    // a sphere crawling with veins
        sphere(V(0, 0, 0), V(.5f, .5f, .5f), 10, 14, [&](vec3 u) { float s = sinf(u.x * 9 + sinf(u.y * 7) * 2) * sinf(u.z * 8 + u.y * 5); return fabsf(s) < .18f ? rgba(.35f, .2f, .45f) : W; });
        end(M_HEART);
        begin(M_BLADE);    // a hooked talon: flat, tapering, curling toward +z; base at y=0, length 1
        { const int S = 6; for (int i = 0; i < S; i++) { float t0 = i / (float)S, t1 = (i + 1) / (float)S;
            auto C = [&](float t) { return V(0, sinf(t * 1.4f) / 1.4f, (1 - cosf(t * 1.4f)) / 1.4f * .9f); };
            auto Wd = [&](float t) { return .22f * (1 - t) + .01f; };
            vec3 a = C(t0), b = C(t1); float wa = Wd(t0), wb = Wd(t1); float th = .05f;
            vec3 a0 = a + V(-th, 0, -wa * .5f), a1 = a + V(th, 0, -wa * .5f), a2 = a + V(th, 0, wa * .5f), a3 = a + V(-th, 0, wa * .5f);
            vec3 b0 = b + V(-th * .5f, 0, -wb * .5f), b1 = b + V(th * .5f, 0, -wb * .5f), b2 = b + V(th * .5f, 0, wb * .5f), b3 = b + V(-th * .5f, 0, wb * .5f);
            quad(a0, b0, b1, a1, W); quad(a1, b1, b2, a2, W); quad(a2, b2, b3, a3, W); quad(a3, b3, b0, a0, W); if (!i) quad(a0, a1, a2, a3, W); } }
        end(M_BLADE);
    }
};
