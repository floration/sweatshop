// people.h - a small skeleton posed by formula. No animation data: every stance, run, hurl and swing is a function of time.
// Body space: +x is the person's right, +y up, +z the way they face. Left-handers are mirrored right-handers.
#pragma once
#include "ui.h"

struct Pose { float twist, bend, side, head, sp[2], sr[2], el[2], hp[2], kn[2], lift, padYaw, padPitch; };   // [0] right, [1] left
static inline float ss(float a, float b, float x) { return smooth(a, b, x); }
static Pose blend(const Pose& a, const Pose& b, float t) { Pose o; const float* x = (const float*)&a; const float* y = (const float*)&b; float* z = (float*)&o; for (size_t i = 0; i < sizeof(Pose) / 4; i++) z[i] = lerpf(x[i], y[i], t); return o; }
static Pose posePerson(int anim, float t, float seed) {
    Pose p; memset(&p, 0, sizeof p); float br = sinf(t * 2.2f + seed); p.sr[0] = p.sr[1] = .14f; p.el[0] = p.el[1] = .25f; p.hp[0] = p.hp[1] = .03f; p.kn[0] = p.kn[1] = .06f; p.bend = .03f + .015f * br; p.padPitch = -1.2f;
    switch (anim) {
    case A_READY: { float s = sinf(t * 3 + seed) * .06f; p.hp[0] = p.hp[1] = .85f + s; p.kn[0] = p.kn[1] = 1.15f + s; p.bend = .62f; p.head = -.45f; p.sp[0] = p.sp[1] = .75f; p.el[0] = p.el[1] = .7f; p.sr[0] = p.sr[1] = .22f; break; }
    case A_WALK: case A_RUN: { float w = anim == A_RUN ? 1.0f : .5f, a = t * (anim == A_RUN ? 11.5f : 6.5f) + seed, sn = sinf(a), cs = cosf(a); p.hp[0] = .25f * w + .95f * w * sn; p.hp[1] = .25f * w - .95f * w * sn; p.kn[0] = .3f + 1.35f * w * tmax(0.0f, cs); p.kn[1] = .3f + 1.35f * w * tmax(0.0f, -cs);
        p.sp[0] = -1.0f * w * sn; p.sp[1] = 1.0f * w * sn; p.el[0] = p.el[1] = .4f + 1.1f * w; p.twist = .16f * w * sn; p.bend = .24f * w; p.head = -.16f * w; p.lift = .06f * w * fabsf(sn); break; }
    case A_CROUCH: p.hp[0] = p.hp[1] = 1.85f; p.kn[0] = p.kn[1] = 2.45f; p.bend = .32f; p.head = -.1f; p.sp[1] = 1.25f; p.el[1] = .35f + .05f * br; p.sr[1] = -.1f; p.sp[0] = .5f; p.el[0] = 1.2f; break;
    case A_HOLD: p.sp[0] = p.sp[1] = .8f; p.el[0] = p.el[1] = 1.3f; p.sr[0] = p.sr[1] = -.1f; p.kn[0] = .25f; p.hp[0] = .15f; break;
    case A_CATCH: { float u = ss(0, .12f, t); p.sp[1] = 2.7f * u; p.sp[0] = 2.3f * u; p.el[0] = p.el[1] = .4f; p.head = -.5f * u; p.bend = -.08f; p.hp[0] = .2f; p.kn[0] = .4f; break; }
    case A_CHEER: { float j = fabsf(sinf(t * 6 + seed)); p.sp[0] = 2.8f + .2f * j; p.sp[1] = 2.7f - .2f * j; p.sr[0] = p.sr[1] = .35f; p.el[0] = p.el[1] = .3f; p.lift = .22f * j; p.hp[0] = p.hp[1] = .2f * (1 - j); p.kn[0] = p.kn[1] = .35f * (1 - j); p.head = -.2f; break; }
    case A_SAD: p.bend = .35f; p.head = .5f; p.sp[0] = p.sp[1] = .2f; p.sr[0] = p.sr[1] = -.02f; break;
    case A_THROW: { float u = ss(0, .22f, t); p.sp[0] = lerpf(-3.5f, -5.7f, u); p.el[0] = lerpf(1.2f, .2f, u); p.twist = lerpf(.7f, -.6f, u); p.bend = lerpf(-.05f, .4f, u); p.hp[1] = .55f; p.kn[1] = .35f; p.hp[0] = -.4f; p.kn[0] = .25f; p.sp[1] = lerpf(1.2f, -.3f, u); p.el[1] = .8f; break; }
    case A_HURL: {   // knee up, stride, arm over the top; the ball leaves the hand at WINDUP
        float lift = ss(0, .4f, t) * (1 - ss(.55f, .85f, t)), stride = ss(.55f, .95f, t), whip = ss(.72f, WINDUP + .03f, t), fol = ss(WINDUP, WINDUP + .35f, t), done = ss(WINDUP + .5f, WINDUP + 1.0f, t);
        p.hp[1] = 1.65f * lift + .75f * stride; p.kn[1] = 1.8f * lift + .5f * stride; p.hp[0] = -.55f * stride + .7f * fol; p.kn[0] = .25f + .3f * stride + .5f * fol; p.twist = .75f * ss(.2f, .6f, t) - 1.35f * whip; p.bend = -.12f * lift + .5f * whip + .35f * fol; p.head = -.3f * whip - .2f * fol;
        p.sp[0] = .9f * ss(0, .3f, t) - 1.9f * ss(.4f, .75f, t) - 3.35f * whip - 1.3f * fol; p.el[0] = 1.5f - .9f * ss(.4f, .7f, t) + .8f * ss(.7f, .85f, t) - 1.1f * whip; p.sr[0] = .1f + .3f * whip * (1 - fol); p.sp[1] = 1.0f * ss(0, .3f, t) + .6f * ss(.5f, .8f, t) - 1.6f * whip; p.el[1] = 1.4f - .9f * ss(.5f, .8f, t) + .8f * whip;
        if (done > 0) { Pose r = posePerson(A_READY, t, seed); r.sp[0] -= 2 * PI; p = blend(p, r, done); } break; }
    case A_STANCE: case A_SWING: {
        float w = anim == A_SWING ? ss(.03f, .24f, t) : 0, up = anim == A_SWING ? ss(0, .1f, t) : 0, sway = anim == A_STANCE ? sinf(t * 2.6f) : 0;
        p.hp[0] = .42f - .3f * w; p.hp[1] = .42f; p.kn[0] = .62f - .1f * w; p.kn[1] = .62f - .35f * w; p.bend = .24f - .05f * w; p.twist = .55f + .04f * sway - 1.75f * w; p.head = -.1f;
        p.sp[0] = lerpf(1.05f, 1.35f, up); p.sr[0] = lerpf(.45f, .0f, up); p.el[0] = lerpf(1.75f, .35f, up); p.sp[1] = 1.35f; p.sr[1] = lerpf(-.55f, -.25f, up); p.el[1] = lerpf(.95f, .3f, up);
        p.padYaw = lerpf(2.3f, -2.3f, w); p.padPitch = lerpf(1.0f + .07f * sway, -.08f, up); if (anim == A_SWING) { float e = ss(.24f, .45f, t); p.padPitch += .7f * e; } break; }
    default: break;
    }
    return p;
}

struct Xf { m3 r; vec3 t; };
static inline m3 mm(const m3& a, const m3& b) { m3 o; for (int i = 0; i < 3; i++) o.c[i] = mul(a, b.c[i]); return o; }
static inline m3 rx(float a) { return qmat(qaxis(V(1, 0, 0), a)); }
static inline m3 ry(float a) { return qmat(qaxis(V(0, 1, 0), a)); }
static inline m3 rz(float a) { return qmat(qaxis(V(0, 0, 1), a)); }
static inline m3 ident3() { m3 m; m.c[0] = V(1, 0, 0); m.c[1] = V(0, 1, 0); m.c[2] = V(0, 0, 1); return m; }
static inline vec3 pt(const Xf& x, vec3 p) { return x.t + mul(x.r, p); }

static void putInst(FrameDesc& F, int mesh, const m3& R, vec3 s, vec3 t, Col tint, float mat, float glow = 0, float rndv = 0, Col ext = C(1, 1, 1), float flash = 0) {
    Inst k; for (int i = 0; i < 3; i++) { k.r[i * 4 + 0] = comp(R.c[0], i) * s.x; k.r[i * 4 + 1] = comp(R.c[1], i) * s.y; k.r[i * 4 + 2] = comp(R.c[2], i) * s.z; k.r[i * 4 + 3] = comp(t, i); }
    k.tint[0] = tint.r; k.tint[1] = tint.g; k.tint[2] = tint.b; k.tint[3] = 1; k.misc[0] = mat; k.misc[1] = glow; k.misc[2] = flash; k.misc[3] = rndv; k.ext[0] = ext.r; k.ext[1] = ext.g; k.ext[2] = ext.b; k.ext[3] = 0; F.inst[mesh].push_back(k);
}
static const float SKIN[6][3] = { { .92f, .72f, .58f }, { .82f, .60f, .45f }, { .68f, .46f, .32f }, { .52f, .33f, .22f }, { .38f, .23f, .15f }, { .26f, .16f, .11f } };

struct Look { Col shirt, trim, pants, skin; float h; bool mirror, cap, mitt, paddle; int num; float seed; };
struct Hands { vec3 r, l; };
// draws one person; returns where the hands ended up
static Hands drawPerson(FrameDesc& F, vec3 p, float yaw, const Pose& o, const Look& L) {
    Xf B; vec3 rt = V(cosf(yaw), 0, sinf(yaw)); if (L.mirror) rt = -rt; B.r.c[0] = rt; B.r.c[1] = V(0, 1, 0); B.r.c[2] = V(sinf(yaw), 0, -cosf(yaw)); B.t = p; vec3 S = V(L.h, L.h, L.h);
    float legs = 0; for (int i = 0; i < 2; i++) legs = tmax(legs, .44f * cosf(o.hp[i]) + .47f * cosf(o.hp[i] - o.kn[i])); float ph = (legs + o.lift) * L.h;
    Xf pel; pel.r = mm(B.r, ry(o.twist * .35f)); pel.t = pt(B, V(0, ph, 0)); putInst(F, M_PELVIS, pel.r, S, pel.t, L.pants, 2, 0, 0, L.trim);
    for (int i = 0; i < 2; i++) { float sx = i ? -1.0f : 1.0f; Xf th; th.r = mm(pel.r, mm(rz(sx * .07f), rx(-o.hp[i]))); th.t = pt(pel, V(sx * .09f, -.04f, 0) * L.h); putInst(F, M_THIGH, th.r, S, th.t, L.pants, 2);
        Xf sh; sh.r = mm(th.r, rx(o.kn[i])); sh.t = pt(th, V(0, -.44f, 0) * L.h); putInst(F, M_SHIN, sh.r, S, sh.t, L.shirt, 2, 0, 0, L.trim); }
    Xf to; to.r = mm(B.r, mm(ry(o.twist), rx(o.bend))); to.t = pel.t; putInst(F, M_TORSO, to.r, S, to.t, L.shirt, 2, 0, 0, L.trim);
    Xf he; he.r = mm(B.r, mm(ry(o.twist * .3f), rx(o.bend * .5f + o.head))); he.t = pt(to, V(0, .54f, 0) * L.h); putInst(F, M_HEAD, he.r, S, he.t, L.skin, 3); if (L.cap) putInst(F, M_CAP, he.r, S, he.t, L.shirt, 2, 0, 0, L.trim);
    if (L.num >= 0) { char s[4]; snprintf(s, sizeof s, "%d", L.num); int tw = -1; for (const char* c = s; *c; c++) tw += g_font.get(*c).skW + 1; float cs = .03f * L.h, x0 = tw * cs * .5f; m3 R = to.r; if (L.mirror) R.c[0] = -R.c[0];
        for (const char* c = s; *c; c++) { const FontGlyph& g = g_font.get(*c); for (int cy = 0; cy < 7; cy++) for (int cx = 0; cx < g.skW; cx++) if (g.sk[cy] >> cx & 1) { vec3 q = V(-(x0 - (cx + .5f) * cs), .40f * L.h - cy * cs, -.119f * L.h); putInst(F, M_CUBE, R, V(cs, cs, .014f), to.t + mul(R, q), L.trim, 2); } x0 -= (g.skW + 1) * cs; } }
    vec3 pd = mul(B.r, V(sinf(o.padYaw) * cosf(o.padPitch), sinf(o.padPitch), cosf(o.padYaw) * cosf(o.padPitch)));
    Hands H; for (int i = 0; i < 2; i++) { float sx = i ? -1.0f : 1.0f; Xf ua;
        if (i == 1 && L.paddle) {   // the second hand reaches for the handle: two bones, one elbow
            vec3 s = pt(to, V(-.235f, .47f, 0) * L.h), v = H.r + pd * .11f - s; float a = .29f * L.h, b = .31f * L.h, D = clampf(len(v), .06f, (a + b) * .995f); vec3 n = norm(v), pole = V(0, -1, 0) - B.r.c[0] * .5f; pole = norm(pole - n * dot(pole, n)); float ca = clampf((a * a + D * D - b * b) / (2 * a * D), -1, 1); vec3 e = s + n * (a * ca) + pole * (a * sqrtf(1 - ca * ca)); H.l = s + n * D;
            vec3 ends[3] = { s, e, H.l }; for (int k = 0; k < 2; k++) { m3 R; R.c[1] = norm(ends[k] - ends[k + 1]); vec3 f = B.r.c[2]; if (fabsf(dot(f, R.c[1])) > .95f) f = B.r.c[0]; R.c[0] = norm(cross(R.c[1], f)); R.c[2] = cross(R.c[0], R.c[1]); putInst(F, k ? M_FARM : M_UARM, R, S, ends[k], k ? L.skin : L.shirt, k ? 3.f : 2.f); } continue; } ua.r = mm(to.r, mm(rz(sx * o.sr[i]), rx(-o.sp[i]))); ua.t = pt(to, V(sx * .235f, .47f, 0) * L.h); putInst(F, M_UARM, ua.r, S, ua.t, L.shirt, 2);
        Xf fa; fa.r = mm(ua.r, rx(-o.el[i])); fa.t = pt(ua, V(0, -.29f, 0) * L.h); putInst(F, M_FARM, fa.r, S, fa.t, L.skin, 3); vec3 hand = pt(fa, V(0, -.31f, 0) * L.h); if (i) H.l = hand; else H.r = hand; if (i == 1 && L.mitt) putInst(F, M_MITT, fa.r, S * 1.35f, hand, C(1, 1, 1), 11); }
    if (L.paddle) { m3 R; R.c[1] = pd; vec3 sidev = fabsf(R.c[1].y) > .95f ? V(1, 0, 0) : V(0, 1, 0); R.c[2] = norm(cross(sidev, R.c[1])); R.c[0] = cross(R.c[1], R.c[2]); putInst(F, M_PADDLE, R, V(1, 1, 1), H.r, C(1, 1, 1), 11); }
    return H;
}
