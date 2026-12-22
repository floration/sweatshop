// surface.h - turns the particles into one smooth skin every frame (a density field on a grid, then surface nets), and into a
// top-down height map that the shaders march through for reflections, shadows and contact shading.
#pragma once
#include "sim.h"

struct VV { vec3 p, n; u32 c, m; };

struct Surface {
    static constexpr float CS = 0.1f, KR = 0.36f, ISO = 1.55f, OY = -3.0f, OXZ = -1.0f;
    static const int NX = 216, NY = 64, NZ = 216, B = 8, BX = NX / B, BY = NY / B, BZ = NZ / B, HN = 208;
    std::vector<float> f; std::vector<int> vi; std::vector<u8> mark; std::vector<int> blocks; std::vector<float> hmap; std::vector<VV> verts, tris; std::vector<vec3> pos; std::vector<int> cells; std::vector<int> hh, hn; std::vector<vec3> cl; std::vector<float> fr;
    int id(int x, int y, int z) const { return (y * NZ + z) * NX + x; }

    vec3 tintAt(vec3 q, float& ice) const {   // blend of nearby particle colors
        vec3 c = {}; float w = 1e-6f, ic = 0; int cx = ifloor((q.x + 1) / 0.4f), cz = ifloor((q.z + 1) / 0.4f); for (int z = tmax(0, cz - 1); z <= tmin(53, cz + 1); z++) for (int x = tmax(0, cx - 1); x <= tmin(53, cx + 1); x++) for (int i = hh[z * 54 + x]; i >= 0; i = hn[i]) { vec3 d = pos[i] - q; float r = dot(d, d); if (r > 0.16f) continue; float k = 0.16f - r; k *= k; w += k; c += cl[i] * k; ic += fr[i] * k; } ice = ic / w; return c * (1 / w);
    }
    void build(const Sim& s, float alpha) {
        if (f.empty()) { f.assign((size_t)NX * NY * NZ, 0); vi.assign(f.size(), -1); mark.assign((size_t)BX * BY * BZ, 0); }
        for (int b : blocks) { int bx = b % BX * B, bz = b / BX % BZ * B, by = b / (BX * BZ) * B; for (int y = by; y < by + B; y++) for (int z = bz; z < bz + B; z++) { memset(&f[id(bx, y, z)], 0, B * sizeof(float)); memset(&vi[id(bx, y, z)], 0xff, B * sizeof(int)); } mark[b] = 0; }
        blocks.clear(); tris.clear(); verts.clear(); pos.clear(); cl.clear(); fr.clear(); hh.assign(54 * 54, -1); hn.clear(); hmap.assign((size_t)HN * HN * 4, 0); for (size_t i = 0; i < hmap.size(); i += 4) hmap[i] = -5;
        std::vector<float> wt; for (const Particle& a : s.p) { if (!a.state) continue; float w = a.boost; if (a.state == 2) { w *= 1 - smooth(0.35f, 1.1f, a.cap); if (w <= 0.01f) continue; } vec3 q = mixv(a.q, a.p, alpha); if (!(q.y >= -2.4f && q.x >= -0.5f && q.z >= -0.5f && q.x <= 20 && q.z <= 20 && q.y <= 2.7f)) continue;   // written so a NaN is skipped too
            int i = (int)pos.size(); pos.push_back(q); cl.push_back(a.col); fr.push_back(a.grp >= 0 ? 1.0f : 0.0f); wt.push_back(w); int h = ifloor((q.z + 1) / 0.4f) * 54 + ifloor((q.x + 1) / 0.4f); hn.push_back(hh[h]); hh[h] = i; }
        const float K2 = KR * KR;
        for (size_t i = 0; i < pos.size(); i++) {
            vec3 g = V((pos[i].x - OXZ) / CS, (pos[i].y - OY) / CS, (pos[i].z - OXZ) / CS); const float kr = KR / CS; int x0 = (int)ceilf(g.x - kr), x1 = (int)floorf(g.x + kr), y0 = (int)ceilf(g.y - kr), y1 = (int)floorf(g.y + kr), z0 = (int)ceilf(g.z - kr), z1 = (int)floorf(g.z + kr); x0 = tmax(x0, 3); y0 = tmax(y0, 3); z0 = tmax(z0, 3); x1 = tmin(x1, NX - 4); y1 = tmin(y1, NY - 4); z1 = tmin(z1, NZ - 4);
            for (int by = (y0 - 2) / B; by <= (y1 + 2) / B; by++) for (int bz = (z0 - 2) / B; bz <= (z1 + 2) / B; bz++) for (int bx = (x0 - 2) / B; bx <= (x1 + 2) / B; bx++) { int b = (by * BZ + bz) * BX + bx; if (!mark[b]) { mark[b] = 1; blocks.push_back(b); } }
            for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) { float dy = (y - g.y) * CS, dz = (z - g.z) * CS, r = dy * dy + dz * dz; if (r >= K2) continue; float* o = &f[id(0, y, z)]; for (int x = x0; x <= x1; x++) { float dx = (x - g.x) * CS, q = 1 - (r + dx * dx) / K2; if (q > 0) o[x] += q * q * q * wt[i]; } }
        }
        // one vertex per cell the surface passes through
        for (int b : blocks) { int bx = b % BX * B, bz = b / BX % BZ * B, by = b / (BX * BZ) * B;
            for (int y = tmax(2, by); y < tmin(NY - 3, by + B); y++) for (int z = tmax(2, bz); z < tmin(NZ - 3, bz + B); z++) for (int x = tmax(2, bx); x < tmin(NX - 3, bx + B); x++) {
                int o = id(x, y, z); float v[8]; int m = 0; for (int k = 0; k < 8; k++) { v[k] = f[o + (k & 1) + (k >> 1 & 1) * NX * NZ + (k >> 2) * NX]; if (v[k] > ISO) m |= 1 << k; } if (!m || m == 255) continue;
                vec3 c = {}; int n = 0; static const int E[12][2] = { {0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7} }; for (auto& e : E) { int a = e[0], d = e[1]; if ((m >> a & 1) == (m >> d & 1)) continue; float t = (ISO - v[a]) / (v[d] - v[a]); c += V(lerpf(a & 1, d & 1, t), lerpf(a >> 1 & 1, d >> 1 & 1, t), lerpf(a >> 2, d >> 2, t)); n++; }
                c = c * (1.0f / n); vec3 g = {}; float val = 0; for (int k = 0; k < 8; k++) { int q = o + (k & 1) + (k >> 1 & 1) * NX * NZ + (k >> 2) * NX; float w = (k & 1 ? c.x : 1 - c.x) * (k >> 1 & 1 ? c.y : 1 - c.y) * (k >> 2 ? c.z : 1 - c.z); val += v[k] * w; g += V(f[q + 1] - f[q - 1], f[q + NX * NZ] - f[q - NX * NZ], f[q + NX] - f[q - NX]) * w; }
                g = g * (0.5f / CS); float gl = dot(g, g); VV u; u.p = V((x + c.x) * CS + OXZ, (y + c.y) * CS + OY, (z + c.z) * CS + OXZ); if (gl > 1e-3f) { float d = clampf((ISO - val) / gl, -0.02f, 0.02f); u.p += g * d; } u.n = norm(-g); float ice; vec3 t = tintAt(u.p, ice); u.c = rgba(t.x, t.y, t.z, ice); u.m = 0; vi[o] = (int)verts.size(); verts.push_back(u);
            } }
        for (int b : blocks) { int bx = b % BX * B, bz = b / BX % BZ * B, by = b / (BX * BZ) * B; const int SY = NX * NZ, SZ = NX;
            for (int y = tmax(3, by); y < tmin(NY - 3, by + B); y++) for (int z = tmax(3, bz); z < tmin(NZ - 3, bz + B); z++) for (int x = tmax(3, bx); x < tmin(NX - 3, bx + B); x++) {
                int o = id(x, y, z); bool a = f[o] > ISO; auto quad = [&](int i0, int i1, int i2, int i3) { int q[4] = { vi[i0], vi[i1], vi[i2], vi[i3] }; for (int k : q) if (k < 0) return; const int T[6] = { 0, 1, 2, 0, 2, 3 }; for (int k : T) tris.push_back(verts[q[k]]); };
                if (a != (f[o + 1] > ISO)) quad(o, o - SY, o - SY - SZ, o - SZ); if (a != (f[o + SY] > ISO)) quad(o, o - 1, o - 1 - SZ, o - SZ); if (a != (f[o + SZ] > ISO)) quad(o, o - 1, o - 1 - SY, o - SY);
            } }
        // height map: the highest crossing in each column. Just outside the blob the height sinks smoothly as the density fades,
        // so the outline stays round between grid columns and filtering never invents a wall
        std::vector<u8> has((size_t)HN * HN, 0); std::vector<int> cols; for (int b : blocks) { int bx = b % BX * B, bz = b / BX % BZ * B; for (int z = bz; z < tmin(HN, bz + B); z++) for (int x = bx; x < tmin(HN, bx + B); x++) if (!has[z * HN + x]) { has[z * HN + x] = 1; cols.push_back(z * HN + x); } }
        for (int c : cols) { int x = c % HN, z = c / HN; float h = -5, mx = 0, my = 0, ice; for (int y = NY - 4; y > 20; y--) { float a = f[id(x, y, z)]; if (a > ISO) { float u = f[id(x, y + 1, z)]; h = (y + (a - ISO) / (a - u)) * CS + OY; break; } if (a > mx) { mx = a; my = (float)y; float l = f[id(x, y - 1, z)], u = f[id(x, y + 1, z)], d = l - 2 * a + u; if (d < -1e-4f) my += clampf(0.5f * (l - u) / d, -0.5f, 0.5f); } } if (h < -4) { if (mx <= 0) continue; h = my * CS + OY - (1 - mx / ISO) * 0.6f; } vec3 t = tintAt(V(x * CS + OXZ, h, z * CS + OXZ), ice); float* o = &hmap[(size_t)c * 4]; o[0] = h; o[1] = t.x; o[2] = t.y; o[3] = t.z; }
    }
    float tileMax(int tx, int tz) const { float m = -5; int x0 = (int)((tx - OXZ) / CS), z0 = (int)((tz - OXZ) / CS); for (int z = z0; z <= tmin(HN - 1, z0 + 10); z++) for (int x = x0; x <= tmin(HN - 1, x0 + 10); x++) m = tmax(m, hmap[((size_t)z * HN + x) * 4]); return m; }
};
