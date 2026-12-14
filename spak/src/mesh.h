// mesh.h - the primitive shapes every model is assembled from. Unit sized, centred on the origin.
#pragma once
#include "base.h"

enum Prim { PR_BOX, PR_CUBE, PR_SPHERE, PR_DOME, PR_CYL, PR_CONE, PR_TORUS, PR_RING, PR_DISH, PR_ROCK, PR_PLANE, PR_WEDGE, PR_COUNT };
struct Vtx { float p[3], n[3]; };
struct MeshRange { u32 first, count; };

struct MeshBuilder {
    std::vector<Vtx> v; MeshRange range[PR_COUNT];
    void vt(vec3 p, vec3 n) { Vtx x; x.p[0] = p.x; x.p[1] = p.y; x.p[2] = p.z; x.n[0] = n.x; x.n[1] = n.y; x.n[2] = n.z; v.push_back(x); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 na, vec3 nb, vec3 nc) { vt(a, na); vt(b, nb); vt(c, nc); }
    void triFlat(vec3 a, vec3 b, vec3 c) { vec3 n = norm(cross(b - a, c - a)); tri(a, b, c, n, n, n); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n) { tri(a, b, c, n, n, n); tri(a, c, d, n, n, n); }
    void begin(int p) { range[p].first = (u32)v.size(); }
    void end(int p) { range[p].count = (u32)v.size() - range[p].first; }
    static vec3 sph(float th, float ph) { return V(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); }

    void build() {
        const float h = 0.5f;
        // rounded box: a subdivided cube whose edge bands are bent onto quarter circles
        begin(PR_BOX);
        { const float b = 0.07f; const float S[] = { -h, -h + b * 0.62f, -h + b * 0.92f, -h + b, h - b, h - b * 0.92f, h - b * 0.62f, h }; const int NS = 8;
          auto mapP = [&](vec3 p, vec3& n) { vec3 in = V(clampf(p.x, -h + b, h - b), clampf(p.y, -h + b, h - b), clampf(p.z, -h + b, h - b)); vec3 d = p - in; n = norm(d); return in + n * b; };
          for (int f = 0; f < 6; f++) {
              int ax = f / 2; float s = (f & 1) ? 1.0f : -1.0f;
              int ua = (ax + 1) % 3, wa = (ax + 2) % 3;
              for (int i = 0; i < NS - 1; i++) for (int j = 0; j < NS - 1; j++) {
                  vec3 c[4]; vec3 nn[4]; int ii[4] = { i, i + 1, i + 1, i }, jj[4] = { j, j, j + 1, j + 1 };
                  for (int k = 0; k < 4; k++) { vec3 p = V(0, 0, 0); (&p.x)[ax] = s * h; (&p.x)[ua] = S[ii[k]]; (&p.x)[wa] = S[jj[k]]; c[k] = mapP(p, nn[k]); }
                  if (s > 0) { tri(c[0], c[1], c[2], nn[0], nn[1], nn[2]); tri(c[0], c[2], c[3], nn[0], nn[2], nn[3]); }
                  else { tri(c[0], c[2], c[1], nn[0], nn[2], nn[1]); tri(c[0], c[3], c[2], nn[0], nn[3], nn[2]); }
              } } }
        end(PR_BOX);
        begin(PR_CUBE);
        for (int f = 0; f < 6; f++) {
            int ax = f / 2; float s = (f & 1) ? 1.0f : -1.0f; vec3 n = V(0, 0, 0); (&n.x)[ax] = s;
            vec3 u = V(0, 0, 0), w = V(0, 0, 0); (&u.x)[(ax + 1) % 3] = 1; (&w.x)[(ax + 2) % 3] = 1; if (s < 0) { vec3 t = u; u = w; w = t; }
            vec3 c = n * h; quad(c - u * h - w * h, c + u * h - w * h, c + u * h + w * h, c - u * h + w * h, n);
        }
        end(PR_CUBE);
        begin(PR_SPHERE);
        { const int SU = 36, SV = 20;
          for (int j = 0; j < SV; j++) for (int i = 0; i < SU; i++) { vec3 a = sph(j * PI / SV, i * 2 * PI / SU), b = sph(j * PI / SV, (i + 1) * 2 * PI / SU), c = sph((j + 1) * PI / SV, (i + 1) * 2 * PI / SU), d = sph((j + 1) * PI / SV, i * 2 * PI / SU);
              if (j > 0) tri(a * h, c * h, b * h, a, c, b); if (j < SV - 1) tri(a * h, d * h, c * h, a, d, c); } }
        end(PR_SPHERE);
        begin(PR_DOME);   // upper hemisphere, flat base at y = 0, radius 0.5
        { const int SU = 32, SV = 8;
          for (int j = 0; j < SV; j++) for (int i = 0; i < SU; i++) { float t0 = j * 0.5f * PI / SV, t1 = (j + 1) * 0.5f * PI / SV; vec3 a = sph(t0, i * 2 * PI / SU), b = sph(t0, (i + 1) * 2 * PI / SU), c = sph(t1, (i + 1) * 2 * PI / SU), d = sph(t1, i * 2 * PI / SU);
              if (j > 0) tri(a * h, c * h, b * h, a, c, b); tri(a * h, d * h, c * h, a, d, c); }
          for (int i = 0; i < SU; i++) { float a0 = i * 2 * PI / SU, a1 = (i + 1) * 2 * PI / SU; vec3 p0 = V(cosf(a0), 0, sinf(a0)) * h, p1 = V(cosf(a1), 0, sinf(a1)) * h; tri(V(0, 0, 0), p0, p1, V(0, -1, 0), V(0, -1, 0), V(0, -1, 0)); } }
        end(PR_DOME);
        const int SEG = 32;
        begin(PR_CYL);
        for (int i = 0; i < SEG; i++) { float a0 = i * 2 * PI / SEG, a1 = (i + 1) * 2 * PI / SEG; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 b0 = d0 * h - V(0, h, 0), b1 = d1 * h - V(0, h, 0), t0 = d0 * h + V(0, h, 0), t1 = d1 * h + V(0, h, 0);
            tri(b0, t1, b1, d0, d1, d1); tri(b0, t0, t1, d0, d0, d1);
            vec3 up = V(0, 1, 0); tri(V(0, h, 0), t1, t0, up, up, up); tri(V(0, -h, 0), b0, b1, -up, -up, -up); }
        end(PR_CYL);
        begin(PR_CONE);
        for (int i = 0; i < SEG; i++) { float a0 = i * 2 * PI / SEG, a1 = (i + 1) * 2 * PI / SEG, am = (a0 + a1) * 0.5f; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1)), dm = V(cosf(am), 0, sinf(am));
            vec3 b0 = d0 * h - V(0, h, 0), b1 = d1 * h - V(0, h, 0), tip = V(0, h, 0); vec3 n0 = norm(d0 + V(0, 0.5f, 0)), n1 = norm(d1 + V(0, 0.5f, 0)), nm = norm(dm + V(0, 0.5f, 0));
            tri(b0, tip, b1, n0, nm, n1); tri(V(0, -h, 0), b0, b1, V(0, -1, 0), V(0, -1, 0), V(0, -1, 0)); }
        end(PR_CONE);
        auto torus = [&](float R, float r, int TU, int TV) {
            auto P = [&](int i, int j, vec3& n) { float a = i * 2 * PI / TU, b = j * 2 * PI / TV; vec3 d = V(cosf(a), 0, sinf(a)); n = d * cosf(b) + V(0, sinf(b), 0); return d * R + n * r; };
            for (int i = 0; i < TU; i++) for (int j = 0; j < TV; j++) { vec3 na, nb, nc, nd; vec3 a = P(i, j, na), b = P(i + 1, j, nb), c = P(i + 1, j + 1, nc), d = P(i, j + 1, nd);
                tri(a, b, c, na, nb, nc); tri(a, c, d, na, nc, nd); } };
        begin(PR_TORUS); torus(0.38f, 0.12f, 48, 16); end(PR_TORUS);
        begin(PR_RING); torus(0.47f, 0.03f, 48, 8); end(PR_RING);
        begin(PR_DISH);   // shallow paraboloid opening toward +Y, two-sided (inner and outer skins), rim radius 0.5
        { const int SU = 32, SR = 8; auto P = [&](int i, int j) { float r = j * h / SR, a = i * 2 * PI / SU; return V(r * cosf(a), 0.8f * r * r, r * sinf(a)); };
          auto N = [&](int i, int j) { float r = j * h / SR, a = i * 2 * PI / SU; return norm(V(-1.6f * r * cosf(a), 1, -1.6f * r * sinf(a))); };
          for (int j = 0; j < SR; j++) for (int i = 0; i < SU; i++) {
              vec3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1); vec3 na = N(i, j), nb = N(i + 1, j), nc = N(i + 1, j + 1), nd = N(i, j + 1);
              tri(a, c, b, na, nc, nb); tri(a, d, c, na, nd, nc);
              vec3 o = V(0, -0.012f, 0); tri(a + o, b + o, c + o, -na, -nb, -nc); tri(a + o, c + o, d + o, -na, -nc, -nd); } }
        end(PR_DISH);
        begin(PR_ROCK);   // faceted lumpy rock, flat shaded
        { const int SU = 18, SV = 11; std::vector<vec3> pts((SU + 1) * (SV + 1));
          for (int j = 0; j <= SV; j++) for (int i = 0; i <= SU; i++) { vec3 d = sph(j * PI / SV, (i % SU) * 2 * PI / SU);
              float r = 0.5f * (0.78f + 0.22f * sinf(d.x * 3.1f + 1.3f) * cosf(d.z * 2.7f) + 0.1f * sinf(d.y * 7.0f + d.x * 5.0f) + 0.06f * hashf((u32)(i % SU) * 131 + j * 7));
              if (j == 0 || j == SV) r = 0.5f * 0.8f; pts[j * (SU + 1) + i] = d * r; }
          for (int j = 0; j < SV; j++) for (int i = 0; i < SU; i++) { vec3 a = pts[j * (SU + 1) + i], b = pts[j * (SU + 1) + i + 1], c = pts[(j + 1) * (SU + 1) + i + 1], d = pts[(j + 1) * (SU + 1) + i];
              if (j > 0) triFlat(a, c, b); if (j < SV - 1) triFlat(a, d, c); } }
        end(PR_ROCK);
        begin(PR_PLANE);
        { vec3 n = V(0, 1, 0); quad(V(-h, 0, -h), V(-h, 0, h), V(h, 0, h), V(h, 0, -h), n); }
        end(PR_PLANE);
        begin(PR_WEDGE);   // triangular prism: right angle at (-x,-y), sloping face toward +x+y
        { vec3 A = V(-h, -h, -h), B = V(h, -h, -h), C = V(-h, h, -h), A2 = V(-h, -h, h), B2 = V(h, -h, h), C2 = V(-h, h, h);
          triFlat(A, C, B); triFlat(A2, B2, C2); quad(A, B, B2, A2, V(0, -1, 0)); quad(A, A2, C2, C, V(-1, 0, 0)); vec3 sn = norm(V(1, 1, 0)); quad(B, C, C2, B2, sn); }
        end(PR_WEDGE);
    }
};
