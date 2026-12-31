// mesh.h - low-poly geometry builders that append straight into a Vtx list.
#pragma once
#include "render.h"

struct Mesh {
    std::vector<Vtx>* v;
    static i8 sn(float x) { return (i8)clampf(x * 127.0f, -127, 127); }
    void vert(vec3 p, float u, float w, vec3 c, int mat, vec3 n) {
        Vtx t; t.x = p.x; t.y = p.y; t.z = p.z; t.u = u; t.v = w;
        t.r = (u8)clampf(c.x * 255.0f, 0, 255); t.g = (u8)clampf(c.y * 255.0f, 0, 255); t.b = (u8)clampf(c.z * 255.0f, 0, 255); t.m = (u8)mat;
        t.nx = sn(n.x); t.ny = sn(n.y); t.nz = sn(n.z); t.pad = 0; v->push_back(t);
    }
    void tri(vec3 a, vec3 b, vec3 c, vec3 col, int mat, vec3 n) { vert(a, 0, 0, col, mat, n); vert(b, 1, 0, col, mat, n); vert(c, 1, 1, col, mat, n); }
    void triN(vec3 a, vec3 b, vec3 c, vec3 col, int mat) { tri(a, b, c, col, mat, norm(cross(b - a, c - a))); }
    // quad a b c d (in order round the edge), uv given per corner as (u0,v0)-(u1,v1)
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, int mat, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
        vec3 n = norm(cross(b - a, d - a));
        vert(a, u0, v0, col, mat, n); vert(b, u1, v0, col, mat, n); vert(c, u1, v1, col, mat, n);
        vert(a, u0, v0, col, mat, n); vert(c, u1, v1, col, mat, n); vert(d, u0, v1, col, mat, n);
    }
    // box from a centre and three half-axis vectors; uvScale turns face size into texels
    void box(vec3 c, vec3 ax, vec3 ay, vec3 az, vec3 col, int mat, float uvScale = 0) {
        vec3 P[8]; for (int i = 0; i < 8; i++) P[i] = c + ax * ((i & 1) ? 1.0f : -1.0f) + ay * ((i & 2) ? 1.0f : -1.0f) + az * ((i & 4) ? 1.0f : -1.0f);
        static const int F[6][4] = { { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 6, 7, 3 }, { 0, 1, 5, 4 }, { 4, 5, 7, 6 }, { 0, 2, 3, 1 } };
        for (int f = 0; f < 6; f++) {
            vec3 a = P[F[f][0]], b = P[F[f][1]], cc = P[F[f][2]], d = P[F[f][3]];
            float uw = uvScale > 0 ? len(b - a) * uvScale : 1, vh = uvScale > 0 ? len(d - a) * uvScale : 1;
            vec3 n = norm(cross(b - a, d - a)); vec3 ctr = (a + cc) * 0.5f; if (dot(n, ctr - c) < 0) n = -n;
            vert(a, 0, 0, col, mat, n); vert(b, uw, 0, col, mat, n); vert(cc, uw, vh, col, mat, n);
            vert(a, 0, 0, col, mat, n); vert(cc, uw, vh, col, mat, n); vert(d, 0, vh, col, mat, n);
        }
    }
    void aabb(vec3 lo, vec3 hi, vec3 col, int mat, float uvScale = 0) { vec3 c = (lo + hi) * 0.5f, h = (hi - lo) * 0.5f; box(c, V(h.x, 0, 0), V(0, h.y, 0), V(0, 0, h.z), col, mat, uvScale); }
    // a stick between two points with a square section
    // a square rod that really goes from a to b. stick below only covers the middle half of the way: the scenery was tuned by eye with it, so it stays like that
    void rod(vec3 a, vec3 b, float th, vec3 col, int mat) {
        vec3 d = b - a; float l = len(d); if (l < 1e-4f) return; vec3 k = d * (1 / l), s = norm(cross(k, fabsf(k.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0)));
        box((a + b) * 0.5f, d * 0.5f, s * th, cross(k, s) * th, col, mat);
    }
    void stick(vec3 a, vec3 b, float th, vec3 col, int mat) {
        vec3 d = b - a; float l = len(d); if (l < 1e-4f) return; vec3 ax = d * (0.5f / l); vec3 s = norm(cross(ax, fabsf(ax.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))); vec3 t = cross(ax, s);
        box((a + b) * 0.5f, ax * (l * 0.5f), s * th, t * th, col, mat);
    }
    void basis(vec3 n, vec3& e1, vec3& e2) { e1 = norm(cross(n, fabsf(n.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))); e2 = cross(n, e1); }
    // torus around axis n; col2 alternates per segment (with M_STRIPES the u coordinate makes bands)
    void torus(vec3 c, vec3 n, float R, float r, int su, int sv, vec3 col, int mat, float spin = 0) {
        vec3 e1, e2; basis(n, e1, e2);
        for (int i = 0; i < su; i++) for (int j = 0; j < sv; j++) {
            vec3 P[4], N[4]; float U[4];
            for (int k = 0; k < 4; k++) {
                int ii = i + (k == 1 || k == 2), jj = j + (k >= 2); float a = ii * 2 * PI / su + spin, b = jj * 2 * PI / sv;
                vec3 rad = e1 * cosf(a) + e2 * sinf(a); N[k] = rad * cosf(b) + n * sinf(b); P[k] = c + rad * (R + r * cosf(b)) + n * (r * sinf(b)); U[k] = ii * 0.5f;
            }
            vert(P[0], U[0], 0, col, mat, N[0]); vert(P[1], U[1], 0, col, mat, N[1]); vert(P[2], U[2], 1, col, mat, N[2]);
            vert(P[0], U[0], 0, col, mat, N[0]); vert(P[2], U[2], 1, col, mat, N[2]); vert(P[3], U[3], 1, col, mat, N[3]);
        }
    }
    void cone(vec3 base, float rad, float h, int seg, vec3 col, int mat, float rot = 0) {
        vec3 tip = base + V(0, h, 0);
        for (int i = 0; i < seg; i++) {
            float a0 = i * 2 * PI / seg + rot, a1 = (i + 1) * 2 * PI / seg + rot;
            vec3 p0 = base + V(cosf(a0) * rad, 0, sinf(a0) * rad), p1 = base + V(cosf(a1) * rad, 0, sinf(a1) * rad);
            vec3 nm = norm(V(cosf((a0 + a1) * 0.5f) * h, rad, sinf((a0 + a1) * 0.5f) * h));
            vert(p0, 0, 0, col, mat, nm); vert(p1, 1, 0, col, mat, nm); vert(tip, 0.5f, 1, col, mat, V(0, 1, 0));
        }
    }
    void cyl(vec3 base, float rad, float h, int seg, vec3 col, int mat) {
        for (int i = 0; i < seg; i++) {
            float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
            vec3 p0 = base + d0 * rad, p1 = base + d1 * rad, q0 = p0 + V(0, h, 0), q1 = p1 + V(0, h, 0);
            vert(p0, 0, 0, col, mat, d0); vert(p1, 1, 0, col, mat, d1); vert(q1, 1, 1, col, mat, d1);
            vert(p0, 0, 0, col, mat, d0); vert(q1, 1, 1, col, mat, d1); vert(q0, 0, 1, col, mat, d0);
            vert(q0, 0, 0, col, mat, V(0, 1, 0)); vert(q1, 0, 0, col, mat, V(0, 1, 0)); vert(base + V(0, h, 0), 0, 0, col, mat, V(0, 1, 0));
        }
    }
    // a flat disc (fan) with uv running -1..1 across, for the landing target
    void disc(vec3 c, float rad, int seg, vec3 col, int mat, float uvRad) {
        for (int i = 0; i < seg; i++) {
            float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; float k = rad / uvRad;
            vert(c, 0, 0, col, mat, V(0, 1, 0));
            vert(c + V(cosf(a1) * rad, 0, sinf(a1) * rad), cosf(a1) * k, sinf(a1) * k, col, mat, V(0, 1, 0));
            vert(c + V(cosf(a0) * rad, 0, sinf(a0) * rad), cosf(a0) * k, sinf(a0) * k, col, mat, V(0, 1, 0));
        }
    }
};
