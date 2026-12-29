// objects.h - the things you break, built from real parts: every wall has a thickness, every seam a strength.
// Object space: metres, y up, standing on y = 0, front towards +z (the car points along +x).
#pragma once
#include "phys.h"

static float signedVol(const Piece& p) { float s = 0; for (const Face& f : p.f) for (int i = 1; i + 1 < f.n; i++) s += dot(p.v[p.ix[f.s]], cross(p.v[p.ix[f.s + i]], p.v[p.ix[f.s + i + 1]])); return s; }
// Welds coincident corners, drops collapsed faces and turns the solid the right way out.
static bool tidy(Piece& p) {
    std::vector<vec3> v; std::vector<u8> map(p.v.size()); for (size_t i = 0; i < p.v.size(); i++) { size_t k = 0; while (k < v.size() && len2(v[k] - p.v[i]) > 1e-9f) k++; if (k == v.size()) v.push_back(p.v[i]); map[i] = (u8)k; }
    std::vector<u8> ix; std::vector<vec3> cn; std::vector<Face> fs;
    for (Face f : p.f) { u16 s = (u16)ix.size(); int n = 0; for (int i = 0; i < f.n; i++) { u8 a = map[p.ix[f.s + i]]; if (n && ix.back() == a) continue; ix.push_back(a); cn.push_back(p.cn[f.s + i]); n++; } if (n > 1 && ix[s] == ix.back()) { ix.pop_back(); cn.pop_back(); n--; } vec3 a = V(0, 0, 0); for (int i = 1; i + 1 < n; i++) a += cross(v[ix[s + i]] - v[ix[s]], v[ix[s + i + 1]] - v[ix[s]]); if (n < 3 || len(a) < 1e-9f) { ix.resize(s); cn.resize(s); continue; } f.s = s; f.n = (u8)n; fs.push_back(f); }
    p.v = v; p.ix = ix; p.cn = cn; p.f = fs; if (fs.size() < 4) return false;
    if (signedVol(p) < 0) for (Face& f : p.f) { std::reverse(p.ix.begin() + f.s, p.ix.begin() + f.s + f.n); std::reverse(p.cn.begin() + f.s, p.cn.begin() + f.s + f.n); }
    refresh(p); for (Face& f : p.f) for (int i = 0; i < f.n; i++) if (len2(p.cn[f.s + i]) < .25f) p.cn[f.s + i] = f.nrm;
    return true;
}

struct V2 { float r, y; };
struct Build {
    std::vector<int> ids; int part = 0, group = 0; int mat = M_WOOD; u32 col = 0xffffffff; u8 grain = 0, rv = 0; Xf T = X(V(0, 0, 0)); bool anchor = false; float wear = 0;
    void use(int m, u32 c, int g = 0) { mat = m; col = c; grain = (u8)g; }
    int next() { rv = (u8)rndi(256); return ++part; }
    int add(Piece& p) {
        if (!tidy(p)) return -1; int id = allocPiece(); if (id < 0) return -1; p.live = true; p.mat = (u8)mat; p.col = col; p.grain = grain; p.rnd = rv; p.part = part; p.group = group; p.anchored = anchor; p.wear = wear; PC[id] = p; ids.push_back(id); return id;
    }
    int hexa(const vec3* c, const vec3* nOut = 0) {   // corners indexed x + 2y + 4z; nOut: smooth normals for the z+ corners (0..3)
        Piece p; for (int i = 0; i < 8; i++) p.v.push_back(T * c[i]); static const u8 F[6][4] = { { 0, 4, 6, 2 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 2, 3, 1 }, { 4, 5, 7, 6 } };
        for (int i = 0; i < 6; i++) { Face f; f.s = (u16)p.ix.size(); f.n = 4; f.inside = 0; for (int k = 0; k < 4; k++) { int v = F[i][k]; p.ix.push_back((u8)v); vec3 n = V(0, 0, 0); if (nOut && i >= 4) n = T.R * nOut[v & 3] * (i == 5 ? 1.f : -1.f); p.cn.push_back(n); } p.f.push_back(f); }
        return add(p);
    }
    int box(vec3 c, vec3 h, const mat3& R = ident()) { vec3 q[8]; for (int i = 0; i < 8; i++) q[i] = c + R * V(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z); return hexa(q); }
    int boxp(vec3 c, vec3 h, const mat3& R = ident()) { next(); return box(c, h, R); }
    void grid(vec3 c, vec3 h, int nx, int ny, int nz) { for (int i = 0; i < nx; i++) for (int j = 0; j < ny; j++) for (int k = 0; k < nz; k++) box(c + V((2 * i + 1.f) / nx - 1, (2 * j + 1.f) / ny - 1, (2 * k + 1.f) / nz - 1) * h, V(h.x / nx, h.y / ny, h.z / nz)); }
    int prism(vec3 c, float r0, float r1, float h, int n, const mat3& R = ident(), float sx = 1, float sz = 1) {   // solid (tapered) cylinder, centred, along R's y
        Piece p; for (int j = 0; j < 2; j++) for (int i = 0; i < n; i++) { float a = i * TAU / n, r = j ? r1 : r0; p.v.push_back(T * (c + R * V(cosf(a) * r * sx, j ? h : -h, sinf(a) * r * sz))); }
        auto nrm = [&](int i) { float a = i * TAU / n; return T.R * (R * norm(V(cosf(a) / sx, (r0 - r1) / (2 * h), sinf(a) / sz))); };
        for (int i = 0; i < n; i++) { int k = (i + 1) % n; Face f; f.s = (u16)p.ix.size(); f.n = 4; f.inside = 0; int q[4] = { i, k, n + k, n + i }; for (int z = 0; z < 4; z++) { p.ix.push_back((u8)q[z]); p.cn.push_back(nrm(q[z] % n)); } p.f.push_back(f); }
        for (int j = 0; j < 2; j++) { Face f; f.s = (u16)p.ix.size(); f.n = (u8)n; f.inside = 0; for (int i = 0; i < n; i++) { p.ix.push_back((u8)(j * n + (j ? i : n - 1 - i))); p.cn.push_back(V(0, 0, 0)); } p.f.push_back(f); }
        return add(p);
    }
    // Hollow turned shape. o: outer profile, i: inner profile, same count.
    void lathe(vec3 c, const std::vector<V2>& o, const std::vector<V2>& in, int seg, const mat3& R = ident(), float sx = 1, float sz = 1) {
        int n = (int)o.size(); std::vector<V2> nn(n), sg(n); for (int j = 0; j + 1 < n; j++) { float dr = o[j + 1].r - o[j].r, dy = o[j + 1].y - o[j].y, l = sqrtf(dr * dr + dy * dy) + 1e-9f; sg[j] = { dy / l, -dr / l }; }
        for (int j = 0; j + 1 < n; j++) for (int s = 0; s < seg; s++) {
            auto nv = [&](int k) { V2 a = sg[j]; int other = k == j ? j - 1 : j + 1; if (other >= 0 && other < n - 1 && a.r * sg[other].r + a.y * sg[other].y > .55f) { a.r += sg[other].r; a.y += sg[other].y; float l = sqrtf(a.r * a.r + a.y * a.y); a.r /= l; a.y /= l; } return a; };
            vec3 q[8], ns[4]; for (int i = 0; i < 8; i++) { float a = (s + (i & 1)) * TAU / seg; int k = j + (i >> 1 & 1); V2 p = i & 4 ? o[k] : in[k]; q[i] = c + R * V(cosf(a) * p.r * sx, p.y, sinf(a) * p.r * sz); if (i < 4) { V2 m = nv(k); ns[i] = R * norm(V(cosf(a) * m.r / sx, m.y, sinf(a) * m.r / sz)); } } hexa(q, ns);
        }
    }
    // A bent sheet: f(u, v) gives the outside surface, t the thickness going inwards (against du x dv).
    template<class F> void sheet(F f, int nu, int nv, float t) {
        auto N = [&](float u, float v) { const float e = .012f; vec3 a = f(tmin(u + e, 1.f), v) - f(tmax(u - e, 0.f), v), b = f(u, tmin(v + e, 1.f)) - f(u, tmax(v - e, 0.f)); return norm(cross(a, b)); };
        for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) { vec3 q[8], ns[4]; for (int k = 0; k < 4; k++) { float u = (i + (k & 1)) / (float)nu, v = (j + (k >> 1)) / (float)nv; vec3 p = f(u, v), n = N(u, v); q[k + 4] = p; q[k] = p - n * t; ns[k] = n; } hexa(q, ns); }
    }
};

// ---------------------------------------------------------------- the catalogue
static void buildBottle(Build& b) {
    static const u32 C[4] = { rgb(.20f, .46f, .16f), rgb(.42f, .22f, .05f), rgb(.62f, .80f, .74f), rgb(.10f, .34f, .20f) }; b.next(); b.use(M_GLASS, C[rndi(4)]);
    std::vector<V2> o = { { .030f, .000f }, { .0355f, .004f }, { .0365f, .03f }, { .0365f, .078f }, { .0365f, .126f }, { .0350f, .150f }, { .0270f, .176f }, { .0170f, .198f }, { .0140f, .222f }, { .0132f, .250f }, { .0150f, .254f }, { .0150f, .266f } }, i = o;
    for (size_t k = 0; k < o.size(); k++) { i[k].r = o[k].r - (k < 2 ? .004f : .0030f); } i[0] = { .022f, .012f }; i[1] = { .0320f, .012f };
    b.lathe(V(0, 0, 0), o, i, 14); b.prism(V(0, .007f, 0), .0235f, .0225f, .005f, 14);
    b.use(M_PAPER, rgb(.93f, .89f, .78f)); std::vector<V2> lo = { { .0371f, .036f }, { .0371f, .078f }, { .0371f, .122f } }, li = lo; for (V2& q : li) q.r = .0366f; b.lathe(V(0, 0, 0), lo, li, 14);
}
static void buildPlates(Build& b) {
    static const u32 C[3] = { rgb(.95f, .95f, .93f), rgb(.93f, .92f, .86f), rgb(.80f, .87f, .92f) }; u32 c = C[rndi(3)];
    for (int k = 0; k < 7; k++) { b.group++; b.next(); b.use(M_CERAMIC, c); float y = k * .0085f; mat3 R = rotY(rnd(0, TAU)); vec3 off = V(rnd(-.004f, .004f), y, rnd(-.004f, .004f)); std::vector<V2> o = { { .030f, 0 }, { .068f, 0 }, { .078f, .004f }, { .098f, .012f }, { .132f, .020f }, { .134f, .024f } }, i = { { .030f, .006f }, { .070f, .006f }, { .080f, .010f }, { .096f, .018f }, { .131f, .025f }, { .133f, .0252f } }; b.lathe(off, o, i, 20, R); b.prism(off + V(0, .003f, 0), .030f, .030f, .003f, 20, R); }
}
static void buildPot(Build& b) {
    b.next(); b.use(M_TERRA, rgb(.72f, .36f, .22f)); std::vector<V2> o = { { .085f, 0 }, { .098f, .06f }, { .112f, .125f }, { .124f, .180f }, { .138f, .181f }, { .142f, .225f } }, i = { { .070f, .014f }, { .084f, .06f }, { .098f, .125f }, { .110f, .180f }, { .114f, .190f }, { .118f, .225f } }; b.lathe(V(0, 0, 0), o, i, 18); b.prism(V(0, .007f, 0), .076f, .078f, .007f, 18);
    b.next(); b.use(M_SOIL, rgb(.20f, .13f, .08f)); b.prism(V(0, .05f, 0), .070f, .086f, .035f, 12); b.next(); b.prism(V(0, .14f, 0), .088f, .108f, .054f, 12);
    for (int s = 0; s < 6; s++) {
        float a = s * TAU / 6 + rnd(-.3f, .3f), h = rnd(.12f, .24f), r = rnd(.02f, .10f); vec3 top = V(cosf(a) * r, .19f + h, sinf(a) * r), bot = V(cosf(a) * .02f, .17f, sinf(a) * .02f), d = norm(top - bot), px = anyPerp(d); mat3 R = transpose(M3(px, d, cross(px, d)));
        b.next(); b.use(M_LEAF, rgb(.24f, .36f, .12f)); b.prism((top + bot) * .5f, .0035f, .0025f, len(top - bot) * .5f, 5, R); for (int l = 0; l < 4; l++) { float q = a + l * 1.7f + rnd(-.4f, .4f), sz = rnd(.03f, .05f); vec3 c = mix(bot, top, .45f + l * .18f) + V(cosf(q), .1f, sinf(q)) * (sz * .9f); mat3 Q = rotY(-q) * rotZ(rnd(-.5f, .3f)) * rotX(rnd(-.3f, .3f)); b.next(); b.use(M_LEAF, rgb(rnd(.20f, .30f), rnd(.40f, .52f), .13f)); b.prism(c, sz, sz * .9f, .0012f, 7, Q, 1, .72f); }
        if (s % 2 == 0) { b.next(); b.use(M_LEAF, rgb(.86f, .10f, .16f)); for (int l = 0; l < 5; l++) b.prism(top + V(rnd(-.02f, .02f), rnd(0, .02f), rnd(-.02f, .02f)), .016f, .013f, .004f, 6, rotX(rnd(-.7f, .7f)) * rotZ(rnd(-.7f, .7f))); }
    }
}
static void limb(Build& b, vec3 a, vec3 e, float r0, float r1, int n);
static void sign(Build& b, const char* s, vec3 c, vec3 ux, vec3 uy, float px, float th);
static u32 pine() { float k = rnd(.80f, 1.05f); return rgb(.80f * k, .62f * k, .41f * k); }
static void buildCrate(Build& b) {
    const float H = .30f, t = .009f; float w = .112f;
    for (int s = 0; s < 4; s++) { b.T = X(rotY(s * PI / 2), V(0, H, 0)); for (int i = 0; i < 5; i++) { b.next(); b.use(M_WOOD, pine(), s & 1 ? 2 : 0); b.box(V(0, -H + w * .5f + .005f + i * (w + .0075f), H - t), V(H - .001f - (s & 1 ? 2 * t : 0), w * .5f, t)); } }
    for (int s = 0; s < 2; s++) for (int i = 0; i < 5; i++) { b.T = X(V(0, H, 0)); b.next(); b.use(M_WOOD, pine(), 0); b.box(V(0, (s ? 1 : -1) * (H - t + (s ? 2 * t : 0)), -H + .06f + i * .12f), V(H, t, .055f)); }
    for (int i = 0; i < 4; i++) { b.T = X(V(0, H, 0)); b.next(); b.use(M_WOOD, pine(), 1); b.box(V((i & 1 ? 1 : -1) * (H - 2 * t - .02f), 0, (i & 2 ? 1 : -1) * (H - 2 * t - .02f)), V(.02f, H - t - .001f, .02f)); }
    // battens on the corners, nail heads through every plank and a stencil on two sides
    for (int s = 0; s < 4; s++) {
        b.T = X(rotY(s * PI / 2), V(0, H, 0)); float ex = s & 1 ? 0 : .008f;
        for (int e = -1; e <= 1; e += 2) {
            b.next(); b.use(M_WOOD, pine(), 1); b.box(V(e * (H - .027f + ex), 0, H + .008f), V(.027f + ex, H - .004f, .0078f));
            b.next(); b.use(M_STEEL, rgb(.42f, .41f, .40f)); for (int i = 0; i < 5; i++) for (int k = -1; k <= 1; k += 2) b.prism(V(e * (H - .027f) + k * .010f, -H + .061f + i * .1195f + k * .024f, H + .0170f), .0052f, .0044f, .0014f, 8, rotX(PI / 2));
        }
        if (!(s & 1)) { b.next(); b.use(M_PLASTIC, rgb(.10f, .085f, .075f)); sign(b, "FRAGILE", V(0, .000f, H + .0004f), V(1, 0, 0), V(0, 1, 0), .0145f, .0004f); }
    }
    b.T = X(V(0, H, 0)); for (int e = -1; e <= 1; e += 2) { b.next(); b.use(M_STEEL, rgb(.42f, .41f, .40f)); for (int i = 0; i < 5; i++) for (int k = -1; k <= 1; k += 2) b.prism(V(e * (H - .020f), H + 2 * t + .0012f, -H + .06f + i * .12f + k * .026f), .0052f, .0044f, .0014f, 8); }
    b.T = X(V(0, 0, 0)); int n = 5; b.use(M_GLASS, rgb(.42f, .22f, .05f)); (void)n;   // it is not empty
    for (int i = 0; i < 4; i++) { b.group++; b.next(); b.use(M_GLASS, rgb(.42f, .22f, .05f)); vec3 c = V((i & 1 ? 1 : -1) * .10f, .022f, (i & 2 ? 1 : -1) * .10f); std::vector<V2> o = { { .033f, 0 }, { .034f, .13f }, { .024f, .17f }, { .014f, .20f }, { .014f, .25f } }, in = { { .030f, .006f }, { .031f, .13f }, { .021f, .17f }, { .011f, .20f }, { .011f, .25f } }; b.lathe(c, o, in, 10); b.prism(c + V(0, .003f, 0), .030f, .030f, .003f, 10); }
}
static void buildDoor(Build& b) {   // a sliding patio door on feet
    u32 al = rgb(.82f, .82f, .80f); b.use(M_ALU, al); const float W = .52f, H = 1.02f, y = 1.10f; for (int s = -1; s <= 1; s += 2) { b.next(); b.grid(V(s * (W + .025f), y, 0), V(.025f, H + .05f, .025f), 1, 6, 1); b.next(); b.grid(V(0, y + s * (H + .025f), 0), V(W, .025f, .025f), 5, 1, 1); b.next(); b.box(V(s * (W + .025f), .025f, 0), V(.03f, .025f, .24f)); }
    b.next(); b.use(M_GLASS, rgb(.86f, .95f, .92f)); b.grid(V(0, y, 0), V(W, H, .004f), 2, 4, 1); b.next(); b.use(M_PLASTIC, rgb(.1f, .1f, .1f)); b.box(V(W + .01f, 1.05f, .035f), V(.012f, .09f, .012f));
}
static void buildTV(Build& b) {
    u32 sh = rgb(.17f, .16f, .15f); b.use(M_PLASTIC, sh); const float W = .31f, H = .25f, y0 = .27f; b.T = X(V(0, y0, 0)); float t = .004f;
    b.next(); for (int s = -1; s <= 1; s += 2) { b.grid(V(s * (W - .018f), 0, .20f), V(.018f, H, .02f), 1, 4, 1); } b.grid(V(0, H - .016f, .20f), V(W - .036f, .016f, .02f), 4, 1, 1); b.grid(V(0, -H + .032f, .20f), V(W - .036f, .032f, .02f), 4, 1, 1);
    b.next(); for (int s = 0; s < 4; s++) { float lx = s < 2 ? W : H, ly = s < 2 ? H : W; (void)lx; auto f = [&](float u, float v) { float z = .18f - v * .40f, k = v < .35f ? 1 : 1 - .38f * smooth(.35f, 1.f, v), a = (u * 2 - 1); vec3 p; float w = W * k, h = H * k; if (s == 0) p = V(-a * w, h, z); else if (s == 1) p = V(a * w, -h, z); else if (s == 2) p = V(w, a * h, z); else p = V(-w, -a * h, z); return p; }; (void)ly; b.sheet(f, 4, 4, t); } b.next(); b.grid(V(0, 0, -.222f), V(W * .62f, H * .62f, .003f), 3, 3, 1);
    b.next(); b.use(M_CRT, rgb(.09f, .11f, .10f)); { float w = W - .038f, hh = (H * 2 - .032f - .064f) / 2, cy = .016f; b.sheet([&](float u, float v) { float x = u * 2 - 1, y = v * 2 - 1; return V(x * w, cy + y * hh, .202f + .022f * (1 - .5f * x * x - .5f * y * y)); }, 5, 4, .010f); }
    b.next(); b.use(M_CRT, rgb(.30f, .32f, .30f)); { std::vector<V2> o = { { .21f, .17f }, { .15f, .06f }, { .06f, -.03f }, { .018f, -.07f }, { .016f, -.19f } }, i = o; for (V2& q : i) q.r -= .005f; b.lathe(V(0, .01f, 0), o, i, 12, rotX(PI / 2), 1.1f, .92f); }
    b.next(); b.use(M_STEEL, rgb(.78f, .42f, .22f)); { std::vector<V2> o = { { .075f, -.015f }, { .045f, -.075f } }, i = { { .062f, -.015f }, { .030f, -.075f } }; b.lathe(V(0, .01f, 0), o, i, 10, rotX(PI / 2)); }
    b.next(); b.use(M_PCB, rgb(.10f, .34f, .16f)); b.grid(V(0, -H + .012f, -.02f), V(.22f, .0015f, .15f), 3, 1, 2); for (int i = 0; i < 12; i++) { b.next(); bool can = rnd() < .5f; b.use(can ? M_ALU : M_PLASTIC, can ? rgb(.75f, .76f, .8f) : rgb(.08f, .08f, .08f)); float r = rnd(.006f, .016f), h = rnd(.008f, .025f); b.prism(V(rnd(-.19f, .19f), -H + .0135f + h, rnd(-.15f, .11f)), r, r, h, 8); }
    for (int i = 0; i < 5; i++) { b.next(); b.use(M_PLASTIC, rgb(.45f, .45f, .44f)); b.prism(V(.06f + i * .042f, -H + .032f, .224f), .009f, .009f, .005f, 8, rotX(PI / 2)); }
    b.next(); b.use(M_FABRIC, rgb(.06f, .06f, .06f)); b.box(V(-.15f, -H + .032f, .2215f), V(.10f, .018f, .002f)); b.next(); b.use(M_PLASTIC, sh); for (int s = -1; s <= 1; s += 2) b.box(V(s * .2f, -H - .010f, 0), V(.03f, .0105f, .14f));
    for (int s = -1; s <= 1; s += 2) { b.next(); b.use(M_ALU, rgb(.85f, .85f, .85f)); mat3 R = rotZ(-s * .55f); b.prism(V(s * .02f, H, -.02f) + R * V(0, .20f, 0), .0028f, .0018f, .20f, 6, R); } b.next(); b.use(M_PLASTIC, sh); b.box(V(0, H + .008f, -.02f), V(.05f, .012f, .025f)); b.T = X(V(0, 0, 0));
}
static void buildToilet(Build& b) {
    u32 w = rgb(.96f, .96f, .95f); b.next(); b.use(M_CERAMIC, w); const float z = .10f;
    std::vector<V2> o = { { .10f, .16f }, { .125f, .22f }, { .165f, .30f }, { .185f, .36f }, { .190f, .385f }, { .190f, .400f } }, i = { { .055f, .20f }, { .085f, .235f }, { .130f, .30f }, { .148f, .36f }, { .150f, .385f }, { .150f, .400f } }; b.lathe(V(0, 0, z), o, i, 18, ident(), 1.f, 1.28f); b.prism(V(0, .18f, z), .101f, .058f, .02f, 18, ident(), 1.f, 1.28f);
    std::vector<V2> po = { { .145f, 0 }, { .125f, .05f }, { .10f, .16f } }, pi = { { .110f, 0 }, { .090f, .05f }, { .06f, .16f } }; b.lathe(V(0, 0, z - .06f), po, pi, 14, ident(), .92f, 1.55f); b.box(V(0, .27f, -.17f), V(.10f, .125f, .075f));
    b.next(); float ty = .40f, tz = -.225f; b.grid(V(0, ty + .008f, tz), V(.20f, .012f, .095f), 3, 1, 1); b.grid(V(0, ty + .19f, tz + .088f), V(.20f, .17f, .008f), 4, 3, 1); b.grid(V(0, ty + .19f, tz - .088f), V(.20f, .17f, .008f), 4, 3, 1); for (int s = -1; s <= 1; s += 2) b.grid(V(s * .192f, ty + .19f, tz), V(.008f, .17f, .08f), 1, 3, 2);
    b.next(); b.grid(V(0, ty + .376f, tz), V(.215f, .0155f, .108f), 4, 1, 2); b.next(); b.use(M_STEEL, rgb(.9f, .9f, .92f)); b.prism(V(-.13f, ty + .31f, tz + .104f), .014f, .012f, .008f, 10, rotX(PI / 2)); b.box(V(-.105f, ty + .31f, tz + .117f), V(.035f, .006f, .005f));
    b.next(); b.use(M_PLASTIC, rgb(.94f, .94f, .93f)); std::vector<V2> so = { { .192f, .402f }, { .196f, .410f }, { .186f, .420f } }, si = { { .125f, .402f }, { .122f, .410f }, { .130f, .420f } }; b.lathe(V(0, 0, z), so, si, 16, ident(), 1.f, 1.26f); b.next(); { mat3 R = rotX(-1.45f); b.prism(V(0, .59f, -.115f), .186f, .180f, .008f, 16, R, 1.f, 1.12f); }
    b.next(); b.use(M_STEEL, rgb(.8f, .7f, .4f)); b.prism(V(0, ty + .12f, tz), .012f, .012f, .10f, 8); b.next(); b.use(M_RUBBER, rgb(.1f, .1f, .1f)); b.prism(V(.06f, ty + .20f, tz), .045f, .045f, .03f, 10);
}
static void buildPrinter(Build& b) {
    u32 g = rgb(.80f, .80f, .77f), dk = rgb(.23f, .24f, .26f); const float W = .29f, D = .27f; auto shell = [&](float y0, float y1, u32 c) { b.use(M_PLASTIC, c); float cy = (y0 + y1) / 2, h = (y1 - y0) / 2; int ny = tmax(1, (int)(h / .09f)); for (int s = -1; s <= 1; s += 2) { b.next(); b.grid(V(s * (W - .003f), cy, 0), V(.003f, h - .001f, D - .007f), 1, ny, 3); b.next(); b.grid(V(0, cy, s * (D - .0035f)), V(W, h - .001f, .0035f), 3, ny, 1); } };
    b.next(); b.use(M_STEEL, rgb(.5f, .5f, .5f)); b.grid(V(0, .055f, 0), V(W - .01f, .006f, D - .01f), 2, 1, 2); for (int i = 0; i < 4; i++) { b.next(); b.use(M_RUBBER, rgb(.08f, .08f, .08f)); b.prism(V((i & 1 ? 1 : -1) * .23f, .025f, (i & 2 ? 1 : -1) * .21f), .025f, .025f, .012f, 10, rotZ(PI / 2)); }
    shell(.06f, .52f, g); for (int i = 0; i < 2; i++) { float y = .16f + i * .19f; b.next(); b.use(M_PLASTIC, tint(g, .93f)); b.grid(V(0, y, D + .007f), V(W - .015f, .082f, .008f), 3, 1, 1); b.next(); b.use(M_PLASTIC, dk); b.box(V(0, y + .035f, D + .018f), V(.09f, .013f, .004f)); b.next(); b.use(M_PAPER, rgb(.96f, .96f, .95f)); for (int k = 0; k < 6; k++) b.box(V(0, y - .06f + k * .012f, 0), V(.21f, .0058f, .148f)); }
    b.next(); b.use(M_PLASTIC, dk); b.grid(V(0, .525f, 0), V(W, .005f, D), 3, 1, 3); shell(.53f, .72f, g); b.next(); b.use(M_PLASTIC, dk); b.grid(V(.02f, .60f, D + .0045f), V(.20f, .035f, .004f), 2, 1, 1);
    b.next(); b.use(M_STEEL, rgb(.6f, .6f, .62f)); b.grid(V(0, .30f, -.10f), V(.25f, .20f, .004f), 3, 3, 1); for (int i = 0; i < 3; i++) { b.next(); b.use(i == 1 ? M_RUBBER : M_STEEL, i == 1 ? rgb(.12f, .12f, .12f) : rgb(.85f, .85f, .88f)); b.prism(V(0, .56f + i * .045f, .03f + i * .03f), .016f, .016f, .24f, 10, rotZ(PI / 2)); }
    b.next(); b.use(M_PCB, rgb(.08f, .30f, .20f)); b.grid(V(-.20f, .62f, -.10f), V(.002f, .07f, .11f), 1, 2, 2); b.next(); b.use(M_PLASTIC, rgb(.06f, .06f, .07f)); b.box(V(.02f, .665f, -.09f), V(.19f, .035f, .045f));
    b.next(); b.use(M_PLASTIC, g); for (int s = -1; s <= 1; s += 2) { b.box(V(s * (W - .04f), .727f, 0), V(.04f, .006f, D)); b.box(V(0, .727f, s * (D - .03f)), V(W - .08f, .006f, .03f)); } b.next(); b.use(M_GLASS, rgb(.80f, .92f, .88f)); b.grid(V(0, .728f, 0), V(W - .08f, .003f, D - .06f), 2, 1, 2);
    b.next(); b.use(M_PLASTIC, tint(g, 1.05f)); b.grid(V(0, .752f, -.01f), V(W, .018f, D - .01f), 3, 1, 3); b.next(); b.use(M_PLASTIC, g); b.box(V(-.08f, .795f, -.09f), V(.19f, .026f, .15f)); b.next(); b.use(M_PAPER, rgb(.97f, .97f, .96f)); b.box(V(-.08f, .823f, -.05f), V(.15f, .002f, .10f));
    b.next(); b.use(M_PLASTIC, dk); { mat3 R = rotX(.55f); b.box(V(.08f, .745f, D + .045f), V(.19f, .014f, .055f), R); b.next(); b.use(M_LIGHT, rgb(.35f, .62f, .85f)); b.box(V(.02f, .7605f, D + .054f), V(.07f, .002f, .033f), R); for (int i = 0; i < 9; i++) { b.next(); b.use(M_PLASTIC, i == 8 ? rgb(.2f, .7f, .25f) : rgb(.75f, .75f, .73f)); b.box(V(.125f + (i % 3) * .035f, .759f, D + .045f) + R * V(0, .003f, (i / 3 - 1) * .026f), V(.012f, .003f, .008f), R); } }
}
static void buildPiano(Build& b) {
    u32 bk = rgb(.045f, .040f, .040f), in = rgb(.52f, .36f, .20f); const float W = .73f; auto lq = [&](int g = 0) { b.next(); b.use(M_LACQUER, bk, g); };
    for (int s = -1; s <= 1; s += 2) { lq(1); b.grid(V(s * W, .60f, -.12f), V(.018f, .60f, .16f), 1, 2, 1); lq(2); b.box(V(s * W, .66f, .17f), V(.018f, .07f, .13f)); lq(1); b.box(V(s * (W - .02f), .30f, .25f), V(.03f, .29f, .03f)); lq(2); b.box(V(s * (W - .02f), .03f, .16f), V(.035f, .03f, .15f)); }
    lq(); b.grid(V(0, .36f, .028f), V(W - .018f, .24f, .009f), 2, 1, 1); lq(); b.box(V(0, .09f, .028f), V(W - .018f, .03f, .012f)); lq(); b.grid(V(0, .97f, .015f), V(W - .018f, .20f, .009f), 2, 1, 1); lq(); b.grid(V(0, 1.215f, -.115f), V(W + .03f, .014f, .18f), 2, 1, 1); lq(); b.grid(V(0, .625f, .16f), V(W - .02f, .018f, .135f), 2, 1, 1); lq(); b.box(V(0, .735f, .055f), V(W - .02f, .035f, .012f));
    { mat3 R = rotX(-.22f); lq(); b.box(V(0, .85f, .045f), V(.30f, .10f, .006f), R); }
    b.next(); b.use(M_WOOD, in, 1); b.grid(V(0, .60f, -.262f), V(W - .02f, .58f, .008f), 5, 2, 1); for (int i = 0; i < 5; i++) { b.next(); b.use(M_WOOD, tint(in, .9f), 1); b.box(V(-.60f + i * .30f, .60f, -.235f), V(.035f, .58f, .019f)); }
    b.next(); b.use(M_STEEL, rgb(.72f, .54f, .20f)); b.grid(V(0, .25f, -.200f), V(W - .04f, .05f, .010f), 6, 1, 1); b.grid(V(0, 1.08f, -.200f), V(W - .04f, .045f, .010f), 6, 1, 1); for (int i = 0; i < 5; i++) { b.next(); b.box(V(-.62f + i * .31f, .665f, -.200f), V(.013f, .37f, .009f)); }
    for (int i = 0; i < 40; i++) { float x = -.60f + i * .0305f; b.next(); b.use(M_STEEL, i < 12 ? rgb(.70f, .40f, .22f) : rgb(.80f, .80f, .82f)); float k = i < 12 ? .0022f : .0011f; b.box(V(x, .665f, -.183f), V(k, .39f, k)); }
    b.next(); b.use(M_FABRIC, rgb(.55f, .10f, .10f)); b.box(V(0, .80f, -.15f), V(W - .08f, .012f, .012f)); for (int i = 0; i < 26; i++) { b.next(); b.use(M_WOOD, rgb(.85f, .72f, .52f), 1); float x = -.60f + i * .048f; b.box(V(x, .87f, -.115f), V(.004f, .055f, .004f)); b.next(); b.use(M_FABRIC, rgb(.88f, .86f, .80f)); b.box(V(x, .93f, -.127f), V(.0065f, .010f, .018f)); }
    for (int i = 0; i < 52; i++) { float x = -.6115f + i * .02398f; b.next(); b.use(M_PLASTIC, rgb(.94f, .92f, .86f)); b.box(V(x, .656f, .205f), V(.0113f, .012f, .075f)); int k = i % 7; if (i < 51 && (k == 0 || k == 2 || k == 3 || k == 5 || k == 6)) { b.next(); b.use(M_PLASTIC, rgb(.05f, .05f, .05f)); b.box(V(x + .012f, .674f, .178f), V(.0055f, .006f, .048f)); } }
    for (int i = -1; i <= 1; i++) { b.next(); b.use(M_STEEL, rgb(.85f, .66f, .26f)); b.box(V(i * .07f, .045f, .085f), V(.018f, .004f, .055f)); }
}
static void buildVending(Build& b) {
    u32 rd = rgb(.70f, .06f, .08f); const float W = .45f, D = .38f, H = 1.80f; b.use(M_PAINT, rd); for (int s = -1; s <= 1; s += 2) { b.next(); b.sheet([&](float u, float v) { return V(s * W, .08f + v * (H - .08f), s * D * (1 - 2 * u)); }, 4, 8, .005f); }
    b.next(); b.sheet([&](float u, float v) { return V(W * (1 - 2 * u), .08f + v * (H - .08f), -D); }, 4, 8, .005f); b.next(); b.sheet([&](float u, float v) { return V(-W + .005f + u * (2 * W - .01f), H, D - v * 2 * D); }, 4, 4, .005f); b.next(); b.use(M_STEEL, rgb(.35f, .35f, .37f)); b.grid(V(0, .085f, 0), V(W - .006f, .006f, D - .006f), 3, 1, 3);
    for (int i = 0; i < 4; i++) { b.next(); b.use(M_STEEL, rgb(.3f, .3f, .3f)); b.box(V((i & 1 ? 1 : -1) * .38f, .04f, (i & 2 ? 1 : -1) * .31f), V(.03f, .039f, .03f)); }
    b.next(); b.use(M_PAINT, rd); b.grid(V(0, .19f, D - .004f), V(W - .006f, .10f, .004f), 4, 1, 1); b.grid(V(0, H - .06f, D - .004f), V(W - .006f, .053f, .004f), 4, 1, 1); b.grid(V(-W + .03f, 1.01f, D - .004f), V(.024f, .72f, .004f), 1, 5, 1); b.grid(V(W - .13f, 1.01f, D - .004f), V(.124f, .72f, .004f), 2, 5, 1);
    b.next(); b.use(M_GLASS, rgb(.90f, .96f, .95f)); b.grid(V(-.10f, 1.01f, D - .004f), V(.292f, .718f, .004f), 2, 4, 1);
    b.next(); b.use(M_LIGHT, rgb(.95f, .97f, 1.f)); b.box(V(-.10f, H - .115f, .30f), V(.27f, .012f, .02f)); b.next(); b.use(M_LIGHT, rgb(.98f, .95f, .90f)); b.grid(V(0, H - .06f, D + .004f), V(W - .03f, .042f, .004f), 3, 1, 1);
    b.next(); b.use(M_PLASTIC, rgb(.05f, .05f, .05f)); b.box(V(-.10f, .22f, D + .003f), V(.20f, .055f, .003f)); b.next(); b.box(V(W - .13f, 1.30f, D + .008f), V(.085f, .12f, .008f)); b.next(); b.use(M_LIGHT, rgb(.3f, .85f, .4f)); b.box(V(W - .13f, 1.37f, D + .0175f), V(.06f, .02f, .0015f)); for (int i = 0; i < 12; i++) { b.next(); b.use(M_ALU, rgb(.85f, .85f, .86f)); b.box(V(W - .165f + (i % 3) * .035f, 1.31f - (i / 3) * .032f, D + .018f), V(.012f, .011f, .003f)); } b.next(); b.use(M_STEEL, rgb(.7f, .7f, .7f)); b.box(V(W - .13f, 1.10f, D + .006f), V(.05f, .035f, .006f));
    b.next(); b.use(M_PLASTIC, rgb(.82f, .84f, .86f)); b.grid(V(.21f, 1.0f, 0), V(.003f, .72f, D - .05f), 1, 4, 2); static const u32 CC[6] = { rgb(.80f, .08f, .10f), rgb(.10f, .28f, .72f), rgb(.95f, .55f, .08f), rgb(.14f, .55f, .22f), rgb(.88f, .88f, .90f), rgb(.42f, .12f, .50f) };
    for (int r = 0; r < 5; r++) { float y = .36f + r * .27f; b.next(); b.use(M_STEEL, rgb(.72f, .73f, .75f)); b.grid(V(-.115f, y, .02f), V(.318f, .003f, .30f), 3, 1, 2); b.next(); b.use(M_PLASTIC, rgb(.95f, .95f, .92f)); b.box(V(-.115f, y, .326f), V(.318f, .013f, .005f)); for (int c = 0; c < 7; c++) for (int k = 0; k < 2; k++) { b.next(); b.use(M_ALU, CC[(r * 2 + c / 2) % 6]); b.prism(V(-.385f + c * .09f, y + .004f + .0605f, .27f - k * .075f), .032f, .032f, .0605f, 10); } }
    b.next(); b.use(M_STEEL, rgb(.12f, .12f, .13f)); b.prism(V(.0f, .19f, -.12f), .13f, .13f, .09f, 12); b.next(); b.use(M_STEEL, rgb(.7f, .4f, .2f)); b.grid(V(-.22f, .19f, -.12f), V(.012f, .085f, .14f), 1, 1, 2);
}
static void buildWall(Build& b) {
    b.anchor = true; const float L = .215f, H = .075f, D = .051f; int nx = 14, ny = 27; b.use(M_CONCRETE, rgb(.66f, .65f, .62f)); b.next(); b.grid(V(0, .05f, 0), V(nx * L * .5f + .06f, .05f, .12f), 5, 1, 1); b.anchor = false;
    for (int j = 0; j < ny; j++) { bool odd = j & 1; for (int i = 0; i <= nx; i++) { float x0 = (i - nx * .5f - (odd ? .5f : 0)) * L, x1 = x0 + L, lim = nx * L * .5f; x0 = tmax(x0, -lim); x1 = tmin(x1, lim); if (x1 - x0 < .02f) continue; float k = rnd(.92f, 1.06f); b.next(); b.use(M_BRICK, rgb(.62f * k, .40f * k * rnd(.95f, 1.05f), .32f * k)); b.box(V((x0 + x1) / 2, .10f + (j + .5f) * H, 0), V((x1 - x0) / 2, H / 2, D)); } }
}

static u32 g_carCol = 0xffffffff;
static void buildCar(Build& b) {
    static const u32 PAL[7] = { rgb(.55f, .05f, .06f), rgb(.08f, .16f, .36f), rgb(.62f, .63f, .64f), rgb(.10f, .24f, .18f), rgb(.80f, .78f, .72f), rgb(.70f, .50f, .10f), rgb(.12f, .12f, .13f) }; u32 c = PAL[rndi(7)]; g_carCol = c;
    const float belt = .90f, rock = .24f, ax[2] = { 1.36f, -1.32f }, ar = .385f; auto hw = [](float x) { float k = fabsf(x) / 2.25f; return .855f - .13f * powf(k, 4.f); };
    auto beltY = [&](float x) { return x > 1.0f ? lerpf(belt, .70f, smooth(1.0f, 2.25f, x)) : x < -1.4f ? belt + .03f * smooth(-1.4f, -1.9f, x) : belt; };
    // sides: fender, two doors, quarter panel
    float cut[5] = { 2.10f,.98f, -.08f, -1.06f, -2.20f }; int nx[4] = { 11, 6, 6, 11 };
    for (int s = -1; s <= 1; s += 2) for (int p = 0; p < 4; p++) {
        b.next(); b.use(M_PAINT, c); float g = .003f; b.sheet([&](float u, float v) { float x = s > 0 ? lerpf(cut[p + 1] + g, cut[p] - g, u) : lerpf(cut[p] - g, cut[p + 1] + g, u); x = s > 0 ? x : x; float y0 = rock; for (float a : ax) { float d = fabsf(x - a); if (d < ar) y0 = tmax(y0, .31f + sqrtf(ar * ar - d * d)); } float y = lerpf(y0, beltY(x), v), q = (y - .58f) / .36f; float bulge = .985f - .055f * q * q + (y > .60f && y < .64f ? .006f : 0); return V(x, y, s * hw(x) * bulge); }, nx[p], 5, .010f);
        if (p == 1 || p == 2) { b.next(); b.use(M_PLASTIC, rgb(.08f, .08f, .08f)); b.box(V((cut[p] + cut[p + 1]) / 2, .60f, s * .775f), V(.42f, .24f, .012f)); b.next(); b.use(M_STEEL, rgb(.85f, .85f, .86f)); b.box(V(cut[p + 1] + .15f, .78f, s * (hw(cut[p + 1]) * .985f + .010f)), V(.065f, .012f, .010f)); }
    }
    auto side = [&](float x, float y) { float q = (y - .58f) / .36f; return hw(x) * (.985f - .055f * q * q); };
    for (int s = -1; s <= 1; s += 2) {   // lips round the wheels, a rubbing strip along the doors
        for (float a : ax) { b.next(); b.use(M_PLASTIC, rgb(.075f, .075f, .08f)); for (int k = 0; k < 12; k++) { vec3 q[8]; for (int i = 0; i < 8; i++) { float t = lerpf(-.12f, PI + .12f, (k + (i & 1)) / 12.f), r = i & 2 ? ar + .022f : ar - .012f, x = a + cosf(t) * r, y = .31f + sinf(t) * r; q[i] = V(x, y, s * (side(x, y) + (i & 4 ? .024f : .002f))); } b.hexa(q); } }
        for (int p = 1; p < 3; p++) { b.next(); b.use(M_PLASTIC, rgb(.075f, .075f, .08f)); for (int k = 0; k < 4; k++) { vec3 q[8]; for (int i = 0; i < 8; i++) { float x = lerpf(cut[p + 1] + .008f + (p == 2 ? .055f : 0), cut[p] - .008f, (k + (i & 1)) / 4.f), y = i & 2 ? .565f : .505f; q[i] = V(x, y, s * (side(x, y) + (i & 4 ? .026f : .004f))); } b.hexa(q); } }
    }
    // hood, roof, boot lid
    auto top = [&](float x0, float x1, float y0, float y1, float w0, float w1, float crown, int nu, int nv) { b.next(); b.use(M_PAINT, c); b.sheet([&](float u, float v) { float x = lerpf(x0, x1, u), z = (1 - 2 * v), w = lerpf(w0, w1, u); return V(x, lerpf(y0, y1, u) + crown * (1 - z * z) + .02f * sinf(u * PI), z * w); }, nu, nv, .010f); };
    top(1.02f, 2.20f, belt + .005f, .715f, .80f, .715f, .035f, 8, 8); top(-.74f, .40f, 1.375f, 1.355f, .60f, .60f, .035f, 7, 7); top(-2.20f, -1.50f, .930f, .945f, .73f, .79f, .02f, 5, 8);
    auto glass = [&](vec3 a, vec3 e, vec3 f, vec3 d, int nu, int nv, float bow) { b.next(); b.use(M_GLASS, rgb(.72f, .84f, .80f)); vec3 n = norm(cross(e - a, d - a)); b.sheet([&](float u, float v) { vec3 p = mix(mix(a, e, u), mix(d, f, u), v); return p + n * (bow * 4 * u * (1 - u)); }, nu, nv, .005f); };
    glass(V(1.00f, belt + .01f, .76f), V(1.00f, belt + .01f, -.76f), V(.42f, 1.35f, -.58f), V(.42f, 1.35f, .58f), 5, 4, .035f); glass(V(-1.48f, .955f, -.74f), V(-1.48f, .955f, .74f), V(-.76f, 1.37f, .58f), V(-.76f, 1.37f, -.58f), 5, 4, .03f);
    for (int s = -1; s <= 1; s += 2) {
        auto P = [&](float xb, float xt, float k) { return mix(V(xb, belt + .003f, s * .795f), V(xt, 1.355f, s * .605f), k); };
        auto pillar = [&](float xb0, float xb1, float xt0, float xt1) { b.next(); b.use(M_PAINT, c); vec3 q[8]; for (int i = 0; i < 8; i++) { float xb = i & 1 ? xb1 : xb0, xt = i & 1 ? xt1 : xt0; q[i] = P(xb, xt, i & 2 ? 1.f : 0.f) - V(0, 0, i & 4 ? 0 : s * .035f); } b.hexa(q); };
        pillar(.93f, 1.02f, .36f, .43f); pillar(-.115f, -.045f, -.115f, -.045f); pillar(-1.49f, -1.02f, -.76f, -.66f); b.next(); b.use(M_PAINT, c); b.grid(V(-.17f, 1.368f, s * .605f), V(.59f, .018f, .022f), 4, 1, 1);
        for (int w = 0; w < 2; w++) { float b0 = w ? -1.02f : -.045f, b1 = w ? -.115f : .93f, t0 = w ? -.66f : -.045f, t1 = w ? -.115f : .36f; b.next(); b.use(M_GLASS, rgb(.72f, .84f, .80f)); vec3 in = V(0, 0, -s * .012f); auto f = [&](float u, float v) { float q = s > 0 ? u : 1 - u; return P(lerpf(b0, b1, q), lerpf(t0, t1, q), v * .97f) + in; }; b.sheet(f, 3, 2, .004f); }
        b.next(); b.use(M_PAINT, c); b.box(V(.86f, .97f, s * .90f), V(.05f, .055f, .085f)); b.next(); b.use(M_CRT, rgb(.55f, .58f, .6f)); b.box(V(.807f, .97f, s * .905f), V(.003f, .045f, .072f)); b.next(); b.use(M_PLASTIC, rgb(.07f, .07f, .07f)); b.box(V(0, .245f, s * .79f), V(.93f, .035f, .03f));
    }
    // ends
    for (int e = -1; e <= 1; e += 2) {
        b.next(); b.use(M_PLASTIC, c); b.sheet([&](float u, float v) { float z = (1 - 2 * u) * e, y = lerpf(.20f, .53f, v); return V(e * (2.30f - .16f * z * z * z * z - .05f * powf(fabsf(v * 2 - 1), 3.f)), y, z * .80f); }, 8, 3, .008f); b.next(); b.use(M_STEEL, rgb(.4f, .4f, .4f)); b.box(V(e * 2.13f, .40f, 0), V(.03f, .06f, .62f));
        if (e > 0) for (int s = -1; s <= 1; s += 2) {   // lamps that follow the corner: two clear lenses with a lit bowl, an amber end, and a bright frame
            static const float LX[5] = { 2.236f, 2.226f, 2.216f, 2.170f, 2.094f }, LZ[5] = { .420f, .535f, .550f, .668f, .752f };
            for (int k = 0; k < 4; k++) { bool bar = k == 1; auto seg = [&](int m, u32 col, float y0, float y1, float out) { b.next(); b.use(m, col); vec3 q[8]; for (int i = 0; i < 8; i++) { int j = k + (i & 1); float o = i & 4 ? out : -.050f; q[i] = V(LX[j] + o, i & 2 ? y1 : y0, s * (LZ[j] + (i & 4 ? out * .5f : -.030f))); } b.hexa(q); };
                if (bar) seg(M_STEEL, rgb(.80f, .80f, .82f), .560f, .675f, .004f); else seg(M_LIGHT, k == 3 ? rgb(.93f, .48f, .08f) : rgb(.86f, .89f, .93f), .560f, .675f, 0);
                seg(M_STEEL, rgb(.80f, .80f, .82f), .545f, .5595f, .005f); seg(M_PAINT, c, .6755f, .705f, .002f); }
        } else for (int s = -1; s <= 1; s += 2) { b.next(); b.use(M_LIGHT, rgb(.62f, .03f, .03f)); vec3 q[8]; for (int i = 0; i < 8; i++) { float z = i & 1 ? .74f : .42f, y = i & 2 ? (e > 0 ? .69f : .88f) : .545f, x = 2.235f - (z > .6f ? .07f : 0) - (y > .6f && e > 0 ? .035f : 0); q[i] = V(e * (i & 4 ? x : x - .06f), y, s * z); } b.hexa(q); }
        b.next(); if (e > 0) { b.use(M_PLASTIC, rgb(.05f, .05f, .05f)); b.grid(V(2.19f, .615f, 0), V(.012f, .065f, .41f), 1, 1, 4); for (int k = 0; k < 4; k++) { b.next(); b.use(M_STEEL, rgb(.85f, .85f, .87f)); b.box(V(2.206f, .565f + k * .032f, 0), V(.004f, .005f, .40f)); } } else { b.use(M_PAINT, c); b.grid(V(-2.195f, .72f, 0), V(.006f, .175f, .41f), 1, 2, 4); }
        b.next(); b.use(M_ALU, rgb(.92f, .92f, .88f)); b.box(V(e * 2.302f, e > 0 ? .36f : .40f, 0), V(.003f, .055f, .155f));
    }
    for (int k = 0; k < 2; k++) { auto P = [&](float up, float z) { float u = z / 1.5f + .5f; return V(1.00f - .58f * up, .910f + .44f * up, z) + V(.604f, .797f, 0) * (.035f * 4 * u * (1 - u) + .011f); }; b.next(); b.use(M_PLASTIC, rgb(.05f, .05f, .05f)); float z = k ? -.56f : .06f; limb(b, P(.03f, z), P(.09f, z + .25f), .006f, .005f, 6); limb(b, P(.09f, z + .25f), P(.13f, z + .50f), .005f, .004f, 6); }
    // floor, cabin and running gear
    b.next(); b.use(M_STEEL, rgb(.25f, .25f, .26f)); b.grid(V(0, .235f, 0), V(2.10f, .010f, .74f), 8, 1, 4); b.next(); b.grid(V(1.00f, .57f, 0), V(.008f, .325f, .74f), 1, 2, 4); b.next(); b.grid(V(-1.42f, .57f, 0), V(.008f, .325f, .74f), 1, 2, 4); for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) { b.next(); b.grid(V(k ? -1.80f : 1.60f, .50f, s * .60f), V(k ? .36f : .58f, .25f, .006f), 3, 2, 1); }
    b.next(); b.use(M_STEEL, rgb(.46f, .46f, .48f)); b.box(V(1.48f, .50f, 0), V(.27f, .16f, .20f)); b.next(); b.use(M_ALU, rgb(.62f, .62f, .62f)); b.box(V(1.48f, .69f, 0), V(.24f, .035f, .12f)); b.next(); b.use(M_ALU, rgb(.3f, .3f, .3f)); b.grid(V(2.03f, .47f, 0), V(.025f, .19f, .33f), 1, 2, 3); b.next(); b.use(M_PLASTIC, rgb(.08f, .08f, .09f)); b.box(V(1.75f, .62f, .44f), V(.12f, .09f, .09f));
    b.next(); b.use(M_PLASTIC, rgb(.10f, .10f, .11f)); b.box(V(.82f, .79f, 0), V(.17f, .10f, .73f)); for (int s = -1; s <= 1; s += 2) { b.next(); b.use(M_FABRIC, rgb(.20f, .21f, .24f)); b.box(V(.02f, .38f, s * .36f), V(.25f, .135f, .24f)); b.box(V(-.26f, .74f, s * .36f), V(.075f, .30f, .23f), rotZ(.22f)); b.next(); b.box(V(-.345f, 1.09f, s * .36f), V(.04f, .07f, .12f), rotZ(.1f)); } b.next(); b.use(M_FABRIC, rgb(.20f, .21f, .24f)); b.box(V(-.98f, .37f, 0), V(.24f, .125f, .66f)); b.box(V(-1.27f, .72f, 0), V(.08f, .28f, .66f), rotZ(.3f));
    { b.next(); b.use(M_PLASTIC, rgb(.06f, .06f, .06f)); std::vector<V2> o = { { .175f, -.012f }, { .190f, 0 }, { .175f, .012f } }, i = { { .165f, -.012f }, { .160f, 0 }, { .165f, .012f } }; mat3 R = rotZ(1.1f); b.lathe(V(.56f, .90f, .36f), o, i, 12, R); b.box(V(.56f, .90f, .36f), V(.165f, .008f, .02f), R * rotY(PI / 2)); b.prism(V(.66f, .83f, .36f), .018f, .018f, .14f, 6, R); }
    for (int a = 0; a < 2; a++) { b.next(); b.use(M_STEEL, rgb(.2f, .2f, .2f)); b.prism(V(ax[a], .31f, 0), .035f, .035f, .66f, 8, rotX(PI / 2)); for (int s = -1; s <= 1; s += 2) { vec3 w = V(ax[a], .31f, s * .72f); mat3 R = rotX(s * PI / 2); b.next(); b.use(M_RUBBER, rgb(.055f, .055f, .055f)); std::vector<V2> o = { { .20f, -.095f }, { .285f, -.098f }, { .310f, -.075f }, { .312f, .075f }, { .285f, .098f }, { .20f, .095f } }, i = { { .195f, -.07f }, { .23f, -.07f }, { .24f, -.06f }, { .24f, .06f }, { .23f, .07f }, { .195f, .07f } }; b.lathe(w, o, i, 16, R); b.next(); b.use(M_ALU, rgb(.72f, .73f, .75f)); std::vector<V2> ro = { { .197f, -.08f }, { .188f, -.02f }, { .188f, .04f }, { .198f, .088f } }, ri = { { .185f, -.08f }, { .178f, -.02f }, { .178f, .04f }, { .188f, .088f } }; b.lathe(w, ro, ri, 16, R); for (int k = 0; k < 5; k++) b.box(w + R * (rotY(k * TAU / 5) * V(.105f, .055f, 0)), V(.082f, .012f, .026f), R * rotY(k * TAU / 5)); b.prism(w + R * V(0, .05f, 0), .045f, .038f, .022f, 10, R); } }
    b.next(); b.use(M_STEEL, rgb(.35f, .30f, .27f)); b.prism(V(-1.0f, .195f, .30f), .028f, .028f, 1.05f, 8, rotZ(PI / 2)); b.next(); b.box(V(-1.75f, .20f, .30f), V(.24f, .055f, .11f)); b.next(); b.use(M_RUBBER, rgb(.06f, .06f, .06f)); b.prism(V(-1.80f, .30f, -.18f), .27f, .27f, .055f, 14);
}

static void buildHouse(Build& b) {
    const float U = 1.2f, SH = 2.6f, FY = .20f; const int NX = 8, NZ = 6; const float LX = NX * U / 2, LZ = NZ * U / 2; u32 side[3] = { rgb(.70f, .76f, .78f), rgb(.86f, .80f, .62f), rgb(.60f, .68f, .56f) }, sc = side[rndi(3)], trim = rgb(.93f, .93f, .91f), dry = rgb(.90f, .88f, .83f), stud = rgb(.80f, .64f, .43f);
    b.anchor = true; b.use(M_CONCRETE, rgb(.70f, .69f, .66f)); for (int i = 0; i < NX; i++) for (int k = 0; k < NZ; k++) { b.next(); b.box(V(-LX + (i + .5f) * U, FY / 2, -LZ + (k + .5f) * U), V(U / 2 + (i == 0 || i == NX - 1 ? .03f : 0), FY / 2, U / 2 + (k == 0 || k == NZ - 1 ? .03f : 0))); } b.anchor = false;
    // one wall: a grid of 1.2 m bays, four rows of siding outside, two of plasterboard inside, studs between. op(col): 0 solid, 1 window, 2 door
    auto wall = [&](Xf T, int cols, float y0, bool ext, std::function<int(int)> op) {
        b.T = T; bool alongX = fabsf(T.R.r[0].x) > .5f; int g = alongX ? 0 : 2; const float sd = .045f; float L = cols * U / 2; float top = y0 + SH - .20f, h = top - y0;
        b.next(); b.use(M_WOOD, stud, g); for (int c = 0; c < cols; c++) { if (op(c) != 2) b.box(V(-L + (c + .5f) * U, y0 + .02f, 0), V(U / 2, .02f, sd)); b.box(V(-L + (c + .5f) * U, top - .02f, 0), V(U / 2, .02f, sd)); }
        for (int c = 0; c <= cols; c++) { b.next(); b.use(M_WOOD, tint(stud, rnd(.85f, 1.1f)), 1); float x = clampf(-L + c * U, -L + .02f, L - .02f); b.box(V(x, y0 + h / 2, 0), V(.02f, h / 2 - .04f, sd)); if (c < cols && op(c) == 0) { b.next(); b.box(V(-L + (c + .5f) * U, y0 + h / 2, 0), V(.02f, h / 2 - .04f, sd)); } }
        float rh = SH / 4; for (int c = 0; c < cols; c++) {
            int o = op(c); float x = -L + (c + .5f) * U; for (int r = 0; r < 4; r++) { bool open = (o == 1 && (r == 1 || r == 2)) || (o == 2 && r < 3); if (open) continue; if (ext) { b.next(); b.use(M_SIDING, sc, g); b.box(V(x, y0 + (r + .5f) * rh, sd + .010f), V(U / 2, rh / 2, .010f)); } else { b.next(); b.use(M_PLASTER, dry); if (y0 + (r + 1) * rh <= top + .3f) b.box(V(x, tmin(y0 + (r + .5f) * rh, top - .10f) , sd + .007f), V(U / 2, r == 3 ? rh / 2 - .10f : rh / 2, .007f)); } b.next(); b.use(M_PLASTER, dry); b.box(V(x, r == 3 ? y0 + 3 * rh + (rh - .20f) / 2 : y0 + (r + .5f) * rh, -sd - .007f), V(U / 2, r == 3 ? (rh - .20f) / 2 : rh / 2, .007f)); }
            if (o == 1) { float y1 = y0 + rh, y2 = y0 + 3 * rh, cy = (y1 + y2) / 2, hh = (y2 - y1) / 2; b.use(M_WOOD, trim, 1); for (int s = -1; s <= 1; s += 2) { b.next(); b.grain = 1; b.box(V(x + s * (U / 2 - .045f), cy, .012f), V(.027f, hh - .001f, sd + .03f)); b.next(); b.grain = (u8)g; b.box(V(x, cy + s * (hh - .025f), .012f), V(U / 2 - .072f, .025f, sd + .03f)); } b.next(); b.grain = (u8)g; b.box(V(x, cy, 0), V(U / 2 - .072f, .018f, .02f)); for (int s = -1; s <= 1; s += 2) { b.next(); b.use(M_GLASS, rgb(.88f, .95f, .93f)); b.box(V(x, cy + s * ((hh - .05f + .018f) / 2), 0), V(U / 2 - .072f, (hh - .05f - .018f) / 2, .003f)); } }
            if (o == 2) { float y2 = y0 + 3 * rh; b.use(M_WOOD, trim, 1); for (int s = -1; s <= 1; s += 2) { b.next(); b.box(V(x + s * (U / 2 - .045f), (y0 + y2) / 2, .008f), V(.027f, (y2 - y0) / 2 - .001f, sd + .022f)); } if (ext) { b.next(); b.use(M_LACQUER, rgb(.42f, .10f, .09f), 1); b.grid(V(x, y0 + (y2 - y0) / 2, .02f), V(U / 2 - .074f, (y2 - y0) / 2 - .01f, .022f), 2, 3, 1); b.next(); b.use(M_STEEL, rgb(.85f, .70f, .35f)); b.prism(V(x + .42f, y0 + .95f, .06f), .028f, .024f, .02f, 10, rotX(PI / 2)); } }
        } b.T = X(V(0, 0, 0));
    };
    for (int f = 0; f < 2; f++) {
        float y0 = FY + f * SH; float in = .055f + .010f; wall(X(ident(), V(0, y0 * 0, LZ - in)), NX, y0, true, [&](int c) { return f == 0 && c == 4 ? 2 : (c == 1 || c == 2 || c == 6 || (f == 1 && c == 4)) ? 1 : 0; }); wall(X(rotY(PI), V(0, 0, -LZ + in)), NX, y0, true, [&](int c) { return c == 1 || c == 5 || c == 6 ? 1 : 0; });
        wall(X(rotY(PI / 2), V(LX - in, 0, 0)), NZ, y0, true, [&](int c) { return c == 1 || c == 4 ? 1 : 0; }); wall(X(rotY(-PI / 2), V(-LX + in, 0, 0)), NZ, y0, true, [&](int c) { return c == 2 ? 1 : 0; });
        float sk = (LZ - .126f) / LZ; wall(X(rotY(PI / 2) * M3(V(sk, 0, 0), V(0, 1, 0), V(0, 0, 1)), V(f ? -U : U, 0, 0)), NZ, y0, false, [&](int c) { return c == 2 ? 2 : 0; }); for (int c = 0; c < 4; c++) { float sx = c & 1 ? 1.f : -1.f, sz = c & 2 ? 1.f : -1.f; for (int k = 0; k < 2; k++) { b.next(); b.use(M_WOOD, trim, 1); float yc = y0 + (k + .5f) * SH / 2; b.box(V(sx * (LX + .010f), yc, sz * (LZ - .050f)), V(.010f, SH / 4, .070f)); b.box(V(sx * (LX - .060f), yc, sz * (LZ + .010f)), V(.060f, SH / 4, .010f)); } }
        // floor boards, then the ceiling joists with plasterboard under them
        for (int i = 0; i < NX; i++) for (int k = 0; k < NZ; k++) { bool well = f == 1 && i < 3 && k == 0; if (well) continue; b.next(); b.use(M_FLOOR, tint(rgb(.62f, .42f, .25f), rnd(.9f, 1.08f)), 0); float ex = LX - .024f, ez = LZ - .024f, xa = tmax(-LX + i * U, -ex), xb = tmin(-LX + (i + 1) * U, ex), za = tmax(-LZ + k * U, -ez), zb = tmin(-LZ + (k + 1) * U, ez); b.box(V((xa + xb) / 2, y0 - (f ? .012f : -.009f), (za + zb) / 2), V((xb - xa) / 2, .009f, (zb - za) / 2)); }
        float jy = y0 + SH - .11f; for (int i = 0; i <= NX * 2; i++) { float x = clampf(-LX + i * U / 2, -LX + .045f, LX - .045f); for (int k = 0; k < 2; k++) { if (f == 0 && k == 0 && i > 0 && i < 6) { b.next(); b.use(M_WOOD, stud, 2); b.box(V(x, jy, -LZ / 2 + .55f), V(.02f, .088f, LZ / 2 - .62f)); continue; } b.next(); b.use(M_WOOD, tint(stud, rnd(.88f, 1.08f)), 2); b.box(V(x, jy, (k ? 1 : -1) * (LZ / 2 - .005f)), V(.02f, .088f, LZ / 2 - .012f)); } }
        for (int i = 0; i < NX; i++) for (int k = 0; k < NZ; k++) { if (f == 0 && i < 3 && k == 0) continue; b.next(); b.use(M_PLASTER, rgb(.93f, .92f, .90f)); b.box(V(-LX + (i + .5f) * U, jy - .096f, -LZ + (k + .5f) * U), V(U / 2 - (i == 0 || i == NX - 1 ? .06f : 0), .007f, U / 2 - (k == 0 || k == NZ - 1 ? .06f : 0))); }
    }
    // stairs
    for (int i = 0; i < 12; i++) { float x = -LX + 3.45f - i * .245f, y = FY + .02f + (i + 1) * .205f; b.next(); b.use(M_FLOOR, rgb(.55f, .36f, .20f), 2); b.box(V(x, y, -LZ + .62f), V(.14f, .018f, .46f)); b.next(); b.use(M_WOOD, trim, 2); b.box(V(x + .115f, y - .11f, -LZ + .62f), V(.009f, .092f, .46f)); } for (int s = -1; s <= 1; s += 2) { b.next(); b.use(M_WOOD, stud, 0); for (int k = 0; k < 6; k++) { float x0 = -LX + 3.45f - k * .49f; vec3 q[8]; for (int i = 0; i < 8; i++) { float x = i & 1 ? x0 + .10f : x0 - .39f; float y = FY + (-LX + 3.45f + .10f - x) / .245f * .205f; q[i] = V(x, tmax(FY + .019f, y + (i & 2 ? .19f : -.06f)), -LZ + .62f + s * .48f + (i & 4 ? .018f : -.018f)); } b.hexa(q); } }
    // roof
    { float y0 = FY + 2 * SH - .02f, rise = 2.75f, run = LZ + .42f, len_ = sqrtf(rise * rise + run * run), ang = atan2f(rise, run); for (int s = -1; s <= 1; s += 2) { mat3 R = s > 0 ? rotX(ang) : rotX(-ang); float yr = y0 + rise + .02f; auto at = [&](float d, float o) { return V(0, yr, 0) + R * V(0, o, s * d); };
            for (int i = 0; i <= NX; i++) { b.next(); b.use(M_WOOD, tint(stud, rnd(.88f, 1.08f)), 2); vec3 c = at(len_ / 2, -.09f); c.x = clampf(-LX + i * U, -LX + .10f, LX - .10f); b.box(c, V(.02f, .07f, len_ / 2 - .02f), R); }
            int rows = 5; float rw = len_ / rows; for (int i = -0; i < NX + 1; i++) for (int r = 0; r < rows; r++) { float w = (NX * U + .5f) / (NX + 1); vec3 c = at((r + .5f) * rw, -.010f); c.x = -LX - .25f + (i + .5f) * w; b.next(); b.use(M_WOOD, rgb(.70f, .55f, .36f), 0); b.box(c, V(w / 2, .010f, rw / 2), R); c = at((r + .5f) * rw, .006f); c.x = -LX - .25f + (i + .5f) * w; b.next(); b.use(M_SHINGLE, tint(rgb(.27f, .26f, .27f), rnd(.9f, 1.1f))); b.box(c, V(w / 2, .006f, rw / 2), R); }
            for (int e = -1; e <= 1; e += 2) { b.next(); b.use(M_WOOD, trim, 2); vec3 c = at(len_ / 2, -.075f); c.x = e * (LX + .25f); b.box(c, V(.012f, .08f, len_ / 2), R); } b.next(); b.use(M_WOOD, trim, 0); vec3 c = at(len_ - .005f, -.09f); b.grid(c, V(LX + .23f, .06f, .012f), 4, 1, 1); }
        b.next(); b.use(M_WOOD, stud, 0); b.grid(V(0, y0 + rise - .10f, 0), V(LX - .03f, .09f, .019f), 4, 1, 1);
        for (int e = -1; e <= 1; e += 2) for (int k = 0; k < NZ; k++) { float z0 = -LZ + k * U, z1 = z0 + U; auto H = [&](float z) { return y0 + tmax(.03f, rise * (1 - fabsf(z) / run) - .19f); }; for (int o = 0; o < 2; o++) { vec3 q[8]; float x = e * (LX - (o ? .065f : .010f)), t = o ? .03f : .010f; for (int i = 0; i < 8; i++) { float z = i & 4 ? z1 : z0; q[i] = V(x + (i & 1 ? t : -t), i & 2 ? H(z) : y0 - .02f, z); } b.next(); if (o) { b.use(M_WOOD, stud, 1); } else b.use(M_SIDING, sc, 2); b.hexa(q); } } }
    // chimney on the east side
    { float x = LX + .36f; for (int j = 0; j < 22; j++) for (int k = 0; k < 4; k++) { b.anchor = j == 0; b.next(); float q = rnd(.95f, 1.03f); b.use(M_BRICK, rgb(.60f * q, .39f * q, .32f * q)); bool odd = j & 1; vec3 c, h; const float w = .30f, t = .10f; float y = (j + .5f) * .40f; if (k < 2) { c = V(x, y, (k ? 1 : -1) * (w)); h = V(odd ? w + t : w - t, .20f, t); } else { c = V(x + (k == 2 ? -1 : 1) * w, y, 0); h = V(t, .20f, odd ? w - t : w + t); } if (k < 2) h.x = odd ? w + t : w - t; b.box(c, h); } b.anchor = false; }
    // porch
    { b.anchor = true; b.next(); b.use(M_CONCRETE, rgb(.68f, .67f, .64f)); b.box(V(.6f, .08f, LZ + .75f), V(1.3f, .08f, .70f)); b.anchor = false; for (int s = -1; s <= 1; s += 2) { b.next(); b.use(M_WOOD, trim, 1); b.box(V(.6f + s * 1.1f, 1.30f, LZ + 1.28f), V(.055f, 1.14f, .055f)); } mat3 R = rotX(.22f); for (int i = 0; i < 3; i++) { b.next(); b.use(M_SHINGLE, rgb(.27f, .26f, .27f)); b.box(V(-.35f + i * .95f, 2.60f, LZ + .72f), V(.475f, .03f, .78f), R); } b.next(); b.use(M_WOOD, trim, 0); b.box(V(.6f, 2.40f, LZ + 1.28f), V(1.25f, .055f, .05f)); }
    // furniture
    float y = FY + .018f; auto part = [&](int m, u32 c, vec3 p, vec3 h, int g = 0) { b.next(); b.use(m, c, g); b.box(p, h); }; auto fur = [&](int grp) { b.group = grp; };
    // cupboards, beds and baths are hollow: six panels (or five, open at the top)
    auto shell = [&](int m, u32 c, vec3 p, vec3 h, float t, int g = 0, bool lid = true) { b.next(); b.use(m, c, g); for (int s = -1; s <= 1; s += 2) { if (s < 0 || lid) b.box(p + V(0, s * (h.y - t), 0), V(h.x, t, h.z)); float y0 = lid ? 0 : t, hy = h.y - (lid ? 2 * t : t); b.box(p + V(s * (h.x - t), y0, 0), V(t, hy, h.z)); b.box(p + V(0, y0, s * (h.z - t)), V(h.x - 2 * t, hy, t)); } };
    fur(1); u32 so = rgb(.30f, .36f, .42f); part(M_FABRIC, so, V(-3.2f, y + .22f, 2.55f), V(.95f, .22f, .40f)); part(M_FABRIC, so, V(-3.2f, y + .60f, 2.86f), V(.95f, .19f, .11f)); for (int s = -1; s <= 1; s += 2) part(M_FABRIC, so, V(-3.2f + s * 1.04f, y + .32f, 2.58f), V(.10f, .32f, .38f));
    fur(2); part(M_WOOD, rgb(.45f, .28f, .15f), V(-3.2f, y + .42f, 1.4f), V(.60f, .02f, .32f), 0); for (int i = 0; i < 4; i++) part(M_WOOD, rgb(.40f, .25f, .13f), V(-3.2f + (i & 1 ? .54f : -.54f), y + .20f, 1.4f + (i & 2 ? .26f : -.26f)), V(.025f, .20f, .025f), 1);
    fur(3); part(M_CERAMIC, rgb(.35f, .55f, .60f), V(-3.2f, y + .56f, 1.4f), V(.05f, .12f, .05f)); fur(4); part(M_PLASTIC, rgb(.05f, .05f, .05f), V(-3.2f, y + .95f, -1.6f), V(.62f, .36f, .02f)); part(M_CRT, rgb(.02f, .02f, .03f), V(-3.2f, y + .95f, -1.576f), V(.60f, .34f, .004f)); shell(M_WOOD, rgb(.35f, .22f, .13f), V(-3.2f, y + .29f, -1.6f), V(.80f, .29f, .20f), .010f, 0);
    fur(5); shell(M_PAINT, rgb(.90f, .90f, .90f), V(4.25f, y + .60f, -2.9f), V(.35f, .60f, .33f), .002f); shell(M_PAINT, rgb(.90f, .90f, .90f), V(4.25f, y + 1.47f, -2.9f), V(.35f, .265f, .33f), .002f); fur(6); for (int i = 0; i < 3; i++) { shell(M_LACQUER, rgb(.86f, .85f, .80f), V(2.0f + i * .62f, y + .43f, -3.12f), V(.30f, .43f, .28f), .009f, 1); part(M_CONCRETE, rgb(.24f, .24f, .26f), V(2.0f + i * .62f, y + .88f, -3.12f), V(.31f, .02f, .30f)); }
    fur(7); part(M_WOOD, rgb(.60f, .42f, .25f), V(3.1f, y + .74f, 1.3f), V(.70f, .022f, .45f), 0); for (int i = 0; i < 4; i++) part(M_WOOD, rgb(.55f, .38f, .22f), V(3.1f + (i & 1 ? .62f : -.62f), y + .36f, 1.3f + (i & 2 ? .38f : -.38f)), V(.035f, .36f, .035f), 1);
    for (int i = 0; i < 5; i++) { fur(8 + i); part(M_CERAMIC, rgb(.95f, .95f, .93f), V(2.7f + (i % 3) * .4f, y + .775f, 1.15f + (i / 3) * .35f), V(.10f, .011f, .10f)); }
    float y2 = FY + SH; for (int s = 0; s < 2; s++) { float x = s ? 2.4f : -3.4f; fur(20 + s); shell(M_WOOD, rgb(.50f, .33f, .19f), V(x, y2 + .20f, 2.0f), V(.80f, .12f, 1.05f), .011f, 2); shell(M_FABRIC, s ? rgb(.62f, .30f, .32f) : rgb(.35f, .45f, .62f), V(x, y2 + .44f, 2.0f), V(.77f, .115f, 1.0f), .012f); part(M_WOOD, rgb(.50f, .33f, .19f), V(x, y2 + .60f, 3.08f), V(.80f, .50f, .03f), 0); part(M_FABRIC, rgb(.94f, .93f, .90f), V(x, y2 + .60f, 2.72f), V(.55f, .06f, .20f)); }
    fur(22); shell(M_CERAMIC, rgb(.96f, .96f, .95f), V(3.9f, y2 + .28f, -2.7f), V(.75f, .27f, .38f), .010f, 0, false); fur(23); shell(M_LACQUER, rgb(.45f, .28f, .16f), V(1.2f, y2 + .95f, -3.05f), V(.55f, .94f, .28f), .009f, 1); b.group = 0;
}

#include "objects2.h"
#include "objects3.h"
#include "objects4.h"

enum { O_BOTTLE, O_MELON, O_PLATES, O_GNOME, O_POT, O_TOWER, O_CRATE, O_GUITAR, O_DOOR, O_FISH, O_TV, O_MATS, O_COOLER, O_TOILET, O_PC, O_COPIER, O_DUMMY, O_WASHER, O_PIANO, O_ARCADE, O_VENDING, O_HYDRANT, O_BOOTH, O_WALL, O_GREEN, O_CAR, O_CAMPER, O_HOUSE,
    O_APPLES, O_BANANAS, O_COCO, O_PINE, O_PUMPKIN, O_STAND, O_MIRROR, O_CHINA, O_TOASTER, O_BLENDER, O_MICRO, O_STOVE, O_FRIDGE, O_BOOM, O_XYLO, O_DRUMS, O_CHAIR, O_SHELF, O_CLOCK, O_CANS, O_PINATA, O_MAILBOX,
    O_DOG, O_TENT, O_DOLL, O_OUTHOUSE, O_CABIN, O_CART, O_BIKE, O_MOPED, O_PICKUP, O_ICE, O_BUS, O_DOMINO, NOBJ };   // saves know objects by these numbers: only ever add at the end
static const u8 OLD_OBJ[13] = { O_BOTTLE, O_PLATES, O_POT, O_CRATE, O_DOOR, O_TV, O_TOILET, O_COPIER, O_PIANO, O_VENDING, O_WALL, O_CAR, O_HOUSE };   // the first release's numbering, for its save files
// goal: share of all surface that has to be torn open for a wreck. mat: what it lands with. ph, pr: height and radius of the shop photo.
struct ObjDef { const char* name; int unlock, pay; void (*build)(Build&); vec3 half; float goal; int mat; float ph, pr; const char* note; };
static const ObjDef OBJ[NOBJ] = {
    { "Glass bottle",     0,     5,     buildBottle,  { .04f, .27f, .04f },   .16f, M_GLASS,   .135f, .145f, "Empty. You checked." },
    { "Watermelon",       10,    8,     buildMelon,   { .20f, .29f, .15f },   .42f, M_MELON,   .140f, .200f, "Ripe. Thump it and find out." },
    { "Dinner plates",    20,    14,    buildPlates,  { .14f, .08f, .14f },   .14f, M_CERAMIC, .035f, .150f, "Seven of them. Nobody's coming over." },
    { "Garden gnome",     32,    18,    buildGnome,   { .12f, .43f, .13f },   .30f, M_CERAMIC, .205f, .235f, "He saw you coming and kept smiling." },
    { "Flower pot",       45,    22,    buildPot,     { .15f, .45f, .15f },   .30f, M_CERAMIC, .220f, .240f, "Terracotta. The geranium has seen things." },
    { "Champagne tower",  65,    29,    buildTower,   { .20f, .49f, .20f },   .15f, M_GLASS,   .225f, .270f, "Ten glasses, poured by a professional." },
    { "Bottle crate",     90,    36,    buildCrate,   { .316f, .622f, .316f },   .15f, M_WOOD,    .300f, .420f, "Nailed pine with four bottles inside." },
    { "Acoustic guitar",  130,   48,    buildGuitar,  { .21f, 1.18f, .28f },  .20f, M_WOOD,    .580f, .600f, "Someone was about to play that song again." },
    { "Patio door",       170,   60,    buildDoor,    { .58f, 2.2f, .25f },   .16f, M_WOOD,    1.10f, 1.15f, "Two square meters of glass." },
    { "Fish tank",        240,   80,    buildFish,    { .36f, .97f, .20f },   .12f, M_WOOD,    .480f, .580f, "Thirty liters. The fish moved out last week." },
    { "Old TV",           320,   100,   buildTV,      { .32f, .90f, .25f },   .12f, M_WOOD,    .420f, .560f, "The tube is under vacuum." },
    { "Straw mats",       380,   115,   buildMats,    { .62f, 1.02f, .18f },  .16f, M_WOOD,    .510f, .680f, "Rolled, soaked and pegged up. Bring the katana." },
    { "Water cooler",     450,   135,   buildCooler,  { .24f, 1.39f, .16f },  .16f, M_PLASTIC, .690f, .730f, "The office gossip ends here." },
    { "Toilet",           550,   160,   buildToilet,  { .22f, .80f, .36f },   .50f, M_WOOD,    .400f, .500f, "Full tank." },
    { "Gaming PC",        700,   205,   buildPC,      { .67f, 1.27f, .33f },  .16f, M_WOOD,    .720f, .760f, "Updating. Do not turn off." },
    { "Office copier",    900,   260,   buildPrinter, { .30f, .85f, .36f },   .22f, M_WOOD,    .425f, .560f, "PC LOAD LETTER." },
    { "Crash test dummy", 1150,  320,   buildDummy,   { .32f, 1.76f, .25f },  .32f, M_PLASTIC, .880f, .920f, "This is the job he trained for." },
    { "Washing machine",  1450,  390,   buildWasher,  { .31f, .88f, .34f },   .17f, M_PAINT,   .440f, .560f, "Mid-cycle. There's a concrete block in there." },
    { "Upright piano",    1800,  480,   buildPiano,   { .77f, 1.24f, .31f },  .25f, M_WOOD,    .620f, .920f, "Every string is still tuned. For now." },
    { "Arcade machine",   2600,  680,   buildArcade,  { .33f, 1.83f, .43f },  .18f, M_WOOD,    .910f, 1.00f, "Three lives left. It has one." },
    { "Vending machine",  3600,  900,   buildVending, { .46f, 1.81f, .40f },  .13f, M_WOOD,    .905f, 1.05f, "Ate your dollar in March." },
    { "Fire hydrant",     4300,  1050,  buildHydrant, { .30f, .77f, .30f },   .17f, M_CONCRETE, .380f, .450f, "Cast iron, and still connected." },
    { "Phone booth",      5000,  1200,  buildBooth,   { .48f, 2.42f, .48f },  .13f, M_PAINT,   1.20f, 1.30f, "It's for you." },
    { "Brick wall",       6000,  1400,  buildWall,    { 1.57f, 2.13f, .13f }, .45f, M_WOOD,    1.06f, 1.55f, "380 bricks, real mortar." },
    { "Greenhouse",       8000,  1900,  buildGreen,   { 1.39f, 2.40f, 1.09f }, .12f, M_GLASS,  1.15f, 1.75f, "People in these shouldn't. You can." },
    { "Sedan",            11000, 2800,  buildCar,     { 2.33f, 1.42f, .95f }, .12f, M_WOOD,    .710f, 1.85f, "It won't need its inspection." },
    { "Camper",           20000, 5200,  buildCamper,  { 2.97f, 2.40f, 1.24f }, .07f, M_PAINT,  1.15f, 2.35f, "Sleeps two. Slept." },
    { "House",            45000, 16000, buildHouse,   { 5.7f, 8.5f, 5.3f },   .28f, M_WOOD,    4.25f, 6.40f, "Two floors, furnished, up to code." },
    { "Crate of apples",  18,   10,    buildApples,  { .22f, .18f, .18f },   .09f, M_WOOD,    .080f, .250f, "Eighteen of them. That keeps a lot of doctors away." },
    { "Bananas",          26,    16,    buildBananas, { .15f, .12f, .10f },   .30f, M_FRUIT,   .050f, .150f, "Ripe until yesterday." },
    { "Coconuts",         55,    25,    buildCoco,    { .15f, .13f, .16f },   .24f, M_WOOD,    .060f, .165f, "Three hard heads, full of water." },
    { "Pineapple",        40,    20,    buildPine,    { .10f, .37f, .10f },   .30f, M_FRUIT,   .180f, .205f, "Wears a crown. Won't help." },
    { "Pumpkin",          75,    32,    buildPumpkin, { .19f, .28f, .19f },   .28f, M_FRUIT,   .125f, .205f, "Never got its face." },
    { "Fruit stand",      1300,  355,   buildStand,   { .90f, 2.45f, .50f },  .16f, M_WOOD,    1.18f, 1.45f, "Ninety-six pieces of fruit. No refunds." },
    { "Standing mirror",  110,   42,    buildMirror,  { .40f, 1.65f, .22f },  .20f, M_WOOD,    .820f, .900f, "Seven years, starting now." },
    { "China cabinet",    2200,  590,   buildChina,   { .55f, 2.05f, .24f },  .14f, M_WOOD,    1.02f, 1.10f, "Grandmother's. She never let anyone touch it." },
    { "Toaster",          60,    27,    buildToaster, { .18f, .21f, .09f },   .16f, M_STEEL,   .100f, .185f, "Burns one side. Every time." },
    { "Blender",          100,   40,    buildBlender, { .11f, .41f, .11f },   .20f, M_PLASTIC, .200f, .240f, "Strawberry. The lid was never tight." },
    { "Microwave",        280,   90,    buildMicro,   { .26f, .31f, .22f },   .15f, M_PAINT,   .155f, .300f, "Your lunch is still in there. So is his fish." },
    { "Stove",            1000,  285,   buildStove,   { .31f, 1.10f, .37f },  .12f, M_PAINT,   .550f, .680f, "Soup's on." },
    { "Fridge",           1700,  450,   buildFridge,  { .36f, 1.77f, .40f },  .12f, M_PAINT,   .880f, .980f, "Fully stocked. The light does go off." },
    { "Boombox",          200,   68,    buildBoom,    { .32f, .54f, .10f },   .18f, M_PLASTIC, .230f, .360f, "Twelve D batteries and one mixtape." },
    { "Xylophone",        650,   190,   buildXylo,    { .70f, .87f, .29f },   .17f, M_WOOD,    .480f, .740f, "Twenty bars, all in tune." },
    { "Drum kit",         1250,  340,   buildDrums,   { 1.02f, 1.28f, .72f }, .15f, M_WOOD,    .600f, 1.12f, "Finally, a reason to hit it harder." },
    { "Wooden chair",     75,    32,    buildChair,   { .22f, .94f, .27f },   .22f, M_WOOD,    .470f, .540f, "Wobbles. Not for long." },
    { "Bookshelf",        800,   235,   buildShelf,   { .46f, 1.91f, .16f },  .13f, M_WOOD,    .950f, 1.02f, "Mostly manuals." },
    { "Grandfather clock", 1600, 420,   buildClock,   { .23f, 2.08f, .15f },  .22f, M_WOOD,    1.04f, 1.10f, "Kill some time." },
    { "Can pyramid",      28,    17,    buildCans,    { .31f, 1.11f, .17f },  .16f, M_WOOD,    .560f, .620f, "Ten cans, shaken." },
    { "Pinata",           85,    34,    buildPinata,  { .54f, 2.05f, .60f },  .22f, M_PLASTER, 1.06f, 1.12f, "It isn't your birthday. Go ahead." },
    { "Mailbox",          150,   52,    buildMailbox, { .20f, 1.33f, .33f },  .14f, M_WOOD,    .670f, .750f, "Seven bills. Not technically yours." },
    { "Doghouse",         350,   108,   buildDog,     { .46f, .96f, .72f },   .18f, M_WOOD,    .440f, .720f, "Rex lives indoors now." },
    { "Tent",             500,   145,   buildTent,    { .90f, 1.23f, 1.78f }, .075f, M_FABRIC,  .560f, 1.35f, "Sleeps two, if they like each other." },
    { "Dollhouse",        950,   275,   buildDoll,    { .50f, .87f, .25f },   .42f, M_WOOD,    .410f, .600f, "Practice for the real one." },
    { "Outhouse",         2400,  640,   buildOuthouse, { .66f, 2.20f, .72f }, .20f, M_WOOD,    1.08f, 1.22f, "Occupied? Knock hard." },
    { "Log cabin",        26000, 7600,  buildCabin,   { 2.75f, 4.00f, 2.05f }, .22f, M_WOOD,   1.75f, 3.10f, "Forty logs, one stove, no neighbors." },
    { "Shopping cart",    220,   72,    buildCart,    { .60f, 1.07f, .29f },  .12f, M_STEEL,   .530f, .680f, "The one with the bad wheel." },
    { "Bicycle",          420,   122,   buildBike,    { .88f, 1.00f, .33f },  .36f, M_STEEL,   .500f, .860f, "Not locked to anything." },
    { "Moped",            2000,  530,   buildMoped,   { 1.00f, 1.36f, .34f }, .13f, M_PAINT,   .660f, 1.02f, "Fifty cc of freedom." },
    { "Pickup",           14000, 3700,  buildPickup,  { 2.56f, 1.73f, 1.12f }, .085f, M_PAINT,  .860f, 2.05f, "Hauled everything else here." },
    { "Ice cream truck",  17000, 4600,  buildIce,     { 2.54f, 3.55f, 1.48f }, .09f, M_PAINT,  1.72f, 2.35f, "You know the tune. Make it stop." },
    { "School bus",       32000, 9500,  buildBus,     { 4.10f, 2.92f, 1.28f }, .065f, M_PAINT,  1.45f, 3.25f, "No more pencils, no more books." },
    { "Domino run",       600,   70,    buildDomino,  { DOM_R, DOM_H, DOM_R }, .16f, M_PLASTIC, .100f, 1.62f, "Two hundred of them. The longer the chain, the more each one pays." },
};
static_assert(NOBJ <= 64, "owned objects are bits of one number");

// Collections: what belongs together, cheapest first. Wreck one of each and the set pays out once more.
enum { NCOLL = 10 };
struct CollDef { const char* name; const char* note; std::vector<int> has; };
static const CollDef COLL[NCOLL] = {
    { "Fruits",        "Soft targets.",                              { O_MELON, O_APPLES, O_BANANAS, O_PINE, O_COCO, O_PUMPKIN, O_STAND } },
    { "Glassware",     "Everything they told you not to drop.",      { O_BOTTLE, O_PLATES, O_TOWER, O_CRATE, O_MIRROR, O_DOOR, O_FISH, O_CHINA } },
    { "Appliances",    "Out of warranty as of today.",               { O_TOASTER, O_BLENDER, O_MICRO, O_COOLER, O_STOVE, O_WASHER, O_FRIDGE } },
    { "Electronics",   "Have you tried turning it off?",             { O_TV, O_PC, O_COPIER, O_ARCADE, O_VENDING } },
    { "Music",         "One last song.",                             { O_GUITAR, O_BOOM, O_XYLO, O_DRUMS, O_PIANO } },
    { "Furniture",     "No tools required for disassembly.",         { O_CHAIR, O_TOILET, O_SHELF, O_CLOCK } },
    { "Targets",       "They were built for this.",                  { O_CANS, O_PINATA, O_MATS, O_DOMINO, O_DUMMY, O_WALL } },
    { "Yard & street", "The neighbors will talk.",                   { O_GNOME, O_POT, O_MAILBOX, O_HYDRANT, O_BOOTH, O_GREEN } },
    { "Vehicles",      "They're parked legally. That won't help.",   { O_CART, O_BIKE, O_MOPED, O_CAR, O_PICKUP, O_ICE, O_BUS } },
    { "Homes",         "From four paws to four bedrooms.",           { O_DOG, O_TENT, O_DOLL, O_OUTHOUSE, O_CAMPER, O_CABIN, O_HOUSE } },
};
static int collOf(int type) { for (int c = 0; c < NCOLL; c++) for (int t : COLL[c].has) if (t == type) return c; return 0; }
static int collBonus(int c) { double s = 0; for (int t : COLL[c].has) s += OBJ[t].pay; double u = s < 100 ? 5 : s < 1000 ? 10 : s < 10000 ? 100 : 500; return (int)(ceil(s / u) * u); }   // one more payday for everything in it

// Builds an object at a spot on the lot and returns its item index.
static int spawnItem(int type, vec3 at, float yaw) {
    if (g_freeP.size() < 2500 || g_freeB.size() < 60) return -1;
    int it = -1; for (size_t i = 0; i < IT.size(); i++) if (!IT[i].live) { it = (int)i; break; } if (it < 0) { it = (int)IT.size(); IT.push_back(ItemState()); } IT[it] = ItemState(); IT[it].type = type; IT[it].live = true; IT[it].at = at; IT[it].yaw = yaw;
    Build b; OBJ[type].build(b); { std::vector<int> n(b.part + 1, 0); for (int id : b.ids) n[PC[id].part]++; for (int id : b.ids) PC[id].bev = n[PC[id].part] == 1 ? bevelOf(PC[id].mat) : 0; }   // things made of one solid get rounded edges; tiled ones would show grooves
    std::vector<int> o = b.ids; std::sort(o.begin(), o.end(), [](int a, int c) { return PC[a].lo.x < PC[c].lo.x; });    for (size_t i = 0; i < o.size(); i++) for (size_t j = i + 1; j < o.size() && PC[o[j]].lo.x <= PC[o[i]].hi.x + .004f; j++) if (PC[o[i]].group == PC[o[j]].group) tryBond(o[i], o[j], true);
    {   // anything still floating free of its neighbours gets screwed to the nearest part of the same thing
        int n = (int)o.size(); std::vector<int> cp(MAXP, -1), st; std::vector<std::vector<int>> comp; for (int id : o) { if (cp[id] >= 0) continue; int c = (int)comp.size(); comp.push_back({}); st.assign(1, id); cp[id] = c; while (!st.empty()) { int k = st.back(); st.pop_back(); comp[c].push_back(k); for (Bond& x : PC[k].bonds) if (cp[x.o] < 0) { cp[x.o] = c; st.push_back(x.o); } } } (void)n;
        std::vector<int> ord(comp.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; std::sort(ord.begin(), ord.end(), [&](int a, int c) { return comp[a].size() < comp[c].size(); }); std::vector<int> par(comp.size()); for (size_t i = 0; i < par.size(); i++) par[i] = (int)i; auto root = [&](int a) { while (par[a] != a) a = par[a]; return a; };
        for (int c : ord) { float bd = .16f; int ba = -1, bb = -1; for (int a : comp[c]) for (int q : o) { if (cp[q] == c || PC[q].group != PC[a].group || root(cp[q]) == root(c)) continue; vec3 g = vmax(vmax(PC[a].lo - PC[q].hi, PC[q].lo - PC[a].hi), V(0, 0, 0)); float d = len(g); if (d < bd) { bd = d; ba = a; bb = q; } } if (ba < 0) continue; const Piece &A = PC[ba], &B = PC[bb]; vec3 lo = vmax(A.lo, B.lo), hi = vmin(A.hi, B.hi), n1 = norm(B.com - A.com); float area = clampf(tmin(surfArea(A), surfArea(B)) * .2f, 1e-4f, 6e-3f); addBond(ba, bb, tmax(2.f, bondStrength(A, B, area) * 1.5f), area, (lo + hi) * .5f, n1); par[root(c)] = root(cp[bb]); }
    }
    int maxg = 0; for (int id : b.ids) { PC[id].item = it; IT[it].area += surfArea(PC[id]) * .5f; IT[it].mass += PC[id].vol * MT[PC[id].mat].rho; maxg = tmax(maxg, PC[id].group); }
    for (int g = 0; g <= maxg; g++) { std::vector<int> v; for (int id : b.ids) if (PC[id].group == g) v.push_back(id); if (v.empty()) continue; int bi = allocBody(); if (bi < 0) { for (int id : v) freePiece(id); continue; } Body& B = BD[bi]; B.item = it; B.nimble = type == O_DOMINO; B.pc = v; B.q = qaxis(V(0, 1, 0), yaw); B.R = qmat(B.q); B.x = at; B.lc = V(0, 0, 0); rebuild(bi); std::vector<int> born; splitBody(bi, &born); for (int k : born) if (BD[k].fixed) solveLoads(k, true); }
    for (int id : b.ids) if (PC[id].live && PC[id].mat == M_WATER) IT[it].water.push_back({ id, (int)PC[id].bonds.size() });
    return it;
}
