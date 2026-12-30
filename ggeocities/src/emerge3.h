// emerge3.h - more laws for the kinds of emerge.h, one small class each. Included by emerge.h right before makeWorld.
#pragma once

// ------------------------------------------------------------------ cells under two laws at once (4), or cells that do not always get around to it (5)
struct WCells2 : World {
    int b0, k0, b1, k1; float p; bool flip; std::vector<u8> t;
    WCells2(const Recipe& r, int W, int H) : World(r, W, H), t(v) { near(N8); Dna e = d; for (int i = 0; i < 12; i++) e.b[i] = d.b[(i + 5) % 12]; WCells::laws(d, nn, b0, k0); WCells::laws(e, nn, b1, k1); flip = d.b[11] & 1; p = L == 4 ? 1.f : d.r(6, .25f, .8f); const float z = d.r(8, .15f, .5f); for (int i = 0; i < cells(); i++) v[i] = m[i] && q.ch(start == ES_WORDS ? .85f : z); }
    void step() override { for (int i = 0; i < cells(); i++) { if (p < 1 && !q.ch(p)) { t[i] = v[i]; continue; } int c = 0; const int* o = of(i); for (int k = 0; k < nn; k++) c += v[o[k]]; const bool two = L == 4 && (flip ? i / w < h / 2 : i % w < w / 2); t[i] = (u8)((v[i] ? (two ? k1 : k0) : (two ? b1 : b0)) >> c & 1); } v.swap(t); }
    int warm() const override { return 24; }
};

// ------------------------------------------------------------------ excited by a neighbor, then tired for a while
struct WWaves : World {
    int need; float luck; std::vector<u8> t;
    WWaves(const Recipe& r, int W, int H) : World(r, W, H), t(v) { static const int Z[] = { N8, N4, HEX, N12 }; near(Z[d.i(2, 4)]); n = 4 + d.i(0, 6); need = nn > 6 && d.b[1] > 170 ? 2 : 1; luck = powf(10, d.r(3, -4.8f, -3.4f)); const float p = d.r(4, .15f, .7f); for (int i = 0; i < cells(); i++) v[i] = m[i] && q.ch(p) ? (u8)q.i(n) : 0; }
    void step() override { for (int i = 0; i < cells(); i++) { if (v[i]) { t[i] = (u8)((v[i] + 1) % n); continue; } int c = 0; const int* o = of(i); for (int k = 0; k < nn; k++) c += v[o[k]] == 1; t[i] = c >= need || q.f() < luck; } v.swap(t); }
    int warm() const override { return start == ES_SOUP ? 60 : 10; }
};

// ------------------------------------------------------------------ a carpet that adds up five threads
struct WCarpet2 : World {
    int K; std::vector<u8> a;
    WCarpet2(const Recipe& r, int W, int H) : World(r, W, H), a(W, 0) { K = 3 + d.i(9, 3); n = K; for (int x = 0; x < w; x++) { bool on = false; if (start == ES_DROP) on = x == w / 2; else for (int y = h / 2 - 2; y <= h / 2 + 2; y++) on |= m[(size_t)I(x, y)] != 0; a[x] = on ? start == ES_DROP ? 1 : (u8)q.i(K) : 0; } for (int y = 0; y < h; y++) step(); }
    void step() override { std::vector<u8> t(w); for (int x = 0; x < w; x++) { int s = 0; for (int k = -2; k < 3; k++) s += a[imod(x + k, w)]; t[x] = s ? (u8)((d.b[s % 12] >> (s / 12 * 3)) % K) : 0; } a = t; memmove(&v[0], &v[w], (size_t)w * (h - 1)); std::copy(a.begin(), a.end(), v.begin() + (size_t)w * (h - 1)); }
    int per() const override { return 2; }
};

// ------------------------------------------------------------------ ants on a honeycomb: six ways to go
struct WHexAnts : World {
    struct A { int x, y, a; }; std::vector<A> ants;
    WHexAnts(const Recipe& r, int W, int H) : World(r, W, H) { n = 2 + d.i(0, 7); const int k = 1 + d.i(10, 3); if (start > ES_DROPS) for (int i = 0; i < cells(); i++) v[i] = m[i] ? (u8)(start == ES_WORDS ? n - 1 : q.i(n)) : 0; for (int i = 0; i < k; i++) ants.push_back({ k == 1 ? w / 2 : q.i(w), k == 1 ? h / 2 : q.i(h), q.i(6) }); }
    void step() override {
        static const int XO[] = { 1, 1, 0, -1, 0, 1 }, XE[] = { 1, 0, -1, -1, -1, 0 }, Y[] = { 0, 1, 1, 0, -1, -1 }, T[] = { 1, 5, 2, 4, 1, 5, 0, 3 }; const int N = std::max(12, cells() / 60) / (int)ants.size() + 1;
        for (int k = 0; k < N; k++) for (A& a : ants) { u8& c = v[(size_t)a.y * w + a.x]; const int turn = c == 0 ? 1 : c == n - 1 ? 5 : T[d.b[1 + c] & 7]; c = (u8)((c + 1) % n); a.a = (a.a + turn) % 6; const int x = a.x + (a.y & 1 ? XO : XE)[a.a]; a.x = imod(x, w); a.y = imod(a.y + Y[a.a], h); }
    }
    int per() const override { return 3; } int warm() const override { return start == ES_WORDS ? 0 : 20; }
};

// ------------------------------------------------------------------ a chemistry that fires and has to recover (after Barkley): spiral waves
struct WSpiral : World {
    std::vector<float> a, b, A; float ka, kb;
    WSpiral(const Recipe& r, int W, int H) : World(r, W, H), a((size_t)W * H, 0.f), b(a), A(a) { n = 0; near(N4); ka = d.r(0, .55f, .9f); kb = d.r(1, .01f, .05f); const int B = 5 + d.i(2, 8), sd = (int)(q.s & 0xFFFF); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const int i = y * w + x; if (!m[i]) continue; a[i] = hashf(x / B, y / B, sd) < .5f ? 1.f : 0.f; b[i] = hashf(x / B, y / B, sd + 1) < .5f ? ka * .55f : 0.f; } show(); }
    void show() { for (int i = 0; i < cells(); i++) v[i] = (u8)clampv((int)(a[i] * 110 + b[i] * 230), 0, 255); }
    void step() override { for (int e = 0; e < 10; e++) { for (int i = 0; i < cells(); i++) { const int* o = of(i); const float u = a[i], th = u - (b[i] + kb) / ka; float z; if (th < 0) z = u / (1 - (1 - u) * th); else { const float k = u * th; z = (k + u) / (1 + k); } A[i] = clampv(z + .08f * (a[o[0]] + a[o[1]] + a[o[2]] + a[o[3]] - 4 * u), 0.f, 1.f); b[i] += .02f * (u - b[i]); } a.swap(A); } show(); }
    int per() const override { return 1; } int warm() const override { return start == ES_SOUP ? 45 : 12; }
};

// ------------------------------------------------------------------ somebody eats the foxes too
struct WOwls : World {
    float breed, eat, die, own;
    WOwls(const Recipe& r, int W, int H) : World(r, W, H) { near(N8); n = 4; breed = d.r(0, .3f, .9f); eat = d.r(1, .45f, 1); die = d.r(2, .03f, .16f); own = d.r(3, .02f, .1f); for (int i = 0; i < cells(); i++) { const float z = q.f(); if (m[i]) v[i] = z < .3f ? 1 : z < .42f ? 2 : z < .5f ? 3 : 0; } }
    void step() override { for (int k = cells(); k > 0; k--) { const int i = q.i(cells()), j = of(i)[q.i(nn)]; const u8 c = v[i]; if (c == 1) { if (!v[j] && q.ch(breed)) v[j] = 1; } else if (c == 2) { if (v[j] == 1 && q.ch(eat)) v[j] = 2; else if (q.ch(die)) v[i] = 0; } else if (c == 3) { if (v[j] == 2 && q.ch(eat)) v[j] = 3; else if (q.ch(own)) v[i] = 0; } if (q.i(40000) == 0) v[i] = (u8)(1 + q.i(3)); } }
    int warm() const override { return start == ES_SOUP ? 80 : 14; }
};

// ------------------------------------------------------------------ the forest again, but stone runs through it and fire has to go around
struct WRocks : World {
    std::vector<u8> t, rock; float gr, bolt, ch;
    WRocks(const Recipe& r, int W, int H) : World(r, W, H), t(v), rock(v) { near(N8); n = 7; gr = d.r(0, .012f, .07f); bolt = powf(10, d.r(1, -4.8f, -3.5f)); ch = d.r(2, .3f, .8f); const float f = d.r(4, .06f, .16f), k = d.r(5, .02f, .055f); const int sd = (int)(d.all() & 0xFFFF); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const int i = y * w + x; rock[i] = fabsf(pfbm(x * f, y * f, 256, 256, sd, 3) - .5f) < k; v[i] = m[i] && !rock[i] ? (u8)(2 + q.i(3)) : 0; } for (int i = 0; i < 3; i++) { const int c = inside(); if (!rock[c]) v[c] = 6; } }
    void step() override { for (int i = 0; i < cells(); i++) { const u8 c = v[i]; if (rock[i]) t[i] = 0; else if (c == 0) t[i] = q.ch(gr) ? 2 : 0; else if (c == 1) t[i] = q.ch(.25f) ? 0 : 1; else if (c >= 5) t[i] = c == 6 ? 5 : 1; else { bool f = q.f() < bolt; const int* o = of(i); for (int k = 0; k < nn && !f; k++) if (v[o[k]] == 6) f = q.ch(ch * .5f); t[i] = f ? 6 : (u8)(c < 4 && q.ch(.06f) ? c + 1 : c); } } v.swap(t); }
    int warm() const override { return start == ES_SOUP ? 100 : 0; }
};

// ------------------------------------------------------------------ fireflies, some of which do the opposite of everybody
struct WContrary : World {
    std::vector<float> a, o, S, C, sg; float k;
    WContrary(const Recipe& r, int W, int H) : World(r, W, H), a((size_t)W * H, 0.f), o(a), S(a), C(a), sg(a) { static const int Z[] = { N8, N12, KNIGHT, HEX }; near(Z[d.i(0, 4)]); n = 0; k = d.r(1, .25f, .8f) / nn; const float f = d.r(3, .12f, .35f), no = d.r(4, .04f, .42f); const int B = 1 + d.i(5, 5), sd = (int)(d.all() & 0xFFFF); for (int i = 0; i < cells(); i++) { a[i] = m[i] ? q.f() * TAU : 0; o[i] = f + .04f * (q.f() - .5f); sg[i] = hashf(i % w / B, i / w / B, sd) < no ? -1.f : 1.f; } show(); }
    void show() { for (int i = 0; i < cells(); i++) v[i] = (u8)(127.5f + 127 * cosf(a[i])); }
    void step() override { for (int i = 0; i < cells(); i++) { S[i] = sinf(a[i]); C[i] = cosf(a[i]); } for (int i = 0; i < cells(); i++) { float x = 0, y = 0; const int* e = of(i); for (int j = 0; j < nn; j++) { x += C[e[j]]; y += S[e[j]]; } a[i] += o[i] + k * sg[i] * (y * C[i] - x * S[i]); if (a[i] > TAU) a[i] -= TAU; else if (a[i] < 0) a[i] += TAU; } show(); }
    int per() const override { return 2; } int warm() const override { return 45; }
};

// ------------------------------------------------------------------ cars that take the next right when they are stuck
struct WTurners : World {
    int tick = 0; float turn;
    WTurners(const Recipe& r, int W, int H) : World(r, W, H) { n = 5; turn = d.r(2, .02f, .5f); const float p = d.r(0, .15f, .5f); for (int i = 0; i < cells(); i++) if (m[i] && q.ch(start == ES_SOUP ? p : .6f)) v[i] = (u8)(1 + q.i(4)); }
    void step() override { const int t = tick++ % 4 + 1; static const int X[] = { 0, 1, 0, -1, 0 }, Y[] = { 0, 0, 1, 0, -1 }; std::vector<u8> o = v; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const int i = y * w + x; if (v[i] != t) continue; const int c = I(x + X[t], y + Y[t]); if (!v[c]) { o[c] = (u8)t; o[i] = 0; } else if (q.ch(turn)) o[i] = (u8)(t % 4 + 1); } v.swap(o); }
    int per() const override { return 4; } int warm() const override { return start == ES_SOUP ? 160 : 0; }
};

// ------------------------------------------------------------------ magnets in a wind that keeps moving
struct WWind : World {
    float T, B, kx, ky, om; int tick = 0;
    WWind(const Recipe& r, int W, int H) : World(r, W, H) { static const int Z[] = { N8, N4, HEX, N12 }; near(Z[d.i(3, 4)]); n = 2; T = nn * d.r(1, .08f, .3f); B = nn * d.r(2, .15f, .6f); const float a = d.f(4) * TAU, l = d.r(5, 12, 44); kx = cosf(a) * TAU / l; ky = sinf(a) * TAU / l; om = d.r(6, .08f, .4f); for (int i = 0; i < cells(); i++) v[i] = m[i] ? (u8)q.i(2) : 0; }
    void step() override { tick++; for (int k = cells(); k > 0; k--) { const int i = q.i(cells()); const int* o = of(i); const u8 c = v[i], z = (u8)(1 - c); int g = 0; for (int j = 0; j < nn; j++) g += v[o[j]] == z ? 1 : -1; const float f = B * sinf(kx * (i % w) + ky * (i / w) - om * tick), E = g + (z ? f : -f); if (E >= 0 || q.f() < expf(E / T)) v[i] = z; } }
    int warm() const override { return start == ES_SOUP ? 14 : 3; }
};

static World* newerWorld(const Recipe& r, int w, int h) {   // the versions numbered after the ones in emerge.h; nullptr for all others
    const int L = r[R_LAYOUT]; switch (r[R_KIND]) {
    case KD_E_CELLS: return L > 3 ? new WCells2(r, w, h) : nullptr; case KD_E_CYCLE: return L > 1 ? new WWaves(r, w, h) : nullptr; case KD_E_CARPET: return L > 2 ? new WCarpet2(r, w, h) : nullptr; case KD_E_ANTS: return L > 2 ? new WHexAnts(r, w, h) : nullptr; case KD_E_CHEM: return L > 1 ? new WSpiral(r, w, h) : nullptr;
    case KD_E_HUNT: return L > 1 ? new WOwls(r, w, h) : nullptr; case KD_E_FIRE: return L > 1 ? new WRocks(r, w, h) : nullptr; case KD_E_BLINK: return L > 1 ? new WContrary(r, w, h) : nullptr; case KD_E_CARS: return L > 1 ? new WTurners(r, w, h) : nullptr; case KD_E_MAGNET: return L > 1 ? new WWind(r, w, h) : nullptr; }
    return nullptr;
}
