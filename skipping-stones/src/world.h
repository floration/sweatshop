// world.h - the lake's bed, the beach, the forest and the mountains, and every stone on the ground.
#pragma once
#include "render.h"
#include "stone.h"
#include "garden.h"

struct Mesh { int at = 0, n = 0; vec3 lo = V(0, 0, 0), hi = V(0, 0, 0); };
struct Loose { int shape; vec3 p; quat q; bool wet; };   // a stone that can be picked up
struct Put { vec3 p; mat3 R; float s; int var; float x[4]; };
struct Band { Mesh m; float d0, d1; int flags; };
enum { F_CARD = 1, F_SHADE = 2, F_FAR = 4, F_MIRROR = 8 };
struct Batch { Cmd c; vec3 mid; float r, d0, d1; int flags; };
struct LandBit { Span s; vec3 mid; float r; };
static const float LOOK = 60;

static void putNormal(Vert& v, vec3 n) { v.n[0] = (int16_t)(clampf(n.x, -1, 1) * 32767); v.n[1] = (int16_t)(clampf(n.y, -1, 1) * 32767); v.n[2] = (int16_t)(clampf(n.z, -1, 1) * 32767); v.n[3] = 0; }
static Vert mk(vec3 p, vec3 n, int mat, int var, float sway, u32 c, float u = 0, float v = 0) { Vert q; q.x = p.x; q.y = p.y; q.z = p.z; putNormal(q, n); q.d[0] = (u8)mat; q.d[1] = (u8)var; q.d[2] = (u8)(clampf(sway, 0, 1) * 255); q.d[3] = 0; q.c = c; q.u = u; q.v = v; return q; }
static Mesh addMesh(const std::vector<Vert>& v) { Mesh m; m.at = R.upload(v); m.n = (int)v.size(); m.lo = V(1e9f, 1e9f, 1e9f); m.hi = -m.lo; for (const Vert& q : v) { m.lo = vmin(m.lo, V(q.x, q.y, q.z)); m.hi = vmax(m.hi, V(q.x, q.y, q.z)); } return m; }
static std::vector<Vert> stoneVerts(const Shape& s, int mat) {
    std::vector<vec3> n(s.v.size(), V(0, 0, 0)); for (size_t i = 0; i < s.t.size(); i += 3) { vec3 a = s.v[s.t[i]], b = s.v[s.t[i + 1]], c = s.v[s.t[i + 2]], k = cross(b - a, c - a); for (int j = 0; j < 3; j++) n[s.t[i + j]] += k; }
    std::vector<Vert> o; o.reserve(s.t.size()); for (int i : s.t) o.push_back(mk(s.v[i], norm(n[i]), mat, s.seed & 255, 0, 0xffffffffu)); return o;
}
static void rockLook(int rock, float* x, float shade = 1) {
    const Rock& r = ROCK[rock]; auto up = [&](vec3 c) { return rgb((.17f + c.x * .86f) * shade, (.17f + c.y * .86f) * shade, (.17f + c.z * .86f) * shade, .5f); }; x[0] = bitsF(up(r.col)); x[1] = bitsF(up(r.col2)); x[2] = bitsF(rgb(r.bands, r.specks, r.gloss, .5f)); x[3] = 0; }

struct World {
    std::vector<float> ax, az, H; int nx = 0, nz = 0; std::vector<LandBit> bits; std::vector<Batch> batch; std::vector<Shape> shape; std::vector<Mesh> far_, close_; std::vector<Loose> loose; Mesh handSlot[10]; int handAt = 0;
    static constexpr float TX0 = -64, TZ0 = -40, TC = .125f; static const int TNX = 1024, TNZ = 640; std::vector<float> top; std::vector<vec3> trunk;   // how high the boulders reach; the trees near the beach, y is how thick

    static float hills(float x, float z, u32 s, int o) { return gardenHills(x, z, s, o); }
    static float shore(float x, float z) {   // meters from the water's edge, minus is out in the lake
        float ex = (x - 20) / 210, ez = (z + 66) / 66, k0 = sqrtf(ex * ex + ez * ez), k1 = sqrtf(ex * ex / (210 * 210.f) + ez * ez / (66 * 66.f)); float sd = k1 < 1e-6f ? -66 : k0 * (k0 - 1) / k1, away = tmax(smooth(42, 100, fabsf(x - 8)), smooth(-30, -80, z)); return sd + (hills(x / 46, z / 46, 11, 3) - .5f) * 26 * away + (hills(x / 9, z / 9, 12, 2) - .5f) * 1.8f;
    }
    static float beachWide(float x, float z) { return lerpf(3.5f, 21, (1 - smooth(36, 74, fabsf(x - 4))) * smooth(-34, -10, z)); }
    static float raise(float x, float z) {
        float sd = shore(x, z), h; if (sd < 0) { float d = -sd; h = -(d * .10f + 6.5f * smooth(4, 52, d)); return h + (hills(x / 1.7f, z / 1.7f, 13, 2) - .5f) * .07f * smooth(0, 1.5f, d); }
        float bw = beachWide(x, z), s = tmax(0.f, sd - bw); h = .085f * tmin(sd, bw) + .13f * smooth(2.2f, 3.6f, sd) * smooth(9, 5, sd) + (hills(x / 3.1f, z / 3.1f, 14, 2) - .5f) * .14f * smooth(.6f, 4, sd); h += s * .13f * smooth(0, 14, s) + (hills(x / 36, z / 36, 15, 3) - .5f) * 6 * smooth(0, 34, s);
        float m = clampf((sd - 45) / 650, 0, 1); if (m > 0) h += powf(m, 1.25f) * (80 + 430 * gardenRidges(x / 520, z / 520, 5, 6)) * (.55f + .8f * hills(x / 640, z / 640, 16, 2)); return h;
    }
    static void axis(std::vector<float>& a, float lo, float hi, float edge) {
        std::vector<float> l, r; const float F = .28f; float p = lo, s = F; while (p > -edge) { s = tmin(s * 1.028f, 15.f); p -= s; l.push_back(p); } a.assign(l.rbegin(), l.rend()); int n = (int)((hi - lo) / F); for (int i = 0; i <= n; i++) a.push_back(lo + (hi - lo) * i / n); p = hi; s = F; while (p < edge) { s = tmin(s * 1.028f, 15.f); p += s; a.push_back(p); }
    }
    static int find(const std::vector<float>& a, float x) { int i = (int)(std::upper_bound(a.begin(), a.end(), x) - a.begin()) - 1; return clampi(i, 0, (int)a.size() - 2); }
    float land(float x, float z) const { int i = find(ax, x), j = find(az, z); float a = clampf((x - ax[i]) / (ax[i + 1] - ax[i]), 0, 1), b = clampf((z - az[j]) / (az[j + 1] - az[j]), 0, 1); float h00 = H[j * nx + i], h10 = H[j * nx + i + 1], h01 = H[(j + 1) * nx + i], h11 = H[(j + 1) * nx + i + 1]; return a > b ? h00 + (h10 - h00) * a + (h11 - h10) * b : h00 + (h01 - h00) * b + (h11 - h01) * a; }
    float solid(float x, float z) const {   // land or boulder, whichever is higher
        float g = land(x, z), a = (x - TX0) / TC, b = (z - TZ0) / TC; if (a < 0 || b < 0 || a >= TNX - 1 || b >= TNZ - 1) return g; int i = (int)a, j = (int)b; a -= i; b -= j; float q[4] = { top[j * TNX + i], top[j * TNX + i + 1], top[(j + 1) * TNX + i], top[(j + 1) * TNX + i + 1] }; if (q[0] < -90 && q[1] < -90 && q[2] < -90 && q[3] < -90) return g; for (float& v : q) if (v < g) v = g; return lerpf(lerpf(q[0], q[1], a), lerpf(q[2], q[3], a), b);
    }
    vec3 slope(float x, float z) const { float e = .3f; return norm(V(land(x - e, z) - land(x + e, z), 2 * e, land(x, z - e) - land(x, z + e))); }

    void makeLand() {
        axis(ax, -46, 54, 1100); axis(az, -14, 30, 1100); nx = (int)ax.size(); nz = (int)az.size(); H.resize((size_t)nx * nz); g_pool.parallelFor(nz, [&](int j, int) { for (int i = 0; i < nx; i++) H[(size_t)j * nx + i] = raise(ax[i], az[j]); });
        std::vector<Vert> v((size_t)nx * nz); g_pool.parallelFor(nz, [&](int j, int) { for (int i = 0; i < nx; i++) { int a = tmax(0, i - 1), b = tmin(nx - 1, i + 1), c = tmax(0, j - 1), d = tmin(nz - 1, j + 1); float x = ax[i], z = az[j]; vec3 n = norm(V(-(H[j * nx + b] - H[j * nx + a]) / (ax[b] - ax[a]), 1, -(H[d * nx + i] - H[c * nx + i]) / (az[d] - az[c]))); float sd = shore(x, z), bw = beachWide(x, z), e = sd + (hills(x / 4, z / 4, 17, 2) - .5f) * 5, wood = smooth(bw - 1.5f, bw + 2.5f, e); v[(size_t)j * nx + i] = mk(V(x, H[(size_t)j * nx + i], z), n, M_GROUND, 0, 0, rgb(1 - wood, wood, 0, 1 - .30f * smooth(bw + 1, bw + 9, sd))); } });
        const int C = 40; std::vector<u32> id; for (int cz = 0; cz < nz - 1; cz += C) for (int cx = 0; cx < nx - 1; cx += C) { LandBit b; b.s.at = (u32)id.size(); vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo; for (int j = cz; j < tmin(cz + C, nz - 1); j++) for (int i = cx; i < tmin(cx + C, nx - 1); i++) { u32 a = j * nx + i, q[6] = { a, a + 1, a + nx + 1, a, a + nx + 1, a + nx }; id.insert(id.end(), q, q + 6); for (u32 k : q) { vec3 p = V(v[k].x, v[k].y, v[k].z); lo = vmin(lo, p); hi = vmax(hi, p); } } b.s.n = (u32)id.size() - b.s.at; b.mid = (lo + hi) * .5f; b.r = len(hi - lo) * .5f; bits.push_back(b); }
        R.setLand(v, id); LOG("land %d x %d, %d triangles", nx, nz, (int)id.size() / 3);
    }

    // ---- a spruce: trunk, whorls of drooping branches, each a card of needles
    static void branch(std::vector<Vert>& o, vec3 root, float yaw, float L, float wide, float lift, float droop, int seg, float H_, u32 tint_, float roll) {
        vec3 d = V(cosf(yaw), 0, sinf(yaw)), side = V(-d.z, 0, d.x); vec3 p[4], s[4]; float ao[4]; for (int i = 0; i <= seg; i++) { float t = i / (float)seg; p[i] = root + d * (L * t) + V(0, 1, 0) * (L * (lift * t - droop * t * t)); s[i] = (side * cosf(roll) + V(0, 1, 0) * sinf(roll)) * (wide * .5f); ao[i] = lerpf(.30f, 1, powf(t, .7f)); }
        for (int i = 0; i < seg; i++) { float t0 = i / (float)seg, t1 = (i + 1) / (float)seg; vec3 q[4] = { p[i] - s[i], p[i + 1] - s[i + 1], p[i + 1] + s[i + 1], p[i] + s[i] }; float u[4] = { t0, t1, t1, t0 }, w[4] = { 0, 0, 1, 1 }, a[4] = { ao[i], ao[i + 1], ao[i + 1], ao[i] }; static const int K[6] = { 0, 1, 2, 0, 2, 3 };
            for (int k : K) { vec3 out = norm(d * (.35f + u[k] * .5f) + V(0, .75f, 0) + side * ((w[k] - .5f) * .7f)); float h = clampf(q[k].y / H_, 0, 1); o.push_back(mk(q[k], out, M_NEEDLE, 0, h * .55f + u[k] * .10f, (tint_ & 0xffffff) | (u32)(a[k] * 255) << 24, u[k], w[k])); } }
    }
    static std::vector<Vert> spruce(u32 seed, float H_, int lod) {
        std::vector<Vert> o; u32 r = seed * 7919 + 1; auto f = [&](float a, float b) { rndu(r); return a + (b - a) * (rndu(r) >> 8) / 16777216.f; }; u32 tn = rgb(.42f + f(0, .10f), .50f + f(0, .08f), .42f + f(0, .06f)); float W = H_ * f(.155f, .20f), base = H_ * f(.06f, .14f);
        if (lod == 2) { for (int i = 0; i < 3; i++) { float a = PI * i / 3 + .4f; vec3 d = V(cosf(a), 0, sinf(a)), n = V(-d.z, 0, d.x); vec3 q[4] = { d * -W * 1.12f + V(0, H_ * 1.02f, 0), d * W * 1.12f + V(0, H_ * 1.02f, 0), d * W * 1.12f, d * -W * 1.12f }; float u[4] = { 0, 1, 1, 0 }, w[4] = { 0, 0, 1, 1 }; static const int K[6] = { 0, 1, 2, 0, 2, 3 }; for (int k : K) o.push_back(mk(q[k], norm(n * .4f + V(0, .8f, 0) + d * (u[k] - .5f)), M_TREE, 0, (1 - w[k]) * .5f, (tn & 0xffffff) | (u32)(lerpf(1, .55f, w[k]) * 255) << 24, u[k], w[k])); } return o; }
        int side = lod ? 5 : 8, rings = lod ? 2 : 4; float R0 = H_ * .017f; for (int j = 0; j < rings; j++) for (int i = 0; i < side; i++) { auto P = [&](int a, int b, vec3& n) { float t = b / (float)rings, an = TAU * a / side, rr = R0 * (1 - t * .92f) * (b == 0 ? 1.5f : 1); n = V(cosf(an), .02f, sinf(an)); return V(n.x * rr, t * H_ * .96f - (b == 0 ? .4f : 0), n.z * rr); }; static const int K[6][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } }; for (auto& k : K) { vec3 n, p = P(i + k[0], j + k[1], n); float t = (j + k[1]) / (float)rings; o.push_back(mk(p, n, M_BARK, 0, t * .55f, rgb(.42f, .36f, .33f, lerpf(.8f, .35f, t)), (i + k[0]) / (float)side * 2, t * H_ * .35f)); } }
        int wh = lod ? 17 : 24; float yaw = f(0, 6); for (int i = 0; i < wh; i++) { float t = (i + f(0, .5f)) / wh, y = lerpf(base, H_ * .965f, powf(t, .92f)), L = W * powf(1 - t, .82f) * f(.86f, 1.12f) + H_ * .012f; int nb = lod ? 6 : tmax(5, (int)lerpf(9, 5, t)); for (int k = 0; k < nb; k++) { yaw += TAU / nb; float a = yaw + f(-.25f, .25f), l = L * f(.80f, 1.12f); branch(o, V(0, y + f(-.1f, .1f), 0), a, l, l * (lod ? 1.05f : .62f) + .12f, lerpf(-.02f, .55f, t), lerpf(.42f, .10f, t), lod ? 1 : 2, H_, tn, f(-.45f, .45f)); if (!lod && k % 2 == 0) branch(o, V(0, y, 0), a + .1f, l * .8f, l * .42f, lerpf(-.12f, .4f, t), .5f, 1, H_, tn, 1.2f + f(-.2f, .2f)); } yaw += 2.4f; }
        for (int k = 0; k < 2; k++) { vec3 d = V(k == 0, 0, k == 1), n = V(0, 1, 0); float h0 = H_ * .90f, h1 = H_ * 1.02f, w = H_ * .022f; vec3 q[4] = { d * -w + V(0, h0, 0), d * -w + V(0, h1, 0), d * w + V(0, h1, 0), d * w + V(0, h0, 0) }; float u[4] = { 0, 1, 1, 0 }, v[4] = { 0, 0, 1, 1 }; static const int K[6] = { 0, 1, 2, 0, 2, 3 }; for (int i : K) o.push_back(mk(q[i], n, M_NEEDLE, 0, .6f, (tn & 0xffffff) | 0xe0000000u, u[i], v[i])); } return o;
    }
    // something from ggscapes, brought to a given height or length
    Mesh garden(const char* name, u32 seed, int mat, float size, bool tall, float sway, std::vector<vec3>* corners = 0) {
        std::vector<GardenVert> g; if (!gardenGrow(name, seed, mat == M_ROCK || mat == M_WOOD, g) || g.empty()) { LOG("PROBLEM: nothing grew for %s", name); return Mesh(); } vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo; for (GardenVert& q : g) { vec3 p = V(q.p[0], q.p[1], q.p[2]); lo = vmin(lo, p); hi = vmax(hi, p); } float k = size / tmax(.01f, tall ? hi.y - tmax(lo.y, 0.f) : tmax(hi.x - lo.x, hi.z - lo.z)); vec3 m = V((lo.x + hi.x) * .5f, tall ? 0 : lo.y, (lo.z + hi.z) * .5f);
        std::vector<Vert> v; v.reserve(g.size()); for (GardenVert& q : g) { vec3 p = (V(q.p[0], q.p[1], q.p[2]) - m) * k; float h = clampf(p.y / tmax(size, .01f), 0, 1); v.push_back(mk(p, norm(V(q.n[0], q.n[1], q.n[2])), mat, strstr(name, "mossy") != 0, sway * h, rgb(q.c[0] / 255.f, q.c[1] / 255.f, q.c[2] / 255.f, mat == M_PLANT ? lerpf(.45f, 1, h) : 1.f))); if (corners) corners->push_back(p); }
        LOG("grown: %s, %d triangles, %.2f x %.2f x %.2f m", name, (int)g.size() / 3, (hi.x - lo.x) * k, (hi.y - lo.y) * k, (hi.z - lo.z) * k); return addMesh(v);
    }
    u32 scatter(std::vector<Put>& p, const std::vector<std::vector<Band>>& var, float cell) {
        auto key = [&](const Put& a) { return ((long long)floorf(a.p.x / cell) + 4000) * 10000000LL + ((long long)floorf(a.p.z / cell) + 4000) * 100 + a.var; }; std::sort(p.begin(), p.end(), [&](const Put& a, const Put& b) { return key(a) < key(b); }); std::vector<Inst> in; for (Put& q : p) { Inst i = instOf(q.R, q.p, q.s); memcpy(i.x, q.x, 16); in.push_back(i); } u32 at = R.addFixed(in);
        for (size_t i = 0; i < p.size(); ) { size_t j = i; vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo; float big = 0; while (j < p.size() && key(p[j]) == key(p[i])) { lo = vmin(lo, p[j].p); hi = vmax(hi, p[j].p); big = tmax(big, p[j].s); j++; } for (const Band& b : var[p[i].var]) { if (!b.m.n) continue; Batch t; t.c.vertexCount = b.m.n; t.c.firstVertex = b.m.at; t.c.instanceCount = (u32)(j - i); t.c.firstInstance = at + (u32)i; float h = tmax(tmax(fabsf(b.m.lo.x), b.m.hi.x), tmax(fabsf(b.m.lo.z), b.m.hi.z)); t.mid = (lo + hi) * .5f + V(0, (b.m.lo.y + b.m.hi.y) * .5f * big, 0); t.r = len(hi - lo) * .5f + big * sqrtf(h * h + (b.m.hi.y - b.m.lo.y) * (b.m.hi.y - b.m.lo.y) * .25f); t.d0 = b.d0; t.d1 = b.d1; t.flags = b.flags; batch.push_back(t); } i = j; } return at;
    }
    static mat3 lie(vec3 n, float yaw) { vec3 a = norm(cross(n, V(sinf(yaw), 0, cosf(yaw)))), b = cross(a, n); return transpose(M3(a, n, b)); }
    static float flat01(float a, float b) { return rnd(a, b); }

    void makeForest() {
        std::vector<std::vector<Band>> sp; for (int i = 0; i < 4; i++) { float h = 15.f + i * 1.6f; std::vector<Band> b; Mesh a = addMesh(spruce(i + 3, h, 0)), c = addMesh(spruce(i + 3, h, 1)), d = addMesh(spruce(i + 3, h, 2)); b.push_back({ a, 0, 48, F_CARD | F_SHADE | F_FAR | F_MIRROR }); b.push_back({ c, 48, 130, F_CARD | F_SHADE | F_FAR | F_MIRROR }); b.push_back({ d, 130, 5000, F_CARD | F_FAR | F_MIRROR }); if (!i) LOG("spruce: %d, %d, %d triangles", a.n / 3, c.n / 3, d.n / 3); sp.push_back(b); }
        std::vector<Put> p; for (int pass = 0; pass < 2; pass++) { float c = pass ? 7.4f : 4.3f; int n = (int)(740 / c); for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) { float x = 20 + (i + rnd(.1f, .9f)) * c, z = -66 + (j + rnd(.1f, .9f)) * c, d = sqrtf(x * x + z * z); bool near_ = d < 150; if (near_ == (pass == 1)) continue; float sd = shore(x, z), bw = beachWide(x, z); if (sd < bw + 2.5f + rnd(0, 4) || sd > 560) continue; float dens = hills(x / 55, z / 55, 21, 3); if (rnd() > smooth(.22f, .48f, dens) * (sd < bw + 9 ? .75f : 1)) continue; float h = land(x, z); if (h > 300 + 80 * (dens - .5f) * 2 - rnd(0, 70)) continue; if (slope(x, z).y < .74f) continue;
            Put q = {}; float edge = smooth(0, 12, sd - bw); q.p = V(x, h - .1f, z); q.R = rotY(rnd(0, TAU)); q.s = rnd(.55f, 1.25f) * (.72f + .28f * edge) * (rnd() < .12f ? .4f : 1) * lerpf(1, .7f, smooth(180, 330, h)); q.var = rndi(4); p.push_back(q); } }
        LOG("%d trees", (int)p.size()); for (Put& q : p) if (fabsf(q.p.x) < 80 && q.p.z > -30 && q.p.z < 70) trunk.push_back(V(q.p.x, .15f + .25f * q.s, q.p.z)); scatter(p, sp, 32);
        Mesh fern[2], grass[2], berry, heather, moss, cat; for (int i = 0; i < 2; i++) { fern[i] = garden("forest fern", 5 + i, M_PLANT, .55f, true, .42f); grass[i] = garden("tall grass", 7 + i, M_PLANT, .62f, true, .62f); } berry = garden("blueberries", 3, M_PLANT, .34f, true, .25f); heather = garden("heather", 4, M_PLANT, .36f, true, .28f); moss = garden("moss cushions", 5, M_PLANT, 1.1f, false, 0); cat = garden("cattails", 8, M_PLANT, 1.5f, true, .6f);
        auto plant = [&](Mesh m, float reach) { std::vector<Band> b; b.push_back({ m, 0, reach, F_SHADE | (reach > 55 ? F_MIRROR : 0) }); return b; }; std::vector<std::vector<Band>> g = { plant(fern[0], 46), plant(fern[1], 46), plant(grass[0], 58), plant(grass[1], 58), plant(berry, 40), plant(heather, 46), plant(moss, 40), plant(cat, 95) }; std::vector<Put> u;
        for (int i = 0; i < 26000; i++) { float x = rnd(-75, 85), z = rnd(-26, 62), sd = shore(x, z), bw = beachWide(x, z), e = sd - bw; if (e < -2.2f || e > 34) continue; float n = hills(x / 7, z / 7, 31, 2), n2 = hills(x / 11, z / 11, 32, 2); int k; float s = rnd(.75f, 1.3f); if (e < 3.2f) { if (rnd() > .34f * smooth(-2.2f, .8f, e) * smooth(.34f, .62f, n)) continue; k = rnd() < .8f ? 2 + rndi(2) : 5; s *= .85f; } else { float r = rnd(); if (n > .50f && r < .20f) k = rndi(2); else if (n2 > .52f && r < .14f) k = 4; else if (e < 9 && r < .10f) k = 2 + rndi(2); else if (r > .988f) k = 6; else continue; }
            Put q = {}; vec3 nn = slope(x, z); q.p = V(x, land(x, z) - .02f, z); q.R = k >= 6 ? lie(nn, rnd(0, TAU)) : rotY(rnd(0, TAU)); q.s = s; q.var = k; u.push_back(q); }
        for (int i = 0; i < 2600; i++) { float x = rnd(-90, 110), z = rnd(-60, 0), sd = shore(x, z); if (sd < -2.6f || sd > .1f || beachWide(x, z) > 8 || hills(x / 13, z / 13, 33, 2) < .50f) continue; Put q = {}; q.p = V(x, land(x, z) - .02f, z); q.R = rotY(rnd(0, TAU)); q.s = rnd(.7f, 1.2f); q.var = 7; u.push_back(q); }
        LOG("%d plants", (int)u.size()); scatter(u, g, 8);
    }
    void raster(const std::vector<vec3>& c, const Put& q) {
        for (size_t i = 0; i + 2 < c.size(); i += 3) { vec3 p[3]; for (int k = 0; k < 3; k++) p[k] = q.R * (c[i + k] * q.s) + q.p; vec3 lo = vmin(p[0], vmin(p[1], p[2])), hi = vmax(p[0], vmax(p[1], p[2])); int x0 = tmax(0, (int)ceilf((lo.x - TX0) / TC)), x1 = tmin(TNX - 1, (int)floorf((hi.x - TX0) / TC)), z0 = tmax(0, (int)ceilf((lo.z - TZ0) / TC)), z1 = tmin(TNZ - 1, (int)floorf((hi.z - TZ0) / TC)); float d = (p[1].x - p[0].x) * (p[2].z - p[0].z) - (p[2].x - p[0].x) * (p[1].z - p[0].z); if (fabsf(d) < 1e-9f) continue;
            for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { float X_ = TX0 + x * TC, Z_ = TZ0 + z * TC, a = ((X_ - p[0].x) * (p[2].z - p[0].z) - (p[2].x - p[0].x) * (Z_ - p[0].z)) / d, b = ((p[1].x - p[0].x) * (Z_ - p[0].z) - (X_ - p[0].x) * (p[1].z - p[0].z)) / d; if (a < 0 || b < 0 || a + b > 1) continue; float& t = top[z * TNX + x]; t = tmax(t, p[0].y + (p[1].y - p[0].y) * a + (p[2].y - p[0].y) * b); } }
    }
    void makeRocks() {
        top.assign((size_t)TNX * TNZ, -100.f); std::vector<vec3> cor[7]; Mesh m[7]; m[0] = garden("mossy boulder", 1, M_ROCK, 2, false, 0, &cor[0]); m[1] = garden("mossy boulder", 2, M_ROCK, 2, false, 0, &cor[1]); m[2] = garden("chipped granite", 3, M_ROCK, 2, false, 0, &cor[2]); m[3] = garden("chipped granite", 4, M_ROCK, 2, false, 0, &cor[3]); m[4] = garden("slate slab", 5, M_ROCK, 2, false, 0, &cor[4]); m[5] = garden("driftwood", 6, M_WOOD, 2.6f, false, 0, &cor[5]); m[6] = garden("driftwood", 9, M_WOOD, 2.6f, false, 0, &cor[6]);
        std::vector<std::vector<Band>> v; for (int i = 0; i < 7; i++) { std::vector<Band> b; b.push_back({ m[i], 0, i < 5 ? 420.f : 90.f, F_SHADE | F_FAR | F_MIRROR }); v.push_back(b); } std::vector<Put> p;
        auto put = [&](int k, float x, float z, float s, float sink, float yaw) { if (!m[k].n) return; Put q = {}; q.p = V(x, land(x, z) - sink * s, z); q.R = k >= 4 ? lie(slope(x, z), yaw) : rotY(yaw); q.s = s; q.var = k; p.push_back(q); if (x > TX0 - 3 && x < TX0 + TNX * TC + 3 && z > TZ0 - 3 && z < TZ0 + TNZ * TC + 3) raster(cor[k], q); };
        put(2, -11.5f, -1.6f, 1.15f, .30f, .6f); put(0, -13.6f, .6f, .75f, .25f, 2.1f); put(3, -10.0f, 1.2f, .42f, .2f, 4.f); put(2, 17.5f, -4.2f, .95f, .25f, 3.3f); put(3, 19.6f, -2.2f, .55f, .2f, 1.f); put(4, 8.5f, 9.5f, .9f, .12f, .4f); put(0, -7.5f, 17.f, 1.0f, .3f, 5.f); put(1, 26, 5.5f, 1.3f, .35f, .3f); put(3, 28.2f, 3.6f, .6f, .2f, 2.f); put(1, -27, 3.8f, 1.5f, .4f, 1.4f); put(5, -4.2f, 10.2f, 1.f, .06f, .35f); put(6, 13.f, 6.4f, .8f, .06f, 1.9f); put(5, 33, 7.8f, 1.2f, .06f, 2.6f); put(6, -20, 7.f, 1.05f, .06f, 5.9f);
        for (int i = 0; i < 5200; i++) { float x = rnd(-210, 250), z = rnd(-190, 70), sd = shore(x, z), bw = beachWide(x, z); if (bw > 9 && sd < bw + 1) continue; if (sd < -5 || sd > 60) continue; float n = hills(x / 17, z / 17, 41, 2); if (rnd() > smooth(.42f, .75f, n) * (sd < bw + 1 ? .42f : .10f)) continue; put(rndi(4), x, z, rnd(.18f, .75f) * (rnd() < .14f ? 2.2f : 1), .28f, rnd(0, TAU)); }
        LOG("%d boulders and logs", (int)p.size()); scatter(p, v, 24);
    }
    void makePebbles() {
        // The beach is made of these. Each is one of FORMS shapes in one of SIZES sizes, and those are stones like all others: they can be
        // picked up, and what lands in the hand is what was lying there.
        std::vector<std::vector<Band>> v; std::vector<Mesh> form; static const int K[8] = { 0, 1, 2, 3, 5, 6, 7, 9 }; for (int k : K) for (int s = 0; s < 3; s++) for (int big = 0; big < 2; big++) { Shape q = makeShape(k, 500 + s * 17 + k, .72f, 1 + big); Mesh m = addMesh(stoneVerts(q, M_PEBBLE)); std::vector<Band> b; b.push_back({ m, 0, big ? 34.f : 12.f, big ? F_SHADE : 0 }); v.push_back(b); if (big) form.push_back(m); }
        grown.assign(NKIND * EACH, 1.f); shape.resize(ALL); g_pool.parallelFor(FORMS * SIZES, [&](int i, int) { int f = i / SIZES, k = K[f / 3]; Shape& s = shape[NKIND * EACH + i]; s = makeShape(k, 500 + f % 3 * 17 + k, .72f * sizeOf(i % SIZES), 2); s.shade = lerpf(.66f, 1.05f, hash1(i, 3, 9)); }); for (int i = 0; i < FORMS * SIZES; i++) { far_.push_back(form[i / SIZES]); close_.push_back(form[i / SIZES]); grown.push_back(sizeOf(i % SIZES)); }
        std::vector<Put> p; for (int i = 0; i < 175000; i++) { float x = rnd(-46, 56), z = rnd(-11, 27), sd = shore(x, z), bw = beachWide(x, z); if (sd < -9 || sd > bw + 1.5f || (sd > bw - 5 && rnd() < (sd - bw + 5) / 7)) continue; float patch = hills(x / 2.6f, z / 2.6f, 51, 2) * .6f + .4f * smooth(2.2f, .2f, fabsf(sd - 2.6f)); if (rnd() > .35f + patch || solid(x, z) > land(x, z) + .01f) continue; bool big = rnd() < .13f; Put q = {}; int kind = rndi(8), z_ = clampi((int)(logf((big ? rnd(.85f, 1.75f) * (rnd() < .06f ? 1.8f : 1) : rnd(.45f, .82f)) / sizeOf(0)) / logf(GROW) + .5f), 0, SIZES - 1); q.var = kind * 6 + rndi(3) * 2 + big; q.s = sizeOf(z_); vec3 n = slope(x, z); q.p = V(x, land(x, z) + rnd(-.002f, .008f) * q.s, z); q.R = lie(norm(n + V(rnd(-.25f, .25f), 0, rnd(-.25f, .25f))), rnd(0, TAU)); const Shape& s = shape[pebbleShape(q)]; rockLook(s.rock, q.x, s.shade); p.push_back(q); }
        u32 at = scatter(p, v, 4); peb.reserve(p.size()); cell.assign(CX * CZ, std::vector<int>()); for (size_t i = 0; i < p.size(); i++) { Pebble b; b.shape = pebbleShape(p[i]); b.in = instOf(p[i].R, p[i].p, p[i].s); memcpy(b.in.x, p[i].x, 16); b.at = at + (u32)i; b.gone = false; peb.push_back(b); cell[cellOf(p[i].p.x, p[i].p.z)].push_back((int)i); } LOG("%d pebbles", (int)p.size());
    }
    // ---- the pebbles as things to pick up
    struct Pebble { Inst in; int shape; u32 at; bool gone; vec3 p() const { return V(in.r0[3], in.r1[3], in.r2[3]); } };
    static const int EACH = 14, FORMS = 24, SIZES = 15, ALL = NKIND * EACH + FORMS * SIZES, CX = 104, CZ = 40; static constexpr float GROW = 1.149f; std::vector<Pebble> peb; std::vector<std::vector<int>> cell; std::vector<float> grown; int lit = -1;   // grown: how much bigger a shape is than its mesh
    static float sizeOf(int i) { return .45f * powf(GROW, (float)i); }
    static int pebbleShape(const Put& q) { return NKIND * EACH + q.var / 2 * SIZES + clampi((int)(logf(q.s / sizeOf(0)) / logf(GROW) + .5f), 0, SIZES - 1); }
    static int cellOf(float x, float z) { return clampi((int)floorf(z + 12), 0, CZ - 1) * CX + clampi((int)floorf(x + 47), 0, CX - 1); }
    void lightPebble(int i) { if (i == lit) return; if (lit >= 0 && !peb[lit].gone) R.setFixed(peb[lit].at, peb[lit].in); lit = i; if (i >= 0) { Inst n = peb[i].in; n.x[3] = 2; R.setFixed(peb[i].at, n); } }
    int takePebble(int i) { if (lit == i) lit = -1; peb[i].gone = true; Inst n = peb[i].in; memset(n.r0, 0, 48); n.r1[3] = -50; R.setFixed(peb[i].at, n); return peb[i].shape; }
    void makeStones() {   // the ones worth picking up
        for (int k = 0; k < NKIND; k++) for (int s = 0; s < EACH; s++) { u32 r = k * 131 + s * 17 + 9; float sc = .84f + .42f * hash1(k, s, 5); shape.push_back(makeShape(k, r, sc, 2)); far_.push_back(addMesh(stoneVerts(shape.back(), M_STONE))); close_.push_back(addMesh(stoneVerts(makeShape(k, r, sc, 3), M_STONE))); }
        std::vector<Vert> none((size_t)20 * 256 * 3); memset(none.data(), 0, none.size() * sizeof(Vert)); for (Mesh& m : handSlot) { m.at = R.upload(none); m.n = (int)none.size(); } newStones((u32)g_rng);
    }
    void newStones(u32 seed) {
        for (Pebble& b : peb) if (b.gone) { b.gone = false; R.setFixed(b.at, b.in); }
        loose.clear(); (void)seed; float sum = 0; for (const Kind& k : KIND) sum += k.often; auto put = [&](int kind, float x, float z) { Loose l; l.shape = kind * EACH + rndi(EACH); const Shape& s = shape[l.shape]; vec3 n = norm(slope(x, z) + V(rnd(-.12f, .12f), 0, rnd(-.12f, .12f))); l.p = V(x, solid(x, z), z) + n * (s.half.y * .72f + .004f); l.q = qfrom(lie(n, rnd(0, TAU))); l.wet = false; loose.push_back(l); };
        for (int i = 0; i < NKIND; i++) { float a = -.75f + 1.5f * i / (NKIND - 1), d = 1.75f + .45f * (i & 1); put(i, sinf(a) * d * 1.25f, 5.2f - cosf(a) * d); }   // one of each in front of you
        for (int i = 0; i < 9000 && loose.size() < 620; i++) { float x = rnd(-44, 52), z = rnd(-5, 25), sd = shore(x, z), bw = beachWide(x, z); if (sd < -4 || sd > bw || solid(x, z) > land(x, z) + .02f) continue; float r = rnd(0, sum); int k = 0; while (k < NKIND - 1 && (r -= KIND[k].often) > 0) k++; put(k, x, z); }
    }
    Mesh inHand(const Shape& s) { Shape f = makeShape(s.kind, s.seed, s.scale, 4); std::vector<Vert> v = stoneVerts(f, M_STONE); Mesh& m = handSlot[handAt++ % 10]; m.n = (int)v.size(); memcpy(R.vb.p + m.at * sizeof(Vert), v.data(), v.size() * sizeof(Vert)); return m; }
    void make() { Inst still = instOf(ident(), V(0, 0, 0)); R.addFixed(std::vector<Inst>(1, still)); makeLand();   // thing number 0 stays where it is: the land is drawn with it
 makeRocks(); makeForest(); makeStones(); makePebbles(); R.makeDyn(); LOG("%d batches, %u fixed things, %d vertices", (int)batch.size(), R.fixedInst, R.topV); }

    // ---- what is in the picture this frame
    void show(FrameDesc& f, int looked, float aspect) {
        float tx = f.ty * aspect, sx = sqrtf(1 + tx * tx), sy = sqrtf(1 + f.ty * f.ty); auto seen = [&](vec3 c, float r) { vec3 d = c - f.cam; float z = dot(d, f.f), x = fabsf(dot(d, f.r)), y = fabsf(dot(d, f.u)); return z > -r && x < z * tx + r * sx && y < z * f.ty + r * sy; }; vec3 fd, rt, up, C[3]; Renderer::casAxes(f.sun, fd, rt, up); for (int i = 0; i < 3; i++) C[i] = Renderer::casMid(f, i); auto lit = [&](int c, vec3 m, float r) { vec3 d = m - C[c]; return fabsf(dot(d, rt)) < f.cas[c] + r && fabsf(dot(d, up)) < f.cas[c] + r; }; auto my = [](vec3 a) { return V(a.x, -a.y, a.z); };
        for (const LandBit& b : bits) { if (seen(b.mid, b.r)) f.land.push_back(b.s); if (b.mid.y + b.r > 0 && seen(my(b.mid), b.r)) f.mLand.push_back(b.s); for (int c = 0; c < 3; c++) if (lit(c, b.mid, b.r)) f.shLand[c].push_back(b.s); }
        float zoom = f.ty / .62f; for (const Batch& b : batch) {
            float d = len(b.mid - f.cam) * tmin(1.f, zoom); if (d < b.d0 || d >= b.d1) continue; if (seen(b.mid, b.r)) (b.flags & F_CARD ? f.cards : f.opaque).push_back(b.c); if ((b.flags & F_MIRROR) && seen(my(b.mid), b.r)) (b.flags & F_CARD ? f.mCards : f.mOpaque).push_back(b.c);
            if (b.flags & F_SHADE || (b.flags & F_FAR && d < 260)) for (int c = b.flags & F_SHADE ? 0 : 2; c < (b.flags & F_FAR ? 3 : 2); c++) if (lit(c, b.mid, b.r)) (b.flags & F_CARD ? f.shCards[c] : f.sh[c]).push_back(b.c); }
        for (size_t i = 0; i < loose.size(); i++) { const Loose& l = loose[i]; const Shape& s = shape[l.shape]; float d = len(l.p - f.cam) * tmin(1.f, zoom); if (d > 30 || (!seen(l.p, s.radius) && d > 9)) continue; Inst n = instOf(qmat(l.q), l.p, grown[l.shape]); rockLook(s.rock, n.x, s.shade); n.x[3] = (l.wet ? 4.f : 0) + ((int)i == looked ? 2.f : 0); u32 at = R.fixedInst + (u32)f.inst.size(); f.inst.push_back(n); const Mesh& m = d < 5 ? close_[l.shape] : far_[l.shape]; Cmd c = { (u32)m.n, 1, (u32)m.at, at }; if (seen(l.p, s.radius)) f.opaque.push_back(c); if (d < 9) f.sh[0].push_back(c); }
    }
};
static World WD;
