// stl.h - a die as a watertight mesh with the engraving really cut in, for 3D printing (binary STL, millimeters)
#pragma once
#include "art.h"

struct Mesh { std::vector<vec3> v; std::vector<int> t; };
static float dieField(const DieDef& d, int cell0, float k, vec3 p, float depth) {   // negative inside; unit scale
    const Shape& s = g_shape[d.shape]; float sum = 0, h1 = -1e9f, h2 = -1e9f; int b = 0; for (int f = 0; f < (int)s.n.size(); f++) { float h = dot(p, s.n[f]) - s.d; if (h > h1) { h2 = h1; h1 = h; b = f; } else h2 = std::max(h2, h); } for (auto& n : s.n) sum += expf(std::max(-60.f, (dot(p, n) - s.d - h1) / k)); float f = h1 + k * logf(sum);
    if (f < -depth * 3 || f > depth * 3) return f; float ink = 1e9f; vec3 q = p - s.c[b], right = cross(s.up[b], s.n[b]); float u = dot(q, right) / s.half, v = -dot(q, s.up[b]) / s.half; if (std::max(fabsf(u), fabsf(v)) < .985f) ink = (.5f - cellAt(cell0 + b, u * .5f + .5f, v * .5f + .5f)) * 2 * SPREAD / CELL * 2 * s.half;
    float tr = d.look.f[F_TRIM]; if (tr > .01f) ink = std::min(ink, fabsf((h1 - h2) / s.R - (.075f + tr * .03f)) * s.R - (.006f + tr * .022f) * s.R); return std::max(f, -std::max(ink, -(f + depth)));
}
static Mesh dieMesh(const DieDef& d, int cell0, int N) {   // surface nets: one corner per crossed cell, then slid onto the exact surface
    const Shape& s = g_shape[d.shape]; float k = (.006f + d.look.f[F_ROUND] * .1f) * s.R, depth = .035f * s.R, L = s.R * 1.03f, e = 2 * L / N; int M = N + 1; std::vector<float> g((size_t)M * M * M); auto at = [&](int x, int y, int z) { return ((size_t)z * M + y) * M + x; }; auto P = [&](float x, float y, float z) { return vec3(x * e - L, y * e - L, z * e - L); };
    parallelFor(M, 4, [&](int a, int b) { for (int z = a; z < b; z++) for (int y = 0; y < M; y++) for (int x = 0; x < M; x++) { float f = dieField(d, cell0, k, P(x, y, z), depth); g[at(x, y, z)] = f == 0 ? 1e-7f : f; } });
    Mesh m; std::vector<int> id((size_t)M * M * M, -1);
    for (int z = 0; z < N; z++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float c[8]; int in = 0; for (int i = 0; i < 8; i++) { c[i] = g[at(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2))]; in += c[i] < 0; } if (!in || in == 8) continue; vec3 sum; int n = 0; for (int i = 0; i < 8; i++) for (int ax = 1; ax < 8; ax <<= 1) if (!(i & ax) && (c[i] < 0) != (c[i | ax] < 0)) { float t = c[i] / (c[i] - c[i | ax]); sum = sum + vec3((i & 1) + (ax == 1 ? t : 0), (i >> 1 & 1) + (ax == 2 ? t : 0), (i >> 2) + (ax == 4 ? t : 0)); n++; } sum = sum * (1.f / n); id[at(x, y, z)] = (int)m.v.size(); m.v.push_back(P(x + sum.x, y + sum.y, z + sum.z)); }
    parallelFor((int)m.v.size(), 2048, [&](int a, int b) { for (int i = a; i < b; i++) { vec3 o = m.v[i], p = o; for (int it = 0; it < 3; it++) { float h = e * .2f, f = dieField(d, cell0, k, p, depth); vec3 n(dieField(d, cell0, k, p + vec3(h, 0, 0), depth) - f, dieField(d, cell0, k, p + vec3(0, h, 0), depth) - f, dieField(d, cell0, k, p + vec3(0, 0, h), depth) - f); n = n * (1 / h); float q = dot(n, n); if (q < .05f) break; p = p - n * (f / q * .7f); } vec3 w = p - o; if (len(w) < e * .45f) m.v[i] = p; } });
    auto quad = [&](int a, int b, int c, int f, bool flip) { if (a < 0 || b < 0 || c < 0 || f < 0) return; if (flip) std::swap(b, f); int q[6] = { a, b, c, a, c, f }; m.t.insert(m.t.end(), q, q + 6); };
    for (int z = 1; z < N; z++) for (int y = 1; y < N; y++) for (int x = 1; x < N; x++) { bool i = g[at(x, y, z)] < 0; if (i != (g[at(x + 1, y, z)] < 0)) quad(id[at(x, y - 1, z - 1)], id[at(x, y, z - 1)], id[at(x, y, z)], id[at(x, y - 1, z)], !i); if (i != (g[at(x, y + 1, z)] < 0)) quad(id[at(x - 1, y, z - 1)], id[at(x - 1, y, z)], id[at(x, y, z)], id[at(x, y, z - 1)], !i); if (i != (g[at(x, y, z + 1)] < 0)) quad(id[at(x - 1, y - 1, z)], id[at(x, y - 1, z)], id[at(x, y, z)], id[at(x - 1, y, z)], !i); }
    return m;
}
static bool saveStl(const std::string& path, const Mesh& m, float mm) {
    std::vector<u8> o(84 + m.t.size() / 3 * 50, 0); snprintf((char*)o.data(), 80, "ggdice"); u32 n = (u32)m.t.size() / 3; memcpy(&o[80], &n, 4); u8* p = &o[84];
    for (u32 i = 0; i < n; i++, p += 50) { vec3 a = m.v[m.t[i * 3]] * mm, b = m.v[m.t[i * 3 + 1]] * mm, c = m.v[m.t[i * 3 + 2]] * mm, q = norm(cross(b - a, c - a)); vec3 w[4] = { q, a, b, c }; for (int k = 0; k < 4; k++) { memcpy(p + k * 12, &w[k].x, 4); memcpy(p + k * 12 + 4, &w[k].y, 4); memcpy(p + k * 12 + 8, &w[k].z, 4); } } return writeFile(path, o.data(), o.size());
}
