// habitat.h - what the living finds and the stones are shown in instead of on a shelf: tanks, meadows, ponds, sand, outcrops of rock, digs.
// Everything here is built when the game starts, out of the same boards, rings and lumps as the slides and out of models the world has anyway,
// so none of it takes room in the exe. Which room has which: HAB. Where every piece sits and how it moves is in habitat.inc.
#pragma once
enum Hab { HB_ROW,      // on the shelves of a case, side by side, as ever
    HB_POND, HB_RIVER, HB_SEA, HB_REEF, HB_SEABED, HB_DEEP, HB_CORAL,      // tanks
    HB_BEACH, HB_MEADOW, HB_NIGHT, HB_MARSH, HB_HIVE, HB_LEAVES, HB_LOGS, HB_TALL, HB_SAND, HB_PASTURE, HB_FOREST, HB_BRANCHES, HB_NESTS, HB_FROGS, HB_BASK, HB_JUNGLE, HB_LAWN,
    HB_ORCHARD, HB_BERRIES, HB_FUNGI, HB_FIELD, HB_NEEDLES, HB_WILD, HB_GARDEN, HB_DAMP,      // troughs full of ground
    HB_STONE, HB_DIG };      // bare rock down to the floor
static const unsigned char HAB[WINGS][GALS] = {
    { HB_MEADOW, HB_NIGHT, HB_MARSH, HB_HIVE, HB_LEAVES, HB_LOGS, HB_TALL, HB_SAND },
    { HB_POND, HB_RIVER, HB_SEA, HB_REEF, HB_SEABED, HB_DEEP, HB_BEACH, HB_CORAL },
    { HB_PASTURE, HB_FOREST, HB_BRANCHES, HB_NESTS, HB_FROGS, HB_BASK, HB_JUNGLE, HB_LAWN },
    { HB_ORCHARD, HB_BERRIES, HB_FUNGI, HB_FIELD, HB_NEEDLES, HB_WILD, HB_GARDEN, HB_DAMP },
    { HB_DIG, HB_DIG, HB_DIG, HB_DIG, HB_DIG, HB_DIG, HB_DIG, HB_DIG },
    { HB_STONE, HB_STONE, HB_STONE, HB_STONE, HB_STONE, HB_STONE, HB_STONE, HB_STONE },
};      // artifacts, history, art, science and oddities stay in rows
static inline bool isTank(int h) { return h >= HB_POND && h <= HB_CORAL; }
static inline bool isBare(int h) { return h >= HB_STONE; }
static inline bool isWet(int h) { return h == HB_MARSH || h == HB_FROGS; }
static const float TANK_TOP = 1.80f, TANK_SEA = 1.72f, POND_Y = 0.75f, SHORE_Y = 0.69f;      // the upper edge of the glass, the water in there, in a pond, at the beach
enum { VE_PANE = 6, VE_POOL = 7 };      // two more veils, see shaders\veil.frag: a pane of glass with water behind it, and water seen from above

// where a piece belongs, measured from the middle of its case, and what it does there
enum Way_ { WY_ROW, WY_STAND, WY_FLY, WY_REST, WY_HOVER, WY_SWIM, WY_DRIFT, WY_TURN, WY_HOP };
struct Home { vec3 p; float yaw, w, h, seed; unsigned char way; int item; };

struct HabKit {
    Pack& P; SlMesh M; SlHands H; int seed = 1, dice = 0; HabKit(Pack& p) : P(p), M(p), H(M) {}
    float rnd01() { return slHash(seed * 131 + 7, dice++); }
    float rr(float a, float b) { return a + (b - a) * rnd01(); }
    // a model of the world as a part of this one. tall: how high it gets
    void stamp(const char* name, const Mat& A) {
        const Model m = P.models[P.model(name)]; const u16 i0 = (u16)M.v.size(); const float s = len(A.x);
        for (u32 k = 0; k < m.vn; k++) { Vtx q = P.v[m.vo + k]; const vec3 p = mPt(A, V(q.x, q.y, q.z)), n = norm(mDir(A, V((float)q.n[0], (float)q.n[1], (float)q.n[2]))); q.x = p.x; q.y = p.y; q.z = p.z; q.n[0] = (i8)(n.x * 127); q.n[1] = (i8)(n.y * 127); q.n[2] = (i8)(n.z * 127); if (q.m[1] == 1) q.u /= sqrtf(tmax(s, 0.05f)); /* the grain of the painting shrinks along, but not all the way */ M.v.push_back(q); }
        for (u32 k = 0; k < m.in; k++) M.ix.push_back((u16)(i0 + P.idx[m.io + k]));
    }
    float scaleFor(const char* name, float tall) const { const Model& m = P.models[P.model(name)]; return tall / (m.hi[1] - m.lo[1]); }
    void grow(const char* name, vec3 p, float tall, float yaw) { const Model& m = P.models[P.model(name)]; const float s = scaleFor(name, tall); stamp(name, mT(p) * mY(yaw) * mS(s) * mT(0, -tmax(m.lo[1], -0.10f * (m.hi[1] - m.lo[1])), 0)); }
    // eight corners: four below, four above, each from the left front on, to the right
    void hexa(const vec3* b, const vec3* t, const SlPaint& q, float ao = 0.8f) { for (int k = 0; k < 4; k++) { const int n = (k + 1) & 3; M.quad(t[k], t[n], b[k], b[n], q, ao); } M.quad(t[0], t[1], t[3], t[2], q, tmin(1.0f, ao + 0.15f)); }
    void box(vec3 a, vec3 b, const SlPaint& q, float ao = 0.8f) { const vec3 lo[4] = { V(a.x, a.y, b.z), V(b.x, a.y, b.z), V(b.x, a.y, a.z), V(a.x, a.y, a.z) }, hi[4] = { V(a.x, b.y, b.z), V(b.x, b.y, b.z), V(b.x, b.y, a.z), V(a.x, b.y, a.z) }; hexa(lo, hi, q, ao); }
    void smoothOut(size_t v0, size_t i0) {      // normals out of the triangles since then
        std::vector<vec3> n(M.v.size() - v0, V(0, 0, 0)); for (size_t k = i0; k + 2 < M.ix.size(); k += 3) { const Vtx &a = M.v[M.ix[k]], &b = M.v[M.ix[k + 1]], &c = M.v[M.ix[k + 2]]; const vec3 q = cross(V(b.x - a.x, b.y - a.y, b.z - a.z), V(c.x - a.x, c.y - a.y, c.z - a.z)); for (int j = 0; j < 3; j++) n[M.ix[k + j] - v0] += q; }
        for (size_t k = 0; k < n.size(); k++) { if (dot(n[k], n[k]) < 1e-12f) continue; const vec3 q = norm(n[k]); Vtx& o = M.v[v0 + k]; o.n[0] = (i8)(q.x * 127); o.n[1] = (i8)(q.y * 127); o.n[2] = (i8)(q.z * 127); }
    }
    // the ground of a habitat over a rectangle. skirt: bare rock goes on down to the floor
    template<class F, class C> void land(float hx, float hz, int nx, int nz, bool skirt, F h, C col) {
        const size_t v0 = M.v.size(), i0 = M.ix.size(); const vec3 up = V(0, 1, 0);
        for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) { const float x = -hx + 2 * hx * i / nx, z = -hz + 2 * hz * j / nz, y = h(x, z), e = 0.10f, dip = (h(x - e, z) + h(x + e, z) + h(x, z - e) + h(x, z + e)) / 4 - y; M.put(V(x, y, z), up, col(x, y, z), clampf(0.95f - 5.0f * dip, 0.45f, 1), 0.7f, 0, 1); }
        for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { const u16 a = (u16)(v0 + j * (nx + 1) + i); M.tri2((u16)(a + nx + 1), (u16)(a + nx + 2), a, (u16)(a + 1)); }
        smoothOut(v0, i0); if (!skirt) return;
        std::vector<vec3> e; for (int i = 0; i < nx; i++) e.push_back(V(-hx + 2 * hx * i / nx, 0, hz)); for (int j = nz; j > 0; j--) e.push_back(V(hx, 0, -hz + 2 * hz * j / nz)); for (int i = nx; i > 0; i--) e.push_back(V(-hx + 2 * hx * i / nx, 0, -hz)); for (int j = 0; j < nz; j++) e.push_back(V(-hx, 0, -hz + 2 * hz * j / nz)); e.push_back(e[0]);
        const size_t v1 = M.v.size(), i1 = M.ix.size(); const int R = 12, n = (int)e.size(); float l = 0;
        for (int k = 0; k < n; k++) { const vec3 q = e[k]; const float top = h(q.x, q.z), cx = fabsf(q.x) > hx - 0.01f ? (q.x > 0 ? 1.0f : -1.0f) : 0, cz = fabsf(q.z) > hz - 0.01f ? (q.z > 0 ? 1.0f : -1.0f) : 0; if (k) l += len(e[k] - e[k - 1]); const float turn = k == n - 1 ? 0 : l;
            for (int r = 0; r <= R; r++) { const float y = top * (1 - r / (float)R), out = r ? 0.115f * slNoise(turn * 2.1f + seed * 3.7f, y * 3.1f + seed) + 0.045f * slNoise(turn * 6.5f, y * 8.0f + 3) - 0.02f : 0.0f, c = cx && cz ? 0.45f : 1.0f; const vec3 p = V(q.x + cx * out * c, y, q.z + cz * out * c); M.put(p, V(cx, 0.2f, cz), col(p.x, y, p.z), 0.42f + 0.5f * smooth(0, 0.6f, y), 0.7f, 0, 1); } }
        for (int k = 0; k + 1 < n; k++) for (int r = 0; r < R; r++) { const u16 a = (u16)(v1 + k * (R + 1) + r), b = (u16)(a + R + 1); M.tri2(b, a, (u16)(b + 1), (u16)(a + 1)); }
        smoothOut(v1, i1);
    }
    // a leaf from its stalk over the middle to the tip, folded along the rib
    void leaf(vec3 a, vec3 b, vec3 c, float wide, u32 col, float gloss = 0.22f, float fold = 0.12f) {
        const int n = 6; const vec3 d = norm(c - a), s = norm(cross(d, V(0, 1, 0))); const size_t v0 = M.v.size(), i0 = M.ix.size();
        for (int i = 0; i <= n; i++) { const float t = i / (float)n, w = wide / 2 * powf(sinf(PI * powf(tmax(t, 0.02f), 0.80f) * 0.985f + 0.03f), 0.75f); const vec3 p = a * ((1 - t) * (1 - t)) + (b * 2 - (a + c) * 0.5f) * (2 * t * (1 - t)) + c * (t * t); for (int k = -1; k <= 1; k++) M.put(p + s * (w * k) + V(0, fold * w * abs(k), 0), V(0, 1, 0), { k ? col : slMix(col, 0xbef790, 0.28f), TX_SOFT, gloss * 0.5f }, 0.7f + 0.3f * t, 0.6f, 0, 1); }
        for (int i = 0; i < n; i++) for (int k = 0; k < 2; k++) { const u16 q = (u16)(v0 + i * 3 + k); M.tri2(q, (u16)(q + 1), (u16)(q + 3), (u16)(q + 4)); } smoothOut(v0, i0);
    }
    void blades(vec3 p, int n, float tall, float spread, u32 c0, u32 c1) { for (int i = 0; i < n; i++) { const float a = rr(0, 6.28f), h = tall * rr(0.65f, 1.0f), r = spread * rr(0.3f, 1.0f); const vec3 o = p + V(sinf(a), 0, cosf(a)) * (0.03f + 0.03f * rnd01()) - V(0, 0.02f, 0), t = p + V(sinf(a) * r, h, cosf(a) * r); leafThin(o, (o + t) * 0.5f + V(0, h * 0.12f, 0), t, 0.030f + 0.02f * rnd01(), slMix(c0, c1, rnd01())); } }
    void leafThin(vec3 a, vec3 b, vec3 c, float w, u32 col) { const vec3 s = V(w / 2, 0, 0); const u16 k = M.put(a - s, V(0, 0.5f, 1), { slMix(col, 0x188163, 0.4f), TX_SOFT, 0.1f }, 0.55f, 0.6f, 0, 1); M.put(a + s, V(0, 0.5f, 1), { slMix(col, 0x188163, 0.4f), TX_SOFT, 0.1f }, 0.55f, 0.6f, 0, 1); M.put(b - s, V(0, 0.6f, 1), { col, TX_SOFT, 0.1f }, 0.85f, 0.6f, 0, 1); M.put(b + s, V(0, 0.6f, 1), { col, TX_SOFT, 0.1f }, 0.85f, 0.6f, 0, 1); M.put(c, V(0, 0.8f, 1), { slMix(col, 0xeafcc2, 0.25f), TX_SOFT, 0.1f }, 1, 0.6f, 0, 1); M.tri2(k, (u16)(k + 1), (u16)(k + 2), (u16)(k + 3)); for (int j : { 2, 3, 4 }) M.ix.push_back((u16)(k + j)); }
    void fallen(vec3 p, float size, float yaw, u32 col) { const vec3 d = dirOf(yaw) * (size / 2), s = V(d.z, 0, -d.x) * 0.55f; const u16 k = M.put(p - d, V(0, 1, 0), { col, TX_SOFT, 0.1f }, 0.9f, 0.6f, 0, 1); M.put(p + s + V(0, size * 0.14f, 0), V(0, 1, 0), { slMix(col, 0xffcf70, 0.3f), TX_SOFT, 0.1f }, 0.9f, 0.6f, 0, 1); M.put(p - s + V(0, size * 0.14f, 0), V(0, 1, 0), { col, TX_SOFT, 0.1f }, 0.9f, 0.6f, 0, 1); M.put(p + d + V(0, size * 0.10f, 0), V(0, 1, 0), { col, TX_SOFT, 0.1f }, 0.9f, 0.6f, 0, 1); M.tri2(k, (u16)(k + 1), (u16)(k + 2), (u16)(k + 3)); }
    // a flat stone to sit on: p is the middle of its upper side
    void slab(vec3 p, float rx, float rz, float thick, u32 col, u32 top, int tex = TX_ROCK) {
        const int N = 13; const size_t v0 = M.v.size(), i0 = M.ix.size(); static const float K[4] = { 0.0f, 0.86f, 1.0f, 1.06f }; for (int j = 0; j < 4; j++) for (int i = 0; i < N; i++) { const float a = 2 * PI * i / N, r = K[j] * (0.86f + 0.28f * slNoise(i * 0.9f + seed * 5 + p.x * 9, 3.0f)); M.put(p + V(cosf(a) * rx * r, j < 2 ? 0 : j == 2 ? -0.035f : -thick, sinf(a) * rz * r), V(0, 1, 0), { j < 2 ? top : col, tex, 0.12f }, j == 3 ? 0.45f : 0.95f, 0.8f, 0, 1); }
        for (int j = 0; j < 3; j++) for (int i = 0; i < N; i++) { const int n = (i + 1) % N; M.tri2((u16)(v0 + j * N + n), (u16)(v0 + j * N + i), (u16)(v0 + (j + 1) * N + n), (u16)(v0 + (j + 1) * N + i)); } smoothOut(v0, i0);
    }
    void stone(vec3 p, float r, u32 c, u32 top = 0, float flat = 0.62f) { M.lumpOf(p + V(0, r * flat * 0.45f, 0), V(r, r * flat, r * rr(0.75f, 1.05f)), { c, TX_ROCK, 0.12f }, 0.20f, seed * 7 + dice, 0.85f, top); }
    // half a log, split side up at height y
    void halfLog(float x0, float x1, float z0, float z1, float y, float r, u32 bark, u32 wood) {
        const int N = 9, L = 6; const size_t v0 = M.v.size(), i0 = M.ix.size(); for (int i = 0; i <= L; i++) for (int k = 0; k <= N; k++) { const float t = i / (float)L, a = PI * k / N, q = r * (0.94f + 0.12f * slNoise(t * 5 + x0 * 3, k * 0.8f)); M.put(V(lerpf(x0, x1, t), y - sinf(a) * q, lerpf(z0, z1, t) + cosf(a) * q), V(0, -sinf(a), cosf(a)), { bark, TX_BARK, 0.05f }, 0.8f, t * 1.2f, k * 0.10f, 0); }
        for (int i = 0; i < L; i++) for (int k = 0; k < N; k++) { const u16 a = (u16)(v0 + i * (N + 1) + k), b = (u16)(a + N + 1); M.tri2(a, b, (u16)(a + 1), (u16)(b + 1)); } smoothOut(v0, i0);
        M.grain(V(x0, y, z0), V(x1, y, z1), V(0, 0, 1), 2 * r * 0.97f, { wood, TX_WOOD, 0.15f }, V(0, 1, 0), 0.98f, x0 * 0.37f + 3); for (int e = 0; e < 2; e++) { const float x = e ? x1 : x0, z = e ? z1 : z0; const vec3 n = V(e ? 1.0f : -1.0f, 0, 0); const u16 c = M.put(V(x, y - r * 0.4f, z), n, { slMix(wood, 0xffab7c, 0.5f), TX_SOFT, 0.05f }, 0.85f, 0.6f, 0, 1); for (int k = 0; k <= N; k++) { const float a = PI * k / N; M.put(V(x, y - sinf(a) * r, z + cosf(a) * r), n, { slMix(bark, wood, 0.35f), TX_SOFT, 0.05f }, 0.8f, 0.6f, 0, 1); } for (int k = 0; k <= N; k++) for (u16 j : { c, (u16)(c + 1 + k), (u16)(c + 1 + (k + 1) % (N + 1)) }) M.ix.push_back(j); }
    }
    void branch(const std::vector<vec3>& q, float r0, float r1, u32 bark, bool moss = false) { const auto p = SlHands::bent(q, 4); std::vector<float> r; for (size_t i = 0; i < p.size(); i++) r.push_back(lerpf(r0, r1, i / (float)(p.size() - 1))); M.ring(p, r, 8, { bark, TX_BARK, 0.05f }, 0.85f, true, 0.10f, seed + dice, 0x5ac949, moss ? 0.28f : 0.0f); if (moss) for (int k = 1; k <= 3; k++) { const size_t i = p.size() * k / 4; const float s = k & 1 ? 1.0f : -1.0f, l = r[i] * rr(2.2f, 3.4f); const vec3 a = p[i], b = a + V(s * l * 0.35f, l * 0.75f, l * 0.35f * s), e = b + V(s * l * 0.45f, l * 0.35f, 0); M.ring({ a, b, e }, { r[i] * 0.42f, r[i] * 0.30f, r[i] * 0.16f }, 7, { bark, TX_BARK, 0.05f }, 0.9f, true, 0.08f, seed + dice); } const vec3 d = norm(p.back() - p[p.size() - 2]); M.disc(p.back() + d * 0.001f, r1, d, { slMix(bark, 0xffd4a7, 0.55f), TX_SOFT, 0.05f }, 0.9f, 8); }
    void stumpAt(vec3 top, float r, float down) { M.ring({ top - V(0, down, 0), top - V(0, down * 0.5f, 0), top }, { r * 1.25f, r * 1.05f, r }, 14, { slBrown(0.22f), TX_BARK, 0.05f }, 0.85f, true, 0.06f, seed + dice); for (int k = 0; k < 4; k++) M.disc(top + V(0, 0.001f + 0.001f * k, 0), r * (1 - 0.23f * k), V(0, 1, 0), { slMix(slBrown(0.62f), 0xffd4a7, k & 1 ? 0.75f : 0.35f), TX_SOFT, 0.08f }, 0.95f, 16); }
    void bush(vec3 p, float r, u32 c, u32 light) { for (int k = 0; k < 5; k++) { const float a = k * 1.257f + seed; const float q = r * (k ? 0.62f : 0.80f); M.lumpOf(p + V(k ? cosf(a) * r * 0.55f : 0, q * (k ? 0.55f : 0.95f), k ? sinf(a) * r * 0.42f : 0), V(q, q * 0.85f, q * 0.85f), { slMix(c, light, 0.3f * rnd01()), TX_SOFT, 0.05f }, 0.24f, seed * 3 + k * 7, 0.9f, light); } }
    void ringOf(vec3 c, float R, float r, u32 col, int tex, float wob, float flat = 1) { std::vector<vec3> p; std::vector<float> q; const int n = 18; for (int i = 0; i <= n; i++) { const float a = 2 * PI * i / n; p.push_back(c + V(cosf(a) * R * (1 + wob * (slNoise((i % n) * 1.3f, c.x * 9 + R * 40) - 0.5f)), wob * 0.05f * sinf(a * 5 + R * 90), sinf(a) * R * flat)); q.push_back(r); } M.ring(p, q, 6, { col, tex, 0.05f }, 0.85f, tex == TX_BARK || tex == TX_WOOD, 0.1f, (int)(R * 100)); }

    void pad(vec3 p, float r, float yaw) {      // a lily pad with its notch, the rim turned up a little
        const int N = 18; const size_t v0 = M.v.size(); const u32 c = slMix(0x1cad6c, 0x5ac949, rnd01()); M.put(p, V(0, 1, 0), { slMix(c, 0xeafcc2, 0.25f), TX_SOFT, 0.35f }, 1, 0.6f, 0, 1); for (int j = 1; j <= 3; j++) for (int i = 0; i <= N; i++) { const float a = yaw + 0.22f + (2 * PI - 0.44f) * i / N, q = r * (j == 1 ? 0.55f : j == 2 ? 0.94f : 1.0f) * (1 + 0.03f * sinf(a * 5)); M.put(p + V(cosf(a) * q, j == 3 ? 0.014f : 0.002f, sinf(a) * q), j == 3 ? V(-cosf(a), 0.8f, -sinf(a)) : V(0, 1, 0), { j == 3 ? slMix(c, 0xbef790, 0.5f) : i & 1 ? c : slMix(c, 0xbef790, 0.20f), TX_SOFT, 0.35f }, 1, 0.6f, 0, 1); }
        for (int i = 0; i < N; i++) for (int k : { 0, 1 + i, 2 + i }) M.ix.push_back((u16)(v0 + k)); for (int j = 0; j < 2; j++) for (int i = 0; i < N; i++) { const u16 a = (u16)(v0 + 1 + j * (N + 1) + i); M.tri2(a, (u16)(a + 1), (u16)(a + N + 1), (u16)(a + N + 2)); }
    }
    void hexaFlag(vec3 top, float wide, float high, u32 col) { const vec3 n = V(0, 0.2f, 1); const u16 a = M.put(top, n, { col, 15, 0.05f }, 1, 0.6f, 0, 1); M.put(top - V(0, high, 0), n, { col, 15, 0.05f }, 0.9f, 0.6f, 0, 1); M.put(top + V(-wide, -high * 0.5f, 0.02f), n, { slMix(col, 0xffffff, 0.15f), 15, 0.05f }, 1, 0.6f, 0, 1); for (int k : { 0, 1, 2 }) M.ix.push_back((u16)(a + k)); }

    // ------------------------------------------------------------------ what the ground lies in
    // a trough of its own kind for every wing. front, back: how high its rim is there
    void trough(int wing, float front, float back) {
        const float X = 2.70f, Z = 0.75f, T = 0.07f; auto rim = [&](float z) { return lerpf(front, back, (Z - z) / (2 * Z)); };
        auto side = [&](float x0, float x1, float z0, float z1, float y0, const SlPaint& q) { const vec3 b[4] = { V(x0, y0, z1), V(x1, y0, z1), V(x1, y0, z0), V(x0, y0, z0) }, t[4] = { V(x0, rim(z1), z1), V(x1, rim(z1), z1), V(x1, rim(z0), z0), V(x0, rim(z0), z0) }; hexa(b, t, q, 0.72f); };
        if (wing == W_ANIMALS) {      // round logs, one on top of the other, crossed at the corners
            const u32 bark = slBrown(0.26f); box(V(-X + 0.10f, 0, -Z + 0.10f), V(X - 0.10f, 0.40f, Z - 0.10f), { slBrown(0.10f), TX_WOOD, 0 }, 0.5f); for (int s = -1; s <= 1; s += 2) { const float x0 = s > 0 ? X - 0.13f : -X + 0.10f, x1 = x0 + 0.03f, z0 = -Z + 0.10f, z1 = Z - 0.10f, less = 0.05f; const vec3 b[4] = { V(x0, 0, z1), V(x1, 0, z1), V(x1, 0, z0), V(x0, 0, z0) }, t[4] = { V(x0, rim(z1) - less, z1), V(x1, rim(z1) - less, z1), V(x1, rim(z0) - less, z0), V(x0, rim(z0) - less, z0) }; hexa(b, t, { slBrown(0.10f), TX_WOOD, 0 }, 0.5f); } /* only behind the gaps of the ends: the ground has to stay in sight */ const int n = (int)(back / 0.20f + 0.5f); for (int s = -1; s <= 1; s += 2) { const float top = s > 0 ? front : back; const int m = s > 0 ? tmax(2, (int)(front / 0.20f + 0.5f)) : n; const float r = top / m / 2; for (int k = 0; k < m; k++) { const vec3 a = V(-X + 0.02f + 0.03f * rnd01(), r + 2 * r * k, s * (Z - r)), b = V(X - 0.02f - 0.03f * rnd01(), a.y, a.z); M.ring({ a, a + (b - a) * 0.33f, a + (b - a) * 0.66f, b }, { r * 1.04f, r, r * 1.02f, r * 1.04f }, 10, { slMix(bark, slBrown(0.42f), rnd01() * 0.6f), TX_BARK, 0.05f }, 0.85f, true, 0.05f, seed + k * 5); for (int e = 0; e < 2; e++) { M.disc((e ? b : a) + V(e ? 0.002f : -0.002f, 0, 0), r, V(e ? 1.0f : -1.0f, 0, 0), { slMix(slBrown(0.6f), 0xffd4a7, 0.5f), TX_SOFT, 0.05f }, 0.9f, 12); M.disc((e ? b : a) + V(e ? 0.004f : -0.004f, 0, 0), r * 0.5f, V(e ? 1.0f : -1.0f, 0, 0), { slBrown(0.62f), TX_SOFT, 0.05f }, 0.9f, 10); } } }
            for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 3; k++) { const float r = 0.085f, y0 = r + 0.19f * k, lift = k == 2 ? 1.0f : k * 0.45f; const vec3 a = V(s * (X - r), lerpf(y0, front - r * 0.6f, lift), Z - 0.16f), b = V(s * (X - r), lerpf(y0, back - r * 0.6f, lift), -Z + 0.16f); M.ring({ a, (a + b) * 0.5f, b }, { r, r, r }, 10, { bark, TX_BARK, 0.05f }, 0.8f, true, 0.05f, k); }
            return;
        }
        const bool plants = wing == W_PLANTS, sea = wing == W_SEA; const u32 base = sea ? 0x264c73 : plants ? 0xffe3e2 : slBrown(0.16f), alt = sea ? 0x303c6c : plants ? 0xeafcc2 : slBrown(0.34f), edge = sea ? 0xe1e0ff : plants ? slBrown(0.50f) : 0xffad5b;
        side(-X + 0.02f, -X + 0.02f + T, -Z + 0.02f, Z - 0.02f, 0.05f, { base, TX_WOOD, 0.12f }); side(X - 0.02f - T, X - 0.02f, -Z + 0.02f, Z - 0.02f, 0.05f, { base, TX_WOOD, 0.12f }); side(-X + 0.05f, X - 0.05f, -Z + 0.02f, -Z + 0.02f + T, 0.05f, { base, TX_WOOD, 0.12f }); box(V(-X + 0.06f, 0, -Z + 0.06f), V(X - 0.06f, 0.09f, Z - 0.06f), { 0x3c2339, TX_WOOD, 0 }, 0.45f);
        const int rows = 3, cols = plants ? 14 : 5; if (plants) for (int k = 0; k < cols; k++) { const float w = 2 * (X - 0.10f) / cols, x = -X + 0.10f + w * k; box(V(x + 0.012f, 0.06f, Z - 0.02f - T), V(x + w - 0.012f, front - 0.02f, Z - 0.02f), { k & 1 ? base : slMix(base, alt, 0.5f), TX_WOOD, 0.12f }); }
        else for (int r = 0; r < rows; r++) for (int k = 0; k < cols; k++) { const float w = 2 * (X - 0.10f) / cols, h = (front - 0.08f) / rows, x = -X + 0.10f + w * k + (r & 1 ? w * 0.0f : 0), y = 0.06f + h * r; box(V(x + 0.008f, y + 0.008f, Z - 0.02f - T), V(x + w - 0.008f, y + h - 0.008f, Z - 0.02f), { slMix(base, alt, (r + k) & 1 ? 0.85f : 0.15f), TX_WOOD, 0.14f }); }
        for (int s = -1; s <= 1; s += 2) { box(V(s * (X - 0.06f) - 0.06f, 0, Z - 0.12f), V(s * (X - 0.06f) + 0.06f, front + 0.02f, Z), { edge, TX_WOOD, 0.2f }); box(V(s * (X - 0.06f) - 0.06f, 0, -Z), V(s * (X - 0.06f) + 0.06f, back + 0.02f, -Z + 0.12f), { edge, TX_WOOD, 0.2f }); }
        box(V(-X, front - 0.02f, Z - 0.11f), V(X, front + 0.025f, Z), { edge, TX_WOOD, 0.25f }, 0.95f); box(V(-X, back - 0.02f, -Z), V(X, back + 0.025f, -Z + 0.10f), { edge, TX_WOOD, 0.25f }, 0.95f);
        for (int s = -1; s <= 1; s += 2) { const float x0 = s > 0 ? X - 0.10f : -X, x1 = x0 + 0.10f; const vec3 b[4] = { V(x0, front - 0.02f, Z), V(x1, front - 0.02f, Z), V(x1, back - 0.02f, -Z), V(x0, back - 0.02f, -Z) }, t[4] = { b[0] + V(0, 0.045f, 0), b[1] + V(0, 0.045f, 0), b[2] + V(0, 0.045f, 0), b[3] + V(0, 0.045f, 0) }; hexa(b, t, { edge, TX_WOOD, 0.25f }, 0.95f); }
    }
    // the cabinet, the frame and the painted back of a tank. The glass and the water are the veil
    void tank(u32 deep, u32 light) {
        const float X = 2.70f, Z = 0.75f, B = 0.50f, T = TANK_TOP; const SlPaint dark = { 0x264c73, TX_WOOD, 0.15f }, panel = { 0x303c6c, TX_WOOD, 0.15f }, frame = { 0xe1e0ff, TX_SOFT, 0.45f }, gold = { 0xffcf70, TX_SOFT, 0.65f };
        box(V(-X + 0.05f, 0, -Z + 0.05f), V(X - 0.05f, 0.08f, Z - 0.05f), { 0x151b33, TX_SOFT, 0 }, 0.4f); box(V(-X + 0.02f, 0.08f, -Z + 0.02f), V(X - 0.02f, B - 0.05f, Z - 0.03f), dark); for (int k = 0; k < 5; k++) { const float w = 2 * (X - 0.10f) / 5, x = -X + 0.10f + w * k; box(V(x + 0.05f, 0.13f, Z - 0.04f), V(x + w - 0.05f, B - 0.10f, Z - 0.015f), panel); box(V(x + w / 2 - 0.09f, 0.29f, Z - 0.016f), V(x + w / 2 + 0.09f, 0.32f, Z - 0.002f), gold, 0.95f); }
        box(V(-X, B - 0.05f, -Z), V(X, B, Z), frame, 0.9f); const float e = 0.045f; for (int s = -1; s <= 1; s += 2) { for (int q = -1; q <= 1; q += 2) box(V(s * (X - e / 2) - e / 2, B, q * (Z - e / 2) - e / 2), V(s * (X - e / 2) + e / 2, T, q * (Z - e / 2) + e / 2), frame, 0.95f); box(V(s * (X - e / 2) - e / 2, T - 0.05f, -Z), V(s * (X - e / 2) + e / 2, T, Z), frame, 0.95f); box(V(-X, T - 0.05f, s * (Z - e / 2) - e / 2), V(X, T, s * (Z - e / 2) + e / 2), frame, 0.95f); }
        const int N = 8, C = 12; for (int j = 0; j < N; j++) for (int i = 0; i < C; i++) { vec3 p[4]; u32 c[4]; for (int k = 0; k < 4; k++) { const float u = (i + (k & 1)) / (float)C, v = (j + (k >> 1)) / (float)N; p[k] = V(-X + e + 2 * (X - e) * u, lerpf(B, T - 0.05f, v), -Z + 0.05f); c[k] = slMix(slMix(deep, light, powf(v, 1.3f)), light, 0.35f * v * slNoise(u * 9 + seed, v * 0.6f)); } const u16 a = M.put(p[2], V(0, 0, 1), { c[2], TX_SOFT, 0 }, 1, 0.4f, 0, 1); M.put(p[3], V(0, 0, 1), { c[3], TX_SOFT, 0 }, 1, 0.4f, 0, 1); M.put(p[0], V(0, 0, 1), { c[0], TX_SOFT, 0 }, 1, 0.4f, 0, 1); M.put(p[1], V(0, 0, 1), { c[1], TX_SOFT, 0 }, 1, 0.4f, 0, 1); M.tri2(a, (u16)(a + 1), (u16)(a + 2), (u16)(a + 3)); }
    }
    // a b above c d. u goes along in meters, v down
    void sheet(vec3 a, vec3 b, vec3 c, vec3 d, int kind, u32 col, float much) { const vec3 n = cross(b - a, c - a); const float w = kind == VE_SHAFT ? 1.0f : len(b - a), h = len(c - a); const SlPaint q = { col, kind, much }; const u16 i = M.put(a, n, q, 1, 0, 0, 0); M.put(b, n, q, 1, w, 0, 0); M.put(c, n, q, 0, 0, h, 0); M.put(d, n, q, 0, w, h, 0); M.tri2(i, (u16)(i + 1), (u16)(i + 2), (u16)(i + 3)); }
    void pool(float y, float hx, float z0, float z1, u32 col, float much) { sheet(V(-hx, y, z0), V(hx, y, z0), V(-hx, y, z1), V(hx, y, z1), VE_POOL, col, much); }
    void panes(u32 col, float much) {
        const float X = 2.68f, Z = 0.735f, B = 0.50f, T = TANK_SEA; pool(T, X - 0.03f, -Z + 0.03f, Z - 0.02f, slMix(col, 0xffffff, 0.45f), 0.30f); for (int k = 0; k < 3; k++) { const float x = -1.7f + 1.6f * k + 0.5f * rnd01(); sheet(V(x, T, -0.30f), V(x + 0.7f, T, -0.24f), V(x - 0.5f, B + 0.12f, -0.30f), V(x + 0.35f, B + 0.12f, -0.24f), VE_SHAFT, 0xeafcc2, 0.42f); }
        for (int s = -1; s <= 1; s += 2) sheet(V(s * X, T, -Z), V(s * X, T, Z), V(s * X, B, -Z), V(s * X, B, Z), VE_PANE, col, much); sheet(V(-X, T, Z), V(X, T, Z), V(-X, B, Z), V(X, B, Z), VE_PANE, col, much);
    }
};
