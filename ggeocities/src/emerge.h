// emerge.h - twenty kinds of little physics. Nothing in here is a picture: every world is a grid, a law made from twelve genes, and time.
// The pictures are whatever the law does. emerge2.h turns a world into a gif and has the dice. Included by gen.h through xlist.h.
#pragma once

// ------------------------------------------------------------------ genes: twelve bytes, written as 24 hex digits in the second text of a recipe
struct Dna {
    u8 b[12] = {};
    float f(int k) const { return b[k % 12] / 255.f; }
    float r(int k, float lo, float hi) const { return lo + (hi - lo) * f(k); }
    int i(int k, int n) const { return b[k % 12] * n >> 8; }
    u32 all() const { u32 h = 2166136261u; for (u8 q : b) h = (h ^ q) * 16777619u; return h; }
};
static Dna dnaOf(const std::string& s) {   // anything that is not 24 hex digits still makes a world: the letters are hashed
    Dna d; bool ok = s.size() == 24; for (char c : s) ok &= isxdigit((u8)c) != 0;
    if (ok) for (int i = 0; i < 12; i++) d.b[i] = (u8)strtoul(s.substr((size_t)i * 2, 2).c_str(), 0, 16);
    else { u32 h = 2166136261u; for (char c : s) h = (h ^ (u8)c) * 16777619u; for (int i = 0; i < 12; i++) d.b[i] = (u8)(hash2(i, 77, (int)(h & 0x7FFFFFFF)) >> 9); }
    return d;
}
static std::string dnaText(const Dna& d) { char b[32]; for (int i = 0; i < 12; i++) snprintf(b + i * 2, 3, "%02X", d.b[i]); return std::string(b, 24); }
static Dna dnaRandom(Rng& g) { Dna d; for (u8& q : d.b) q = (u8)g.i(256); return d; }
static Dna dnaMutant(Dna d, Rng& g) {
    const int n = 1 + g.i(3); for (int j = 0; j < n; j++) { u8& q = d.b[g.i(12)]; if (g.ch(.55f)) q = (u8)clampv((int)q + g.i(61) - 30, 0, 255); else if (g.ch(.6f)) q ^= 1 << g.i(8); else q = (u8)g.i(256); }
    return d;
}
static Dna dnaChild(const Dna& a, const Dna& b, Rng& g) { Dna d; bool s = g.ch(.5f); for (int i = 0; i < 12; i++) { if (g.ch(.35f)) s = !s; d.b[i] = s ? a.b[i] : b.b[i]; } return g.ch(.4f) ? dnaMutant(d, g) : d; }
// every law gets a Latin name nobody ever gave it; close relatives share the first half
static std::string dnaName(const Dna& d) {
    static const char* const A[] = { "Mor", "Vel", "Plas", "Cor", "Tri", "Neb", "Lum", "Osc", "Fun", "Gly", "Rad", "Sal", "Hex", "Myx", "Por", "Zon", "Aur", "Bry", "Cyt", "Dend", "Ery", "Fil", "Gran", "Hal" }, * const B[] = { "o", "i", "a", "ulo", "eno", "ibo", "ato", "omy" }, * const C[] = { "phora", "cystis", "derma", "nema", "spora", "thrix", "mona", "plax", "sira", "bium", "zoa", "ella" };
    static const char* const D[] = { "vag", "lent", "cand", "tard", "mult", "serp", "fug", "nod", "mir", "vor", "tac", "gem", "rept", "flu", "crisp", "dub" }, * const E[] = { "ans", "iformis", "osa", "ata", "ella", "escens", "ivaga", "ifera", "ica", "ula" };
    return std::string(A[d.i(0, cnt(A))]) + B[d.i(1, cnt(B))] + C[d.i(2, cnt(C))] + " " + D[d.i(5, cnt(D))] + E[d.i(8, cnt(E))];
}

struct Quick { u32 s = 1; explicit Quick(u32 k = 1) : s(k * 2654435761u ^ 0x9E3779B9u) { if (!s) s = 1; u(); u(); } u32 u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (u() >> 8) * (1 / 16777216.f); } int i(int n) { return (int)((u64)u() * (u32)n >> 32); } bool ch(float p) { return f() < p; } };

enum { ES_SOUP, ES_DROP, ES_DROPS, ES_ISLAND, ES_RING, ES_STRIPES, ES_HALF, ES_WORDS, ES_DIAG, ES_CHECK, ES_FRAME, ES_PLUS, ES_SPIRAL, ES_COUNT };
static const char* const ES_NAMES[] = { "soup everywhere", "one drop", "a few drops", "an island", "a ring", "stripes", "half and half", "your words", "a slanted band", "checkerboard", "only the edges", "a cross", "a spiral" }; static_assert(cnt(ES_NAMES) == ES_COUNT, "a start has no name");

// ------------------------------------------------------------------ what every world has
struct World {
    int w, h, n = 2, L, nf; Dna d; Quick q; std::vector<u8> v, m; int start;   // v: what is seen, 0 to n - 1, or 0 to 255 when n is 0; m: where the start put something
    World(const Recipe& r, int W, int H) : w(W), h(H), L(r[R_LAYOUT]), nf(std::max(2, r[R_X5] == 1 ? FRAMES[r[R_FRAMES]] / 2 : FRAMES[r[R_FRAMES]])), d(dnaOf(r.text2)), q((u32)r[R_SEED] + 1), v((size_t)W * H, 0), m((size_t)W * H, 0), start(r[R_X1]) {
        const float R = (float)std::min(w, h); auto disc = [&](float cx, float cy, float a, float b) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float u = x + .5f - cx, z = y + .5f - cy, k = sqrtf(u * u + z * z); if (k <= a && k >= b) m[(size_t)y * w + x] = 1; } };
        switch (start) {
        case ES_DROP: disc(w / 2.f, h / 2.f, std::max(2.5f, R * .07f), 0); break; case ES_DROPS: { const int k = 3 + q.i(6); for (int i = 0; i < k; i++) disc(w * (.1f + .8f * q.f()), h * (.1f + .8f * q.f()), std::max(2.5f, R * (.03f + .07f * q.f())), 0); break; }
        case ES_ISLAND: disc(w / 2.f, h / 2.f, R * .32f, 0); break; case ES_RING: disc(w / 2.f, h / 2.f, R * .38f, R * .28f); break; case ES_STRIPES: { const int k = std::max(4, (int)(R / 7)); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[(size_t)y * w + x] = x / k & 1; break; }
        case ES_HALF: for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[(size_t)y * w + x] = x < w / 2; break;
        case ES_WORDS: { const Mask k = wordMask(r.text, std::max(0, fontId("arialblack")), w - 2, h - 2, 2.2f, r.text.size() > 7 ? 2 : 1); bool any_ = false; for (int y = 0; y < k.h; y++) for (int x = 0; x < k.w; x++) if (k.at(x, y)) { m[(size_t)(y + 1) * w + x + 1] = 1; any_ = true; } if (!any_) disc(w / 2.f, h / 2.f, R * .2f, 0); break; }
        case ES_DIAG: case ES_CHECK: case ES_FRAME: case ES_PLUS: case ES_SPIRAL: { const int c = std::max(4, (int)(R / 5)), e = std::max(2, (int)(R * .07f)); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float u = x + .5f - w / 2.f, z = y + .5f - h / 2.f, k = sqrtf(u * u + z * z); m[(size_t)y * w + x] = start == ES_DIAG ? fabsf(u / w - z / h) < .12f : start == ES_CHECK ? (x / c + y / c) & 1 : start == ES_FRAME ? x < e || y < e || x >= w - e || y >= h - e : start == ES_PLUS ? std::min(fabsf(u), fabsf(z)) < R * .07f && std::max(fabsf(u), fabsf(z)) < R * .4f : k < R * .42f && fractf(k / (R * .17f) - atan2f(z, u) / TAU) < .36f; } break; }
        default: std::fill(m.begin(), m.end(), (u8)1); }
    }
    virtual ~World() {} virtual void step() = 0; virtual int per() const { return 1; } virtual int warm() const { return 0; }
    int I(int x, int y) const { return imod(y, h) * w + imod(x, w); } int cells() const { return w * h; }
    // the neighbors of every cell, looked up once. Hexagons are a brick wall: odd rows sit half a cell to the right.
    std::vector<int> nb; int nn = 0; enum { N4, N8, N12, HEX, KNIGHT, FAR };
    void near(int t) {
        static const int O4[] = { 1, 0, -1, 0, 0, 1, 0, -1 }, O8[] = { 1, 0, -1, 0, 0, 1, 0, -1, 1, 1, -1, -1, 1, -1, -1, 1 }, O12[] = { 1, 0, -1, 0, 0, 1, 0, -1, 1, 1, -1, -1, 1, -1, -1, 1, 2, 0, -2, 0, 0, 2, 0, -2 }, KN[] = { 1, 2, 2, 1, -1, 2, -2, 1, 1, -2, 2, -1, -1, -2, -2, -1 }, FA[] = { 2, 0, -2, 0, 0, 2, 0, -2, 1, 1, -1, -1, 1, -1, -1, 1 }, HA[] = { 1, 0, -1, 0, 0, 1, 0, -1, -1, 1, -1, -1 }, HB[] = { 1, 0, -1, 0, 0, 1, 0, -1, 1, 1, 1, -1 };
        nn = t == N4 ? 4 : t == N12 ? 12 : t == HEX ? 6 : 8; nb.resize((size_t)cells() * nn); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const int* o = t == N4 ? O4 : t == N8 ? O8 : t == N12 ? O12 : t == KNIGHT ? KN : t == FAR ? FA : y & 1 ? HB : HA; for (int k = 0; k < nn; k++) nb[((size_t)y * w + x) * nn + k] = I(x + o[k * 2], y + o[k * 2 + 1]); }
    }
    const int* of(int c) const { return &nb[(size_t)c * nn]; }
    int inside() { for (int i = 0; i < 400; i++) { const int c = q.i(cells()); if (m[c]) return c; } return (h / 2) * w + w / 2; }   // a random place the start covers
};

// ------------------------------------------------------------------ cells that count their neighbors
struct WCells : World {
    int birth, keep; std::vector<u8> s, t;
    WCells(const Recipe& r, int W, int H) : World(r, W, H), s(v), t(v) {
        near(L == 2 ? HEX : L == 3 ? (d.b[7] & 1 ? N12 : KNIGHT) : N8); n = L == 1 ? 4 + d.i(6, 9) : L == 3 && d.b[7] & 2 ? 4 : 2; laws(d, nn, birth, keep); const float p = d.r(8, .12f, .5f); for (int i = 0; i < cells(); i++) s[i] = m[i] && q.ch(start == ES_WORDS ? .85f : p); show();
    }
    static void laws(const Dna& d, int nn, int& birth, int& keep) { birth = (d.b[0] & d.b[1]) << 1; keep = d.b[2] | (d.b[3] & 1) << 8; if (nn > 8) { birth |= (d.b[4] & d.b[5] & 15) << 9; keep |= (d.b[4] >> 4) << 9; } birth &= (2 << nn) - 1; keep &= (2 << nn) - 1; if (!(birth & 14)) birth |= d.b[3] & 2 ? 8 : 4; }
    void show() { for (int i = 0; i < cells(); i++) v[i] = s[i] ? (u8)(n - s[i]) : 0; }
    void step() override { for (int i = 0; i < cells(); i++) { int c = 0; const int* o = of(i); for (int k = 0; k < nn; k++) c += s[o[k]] == 1; t[i] = s[i] == 0 ? birth >> c & 1 : s[i] == 1 && (keep >> c & 1) ? 1 : (u8)((s[i] + 1) % n); } s.swap(t); show(); }
    int warm() const override { return 24; }
};
static std::string lawText(const Dna& d, int nn) { int b, k; WCells::laws(d, nn, b, k); std::string s = "B"; for (int i = 0; i <= nn; i++) if (b >> i & 1) s += std::to_string(i); s += "/S"; for (int i = 0; i <= nn; i++) if (k >> i & 1) s += std::to_string(i); return s; }

// ------------------------------------------------------------------ everybody is eaten by the next one
struct WCycle : World {
    int need; std::vector<u8> t; u8 beats[8][8] = {};
    WCycle(const Recipe& r, int W, int H) : World(r, W, H), t(v) {
        const int z = d.i(2, 5); static const int Z[] = { N8, N4, N12, FAR, HEX }; near(L ? N8 : Z[z]); if (L) { n = 3 + d.i(0, 6); need = 1; for (int a = 0; a < n; a++) for (int b = 0; b < a; b++) { const bool up = d.b[3 + a % 6] >> b & 1; beats[a][b] = up; beats[b][a] = !up; } for (int a = 0; a < n; a++) { beats[(a + 1) % n][a] = 1; beats[a][(a + 1) % n] = 0; } } else { need = nn < 7 ? 1 : 1 + d.i(1, 3); n = need > 2 ? 3 + d.i(0, 3) : need > 1 ? 4 + d.i(0, 6) : 7 + d.i(0, 8); }
        for (int i = 0; i < cells(); i++) v[i] = m[i] ? (u8)q.i(n) : 0;
    }
    void step() override {
        if (L) { for (int k = cells(); k > 0; k--) { const int a = q.i(cells()), b = of(a)[q.i(nn)]; if (beats[v[b]][v[a]]) v[a] = v[b]; } return; }
        for (int i = 0; i < cells(); i++) { const u8 e = (u8)((v[i] + 1) % n); int c = 0; const int* o = of(i); for (int k = 0; k < nn; k++) c += v[o[k]] == e; t[i] = c >= need ? e : v[i]; } v.swap(t);
    }
    int per() const override { return L ? 2 : 1; } int warm() const override { return L ? 60 : 90; }
};

// ------------------------------------------------------------------ one row of cells weaves the next
struct WCarpet : World {
    int K; std::vector<u8> a, p;
    WCarpet(const Recipe& r, int W, int H) : World(r, W, H), a(W, 0), p(W, 0) { K = L == 0 ? 2 : L == 1 ? 3 + d.i(9, 2) : 2 + d.i(9, 3); n = K; for (int x = 0; x < w; x++) { bool on = false; if (start == ES_DROP) on = x == w / 2; else for (int y = h / 2 - 2; y <= h / 2 + 2; y++) on |= m[(size_t)I(x, y)] != 0; a[x] = on ? start == ES_DROP ? 1 : (u8)q.i(K) : 0; } for (int y = 0; y < h; y++) step(); }
    int law(int x) const {
        if (L == 0 && d.b[10] < 150) { int s = 0; for (int k = -1; k < 2; k++) s = s * 2 + a[imod(x + k, w)]; return d.b[0] >> s & 1; }
        if (L == 0) { int s = 0; for (int k = -2; k < 3; k++) s = s * 2 + a[imod(x + k, w)]; return s ? d.b[s / 8] >> (s % 8) & 1 : 0; }
        const int l = a[imod(x - 1, w)], c = a[x], e = a[imod(x + 1, w)], s = d.b[11] & 1 ? l + c + e : (l + e) * 2 + c; return s ? (d.b[s % 10] >> (s / 10 * 3)) % K : 0;
    }
    void step() override { std::vector<u8> t(w); for (int x = 0; x < w; x++) t[x] = (u8)((law(x) + (L == 2 ? p[x] : 0)) % K); p = a; a = t; memmove(&v[0], &v[w], (size_t)w * (h - 1)); std::copy(a.begin(), a.end(), v.begin() + (size_t)w * (h - 1)); }
    int per() const override { return 2; }
};

// ------------------------------------------------------------------ ants that repaint the floor they walk on
struct WAnts : World {
    struct A { int x, y, a, s; }; std::vector<A> ants; int moods;
    WAnts(const Recipe& r, int W, int H) : World(r, W, H) { n = 2 + d.i(0, 7); moods = L == 2 ? 2 + d.i(9, 3) : 1; const int k = L == 1 ? 3 + d.i(10, 6) : 1; if (start > ES_DROPS) for (int i = 0; i < cells(); i++) v[i] = m[i] ? (u8)(start == ES_WORDS ? n - 1 : q.i(n)) : 0; for (int i = 0; i < k; i++) ants.push_back({ k == 1 ? w / 2 : q.i(w), k == 1 ? h / 2 : q.i(h), q.i(4), 0 }); }
    void step() override {
        static const int DX[] = { 0, 1, 0, -1 }, DY[] = { -1, 0, 1, 0 }; const int N = std::max(12, cells() / 60) / (int)ants.size() + 1; for (int k = 0; k < N; k++) for (A& a : ants) { u8& c = v[(size_t)a.y * w + a.x]; const u8 g = d.b[1 + (a.s * n + c) % 11]; int turn; if (moods == 1) { static const int T[] = { 3, 1, 1, 0 }; turn = T[c < 1 ? 1 : c == n - 1 ? 0 : g & 3]; c = (u8)((c + 1) % n); } else { turn = g & 3; c = (u8)((c + 1 + (g >> 2 & 3)) % n); a.s = (g >> 4) % moods; } a.a = (a.a + turn) & 3; a.x = imod(a.x + DX[a.a], w); a.y = imod(a.y + DY[a.a], h); }
    }
    int per() const override { return 3; } int warm() const override { return start == ES_WORDS ? 0 : 20; }
};

// ------------------------------------------------------------------ two chemicals (Gray and Scott)
struct WChem : World {
    std::vector<float> a, b, A, B; float F, K, D;
    WChem(const Recipe& r, int W, int H) : World(r, W, H), a((size_t)W * H, 1.f), b((size_t)W * H, 0.f), A(a), B(b) {
        static const float P[][2] = { { .0545f, .062f }, { .0367f, .0649f }, { .030f, .0565f }, { .025f, .060f }, { .078f, .061f }, { .039f, .058f }, { .026f, .051f }, { .034f, .0618f }, { .018f, .051f }, { .014f, .045f }, { .062f, .0609f }, { .029f, .057f }, { .046f, .063f }, { .022f, .059f }, { .058f, .063f }, { .037f, .060f } };
        n = 0; const int k = d.i(0, cnt(P)); F = P[k][0] + d.r(1, -.0012f, .0012f); K = P[k][1] + d.r(2, -.0007f, .0007f); D = d.r(3, .45f, .95f);
        if (start == ES_SOUP) for (int i = 0; i < cells() / 220 + 3; i++) { const int x = q.i(w), y = q.i(h), z = 2 + q.i(3); for (int j = -z; j <= z; j++) for (int e = -z; e <= z; e++) { a[I(x + e, y + j)] = .5f; b[I(x + e, y + j)] = .3f; } } else for (int i = 0; i < cells(); i++) if (m[i]) { a[i] = .5f; b[i] = .2f + .2f * q.f(); } near(N8); show();
    }
    void show() { for (int i = 0; i < cells(); i++) v[i] = (u8)clampv((int)(b[i] * 640), 0, 255); }
    void step() override {
        for (int e = 0; e < 12; e++) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const int i = y * w + x; const int* o = of(i); const float la = .2f * (a[o[0]] + a[o[1]] + a[o[2]] + a[o[3]]) + .05f * (a[o[4]] + a[o[5]] + a[o[6]] + a[o[7]]) - a[i], lb = .2f * (b[o[0]] + b[o[1]] + b[o[2]] + b[o[3]]) + .05f * (b[o[4]] + b[o[5]] + b[o[6]] + b[o[7]]) - b[i], z = a[i] * b[i] * b[i]; float f = F, k = K; if (L == 1) { f = .014f + .058f * y / h; k = .046f + .019f * (1 - fabsf(2.f * x / w - 1)); } A[i] = clampv(a[i] + D * la - z + f * (1 - a[i]), 0.f, 1.f); B[i] = clampv(b[i] + D * .5f * lb + z - (k + f) * b[i], 0.f, 1.f); } a.swap(A); b.swap(B); } show();
    }
    int per() const override { return 2; } int warm() const override { return start == ES_SOUP ? 60 : 25; }
};

// ------------------------------------------------------------------ slime mold: follow the smell, leave more of it
struct WSlime : World {
    struct A { float x, y, a; int s; }; std::vector<A> ag; std::vector<float> t[3]; int S; float sa, sd, ra, fade;
    WSlime(const Recipe& r, int W, int H) : World(r, W, H) { S = L ? 2 + d.i(9, 2) : 1; n = L ? 1 + S * 4 : 0; sa = d.r(0, .25f, 1.3f); sd = d.r(1, 2, 9); ra = d.r(2, .2f, 1.2f); fade = d.r(3, .8f, .95f); for (int k = 0; k < S; k++) t[k].assign(cells(), 0); const int N = std::max(60, (int)(cells() * d.r(4, .05f, .2f))); for (int i = 0; i < N; i++) { const int c = inside(); ag.push_back({ c % w + q.f(), c / w + q.f(), q.f() * TAU, i % S }); } }
    float smell(const A& a, float o) const { const int c = I((int)floorf(a.x + cosf(a.a + o) * sd), (int)floorf(a.y + sinf(a.a + o) * sd)); float s = 0; for (int k = 0; k < S; k++) s += k == a.s ? t[k][c] : -t[k][c]; return s; }
    void step() override {
        for (A& a : ag) { const float f = smell(a, 0), l = smell(a, -sa), e = smell(a, sa); if (f < l && f < e) a.a += q.ch(.5f) ? ra : -ra; else if (l > e && l > f) a.a -= ra; else if (e > f) a.a += ra; a.x += cosf(a.a); a.y += sinf(a.a); if (a.x < 0) a.x += w; if (a.y < 0) a.y += h; if (a.x >= w) a.x -= w; if (a.y >= h) a.y -= h; t[a.s][I((int)a.x, (int)a.y)] += 1; }
        std::vector<float> o(cells()); for (int k = 0; k < S; k++) { auto& z = t[k]; for (int y = 0; y < h; y++) { const int u = (y ? y - 1 : h - 1) * w, c = y * w, b = (y + 1 < h ? y + 1 : 0) * w; for (int x = 0; x < w; x++) { const int l = x ? x - 1 : w - 1, e = x + 1 < w ? x + 1 : 0; o[c + x] = fade * (.4f * z[c + x] + (z[u + l] + z[u + x] + z[u + e] + z[c + l] + z[c + e] + z[b + l] + z[b + x] + z[b + e]) * .075f); } } z.swap(o); }
        for (int i = 0; i < cells(); i++) { if (S == 1) { const float z = t[0][i]; v[i] = (u8)(255 * z / (z + .9f)); continue; } int k = 0; for (int j = 1; j < S; j++) if (t[j][i] > t[k][i]) k = j; const float z = t[k][i]; v[i] = z < .12f ? 0 : (u8)(1 + k * 4 + std::min(3, (int)(4 * z / (z + 1)))); }
    }
    int per() const override { return 2; } int warm() const override { return start == ES_SOUP ? 70 : 6; }
};

// ------------------------------------------------------------------ dots that like and dislike each other, never fairly
struct WLove : World {
    struct P { float x, y, a, b; int k; }; std::vector<P> p; int K; float g[6][6], R, drag; std::vector<u8> fade;
    WLove(const Recipe& r, int W, int H) : World(r, W, H), fade(v) { K = 3 + d.i(0, 4); n = L ? 1 + K * 3 : 1 + K; for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) g[i][j] = (d.b[(i * 6 + j) % 11 + 1] ^ (d.b[(i * 5 + j * 3) % 12] >> 2 & 63)) / 127.5f - 1; R = std::min(std::min(w, h) * .45f, d.r(10, 9, 20)); drag = d.r(11, .6f, .85f); const int N = clampv(cells() / 14, 70, 640); for (int i = 0; i < N; i++) { const int c = inside(); p.push_back({ c % w + q.f(), c / w + q.f(), 0, 0, q.i(K) }); } show(); }
    void show() { if (L) { for (int i = 0; i < cells(); i++) if (fade[i] && ++fade[i] > 9) { fade[i] = 0; v[i] = 0; } else if (fade[i]) v[i] = (u8)((v[i] - 1) / 3 * 3 + (fade[i] < 3 ? 3 : fade[i] < 6 ? 2 : 1)); } else std::fill(v.begin(), v.end(), (u8)0); for (P& a : p) for (int e = 0; e < 4; e++) { const int c = I((int)a.x + (e & 1), (int)a.y + (e >> 1)); v[c] = (u8)(L ? a.k * 3 + 3 : a.k + 1); fade[c] = 1; } }
    void step() override {
        const float b = .3f; for (P& a : p) { float fx = 0, fy = 0; for (const P& o : p) { float x = o.x - a.x, y = o.y - a.y; if (x > w * .5f) x -= w; else if (x < -w * .5f) x += w; if (y > h * .5f) y -= h; else if (y < -h * .5f) y += h; const float k = x * x + y * y; if (k <= 0 || k >= R * R) continue; const float e = sqrtf(k), z = e / R, f = z < b ? z / b - 1 : g[a.k][o.k] * (1 - fabsf(2 * z - 1 - b) / (1 - b)); fx += x / e * f; fy += y / e * f; } a.a = a.a * drag + fx * .16f; a.b = a.b * drag + fy * .16f; const float s = sqrtf(a.a * a.a + a.b * a.b); if (s > 2) { a.a *= 2 / s; a.b *= 2 / s; } }
        for (P& a : p) { a.x += a.a; a.y += a.b; a.x -= floorf(a.x / w) * w; a.y -= floorf(a.y / h) * h; if (a.x >= w) a.x = 0; if (a.y >= h) a.y = 0; } show();
    }
    int per() const override { return 2; } int warm() const override { return start == ES_SOUP ? 70 : 8; }
};

// ------------------------------------------------------------------ birds: keep up, keep close, keep off
struct WFlock : World {
    struct P { float x, y, a, b; }; std::vector<P> p, hk; std::vector<u8> t; float see, al, co, se, sp;
    WFlock(const Recipe& r, int W, int H) : World(r, W, H), t(v) { n = 6; see = d.r(0, 5, 14); al = d.r(1, .02f, .3f); co = d.r(2, .002f, .03f); se = d.r(3, .05f, .4f); sp = d.r(4, .7f, 1.7f); const int N = clampv(cells() / 40, 40, 420); for (int i = 0; i < N; i++) { const int c = inside(); const float a = q.f() * TAU; p.push_back({ (float)(c % w), (float)(c / w), cosf(a), sinf(a) }); } if (L) for (int i = 0; i < 1 + d.i(5, 3); i++) hk.push_back({ q.f() * w, q.f() * h, 1, 0 }); }
    void step() override {
        auto way = [&](const P& a, const P& o, float& x, float& y) { x = o.x - a.x; y = o.y - a.y; if (x > w * .5f) x -= w; else if (x < -w * .5f) x += w; if (y > h * .5f) y -= h; else if (y < -h * .5f) y += h; return x * x + y * y; }; auto go = [&](P& a, float s) { const float k = sqrtf(a.a * a.a + a.b * a.b) + 1e-4f; a.a *= s / k; a.b *= s / k; a.x += a.a; a.y += a.b; a.x -= floorf(a.x / w) * w; a.y -= floorf(a.y / h) * h; if (a.x >= w) a.x = 0; if (a.y >= h) a.y = 0; };
        for (P& a : p) { float x, y, vx = 0, vy = 0, cx = 0, cy = 0, sx = 0, sy = 0; int k = 0; for (const P& o : p) { const float e = way(a, o, x, y); if (e <= 0 || e > see * see) continue; k++; vx += o.a; vy += o.b; cx += x; cy += y; if (e < 5) { sx -= x; sy -= y; } } if (k) { a.a += (vx / k - a.a) * al + cx / k * co + sx * se; a.b += (vy / k - a.b) * al + cy / k * co + sy * se; } a.a += (q.f() - .5f) * .16f; a.b += (q.f() - .5f) * .16f; for (const P& o : hk) { const float e = way(a, o, x, y); if (e < 160) { a.a -= x / (e + 1) * 4; a.b -= y / (e + 1) * 4; } } }
        for (P& a : p) go(a, sp); for (P& a : hk) { float x, y, bx = 1, by = 0, best = 1e9f; for (const P& o : p) { const float e = way(a, o, x, y); if (e < best) { best = e; bx = x; by = y; } } const float k = sqrtf(bx * bx + by * by) + .01f; a.a += bx / k * .25f; a.b += by / k * .25f; go(a, sp * 1.15f); }
        for (int i = 0; i < cells(); i++) { if (t[i]) t[i]--; v[i] = t[i] > 8 ? 3 : t[i] > 4 ? 2 : t[i] ? 1 : 0; } for (const P& a : p) { const int c = I((int)a.x, (int)a.y); t[c] = 13; v[c] = 4; v[I((int)(a.x + a.a * .8f / sp + .5f), (int)(a.y + a.b * .8f / sp + .5f))] = 4; } for (const P& a : hk) for (int j = -1; j < 2; j++) for (int e = -1; e < 2; e++) v[I((int)a.x + e, (int)a.y + j)] = 5;
    }
    int per() const override { return 1; } int warm() const override { return 90; }
};

// ------------------------------------------------------------------ ice out of damp air (Reiter), and corals out of drifting dust
struct WCrystal : World {
    std::vector<float> s, t; std::vector<int> hx; int hh, each = 1, dust = 0, all = 0; float al, be, ga; std::vector<int> cf; bool full = false;
    WCrystal(const Recipe& r, int W, int H) : World(r, W, H) {
        n = 0; if (L) { grow0(); return; } hh = (int)(h / .866f) + 1; hh += hh & 1; be = d.r(0, .3f, .92f); ga = powf(10, d.r(1, -4.2f, -1.9f)); al = d.r(2, .5f, 2.4f); s.assign((size_t)w * hh, be); t = s; hx.resize((size_t)w * hh * 6); static const int A[] = { 1, 0, -1, 0, 0, 1, 0, -1, -1, 1, -1, -1 }, B[] = { 1, 0, -1, 0, 0, 1, 0, -1, 1, 1, 1, -1 };
        for (int y = 0; y < hh; y++) for (int x = 0; x < w; x++) for (int k = 0; k < 6; k++) { const int* o = y & 1 ? B : A; const int X = x + o[k * 2], Y = y + o[k * 2 + 1]; hx[((size_t)y * w + x) * 6 + k] = X < 0 || Y < 0 || X >= w || Y >= hh ? -1 : Y * w + X; }
        const bool one = start == ES_SOUP || start == ES_DROP || start == ES_STRIPES || start == ES_HALF || start == ES_DIAG || start == ES_CHECK || start == ES_FRAME; if (one) s[(size_t)(hh / 2) * w + w / 2] = 1; else if (start == ES_DROPS) for (int i = 0; i < 4; i++) s[(size_t)(hh * (1 + q.i(8)) / 10) * w + w * (1 + q.i(8)) / 10] = 1; else for (int y = 0; y < hh; y++) for (int x = 0; x < w; x++) if (m[(size_t)std::min(h - 1, (int)(y * .866f)) * w + x]) s[(size_t)y * w + x] = 1;
        const auto s0 = s; int T = 0; while (T < 2600 && !full) { one_(); T++; } s = s0; full = false; each = std::max(1, T / nf); show();
    }
    void one_() {
        const int N = w * hh; std::vector<u8> re(N, 0); for (int i = 0; i < N; i++) { bool a = s[i] >= 1; for (int k = 0; k < 6 && !a; k++) { const int o = hx[(size_t)i * 6 + k]; a = o >= 0 && s[o] >= 1; } re[i] = a; }
        for (int i = 0; i < N; i++) { float u = re[i] ? 0 : s[i], z = 0; for (int k = 0; k < 6; k++) { const int o = hx[(size_t)i * 6 + k]; z += o < 0 ? be : re[o] ? 0 : s[o]; } t[i] = (re[i] ? s[i] + ga : 0) + u + al * .5f * (z / 6 - u); } s.swap(t);
        const int e = 3; for (int x = e; x < w - e && !full; x++) full = s[(size_t)e * w + x] >= 1 || s[(size_t)(hh - 1 - e) * w + x] >= 1; for (int y = e; y < hh - e && !full; y++) full = s[(size_t)y * w + e] >= 1 || s[(size_t)y * w + w - 1 - e] >= 1;
    }
    void show() { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float z = s[(size_t)std::min(hh - 1, (int)(y / .866f)) * w + x]; v[(size_t)y * w + x] = z >= 1 ? (u8)clampv((int)(120 + 135 * (1 - expf(-(z - 1) * 2.2f))), 120, 255) : (u8)clampv((int)(z / be * 34), 0, 40); } }
    void grow0() { all = std::max(80, (int)(cells() * d.r(2, .1f, .24f))); each = std::max(1, all / nf); if (start == ES_SOUP || start == ES_DROP) v[(size_t)(h / 2) * w + w / 2] = 60; else if (start == ES_HALF || start == ES_STRIPES) for (int x = 0; x < w; x++) v[(size_t)(h - 1) * w + x] = 60; else for (int i = 0; i < cells(); i++) if (m[i]) v[i] = 60; near(d.b[3] & 1 ? N8 : N4); }
    void grow() {   // a grain drifts until it touches; a lazy one slides on for a while and makes the branches fat
        const float lazy = d.r(0, .05f, 1), dx = d.r(1, -.3f, .3f), dy = start == ES_HALF || start == ES_STRIPES ? .35f : 0; int c = 0; for (int g = 0; g < 60; g++) { c = q.i(cells()); if (!v[c]) break; } if (v[c]) { full = true; return; } int x = c % w, y = c / w; for (int g = 0; g < 9000; g++) { const int i = y * w + x; bool touch = false; for (int k = 0; k < nn; k++) touch |= v[of(i)[k]] != 0; if (touch && q.ch(lazy)) { v[i] = (u8)clampv(60 + dust * 195 / all, 60, 255); dust++; return; } int X = x, Y = y; const float z = q.f(); if (z < .5f) X += q.f() < .5f + dx ? 1 : -1; else Y += q.f() < .5f + dy ? 1 : -1; X = imod(X, w); Y = imod(Y, h); if (!v[(size_t)Y * w + X]) { x = X; y = Y; } }
    }
    void step() override { if (L) { for (int i = 0; i < each && dust < all && !full; i++) grow(); return; } for (int i = 0; i < each && !full; i++) one_(); show(); }
};

// ------------------------------------------------------------------ a pile of sand that slides when it gets too steep
struct WSand : World {
    std::vector<int> s; std::vector<int> at_; int top, pour;
    WSand(const Recipe& r, int W, int H) : World(r, W, H), s((size_t)W * H, 0) { const int t = d.i(0, 4); near(t == 0 ? N4 : t == 1 ? N8 : t == 2 ? HEX : KNIGHT); top = nn; n = top + 1; const int k = L ? 2 + d.i(1, 5) : 1; for (int i = 0; i < k; i++) at_.push_back(k == 1 ? (h / 2) * w + w / 2 : (int)(h * (.15f + .7f * d.f(2 + i))) * w + (int)(w * (.15f + .7f * d.f(7 + i)))); if (start > ES_DROPS) for (int i = 0; i < cells(); i++) if (m[i]) s[i] = top - 1 - (q.ch(.3f)); pour = std::max(4, (int)(cells() * d.r(11, .5f, 1.4f) * top / 5 / nf / k)); settle(3); }
    void settle(int most) { for (int g = 0; g < most; g++) { bool any_ = false; for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) { const int i = y * w + x; if (s[i] < top) continue; const int e = s[i] / top; s[i] -= e * top; const int* o = of(i); for (int k = 0; k < nn; k++) s[o[k]] += e; any_ = true; } for (int x = 0; x < w; x++) s[x] = s[(size_t)(h - 1) * w + x] = 0; for (int y = 0; y < h; y++) s[(size_t)y * w] = s[(size_t)y * w + w - 1] = 0; if (!any_) break; } for (int i = 0; i < cells(); i++) v[i] = (u8)std::min(top, s[i]); }
    void step() override { for (int c : at_) s[c] += pour; settle(900); }
};

// ------------------------------------------------------------------ rabbits, foxes and grass
struct WHunt : World {
    float breed, eat, die, gr;
    WHunt(const Recipe& r, int W, int H) : World(r, W, H) { near(N8); n = L ? 4 : 3; breed = d.r(0, .18f, .8f); eat = d.r(1, .35f, 1); die = d.r(2, .05f, .26f); gr = d.r(3, .02f, .2f); for (int i = 0; i < cells(); i++) { const float z = q.f(); v[i] = L ? 1 : 0; if (m[i] && z < .3f) v[i] = (u8)(n - 2); if (m[i] && z > .88f) v[i] = (u8)(n - 1); } }
    void step() override { const u8 R = (u8)(n - 2), F = (u8)(n - 1); for (int k = cells(); k > 0; k--) { const int a = q.i(cells()), b = of(a)[q.i(nn)]; const u8 c = v[a]; if (c == R) { if (L ? v[b] == 1 : v[b] == 0) { if (q.ch(breed)) v[b] = R; } else if (L && q.ch(.05f)) v[a] = 0; } else if (c == F) { if (v[b] == R && q.ch(eat)) v[b] = F; else if (q.ch(die)) v[a] = 0; } else if (L && c == 0 && q.ch(gr)) v[a] = 1; if (q.i(60000) == 0) v[a] = q.ch(.6f) ? R : F; } }
    int per() const override { return 1; } int warm() const override { return start == ES_SOUP ? 80 : 14; }
};

// ------------------------------------------------------------------ a forest, lightning, and what grows back
struct WFire : World {
    std::vector<u8> t; float gr, bolt, ch, wx, wy;
    WFire(const Recipe& r, int W, int H) : World(r, W, H), t(v) { near(N8); n = 7; gr = d.r(0, .01f, .07f); bolt = powf(10, d.r(1, -5.2f, -3.6f)); ch = d.r(2, .35f, .95f); const float a = d.f(3) * TAU; wx = cosf(a); wy = sinf(a); for (int i = 0; i < cells(); i++) v[i] = m[i] ? (u8)(2 + q.i(3)) : 0; for (int i = 0; i < 2; i++) v[inside()] = 6; }
    void step() override { static const float X[] = { 1, -1, 0, 0, .7f, -.7f, .7f, -.7f }, Y[] = { 0, 0, 1, -1, .7f, -.7f, -.7f, .7f }; for (int i = 0; i < cells(); i++) { const u8 c = v[i]; if (c == 0) t[i] = q.ch(gr) ? 2 : 0; else if (c == 1) t[i] = q.ch(.25f) ? 0 : 1; else if (c >= 5) t[i] = c == 6 ? 5 : 1; else { bool f = q.f() < bolt; const int* o = of(i); for (int k = 0; k < nn && !f; k++) if (v[o[k]] == 6) f = q.ch(L ? ch * clampv(.45f - .75f * (X[k] * wx + Y[k] * wy), .02f, 1.f) : ch * .5f); t[i] = f ? 6 : c < 4 && q.ch(.06f) ? c + 1 : c; } } v.swap(t); }
    int per() const override { return 1; } int warm() const override { return start == ES_SOUP ? 100 : 0; }
};

// ------------------------------------------------------------------ every cell a brain with three weights
struct WBrain : World {
    std::vector<float> s, t, p; float c, e, k; int act;
    WBrain(const Recipe& r, int W, int H) : World(r, W, H), s((size_t)W * H, 0.f), t(s), p(s) { near(N8); n = 0; c = d.r(0, -1, 1); e = d.r(1, -1, 1); k = d.r(2, -1, 1); act = d.i(3, 5); for (int i = 0; i < cells(); i++) s[i] = m[i] ? q.f() : 0; show(); }
    void show() { for (int i = 0; i < cells(); i++) v[i] = (u8)clampv((int)(fabsf(s[i]) * 255), 0, 255); }
    void step() override { for (int i = 0; i < cells(); i++) { const int* o = of(i); float x = c * s[i] + e * (s[o[0]] + s[o[1]] + s[o[2]] + s[o[3]]) + k * (s[o[4]] + s[o[5]] + s[o[6]] + s[o[7]]); if (L) x -= p[i] * d.r(4, .2f, .9f); float y = act == 0 || act == 4 ? 1 - expf(-.42f * x * x) : act == 1 ? fabsf(1.2f * x) : act == 2 ? sinf(x * d.r(5, 1, 3)) : x / (1 + fabsf(x)) * 1.3f; t[i] = clampv(y, act == 2 || act == 3 ? -1.f : 0.f, 1.f); } p = s; s.swap(t); show(); }
    int per() const override { return 2; } int warm() const override { return 70; }
};

// ------------------------------------------------------------------ the game of life with the corners rounded off (after Lenia)
struct WSoft : World {
    std::vector<float> s, t; struct K { int x, y; float k; }; std::vector<K> ker; float mu, si, dt;
    WSoft(const Recipe& r, int W, int H) : World(r, W, H), s((size_t)W * H, 0.f), t(s) {
        n = 0; const int R = std::min(4 + d.i(0, 5), std::min(w, h) / 2 - 1); mu = d.r(1, .13f, .34f); si = mu * d.r(2, .1f, .2f); dt = d.r(3, .1f, .3f); float sum = 0; for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) { const float z = sqrtf((float)(x * x + y * y)) / (R + .5f); if (z <= 0 || z >= 1) continue; const float a = L ? fmodf(z * 2, 1) : z; const float g = a <= .01f || a >= .99f ? 0 : expf(4 - 1 / (a * (1 - a))) * (L && z > .5f ? d.r(4, .2f, 1) : 1); if (g > .01f) { ker.push_back({ x, y, g }); sum += g; } } for (K& k : ker) k.k /= sum;
        const float lo = mu * 2.6f; const int B = std::max(3, R); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const int i = y * w + x; const bool on = hash2(x / B, y / B, (int)(q.s & 0xFFFF)) % 100 < 62; s[i] = m[i] && on ? std::min(1.f, lo * q.f()) : 0; q.u(); } show();
    }
    void show() { for (int i = 0; i < cells(); i++) v[i] = (u8)clampv((int)(s[i] * 255), 0, 255); }
    void step() override { const int R = 9; const int pw = w + 2 * R; std::vector<float> z((size_t)pw * (h + 2 * R)); for (int y = 0; y < h + 2 * R; y++) for (int x = 0; x < pw; x++) z[(size_t)y * pw + x] = s[I(x - R, y - R)]; std::vector<int> of_; std::vector<float> kk; for (const K& k : ker) { of_.push_back(k.y * pw + k.x); kk.push_back(k.k); } const int N = (int)kk.size(); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float* a = &z[(size_t)(y + R) * pw + x + R]; float u = 0; for (int k = 0; k < N; k++) u += a[of_[k]] * kk[k]; const float g = (u - mu) / si; float& o = s[(size_t)y * w + x]; o = clampv(o + dt * (2 * expf(-g * g * .5f) - 1), 0.f, 1.f); } show(); }
    int per() const override { return 1; } int warm() const override { return start == ES_SOUP ? 30 : 4; }
};

// ------------------------------------------------------------------ fireflies that try to blink together
struct WBlink : World {
    std::vector<float> a, o, S, C; float k, lag;
    WBlink(const Recipe& r, int W, int H) : World(r, W, H), a((size_t)W * H, 0.f), o(a), S(a), C(a) { static const int Z[] = { N8, N12, KNIGHT, N4 }; near(Z[d.i(0, 4)]); n = 0; k = d.r(1, .15f, .7f) / nn; lag = L ? d.r(2, .5f, 1.35f) : 0; const float f = d.r(3, .12f, .35f), sp = L ? .01f : d.r(4, .01f, .1f); for (int i = 0; i < cells(); i++) { a[i] = m[i] ? q.f() * TAU : 0; o[i] = f + sp * (q.f() - .5f); } show(); }
    void show() { for (int i = 0; i < cells(); i++) v[i] = (u8)(127.5f + 127 * cosf(a[i])); }
    void step() override { for (int i = 0; i < cells(); i++) { S[i] = sinf(a[i]); C[i] = cosf(a[i]); } const float cl = cosf(lag), sl = sinf(lag); for (int i = 0; i < cells(); i++) { float x = 0, y = 0; const int* e = of(i); for (int j = 0; j < nn; j++) { x += C[e[j]]; y += S[e[j]]; } const float sn = y * C[i] - x * S[i], cs = x * C[i] + y * S[i]; a[i] += o[i] + k * (sn * cl - cs * sl); if (a[i] > TAU) a[i] -= TAU; else if (a[i] < 0) a[i] += TAU; } show(); }
    int per() const override { return 2; } int warm() const override { return 45; }
};

// ------------------------------------------------------------------ rain on a landscape
struct WRiver : World {
    std::vector<float> z, wet; float cut;
    WRiver(const Recipe& r, int W, int H) : World(r, W, H), z((size_t)W * H), wet(z.size(), 0.f) { n = 13; cut = d.r(0, .1f, .5f); const float f = d.r(1, .03f, .08f), tilt = d.r(2, .2f, 1), a = d.f(3) * TAU; const int sd = (int)(d.all() & 0xFFFF); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float u = 2.f * x / w - 1, e = 2.f * y / h - 1, k = pfbm(x * f, y * f, 256, 256, sd, 5); z[(size_t)y * w + x] = L ? 1.3f - sqrtf(u * u + e * e) + (k - .5f) * .9f : k * 1.4f + tilt * .4f * (u * cosf(a) + e * sinf(a)); if (start > ES_DROPS && m[(size_t)y * w + x]) z[(size_t)y * w + x] += .45f; } show(); }
    void show() { float lo = 1e9f, hi = -1e9f; for (float e : z) { lo = std::min(lo, e); hi = std::max(hi, e); } for (int i = 0; i < cells(); i++) { const float e = wet[i]; v[i] = e > 6 ? 0 : e > 3 ? 1 : e > 1.6f ? 2 : (u8)clampv(3 + (int)((z[i] - lo) / (hi - lo + 1e-5f) * 10), 3, 12); } }
    void step() override {
        for (float& e : wet) e *= .86f; const int N = std::max(20, cells() / 45); for (int k = 0; k < N; k++) { int x = 1 + q.i(w - 2), y = 1 + q.i(h - 2); float load = 0; for (int g = 0; g < w + h; g++) { int bx = 0, by = 0; const float c = z[(size_t)y * w + x]; float best = c; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { const float e = z[(size_t)(y + j) * w + x + i] + q.f() * .002f; if (e < best) { best = e; bx = i; by = j; } } wet[(size_t)y * w + x] += .5f; if (!bx && !by) { z[(size_t)y * w + x] += load * .6f + .002f; break; } const float fall = c - best, want = std::min(.05f, fall * cut); if (load < want) { z[(size_t)y * w + x] -= (want - load) * .5f; load += (want - load) * .5f; } else { z[(size_t)y * w + x] += (load - want) * .3f; load -= (load - want) * .3f; } x += bx; y += by; if (x < 1 || y < 1 || x > w - 2 || y > h - 2) break; } } show();
    }
    int per() const override { return 1; } int warm() const override { return 5; }
};

// ------------------------------------------------------------------ termites without a plan, tidying up
struct WTidy : World {
    struct A { int x, y, a, c; }; std::vector<A> an; std::vector<u8> s;
    WTidy(const Recipe& r, int W, int H) : World(r, W, H), s(v) { n = L ? 5 : 3; near(N8); const float p = d.r(0, .12f, .42f); for (int i = 0; i < cells(); i++) if (m[i] && q.ch(p)) s[i] = L ? (u8)(1 + q.i(3)) : 1; const int N = std::max(8, (int)(cells() * d.r(1, .006f, .03f))); for (int i = 0; i < N; i++) an.push_back({ q.i(w), q.i(h), q.i(8), 0 }); show(); }
    void show() { v = s; for (A& a : an) v[(size_t)a.y * w + a.x] = (u8)(n - 1); }
    void step() override { static const int X[] = { 1, 1, 0, -1, -1, -1, 0, 1 }, Y[] = { 0, 1, 1, 1, 0, -1, -1, -1 }; const float turn = d.r(2, .1f, .8f); for (int g = 0; g < 90; g++) for (A& a : an) { if (q.ch(turn)) a.a = (a.a + (q.ch(.5f) ? 1 : 7)) & 7; const int nx = imod(a.x + X[a.a], w), ny = imod(a.y + Y[a.a], h), c = ny * w + nx; const u8 z = s[c]; if (z && !a.c) { int same = 0; for (int k = 0; k < nn; k++) same += s[of(c)[k]] == z; if (same < 6 && q.f() < 1.1f - same * .17f) { a.c = z; s[c] = 0; a.a = (a.a + 4) & 7; } else a.a = (a.a + 3 + q.i(3)) & 7; } else if (z) { if (z == a.c) { const int u = a.y * w + a.x; if (!s[u]) { s[u] = (u8)a.c; a.c = 0; } } a.a = (a.a + 3 + q.i(3)) & 7; } if (!s[c]) { a.x = nx; a.y = ny; } else if (s[(size_t)a.y * w + a.x]) { a.x = nx; a.y = ny; } } show(); }
    int per() const override { return 1; } int warm() const override { return start == ES_SOUP ? 30 : 0; }
};

// ------------------------------------------------------------------ cars that only know one direction
struct WCars : World {
    int tick = 0; WCars(const Recipe& r, int W, int H) : World(r, W, H) { n = L ? 5 : 3; const float p = L ? d.r(0, .12f, .34f) : d.r(0, .24f, .42f), k = d.r(1, .3f, .7f); for (int i = 0; i < cells(); i++) if (m[i] && q.ch(start == ES_SOUP ? p : .6f)) v[i] = (u8)(q.ch(k) ? 1 : 2) + (L && q.ch(.5f) ? 2 : 0); }
    void step() override { const int t = tick++ % (n - 1) + 1; static const int X[] = { 0, 1, 0, -1, 0 }, Y[] = { 0, 0, 1, 0, -1 }; std::vector<u8> o = v; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const int i = y * w + x; if (v[i] != t) continue; const int c = I(x + X[t], y + Y[t]); if (!v[c]) { o[c] = (u8)t; o[i] = 0; } } v.swap(o); }
    int per() const override { return n - 1; } int warm() const override { return start == ES_SOUP ? 500 : 0; }
};

// ------------------------------------------------------------------ little magnets that would rather agree
struct WMagnet : World {
    float T, up; WMagnet(const Recipe& r, int W, int H) : World(r, W, H) { static const int Z[] = { N8, N4, HEX, N8 }; near(Z[d.i(3, 4)]); n = L ? 3 + d.i(0, 8) : 2; T = nn * d.r(1, .06f, L ? .22f : .5f); up = L ? 0 : d.r(2, -.25f, .25f); for (int i = 0; i < cells(); i++) v[i] = m[i] ? (u8)q.i(n) : 0; }
    void step() override { for (int k = cells(); k > 0; k--) { const int a = q.i(cells()); const int* o = of(a); const u8 c = v[a], e = L ? v[o[q.i(nn)]] : 1 - c; if (e == c && !L) continue; const u8 z = L && q.ch(.02f) ? (u8)q.i(n) : e; int g = 0; for (int j = 0; j < nn; j++) g += (v[o[j]] == z) - (v[o[j]] == c); const float E = g + (L ? 0 : (z ? up : -up)); if (E >= 0 || q.f() < expf(E / T)) v[a] = z; } }
    int per() const override { return 1; } int warm() const override { return start == ES_SOUP ? 12 : 3; }
};

// ------------------------------------------------------------------ grazers with genes of their own: who eats has children, children are never quite the same
struct WEvolve : World {
    struct A { int x, y, a, e; u8 g[4]; }; std::vector<A> an; std::vector<u8> food; std::vector<u8> rich; float gr;
    WEvolve(const Recipe& r, int W, int H) : World(r, W, H), food(v), rich(v) { n = 8; gr = d.r(0, .004f, .02f); for (int i = 0; i < cells(); i++) { food[i] = q.ch(.3f); rich[i] = 1; } if (L) { std::fill(rich.begin(), rich.end(), (u8)0); for (int k = 0; k < 2 + d.i(1, 4); k++) { const float cx = d.f(2 + k) * w, cy = d.f(6 + k) * h, R = std::min(w, h) * (.1f + .12f * d.f(9)); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if ((x - cx) * (x - cx) + (y - cy) * (y - cy) < R * R) rich[(size_t)y * w + x] = 1; } } for (int i = 0; i < std::max(20, cells() / 60); i++) { const int c = inside(); A a = { c % w, c / w, q.i(4), 40 + q.i(40), {} }; for (u8& z : a.g) z = (u8)(20 + q.i(200)); an.push_back(a); } show(); }
    static int type(const A& a) { const int s = a.g[0] + a.g[1] + a.g[2] + 1; return a.g[3] > 150 ? 7 : a.g[0] * 2 > s ? 6 : a.g[1] * 5 > s * 3 ? 5 : a.g[2] * 5 > s * 3 ? 4 : a.g[0] * 4 < s ? 3 : 2; }
    void show() { for (int i = 0; i < cells(); i++) v[i] = food[i]; for (const A& a : an) v[(size_t)a.y * w + a.x] = (u8)type(a); }
    void step() override {
        static const int X[] = { 0, 1, 0, -1 }, Y[] = { -1, 0, 1, 0 }; for (int i = 0; i < cells(); i++) if (!food[i] && q.f() < (rich[i] ? gr * (L ? 5 : 1) : gr * .06f)) food[i] = 1; const size_t N = an.size(); std::vector<A> next; next.reserve(N * 2); const size_t room = (size_t)cells() / 5;
        for (A a : an) { const int ahead = I(a.x + X[a.a], a.y + Y[a.a]); const bool sees = food[ahead] && q.i(256) < a.g[3]; if (!sees) { const int s = a.g[0] + a.g[1] + a.g[2] + 1, z = q.i(s); a.a = (a.a + (z < a.g[0] ? 0 : z < a.g[0] + a.g[1] ? 3 : 1)) & 3; } a.x = imod(a.x + X[a.a], w); a.y = imod(a.y + Y[a.a], h); u8& f = food[(size_t)a.y * w + a.x]; if (f) { a.e += 14; f = 0; } a.e -= 1 + (a.g[3] > 150); if (a.e <= 0) continue; if (a.e > 90 && next.size() < room) { a.e /= 2; A b = a; b.a = q.i(4); u8& z = b.g[q.i(4)]; z = (u8)clampv((int)z + q.i(121) - 60, 1, 255); next.push_back(b); } next.push_back(a); } an.swap(next); if (an.size() < 4) for (int i = 0; i < 6; i++) { A a = { q.i(w), q.i(h), q.i(4), 60, { (u8)q.i(256), (u8)q.i(256), (u8)q.i(256), (u8)q.i(256) } }; an.push_back(a); } show();
    }
    int per() const override { return 3; } int warm() const override { return 260; }
};

#include "emerge3.h"
static std::unique_ptr<World> makeWorld(const Recipe& r, int w, int h) {
    World* o = newerWorld(r, w, h); if (o) return std::unique_ptr<World>(o); switch (r[R_KIND]) {
    case KD_E_CELLS: o = new WCells(r, w, h); break; case KD_E_CYCLE: o = new WCycle(r, w, h); break; case KD_E_CARPET: o = new WCarpet(r, w, h); break; case KD_E_ANTS: o = new WAnts(r, w, h); break; case KD_E_CHEM: o = new WChem(r, w, h); break;
    case KD_E_SLIME: o = new WSlime(r, w, h); break; case KD_E_LOVE: o = new WLove(r, w, h); break; case KD_E_FLOCK: o = new WFlock(r, w, h); break; case KD_E_CRYSTAL: o = new WCrystal(r, w, h); break; case KD_E_SAND: o = new WSand(r, w, h); break;
    case KD_E_HUNT: o = new WHunt(r, w, h); break; case KD_E_FIRE: o = new WFire(r, w, h); break; case KD_E_BRAIN: o = new WBrain(r, w, h); break; case KD_E_SOFT: o = new WSoft(r, w, h); break; case KD_E_BLINK: o = new WBlink(r, w, h); break;
    case KD_E_RIVER: o = new WRiver(r, w, h); break; case KD_E_TIDY: o = new WTidy(r, w, h); break; case KD_E_CARS: o = new WCars(r, w, h); break; case KD_E_MAGNET: o = new WMagnet(r, w, h); break; default: o = new WEvolve(r, w, h); }
    return std::unique_ptr<World>(o);
}
