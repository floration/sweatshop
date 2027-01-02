// pile.h - a patch of every drum's contents, poured and settled by the real physics at build time (sort-slop.exe --bake, data\piles.bin).
// The patch repeats seamlessly, covers the top of the drum and shows how things lie in a scoop.
#pragma once
#include "kinds.h"
#include <windows.h>

struct PileP { float x, y, z; i16 q[4]; u8 kind, vis, ao, seed; };
struct Pile { std::vector<PileP> p; float tile = 100, top = 0; };
static quat unq(const i16* q) { quat r = { q[0] / 32767.f, q[1] / 32767.f, q[2] / 32767.f, q[3] / 32767.f }; return r; }
static void enq(quat q, i16* o) { q = qnorm(q); o[0] = (i16)(q.x * 32767); o[1] = (i16)(q.y * 32767); o[2] = (i16)(q.z * 32767); o[3] = (i16)(q.w * 32767); }
// a random point on the skin of a shape, in its own frame
static vec3 skin(const Shape& s, Rng& r) {
    vec3 e = s.t == SH_BOX ? V(s.a, s.b, s.c) : s.t == SH_DISC ? V(s.a, s.b, s.a) : s.t == SH_SEG ? V(s.a, 0, 0) : V(0, 0, 0), h = e + V(s.r, s.r, s.r) * 1.6f, p = V(r.f(-h.x, h.x), r.f(-h.y, h.y), r.f(-h.z, h.z)); int k = r.i(3); (k == 0 ? p.x : k == 1 ? p.y : p.z) = (k == 0 ? h.x : k == 1 ? h.y : h.z) * (r.i(2) ? 1 : -1);
    vec3 q; if (s.t == SH_HULL) { vec3 d = norm(p); if (s.R > 20 && r.i(4)) { float a = r.f(), b = r.f(); if (a + b > 1) { a = 1 - a; b = 1 - b; } return s.h[r.i(s.nh)] * a + s.h[r.i(s.nh)] * b + s.h[r.i(s.nh)] * (1 - a - b) + d * s.r; } return supp(s, d) + d * s.r; }   /* long things: anywhere between the corners, not only at them */ nearOn(s, p, q); return q + norm(p - q) * s.r;
}
static int pileCount(const Drum& d) { float v = 0; for (int i = 0; i < d.kn; i++) v += KINDS[d.k0 + i].s.sh.vol / d.kn; return tmin(3400, (int)(d.tile * d.tile * d.deep * .58f / v)); }

static Pile bakePile(int id) {
    const Drum& d = DRUM[id]; World w; w.st = STUFF.data(); w.per = d.tile; w.floorY = 0; Rng r; r.s = 7777 + id * 131; const int N = pileCount(d); float R = 0; for (int i = 0; i < d.kn; i++) R = tmax(R, KINDS[d.k0 + i].s.sh.R);
    const bool lng = R > 40; float TK = 0; for (int i = 0; i < d.kn; i++) TK = tmax(TK, thick(KINDS[d.k0 + i].s.sh)); const float lay = lng ? 2 * TK + 2 : 2 * R * 1.02f;   /* long things are dropped lying down, layer on layer, or the stack would be sixty meters high */
    int g = tmax(1, (int)(d.tile / (2 * R * (KINDS[d.k0].s.sh.t == SH_POINT ? 1.35f : 1)))), n = 0; const float c = d.tile / g; for (int y = 0; n < N; y++) for (int i = 0; i < g * g && n < N; i++, n++) { int k = d.k0 + r.i(d.kn); float j = tmax(0.f, c / 2 - KINDS[k].s.sh.R); quat q = lng ? qaxis(V(0, 1, 0), r.f(0, 2 * PI)) * qaxis(V(1, 0, 0), r.f(0, 2 * PI)) * qaxis(V(0, 0, 1), r.f(-.12f, .12f)) : qrandom(r); w.add(k, V((i % g + .5f) * c + r.f(-j, j), (lng ? TK : R) + 1 + y * lay, (i / g + .5f) * c + r.f(-j, j)), q, V(r.f(-60, 60), -300, r.f(-60, 60)), V(r.f(-4, 4), r.f(-4, 4), r.f(-4, 4))); }
    float t = 0; for (; t < (lng ? 14 : 7); t += 1 / 120.f) { w.step(1 / 120.f); if (t > 1.5f && w.nAct < N / 200) break; }
    // what can be seen from above and from the sides
    Pile o; o.tile = d.tile; float lo = 1e9f; for (int i = 0; i < d.kn; i++) lo = tmin(lo, KINDS[d.k0 + i].s.sh.R); const int G = tmin(900, tmax(64, (int)(d.tile / (lo * .30f)))); const float ic = G / d.tile; std::vector<u8> vis(N, 0); std::vector<float> top;
    static const float T[5][2] = { {0,0},{.9f,0},{-.9f,0},{0,.9f},{0,-.9f} }; for (int k = 0; k < 5; k++) {
        std::vector<float> z((size_t)G * G, -1e9f); std::vector<int> who((size_t)G * G, -1); Rng q; q.s = 99 + k;
        for (int i = 0; i < N; i++) { const Body& b = w.b[i]; const Shape& s = KINDS[b.kind].s.sh; M34 M = qmat(b.q); int m = tmax(160, (int)(World::sq(s.R * ic) * 26)); for (int j = 0; j < m; j++) { vec3 p = b.x + mdir(M, skin(s, q)); float X = p.x - p.y * T[k][0], Z = p.z - p.y * T[k][1]; int x = ((ifloor(X * ic) % G) + G) % G, y = ((ifloor(Z * ic) % G) + G) % G; size_t a = (size_t)y * G + x; if (p.y > z[a]) { z[a] = p.y; who[a] = i; } } }
        for (int a : who) if (a >= 0) vis[a] = 1; if (!k) top = z;
    }
    double m = 0; int mc = 0; for (float v : top) if (v > -1e8f) { m += v; mc++; } o.top = (float)(m / tmax(1, mc));
    for (int i = 0; i < N; i++) { const Body& b = w.b[i]; PileP p; p.x = b.x.x; p.y = b.x.y - o.top; p.z = b.x.z; enq(b.q, p.q); p.kind = b.kind; p.vis = vis[i]; const float e = KINDS[b.kind].s.sh.R; p.ao = (u8)(clampf(1.05f + (p.y + e * .4f) / (R * 2.6f), .10f, 1) * 255); p.seed = (u8)r.i(256); o.p.push_back(p); }
    int seen = 0; for (u8 v : vis) seen += v; LOG("   %-16s %4d pieces, settled after %.1f s, %d still moving, %.0f mm deep, %d seen", d.name, N, t, w.nAct, o.top, seen); return o;
}
static void savePiles(const char* path, std::vector<Pile>& p) { FILE* f = fopen(path, "wb"); if (!f) return; for (Pile& q : p) { u32 h[3] = { (u32)q.p.size(), 0, 0 }; memcpy(h + 1, &q.tile, 4); memcpy(h + 2, &q.top, 4); fwrite(h, 4, 3, f); fwrite(q.p.data(), sizeof(PileP), q.p.size(), f); } fclose(f); }
static std::vector<Pile> loadPiles() {
    std::vector<Pile> o; HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(100), MAKEINTRESOURCEA(10)); if (!r) return o; const u8* p = (const u8*)LockResource(LoadResource(0, r)); size_t n = SizeofResource(0, r), at = 0;
    while (at + 12 <= n && o.size() < PILES) { u32 h[3]; memcpy(h, p + at, 12); at += 12; if (at + h[0] * sizeof(PileP) > n || h[0] > 100000) break; Pile q; memcpy(&q.tile, h + 1, 4); memcpy(&q.top, h + 2, 4); q.p.resize(h[0]); memcpy(q.p.data(), p + at, h[0] * sizeof(PileP)); at += h[0] * sizeof(PileP); o.push_back(q); } if (o.size() != PILES) o.clear(); return o;
}
