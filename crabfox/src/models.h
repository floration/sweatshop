// models.h - everything is built from smooth-shaded boxes, ellipsoids and spikes every frame.
// Ellipsoids get exact normals; boxes and spikes average their face normals per corner (like "shade smooth").
// Glow sprites (halos, trails, lasers, sparks, rings) are camera-facing quads: the camera never turns, so they lie in the xy plane.
#pragma once
#include "render.h"

// M_CAP0 / M_CAP1 sample matcap layer 0 (the crab's red) / layer 1 (the bullets' orange), tinted by the vertex colour
enum { M_LIT = 0, M_EMIT = 1, M_OCEAN = 2, M_CAP0 = 3, M_CAP1 = 4, M_SURF = 5, M_CAP2 = 6, M_SANDROCK = 7 };   // M_SANDROCK: lit rock fading into sea-bed sand, Vtx.pad says how much rock   // M_CAP2: matcap layer 2, gold (chests, coins)   // M_SURF: the water's surface seen from below
enum { G_SOFT = 0, G_BEAM = 1, G_RING = 2, G_BULLET = 3, G_SHAFT = 4, G_TRAIL = 5, G_SOLIDBEAM = 6, G_MIST = 7 };   // G_SHAFT: a god ray, bright at the top and fading down

struct Xf {
    vec3 o, X, Y, Z;
    vec3 operator()(vec3 p) const { return o + X * p.x + Y * p.y + Z * p.z; }
    vec3 dir(vec3 d) const { return X * d.x + Y * d.y + Z * d.z; }
};
static Xf xfAt(vec3 o, float s = 1) { Xf x; x.o = o; x.X = V(s, 0, 0); x.Y = V(0, s, 0); x.Z = V(0, 0, s); return x; }
static vec3 rotAxis(vec3 v, vec3 k, float a) { float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
static Xf xfRot(Xf x, vec3 localAxis, float a) { vec3 k = norm(x.dir(localAxis)); x.X = rotAxis(x.X, k, a); x.Y = rotAxis(x.Y, k, a); x.Z = rotAxis(x.Z, k, a); return x; }
static Xf xfMove(Xf x, vec3 local) { x.o = x(local); return x; }
static Xf xfLook(vec3 o, vec3 fwd, float s = 1) {   // local +z points along fwd
    Xf x; x.o = o; vec3 z = norm(fwd), up = fabsf(z.y) > .95f ? V(1, 0, 0) : V(0, 1, 0); vec3 xx = norm(cross(up, z)); vec3 y = cross(z, xx); x.X = xx * s; x.Y = y * s; x.Z = z * s; return x; }

static inline u8 c8(float v) { return (u8)(clampf(v, 0, 1) * 255 + .5f); }
static void tri(std::vector<Vtx>& o, vec3 a, vec3 b, vec3 c, vec3 col, int m) {
    vec3 n = norm(cross(b - a, c - a)); Vtx v; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.pad = 0; v.r = c8(col.x); v.g = c8(col.y); v.b = c8(col.z); v.m = (u8)m;
    v.x = a.x; v.y = a.y; v.z = a.z; o.push_back(v); v.x = b.x; v.y = b.y; v.z = b.z; o.push_back(v); v.x = c.x; v.y = c.y; v.z = c.z; o.push_back(v);
}
static void quad(std::vector<Vtx>& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, int m) { tri(o, a, b, c, col, m); tri(o, a, c, d, col, m); }
static inline void setN(Vtx& v, vec3 n) { v.nx = (i8)(clampf(n.x, -1, 1) * 127); v.ny = (i8)(clampf(n.y, -1, 1) * 127); v.nz = (i8)(clampf(n.z, -1, 1) * 127); }
static void vtxN(std::vector<Vtx>& o, vec3 p, vec3 n, vec3 col, int m) {
    Vtx v; v.x = p.x; v.y = p.y; v.z = p.z; setN(v, n); v.pad = 0; v.r = c8(col.x); v.g = c8(col.y); v.b = c8(col.z); v.m = (u8)m; o.push_back(v);
}
// shade smooth: every vertex from `s` on gets the angle-weighted average of the faces that share its position.
// Face normals are turned to point away from the middle of the piece, so the winding doesn't matter (pieces are convex).
static void smoothFrom(std::vector<Vtx>& o, size_t s) {
    size_t n = o.size() - s; if (n < 3) return; vec3 mid = V(0, 0, 0);
    for (size_t i = s; i < o.size(); i++) mid = mid + V(o[i].x, o[i].y, o[i].z); mid = mid * (1.0f / n);
    static std::vector<vec3> P, FN; static std::vector<float> AN; P.resize(n); FN.resize(n / 3); AN.resize(n);
    for (size_t i = 0; i < n; i++) P[i] = V(o[s + i].x, o[s + i].y, o[s + i].z);
    for (size_t t = 0; t < n / 3; t++) {
        vec3 a = P[t * 3], b = P[t * 3 + 1], c = P[t * 3 + 2], f = cross(b - a, c - a); float l = len(f);
        if (l < 1e-12f) { FN[t] = V(0, 0, 0); AN[t * 3] = AN[t * 3 + 1] = AN[t * 3 + 2] = 0; continue; }
        f = f * (1 / l); if (dot(f, (a + b + c) * (1.0f / 3) - mid) < 0) f = f * -1.0f; FN[t] = f;
        vec3 q[3] = { a, b, c };
        for (int k = 0; k < 3; k++) { vec3 e1 = q[(k + 1) % 3] - q[k], e2 = q[(k + 2) % 3] - q[k]; float d = len(e1) * len(e2); AN[t * 3 + k] = d > 1e-12f ? acosf(clampf(dot(e1, e2) / d, -1, 1)) : 0; }
    }
    for (size_t i = 0; i < n; i++) {
        vec3 acc = V(0, 0, 0); for (size_t j = 0; j < n; j++) if (P[j].x == P[i].x && P[j].y == P[i].y && P[j].z == P[i].z) acc = acc + FN[j / 3] * AN[j];
        float l = len(acc); if (l > 1e-8f) setN(o[s + i], acc * (1 / l));
    }
}
static void box(std::vector<Vtx>& o, const Xf& x, vec3 c, vec3 h, vec3 col, int m = M_LIT) {
    size_t s0 = o.size(); vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = x(V(c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)));
    quad(o, p[0], p[1], p[3], p[2], col, m); quad(o, p[4], p[5], p[7], p[6], col, m); quad(o, p[0], p[1], p[5], p[4], col, m);
    quad(o, p[2], p[3], p[7], p[6], col, m); quad(o, p[0], p[2], p[6], p[4], col, m); quad(o, p[1], p[3], p[7], p[5], col, m);
    smoothFrom(o, s0);
}
// a flat sheet at height y, cut into a grid that's finer near the eye, so per-vertex fog and light have vertices to work with
static void sheet(std::vector<Vtx>& o, float y, float z0, float z1, float xw, int m) {
    const int NZ = 28, NX = 24; float zs[NZ + 1], xs[NX + 1];
    for (int i = 0; i <= NZ; i++) { float t = i / (float)NZ; zs[i] = z1 - (z1 - z0) * t * t; }
    for (int i = 0; i <= NX; i++) { float s = i / (float)NX * 2 - 1; xs[i] = (s < 0 ? -1.0f : 1.0f) * s * s * xw; }
    for (int j = 0; j < NZ; j++) for (int i = 0; i < NX; i++)
        quad(o, V(xs[i], y, zs[j + 1]), V(xs[i + 1], y, zs[j + 1]), V(xs[i + 1], y, zs[j]), V(xs[i], y, zs[j]), V(0, 0, 0), m);
}
// a unit sphere, tessellated once, stamped out for every bullet
static void sphere(std::vector<Vtx>& o, vec3 c, float r, vec3 col, int m, float dissolve = 0) {   // dissolve 0 solid .. 1 gone (dithered away in the shader)
    size_t s0 = o.size();
    static std::vector<vec3> U; const int NU = 10, NV = 7;
    if (U.empty()) for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) {
        float t0 = PI * j / NV, t1 = PI * (j + 1) / NV, p0 = 2 * PI * i / NU, p1 = 2 * PI * (i + 1) / NU;
        auto P = [&](float t, float p) { return V(sinf(t) * cosf(p), cosf(t), sinf(t) * sinf(p)); };
        vec3 a = P(t0, p0), b = P(t0, p1), d = P(t1, p1), e = P(t1, p0);
        if (j == 0) { U.push_back(a); U.push_back(d); U.push_back(e); } else if (j == NV - 1) { U.push_back(a); U.push_back(b); U.push_back(d); }
        else { U.push_back(a); U.push_back(b); U.push_back(d); U.push_back(a); U.push_back(d); U.push_back(e); }
    }
    for (const vec3& u : U) vtxN(o, c + u * r, u, col, m);
    if (dissolve > 0) { i8 d = (i8)(clampf(dissolve, 0, 1) * 127); for (size_t i = s0; i < o.size(); i++) o[i].pad = d; }
}
// a box from a to b (local coords), w wide and h tall
static void limb(std::vector<Vtx>& o, const Xf& x, vec3 a, vec3 b, float w, float h, vec3 col, int m = M_LIT) {
    vec3 A = x(a), B = x(b); float sc = len(x.X); Xf l = xfLook((A + B) * .5f, B - A); box(o, l, V(0, 0, 0), V(w * sc, h * sc, len(B - A) * .5f), col, m);
}
// ellipsoid; the upper half gets col, the lower half col2. half: only the top dome
static void ellip(std::vector<Vtx>& o, const Xf& x, vec3 c, vec3 r, int nu, int nv, vec3 col, vec3 col2, int m = M_LIT, bool half = false) {
    int rows = half ? nv / 2 : nv;
    for (int j = 0; j < rows; j++) { float t0 = PI * j / nv, t1 = PI * (j + 1) / nv; vec3 cc = (j + .5f) < nv * .5f ? col : col2;
        for (int i = 0; i < nu; i++) { float p0 = 2 * PI * i / nu, p1 = 2 * PI * (i + 1) / nu;
            vec3 na, nb, nd, ne;
            auto P = [&](float t, float p, vec3& nn) { vec3 u = V(sinf(t) * cosf(p), cosf(t), sinf(t) * sinf(p)); nn = norm(x.dir(V(u.x / r.x, u.y / r.y, u.z / r.z))); return x(c + V(u.x * r.x, u.y * r.y, u.z * r.z)); };
            vec3 a = P(t0, p0, na), b = P(t0, p1, nb), d = P(t1, p1, nd), e = P(t1, p0, ne);
            if (j != nv - 1) { vtxN(o, a, na, cc, m); vtxN(o, d, nd, cc, m); vtxN(o, e, ne, cc, m); }
            if (j != 0) { vtxN(o, a, na, cc, m); vtxN(o, b, nb, cc, m); vtxN(o, d, nd, cc, m); } } }
}
// a cone from base b to tip t (local coords)
static void spike(std::vector<Vtx>& o, const Xf& x, vec3 b, vec3 t, float r, int n, vec3 col, int m = M_LIT, bool cap = true, bool smooth = true) {
    size_t s0 = o.size(); vec3 B = x(b), T = x(t); float sc = len(x.X); Xf l = xfLook(B, T - B); vec3 ring[12]; n = tmin(n, 12);
    for (int i = 0; i < n; i++) { float a = 2 * PI * i / n; ring[i] = l(V(cosf(a) * r * sc, sinf(a) * r * sc, 0)); }
    for (int i = 0; i < n; i++) { tri(o, ring[i], ring[(i + 1) % n], T, col, m); if (cap) tri(o, ring[i], ring[(i + 1) % n], B, col * .7f, m); }
    if (smooth) smoothFrom(o, s0);
}
// a two-ended diamond: base ring at the middle, tips at a and b, smoothed as one piece
static void diamond(std::vector<Vtx>& o, const Xf& x, vec3 a, vec3 b, float r, int n, vec3 col, int m = M_LIT) {
    size_t s0 = o.size(); vec3 A = x(a), Bt = x(b), M = (A + Bt) * .5f; float sc = len(x.X); Xf l = xfLook(M, A - M); vec3 ring[12]; n = tmin(n, 12);
    for (int i = 0; i < n; i++) { float an = 2 * PI * i / n; ring[i] = l(V(cosf(an) * r * sc, sinf(an) * r * sc, 0)); }
    for (int i = 0; i < n; i++) { tri(o, ring[i], ring[(i + 1) % n], A, col, m); tri(o, ring[i], ring[(i + 1) % n], Bt, col, m); }
    smoothFrom(o, s0);
}

// ---- glow sprites
static void gv(std::vector<Vtx>& o, vec3 p, float u, float v, int shape, vec3 col, float a) {
    Vtx t; t.x = p.x; t.y = p.y; t.z = p.z; t.nx = (i8)(u * 127); t.ny = (i8)(v * 127); t.nz = (i8)shape; t.pad = 0; t.r = c8(col.x); t.g = c8(col.y); t.b = c8(col.z); t.m = c8(a); o.push_back(t);
}
static void sprite(std::vector<Vtx>& o, vec3 p, float s, int shape, vec3 col, float a) {
    vec3 A = p + V(-s, -s, 0), B = p + V(s, -s, 0), Cc = p + V(s, s, 0), D = p + V(-s, s, 0);
    gv(o, A, -1, -1, shape, col, a); gv(o, B, 1, -1, shape, col, a); gv(o, Cc, 1, 1, shape, col, a); gv(o, A, -1, -1, shape, col, a); gv(o, Cc, 1, 1, shape, col, a); gv(o, D, -1, 1, shape, col, a);
}
static void beam(std::vector<Vtx>& o, vec3 a, vec3 b, float w, vec3 col, float al, vec3 cam, int shape = G_BEAM) {
    vec3 d = b - a; vec3 side = cross(d, (a + b) * .5f - cam); if (len(side) < 1e-5f) side = V(1, 0, 0); side = norm(side) * w;
    vec3 a0 = a - side, a1 = a + side, b0 = b - side, b1 = b + side;
    gv(o, a0, 0, -1, shape, col, al); gv(o, a1, 0, 1, shape, col, al); gv(o, b1, 1, 1, shape, col, al); gv(o, a0, 0, -1, shape, col, al); gv(o, b1, 1, 1, shape, col, al); gv(o, b0, 1, -1, shape, col, al);
}

// a tapered streak: w0 wide at a (the bullet), w1 wide at b (the tail). G_TRAIL paints it solid, fading toward b.
static void taper(std::vector<Vtx>& o, vec3 a, vec3 b, float w0, float w1, vec3 col, float al, vec3 cam) {
    vec3 d = b - a; vec3 side = cross(d, (a + b) * .5f - cam); if (len(side) < 1e-5f) side = V(1, 0, 0); side = norm(side);
    vec3 a0 = a - side * w0, a1 = a + side * w0, b0 = b - side * w1, b1 = b + side * w1;
    gv(o, a0, 0, -1, G_TRAIL, col, al); gv(o, a1, 0, 1, G_TRAIL, col, al); gv(o, b1, 1, 1, G_TRAIL, col, al); gv(o, a0, 0, -1, G_TRAIL, col, al); gv(o, b1, 1, 1, G_TRAIL, col, al); gv(o, b0, 1, -1, G_TRAIL, col, al);
}

// ---- the crab. local: +x right, +y up, -z forward (it flies away from the camera)
// clawL/R: 1 the moment that claw fires, falling to 0 (it punches forward and back). drag: how the legs trail, in crab space
// legMask: which of the six legs are still on (bit side*3+k, side 0 left); a lost one leaves a stump
struct CrabPose { float t, clawL, clawR, wing, legs; float hurt; vec3 drag = V(0, 0, 0); int legMask = 63; bool wings = false; };   // wings: only from the later stages on
// one crab leg on its own (hip at the origin, pointing out along +x), for the ones that fall off
static void drawLooseLeg(std::vector<Vtx>& o, const Xf& x) {
    limb(o, x, V(0, 0, 0), V(.44f, .12f, .05f), .045f, .045f, V(1, 1, 1), M_CAP0);
    limb(o, x, V(.44f, .12f, .05f), V(.62f, -.38f, .14f), .04f, .04f, V(.48f, .44f, .46f), M_CAP0);
}
static vec3 crabClawTip(int side) { float s = side ? 1.0f : -1.0f; return V(s * 1.16f, .16f, -2.05f); }
static void drawCrab(std::vector<Vtx>& o, std::vector<Vtx>& g, const Xf& x, const CrabPose& P, vec3 cam) {
    // the whole body is the red matcap; the vertex colour only darkens it. A hit flashes it white instead.
    float hf = P.hurt; int cm = hf > .5f ? M_EMIT : M_CAP0; auto H = [&](vec3 c) { return hf > .5f ? V(1, 1, 1) : c; };
    vec3 shell = H(V(.92f, .92f, .92f)), shellTop = H(V(1, 1, 1)), belly = H(V(1, .93f, .86f)), dark = H(V(.48f, .44f, .46f)), claw = H(V(1, 1, 1));
    // one smooth domed shell (goochie: the extra raised-middle pill on top made the surface lumpy, so it's gone)
    ellip(o, x, V(0, 0, 0), V(.98f, .45f, .74f), 16, 10, shellTop, belly, cm);
    for (int s = -1; s <= 1; s += 2) {
        for (int k = 0; k < 3; k++) spike(o, x, V(s * (.70f + k * .08f), .06f, -.30f + k * .22f), V(s * (1.04f + k * .05f), .12f, -.42f + k * .25f), .07f, 6, dark, cm);   // little spines round the rim
        // eyestalks and eyes
        limb(o, x, V(s * .20f, .25f, -.52f), V(s * .25f, .62f, -.58f), .04f, .04f, shell, cm);
        ellip(o, x, V(s * .25f, .68f, -.60f), V(.10f, .10f, .10f), 6, 4, V(.04f, .03f, .05f), V(.04f, .03f, .05f));
        box(o, x, V(s * .25f + .03f, .73f, -.68f), V(.025f, .025f, .01f), V(1, 1, 1), M_EMIT);
        // arms and claws
        float open = s < 0 ? P.clawL : P.clawR;
        // goochie: a hard recoil. The claw slams back and kicks up the instant it fires, then eases forward again before the next
        // shot, so the two claws hammer in turn while you hold fire
        float kick = powf(clampf(open, 0, 1), .6f);
        vec3 pc = V(s * .10f, .20f, .75f) * kick, pe = pc * .6f;   // back toward the shell, up and a little outward; the elbow buckles with it
        limb(o, x, V(s * .78f, .0f, -.32f), V(s * 1.24f, .06f, -.78f) + pe, .10f, .09f, claw, cm);
        limb(o, x, V(s * 1.24f, .06f, -.78f) + pe, V(s * 1.18f, .12f, -1.18f) + pc, .11f, .10f, claw, cm);
        ellip(o, x, V(s * 1.18f, .14f, -1.38f) + pc, V(.30f, .25f, .36f), 12, 8, claw, H(V(1, .9f, .82f)), cm);
        spike(o, x, V(s * 1.18f, .24f, -1.56f) + pc, V(s * 1.15f, .20f + kick * .22f, -2.10f) + pc, .11f, 8, claw, cm);   // the fixed finger, tipping up with the kick
        spike(o, x, V(s * 1.20f, .04f, -1.56f) + pc, V(s * 1.19f, .04f - open * .28f, -1.98f) + pc, .09f, 8, dark, cm);   // the moving one
        // three dangling legs a side, kicking, and streaming back against the way you move like they're dragged through water
        for (int k = 0; k < 3; k++) { float ph = P.t * 7 + k * 1.3f + (s > 0 ? 1.0f : 0.0f), sw = sinf(ph) * .10f * P.legs; float z = -.05f + k * .26f;
            float lag = 1 + k * .25f;   // the back legs trail the most
            if (!(P.legMask & (1 << ((s > 0 ? 3 : 0) + k)))) { ellip(o, x, V(s * .84f, -.10f, z), V(.07f, .06f, .07f), 6, 4, dark, dark, cm); continue; }   // lost: a stump
            vec3 hip = V(s * .78f, -.10f, z), knee = V(s * 1.22f, .02f + sw, z + .05f) + P.drag * (.45f * lag), foot = V(s * 1.40f, -.48f + sw * .6f, z + .14f) + P.drag * (1.0f * lag);
            limb(o, x, hip, knee, .045f, .045f, claw, cm); limb(o, x, knee, foot, .04f, .04f, dark, cm); }
        // wings: long thin glassy ovals that beat. Only in the later stages (goochie): the crab starts out without them
        if (P.wings) {
            Xf w = xfRot(xfMove(x, V(s * .25f, .34f, .12f)), V(0, 0, 1), s * (sinf(P.t * 26) * .55f + .25f) * P.wing + (1 - P.wing) * s * .1f);
            ellip(o, w, V(s * .80f, 0, .05f), V(.78f, .025f, .24f), 10, 4, V(.62f, .90f, 1.0f), V(.45f, .70f, .9f), M_EMIT);
            ellip(o, w, V(s * .62f, -.01f, .38f), V(.55f, .02f, .16f), 8, 4, V(.55f, .82f, .98f), V(.40f, .64f, .85f), M_EMIT);
        }
    }
    // (no jet out the back any more: the crab leaves bubble trails off its claws, shell rim and feet instead, in game.h)
    (void)cam; (void)g;
}

// ---- the enemies. local +z faces the camera (and you)
static void drawDart(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a gull-winged drone
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    vec3 body = H(V(.86f, .87f, .92f)), wing = H(V(.30f, .36f, .55f)), tip = H(V(.95f, .30f, .20f));
    diamond(o, x, V(0, 0, 1.2f), V(0, 0, -1.1f), .36f, 6, body);
    float flap = sinf(t * 9) * .18f;
    for (int s = -1; s <= 1; s += 2) {
        limb(o, x, V(s * .2f, 0, .1f), V(s * .85f, .30f + flap, -.15f), .06f, .32f, wing);
        limb(o, x, V(s * .85f, .30f + flap, -.15f), V(s * 1.65f, -.05f + flap * 2, -.55f), .05f, .26f, wing);
        spike(o, x, V(s * 1.6f, -.05f + flap * 2, -.5f), V(s * 1.9f, -.2f + flap * 2.4f, -.8f), .1f, 4, tip);
    }
    spike(o, x, V(0, .1f, -.6f), V(0, .65f, -1.1f), .14f, 4, wing);
    box(o, x, V(0, .12f, 1.05f), V(.16f, .06f, .05f), V(1, .15f, .1f), M_EMIT);
}
static void drawSpinner(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a spinning saw-disc with a violet eye
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    Xf x = xfRot(x0, V(0, 0, 1), t * 5);
    ellip(o, x, V(0, 0, 0), V(1.15f, 1.15f, .32f), 12, 6, H(V(.42f, .40f, .48f)), H(V(.30f, .28f, .36f)));
    for (int k = 0; k < 6; k++) { float a = k * PI / 3; vec3 d = V(cosf(a), sinf(a), 0), sd = V(-sinf(a), cosf(a), 0);
        spike(o, x, d * 1.0f, d * 1.75f + sd * .55f, .16f, 4, H(V(.85f, .85f, .92f))); }
    ellip(o, x0, V(0, 0, .25f), V(.48f, .48f, .2f), 10, 6, V(.85f, .35f, 1.0f), V(.6f, .2f, .9f), M_EMIT);
    ellip(o, x0, V(0, 0, .40f), V(.18f, .18f, .1f), 8, 4, V(.05f, 0, .08f), V(.05f, 0, .08f), M_EMIT);
}
static void drawJelly(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a jellyfish, dome tipped toward you
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    Xf x = xfRot(x0, V(1, 0, 0), .55f); float pulse = 1 + sinf(t * 4) * .08f;
    ellip(o, x, V(0, 0, 0), V(1.35f * pulse, 1.0f / pulse, 1.35f * pulse), 12, 8, H(V(.98f, .48f, .78f)), H(V(.80f, .30f, .62f)), M_LIT, true);
    ellip(o, x, V(0, .05f, 0), V(.55f, .45f, .55f), 8, 6, V(1.0f, .75f, .95f), V(1.0f, .6f, .9f), M_EMIT);
    for (int k = 0; k < 7; k++) { float a = k * 2 * PI / 7; vec3 base = V(cosf(a) * .9f, -.05f, sinf(a) * .9f); vec3 p = base;
        for (int s = 0; s < 3; s++) { float sw = sinf(t * 3 + k + s * .9f) * .25f; vec3 q = p + V(sw * cosf(a + 1.5f), -.6f, sw * sinf(a + 1.5f)); limb(o, x, p, q, .05f, .05f, H(V(.95f, .55f, .85f))); p = q; } }
}
static void drawLancer(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a needle fish, all point
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    vec3 y = H(V(1.0f, .82f, .18f)), d = H(V(.35f, .30f, .10f));
    Xf r = xfRot(x, V(0, 0, 1), t * 2);
    diamond(o, r, V(0, 0, 2.3f), V(0, 0, -1.7f), .32f, 5, y);
    for (int k = 0; k < 3; k++) { float a = k * 2 * PI / 3; vec3 d0 = V(cosf(a), sinf(a), 0); spike(o, r, d0 * .2f + V(0, 0, -.6f), d0 * .95f + V(0, 0, -1.5f), .12f, 3, d); }
    box(o, r, V(0, .22f, 1.0f), V(.07f, .07f, .07f), V(1, .2f, .1f), M_EMIT);
    (void)o;
}
static void drawHeavy(std::vector<Vtx>& o, const Xf& x, float t, float fl, float rage) {   // a great armoured pufferfish
    auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); };
    float puff = 1 + sinf(t * 2.2f) * .04f;
    ellip(o, x, V(0, 0, 0), V(3.2f * puff, 2.7f * puff, 3.0f * puff), 16, 10, H(V(.88f, .52f, .20f)), H(V(.98f, .86f, .60f)));
    for (int i = 0; i < 36; i++) { float yy = 1 - (i + .5f) / 36 * 2, rr = sqrtf(1 - yy * yy), a = i * 2.39996f; vec3 d = V(cosf(a) * rr, yy, sinf(a) * rr); if (d.z > .7f) continue;
        spike(o, x, V(d.x * 3.0f, d.y * 2.5f, d.z * 2.8f) * puff, V(d.x * 4.2f, d.y * 3.6f, d.z * 3.9f) * puff, .22f, 4, H(V(.45f, .25f, .10f))); }
    for (int s = -1; s <= 1; s += 2) { float fw = sinf(t * 6 + s) * .3f; limb(o, x, V(s * 2.9f, -.4f, .2f), V(s * 4.3f, -.9f + fw, -.6f), .12f, .7f, H(V(.75f, .35f, .15f))); }
    vec3 eyeC = mix(V(1.0f, .85f, .2f), V(1.0f, .1f, .1f), rage);
    ellip(o, x, V(0, .55f, 2.55f), V(.95f, .80f, .45f), 12, 6, eyeC, eyeC, M_EMIT);
    ellip(o, x, V(0, .55f, 2.92f), V(.30f, .55f, .15f), 8, 6, V(.02f, .01f, .01f), V(.02f, .01f, .01f), M_EMIT);
    box(o, x, V(0, -1.0f, 2.75f), V(.9f, .14f, .1f), V(.15f, .03f, .02f));   // the mouth
}

// ---- the island creatures (goochie's lists). Same rules: local +z faces you, fl flashes them white when hit
#define FOE_H auto H = [&](vec3 c) { return mix(c, V(1, 1, 1), fl); }
static void foeEyes(std::vector<Vtx>& o, const Xf& x, vec3 c, float gap, float r, vec3 col) {   // two glowing eyes with black pupils, looking at you
    for (int s = -1; s <= 1; s += 2) { ellip(o, x, c + V(s * gap, 0, 0), V(r, r, r * .6f), 8, 4, col, col, M_EMIT); ellip(o, x, c + V(s * gap, 0, r * .45f), V(r * .45f, r * .55f, r * .25f), 6, 4, V(.02f, .02f, .02f), V(.02f, .02f, .02f), M_EMIT); }
}
static void wing2(std::vector<Vtx>& o, vec3 a, vec3 b, vec3 c, vec3 col) { tri(o, a, b, c, col, M_LIT); tri(o, a, c, b, col, M_LIT); }   // a flat flap, both faces
// the sea
static void drawPiranha(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // all teeth, chomping
    FOE_H; vec3 top = H(V(.42f, .40f, .50f)), bel = H(V(.95f, .32f, .24f)), tooth = H(V(1, 1, .92f));
    ellip(o, x, V(0, .05f, 0), V(.72f, .88f, 1.05f), 10, 6, top, bel);
    float ch = .2f + .2f * sinf(t * 14); Xf j = xfRot(xfMove(x, V(0, -.3f, .55f)), V(1, 0, 0), ch);
    box(o, j, V(0, -.12f, .35f), V(.52f, .13f, .42f), bel);
    for (int k = -2; k <= 2; k++) { spike(o, j, V(k * .19f, 0, .72f), V(k * .19f, .24f, .74f), .06f, 3, tooth); spike(o, x, V(k * .19f, -.2f, 1.0f), V(k * .19f, -.42f, 1.03f), .06f, 3, tooth); }
    float w = sinf(t * 10) * .35f;
    spike(o, x, V(0, .1f, -.85f), V(w, .75f, -1.75f), .24f, 4, top); spike(o, x, V(0, -.1f, -.85f), V(w, -.6f, -1.7f), .24f, 4, top);
    spike(o, x, V(0, .8f, -.1f), V(0, 1.35f, -.55f), .16f, 4, top);
    foeEyes(o, x, V(0, .32f, .78f), .42f, .17f, V(1, .85f, .2f));
}
static void drawUrchin(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a ball of needles, turning
    FOE_H; Xf x = xfRot(x0, V(0, 1, 0), t * .7f); vec3 b = H(V(.30f, .16f, .40f)), sp = H(V(.62f, .35f, .85f));
    ellip(o, x, V(0, 0, 0), V(.9f, .9f, .9f), 10, 6, b, b * .8f);
    for (int i = 0; i < 30; i++) { float yy = 1 - (i + .5f) / 30 * 2, rr = sqrtf(1 - yy * yy), a = i * 2.39996f; vec3 d = V(cosf(a) * rr, yy, sinf(a) * rr);
        float L = 1.7f + .25f * sinf(t * 3 + i); spike(o, x, d * .8f, d * L, .1f, 4, sp); }
    foeEyes(o, x0, V(0, .15f, .82f), .3f, .15f, V(1, .4f, .9f));
}
static void drawEel(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a long wriggling body, crackling
    FOE_H; vec3 g = H(V(.22f, .45f, .35f)), bel = H(V(.75f, .80f, .45f));
    for (int k = 0; k < 8; k++) { float z = .6f - k * .5f, w = sinf(t * 6 - k * .9f) * (.15f + k * .1f), r = .42f - k * .035f;
        ellip(o, x, V(w, 0, z), V(r, r * 1.1f, .38f), 8, 5, g, bel); if (k % 2 == 0) spike(o, x, V(w, r * .8f, z), V(w, r + .35f, z - .25f), .1f, 3, g); }
    ellip(o, x, V(0, .05f, .95f), V(.4f, .38f, .5f), 8, 5, g, bel);
    foeEyes(o, x, V(0, .22f, 1.25f), .2f, .12f, V(1, 1, .3f));
    if (fmodf(t * 7, 1) < .5f) for (int k = 0; k < 4; k++) { float a = t * 13 + k * 1.6f; box(o, x, V(cosf(a) * .7f, sinf(a) * .7f, .2f - k * .6f), V(.05f, .22f, .05f), V(.6f, 1, 1), M_EMIT); }
}
static void drawHermit(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a crab in a heavy spiral shell
    FOE_H; vec3 s1 = H(V(.92f, .78f, .58f)), s2 = H(V(.80f, .45f, .30f)), red = H(V(.85f, .28f, .20f));
    for (int k = 0; k < 5; k++) { float r = 1.25f - k * .22f; ellip(o, x, V(sinf(k * 1.3f) * .15f, .2f + k * .42f, -.35f - k * .12f), V(r, .5f, r), 10, 5, (k & 1) ? s2 : s1, (k & 1) ? s2 * .8f : s1 * .8f); }
    spike(o, x, V(0, 2.1f, -.9f), V(.1f, 2.7f, -1.1f), .22f, 5, s1);
    ellip(o, x, V(0, -.35f, .55f), V(.75f, .45f, .55f), 8, 5, red, red * .8f);
    for (int s = -1; s <= 1; s += 2) { float sn = s > 0 ? sinf(t * 4) * .15f : 0; limb(o, x, V(s * .5f, -.4f, .7f), V(s * .95f, -.5f, 1.2f), .14f, .14f, red);
        ellip(o, x, V(s * 1.0f, -.45f, 1.4f + sn), V(s > 0 ? .45f : .3f, s > 0 ? .35f : .25f, .4f), 8, 4, red, red * .8f);
        for (int k = 0; k < 2; k++) limb(o, x, V(s * .55f, -.6f, .3f - k * .4f), V(s * 1.15f, -1.05f, .4f - k * .4f), .07f, .07f, red);
        limb(o, x, V(s * .2f, -.1f, .9f), V(s * .3f, .45f, 1.05f), .04f, .04f, red); ellip(o, x, V(s * .3f, .5f, 1.08f), V(.12f, .12f, .12f), 6, 4, V(.05f, .05f, .05f), V(.05f, .05f, .05f)); }
}
// the jungle
static void drawFrog(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a poison dart frog: bright, spotted, throat puffing
    FOE_H; vec3 b = H(V(.15f, .78f, .38f)), bel = H(V(.10f, .30f, .85f)), dk = V(.03f, .03f, .05f);
    ellip(o, x, V(0, 0, 0), V(.95f, .62f, 1.0f), 10, 6, b, bel);
    for (int k = 0; k < 6; k++) ellip(o, x, V(sinf(k * 2.4f) * .55f, .45f, cosf(k * 2.4f) * .55f), V(.15f, .1f, .15f), 6, 3, dk, dk);
    float th = .28f + .1f * sinf(t * 5); ellip(o, x, V(0, -.3f, .75f), V(th * 1.4f, th, th), 8, 4, H(V(.95f, .85f, .3f)), H(V(.95f, .85f, .3f)));
    for (int s = -1; s <= 1; s += 2) { ellip(o, x, V(s * .45f, .55f, .55f), V(.25f, .25f, .25f), 8, 4, b, b); ellip(o, x, V(s * .45f, .6f, .75f), V(.12f, .14f, .07f), 6, 4, dk, dk, M_EMIT);
        limb(o, x, V(s * .7f, -.2f, -.4f), V(s * 1.25f, -.5f, -.1f), .14f, .14f, bel); limb(o, x, V(s * 1.25f, -.5f, -.1f), V(s * 1.0f, -.6f, .45f), .12f, .1f, bel);
        limb(o, x, V(s * .6f, -.2f, .5f), V(s * .85f, -.6f, .8f), .09f, .09f, bel); }
}
static void drawWasp(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a giant wasp, stinger and all
    FOE_H; vec3 y = H(V(1, .78f, .12f)), k = H(V(.08f, .06f, .05f)), wg = H(V(.75f, .88f, 1));
    ellip(o, x, V(0, .1f, .55f), V(.38f, .36f, .38f), 8, 5, k, k);
    ellip(o, x, V(0, .15f, .05f), V(.45f, .42f, .5f), 8, 5, y, k);
    for (int s = 0; s < 4; s++) ellip(o, x, V(0, .05f - s * .05f, -.5f - s * .32f), V(.55f - s * .08f, .5f - s * .07f, .22f), 8, 4, (s & 1) ? k : y, (s & 1) ? k : y);
    spike(o, x, V(0, -.1f, -1.6f), V(0, -.25f, -2.3f), .1f, 4, k);
    float fl2 = sinf(t * 40) * .5f;
    for (int s = -1; s <= 1; s += 2) { wing2(o, x(V(s * .3f, .45f, .2f)), x(V(s * 1.7f, .9f + fl2, -.1f)), x(V(s * 1.4f, .7f + fl2, -.9f)), wg);
        for (int l = 0; l < 3; l++) limb(o, x, V(s * .3f, -.2f, .3f - l * .25f), V(s * .75f, -.75f, .4f - l * .3f), .04f, .04f, k); }
    foeEyes(o, x, V(0, .2f, .82f), .22f, .14f, V(1, .25f, .15f));
}
static void drawBeetle(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // armoured, thorny, rolling at you
    FOE_H; Xf x = xfRot(x0, V(1, 0, 0), t * 3.5f); vec3 sh = H(V(.30f, .24f, .42f)), th = H(V(.75f, .55f, .30f));
    ellip(o, x, V(0, 0, 0), V(1.05f, 1.0f, 1.05f), 12, 8, sh, sh * .7f);
    for (int i = 0; i < 18; i++) { float yy = 1 - (i + .5f) / 18 * 2, rr = sqrtf(1 - yy * yy), a = i * 2.39996f; vec3 d = V(cosf(a) * rr, yy, sinf(a) * rr); spike(o, x, d * .95f, d * 1.6f, .14f, 4, th); }
    for (int s = -1; s <= 1; s += 2) spike(o, x0, V(s * .35f, .3f, .9f), V(s * .55f, .75f, 1.6f), .12f, 4, th);
    foeEyes(o, x0, V(0, .1f, 1.0f), .3f, .13f, V(.85f, 1, .3f));
}
static void drawToad(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a fat toad with a toadstool growing on its back
    FOE_H; vec3 b = H(V(.62f, .48f, .30f)), bel = H(V(.85f, .78f, .55f)), cap = H(V(.85f, .18f, .15f)), dot_ = H(V(1, .95f, .9f));
    ellip(o, x, V(0, -.1f, 0), V(1.1f, .7f, 1.0f), 10, 6, b, bel);
    limb(o, x, V(0, .4f, -.2f), V(0, 1.0f, -.2f), .22f, .22f, bel);
    float p = 1 + .06f * sinf(t * 3); ellip(o, x, V(0, 1.05f, -.2f), V(1.0f * p, .55f, 1.0f * p), 10, 6, cap, cap * .7f, M_LIT, true);
    for (int k = 0; k < 6; k++) ellip(o, x, V(cosf(k * 1.05f) * .55f, 1.38f, -.2f + sinf(k * 1.05f) * .55f), V(.13f, .07f, .13f), 6, 3, dot_, dot_);
    box(o, x, V(0, -.25f, .95f), V(.55f, .05f, .05f), V(.2f, .05f, .05f));
    foeEyes(o, x, V(0, .45f, .7f), .45f, .17f, V(1, .8f, .2f));
    for (int s = -1; s <= 1; s += 2) limb(o, x, V(s * .8f, -.45f, .4f), V(s * 1.1f, -.85f, .8f), .14f, .12f, b);
}
// the desert
static void drawScorpion(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // claws out, the sting curled over its back
    FOE_H; vec3 b = H(V(.78f, .52f, .26f)), d = H(V(.45f, .25f, .12f));
    for (int k = 0; k < 3; k++) ellip(o, x, V(0, 0, .3f - k * .45f), V(.6f - k * .08f, .32f, .3f), 8, 4, b, d);
    vec3 p = V(0, .1f, -1.0f); for (int k = 0; k < 5; k++) { float a = (k + 1) * .62f + sinf(t * 3) * .08f; vec3 q = V(0, .1f + sinf(a) * 1.4f, -1.0f + (1 - cosf(a)) * .95f - .3f * k * .0f); ellip(o, x, q, V(.2f, .2f, .2f), 6, 4, b, d); p = q; }
    spike(o, x, p, p + V(0, -.25f, .55f), .12f, 4, V(.9f, .2f, .1f), M_EMIT);
    for (int s = -1; s <= 1; s += 2) { float sn = sinf(t * 5 + s) * .15f;
        limb(o, x, V(s * .45f, 0, .5f), V(s * .95f, .1f, 1.0f), .12f, .1f, b); ellip(o, x, V(s * 1.0f, .1f, 1.3f), V(.3f, .2f, .35f), 8, 4, b, d);
        spike(o, x, V(s * .9f, .1f, 1.55f), V(s * (.75f - sn), .1f, 1.95f), .1f, 4, d); spike(o, x, V(s * 1.15f, .1f, 1.55f), V(s * (1.3f + sn), .1f, 1.9f), .1f, 4, d);
        for (int l = 0; l < 3; l++) limb(o, x, V(s * .45f, -.1f, .1f - l * .35f), V(s * 1.0f, -.55f, .2f - l * .4f), .05f, .05f, d); }
    foeEyes(o, x, V(0, .3f, .62f), .15f, .09f, V(1, .2f, .1f));
}
static void drawLocust(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a small hopper, wings a blur
    FOE_H; vec3 g = H(V(.58f, .64f, .24f)), d = H(V(.38f, .40f, .15f)), wg = H(V(.85f, .80f, .55f));
    ellip(o, x, V(0, 0, -.2f), V(.32f, .32f, .95f), 8, 5, g, d);
    ellip(o, x, V(0, .1f, .75f), V(.3f, .32f, .3f), 8, 4, g, d);
    float w = sinf(t * 35) * .4f;
    for (int s = -1; s <= 1; s += 2) { wing2(o, x(V(s * .15f, .3f, .2f)), x(V(s * 1.2f, .5f + w, -.4f)), x(V(s * .3f, .3f, -1.2f)), wg);
        limb(o, x, V(s * .25f, 0, -.2f), V(s * .65f, .45f, -.5f), .07f, .07f, d); limb(o, x, V(s * .65f, .45f, -.5f), V(s * .55f, -.35f, -1.0f), .05f, .05f, d);
        limb(o, x, V(0, .35f, .95f), V(s * .4f, .9f, 1.2f), .02f, .02f, d); }
    foeEyes(o, x, V(0, .2f, .95f), .2f, .1f, V(1, .3f, .15f));
}
static void drawVulture(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // big dark wings, a bald pink head
    FOE_H; vec3 b = H(V(.24f, .18f, .16f)), w = H(V(.18f, .13f, .12f)), ruff = H(V(.92f, .9f, .85f)), pink = H(V(.92f, .55f, .55f));
    ellip(o, x, V(0, 0, -.1f), V(.6f, .55f, .9f), 8, 5, b, b);
    ellip(o, x, V(0, .35f, .55f), V(.42f, .3f, .3f), 8, 4, ruff, ruff);
    limb(o, x, V(0, .4f, .6f), V(0, .75f, .9f), .1f, .1f, pink); ellip(o, x, V(0, .8f, 1.0f), V(.22f, .22f, .25f), 8, 4, pink, pink);
    spike(o, x, V(0, .8f, 1.15f), V(0, .6f, 1.45f), .09f, 4, H(V(.95f, .85f, .5f)));
    float f = sinf(t * 3.5f) * .45f;
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .4f, .1f, 0), V(s * 1.6f, .3f + f, -.2f), .1f, .45f, w); limb(o, x, V(s * 1.6f, .3f + f, -.2f), V(s * 2.8f, -.1f + f * 2, -.5f), .08f, .38f, w);
        for (int k = 0; k < 3; k++) spike(o, x, V(s * 2.7f, -.1f + f * 2, -.4f - k * .12f), V(s * 3.2f, -.25f + f * 2.3f, -.5f - k * .25f), .07f, 3, w); }
    spike(o, x, V(0, 0, -.9f), V(0, -.1f, -1.6f), .3f, 4, w);
    for (int s = -1; s <= 1; s += 2) ellip(o, x, V(s * .1f, .87f, 1.13f), V(.05f, .05f, .03f), 5, 3, V(1, .2f, .1f), V(1, .2f, .1f), M_EMIT);
}
static void drawCactus(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a walking cactus, needles everywhere
    FOE_H; vec3 g = H(V(.30f, .60f, .30f)), d = H(V(.20f, .42f, .22f)), sp = H(V(.95f, .92f, .75f));
    ellip(o, x, V(0, .3f, 0), V(.62f, 1.3f, .62f), 10, 6, g, d);
    float wv = sinf(t * 2) * .15f;
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .5f, .2f, 0), V(s * 1.05f, .25f, 0), .22f, .22f, g); limb(o, x, V(s * 1.05f, .2f, 0), V(s * 1.1f, .95f + wv * s, 0), .2f, .2f, g); ellip(o, x, V(s * 1.1f, 1.0f + wv * s, 0), V(.2f, .2f, .2f), 6, 4, g, g); }
    for (int i = 0; i < 16; i++) { float a = i * 2.39996f, yy = -.6f + (i % 8) * .26f, rr = .6f * sqrtf(tmax(0.0f, 1 - (yy - .3f) * (yy - .3f) / 1.7f)); vec3 dd = V(cosf(a), 0, sinf(a)); spike(o, x, V(dd.x * rr, yy, dd.z * rr), V(dd.x * (rr + .35f), yy + .1f, dd.z * (rr + .35f)), .04f, 3, sp); }
    for (int k = 0; k < 5; k++) { float a = k * 1.2566f; ellip(o, x, V(cosf(a) * .18f, 1.65f, sinf(a) * .18f), V(.17f, .1f, .17f), 6, 3, H(V(1, .45f, .7f)), H(V(1, .45f, .7f))); }
    for (int s = -1; s <= 1; s += 2) limb(o, x, V(s * .3f, -.85f, 0), V(s * .45f, -1.25f, .2f + sinf(t * 8 + s * 1.6f) * .25f), .1f, .1f, d);
    foeEyes(o, x, V(0, .65f, .56f), .22f, .12f, V(1, .25f, .1f));
}
// the ice
static void drawBat(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a frost bat: leathery wings, ice-blue glare
    FOE_H; vec3 b = H(V(.35f, .38f, .58f)), w = H(V(.25f, .28f, .48f)), ice = H(V(.7f, .92f, 1));
    ellip(o, x, V(0, 0, 0), V(.5f, .6f, .5f), 8, 5, b, b * .8f);
    for (int s = -1; s <= 1; s += 2) spike(o, x, V(s * .25f, .45f, .1f), V(s * .45f, 1.05f, .0f), .12f, 4, b);
    float f = sinf(t * 12) * .6f;
    for (int s = -1; s <= 1; s += 2) { vec3 sh = x(V(s * .4f, .1f, 0)), el = x(V(s * 1.3f, .4f + f, -.1f)), tp = x(V(s * 2.3f, .1f + f * 1.6f, -.2f));
        wing2(o, sh, el, x(V(s * .9f, -.6f + f * .5f, -.1f)), w); wing2(o, el, tp, x(V(s * 1.8f, -.55f + f * 1.2f, -.15f)), w); wing2(o, el, x(V(s * 1.8f, -.55f + f * 1.2f, -.15f)), x(V(s * .9f, -.6f + f * .5f, -.1f)), w);
        spike(o, x, V(s * 1.3f, .4f + f, -.1f), V(s * 1.4f, .75f + f, -.1f), .05f, 3, ice); }
    for (int s = -1; s <= 1; s += 2) spike(o, x, V(s * .1f, -.15f, .45f), V(s * .1f, -.42f, .5f), .05f, 3, ice);
    foeEyes(o, x, V(0, .15f, .42f), .2f, .1f, V(.5f, .9f, 1));
}
static void drawYeti(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a yeti curled up in a rolling snowball
    FOE_H; vec3 sn = H(V(.92f, .95f, 1)), sh = H(V(.70f, .78f, .9f)), face = H(V(.45f, .62f, .85f)), horn = H(V(.85f, .8f, .65f));
    Xf r = xfRot(x, V(1, 0, 0), t * 4);
    ellip(o, r, V(0, 0, 0), V(1.35f, 1.35f, 1.35f), 12, 8, sn, sh);
    for (int i = 0; i < 10; i++) { float a = i * 2.39996f, yy = 1 - (i + .5f) / 10 * 2, rr = sqrtf(1 - yy * yy); ellip(o, r, V(cosf(a) * rr, yy, sinf(a) * rr) * 1.25f, V(.35f, .3f, .35f), 6, 4, sn, sh); }
    ellip(o, x, V(0, .2f, 1.05f), V(.65f, .55f, .4f), 10, 5, face, face * .8f);
    for (int s = -1; s <= 1; s += 2) { spike(o, x, V(s * .55f, .85f, .7f), V(s * 1.05f, 1.5f, .6f), .16f, 5, horn); limb(o, x, V(s * 1.1f, -.1f, .6f), V(s * 1.5f, -.5f, 1.1f), .22f, .22f, sn); }
    box(o, x, V(0, -.08f, 1.42f), V(.3f, .06f, .04f), V(.1f, .05f, .1f));
    for (int s = -1; s <= 1; s += 2) spike(o, x, V(s * .15f, -.04f, 1.42f), V(s * .15f, -.22f, 1.46f), .05f, 3, V(1, 1, 1));
    foeEyes(o, x, V(0, .35f, 1.35f), .25f, .11f, V(.4f, .85f, 1));
}
static void drawSpider(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a crystal spider: glassy body, eight legs, ice shards on its back
    FOE_H; vec3 c = H(V(.55f, .85f, 1)), d = H(V(.25f, .45f, .7f));
    diamond(o, x, V(0, .35f, -1.3f), V(0, .35f, .5f), .75f, 6, c);
    ellip(o, x, V(0, .2f, .75f), V(.42f, .36f, .4f), 8, 5, d, d);
    for (int k = 0; k < 3; k++) spike(o, x, V((k - 1) * .3f, .7f, -.4f - k * .2f), V((k - 1) * .5f, 1.4f + k * .1f, -.6f - k * .2f), .12f, 4, H(V(.8f, .97f, 1)), M_EMIT);
    for (int s = -1; s <= 1; s += 2) for (int l = 0; l < 4; l++) { float z = .6f - l * .45f, st = sinf(t * 8 + l * 1.6f + s) * .18f;
        vec3 hip = V(s * .35f, .15f, z), knee = V(s * 1.25f, .85f, z + .25f - l * .15f + st), ft = V(s * 1.75f, -.6f, z + .35f - l * .25f + st);
        limb(o, x, hip, knee, .06f, .06f, d); limb(o, x, knee, ft, .05f, .05f, c); }
    for (int k = 0; k < 4; k++) ellip(o, x, V((k - 1.5f) * .16f, .35f + (k % 2) * .1f, 1.1f), V(.06f, .06f, .04f), 5, 3, V(.4f, .9f, 1), V(.4f, .9f, 1), M_EMIT);
}
static void drawFox(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // an arctic fox mid-bound, big bushy tail
    FOE_H; vec3 w = H(V(.95f, .95f, 1)), g = H(V(.78f, .82f, .9f)), k = V(.05f, .05f, .08f);
    float run = sinf(t * 10);
    ellip(o, x, V(0, 0, 0), V(.5f, .5f, .95f), 8, 5, w, g);
    ellip(o, x, V(0, .4f, .9f), V(.45f, .4f, .4f), 8, 5, w, g);
    spike(o, x, V(0, .3f, 1.15f), V(0, .2f, 1.65f), .2f, 5, w); ellip(o, x, V(0, .22f, 1.65f), V(.08f, .07f, .06f), 5, 3, k, k);
    for (int s = -1; s <= 1; s += 2) spike(o, x, V(s * .25f, .7f, .85f), V(s * .35f, 1.2f, .8f), .14f, 4, w);
    ellip(o, x, V(run * .3f, .5f, -1.35f), V(.38f, .38f, .75f), 8, 5, w, g);
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .3f, -.3f, .55f), V(s * .3f, -.8f, .75f + run * .3f * s), .1f, .1f, w); limb(o, x, V(s * .3f, -.3f, -.55f), V(s * .3f, -.8f, -.75f - run * .3f * s), .11f, .11f, w); }
    foeEyes(o, x, V(0, .55f, 1.18f), .2f, .09f, V(1, .7f, .2f));
}
// the big city
static void drawRat(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a sewer rat: whiskers, buck teeth, a long pink tail
    FOE_H; vec3 f = H(V(.50f, .45f, .42f)), b = H(V(.68f, .62f, .58f)), pink = H(V(.95f, .62f, .65f));
    ellip(o, x, V(0, 0, -.1f), V(.6f, .55f, 1.0f), 10, 6, f, b);
    spike(o, x, V(0, .1f, .6f), V(0, 0, 1.45f), .38f, 6, f); ellip(o, x, V(0, 0, 1.45f), V(.1f, .09f, .08f), 5, 3, pink, pink);
    for (int s = -1; s <= 1; s += 2) { ellip(o, x, V(s * .38f, .55f, .55f), V(.26f, .26f, .08f), 8, 4, pink, f);
        for (int k = 0; k < 2; k++) limb(o, x, V(s * .1f, 0, 1.38f), V(s * .65f, .08f - k * .14f, 1.3f), .01f, .01f, V(.9f, .9f, .9f));
        float r = sinf(t * 14 + s) * .25f; limb(o, x, V(s * .35f, -.35f, .45f), V(s * .4f, -.7f, .6f + r), .07f, .07f, pink); limb(o, x, V(s * .35f, -.35f, -.5f), V(s * .4f, -.7f, -.55f - r), .08f, .08f, pink); }
    box(o, x, V(0, -.18f, 1.33f), V(.07f, .09f, .03f), V(1, 1, .9f));
    vec3 p = V(0, 0, -1.05f); for (int k = 1; k <= 5; k++) { vec3 q = V(sinf(t * 5 + k * .8f) * .25f * k / 5, .15f * k, -1.05f - k * .3f); limb(o, x, p, q, .05f, .05f, pink); p = q; }
    foeEyes(o, x, V(0, .28f, 1.05f), .2f, .08f, V(1, .25f, .15f));
}
static void drawPigeon(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a pigeon in a bandit's mask
    FOE_H; vec3 g = H(V(.55f, .58f, .68f)), nk = H(V(.35f, .62f, .55f)), w = H(V(.42f, .45f, .55f)), m = V(.06f, .06f, .08f);
    ellip(o, x, V(0, 0, 0), V(.62f, .58f, .9f), 10, 6, g, H(V(.75f, .75f, .8f)));
    ellip(o, x, V(0, .45f, .7f), V(.4f, .4f, .4f), 8, 5, nk, g);
    spike(o, x, V(0, .4f, 1.05f), V(0, .32f, 1.4f), .09f, 4, H(V(1, .7f, .3f)));
    box(o, x, V(0, .55f, 1.02f), V(.42f, .1f, .05f), m);
    float f = sinf(t * 9) * .5f;
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .45f, .15f, 0), V(s * 1.35f, .35f + f, -.25f), .08f, .4f, w); limb(o, x, V(s * 1.35f, .35f + f, -.25f), V(s * 2.1f, .1f + f * 1.7f, -.55f), .06f, .32f, w); }
    spike(o, x, V(0, 0, -.8f), V(0, .05f, -1.5f), .3f, 4, w);
    foeEyes(o, x, V(0, .58f, 1.04f), .17f, .07f, V(1, .5f, .15f));
}
static void drawTrafficLight(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a traffic light come alive: red, amber, green, then trouble
    FOE_H; vec3 b = H(V(.22f, .24f, .20f)), y = H(V(.95f, .78f, .15f)); int on = (int)fmodf(t * 1.2f, 3);
    box(o, x, V(0, .2f, 0), V(.55f, 1.35f, .45f), b); box(o, x, V(0, .2f, -.05f), V(.6f, 1.42f, .38f), y * .6f);
    static const vec3 LC[3] = { { 1, .15f, .1f }, { 1, .7f, .1f }, { .2f, 1, .35f } };
    for (int k = 0; k < 3; k++) { float yy = 1.05f - k * .85f; vec3 c = k == on ? LC[k] : LC[k] * .2f;
        ellip(o, x, V(0, yy, .45f), V(.32f, .32f, .12f), 10, 4, c, c, k == on ? M_EMIT : M_LIT); box(o, x, V(0, yy + .38f, .55f), V(.38f, .05f, .14f), b); }
    for (int s = -1; s <= 1; s += 2) { float w = sinf(t * 3 + s) * .3f; limb(o, x, V(s * .55f, .3f, 0), V(s * 1.2f, .7f + w, .2f), .08f, .08f, b); ellip(o, x, V(s * 1.25f, .75f + w, .2f), V(.14f, .14f, .14f), 6, 4, y, y);
        limb(o, x, V(s * .3f, -1.15f, 0), V(s * .4f, -1.75f, .1f), .1f, .1f, b); }
    for (int s = -1; s <= 1; s += 2) box(o, x, V(s * .18f, 1.62f, .48f), V(.12f, .04f, .03f), V(1, .9f, .3f), M_EMIT);   // angry brows
}
static void drawTaxi(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a yellow cab, headlights on, coming straight at you
    FOE_H; vec3 y = H(V(1.0f, .80f, .12f)), k = V(.05f, .05f, .06f), gl = H(V(.45f, .65f, .80f));
    box(o, x, V(0, -.15f, 0), V(1.05f, .42f, 1.7f), y);
    box(o, x, V(0, .48f, -.25f), V(.88f, .32f, .95f), y); box(o, x, V(0, .48f, .3f), V(.8f, .24f, .45f), gl);
    box(o, x, V(0, .95f, -.2f), V(.35f, .14f, .2f), H(V(1, .95f, .7f)), M_EMIT);
    for (int c = 0; c < 6; c++) box(o, x, V(-.95f + c * .38f, -.12f, 1.72f), V(.09f, .06f, .02f), (c & 1) ? k : V(1, 1, 1));   // the checker band
    for (int s = -1; s <= 1; s += 2) { ellip(o, x, V(s * .72f, -.05f, 1.68f), V(.22f, .18f, .08f), 8, 4, V(1, 1, .8f), V(1, 1, .8f), M_EMIT);
        for (int e = -1; e <= 1; e += 2) { Xf wh = xfRot(xfMove(x, V(s * 1.05f, -.55f, e * 1.05f)), V(1, 0, 0), t * 12); ellip(o, wh, V(0, 0, 0), V(.16f, .38f, .38f), 8, 5, k, k); } }
    box(o, x, V(0, -.45f, 1.78f), V(.85f, .1f, .06f), H(V(.75f, .75f, .78f)));
}
// the clouds
static void drawSprite(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a wisp of wind with a face, swirling
    FOE_H; vec3 c = H(V(.75f, 1.0f, .95f)); Xf r = xfRot(x, V(0, 0, 1), t * 3);
    ellip(o, x, V(0, 0, 0), V(.55f, .55f, .5f), 10, 6, c, c * .85f, M_EMIT);
    for (int k = 0; k < 3; k++) { float a = k * 2.094f; vec3 p = V(cosf(a) * .5f, sinf(a) * .5f, 0);
        for (int j = 1; j <= 4; j++) { float aa = a + j * .45f, rr = .5f + j * .22f; vec3 q = V(cosf(aa) * rr, sinf(aa) * rr, -j * .1f); limb(o, r, p, q, .12f - j * .02f, .06f, c, M_EMIT); p = q; } }
    foeEyes(o, x, V(0, .1f, .45f), .17f, .09f, V(.2f, .4f, .5f));
}
static void drawMoth(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a fuzzy sky moth, eye spots on its wings
    FOE_H; vec3 b = H(V(.90f, .82f, .62f)), w = H(V(.85f, .72f, .55f)), sp = H(V(.45f, .3f, .7f));
    ellip(o, x, V(0, 0, 0), V(.38f, .38f, 1.0f), 8, 5, b, b * .85f);
    ellip(o, x, V(0, .1f, .9f), V(.35f, .35f, .3f), 8, 4, b, b);
    float f = sinf(t * 7) * .5f;
    for (int s = -1; s <= 1; s += 2) { vec3 r0 = x(V(s * .3f, .1f, .3f)), r1 = x(V(s * .3f, .1f, -.5f)), tp = x(V(s * 2.0f, .9f + f, .3f)), lo = x(V(s * 1.5f, -.6f + f * .6f, -.7f));
        wing2(o, r0, tp, r1, w); wing2(o, r1, tp, lo, w * .9f);
        ellip(o, x, V(s * 1.15f, .5f + f * .55f, .05f), V(.28f, .28f, .05f), 8, 3, sp, sp);
        limb(o, x, V(s * .1f, .35f, 1.05f), V(s * .55f, .95f, 1.25f), .03f, .03f, b); ellip(o, x, V(s * .55f, .95f, 1.25f), V(.1f, .1f, .05f), 5, 3, b, b); }
    foeEyes(o, x, V(0, .2f, 1.15f), .17f, .1f, V(1, .9f, .3f));
}
static void drawCrow(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a storm crow, sparks crackling off its feathers
    FOE_H; vec3 k = H(V(.16f, .16f, .24f)), k2 = H(V(.10f, .10f, .16f));
    ellip(o, x, V(0, 0, 0), V(.55f, .55f, .9f), 10, 6, k, k2);
    ellip(o, x, V(0, .35f, .75f), V(.38f, .36f, .38f), 8, 5, k, k2);
    spike(o, x, V(0, .3f, 1.05f), V(0, .15f, 1.6f), .13f, 4, H(V(.55f, .55f, .6f)));
    float f = sinf(t * 6) * .5f;
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .4f, .1f, 0), V(s * 1.4f, .35f + f, -.2f), .07f, .4f, k2);
        for (int j = 0; j < 4; j++) spike(o, x, V(s * (1.3f + j * .12f), .3f + f, -.2f - j * .12f), V(s * (2.2f + j * .1f), .2f + f * 1.7f, -.4f - j * .25f), .1f, 3, k2); }
    spike(o, x, V(0, 0, -.8f), V(0, .1f, -1.6f), .3f, 4, k2);
    if (fmodf(t * 6, 1) < .5f) for (int j = 0; j < 3; j++) { float a = t * 9 + j * 2.1f; box(o, x, V(cosf(a) * 1.1f, sinf(a) * .8f, 0), V(.05f, .25f, .05f), V(.85f, .9f, 1), M_EMIT); }
    foeEyes(o, x, V(0, .48f, 1.04f), .18f, .08f, V(.7f, .85f, 1));
}
static void drawHarpy(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // half bird: feathered wings, talons, a wild crest
    FOE_H; vec3 sk = H(V(.92f, .72f, .62f)), fe = H(V(.85f, .55f, .70f)), fe2 = H(V(.62f, .35f, .55f)), gold = H(V(1, .8f, .3f));
    ellip(o, x, V(0, 0, 0), V(.5f, .75f, .5f), 8, 6, fe, fe2);
    ellip(o, x, V(0, .95f, .2f), V(.38f, .4f, .36f), 8, 5, sk, sk);
    for (int j = 0; j < 5; j++) spike(o, x, V((j - 2) * .12f, 1.25f, .1f), V((j - 2) * .3f, 1.95f, -.3f), .08f, 3, fe);
    float f = sinf(t * 5) * .55f;
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .4f, .4f, 0), V(s * 1.5f, .8f + f, -.2f), .08f, .5f, fe); limb(o, x, V(s * 1.5f, .8f + f, -.2f), V(s * 2.6f, .3f + f * 1.8f, -.5f), .06f, .45f, fe2);
        for (int j = 0; j < 3; j++) spike(o, x, V(s * 2.5f, .3f + f * 1.8f, -.4f - j * .15f), V(s * 3.1f, .1f + f * 2.1f, -.5f - j * .3f), .08f, 3, fe);
        limb(o, x, V(s * .2f, -.7f, 0), V(s * .25f, -1.25f, .2f), .07f, .07f, gold); spike(o, x, V(s * .25f, -1.25f, .2f), V(s * .3f, -1.5f, .55f), .06f, 3, gold); }
    foeEyes(o, x, V(0, 1.0f, .5f), .15f, .08f, V(1, .3f, .5f));
}
// space
static void drawMite(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a tiny star mite: a spiky glowing body, lots of legs
    FOE_H; vec3 b = H(V(.70f, .40f, .95f)), g = H(V(1, .85f, .4f));
    ellip(o, x, V(0, 0, 0), V(.5f, .4f, .55f), 8, 5, b, b * .7f);
    for (int k = 0; k < 5; k++) { float a = k * 1.2566f + t; spike(o, x, V(cosf(a) * .3f, .3f, sinf(a) * .3f), V(cosf(a) * .55f, .75f, sinf(a) * .55f), .08f, 3, g, M_EMIT); }
    for (int s = -1; s <= 1; s += 2) for (int l = 0; l < 3; l++) { float w = sinf(t * 16 + l * 2 + s) * .15f; limb(o, x, V(s * .35f, -.1f, .3f - l * .3f), V(s * .85f, -.5f + w, .35f - l * .35f), .04f, .04f, b); }
    foeEyes(o, x, V(0, .1f, .5f), .14f, .1f, V(.5f, 1, .6f));
}
static void drawDrone(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a floating crystal with an eye, shards orbiting it
    FOE_H; vec3 c = H(V(.55f, 1.0f, .85f)), d = H(V(.25f, .55f, .55f)); Xf r = xfRot(x, V(0, 1, 0), t * 1.5f);
    diamond(o, r, V(0, 1.3f, 0), V(0, -1.3f, 0), .75f, 6, c, M_LIT);
    box(o, x, V(0, 0, 0), V(.3f, .3f, .3f), d);
    for (int k = 0; k < 4; k++) { float a = t * 2.4f + k * 1.5708f; vec3 p = V(cosf(a) * 1.3f, sinf(a * 2) * .3f, sinf(a) * 1.3f); diamond(o, x, p + V(0, .35f, 0), p - V(0, .35f, 0), .14f, 4, c, M_EMIT); }
    ellip(o, x, V(0, 0, .55f), V(.28f, .28f, .12f), 8, 4, V(1, .3f, .4f), V(1, .3f, .4f), M_EMIT);
    ellip(o, x, V(0, 0, .65f), V(.1f, .16f, .05f), 6, 3, V(.02f, .02f, .02f), V(.02f, .02f, .02f), M_EMIT);
}
static void drawNebula(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a cosmic jellyfish: a glowing dome, stars inside, trailing light
    FOE_H; Xf x = xfRot(x0, V(1, 0, 0), .5f); float pulse = 1 + sinf(t * 3.5f) * .1f;
    ellip(o, x, V(0, 0, 0), V(1.3f * pulse, 1.05f / pulse, 1.3f * pulse), 12, 8, H(V(.55f, .35f, 1)), H(V(.35f, .2f, .8f)), M_LIT, true);
    for (int k = 0; k < 6; k++) { float a = k * 1.047f + t * .5f; ellip(o, x, V(cosf(a) * .55f, .35f + (k % 2) * .2f, sinf(a) * .55f), V(.08f, .08f, .08f), 5, 3, V(1, .95f, .7f), V(1, .95f, .7f), M_EMIT); }
    ellip(o, x, V(0, .1f, 0), V(.5f, .4f, .5f), 8, 5, V(1, .55f, .95f), V(1, .45f, .9f), M_EMIT);
    for (int k = 0; k < 8; k++) { float a = k * .785f; vec3 p = V(cosf(a) * .95f, -.05f, sinf(a) * .95f);
        for (int s = 0; s < 3; s++) { float sw = sinf(t * 2.5f + k + s) * .3f; vec3 q = p + V(sw * cosf(a + 1.5f), -.65f, sw * sinf(a + 1.5f)); limb(o, x, p, q, .04f, .04f, V(.8f, .6f, 1), M_EMIT); p = q; } }
}
static void drawRockCrab(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // an asteroid with claws: cratered rock shell, glowing cracks
    FOE_H; vec3 rk = H(V(.50f, .46f, .44f)), rk2 = H(V(.34f, .31f, .30f)), lava = V(1, .5f, .15f);
    ellip(o, x, V(0, .15f, 0), V(1.35f, 1.0f, 1.2f), 10, 6, rk, rk2);
    for (int k = 0; k < 7; k++) { float a = k * 2.39996f, yy = .3f + (k % 3) * .25f; vec3 d = norm(V(cosf(a), yy, sinf(a))); box(o, xfRot(x, V(0, 1, 0), a), V(d.x * 1.0f, .15f + d.y * .85f, d.z * .95f) * 1.0f, V(.32f, .22f, .3f), rk2); }
    for (int k = 0; k < 3; k++) box(o, x, V(-.5f + k * .5f, .2f + (k % 2) * .3f, 1.18f), V(.18f, .03f, .02f), lava * (.7f + .3f * sinf(t * 4 + k)), M_EMIT);
    for (int s = -1; s <= 1; s += 2) { float sn = sinf(t * 4 + s) * .15f; limb(o, x, V(s * 1.0f, -.3f, .6f), V(s * 1.5f, -.2f, 1.3f), .18f, .16f, rk);
        ellip(o, x, V(s * 1.55f, -.15f, 1.65f + sn), V(.45f, .35f, .45f), 8, 5, rk, rk2);
        for (int l = 0; l < 3; l++) limb(o, x, V(s * 1.0f, -.6f, .2f - l * .45f), V(s * 1.7f, -1.2f, .3f - l * .5f), .08f, .08f, rk2); }
    foeEyes(o, x, V(0, .55f, 1.12f), .3f, .12f, V(1, .55f, .15f));
}
// goochie: a liana: a rope of twisted green-brown stem from a to b, bowed sideways by `bow`, leaves in pairs down its length,
// and (tail) a loose end curling on below b
static void drawLiana(std::vector<Vtx>& o, vec3 a, vec3 b, vec3 bow, float w, float tail, float t, u32 seed) {
    const Xf I = xfAt(V(0, 0, 0)); float L = len(b - a); int N = (int)clampf(L / 2.0f, 3, 18); vec3 dir = norm(b - a), p = a;
    auto leaf = [&](vec3 q, float s, float ph) { vec3 lc = V(.42f, .80f, .26f) * (.8f + .3f * hashf(seed, (int)(ph * 10), 5)); for (int sd = -1; sd <= 1; sd += 2) { float r = ph + sinf(t * 1.6f + ph) * .15f;
        vec3 out = V(cosf(r) * sd, -.55f, sinf(r) * sd * .6f), tip = q + out * s, wd = V(0, .28f * s, .28f * s); tri(o, q, q + out * (s * .5f) + wd, tip, lc, M_LIT); tri(o, q, tip, q + out * (s * .5f) - wd, lc * .75f, M_LIT); } };
    for (int i = 1; i <= N; i++) { float u = i / (float)N; vec3 q = a + (b - a) * u + bow * (4 * u * (1 - u)) + V(sinf(i * 1.9f + seed) * w * .6f, 0, cosf(i * 1.9f + seed) * w * .6f) * (i == N ? 0.0f : 1.0f);
        limb(o, I, p, q, w, w, i & 1 ? V(.62f, .60f, .28f) : V(.50f, .44f, .22f)); if (i < N) leaf(q, .9f + .5f * hashf(seed, i, 3), i * 2.4f + seed); p = q; }
    for (int i = 1; i <= 4 && tail > 0; i++) { float u = i / 4.0f; vec3 q = b + dir * (tail * u) + bow * (-u * u * .8f) + V(sinf(t * 2 + u * 3 + seed) * .35f * u, 0, 0);
        limb(o, I, p, q, w * (1 - .45f * u), w * (1 - .45f * u), V(.56f, .52f, .25f)); if (i & 1) leaf(q, .8f, i * 1.7f); p = q; }
}
static const vec3 MONKEY_GRIP = { -.38f, 1.72f, .12f };   // where its hand closes round the liana (its own space)
// hang: gripping a liana (drawn by the game, up to where it hangs from); not, both arms are thrown up as it leaps at you
static void drawMonkey(std::vector<Vtx>& o, const Xf& x, float t, float fl, bool hang = true) {   // a cheeky monkey: tan face, big ears, a curly tail, a coconut wound up to throw
    FOE_H; vec3 b = H(V(.55f, .35f, .20f)), d = H(V(.40f, .24f, .13f)), tan = H(V(.95f, .78f, .58f)), nut = H(V(.42f, .27f, .14f));
    float sw = sinf(t * 2.5f) * .25f;
    ellip(o, x, V(0, -.2f, 0), V(.62f, .75f, .55f), 10, 6, b, d);
    ellip(o, x, V(0, -.3f, .35f), V(.42f, .5f, .25f), 8, 5, tan, tan);
    ellip(o, x, V(0, .75f, .2f), V(.55f, .5f, .5f), 10, 6, b, d);
    ellip(o, x, V(0, .68f, .55f), V(.42f, .36f, .22f), 8, 5, tan, tan);
    ellip(o, x, V(0, .55f, .72f), V(.25f, .15f, .12f), 6, 4, tan, tan);
    box(o, x, V(0, .48f, .8f), V(.14f, .025f, .02f), V(.25f, .08f, .06f));
    for (int s = -1; s <= 1; s += 2) { ellip(o, x, V(s * .58f, .8f, .15f), V(.22f, .25f, .08f), 8, 4, b, tan);
        ellip(o, x, V(s * .17f, .8f, .74f), V(.1f, .11f, .05f), 6, 4, V(1, 1, 1), V(1, 1, 1), M_EMIT); ellip(o, x, V(s * .17f, .8f, .78f), V(.05f, .06f, .03f), 5, 3, V(.02f, .02f, .02f), V(.02f, .02f, .02f), M_EMIT);
        limb(o, x, V(s * .4f, -.85f, 0), V(s * .55f, -1.4f, .25f + sw * s), .1f, .1f, b); }
    // one arm hooked up on a vine, the other cocked back with a coconut
    vec3 grip = hang ? MONKEY_GRIP : V(-.95f + sw * .5f, 1.25f, .35f), elb = V(-.85f, .85f, 0);
    limb(o, x, V(-.5f, .2f, 0), elb, .11f, .11f, b); limb(o, x, elb, grip, .1f, .1f, b); ellip(o, x, grip, V(.17f, .15f, .17f), 7, 4, tan, tan * .8f);
    float wind = .5f + .5f * sinf(t * 4); vec3 hand = V(.95f, .5f + wind * .5f, -.2f - wind * .3f);
    limb(o, x, V(.5f, .2f, 0), hand, .1f, .1f, b); ellip(o, x, hand + V(0, .15f, 0), V(.28f, .28f, .28f), 8, 5, nut, nut * .7f);
    vec3 p = V(0, -.6f, -.45f); for (int k = 1; k <= 6; k++) { float a = k * .9f; vec3 q = V(sinf(a + t) * .35f * (k / 6.0f), -.6f + sinf(a) * .5f + k * .05f, -.45f - cosf(a * .7f) * .35f - k * .12f); limb(o, x, p, q, .06f, .06f, b); p = q; }
}
static void drawFlyMonkey(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // goochie: a flying monkey for the cloud world: blue-grey fur, big feathered wings, a little red vest and fez, a cloud-puff to throw
    FOE_H; vec3 b = H(V(.48f, .50f, .62f)), d = H(V(.32f, .34f, .45f)), face = H(V(.90f, .78f, .70f)), vest = H(V(.85f, .18f, .20f)), wf = H(V(.92f, .92f, .98f)), wf2 = H(V(.70f, .74f, .88f)), gold = H(V(1, .8f, .3f));
    float f = sinf(t * 6) * .6f, bob = sinf(t * 6 + .8f) * .08f; Xf y = xfMove(x, V(0, bob, 0));
    ellip(o, y, V(0, -.2f, 0), V(.55f, .7f, .5f), 10, 6, b, d);
    ellip(o, y, V(0, -.15f, .12f), V(.58f, .55f, .45f), 10, 5, vest, vest * .7f);   // the vest
    ellip(o, y, V(0, -.35f, .4f), V(.3f, .4f, .15f), 8, 4, face, face);   // the belly
    ellip(o, y, V(0, .7f, .2f), V(.5f, .46f, .46f), 10, 6, b, d);
    ellip(o, y, V(0, .63f, .52f), V(.38f, .32f, .2f), 8, 5, face, face);
    ellip(o, y, V(0, .5f, .67f), V(.22f, .13f, .1f), 6, 4, face, face);
    box(o, y, V(0, .44f, .74f), V(.13f, .022f, .02f), V(.25f, .08f, .06f));
    ellip(o, y, V(0, 1.12f, .15f), V(.22f, .2f, .22f), 8, 4, vest, vest * .8f); limb(o, y, V(0, 1.3f, .15f), V(.25f, 1.35f, -.1f + sinf(t * 3) * .1f), .02f, .02f, gold);   // a fez with a tassel
    for (int s = -1; s <= 1; s += 2) { ellip(o, y, V(s * .52f, .74f, .15f), V(.18f, .21f, .07f), 8, 4, b, face);
        ellip(o, y, V(s * .16f, .74f, .69f), V(.09f, .1f, .05f), 6, 4, V(1, 1, 1), V(1, 1, 1), M_EMIT); ellip(o, y, V(s * .16f, .74f, .73f), V(.045f, .055f, .03f), 5, 3, V(.6f, .05f, .05f), V(.6f, .05f, .05f), M_EMIT);
        // the wings: two feathered spans flapping from the shoulder blades
        vec3 r0 = y(V(s * .25f, .35f, -.35f)), r1 = y(V(s * .25f, -.3f, -.4f)), el = y(V(s * 1.5f, .7f + f * .8f, -.55f)), tp = y(V(s * 2.7f, .55f + f * 1.7f, -.7f)), lo = y(V(s * 1.9f, -.35f + f, -.75f));
        wing2(o, r0, el, r1, wf); wing2(o, r1, el, lo, wf2); wing2(o, el, tp, lo, wf);
        for (int j = 0; j < 4; j++) spike(o, y, V(s * (1.9f + j * .22f), -.2f + f * (1.1f + j * .15f), -.75f), V(s * (2.1f + j * .25f), -.75f + f * (1.1f + j * .15f), -.85f), .1f, 3, wf2);
        limb(o, y, V(s * .35f, -.8f, 0), V(s * .5f, -1.3f, .2f + sinf(t * 3 + s) * .15f), .09f, .09f, b); }
    // one arm raised with a cloud-puff to throw, the other reaching forward
    float wind = .5f + .5f * sinf(t * 4); vec3 hand = V(.85f, .55f + wind * .5f, -.1f - wind * .3f);
    limb(o, y, V(.45f, .15f, .1f), hand, .09f, .09f, b); ellip(o, y, hand + V(0, .18f, 0), V(.3f, .26f, .3f), 8, 5, V(.98f, .98f, 1), V(.8f, .85f, .95f));
    limb(o, y, V(-.45f, .15f, .1f), V(-.6f, .1f, .75f), .09f, .09f, b);
    vec3 p = V(0, -.6f, -.4f); for (int k = 1; k <= 6; k++) { float a = k * .9f; vec3 q = V(sinf(a + t) * .3f * (k / 6.0f), -.65f - k * .1f + sinf(a) * .3f, -.4f - k * .14f); limb(o, y, p, q, .05f, .05f, b); p = q; }
}
// ---- the second batch
static void drawAngler(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a deep-sea anglerfish: huge jaw, needle teeth, a glowing lure on a rod
    FOE_H; vec3 b = H(V(.25f, .22f, .32f)), d = H(V(.15f, .13f, .2f)), tooth = H(V(.95f, .95f, .85f));
    ellip(o, x, V(0, 0, -.1f), V(1.15f, 1.0f, 1.1f), 12, 7, b, d);
    float ch = .25f + .1f * sinf(t * 3); Xf j = xfRot(xfMove(x, V(0, -.35f, .55f)), V(1, 0, 0), ch);
    box(o, j, V(0, -.15f, .35f), V(.95f, .15f, .45f), d);
    for (int k = -3; k <= 3; k++) { spike(o, j, V(k * .26f, 0, .75f), V(k * .26f, .45f, .78f), .07f, 3, tooth); spike(o, x, V(k * .26f, -.3f, 1.0f), V(k * .26f, -.75f, 1.04f), .07f, 3, tooth); }
    vec3 p = V(0, .9f, .1f); for (int k = 1; k <= 4; k++) { vec3 q = V(sinf(t * 2 + k) * .15f, .9f + .35f * k - .08f * k * k, .1f + k * .35f); limb(o, x, p, q, .04f, .04f, d); p = q; }
    float gl = .75f + .25f * sinf(t * 5); ellip(o, x, p, V(.25f, .25f, .25f), 8, 5, V(1, .95f, .5f) * gl, V(1, .9f, .4f) * gl, M_EMIT);
    for (int s = -1; s <= 1; s += 2) spike(o, x, V(s * 1.0f, 0, -.2f), V(s * 1.6f, -.3f + sinf(t * 4) * .2f, -.5f), .3f, 4, b);
    spike(o, x, V(0, 0, -1.1f), V(sinf(t * 3) * .3f, 0, -2.0f), .4f, 4, b);
    foeEyes(o, x, V(0, .45f, .85f), .45f, .1f, V(.9f, 1, .6f));
}
static void drawMantis(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a mantis shrimp: rainbow plates, club arms cocked to punch
    FOE_H; static const vec3 RB[6] = { { .2f, .85f, .6f }, { .3f, .7f, 1 }, { .7f, .45f, 1 }, { 1, .4f, .6f }, { 1, .65f, .2f }, { .95f, .9f, .3f } };
    for (int k = 0; k < 6; k++) ellip(o, x, V(0, .05f * sinf(t * 6 + k), .9f - k * .38f), V(.5f - k * .03f, .4f, .26f), 8, 4, H(RB[k]), H(RB[k] * .7f));
    spike(o, x, V(0, 0, -1.2f), V(0, .1f, -1.8f), .35f, 5, H(RB[5]));
    float pn = fmodf(t * 1.5f, 1) < .15f ? .5f : 0;
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .35f, -.1f, .9f), V(s * .7f, .3f, 1.25f), .1f, .1f, H(RB[0]));
        ellip(o, x, V(s * .7f, .3f, 1.35f + pn), V(.2f, .2f, .26f), 8, 4, H(V(1, .35f, .3f)), H(V(.8f, .2f, .2f)));
        limb(o, x, V(s * .15f, .35f, 1.05f), V(s * .35f, .85f, 1.1f), .05f, .05f, H(RB[2])); ellip(o, x, V(s * .35f, .9f, 1.1f), V(.13f, .16f, .13f), 6, 4, V(.2f, 1, .5f), V(.9f, .2f, .6f), M_EMIT);
        for (int l = 0; l < 3; l++) limb(o, x, V(s * .4f, -.25f, .3f - l * .4f), V(s * .75f, -.65f, .3f - l * .4f), .04f, .04f, H(RB[3])); }
}
static void drawToucan(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a toucan: black body, white bib, that huge rainbow beak
    FOE_H; vec3 k = H(V(.08f, .08f, .10f)), wh = H(V(.98f, .95f, .85f));
    ellip(o, x, V(0, 0, 0), V(.55f, .6f, .8f), 10, 6, k, k);
    ellip(o, x, V(0, .35f, .55f), V(.42f, .42f, .38f), 8, 5, k, wh);
    diamond(o, x, V(0, .3f, .8f), V(0, .2f, 2.0f), .26f, 6, H(V(1, .6f, .1f)));
    spike(o, x, V(0, .25f, 1.8f), V(0, .1f, 2.15f), .1f, 4, H(V(.9f, .15f, .1f)));
    box(o, x, V(0, .42f, 1.0f), V(.18f, .06f, .2f), H(V(.3f, .75f, .35f)));
    float f = sinf(t * 8) * .5f;
    for (int s = -1; s <= 1; s += 2) { limb(o, x, V(s * .4f, .1f, 0), V(s * 1.3f, .4f + f, -.3f), .07f, .4f, k); limb(o, x, V(s * 1.3f, .4f + f, -.3f), V(s * 1.9f, .1f + f * 1.6f, -.6f), .05f, .3f, k); }
    spike(o, x, V(0, -.1f, -.7f), V(0, -.2f, -1.5f), .25f, 4, k);
    foeEyes(o, x, V(0, .5f, .75f), .25f, .09f, V(.4f, .9f, 1));
}
static void drawSnapper(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a man-eating flower pod: red jaws on a vine, leaves flapping
    FOE_H; vec3 r = H(V(.85f, .20f, .30f)), sp = H(V(1, .95f, .7f)), g = H(V(.25f, .6f, .25f));
    float ch = .35f + .3f * fabsf(sinf(t * 3));
    for (int s = -1; s <= 1; s += 2) { Xf j = xfRot(xfMove(x, V(0, 0, .1f)), V(1, 0, 0), -s * ch);
        ellip(o, j, V(0, s * .45f, .45f), V(.9f, .35f, .75f), 10, 5, r, r * .7f);
        for (int k = -3; k <= 3; k++) spike(o, j, V(k * .22f, s * .2f, 1.05f), V(k * .22f, s * -.15f, 1.15f), .05f, 3, sp);
        for (int k = 0; k < 6; k++) ellip(o, j, V(sinf(k * 2.4f) * .5f, s * .72f, .4f + cosf(k * 2.4f) * .35f), V(.09f, .05f, .09f), 5, 3, sp, sp); }
    vec3 p = V(0, 0, -.4f); for (int k = 1; k <= 4; k++) { vec3 q = V(sinf(t * 2 + k) * .3f, -.45f * k, -.4f - .2f * k); limb(o, x, p, q, .13f, .13f, g); p = q; }
    for (int s = -1; s <= 1; s += 2) { float w = sinf(t * 4 + s) * .4f; wing2(o, x(V(0, -.8f, -.6f)), x(V(s * 1.5f, -.6f + w, -.4f)), x(V(s * .8f, -1.2f + w * .5f, -.9f)), g); }
    ellip(o, x, V(0, 0, .55f), V(.25f, .25f, .25f), 6, 4, V(1, .9f, .3f), V(1, .9f, .3f), M_EMIT);
}
static void drawTumbleweed(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a tumbleweed bouncing along, a pair of beady eyes inside
    FOE_H; Xf x = xfRot(x0, V(1, .3f, 0), t * 6); vec3 b = H(V(.70f, .58f, .38f)), d = H(V(.52f, .40f, .25f));
    for (int i = 0; i < 26; i++) { float yy = 1 - (i + .5f) / 26 * 2, rr = sqrtf(1 - yy * yy), a = i * 2.39996f; vec3 dd = V(cosf(a) * rr, yy, sinf(a) * rr);
        vec3 sd = norm(cross(dd, V(.3f, 1, .2f))); limb(o, x, dd * 1.1f - sd * .5f, dd * 1.1f + sd * .5f, .04f, .04f, (i & 1) ? b : d);
        limb(o, x, dd * .6f, dd * 1.15f, .035f, .035f, d); }
    foeEyes(o, x0, V(0, .05f, .4f), .22f, .1f, V(1, .85f, .3f));
}
static void drawScarab(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a golden scarab: a polished shell split down the middle, a sun disc held aloft
    FOE_H; vec3 gd = H(V(1, .75f, .2f)), dk = H(V(.45f, .28f, .08f)), tq = H(V(.2f, .75f, .75f));
    float op = .12f + .1f * sinf(t * 2);
    for (int s = -1; s <= 1; s += 2) ellip(o, xfRot(x, V(0, 0, 1), s * op), V(s * .55f, .25f, -.1f), V(.6f, .75f, 1.2f), 10, 6, gd, dk, M_CAP2);
    ellip(o, x, V(0, .05f, .9f), V(.55f, .45f, .4f), 8, 5, dk, dk);
    for (int k = -1; k <= 1; k++) spike(o, x, V(k * .25f, .3f, 1.15f), V(k * .35f, .55f, 1.6f), .08f, 4, gd, M_CAP2);
    ellip(o, x, V(0, 1.35f, .3f), V(.55f, .55f, .12f), 10, 4, V(1, .55f, .15f), V(1, .45f, .1f), M_EMIT);
    box(o, x, V(0, .62f, .2f), V(.06f, .3f, .06f), dk);
    for (int s = -1; s <= 1; s += 2) { box(o, x, V(s * .55f, .55f, .3f), V(.08f, .08f, .08f), tq, M_EMIT);
        for (int l = 0; l < 3; l++) limb(o, x, V(s * .5f, -.4f, .6f - l * .5f), V(s * 1.2f, -.9f + sinf(t * 7 + l + s) * .1f, .7f - l * .55f), .06f, .06f, dk); }
    foeEyes(o, x, V(0, .2f, 1.22f), .2f, .08f, V(.3f, 1, .9f));
}
static void drawPenguin(std::vector<Vtx>& o, const Xf& x0, float t, float fl) {   // a penguin in flying goggles, tipped forward for the belly flop
    FOE_H; Xf x = xfRot(x0, V(1, 0, 0), .5f); vec3 k = H(V(.10f, .10f, .15f)), wh = H(V(.97f, .97f, 1)), or_ = H(V(1, .6f, .15f));
    ellip(o, x, V(0, 0, 0), V(.7f, 1.05f, .65f), 10, 6, k, k);
    ellip(o, x, V(0, -.1f, .3f), V(.55f, .85f, .45f), 10, 6, wh, wh);
    spike(o, x, V(0, .55f, .55f), V(0, .45f, 1.0f), .12f, 4, or_);
    box(o, x, V(0, .8f, .5f), V(.5f, .1f, .12f), H(V(.55f, .35f, .2f)));
    for (int s = -1; s <= 1; s += 2) { ellip(o, x, V(s * .22f, .8f, .62f), V(.14f, .12f, .05f), 8, 3, V(.5f, .85f, 1), V(.5f, .85f, 1), M_EMIT);
        float f = sinf(t * 14 + s) * .5f; limb(o, x, V(s * .6f, .3f, 0), V(s * 1.3f, -.1f + f, .1f), .08f, .25f, k);
        ellip(o, x, V(s * .25f, -1.05f, .3f), V(.2f, .07f, .3f), 6, 3, or_, or_); }
}
static void drawIcicle(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // an icicle wraith: a frozen crown of hanging icicles, a cold face, wisps of frost
    FOE_H; vec3 ic = H(V(.75f, .92f, 1)), dk = H(V(.35f, .5f, .75f));
    ellip(o, x, V(0, .5f, 0), V(1.0f, .45f, .9f), 10, 5, ic, dk);
    for (int k = 0; k < 9; k++) { float a = k * .698f + .3f, L = 1.2f + .6f * fabsf(sinf(k * 2.3f)); spike(o, x, V(cosf(a) * .75f, .3f, sinf(a) * .65f), V(cosf(a) * .8f, .3f - L, sinf(a) * .7f), .15f, 5, ic, M_LIT); }
    for (int k = 0; k < 5; k++) { float a = (k - 2) * .35f; spike(o, x, V(sinf(a) * .5f, .85f, cosf(a) * .3f), V(sinf(a) * .9f, 1.6f - fabsf(a) * .4f, cosf(a) * .4f), .1f, 4, ic, M_EMIT); }
    for (int k = 0; k < 3; k++) { float a = t * 1.5f + k * 2.1f; ellip(o, x, V(cosf(a) * 1.4f, .2f + sinf(a * 1.7f) * .3f, sinf(a) * 1.2f), V(.12f, .12f, .12f), 5, 3, V(.7f, .95f, 1), V(.7f, .95f, 1), M_EMIT); }
    foeEyes(o, x, V(0, .4f, .9f), .3f, .12f, V(.3f, .85f, 1));
}
static void drawCopter(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a news helicopter: red body, spinning rotor, a searchlight sweeping you
    FOE_H; vec3 r = H(V(.90f, .25f, .20f)), wh = H(V(.95f, .95f, .95f)), gl = H(V(.4f, .6f, .75f));
    ellip(o, x, V(0, 0, .2f), V(.75f, .7f, 1.0f), 10, 6, r, wh);
    ellip(o, x, V(0, .15f, .85f), V(.55f, .45f, .35f), 8, 5, gl, gl);
    limb(o, x, V(0, .1f, -.6f), V(0, .3f, -2.1f), .12f, .12f, r); box(o, x, V(0, .55f, -2.1f), V(.04f, .35f, .25f), wh);
    limb(o, x, V(0, .7f, 0), V(0, .95f, 0), .06f, .06f, wh);
    Xf rt = xfRot(xfMove(x, V(0, 1.0f, 0)), V(0, 1, 0), t * 30); for (int k = 0; k < 2; k++) { float a = k * PI * .5f; limb(o, rt, V(-cosf(a) * 2.2f, 0, -sinf(a) * 2.2f), V(cosf(a) * 2.2f, 0, sinf(a) * 2.2f), .14f, .02f, H(V(.3f, .3f, .32f))); }
    for (int s = -1; s <= 1; s += 2) limb(o, x, V(s * .5f, -.85f, -.5f), V(s * .5f, -.85f, .8f), .05f, .05f, wh);
    ellip(o, x, V(.35f, -.55f, .9f), V(.18f, .18f, .12f), 8, 4, V(1, 1, .8f), V(1, 1, .8f), M_EMIT);
}
static void drawBoombox(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a boombox on little wings: speakers thumping, a neon equaliser
    FOE_H; vec3 k = H(V(.20f, .20f, .25f)), sv = H(V(.70f, .72f, .78f)); float beat = powf(fabsf(sinf(t * 4)), 6);
    box(o, x, V(0, 0, 0), V(1.35f, .75f, .45f), k);
    limb(o, x, V(-.9f, .8f, 0), V(.9f, .8f, 0), .06f, .06f, sv);
    for (int s = -1; s <= 1; s += 2) { ellip(o, x, V(s * .78f, -.05f, .45f), V(.45f + beat * .1f, .45f + beat * .1f, .1f + beat * .15f), 12, 4, sv, sv);
        ellip(o, x, V(s * .78f, -.05f, .58f + beat * .12f), V(.2f, .2f, .08f), 8, 3, k, k);
        float f = sinf(t * 10 + s) * .4f; wing2(o, x(V(s * 1.3f, .3f, 0)), x(V(s * 2.2f, .7f + f, -.2f)), x(V(s * 1.9f, -.1f + f, -.3f)), H(V(.95f, .95f, 1))); }
    for (int b = 0; b < 5; b++) { float hh = .1f + .3f * fabsf(sinf(t * 7 + b * 1.3f)); box(o, x, V(-.24f + b * .12f, .1f + hh * .5f, .47f), V(.04f, hh * .5f, .02f), b < 2 ? V(.3f, 1, .6f) : b < 4 ? V(1, .9f, .3f) : V(1, .3f, .6f), M_EMIT); }
    box(o, x, V(0, -.45f, .47f), V(.3f, .08f, .02f), V(1, .35f, .85f), M_EMIT);
}
static void drawPuffball(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a puffball: swells up, cheeks puffed, ready to burst
    FOE_H; float sw = 1 + .18f * powf(fabsf(sinf(t * 1.6f)), 3); vec3 p = H(V(1, .82f, .92f)), d = H(V(.95f, .65f, .80f));
    ellip(o, x, V(0, 0, 0), V(1.05f * sw, 1.0f * sw, 1.0f * sw), 12, 8, p, d);
    for (int k = 0; k < 8; k++) { float a = k * .785f; ellip(o, x, V(cosf(a) * .95f, sinf(a) * .85f, -.1f) * sw, V(.35f, .35f, .35f) * sw, 8, 4, p, d); }
    for (int s = -1; s <= 1; s += 2) ellip(o, x, V(s * .55f, -.2f, .85f) * sw, V(.2f, .14f, .06f), 6, 3, V(1, .5f, .6f), V(1, .5f, .6f));
    ellip(o, x, V(0, -.35f, .98f * sw), V(.14f, .12f, .05f), 6, 3, V(.3f, .1f, .15f), V(.3f, .1f, .15f));
    foeEyes(o, x, V(0, .2f, .95f * sw), .28f, .11f, V(.6f, .4f, 1));
}
static void drawKite(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a kite ray: a manta made of kite cloth, a ribbon tail streaming
    FOE_H; vec3 c1 = H(V(.45f, .55f, .95f)), c2 = H(V(1, .8f, .35f)), c3 = H(V(1, .45f, .55f)); float f = sinf(t * 3) * .45f;
    ellip(o, x, V(0, 0, .2f), V(.5f, .3f, .9f), 8, 5, c1, c1 * .7f);
    for (int s = -1; s <= 1; s += 2) { vec3 n = x(V(0, .05f, 1.0f)), tip = x(V(s * 2.3f, .3f + f, -.1f)), tl = x(V(0, 0, -.8f)), mid = x(V(s * 1.1f, .15f + f * .5f, .3f));
        wing2(o, n, mid, tl, c1); wing2(o, mid, tip, tl, s > 0 ? c2 : c3); }
    vec3 p = V(0, 0, -.8f); for (int k = 1; k <= 6; k++) { vec3 q = V(sinf(t * 4 - k * .8f) * .4f, sinf(t * 3 - k) * .2f, -.8f - k * .45f); limb(o, x, p, q, .03f, .03f, c3); if (k % 2 == 0) box(o, xfLook(x(q), x.dir(V(0, 0, 1))), V(0, 0, 0), V(.14f, .03f, .06f), k % 4 ? c2 : c1); p = q; }
    for (int s = -1; s <= 1; s += 2) spike(o, x, V(s * .25f, 0, .95f), V(s * .35f, .1f, 1.35f), .08f, 4, c1);
    foeEyes(o, x, V(0, .2f, .9f), .2f, .08f, V(1, .95f, .5f));
}
static void drawUfo(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a flying saucer: a chrome disc, a glass dome with a little green pilot, lights chasing round
    FOE_H; vec3 ch = H(V(.75f, .78f, .85f)), dk = H(V(.4f, .42f, .5f)); Xf r = xfRot(x, V(0, 1, 0), t * 2);
    ellip(o, x, V(0, 0, 0), V(1.7f, .35f, 1.7f), 14, 6, ch, dk, M_CAP2 * 0 + M_LIT);
    ellip(o, x, V(0, .3f, 0), V(.75f, .65f, .75f), 10, 6, V(.55f, .9f, .85f), V(.55f, .9f, .85f), M_LIT, true);
    ellip(o, x, V(0, .45f, .1f), V(.28f, .3f, .28f), 8, 5, H(V(.4f, .95f, .35f)), H(V(.3f, .8f, .3f)));
    for (int s = -1; s <= 1; s += 2) ellip(o, x, V(s * .1f, .55f, .34f), V(.07f, .09f, .04f), 5, 3, V(.02f, .02f, .02f), V(.02f, .02f, .02f), M_EMIT);
    for (int k = 0; k < 10; k++) { float a = k * .628f; bool on = ((int)(t * 8) + k) % 3 == 0; ellip(o, r, V(cosf(a) * 1.45f, -.05f, sinf(a) * 1.45f), V(.12f, .1f, .12f), 5, 3, on ? V(.5f, 1, .5f) : V(.15f, .35f, .2f), on ? V(.5f, 1, .5f) : V(.15f, .35f, .2f), on ? M_EMIT : M_LIT); }
    ellip(o, x, V(0, -.35f, 0), V(.5f, .12f, .5f), 8, 3, V(.4f, 1, .5f), V(.4f, 1, .5f), M_EMIT);
}
static void drawComet(std::vector<Vtx>& o, const Xf& x, float t, float fl) {   // a comet moth: pale wings, an icy glowing head, a long tail of stardust
    FOE_H; vec3 w = H(V(.85f, .90f, 1)), b = H(V(.55f, .65f, .9f)); float f = sinf(t * 10) * .5f;
    ellip(o, x, V(0, 0, 0), V(.3f, .3f, .85f), 8, 5, b, b * .7f);
    ellip(o, x, V(0, .05f, .85f), V(.38f, .38f, .38f), 8, 5, V(.7f, .9f, 1), V(.6f, .8f, 1), M_EMIT);
    for (int s = -1; s <= 1; s += 2) { wing2(o, x(V(s * .2f, .1f, .5f)), x(V(s * 1.8f, .6f + f, .4f)), x(V(s * 1.2f, .1f + f * .6f, -.4f)), w); wing2(o, x(V(s * .2f, 0, -.2f)), x(V(s * 1.2f, .1f + f * .6f, -.4f)), x(V(s * .9f, -.3f + f * .3f, -1.4f)), b);
        limb(o, x, V(s * .12f, .3f, 1.1f), V(s * .55f, .8f, 1.35f), .025f, .025f, w); }
    for (int k = 0; k < 7; k++) { float z = -1.0f - k * .55f, rr = .22f - k * .025f; ellip(o, x, V(sinf(t * 5 + k) * .15f * k / 7, 0, z), V(rr, rr, rr), 5, 3, V(.6f, .8f, 1) * (1 - k * .1f), V(.6f, .8f, 1) * (1 - k * .1f), M_EMIT); }
}

// ---- scenery
static void drawStack(std::vector<Vtx>& o, vec3 base, float h, u32 seed) {   // a sea stack: rock piled up out of the water, grass on top
    vec3 rock = V(.46f, .38f, .34f), rock2 = V(.36f, .30f, .28f), grass = V(.30f, .52f, .26f); float y = base.y; int i = 0; float w = 6 + hashf(seed, 1, 3) * 5;
    while (y < base.y + h && i < 10) { float hh = 3.5f + hashf(seed, i, 7) * 4; float ww = w * (1 - .05f * i) * (.85f + hashf(seed, i, 9) * .3f); Xf x = xfRot(xfAt(V(base.x + (hashf(seed, i, 11) - .5f) * 2, y + hh * .5f, base.z)), V(0, 1, 0), hashf(seed, i, 13) * 3);
        box(o, x, V(0, 0, 0), V(ww * .5f, hh * .5f, ww * .45f), (i & 1) ? rock : rock2); y += hh * .9f; i++; }
    Xf x = xfAt(V(base.x, y, base.z)); ellip(o, x, V(0, 0, 0), V(w * .5f, 1.4f, w * .45f), 8, 4, grass, grass, M_LIT, true);
}
// ---- level 1, the Coral Deep: rock piles grown over with coral, kelp swaying off them, glowing anemones
static void kelp(std::vector<Vtx>& o, vec3 root, float h, float t, u32 seed) {
    int n = 6; float seg = h / n; vec3 p = root; float ph = hashf(seed, 3, 1) * 6.28f;
    for (int i = 0; i < n; i++) { float k = (i + 1.0f) / n; vec3 q = root + V(sinf(t * 1.1f + ph + i * .7f) * 1.6f * k * k, seg * (i + 1), cosf(t * .8f + ph + i * .5f) * .9f * k * k);
        limb(o, xfAt(V(0, 0, 0)), p, q, .32f - .18f * k, .06f, mix(V(.20f, .42f, .16f), V(.42f, .62f, .20f), k)); p = q; }
}
static void coral(std::vector<Vtx>& o, vec3 at, float s, u32 seed) {
    static const vec3 COLS[4] = { { 1.0f, .42f, .55f }, { 1.0f, .62f, .25f }, { .72f, .45f, 1.0f }, { .95f, .85f, .40f } };
    vec3 c = COLS[seed % 4]; Xf x = xfAt(at, s);
    if (seed & 4) {   // brain coral
        ellip(o, x, V(0, 0, 0), V(1.4f, .9f, 1.3f), 10, 6, c, c * .7f, M_LIT, true);
    } else {   // branching coral
        for (int k = 0; k < 5; k++) { float a = k * 1.256f + hashf(seed, k, 2); vec3 tip = V(cosf(a) * .9f, 1.6f + hashf(seed, k, 4), sinf(a) * .9f);
            spike(o, x, V(0, 0, 0), tip, .18f, 5, c); ellip(o, x, tip, V(.2f, .2f, .2f), 6, 4, c * 1.1f, c, M_LIT); }
    }
}
// where drawReef's rock pile ends (the same walk up the stack)
static float reefTop(vec3 base, float h, u32 seed) {
    float y = base.y; int i = 0; while (y < base.y + h && i < 8) { y += (3 + hashf(seed, i, 7) * 3.5f) * .9f; i++; } return y;
}
// a treasure chest, front facing +z (the camera). lid 0 shut .. 1 thrown open. Gold parts use the gold matcap.
static void drawChest(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 at, float s, float lid, bool flash, float t, bool shut) {
    Xf x = xfAt(at, s); vec3 W = V(1, 1, 1);
    vec3 wood = V(.50f, .28f, .12f), wood2 = V(.40f, .21f, .09f); int wm = M_LIT, gm = M_CAP2;
    if (flash) { wood = wood2 = W; wm = M_EMIT; gm = M_EMIT; }
    box(o, x, V(0, .42f, 0), V(.9f, .42f, .58f), wood, wm);
    for (int k = -1; k <= 1; k += 2) box(o, x, V(k * .56f, .42f, 0), V(.09f, .44f, .61f), W, gm);   // straps
    box(o, x, V(0, .06f, 0), V(.93f, .07f, .61f), W, gm);   // base rim
    Xf lx = xfRot(xfMove(x, V(0, .84f, -.58f)), V(1, 0, 0), -lid * 1.95f);   // hinged along the back edge
    box(o, lx, V(0, .17f, .58f), V(.92f, .17f, .60f), wood2, wm);
    ellip(o, lx, V(0, .32f, .58f), V(.92f, .16f, .60f), 10, 4, wood2, wood2, wm, true);   // a rounded top
    for (int k = -1; k <= 1; k += 2) box(o, lx, V(k * .56f, .22f, .58f), V(.09f, .24f, .63f), W, gm);
    box(o, lx, V(0, .05f, 1.19f), V(.13f, .17f, .05f), W, gm);   // the lock plate
    if (lid > .05f) { sprite(g, x(V(0, .95f, 0)), 2.2f * s * lid, G_SOFT, V(1, .78f, .3f), .35f * lid); box(o, x, V(0, .78f, 0), V(.8f, .05f, .5f), V(1, .8f, .3f), M_EMIT); }   // glowing gold heaped inside
    if (shut) {   // a glint now and then, so it reads as something to shoot
        float ph = fmodf(t * .7f, 1.0f); if (ph < .18f) { float k = sinf(ph / .18f * PI); sprite(g, x(V(.5f - ph * 4, .95f, .62f)), .9f * k, G_SOFT, V(1, .95f, .7f), .9f * k); }
        sprite(g, x(V(0, .6f, 0)), 2.6f * s, G_SOFT, V(1, .75f, .3f), .10f + .05f * sinf(t * 3));
    }
}
// a gold coin spinning about the vertical: a flat lens with a raised rim, gold matcap
static void drawCoin(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 at, float r, float spin) {
    Xf x = xfRot(xfAt(at, r), V(0, 1, 0), spin); vec3 W = V(1, 1, 1);
    ellip(o, x, V(0, 0, 0), V(1, 1, .16f), 16, 8, W, W, M_CAP2);
    for (int k = 0; k < 16; k++) { float a = k * PI / 8; box(o, xfRot(xfMove(x, V(cosf(a) * .93f, sinf(a) * .93f, 0)), V(0, 0, 1), a), V(0, 0, 0), V(.09f, .2f, .2f), W, M_CAP2); }
    box(o, x, V(0, 0, 0), V(.16f, .5f, .2f), W, M_CAP2);   // a stamped bar on both faces
    sprite(g, at, r * 3.0f, G_SOFT, V(1, .8f, .3f), .22f);
}
static void drawReef(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 base, float h, u32 seed, float t, bool cap = true) {
    vec3 rock = V(.30f, .34f, .40f), rock2 = V(.24f, .28f, .34f); float y = base.y; int i = 0; float w = 6 + hashf(seed, 1, 3) * 5;
    while (y < base.y + h && i < 8) { float hh = 3 + hashf(seed, i, 7) * 3.5f; float ww = w * (1 - .07f * i) * (.85f + hashf(seed, i, 9) * .3f); Xf x = xfRot(xfAt(V(base.x + (hashf(seed, i, 11) - .5f) * 2, y + hh * .5f, base.z)), V(0, 1, 0), hashf(seed, i, 13) * 3);
        box(o, x, V(0, 0, 0), V(ww * .5f, hh * .5f, ww * .45f), (i & 1) ? rock : rock2);
        if (hashf(seed, i, 17) < .6f) coral(o, x(V(ww * (hashf(seed, i, 19) - .5f) * .6f, hh * .5f, ww * (hashf(seed, i, 23) - .5f) * .5f)), .8f + hashf(seed, i, 29) * .7f, seed + i * 7);
        y += hh * .9f; i++; }
    if (cap) coral(o, V(base.x, y, base.z), 1.6f, seed + 99);
    int nk = 2 + (int)(hashf(seed, 5, 5) * 4);
    for (int k = 0; k < nk; k++) { float a = hashf(seed, k, 31) * 6.28f; kelp(o, V(base.x + cosf(a) * w * .6f, base.y, base.z + sinf(a) * w * .5f), tmin(h * (.8f + hashf(seed, k, 37) * .7f) + 6, 36.0f), t, seed + k); }
    (void)g;
}
static void drawAnemone(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 p, float t, u32 seed) {
    vec3 c = (seed & 1) ? V(.95f, .35f, .75f) : V(.35f, .85f, .95f); Xf x = xfAt(p);
    ellip(o, x, V(0, 0, 0), V(1.2f, 1.4f, 1.2f), 10, 6, c * .6f, c * .4f, M_LIT, true);
    for (int k = 0; k < 9; k++) { float a = k * .698f; vec3 r = V(cosf(a) * .8f, 1.2f, sinf(a) * .8f); vec3 q = r;
        for (int s = 0; s < 3; s++) { float sw = sinf(t * 2 + k + s * .8f + seed) * .35f; vec3 n = q + V(cosf(a) * .5f + sw, .9f, sinf(a) * .5f + sw * .5f); limb(o, x, q, n, .09f, .09f, c); q = n; }
        sprite(g, x(q), .45f, G_SOFT, c, .5f); }
    sprite(g, x(V(0, 2.2f, 0)), 2.6f, G_SOFT, c, .18f);
}
static void drawStack(std::vector<Vtx>& o, vec3 base, float h, u32 seed);
static void drawArch(std::vector<Vtx>& o, vec3 base, u32 seed, bool uw = false, float t = 0) {   // two stacks and a span of rock high over the lane
    static std::vector<Vtx> dummy;
    if (uw) { drawReef(o, dummy, base + V(-27, 0, 0), 30, seed, t); drawReef(o, dummy, base + V(27, 0, 0), 30, seed + 1, t); }
    else { drawStack(o, base + V(-27, 0, 0), 30, seed); drawStack(o, base + V(27, 0, 0), 30, seed + 1); }
    for (int k = 0; k < 5; k++) { float x = -26 + k * 13.0f; Xf xx = xfRot(xfAt(V(base.x + x, base.y + 30 + sinf(k * 1.3f) * 1.2f, base.z)), V(0, 0, 1), (hashf(seed, k, 5) - .5f) * .3f);
        box(o, xx, V(0, 0, 0), V(8, 2.6f + hashf(seed, k, 3), 4.5f), (k & 1) ? V(.40f, .33f, .30f) : V(.34f, .28f, .26f)); }
}
// ---- level 2, the Pillar Straits: stone columns standing in rows across the lane
// a flat-shaded upright prism (n sides), c the middle of its foot. Faceted on purpose: reads as cut stone.
static void prism(std::vector<Vtx>& o, vec3 c, float h, float r, int n, float rot, vec3 col, int m = M_LIT) {
    vec3 lo[12], hi[12]; n = tmin(n, 12);
    for (int i = 0; i < n; i++) { float a = rot + 2 * PI * i / n; lo[i] = c + V(cosf(a) * r, 0, sinf(a) * r); hi[i] = lo[i] + V(0, h, 0); }
    vec3 top = c + V(0, h, 0);
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; quad(o, lo[i], hi[i], hi[j], lo[j], col * (.86f + .14f * hashf(i, n, 3)), m); tri(o, top, hi[j], hi[i], col * 1.08f, m); }
}
static const float PILLAR_TOP = 43;   // how far up a pillar goes: from the sea bed to the surface
// a pillar of the same rock as the Coral Deep's reefs: blue-grey blocks piled up and turned every which way, coral growing
// off the ledges and kelp swaying up its sides. Breakable ones are paler and split by glowing cracks (more as hpK falls).
// It dissolves once it has passed you, so it never fills the screen going past the camera.
static void drawPillar(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 base, float r, u32 seed, bool brk, float flash, float hpK, float t, vec3 cam) {
    size_t s0 = o.size(); vec3 W = V(1, 1, 1);
    vec3 c1 = brk ? V(.50f, .46f, .44f) : V(.30f, .34f, .40f), c2 = brk ? V(.42f, .38f, .37f) : V(.24f, .28f, .34f);
    int m = M_LIT; if (flash > 0) { c1 = c2 = W; m = M_EMIT; }
    float y = base.y; int i = 0;
    while (y < base.y + PILLAR_TOP && i < 14) {
        float hh = 3.0f + hashf(seed, i, 7) * 3.5f, ww = r * (1.5f + hashf(seed, i, 9) * .35f);
        Xf x = xfRot(xfAt(V(base.x + (hashf(seed, i, 11) - .5f) * .3f, y + hh * .5f, base.z)), V(0, 1, 0), hashf(seed, i, 13) * 3);
        box(o, x, V(0, 0, 0), V(ww * .5f, hh * .5f, ww * .45f), (i & 1) ? c1 : c2, m);
        if (!brk && flash <= 0 && hashf(seed, i, 17) < .35f) coral(o, x(V(ww * (hashf(seed, i, 19) - .5f) * .5f, hh * .5f, ww * (hashf(seed, i, 23) - .5f) * .4f)), .45f + hashf(seed, i, 29) * .3f, seed + i * 7);
        y += hh * .9f; i++;
    }
    if (!brk) {
        coral(o, V(base.x, y, base.z), .9f, seed + 99);
        for (int k = 0; k < 2; k++) { float a = hashf(seed, k, 31) * 6.28f; kelp(o, V(base.x + cosf(a) * r * .8f, base.y, base.z - .4f - fabsf(sinf(a)) * r),12 + hashf(seed, k, 37) * 14, t, seed + k); }
    }
    float dz = clampf((base.z - .5f) / 3.5f, 0, 1); dz = dz * dz * (3 - 2 * dz);
    if (dz > 0) { i8 d = (i8)(dz * 127); for (size_t k = s0; k < o.size(); k++) o[k].pad = d; }
    if (!brk || dz >= 1) return;
    // the cracks: zigzags of hot light across the face toward you, around the height the crab flies at
    float pulse = .75f + .25f * sinf(t * 7 + seed % 13), al = (1 - dz) * pulse; vec3 hot = V(1, .52f, .16f);
    int nc = 4 + (int)((1 - hpK) * 4); float cw = .16f + len(base - cam) * .0025f;   // cracks keep a readable width far off
    for (int k = 0; k < nc; k++) {
        float x0 = (hashf(seed, k, 21) - .5f) * r * 1.1f, yA = -5.5f + hashf(seed, k, 23) * 4, yB = yA + 6 + hashf(seed, k, 25) * 6;
        vec3 p = V(base.x + x0, yA, base.z + r * .95f);
        for (int s = 0; s < 5; s++) { vec3 q = V(base.x + clampf(x0 + (hashf(seed, k * 8 + s, 27) - .5f) * r * .9f, -r * .8f, r * .8f), yA + (yB - yA) * (s + 1) / 5, base.z + r * .95f);
            beam(g, p, q, cw, hot, al, cam); p = q; }
    }
    for (int k = 0; k < 3; k++) sprite(g, V(base.x, -3.5f + k * 3.5f, base.z + r), r * 2.4f, G_SOFT, hot, .22f * al);
}
// a friendly jellyfish to collect: aqua bell, gold heart, a pulsing ring round it. Doesn't shoot. s: size
static void drawPickJelly(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 p, float t, float s, float ph) {
    Xf x = xfAt(p, s); float pulse = 1 + sinf(t * 4 + ph) * .1f;
    ellip(o, x, V(0, 0, 0), V(1.05f * pulse, .85f / pulse, 1.05f * pulse), 12, 8, V(.45f, .95f, 1.0f), V(.30f, .72f, .92f), M_LIT, true);
    ellip(o, x, V(0, .1f, 0), V(.42f, .36f, .42f), 8, 6, V(1.0f, .86f, .35f), V(1.0f, .75f, .25f), M_EMIT);
    for (int k = 0; k < 6; k++) { float a = k * 2 * PI / 6 + ph; vec3 q = V(cosf(a) * .7f, -.02f, sinf(a) * .7f);
        for (int sg = 0; sg < 3; sg++) { float sw = sinf(t * 3 + k + sg * .9f + ph) * .22f; vec3 n = q + V(sw * cosf(a + 1.5f), -.5f, sw * sinf(a + 1.5f)); limb(o, x, q, n, .05f, .05f, V(.55f, .95f, 1.0f)); q = n; } }
    sprite(g, p, s * 2.4f, G_SOFT, V(.35f, .9f, 1.0f), .32f);
    float rk = fmodf(t * .9f + ph, 1.0f); sprite(g, p, s * (1.2f + rk * 1.6f), G_RING, V(.5f, 1.0f, .95f), .7f * (1 - rk));
}

// ---- the loading box between levels: neon wireframes on a black, starry void
static void wireLine(std::vector<Vtx>& g, vec3 a, vec3 b, vec3 col, float al, vec3 cam) { float d = len((a + b) * .5f - cam); beam(g, a, b, .045f + d * .0016f, col, al, cam); }
// kind: 0 cube, 1 pyramid, 2 octahedron, 3 icosahedron, 4 a spiky puffdar, 5 a jellyfish
static void drawWire(std::vector<Vtx>& g, int kind, const Xf& x, vec3 col, float al, vec3 cam, float t) {
    auto L = [&](vec3 a, vec3 b) { wireLine(g, x(a), x(b), col, al, cam); };
    static vec3 ico[12]; static int ie[30][2]; static bool init = false;
    if (!init) { init = true; const float f = 1.618034f; int n = 0;
        for (int s1 = -1; s1 <= 1; s1 += 2) for (int s2 = -1; s2 <= 1; s2 += 2) { ico[n++] = V(0, (float)s1, s2 * f); ico[n++] = V((float)s1, s2 * f, 0); ico[n++] = V(s2 * f, 0, (float)s1); }
        for (int i = 0; i < 12; i++) ico[i] = ico[i] * (1 / len(ico[i]));
        int e = 0; for (int i = 0; i < 12; i++) for (int j = i + 1; j < 12; j++) if (len(ico[i] - ico[j]) < 1.1f && e < 30) { ie[e][0] = i; ie[e][1] = j; e++; } }
    switch (kind) {
    case 0: for (int i = 0; i < 8; i++) for (int b = 0; b < 3; b++) { int j = i ^ (1 << b); if (j < i) continue;
            L(V(i & 1 ? 1.f : -1.f, i & 2 ? 1.f : -1.f, i & 4 ? 1.f : -1.f), V(j & 1 ? 1.f : -1.f, j & 2 ? 1.f : -1.f, j & 4 ? 1.f : -1.f)); } break;
    case 1: { vec3 b[4] = { V(-1, -1, -1), V(1, -1, -1), V(1, -1, 1), V(-1, -1, 1) }, top = V(0, 1.2f, 0); for (int i = 0; i < 4; i++) { L(b[i], b[(i + 1) % 4]); L(b[i], top); } } break;
    case 2: { vec3 P[6] = { V(1, 0, 0), V(-1, 0, 0), V(0, 1.3f, 0), V(0, -1.3f, 0), V(0, 0, 1), V(0, 0, -1) };
        for (int i = 0; i < 6; i++) for (int j = i + 1; j < 6; j++) if (i / 2 != j / 2) L(P[i], P[j]); } break;
    case 3: case 4: for (int e = 0; e < 30; e++) L(ico[ie[e][0]], ico[ie[e][1]]);
        if (kind == 4) for (int i = 0; i < 12; i++) L(ico[i], ico[i] * (1.55f + .1f * sinf(t * 3 + i))); break;
    default: {   // a jelly: dome rings, ribs, wavy tentacles
        for (int r = 0; r < 3; r++) { float el = r * .45f, rr = cosf(el), yy = sinf(el) * .8f; for (int k = 0; k < 12; k++) { float a0 = k * PI / 6, a1 = (k + 1) * PI / 6; L(V(cosf(a0) * rr, yy, sinf(a0) * rr), V(cosf(a1) * rr, yy, sinf(a1) * rr)); } }
        for (int k = 0; k < 6; k++) { float a = k * PI / 3; vec3 p = V(cosf(a), 0, sinf(a));
            for (int s = 0; s < 3; s++) { float e1 = (s + 1) * .45f; vec3 q = V(cosf(a) * cosf(e1), sinf(e1) * .8f, sinf(a) * cosf(e1)); L(p, q); p = q; }
            p = V(cosf(a) * .8f, 0, sinf(a) * .8f); for (int s = 0; s < 4; s++) { vec3 q = p + V(sinf(t * 2.5f + k + s) * .15f, -.45f, 0); L(p, q); p = q; } }
    } break;
    }
}
static void drawBuoy(std::vector<Vtx>& o, std::vector<Vtx>& g, vec3 p, float t, u32 seed) {
    float bob = sinf(t * 2 + seed) * .25f; Xf x = xfRot(xfAt(p + V(0, bob, 0)), V(0, 0, 1), sinf(t * 1.3f + seed) * .12f);
    ellip(o, x, V(0, 0, 0), V(1.0f, .6f, 1.0f), 8, 4, V(.95f, .25f, .15f), V(.95f, .25f, .15f), M_LIT, true);
    box(o, x, V(0, 1.6f, 0), V(.22f, 1.2f, .22f), V(.95f, .92f, .88f)); box(o, x, V(0, 2.2f, 0), V(.26f, .3f, .26f), V(.95f, .25f, .15f));
    if (fmodf(t + seed * .37f, 1.6f) < .5f) sprite(g, x(V(0, 3.1f, 0)), 1.1f, G_SOFT, V(1.0f, .85f, .3f), .9f);
}
