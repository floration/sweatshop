// caves.h - what's dug out under the ground: hollows, and the tunnels full of acid between them and the puddles. Included inside struct World.
// Everything is a distance (cave(p) below 0: there's no rock there). Feet, bullets and the picture all ask the same function.
struct Bore { vec3 a, b; float r, top; };                  // a round tunnel from a to b. top: cut off flat at that height (0: it isn't)
struct Hall { vec3 c; float r, floor, level; bool open; }; // a hollow: a ball with a flat floor. level: how high the acid stands in it. open: it breaks through the ground, straight up
struct Mouth { float x, z, r, y; };                        // where the ground has a hole in it: everything of it above y
struct CaveV { float p[3]; int8_t n[4]; u8 c[4]; };        // the same as Vtx
struct CaveBit { vec3 at; u32 first, count; float r = 0; };   // a piece of the walls, around a point. r: how far that reaches (only in a city: 0 is always drawn)
std::vector<Bore> bores; std::vector<Hall> halls; std::vector<Mouth> mouths; std::vector<CaveV> caveV; std::vector<CaveBit> caveBits;
bool hasCaves() const { return !bores.empty() || !halls.empty(); }
static float boreD(const Bore& q, vec3 p) { const vec3 ab = delta(q.b, q.a), ap = delta(p, q.a); const float dd = dot(ab, ab), t = dd > 1e-6f ? clampf(dot(ap, ab) / dd, 0, 1) : 0; const float d = len(ap - ab * t) - q.r; return q.top != 0 ? tmax(d, p.y - q.top) : d; }
static float hallD(const Hall& q, vec3 p) { vec3 d = delta(p, q.c); if (q.open && d.y > 0) d.y = 0; return tmax(len(d) - q.r, q.floor - p.y); }
float cave(vec3 p) const { float d = 1e9f; for (auto& q : halls) d = tmin(d, hallD(q, p)); for (auto& q : bores) d = tmin(d, boreD(q, p)); return d; }
float space(vec3 p) const { return tmax(p.y - height(p.x, p.z), -cave(p)); }   // how much room there is around p. Below 0: it's inside the ground
bool rock(vec3 p) const { return p.y < height(p.x, p.z) && (!hasCaves() || cave(p) > 0); }
bool nearCave(vec3 p) const { return hasCaves() && p.y < height(p.x, p.z) + 2.5f && cave(p) < 1.3f; }
bool under(vec3 p) const { return hasCaves() && p.y < height(p.x, p.z) - .1f && cave(p) < .4f; }   // is that down there
const Hall* hallAt(vec3 p) const { for (auto& q : halls) { const vec3 d = delta(p, q.c); if (hallD(q, p) < .1f || (d.x * d.x + d.z * d.z < q.r * q.r && p.y > q.floor - 2.6f && p.y < q.floor + .1f)) return &q; } return 0; }
float acidTop(vec3 p) const {   // how high the acid stands over p. Below -1e8: there's none
    const int i = poolAt(p); if (i >= 0) return pools[i].pos.y; if (!hasCaves() || p.y > height(p.x, p.z) || cave(p) > .5f) return -1e9f; if (const Hall* q = hallAt(p)) return p.y < q->level ? q->level : -1e9f; return p.y + 6; }
float ground(vec3 p) const {   // the ground under p, or the floor of the cave p is in
    const float h = height(p.x, p.z); if (!hasCaves()) return h; if (p.y >= h) { p.y = h - .02f; if (cave(p) > -.02f) return h; } else { const float d = cave(p); if (d > 0) return p.y > h - 1 || d > 1.5f ? h : p.y - .5f; }   /* in the rock: up onto the ground, unless there's a cave right there */
    const float top = p.y; for (int i = 0; i < 300 && p.y > top - 120; i++) { const float d = cave(p); if (d > -.01f) break; p.y -= tmax(.02f, -d); } return p.y; }
void squeeze(vec3& p, vec3& vel, bool swim, float tall) const {   // keeps a body (feet at p) out of the rock: it slides along it
    for (int it = 0; it < 5; it++) { bool hit = false; for (int k = swim ? 0 : 1; k < 3; k++) {
        const float at = k == 0 ? .30f : k == 1 ? tmin(.75f, tall) : tall, r = k == 1 ? .34f : .29f;   /* tall: where the head is */ const vec3 q = p + V(0, at, 0); const float d = space(q); if (d >= r) continue; const float e = .06f; const vec3 g = V(space(q + V(e, 0, 0)) - space(q - V(e, 0, 0)), space(q + V(0, e, 0)) - space(q - V(0, e, 0)), space(q + V(0, 0, e)) - space(q - V(0, 0, e))); if (dot(g, g) < 1e-8f) continue; const vec3 n = norm(g); p = p + n * tmin(.4f, r - d + .002f); const float in_ = dot(vel, n); if (in_ < 0) vel = vel - n * in_; hit = true; }
        if (!hit) break; } }
// the walls, as a net of squares half a meter wide: a corner in every cell the surface goes through, pulled onto it
void makeWalls() {
    caveV.clear(); caveBits.clear(); if (!hasCaves()) return; const float S = .5f; const int N = (int)(WORLD / S + .5f), nb = (int)bores.size(), all = nb + (int)halls.size(); std::unordered_set<unsigned long long> done;
    auto mid = [&](int i, float& r) { if (i < nb) { const vec3 h_ = delta(bores[i].b, bores[i].a) * .5f; r = len(h_) + bores[i].r; return bores[i].a + h_; } r = halls[i - nb].r * (halls[i - nb].open ? 4.0f : 1.0f); return halls[i - nb].c; };
    for (int i = 0; i < all; i++) {
        vec3 lo, hi, org; if (i < nb) { const Bore& q = bores[i]; const vec3 e = q.a + delta(q.b, q.a); org = q.a; lo = V(tmin(q.a.x, e.x), tmin(q.a.y, e.y), tmin(q.a.z, e.z)) - V(q.r, q.r, q.r); hi = V(tmax(q.a.x, e.x), tmax(q.a.y, e.y), tmax(q.a.z, e.z)) + V(q.r, q.r, q.r); } else { const Hall& q = halls[i - nb]; org = q.c; lo = q.c - V(q.r, q.r, q.r); hi = q.c + V(q.r, q.r, q.r); if (q.open) hi.y = tmax(hi.y, height(q.c.x, q.c.z) + 3); }
        const int x0 = (int)floorf(lo.x / S) - 2, y0 = (int)floorf(lo.y / S) - 2, z0 = (int)floorf(lo.z / S) - 2, nx = (int)ceilf(hi.x / S) + 3 - x0, ny_ = (int)ceilf(hi.y / S) + 3 - y0, nz = (int)ceilf(hi.z / S) + 3 - z0; std::vector<int> near_; const vec3 cen = (lo + hi) * .5f; const float reach = len(hi - lo) * .5f + 2; for (int k = 0; k < all; k++) { float r; const vec3 m = mid(k, r); if (len(delta(m, cen)) < r + reach) near_.push_back(k); }
        auto D = [&](vec3 p) { float d = 1e9f; for (int k : near_) d = tmin(d, k < nb ? boreD(bores[k], p) : hallD(halls[k - nb], p)); return d; }; std::vector<float> v((size_t)nx * ny_ * nz); auto at = [&](int x, int y, int z) -> float& { return v[((size_t)z * ny_ + y) * nx + x]; }; auto pt = [&](int x, int y, int z) { return V((x0 + x) * S, (y0 + y) * S, (z0 + z) * S); };
        for (int z = 0; z < nz; z++) for (int y = 0; y < ny_; y++) for (int x = 0; x < nx; x++) at(x, y, z) = D(pt(x, y, z)); CaveBit bit = { org, (u32)caveV.size(), 0 };
        auto corner = [&](int x, int y, int z, bool& air) {   // of the net, in the cell that starts at x y z
            vec3 s = V(0, 0, 0); int n = 0; for (int e = 0; e < 12; e++) { const int ax = e >> 2, u = e & 1, w = e >> 1 & 1; int a[3], b[3]; a[ax] = 0; b[ax] = 1; a[(ax + 1) % 3] = b[(ax + 1) % 3] = u; a[(ax + 2) % 3] = b[(ax + 2) % 3] = w; const float f0 = at(x + a[0], y + a[1], z + a[2]), f1 = at(x + b[0], y + b[1], z + b[2]); if ((f0 < 0) == (f1 < 0)) continue; const float t = f0 / (f0 - f1); s = s + pt(x, y, z) + V(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t) * S; n++; }
            vec3 p = n ? s * (1.0f / n) : pt(x, y, z); const float h_ = height(p.x, p.z), e = .05f; const vec3 g = V(D(p - V(e, 0, 0)) - D(p + V(e, 0, 0)), D(p - V(0, e, 0)) - D(p + V(0, e, 0)), D(p - V(0, 0, e)) - D(p + V(0, 0, e))), nn = dot(g, g) > 1e-9f ? norm(g) : V(0, 1, 0); air = p.y > h_; if (air) p.y = h_; CaveV o = {}; const vec3 l = p - org; o.p[0] = l.x; o.p[1] = l.y; o.p[2] = l.z; o.n[0] = (int8_t)(nn.x * 126); o.n[1] = (int8_t)(nn.y * 126); o.n[2] = (int8_t)(nn.z * 126); o.c[0] = o.c[1] = o.c[2] = 255; o.c[3] = (u8)(200 * expf(-tmax(0.0f, h_ - p.y) / 5)); return o; };   // c[3]: how much of the day gets down there
        for (int z = 1; z < nz - 1; z++) for (int y = 1; y < ny_ - 1; y++) for (int x = 1; x < nx - 1; x++) for (int ax = 0; ax < 3; ax++) {
            const bool a = at(x, y, z) < 0, b = at(x + (ax == 0), y + (ax == 1), z + (ax == 2)) < 0; if (a == b) continue; const int wx = ((x0 + x) % N + N) % N, wz = ((z0 + z) % N + N) % N; if (!done.insert((((unsigned long long)wx * N + wz) * 4096 + (unsigned)(y0 + y + 2048)) * 3 + ax).second) continue;
            const int u = (ax + 1) % 3, w = (ax + 2) % 3; CaveV q[4]; bool air[4]; for (int k = 0; k < 4; k++) { int c[3] = { x, y, z }; c[u] -= k == 0 || k == 3; c[w] -= k < 2; q[k] = corner(c[0], c[1], c[2], air[k]); } if (air[0] && air[1] && air[2] && air[3]) continue; for (int k : { 0,1,2,0,2,3 }) caveV.push_back(q[k]); }
        bit.count = (u32)caveV.size() - bit.first; if (bit.count) caveBits.push_back(bit); } }
