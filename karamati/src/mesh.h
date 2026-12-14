// mesh.h - the six primitive shapes everything in the world is built from. Unit sized, centred on the origin.
#pragma once
#include "base.h"

enum Prim { PR_CUBE, PR_SPHERE, PR_CYL, PR_CONE, PR_TORUS, PR_PLANE, PR_GRID, PR_COUNT };
struct Vtx { float p[3], n[3], o[3]; };   // o: rounded "outward" direction for the outline hull
struct MeshRange { u32 first, count; };

struct MeshBuilder {
    std::vector<Vtx> v; MeshRange range[PR_COUNT];
    void vt(vec3 p, vec3 n, vec3 o) { Vtx x; x.p[0] = p.x; x.p[1] = p.y; x.p[2] = p.z; x.n[0] = n.x; x.n[1] = n.y; x.n[2] = n.z; o = norm(o); x.o[0] = o.x; x.o[1] = o.y; x.o[2] = o.z; v.push_back(x); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc) { vt(a, na, a); vt(b, nb, b); vt(c, nc, c); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n) { tri(a, b, c, n, n, n); tri(a, c, d, n, n, n); }
    void begin(int p) { range[p].first = (u32)v.size(); }
    void end(int p) { range[p].count = (u32)v.size() - range[p].first; }
    void build() {
        const float h = 0.5f;
        begin(PR_CUBE);
        for (int f = 0; f < 6; f++) {
            int ax = f / 2; float s = (f & 1) ? 1.0f : -1.0f; vec3 n = V(0, 0, 0); (&n.x)[ax] = s;
            vec3 u = V(0, 0, 0), w = V(0, 0, 0); (&u.x)[(ax + 1) % 3] = 1; (&w.x)[(ax + 2) % 3] = 1; if (s < 0) { vec3 t = u; u = w; w = t; }
            vec3 c = n * h; quad(c - u * h - w * h, c + u * h - w * h, c + u * h + w * h, c - u * h + w * h, n);
        }
        end(PR_CUBE);
        begin(PR_SPHERE);
        { const int SU = 28, SV = 16; auto P = [&](int i, int j) { float th = j * PI / SV, ph = i * 2 * PI / SU; return V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); };
          for (int j = 0; j < SV; j++) for (int i = 0; i < SU; i++) { vec3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1);
              if (j > 0) tri(a * h, b * h, c * h, a, b, c); if (j < SV - 1) tri(a * h, c * h, d * h, a, c, d); } }
        end(PR_SPHERE);
        const int SEG = 24;
        begin(PR_CYL);
        for (int i = 0; i < SEG; i++) { float a0 = i * 2 * PI / SEG, a1 = (i + 1) * 2 * PI / SEG; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 b0 = d0 * h - V(0, h, 0), b1 = d1 * h - V(0, h, 0), t0 = d0 * h + V(0, h, 0), t1 = d1 * h + V(0, h, 0);
            vt(b0, d0, b0); vt(t1, d1, t1); vt(b1, d1, b1); vt(b0, d0, b0); vt(t0, d0, t0); vt(t1, d1, t1);
            vec3 up = V(0, 1, 0), tc = V(0, h, 0), bc = V(0, -h, 0); vt(tc, up, tc + d0 * 0.01f); vt(t1, up, t1); vt(t0, up, t0); vt(bc, -up, bc + d0 * 0.01f); vt(b0, -up, b0); vt(b1, -up, b1); }
        end(PR_CYL);
        begin(PR_CONE);
        for (int i = 0; i < SEG; i++) { float a0 = i * 2 * PI / SEG, a1 = (i + 1) * 2 * PI / SEG, am = (a0 + a1) * 0.5f; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1)), dm = V(cosf(am), 0, sinf(am));
            vec3 b0 = d0 * h - V(0, h, 0), b1 = d1 * h - V(0, h, 0), tip = V(0, h, 0); vec3 n0 = norm(d0 + V(0, 0.5f, 0)), n1 = norm(d1 + V(0, 0.5f, 0)), nm = norm(dm + V(0, 0.5f, 0));
            vt(b0, n0, b0); vt(tip, nm, tip); vt(b1, n1, b1); vec3 bc = V(0, -h, 0); vt(bc, V(0, -1, 0), bc + d0 * 0.01f); vt(b0, V(0, -1, 0), b0); vt(b1, V(0, -1, 0), b1); }
        end(PR_CONE);
        begin(PR_TORUS);
        { const float R = 0.35f, r = 0.15f; const int TU = 28, TV = 12; auto P = [&](int i, int j, vec3& n) { float a = i * 2 * PI / TU, b = j * 2 * PI / TV; vec3 d = V(cosf(a), 0, sinf(a)); n = d * cosf(b) + V(0, sinf(b), 0); return d * R + n * r; };
          for (int i = 0; i < TU; i++) for (int j = 0; j < TV; j++) { vec3 na, nb, nc, nd; vec3 a = P(i, j, na), b = P(i + 1, j, nb), c = P(i + 1, j + 1, nc), d = P(i, j + 1, nd);
              vt(a, na, na); vt(b, nb, nb); vt(c, nc, nc); vt(a, na, na); vt(c, nc, nc); vt(d, nd, nd); } }
        end(PR_TORUS);
        begin(PR_PLANE);
        {   // the ground: a grid that is fine in the middle and coarse at the edge, so the world can curve away smoothly
            const int G = 64; vec3 n = V(0, 1, 0); auto g = [&](int i) { float t = -1 + 2.0f * i / G; return t * fabsf(t) * h; };
            for (int j = 0; j < G; j++) for (int i = 0; i < G; i++) quad(V(g(i), 0, g(j)), V(g(i), 0, g(j + 1)), V(g(i + 1), 0, g(j + 1)), V(g(i + 1), 0, g(j)), n); }
        end(PR_PLANE);
        begin(PR_GRID);   // decals and big shadows: an even grid so they bend with the ground
        { const int G = 20; vec3 n = V(0, 1, 0); auto g = [&](int i) { return (-1 + 2.0f * i / G) * h; };
          for (int j = 0; j < G; j++) for (int i = 0; i < G; i++) quad(V(g(i), 0, g(j)), V(g(i), 0, g(j + 1)), V(g(i + 1), 0, g(j + 1)), V(g(i + 1), 0, g(j)), n); }
        end(PR_GRID);
    }
};

// local bounding box of a primitive (unit shapes)
static inline void primBounds(int p, vec3& lo, vec3& hi) {
    lo = V(-0.5f, -0.5f, -0.5f); hi = V(0.5f, 0.5f, 0.5f);
    if (p == PR_TORUS) { lo = V(-0.5f, -0.15f, -0.5f); hi = V(0.5f, 0.15f, 0.5f); }
    if (p == PR_PLANE || p == PR_GRID) { lo.y = hi.y = 0; }
}
