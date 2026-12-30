// people.h - moves the people. Each one is a single skin with bones in it (tools\people.py); arms and legs are two-bone chains
// that reach for a point and never stretch. The bones go to the shader as "where it is now" times "where it was when sculpted".
#pragma once
#include "render.h"

static M34 rotAxis(vec3 a, float g) { float c = cosf(g), s = sinf(g), k = 1 - c; M34 m = { V(c + a.x * a.x * k, a.x * a.y * k + a.z * s, a.x * a.z * k - a.y * s), V(a.x * a.y * k - a.z * s, c + a.y * a.y * k, a.y * a.z * k + a.x * s), V(a.x * a.z * k + a.y * s, a.y * a.z * k - a.x * s, c + a.z * a.z * k), V(0, 0, 0) }; return m; }
static vec3 flatDir(float yaw) { return V(sinf(yaw), 0, cosf(yaw)); }
enum { HAND_RELAX, HAND_FORK, HAND_FLAT };
struct Look { int who = 0; u32 col[4] = { ~0u, ~0u, ~0u, ~0u }; float size = 1; };   // skin, hair, top, legs
struct Hand { vec3 p, F, N; int fork = 0; };   // wrist, where the fingers point, where the palm looks (world), and what the hand does
struct Pose { float hip = 0.86f, leanF = 0, leanS = 0, twist = 0; vec3 look = { 0, 1, 1 }; Hand h[2]; vec3 foot[2]; float legYaw = 0; int mouth = 0; float lid = 0, brow = 0, nod = 0; };   // [0] right, [1] left

static const float BELLY[P_N] = { 0, .15f, .95f, 0, .55f, 0, .5f, -.15f, .3f, 0, .1f, 0, .35f, .45f, 0, 1 };   // so hands stay in front of it
static u32 packCol(vec3 c) { return 0xff000000u | (u32)(clampf(c.x, 0, 1) * 255 + .5f) | (u32)(clampf(c.y, 0, 1) * 255 + .5f) << 8 | (u32)(clampf(c.z, 0, 1) * 255 + .5f) << 16; }
static Look lookOf(int who) { Look l; l.who = who; l.col[0] = l.col[1] = l.col[2] = l.col[3] = 0; return l; }   // 0: as designed
// the second time somebody of a kind comes in they are somebody else: other clothes, hair and skin
static Look randomLook(Rng& r, int who, bool again) {
    Look l = lookOf(who); l.size = r.f(.95f, 1.05f); if (!again) return l;
    static const u32 SK[7] = { 0xf0c09a, 0xe2a67c, 0xc98660, 0x9a5e3c, 0x7a4a2c, 0xf4cdb0, 0xd89a72 }, HA[7] = { 0x2a1a12, 0x4a2a18, 0x8a4a20, 0xc08a3c, 0x1c1614, 0x7a6a5c, 0x9a4420 }, OLD[3] = { 0xd8d4cc, 0xb8b4b0, 0xe6d8c4 }, SH[10] = { 0xc8581e, 0xe0a030, 0x7a8232, 0x9a3a28, 0xe8d8b0, 0x3f6a7c, 0x3e6a52, 0x8a3a5a, 0x8aa6a8, 0x5a3a6a }, PA[6] = { 0x5a3a24, 0x3e4a5c, 0x7a5a34, 0x4a2c22, 0x6a6a44, 0x8a7a5a };
    l.col[0] = HEX(SK[r.i(7)]); l.col[1] = who == P_GRANNY ? HEX(OLD[r.i(3)]) : HEX(HA[r.i(7)]); l.col[2] = HEX(who == P_BUSINESS || who == P_GRANNY ? 0xf4efe2 : SH[r.i(10)]); l.col[3] = HEX(PA[r.i(6)]);
    if (who == P_BEEHIVE || who == P_GLAM) l.col[3] = l.col[0]; if (who == P_JOGGER) l.col[3] = l.col[2]; if (who == P_HIPPIE) l.col[2] = HEX(r.f() < .5f ? 0xf2e2c0 : 0xf0c890); if (who == P_HIPPIE || who == P_TEEN || who == P_TRUCKER) l.col[3] = HEX(r.f() < .6f ? 0x4a6484 : 0x33445c); return l;
}
struct PeopleDraw {
    FrameIn* fi; const Models* mdl = 0; vec3 headAt = { 0, 0, 0 };
    static M34 along(vec3 a, vec3 b, vec3 pole) { M34 m; m.y = norm(b - a); m.x = norm(cross(m.y, pole)); m.z = cross(m.x, m.y); m.t = a; return m; }
    // joint of a chain a - j - b with bone lengths l1, l2; b is pulled in if it is out of reach
    static vec3 joint(vec3 a, vec3& b, float l1, float l2, vec3 pole) { vec3 d = b - a; float l = len(d), mx = (l1 + l2) * .995f; if (l > mx) { b = a + d * (mx / l); l = mx; d = b - a; } float mn = fabsf(l1 - l2) + .02f; if (l < mn) { d = d * (mn / tmax(l, 1e-4f)); l = mn; b = a + d; } vec3 u = d * (1 / l); float x = (l1 * l1 - l2 * l2 + l * l) / (2 * l), h = sqrtf(tmax(0.0f, l1 * l1 - x * x)); vec3 q = pole - u * dot(pole, u); return a + u * x + norm(q) * h; }
    static M34 undo(const M34& m) { M34 r; r.x = V(m.x.x, m.y.x, m.z.x); r.y = V(m.x.y, m.y.y, m.z.y); r.z = V(m.x.z, m.y.z, m.z.z); r.t = V(-dot(m.x, m.t), -dot(m.y, m.t), -dot(m.z, m.t)); return r; }   // of a frame without scale
    static M34 turnTo(vec3 a, vec3 b) { vec3 c = cross(a, b); float s = len(c); return s < 1e-4f ? mI() : rotAxis(c * (1 / s), atan2f(s, dot(a, b))); }   // the smallest rotation from one direction to the other
    // where the head is; it turns toward what it looks at, as far as a neck goes
    static M34 headOf(float Z, vec3 at, float yaw, const Pose& P) { M34 N0 = mT(at.x, at.y, at.z) * mRY(yaw) * mS(Z) * mT(0, P.hip, 0) * mRY(P.twist) * mRZ(P.leanS) * mRX(P.leanF) * mT(0, .425f, .004f); vec3 d = P.look - mpt(N0, V(0, .22f, 0)); float ly = atan2f(dot(d, norm(N0.x)), dot(d, norm(N0.z))), lp = -asinf(clampf(dot(norm(d), norm(N0.y)), -1, 1)); return N0 * mRY(clampf(ly * .8f, -1.15f, 1.15f)) * mRX(clampf(lp * .75f, -.65f, .55f) + P.nod); }
    void draw(const Look& L, vec3 at, float yaw, const Pose& P) {
        const float Z = L.size; M34 root = mT(at.x, at.y, at.z) * mRY(yaw) * mS(Z), B = root * mT(0, P.hip, 0) * mRY(P.twist) * mRZ(P.leanS) * mRX(P.leanF), W[B_N]; W[B_BODY] = B; const vec3 bx = norm(B.x), by = norm(B.y), bz = norm(B.z);
        M34 legs = root * mRY(P.legYaw); vec3 fwd = norm(legs.z); for (int s = 0; s < 2; s++) { float x = s ? .078f : -.078f; vec3 a = mpt(root, V(x * cosf(P.legYaw), P.hip - .01f, x * -sinf(P.legYaw))), b = P.foot[s]; vec3 pole = norm(fwd + V(0, P.hip < .7f ? .9f : .1f, 0) + norm(root.x) * (s ? .10f : -.10f)), j = joint(a, b, THIGH * Z, SHIN * Z, pole); W[B_TH + 3 * s] = along(a, j, fwd) * mS(Z); W[B_SH + 3 * s] = along(j, b, fwd) * mS(Z); M34 f; f.y = V(0, 1, 0); f.z = fwd; f.x = cross(f.y, f.z); f.t = b; W[B_FT + 3 * s] = f * mS(Z); }
        for (int s = 0; s < 2; s++) { float sx = s ? 1.f : -1.f; vec3 a = mpt(B, V(sx * .195f, .368f, 0)), b = P.h[s].p; vec3 pole = bx * (sx * .55f) - by * 1.0f - bz * .45f, j = joint(a, b, UARM * Z, FARM * Z, pole), u = norm(j - a), w = norm(b - j); M34 bd; bd.x = bx; bd.y = by; bd.z = bz; bd.t = V(0, 0, 0); M34 r0 = mdl->sk[L.who].rest[B_UA + 3 * s]; r0.t = V(0, 0, 0); M34 ua = bd * turnTo(r0.y, norm(V(dot(u, bx), dot(u, by), dot(u, bz)))) * r0, fa = turnTo(u, w) * ua; ua.t = a; fa.t = j; W[B_UA + 3 * s] = ua * mS(Z); W[B_FA + 3 * s] = fa * mS(Z);   // no twist in the sleeves
            M34 h; h.y = norm(P.h[s].F); vec3 N = P.h[s].N - h.y * dot(P.h[s].N, h.y); h.z = norm(N); h.x = cross(h.y, h.z) * (s ? -1.f : 1.f); h.t = b; W[B_HA + 3 * s] = h * mS(Z); fi->put(M_HAND + P.h[s].fork, W[B_HA + 3 * s], L.col[0] ? L.col[0] : packCol(mdl->sk[L.who].col[0])); if (P.h[s].fork == HAND_FORK) fi->put(M_FORK, W[B_HA + 3 * s]); }
        M34 H = headOf(Z, at, yaw, P); headAt = mpt(H, V(0, .22f, 0)); W[B_HEAD] = H;
        const Skel& K = mdl->sk[L.who]; for (int s = 0; s < 2; s++) { float sx = s ? 1.f : -1.f; M34 E = H * mT(sx * .047f, .222f, .088f); vec3 q = P.look - E.t; float ey = clampf(atan2f(dot(q, norm(E.x)), tmax(.05f, dot(q, norm(E.z)))), -.42f, .42f), ep = clampf(-asinf(clampf(dot(norm(q), norm(E.y)), -1, 1)), -.32f, .32f); W[B_EY + s] = E * mRY(ey) * mRX(ep); W[B_LI + s] = E * mRX(lerpf(-.85f, .72f, clampf(P.lid, 0, 1)) + tmax(ep, 0.0f) * .5f * (1 - P.lid)); vec3 o = K.rest[B_BR + s].t - K.rest[B_HEAD].t; W[B_BR + s] = H * mT(o.x, o.y + P.brow * .013f, o.z - P.brow * .0035f) * mRZ(-sx * .16f * P.brow); }
        // four numbers a color, five colors; then three rows a bone
        std::vector<float>& O = fi->bones; float base = (float)(FrameIn::BONES + O.size() / 4); auto four = [&](float a, float b, float c, float g) { O.push_back(a); O.push_back(b); O.push_back(c); O.push_back(g); }; four(1, 1, 1, 1); for (int i = 0; i < 4; i++) { u32 c = L.col[i]; vec3 v = c ? V((c & 255) / 255.f, (c >> 8 & 255) / 255.f, (c >> 16 & 255) / 255.f) : K.col[i]; four(v.x, v.y, v.z, 1); }
        for (int i = 0; i < B_N; i++) { M34 m = W[i] * undo(K.rest[i]); four(m.x.x, m.y.x, m.z.x, m.t.x); four(m.x.y, m.y.y, m.z.y, m.t.y); four(m.x.z, m.y.z, m.z.z, m.t.z); }
        vec3 c = V(fi->main.eye[0], fi->main.eye[1], fi->main.eye[2]) - headAt; bool less = dot(c, c) > 6.5f * 6.5f; fi->put(M_PERSON + L.who * 4, mI(), ~0u, 0, 1, less, base); fi->put(M_PERSON + L.who * 4 + 1 + P.mouth, mI(), ~0u, 0, 1, less, base);
    }
};
