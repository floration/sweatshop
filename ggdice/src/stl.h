// stl.h - dice with the engraving really cut in, and props in one piece, as watertight meshes for 3D printing (binary STL, millimeters)
#pragma once
#include "art.h"
#include "props.h"

struct Mesh { std::vector<vec3> v; std::vector<int> t; };
static float dieField(const DieDef& d, int cell0, float k, vec3 p, float depth) {   // negative inside; unit scale
    const Shape& s = g_shape[d.shape]; const int N = (int)s.n.size(); float sum = 0, h1 = -1e9f, h2 = -1e9f; int b = 0; for (int f = 0; f < N; f++) { float h = dot(p, s.n[f]) - s.dist[f]; if (h > h1) { h2 = h1; h1 = h; b = f; } else h2 = std::max(h2, h); } for (int f = 0; f < N; f++) sum += expf(std::max(-60.f, (dot(p, s.n[f]) - s.dist[f] - h1) / k)); float f = h1 + k * logf(sum); if (s.clip > 0) f = std::max(f, len(p) - s.clip);
    const float cg = d.look.f[F_CAGE]; const bool cage = cg > .005f; if (!cage && (f < -depth * 3 || f > depth * 3)) return f; float ink = 1e9f; vec3 q = p - s.c[b], right = cross(s.up[b], s.n[b]); float x = dot(q, right), y = dot(q, s.up[b]), room = s.room[b], u = x / room, v = -y / room; if (b < s.sides && std::max(fabsf(u), fabsf(v)) < .985f) ink = (.5f - cellAt(cell0 + b, u * .5f + .5f, v * .5f + .5f)) * 2 * SPREAD / CELL * 2 * room;
    if (cage) {   // only bars along the edges, the numbers, and thin arms that hold them. The same as cageAt() in the shader
        const float w = std::min((.030f + .10f * cg) * s.R, s.half * .45f), t = w * .42f; float e = 1e9f; for (int g = 0; g < N; g++) if (g != b) e = std::min(e, (h1 - dot(p, s.n[g]) + s.dist[g]) / std::max(1e-3f, len(s.n[g] - s.n[b]))); float m = e - w; if (b < s.sides) { m = std::min(m, ink < 1e8f ? ink : std::max(len2(x, y) - room * 1.1f, .03f * room)); const bool d4 = d.shape == D4, pips = s.edges || d.face[0].kind == FK_PIPS; if (!d4 && !pips) m = std::min(m, std::min(fabsf(y), std::max(fabsf(x), y)) - t); else { float r = len2(x, y), c = 2 * PI / (d4 ? 3.f : 8.f), a = wrapf(atan2f(x, y) + c * .5f, c) - c * .5f; m = std::min(m, (fabsf(a) > PI * .5f ? r : r * fabsf(sinf(a))) - t); } }
        return std::max(f, std::max(m, -h1 - w * 1.15f));
    }
    if (d.look.f[F_RAISED] > .5f) return std::min(f, std::max(ink, std::max(f - depth, -f - depth)));
    float tr = d.look.f[F_TRIM]; if (tr > .01f) ink = std::min(ink, fabsf((h1 - h2) / s.R - (.075f + tr * .03f)) * s.R - (.006f + tr * .022f) * s.R); return std::max(f, -std::max(ink, -(f + depth)));
}
// surface nets over nx * ny * nz cells of size e: one corner per crossed cell, then slid onto the exact surface
template <class F> static Mesh netMesh(F field, vec3 lo, int nx, int ny, int nz, float e) {
    const int mx = nx + 1, my = ny + 1, mz = nz + 1; std::vector<float> g((size_t)mx * my * mz); auto at = [&](int x, int y, int z) { return ((size_t)z * my + y) * mx + x; }; auto P = [&](float x, float y, float z) { return lo + vec3(x, y, z) * e; };
    parallelFor(mz, 4, [&](int a, int b) { for (int z = a; z < b; z++) for (int y = 0; y < my; y++) for (int x = 0; x < mx; x++) { float f = field(P(x, y, z)); g[at(x, y, z)] = f == 0 ? 1e-7f : f; } });
    Mesh m; std::vector<int> id((size_t)mx * my * mz, -1);
    for (int z = 0; z < nz; z++) for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) { float c[8]; int in = 0; for (int i = 0; i < 8; i++) { c[i] = g[at(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2))]; in += c[i] < 0; } if (!in || in == 8) continue; vec3 sum; int n = 0; for (int i = 0; i < 8; i++) for (int ax = 1; ax < 8; ax <<= 1) if (!(i & ax) && (c[i] < 0) != (c[i | ax] < 0)) { float t = c[i] / (c[i] - c[i | ax]); sum = sum + vec3((i & 1) + (ax == 1 ? t : 0), (i >> 1 & 1) + (ax == 2 ? t : 0), (i >> 2) + (ax == 4 ? t : 0)); n++; } sum = sum * (1.f / n); id[at(x, y, z)] = (int)m.v.size(); m.v.push_back(P(x + sum.x, y + sum.y, z + sum.z)); }
    parallelFor((int)m.v.size(), 2048, [&](int a, int b) { for (int i = a; i < b; i++) { vec3 o = m.v[i], p = o; for (int it = 0; it < 3; it++) { float h = e * .2f, f = field(p); vec3 n(field(p + vec3(h, 0, 0)) - f, field(p + vec3(0, h, 0)) - f, field(p + vec3(0, 0, h)) - f); n = n * (1 / h); float q = dot(n, n); if (q < .05f) break; p = p - n * (f / q * .7f); } vec3 w = p - o; if (len(w) < e * .45f) m.v[i] = p; } });
    auto quad = [&](int a, int b, int c, int f, bool flip) { if (a < 0 || b < 0 || c < 0 || f < 0) return; if (flip) std::swap(b, f); int q[6] = { a, b, c, a, c, f }; m.t.insert(m.t.end(), q, q + 6); };
    for (int z = 1; z < nz; z++) for (int y = 1; y < ny; y++) for (int x = 1; x < nx; x++) { bool i = g[at(x, y, z)] < 0; if (i != (g[at(x + 1, y, z)] < 0)) quad(id[at(x, y - 1, z - 1)], id[at(x, y, z - 1)], id[at(x, y, z)], id[at(x, y - 1, z)], !i); if (i != (g[at(x, y + 1, z)] < 0)) quad(id[at(x - 1, y, z - 1)], id[at(x - 1, y, z)], id[at(x, y, z)], id[at(x, y, z - 1)], !i); if (i != (g[at(x, y, z + 1)] < 0)) quad(id[at(x - 1, y - 1, z)], id[at(x, y - 1, z)], id[at(x, y, z)], id[at(x - 1, y, z)], !i); }
    return m;
}
static Mesh dieMesh(const DieDef& d, int cell0, int N) { const Shape& s = g_shape[d.shape]; float k = (.006f + d.look.f[F_ROUND] * .1f) * s.R, depth = .035f * s.R, L = s.R * (d.look.f[F_RAISED] > .5f ? 1.07f : 1.03f); return netMesh([&](vec3 p) { return dieField(d, cell0, k, p, depth); }, vec3(-L), N, N, N, 2 * L / N); }
// a tower, cup or tray standing upright by itself; a tray gets a real floor
static Mesh propMesh(const PropDef& d, const Stage& g, const Placed& q, int N) {
    std::vector<Part> p; if (d.kind == PR_TOWER) makeTower(d, q.scale, q.raise, q.own, p); else if (d.kind == PR_CUP) makeCup(d, q.scale, p); else { float I = 1; for (auto& z : g.zone) if (fabsf(z.x - q.at.x) + fabsf(z.z - q.at.z) < 1e-3f) I = z.hx - RIM_W * q.scale; makeTray(d, I, q.scale, p); const float t = .1f * q.scale, w = I + RIM_W * q.scale; Maker m(p, 1, 0); if (d.style == 0) m.box(0, t, 0, w, t, w, 0); if (d.style == 1) m.tube(0, t, 0, w, t, 9, 0, 0); if (d.style == 2) for (int k = 0; k < 3; k++) { Part& b = m.box(0, t, 0, w * .57735f, t, w, 0); float a = k * PI / 3; b.x = vec3(cosf(a), 0, -sinf(a)); b.z = vec3(sinf(a), 0, cosf(a)); } }
    if (d.kind == PR_TOWER) { Maker m(p, q.scale, 0); m.box(0, .1f, -.1f, TW_X * d.wide + TW_W, .1f, TW_Z + TW_W, 0); if (q.own) m.box(0, .06f, TW_Z + 2 * TW_W + TW_TD * q.own / 2, TW_TX * q.own + TW_W, .06f, TW_TD * q.own / 2 + TW_W, 0); }
    vec3 lo(1e9f), hi(-1e9f); for (auto& a : p) for (int k = 0; k < 8; k++) { vec3 h = a.h; if (a.tube) { h.x += fabsf(a.slope) * h.y; h.z = h.x; } vec3 c = a.c + partW(a, vec3(k & 1 ? h.x : -h.x, k & 2 ? h.y : -h.y, k & 4 ? h.z : -h.z)); lo = vec3(std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)); hi = vec3(std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)); }
    lo.y = std::max(lo.y, 0.f); vec3 s = hi - lo; float e = std::max(s.x, std::max(s.y, s.z)) / N; lo = lo - vec3(e * 2.37f); return netMesh([&](vec3 v) { float f = 1e9f; for (auto& a : p) f = std::min(f, partField(a, v)); return std::max(f, -v.y); }, lo, (int)(s.x / e) + 6, (int)(s.y / e) + 6, (int)(s.z / e) + 6, e);
}
static bool saveStl(const std::string& path, const Mesh& m, float mm) {   // stands on the bed: STL has z up
    std::vector<u8> o(84 + m.t.size() / 3 * 50, 0); snprintf((char*)o.data(), 80, "ggdice"); u32 n = (u32)m.t.size() / 3; memcpy(&o[80], &n, 4); u8* p = &o[84]; auto up = [&](vec3 v) { return vec3(v.x, -v.z, v.y) * mm; };
    for (u32 i = 0; i < n; i++, p += 50) { vec3 a = up(m.v[m.t[i * 3]]), b = up(m.v[m.t[i * 3 + 1]]), c = up(m.v[m.t[i * 3 + 2]]), q = norm(cross(b - a, c - a)); vec3 w[4] = { q, a, b, c }; for (int k = 0; k < 4; k++) { memcpy(p + k * 12, &w[k].x, 4); memcpy(p + k * 12 + 4, &w[k].y, 4); memcpy(p + k * 12 + 8, &w[k].z, 4); } } return writeFile(path, o.data(), o.size());
}
