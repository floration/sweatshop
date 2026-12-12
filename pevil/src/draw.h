// draw.h - turns the game state into instances, particles and decals.
#pragma once
#include "people.h"

static FrameDesc& F_ = G.fd;
static void add(int m, const Xf& x, vec3 c, float glow = 0, float wob = 0, float ph = 0, float wet = 0) { F_.add(m, x, c, glow, wob, ph, wet); }
static Xf limb(const Xf& H, vec3 pivot, float a, float sx, float l, float sz) {   // a box hanging from pivot, swung about local x
    vec3 y = V(0, cosf(a), sinf(a)), z = V(0, -sinf(a), cosf(a)); Xf m = { V(sx, 0, 0), y * l, z * sz, pivot - y * (l * .5f) }; return mul(H, m);
}
static Xf rotScale(vec3 p, vec3 axis, float ang, vec3 s) { Xf m = { rotAxis(V(1, 0, 0), axis, ang) * s.x, rotAxis(V(0, 1, 0), axis, ang) * s.y, rotAxis(V(0, 0, 1), axis, ang) * s.z, p }; return m; }

static void quadFx(vec3 c, vec3 ax, vec3 ay, vec3 col, float a, float shape) {
    vec3 p[4] = { c - ax - ay, c + ax - ay, c + ax + ay, c - ax + ay }; float uv[4][2] = { {-1,-1}, {1,-1}, {1,1}, {-1,1} }; int o[6] = { 0, 1, 2, 0, 2, 3 };
    for (int k = 0; k < 6; k++) { FxV v; int i = o[k]; v.p[0] = p[i].x; v.p[1] = p[i].y; v.p[2] = p[i].z; v.uv[0] = uv[i][0]; v.uv[1] = uv[i][1]; v.uv[2] = shape; v.c[0] = col.x; v.c[1] = col.y; v.c[2] = col.z; v.c[3] = a; F_.fx.push_back(v); }
}
static void billboard(vec3 c, float s, vec3 col, float a, float shape = 0) { quadFx(c, G.camR * s, G.camU * s, col, a, shape); }
static void groundDisc(vec3 c, float r, vec3 col, float a, float shape = 0) { vec3 n = groundN(c.x, c.z); vec3 x = norm(cross(n, V(0, 0, 1))), z = cross(x, n); quadFx(c + n * .06f, x * r, z * r, col, a, shape); }

// ---------------------------------------------------------------- the abomination
static vec3 partCol(const BPart& p, const LivePart* l) { vec3 c = p.paint ? PAINT[p.paint] : PI_[p.t].col; if (l && l->hurt > 0) c = mix(c, V(1, .9f, .85f), l->hurt * .7f); return c; }
static void drawPart(const Xf& B, const BPart& p, const LivePart* l, float glow, float t) {
    vec3 c = partCol(p, l); vec3 cl = cellL(p); vec3 wc = mul(B, cl); float ph = l ? l->phase : 0; float anim = l ? l->anim : 0;
    vec3 wd = norm(rot(B, dirV(p.dir))); vec3 at = mul(B, attachL(p)); vec3 up = norm(B.y);
    Xf bx = { norm(B.x), norm(B.y), norm(B.z), wc };
    switch (p.t) {
    case P_CORE: { float beat = powf(fabsf(sinf(t * 3.2f + ph)), 8.0f); add(M_HEART, xfScale(bx, CELL * 1.15f * (1 + .1f * beat), CELL * 1.15f * (1 + .1f * beat), CELL * 1.15f * (1 + .1f * beat)), c, .15f + .35f * beat + glow, .02f, ph, .8f); } break;
    case P_BONE: add(M_CUBE, xfScale(bx, CELL * .97f, CELL * .97f, CELL * .97f), c, glow, 0, ph, .15f); add(M_SPHERE, xfScale(Xf{ bx.x, bx.y, bx.z, wc + up * (CELL * .3f) }, CELL * .5f, CELL * .5f, CELL * .5f), c * .92f, glow, 0, 0, .1f); break;
    case P_MUSCLE: add(M_MUSCLE, xfScale(bx, CELL * 1.0f, CELL * 1.0f, CELL * 1.0f), c, glow, .035f, ph, .65f); break;
    case P_LIGAMENT: { vec3 ax[3] = { norm(B.x), norm(B.y), norm(B.z) }; for (int k = 0; k < 3; k++) add(M_CYL, xfSeg(wc - ax[k] * (CELL * .5f), wc + ax[k] * (CELL * .5f), CELL * .1f), c, glow, .01f, ph + k, .5f);
        add(M_SPHERE, xfScale(bx, CELL * .45f, CELL * .45f, CELL * .45f), c * .9f, glow, .02f, ph, .5f); } break;
    case P_GUT: add(M_SPHERE, xfScale(bx, CELL * 1.08f, CELL * 1.0f, CELL * 1.08f), c, .05f + glow, .06f, ph, .95f); break;
    case P_LEG: {
        vec3 hip = mul(B, cl - dirV(p.dir) * (CELL * .2f)); vec3 knee, foot;
        if (l) { knee = l->knee; foot = l->foot; } else { vec3 o = norm(flat(rot(B, legOutL(p)))); knee = hip + o * 1.3f + V(0, 1.3f, 0); foot = onGround(hip + o * LEGOUT); foot.y = tmax(foot.y, hip.y - 3.4f); }
        add(M_SPHERE, xfScale(bx, CELL * .7f, CELL * .7f, CELL * .7f), c * .85f, glow, .02f, ph, .5f);
        add(M_CYL, xfSeg(hip, knee, .2f), c, glow, .015f, ph, .55f); add(M_SPHERE, xfAt(knee, .46f, .46f, .46f), c * .8f, glow, 0, 0, .4f);
        add(M_CONE, xfSeg(knee, foot, .17f), mix(c, V(.85f, .8f, .7f), .35f), glow, 0, 0, .35f);
    } break;
    case P_CLAW: {
        float sw = anim > 0 ? -1.6f * sinf(PI * anim) : .15f * sinf(t * 1.5f + ph); Xf f = xfAlong(at, wd, up); vec3 elbow = at + wd * (.45f * KS);
        add(M_CYL, xfSeg(at, elbow, .12f * KS), c * .8f, glow, 0, 0, .4f); add(M_SPHERE, xfAt(elbow, .26f * KS, .26f * KS, .26f * KS), c * .75f, glow, 0, 0, .4f);
        for (int k = -1; k <= 1; k += 2) { vec3 y = rotAxis(f.y, f.x, sw + k * .12f); vec3 z = rotAxis(f.z, f.x, sw + k * .12f); vec3 x = f.x; Xf m = { x * (.9f * KS), y * (1.1f * KS), z * (.9f * KS), elbow + x * (k * .08f * KS) }; add(M_BLADE, m, mix(c, V(.95f, .92f, .85f), .5f), glow, 0, 0, .3f); }
    } break;
    case P_JAW: {
        float open = .18f + .55f * (anim > 0 ? sinf(PI * tmin(1.0f, anim * 1.3f)) : .1f + .1f * sinf(t * 2 + ph)); Xf f = xfAlong(at, wd, up);
        for (int k = -1; k <= 1; k += 2) { float a = open * k; vec3 y = rotAxis(f.y, f.x, a), z = rotAxis(f.z, f.x, a); vec3 base = at + z * (k * .05f * KS);
            add(M_CUBE, Xf{ f.x * (.62f * KS), y * (.8f * KS), z * (.16f * KS), base + y * (.4f * KS) }, c, glow, .01f, ph, .7f);
            for (int q = 0; q < 4; q++) { vec3 tp = base + (y * (.18f + q * .17f) - z * (k * .08f) + f.x * ((q & 1) ? .12f : -.12f)) * KS; add(M_CONE, xfSeg(tp, tp - z * (k * .2f * KS), .045f * KS), V(.95f, .92f, .82f), glow); } }
    } break;
    case P_TENTACLE: {
        vec3 pp = at, d = wd; Xf f = xfAlong(at, wd, up); vec3 aimD = l && l->hasAim ? norm(l->aim - at) : wd;
        for (int k = 0; k < 9; k++) { float s = k / 9.0f; float wa = sinf(t * 3 + ph + k * .7f) * .45f, wb = cosf(t * 2.3f + ph * 1.3f + k * .6f) * .35f;
            vec3 wave = norm(rotAxis(rotAxis(d, f.x, wa * .35f), f.z, wb * .35f)); d = anim > 0 ? norm(mix(wave, aimD, anim)) : wave; float sl = .45f * KS * (anim > 0 ? 1 + anim * .5f : 1);
            vec3 np = pp + d * sl; add(M_CYL, xfSeg(pp, np, .14f * KS * (1 - s * .8f)), c * (1 - s * .2f), glow, 0, 0, .7f); float rs = .28f * KS * (1 - s * .8f); add(M_SPHERE, xfAt(np, rs, rs, rs), c, glow, 0, 0, .7f); pp = np; }
    } break;
    case P_HORN: { vec3 pp = at, d = wd; Xf f = xfAlong(at, wd, up); vec3 bend = norm(up - wd * dot(up, wd) + f.z * .01f);
        for (int k = 0; k < 3; k++) { float r = (.19f - k * .055f) * KS; vec3 np = pp + d * (.3f * KS); add(k == 2 ? M_CONE : M_CYL, xfSeg(pp, k == 2 ? pp + d * (.45f * KS) : np, r), c * (1 - k * .06f), glow, 0, 0, .25f); pp = np; d = norm(d + bend * .45f); } } break;
    case P_SPINE: { Xf f = xfAlong(at, wd, up); for (int k = 0; k < 5; k++) { vec3 d = k == 0 ? wd : norm(wd + (k & 1 ? f.x : f.z) * (k < 3 ? .6f : -.6f)); float L = (k == 0 ? .75f : .5f) * KS; add(M_CONE, xfSeg(at, at + d * L * (1 + .3f * anim), .08f * KS), c, glow, 0, 0, .3f); } } break;
    case P_EYE: { vec3 ec = at + wd * (CELL * .42f); add(M_SPHERE, xfAt(ec, CELL * .78f, CELL * .78f, CELL * .78f), V(.95f, .92f, .86f), glow, 0, 0, .9f);
        vec3 look = l && l->hasAim ? norm(l->aim - ec) : norm(wd + V(sinf(t * .7f + ph) * .3f, 0, cosf(t * .5f + ph) * .3f)); if (dot(look, wd) < .2f) look = norm(look + wd * (.2f - dot(look, wd)) * 2);
        add(M_SPHERE, xfAt(ec + look * (CELL * .3f), CELL * .38f, CELL * .38f, CELL * .38f), p.paint ? PAINT[p.paint] : V(.85f, .6f, .1f), glow + .2f, 0, 0, .9f);
        add(M_SPHERE, xfAt(ec + look * (CELL * .4f), CELL * .2f, CELL * .2f, CELL * .2f), V(.02f, .02f, .02f), 0, 0, 0, 1); } break;
    }
}
static void drawBeast(float t) {
    Beast& b = B_; if (b.dead) return;
    for (size_t i = 0; i < b.bp.size(); i++) if (b.lp[i].alive) drawPart(b.B, b.bp[i], &b.lp[i], 0, t);
    for (int k = 0; k < b.skulls; k++) { float a = k * 2.4f + t * .3f; vec3 p = mul(b.B, V(cosf(a) * .5f, CELL * 1.0f + (k / 6) * .35f, sinf(a) * .5f)); add(M_SKULL, xfYaw(p, a, .45f, .45f, .45f), V(.9f, .86f, .75f), 0, 0, 0, .2f); }
    groundDisc(onGround(b.pos), b.radius * 1.3f + .8f, V(0, 0, 0), .45f);
}

// ---------------------------------------------------------------- people and places
static void drawHuman(const Human& m, int idx) {
    Xf H = xfYaw(m.p, m.yaw, 1, 1, 1);
    if (!m.alive) { float a = m.fall * PI * .5f; Xf R = { V(1, 0, 0), V(0, cosf(a), sinf(a)), V(0, -sinf(a), cosf(a)), V(0, .13f * m.fall, 0) }; H = mul(H, R); if (m.deadT > 30) H.t.y -= (m.deadT - 30) * .03f; }
    else if (m.state == HS_COWER && m.stun > 0) H.t = H.t + V(sinf(m.anim * 3) * .03f, -.15f, 0);
    u32 hsh = hash2(idx, m.type, 77); vec3 skin = mix(V(.86f, .66f, .52f), V(.55f, .38f, .28f), (hsh & 255) / 255.0f);
    vec3 tunic, legs = V(.25f, .2f, .17f);
    switch (m.type) { case H_VILLAGER: { vec3 tc[4] = { {.55f,.4f,.25f}, {.4f,.45f,.25f}, {.6f,.55f,.4f}, {.5f,.3f,.3f} }; tunic = tc[(hsh >> 8) & 3]; } break;
        case H_SPEAR: tunic = V(.22f, .3f, .6f); break; case H_ARCHER: tunic = V(.25f, .4f, .2f); break; default: tunic = V(.72f, .74f, .78f); legs = V(.55f, .57f, .6f); }
    float sw = m.alive ? sinf(m.anim) * .7f : 0; bool fight = m.alive && (m.state == HS_FIGHT || m.state == HS_SIEGE);
    add(M_CUBE, limb(H, V(-.12f, .9f, 0), sw, .17f, .9f, .19f), legs); add(M_CUBE, limb(H, V(.12f, .9f, 0), -sw, .17f, .9f, .19f), legs);
    add(M_CUBE, mul(H, xfAt(V(0, 1.22f, 0), .46f, .66f, .28f)), tunic);
    float armR = fight && m.type != H_ARCHER ? PI * .5f + sinf(m.atk * 5) * .2f : -sw * .8f, armL = fight && m.type == H_ARCHER ? PI * .5f : sw * .8f;
    if (!m.alive) { armR = 2.6f; armL = 2.4f; }
    add(M_CUBE, limb(H, V(.31f, 1.5f, 0), armR, .13f, .62f, .14f), m.type == H_KNIGHT ? tunic : skin * .95f); add(M_CUBE, limb(H, V(-.31f, 1.5f, 0), armL, .13f, .62f, .14f), m.type == H_KNIGHT ? tunic : skin * .95f);
    if (!m.headless) add(M_SPHERE, mul(H, xfAt(V(0, 1.7f, 0), .3f, .32f, .3f)), skin);
    else { add(M_SPHERE, mul(H, xfAt(V(0, 1.58f, 0), .2f, .1f, .2f)), V(.55f, .04f, .05f), 0, 0, 0, .9f); }
    if (!m.headless) { if (m.type == H_SPEAR) add(M_CUBE, mul(H, xfAt(V(0, 1.84f, 0), .34f, .14f, .34f)), V(.5f, .5f, .52f)); if (m.type == H_KNIGHT) add(M_CUBE, mul(H, xfAt(V(0, 1.74f, 0), .36f, .38f, .36f)), V(.6f, .62f, .66f));
        if (m.type == H_ARCHER) add(M_CONE, mul(H, xfAt(V(0, 1.76f, 0), .36f, .35f, .36f)), tunic * .8f); if (m.type == H_VILLAGER && (hsh & 0x10000)) add(M_CONE, mul(H, xfAt(V(0, 1.82f, 0), .5f, .2f, .5f)), V(.75f, .65f, .35f)); }
    if (m.type == H_SPEAR || m.type == H_KNIGHT) { vec3 a, b; if (fight) { a = V(.31f, 1.45f, .6f); b = V(.31f, 1.35f, -2.0f + sinf(m.atk * 6) * .3f); } else { a = V(.36f, .05f, -.12f); b = V(.36f, 2.5f, -.12f); }
        if (!m.alive) { a = V(.5f, .02f, .5f); b = V(.9f, .02f, -1.6f); Xf HH = xfYaw(m.p, m.yaw, 1, 1, 1); add(M_CYL, xfSeg(mul(HH, a), mul(HH, b), .035f), V(.45f, .33f, .2f)); }
        else { add(M_CYL, xfSeg(mul(H, a), mul(H, b), .035f), V(.45f, .33f, .2f)); if (m.type == H_SPEAR) add(M_CONE, xfSeg(mul(H, b), mul(H, b + norm(b - a) * .3f), .06f), V(.7f, .7f, .72f)); } }
    if (m.type == H_KNIGHT) add(M_CUBE, mul(H, xfAt(V(-.42f, 1.2f, -.12f), .08f, .7f, .55f)), V(.6f, .1f, .1f));
    if (m.type == H_ARCHER) add(M_CUBE, mul(H, xfAt(V(-.3f, 1.4f, fight ? -.65f : .2f), .05f, 1.1f, .05f)), V(.4f, .26f, .12f));
    if (m.alive) groundDisc(m.p, .45f, V(0, 0, 0), .35f);
}
static void drawHut(const Hut& h, float t) {
    vec3 wall = h.stone ? V(.6f, .58f, .55f) : V(.78f, .68f, .52f), roof = h.stone ? V(.33f, .32f, .37f) : V(.55f, .42f, .2f); float dmg = 1 - h.hp / h.maxHp; if (h.alive) { wall = wall * (1 - dmg * .35f); roof = roof * (1 - dmg * .35f); }
    float f = h.alive ? 0 : h.fallT; bool keep = h.stone && h.w >= 7.9f;
    if (f >= 1) {   // ruins
        wall = wall * .4f; add(M_CUBE, xfYaw(h.p + V(0, .3f, 0), h.yaw, h.w * .9f, .6f, h.d * .9f), wall); add(M_PRISM, mul(xfYaw(h.p + V(.3f, .2f, .2f), h.yaw + .3f, h.w * .8f, 1.0f, h.d * .9f), xfIdent()), roof * .3f);
        if (hash2((int)h.p.x, (int)h.p.z, 3) % 3 == 0 && rnd() < .08f) { Particle q; q.p = h.p + V(rnd(-1, 1), 1, rnd(-1, 1)); q.v = V(rnd(-.3f, .3f), 1.5f, rnd(-.3f, .3f)); q.col = V(.15f, .14f, .14f); q.life = q.maxLife = 3; q.size = .6f; q.kind = 3; G.parts.push_back(q); }
        return; }
    float wh = h.h * (1 - .75f * f); Xf w = xfYaw(h.p + V(0, wh * .5f, 0), h.yaw + f * .2f, h.w, wh, h.d); add(M_CUBE, w, wall);
    vec3 fw = dirFrom(h.yaw, 0); if (!keep) { add(M_PRISM, xfYaw(h.p + V(0, wh, 0), h.yaw + f * .4f, h.w + .7f, 2.0f * (1 - .5f * f), h.d + .7f), roof); add(M_CUBE, xfYaw(h.p + fw * (h.d * .5f) + V(0, 1, 0), h.yaw, 1.0f, 2.0f, .12f), V(.25f, .17f, .1f)); }
    else { for (int k = 0; k < 12; k++) { float a = k * PI / 6; vec3 o = V(cosf(a), 0, sinf(a)); float s = tmax(fabsf(o.x), fabsf(o.z)); o = o * (1 / s) * 3.7f; add(M_CUBE, xfYaw(h.p + o + V(0, wh + .4f, 0), 0, .8f, .8f, .8f), wall * .9f); }
        add(M_CUBE, xfYaw(h.p + fw * 4.0f + V(0, 1.4f, 0), h.yaw, 1.8f, 2.8f, .15f), V(.25f, .17f, .1f)); add(M_CYL, xfSeg(h.p + V(0, wh, 0), h.p + V(0, wh + 4, 0), .06f), V(.3f, .25f, .2f)); add(M_CUBE, xfYaw(h.p + V(.6f, wh + 3.5f, 0), sinf(t * 2) * .2f, 1.2f, .8f, .04f), V(.75f, .65f, .2f)); }
}
static void drawTree(const Tree& tr, float t) {
    float k = corrAt(tr.p.x, tr.p.z); float s = tr.s;
    if (k > .55f) { vec3 bark = V(.12f, .05f, .06f); add(M_CYL, xfYaw(tr.p, tr.yaw, .35f * s, 3.4f * s, .35f * s), bark);
        for (int i = 0; i < 4; i++) { float a = tr.yaw + i * 1.7f; vec3 b0 = tr.p + V(0, (1.8f + i * .45f) * s, 0); vec3 d = norm(V(cosf(a), .7f + .2f * i, sinf(a))); add(M_CONE, xfSeg(b0, b0 + d * (1.6f - i * .2f) * s, .08f * s), bark); }
        if (hash2((int)tr.p.x, (int)tr.p.z, 9) % 4 == 0) { float pl = 1 + .08f * sinf(t * 3 + tr.p.x); add(M_SPHERE, xfAt(tr.p + V(0, 2.4f * s, 0), .8f * s * pl, 1.1f * s * pl, .8f * s * pl), V(.6f, .1f, .12f), .1f, .05f, tr.p.x, .9f); }
        return; }
    vec3 bark = V(.36f, .26f, .17f), leaf = tr.kind == 1 ? V(.25f, .42f, .17f) : V(.16f, .33f, .17f); leaf = mix(leaf, V(.45f, .3f, .2f), smooth(.1f, .55f, k));
    add(M_CYL, xfYaw(tr.p, tr.yaw, .3f * s, 2.2f * s, .3f * s), bark);
    if (tr.kind == 1) add(M_SPHERE, xfYaw(tr.p + V(0, 3.4f * s, 0), tr.yaw, 3.4f * s, 3.0f * s, 3.4f * s), leaf);
    else for (int i = 0; i < 3; i++) add(M_CONE, xfYaw(tr.p + V(0, (1.4f + i * 1.25f) * s, 0), tr.yaw + i, (3.2f - i * .8f) * s, 2.2f * s, (3.2f - i * .8f) * s), leaf * (1 + i * .08f));
}
static void drawNode(const Node& n, int idx, float t, bool hideCore) {
    bool pit = idx == 0; float beat = powf(fabsf(sinf(t * 2.1f + idx)), 6.0f); vec3 flesh = mix(V(.55f, .07f, .1f), V(1, .8f, .8f), n.hurtT * .4f * (.5f + .5f * sinf(t * 30)));
    float R = pit ? 13.5f : 5;
    int teeth = pit ? 14 : 6; for (int k = 0; k < teeth; k++) { float a = k * 2 * PI / teeth + idx; vec3 o = V(cosf(a), 0, sinf(a)); vec3 b0 = onGround(n.p + o * R) - V(0, .4f, 0); vec3 d = norm(V(0, 1, 0) - o * (pit ? .45f : -.25f)); float L = pit ? 6.5f + 1.5f * sinf(k * 2.3f) : 2.8f;
        add(M_CONE, xfSeg(b0, b0 + d * L, pit ? .9f : .35f), V(.86f, .8f, .68f), 0, 0, 0, .3f); }
    int tend = hideCore ? 0 : pit ? 10 : 5; for (int k = 0; k < tend; k++) { float a = k * 2 * PI / tend + .3f + idx; vec3 p0 = n.p; for (int s = 0; s < 5; s++) { float rr = (s + 1) * (pit ? 5.0f : 2.8f); vec3 p1 = onGround(n.p + V(cosf(a + sinf(s * 1.3f + k) * .3f), 0, sinf(a + sinf(s * 1.3f + k) * .3f)) * rr) + V(0, .15f, 0);
        if (s == 0) p0 = onGround(n.p) + V(0, .5f, 0); add(M_CYL, xfSeg(p0, p1, (pit ? .38f : .25f) * (1 - s * .17f)), flesh * .8f, .05f + .1f * beat, .03f, k + s, .8f); p0 = p1; } }
    if (!hideCore) { float sc = (pit ? 7.5f : 3.4f) * (1 + .07f * beat); add(M_HEART, xfAt(onGround(n.p) + V(0, pit ? .8f : .9f, 0), sc, sc * .85f, sc), flesh, .15f + .45f * beat, .08f, idx, .9f); }
}

static void drawWorld(float t, bool buildView) {
    vec3 cam = G.camPos; float far2 = 230 * 230;
    for (auto& tr : G.trees) { if (len2(flat(tr.p - cam)) > far2) continue; drawTree(tr, t); }
    for (auto& h : G.huts) { if (len2(flat(h.p - cam)) > far2) continue; drawHut(h, t); }
    for (auto& v : G.vil) if (!v.razed && len2(flat(v.c - cam)) < far2) { add(M_CYL, xfAt(v.c - V(0, .2f, 0), 2.2f, 1.1f, 2.2f), V(.5f, .5f, .52f)); add(M_CYL, xfAt(v.c + V(0, .85f, 0), 1.6f, .05f, 1.6f), V(.1f, .15f, .25f)); }
    for (size_t i = 0; i < G.nodes.size(); i++) if (G.nodes[i].alive) drawNode(G.nodes[i], (int)i, t, buildView && i == 0);
    for (size_t i = 0; i < G.men.size(); i++) { const Human& m = G.men[i]; if (len2(flat(m.p - cam)) > far2) continue; drawHuman(m, (int)i); }
    for (auto& k : G.skullsOnGround) { float bob = k.v.y == 0 && k.v.x == 0 ? sinf(t * 3 + k.p.x) * .08f : 0; add(M_SKULL, xfYaw(k.p + V(0, bob + .1f, 0), k.t * (k.v.x == 0 ? 1.0f : 6.0f) + k.p.z, .42f, .42f, .42f), V(.92f, .88f, .78f), .2f + .15f * sinf(t * 4 + k.p.x), 0, 0, .3f); }
    for (auto& a : G.arrows) { vec3 d = norm(a.v); add(M_CYL, xfSeg(a.p - d * .8f, a.p, .03f), V(.5f, .38f, .2f)); }
    for (auto& c : G.chunks) { float sink = c.life < 3 ? (3 - c.life) * .2f : 0; add(c.mesh, rotScale(c.p - V(0, sink, 0), c.axis, c.ang, c.scale), c.col, 0, 0, 0, c.wet * .6f); }
    for (auto& s : G.splats) groundDisc(s.p, s.r, s.col, .85f * tmin(1.0f, s.life / 10), 0);
    for (auto& q : G.parts) { float f = q.life / q.maxLife; switch (q.kind) {
        case 0: billboard(q.p, q.size, q.col, 1, 1); break; case 1: billboard(q.p, q.size, q.col, .5f * f, 0); break; case 2: billboard(q.p, q.size, q.col, f, 2); break;
        case 3: billboard(q.p, q.size, q.col, .6f * f, 0); break; default: billboard(q.p, q.size, q.col * 1.6f, f, 0); break; } }
}
