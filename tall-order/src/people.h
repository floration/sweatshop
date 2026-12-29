// people.h - puts a person together out of parts. Bones never stretch: arms and legs are two-bone chains that reach for a point.
#pragma once
#include "render.h"

static M34 rotAxis(vec3 a, float g) { float c = cosf(g), s = sinf(g), k = 1 - c; M34 m = { V(c + a.x * a.x * k, a.x * a.y * k + a.z * s, a.x * a.z * k - a.y * s), V(a.x * a.y * k - a.z * s, c + a.y * a.y * k, a.y * a.z * k + a.x * s), V(a.x * a.z * k + a.y * s, a.y * a.z * k - a.x * s, c + a.z * a.z * k), V(0, 0, 0) }; return m; }
static vec3 flatDir(float yaw) { return V(sinf(yaw), 0, cosf(yaw)); }
struct Look { u32 skin = ~0u, hair = ~0u, shirt = ~0u, pants = ~0u, shoe = ~0u; int hairKind = 0; bool fat = false, stache = false, glasses = false, waiter = false, chef = false, bare = false; float size = 1; };
struct Hand { vec3 p, F, N; int fork = 0; };   // wrist, where the fingers point, where the palm looks (world)
struct Pose { float hip = 0.86f, leanF = 0, leanS = 0, twist = 0; vec3 look = { 0, 1, 1 }; Hand h[2]; vec3 foot[2]; float legYaw = 0; int mouth = 0; float lid = 0, brow = 0, nod = 0; };   // [0] right, [1] left

static Look randomLook(Rng& r) {
    static const u32 SK[6] = { 0xf0c09a, 0xe2a67c, 0xc98660, 0x9a5e3c, 0x6e4028, 0xf4cdb0 }, HA[7] = { 0x2a1a12, 0x4a2a18, 0x8a4a20, 0xc08a3c, 0x1c1614, 0x9a9088, 0xb8481c }, SH[9] = { 0xc8581e, 0xe0a030, 0x7a8232, 0x9a3a28, 0xe8d8b0, 0x4a6670, 0x3e6a52, 0x7a4a5a, 0x8aa6a8 }, PA[5] = { 0x5a3a24, 0x3e4a5c, 0x7a5a34, 0x4a2c22, 0x6a6a44 };
    Look l; l.skin = HEX(SK[r.i(6)]); l.hair = HEX(HA[r.i(7)]); l.shirt = HEX(SH[r.i(9)]); l.pants = HEX(PA[r.i(5)]); l.shoe = HEX(r.f() < .5f ? 0x3a2014 : 0x7a4424); l.hairKind = r.i(6); l.fat = r.f() < .3f; l.stache = (l.hairKind == 0 || l.hairKind == 1 || l.hairKind == 4) && r.f() < .55f; l.glasses = r.f() < .28f; l.bare = r.f() < .4f; l.size = r.f(.95f, 1.05f); return l;
}
struct PeopleDraw {
    FrameIn* fi; vec3 headAt = { 0, 0, 0 };
    static M34 along(vec3 a, vec3 b, vec3 pole) { M34 m; m.y = norm(b - a); m.x = norm(cross(m.y, pole)); m.z = cross(m.x, m.y); m.t = a; return m; }
    // joint of a chain a - j - b with bone lengths l1, l2; b is pulled in if it is out of reach
    static vec3 joint(vec3 a, vec3& b, float l1, float l2, vec3 pole) { vec3 d = b - a; float l = len(d), mx = (l1 + l2) * .995f; if (l > mx) { b = a + d * (mx / l); l = mx; d = b - a; } float mn = fabsf(l1 - l2) + .02f; if (l < mn) { d = d * (mn / tmax(l, 1e-4f)); l = mn; b = a + d; } vec3 u = d * (1 / l); float x = (l1 * l1 - l2 * l2 + l * l) / (2 * l), h = sqrtf(tmax(0.0f, l1 * l1 - x * x)); vec3 q = pole - u * dot(pole, u); return a + u * x + norm(q) * h; }
    void draw(const Look& L, vec3 at, float yaw, const Pose& P) {
        auto put = [&](int m, const M34& x, u32 c = ~0u, int k = 0) { fi->put(m, x, c, k); }; M34 root = mT(at.x, at.y, at.z) * mRY(yaw) * mS(L.size), B = root * mT(0, P.hip, 0) * mRY(P.twist) * mRZ(P.leanS) * mRX(P.leanF);
        put(L.fat ? M_TORSO2 : M_TORSO, B, L.shirt); if (L.waiter) { put(M_VEST, B); put(M_APRON, B); put(M_BOWTIE, B * mT(0, .425f, .078f)); } if (L.chef) put(M_APRON, B * mT(0, .22f, 0) * mS(1.06f, 1.5f, 1.12f));
        // legs first come from hips under the shirt
        M34 legs = root * mRY(P.legYaw); vec3 fwd = norm(legs.z); for (int s = 0; s < 2; s++) { float x = s ? .078f : -.078f; vec3 a = mpt(root, V(x * cosf(P.legYaw), P.hip - .01f, x * -sinf(P.legYaw))), b = P.foot[s]; vec3 pole = norm(fwd + V(0, P.hip < .7f ? .9f : .1f, 0) + norm(root.x) * (s ? .10f : -.10f)), j = joint(a, b, THIGH * L.size, SHIN * L.size, pole); put(M_THIGH, along(a, j, fwd) * mS(L.size), L.pants); put(M_SHIN, along(j, b, fwd) * mS(L.size), L.pants); M34 f; f.y = V(0, 1, 0); f.z = fwd; f.x = cross(f.y, f.z); f.t = b; put(M_SHOE, f * mS(L.size), L.shoe); }
        // arms
        for (int s = 0; s < 2; s++) { float sx = s ? 1.f : -1.f; vec3 a = mpt(B, V(sx * .195f, .368f, 0)), b = P.h[s].p; vec3 pole = norm(B.x) * (sx * .55f) - norm(B.y) * 1.0f - norm(B.z) * .45f, j = joint(a, b, UARM * L.size, FARM * L.size, pole); put(M_UARM, along(a, j, norm(B.z)) * mS(L.size), L.shirt); bool bare = L.bare && !L.waiter && !L.chef; put(M_FARM, along(j, b, norm(B.z)) * mS(L.size * (bare ? .86f : 1), L.size, L.size * (bare ? .86f : 1)), bare ? L.skin : L.shirt, bare ? KSKIN : 0);
            M34 h; h.y = norm(P.h[s].F); vec3 N = P.h[s].N - h.y * dot(P.h[s].N, h.y); h.z = norm(N); h.x = cross(h.y, h.z) * (s ? -1.f : 1.f); h.t = b; put(P.h[s].fork ? M_FORKH : M_HAND, h * mS(L.size), L.skin); if (P.h[s].fork) put(M_FORK, h * mS(L.size)); }
        // head turns toward what it looks at, as far as a neck goes; the eyes do the rest
        M34 N0 = B * mT(0, .455f, .004f); vec3 e = mpt(N0, V(0, .22f, 0)), d = P.look - e; float ly = atan2f(dot(d, norm(N0.x)), dot(d, norm(N0.z))), lp = -asinf(clampf(dot(norm(d), norm(N0.y)), -1, 1)), hy = clampf(ly * .8f, -1.15f, 1.15f), hp = clampf(lp * .75f, -.65f, .55f) + P.nod; M34 H = N0 * mRY(hy) * mRX(hp); headAt = mpt(H, V(0, .22f, 0));
        put(M_HEAD, H, L.skin); if (L.chef) put(M_CHEFHAT, H); if (!L.chef || L.hairKind == 4) put(M_HAIR + L.hairKind, H, L.hair); if (L.stache) put(M_STACHE, H * mT(0, .150f, .124f), L.hair); if (L.glasses) put(M_GLASSES, H * mT(0, .226f, .140f));
        for (int s = -1; s <= 1; s += 2) { M34 E = H * mT(s * .049f, .226f, .098f); vec3 q = P.look - E.t; float ey = clampf(atan2f(dot(q, norm(E.x)), tmax(.05f, dot(q, norm(E.z)))), -.55f, .55f), ep = clampf(-asinf(clampf(dot(norm(q), norm(E.y)), -1, 1)), -.45f, .45f); put(M_EYE, E * mRY(ey) * mRX(ep)); put(M_LID, E * mRX(lerpf(-.75f, .95f, P.lid) + ep * .4f), L.skin); put(M_BROW, H * mT(s * .050f, .280f + P.brow * .020f, .108f - P.brow * .006f) * mRZ(-s * (.10f + .22f * P.brow)), L.hair); }
        put(P.mouth == 0 ? M_SMILE : P.mouth == 1 ? M_GASP : M_FLAT, H * mT(0, P.mouth == 1 ? .106f : .115f, P.mouth == 1 ? .1165f : .119f) * mRX(P.mouth == 1 ? .42f : .25f));
    }
};
