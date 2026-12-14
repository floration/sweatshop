// art.h - the characters and props: the articulated, outlined man himself (wings, jetpacks, flames, helmet,
// crown), the six launchers, every flying object, and the icons on the shop cards.
#pragma once
#include "world.h"

// ---------------------------------------------------------------- flying objects (procedural, from hash cells)
enum { OB_COIN, OB_FUEL, OB_RING, OB_SHORT, OB_INVEST, OB_BIRD, OB_SAT, OB_ROCK, OB_HOLE, OB_UFO, OB_VAULT, OB_CLOUD, OB_ROADSTER, OB_COUNT };
struct Obj { int type, layer; v2 p; float r, minpx, val; u64 id; u32 h; };
struct Layer { float cell, y0, y1, p; };
static const Layer LAY[5] = { { 16, 2, 40, .36f }, { 45, 40, ATM, .2f }, { 380, ATM, 60000, .22f }, { 6500, 60000, 3.3e6f, .3f }, { 260, 150, 2900, .4f } };   // last one is clouds

static bool makeObj(int L, int cx, int cy, u32 seed, Obj& o) {
    const Layer& ly = LAY[L]; u32 h = hash3(seed + L * 7919u, (u32)cx, (u32)cy);
    if (h01(h) > ly.p) return false;
    float fx = h01(hash32(h + 1)), fy = h01(hash32(h + 2)), t = h01(hash32(h + 3));
    o.p = V2((cx + .1f + .8f * fx) * ly.cell, ly.y0 + (cy + .1f + .8f * fy) * ly.cell); o.h = h; o.layer = L;
    o.id = ((u64)L << 60) | ((u64)(u32)cx << 24) | (u64)(cy & 0xFFFFFF);
    float y = o.p.y; int ty;
    if (L == 0) { if (o.p.x < 25) return false; ty = t < .72f ? OB_COIN : t < .84f ? OB_FUEL : OB_RING; }
    else if (L == 1) { if (o.p.x < 40) return false; ty = t < .42f ? OB_COIN : t < .5f ? OB_FUEL : t < .6f ? OB_RING : t < .72f ? OB_SHORT : t < .82f ? OB_INVEST : (y > 90 ? OB_BIRD : OB_COIN); }
    else if (L == 2) { ty = t < .03f ? OB_ROADSTER : t < .4f ? OB_SAT : t < .5f ? OB_FUEL : t < .62f ? OB_HOLE : t < .86f ? (y > 6000 ? OB_ROCK : OB_SAT) : (y > 15000 ? OB_UFO : OB_ROCK); }
    else if (L == 3) { ty = t < .38f ? OB_VAULT : t < .6f ? OB_HOLE : t < .85f ? OB_ROCK : OB_UFO; }
    else ty = OB_CLOUD;
    if (o.p.y > ly.y1) return false;
    static const float R[OB_COUNT] = { 1.4f, 1.5f, 4.5f, 6.5f, 3.0f, 1.1f, 7, 40, 70, 50, 150, 50, 9 };
    static const float MP[OB_COUNT] = { 10, 11, 20, 20, 14, 10, 13, 16, 28, 17, 14, 0, 18 };
    o.type = ty; o.r = R[ty]; o.minpx = MP[ty];
    if (L == 3) { if (ty == OB_ROCK) o.r = 260; if (ty == OB_UFO) o.r = 320; if (ty == OB_HOLE) o.r = 900; }
    if (ty == OB_CLOUD) o.r = 30 + 50 * t;
    if (ty == OB_ROCK) o.r *= .6f + .8f * h01(hash32(h + 9));
    o.val = ty == OB_COIN ? 2 + y * .02f : ty == OB_SAT ? 25 + y * .01f : ty == OB_VAULT ? 300 + y * .003f : ty == OB_INVEST ? 15 + y * .03f : ty == OB_ROADSTER ? 400 + y * .02f : 0;
    return true;
}
static bool isLoot(int t) { return t == OB_COIN || t == OB_SAT || t == OB_VAULT || t == OB_FUEL || t == OB_ROADSTER; }

// ---------------------------------------------------------------- the man
struct Look {
    int wings = 0, engine = 0, armor = 0; bool flame = false, warp = false, helmet = false, crown = false;
    float time = 0, flail = 0, thrustPose = 0, scream = 0, blink = 0, flameK = 1;
};

static void drawFlame(Batch& b, v2 n, v2 back, float len, float wid, float time, int engine) {
    v2 sd = perp(back); float fl = len * (1 + .12f * sinf(time * 63) + .08f * sinf(time * 37));
    b.glow(n + back * (fl * .3f), wid * 2.2f, C4(2.4f, 1.0f, .3f, .45f));
    b.tri3(n + sd * wid, n - sd * wid, n + back * fl, C4(2.6f, .9f, .25f, .85f), C4(2.6f, .9f, .25f, .85f), C4(1.6f, .3f, .05f, 0));
    b.tri3(n + sd * (wid * .6f), n - sd * (wid * .6f), n + back * (fl * .7f), C4(3.6f, 2.6f, 1.2f, 1), C4(3.6f, 2.6f, 1.2f, 1), C4(3.0f, 1.2f, .3f, 0));
    b.tri3(n + sd * (wid * .3f), n - sd * (wid * .3f), n + back * (fl * .38f), C4(6, 5.6f, 4.6f, 1), C4(6, 5.6f, 4.6f, 1), C4(5, 4, 2.5f, 0));
    if (engine >= 2) for (int i = 1; i <= 3; i++) { float t = i * .2f; b.ellipse(n + back * (fl * t), wid * .55f * (1 - t), wid * .22f * (1 - t * .5f), C4(4.5f, 3.6f, 2.4f, .8f), atan2f(sd.y, sd.x)); }
}

static void drawElon(Batch& b, v2 c, float a, float k, const Look& L) {
    float cs = cosf(a), sn = sinf(a);
    auto P = [&](v2 l) { return V2(c.x + (l.x * cs - l.y * sn) * k, c.y - (l.x * sn + l.y * cs) * k); };
    auto D = [&](v2 l) { return V2(l.x * cs - l.y * sn, -(l.x * sn + l.y * cs)); };   // local direction to screen
    const Col OL = hexc(0x0b0c12); float o = tmax(1.3f, k * .055f); float t = L.time;
    if (b.off(c, k * 4)) return;
    if (L.warp) { b.glow(c, k * 3.2f, C4(2.2f, 1.6f, .4f, .35f)); b.ringSoft(c, k * (2.2f + .3f * sinf(t * 9)), k * .5f, C4(2.5f, 1.8f, .6f, .5f)); }
    // pose
    float fl = L.flail, th = L.thrustPose;
    v2 sh = V2(.22f, .1f), hip = V2(-.78f, 0);
    v2 hand[2], elbow[2], knee[2], foot[2];
    for (int i = 0; i < 2; i++) {
        float ph = t * 13 + i * PI;
        v2 supH = V2(1.3f, .14f - i * .1f), flH = sh + dir(ph) * .62f, thH = V2(-.35f, -.28f + i * .06f);
        v2 hnd = supH * (1 - fl) + flH * fl; hnd = hnd * (1 - th) + thH * th; hand[i] = hnd;
        v2 m = (sh + hnd) * .5f; elbow[i] = m + perp(norm(hnd - sh)) * (.12f * (1 - fl) + .05f);
        float lp = sinf(t * 11 + i * PI);
        v2 supK = V2(-1.32f, .03f - i * .07f), supF = V2(-1.82f, .03f - i * .1f);
        v2 flK = hip + dir(PI + lp * .9f) * .52f, flF = flK + dir(PI + sinf(t * 11 + i * PI + .9f) * 1.1f - .5f) * .5f;
        knee[i] = supK * (1 - fl) + flK * fl; foot[i] = supF * (1 - fl) + flF * fl;
    }
    int armor = L.armor;
    Col suit = armor == 0 ? hexc(0x22252e) : armor == 1 ? hexc(0x8a9099) : armor == 2 ? hexc(0xd0d5dc) : hdr(hexc(0xf0c850), 1.15f);
    Col suitD = shade(suit, .72f), skin = hexc(0xf2c9a2), hair = hexc(0x4a3424), shoe = hexc(0x15161b);
    // flames go behind everything
    int eng = L.engine;
    v2 nozzle = V2(-.78f, .44f);
    if (eng > 0 && L.flame) {
        float len = (1.1f + eng * .35f) * L.flameK, wid = (.13f + eng * .025f) * k;
        if (eng == 4) { drawFlame(b, P(nozzle + V2(0, .1f)), D(V2(-1, 0)), len * k, wid * .8f, t, eng); drawFlame(b, P(nozzle - V2(0, .1f)), D(V2(-1, 0)), len * k, wid * .8f, t + 1, eng); }
        else drawFlame(b, P(nozzle), D(V2(-1, 0)), len * k, wid, t, eng);
    }
    for (int pass = 0; pass < 2; pass++) {
        bool O = pass == 0;
        auto cap = [&](v2 p0, v2 p1, float w, Col col) { b.capsule(P(p0), P(p1), O ? w * k + 2 * o : w * k, O ? OL : col); };
        auto circ = [&](v2 p, float r, Col col) { b.circle(P(p), O ? r * k + o : r * k, O ? OL : col); };
        auto ell = [&](v2 p, float rx, float ry, float rot, Col col) { b.ellipse(P(p), O ? rx * k + o : rx * k, O ? ry * k + o : ry * k, O ? OL : col, rot - a); };
        auto poly = [&](const v2* l, int n, Col col) {
            v2 cc = V2(0, 0); for (int i = 0; i < n; i++) cc += l[i]; cc = cc * (1.0f / n); v2 sp[12];
            for (int i = 0; i < n && i < 12; i++) { sp[i] = P(l[i]); if (O) sp[i] += norm(sp[i] - P(cc)) * o * 1.4f; }
            b.fan(sp, n, O ? OL : col);
        };
        // wings
        if (L.wings > 0) {
            int w = L.wings;
            if (w == 1) { v2 p[4] = { V2(.25f, .18f), V2(-.6f, .2f), V2(-1.25f, 1.55f), V2(-.7f, 1.6f) }; poly(p, 4, hexc(0xb88a52)); if (!O) b.line(P(V2(-.2f, .3f)), P(V2(-.85f, 1.45f)), .04f * k, hexc(0x8a6436)); }
            if (w == 2) { v2 p[4] = { V2(-.2f, .2f), V2(-.9f, .2f), V2(-1.35f, 1.05f), V2(-.4f, 1.05f) }; poly(p, 4, hexc(0xd42630)); v2 q[4] = { V2(-1.5f, 1.0f), V2(-.2f, 1.0f), V2(-.15f, 1.2f), V2(-1.55f, 1.2f) }; poly(q, 4, hexc(0xe8333d)); }
            if (w == 3) { v2 p[3] = { V2(.35f, .18f), V2(-.95f, .18f), V2(-1.5f, 1.9f) }; poly(p, 3, hexc(0xa6aeb8)); if (!O) b.tri(P(V2(.1f, .25f)), P(V2(-.8f, .25f)), P(V2(-1.25f, 1.45f)), hexc(0xc8ced6)); }
            if (w == 4) { v2 p[4] = { V2(-.3f, .2f), V2(-1.0f, .2f), V2(-1.3f, 1.1f), V2(-.55f, 1.1f) }; poly(p, 4, hexc(0xdfe3ea)); v2 q[4] = { V2(.55f, .2f), V2(.15f, .2f), V2(.05f, .75f), V2(.4f, .75f) }; poly(q, 4, hexc(0xdfe3ea));
                if (!O) { b.line(P(V2(-.7f, .3f)), P(V2(-.95f, 1.0f)), .03f * k, hexc(0x9aa0aa)); } }
        }
        // jetpack
        if (eng > 0) {
            Col jc = eng == 1 ? hexc(0xe8e8e8) : eng == 2 ? hexc(0xb8c0cc) : eng == 3 ? hexc(0x4a505c) : eng == 4 ? hexc(0x3a3f48) : hexc(0xd8dde4);
            float jl = eng >= 5 ? 1.25f : .85f, jw = eng >= 5 ? .26f : .18f;
            cap(V2(-.62f, .4f), V2(-.62f + jl, .4f), jw * 2, jc);
            if (eng == 1) { v2 p[3] = { V2(.3f, .58f), V2(.3f, .22f), V2(.55f, .4f) }; poly(p, 3, hexc(0xd02828)); }
            if (eng >= 2) { v2 bell[4] = { V2(-.62f, .33f), V2(-.62f, .47f), V2(-.82f, .54f), V2(-.82f, .26f) }; poly(bell, 4, eng == 3 || eng == 4 ? hexc(0x2a2e36) : hexc(0x8a6a4a)); }
            if (!O && eng >= 5) for (int i = 0; i < 3; i++) b.line(P(V2(-.4f + i * .35f, .2f)), P(V2(-.4f + i * .35f, .6f)), .03f * k, hexc(0x9aa0a8));
            if (!O && eng == 5) b.P(P(V2(-.1f, .42f)).x, P(V2(-.1f, .42f)).y - .1f * k, .22f * k, "X", hexc(0x30343c), 1);
        }
        // far limbs
        Col farSuit = O ? OL : suitD;
        cap(hip, knee[1], .25f, farSuit); cap(knee[1], foot[1], .22f, farSuit); ell(foot[1] + V2(-.05f, 0), .14f, .09f, 0, shoe);
        cap(sh, elbow[1], .19f, farSuit); cap(elbow[1], hand[1], .17f, farSuit); circ(hand[1], .1f, shade(skin, .85f));
        // torso
        cap(V2(-.8f, 0), V2(.32f, .02f), .62f, suit);
        if (!O) {
            b.quad(P(V2(.05f, -.27f)), P(V2(.4f, -.2f)), P(V2(.4f, -.05f)), P(V2(.12f, -.12f)), hexc(0xf4f4f4));
            b.tri(P(V2(.36f, -.17f)), P(V2(.1f, -.22f)), P(V2(.36f, -.11f)), hexc(0x2b2b80));
            if (armor >= 1) { b.line(P(V2(-.6f, .2f)), P(V2(.1f, .22f)), .05f * k, shade(suit, 1.25f)); b.line(P(V2(-.5f, -.18f)), P(V2(.0f, -.18f)), .04f * k, suitD); }
            if (armor == 3) b.circle(P(V2(-.2f, .02f)), .09f * k, hdr(hexc(0x40d0ff), 2.2f));
        }
        // neck + head
        cap(V2(.35f, 0), V2(.55f, 0), .2f, skin);
        circ(V2(.6f, .1f), .3f, hair);
        circ(V2(.78f, -.01f), .28f, skin);
        ell(V2(.72f, .17f), .26f, .14f, .3f, hair);
        // near limbs
        cap(hip, knee[0], .26f, suit); cap(knee[0], foot[0], .23f, suit); ell(foot[0] + V2(-.05f, 0), .15f, .1f, 0, shoe);
        cap(sh, elbow[0], .2f, suit); cap(elbow[0], hand[0], .18f, suit); circ(hand[0], .11f, skin);
        if (O) continue;
        // face
        v2 eye = V2(.92f, .05f);
        if (L.blink > 0) b.line(P(eye + V2(-.04f, 0)), P(eye + V2(.04f, 0)), .025f * k, OL);
        else { b.circle(P(eye), .055f * k, WHITE); b.circle(P(eye + V2(.015f, -.005f)), .03f * k, OL); }
        b.line(P(V2(.86f, .11f)), P(V2(.98f, .1f)), .035f * k, hair);
        if (L.scream > .3f) b.ellipse(P(V2(.9f, -.14f)), .07f * k, .05f * k * L.scream + .02f * k, hexc(0x5a1010), -a);
        else { b.line(P(V2(.83f, -.15f)), P(V2(.97f, -.12f)), .035f * k, hexc(0x7a3020)); b.line(P(V2(.97f, -.12f)), P(V2(1.0f, -.08f)), .03f * k, hexc(0x7a3020)); }
        b.circle(P(V2(.7f, -.02f)), .06f * k, shade(skin, .85f));
        if (L.helmet) {
            b.circle(P(V2(.76f, .02f)), .42f * k, C4(.6f, .85f, 1.0f, .22f));
            b.ringE(P(V2(.76f, .02f)), .42f * k, .42f * k, tmax(1.5f, .04f * k), C4(.9f, .95f, 1.0f, .7f));
            b.arc(P(V2(.76f, .02f)), .34f * k, tmax(1.5f, .05f * k), -a - 1.3f, -a - .5f, C4(1.6f, 1.7f, 1.9f, .8f));
        }
        if (L.crown) {
            Col g = hdr(hexc(0xffd040), 1.4f);
            b.quad(P(V2(1.0f, .32f)), P(V2(1.0f, -.12f)), P(V2(1.12f, -.12f)), P(V2(1.12f, .32f)), g);
            for (int i = 0; i < 3; i++) b.tri(P(V2(1.1f, .32f - i * .15f)), P(V2(1.1f, .2f - i * .15f)), P(V2(1.32f, .29f - i * .15f)), g);
            b.circle(P(V2(1.06f, .1f)), .04f * k, hdr(hexc(0xff2040), 2));
        }
    }
}

// ---------------------------------------------------------------- launchers
static void drawLauncher(Batch& b, const View& v, int t, v2 pv, float ang, float L, float time, float power) {
    v2 d = dir(ang), n = perp(d); float s = v.scale, w = tmax(3.0f, .35f * s);
    auto S = [&](v2 p) { return v.toS(p); };
    Col dk = hexc(0x2a2a30);
    switch (t) {
    case 0: {   // plank on a sawhorse in the garage driveway
        Col wood = hexc(0x9a6a3a); b.line(S(V2(pv.x - 1.4f, 0)), S(pv), w * .8f, shade(wood, .7f)); b.line(S(V2(pv.x + 1.2f, 0)), S(pv), w * .8f, shade(wood, .7f));
        b.line(S(pv - d * 1.2f), S(pv + d * L), w * 1.4f, wood); b.line(S(pv - d * 1.2f + n * .12f), S(pv + d * L + n * .12f), w * .35f, hexc(0xc08a50));
        for (int i = 0; i < 4; i++) b.circle(S(pv + d * (L * i / 3.5f) + n * .05f), w * .14f, hexc(0x3a3a3a));
        b.rect(S(pv + d * (L * .3f)).x - w * .6f, S(pv + d * (L * .3f)).y - w * 1.3f, w * 1.2f, w * .9f, hexc(0x40a0e0)); } break;
    case 1: {   // slingshot
        Col wood = hexc(0x6a4422); v2 base = V2(pv.x + 2, 0), fork = V2(pv.x + 2, pv.y + 4);
        b.line(S(base), S(fork), w * 1.6f, wood); b.line(S(fork), S(fork + V2(-1.3f, 2.4f)), w * 1.2f, wood); b.line(S(fork), S(fork + V2(1.3f, 2.4f)), w * 1.2f, wood);
        v2 pouch = pv + d * (L * (1 - power * .5f));
        b.line(S(fork + V2(-1.3f, 2.4f)), S(pouch), w * .35f, hexc(0xd04030)); b.line(S(fork + V2(1.3f, 2.4f)), S(pouch), w * .35f, hexc(0xd04030));
        b.line(S(pv - d * .5f), S(pv + d * L), w * .9f, hexc(0x7a5030)); b.line(S(V2(pv.x - 1.2f, 0)), S(pv), w * .6f, shade(wood, .7f));
        b.P(S(fork).x, S(fork + V2(0, -1.4f)).y, tmax(9.0f, 1.0f * s), "ZIP2", WHITE, 1); } break;
    case 2: {   // catapult
        Col blue = hexc(0x1f5fbf); b.rect(S(V2(pv.x - 3, 1.2f)).x, S(V2(0, 1.2f)).y, 6 * s, 1.2f * s, hexc(0x5a3a20));
        b.circle(S(V2(pv.x - 2.2f, .5f)), .55f * s, dk); b.circle(S(V2(pv.x + 2.2f, .5f)), .55f * s, dk);
        b.line(S(V2(pv.x - 1, 1.2f)), S(pv), w, shade(blue, .7f)); b.line(S(V2(pv.x + 1, 1.2f)), S(pv), w, shade(blue, .7f));
        b.line(S(pv - d * 1.5f), S(pv + d * L), w * 1.4f, blue); b.rect(S(pv - d * 1.5f).x - w, S(pv - d * 1.5f).y - w, w * 2, w * 2, hexc(0x404858));
        if (s > 6) b.P(S(pv + d * (L * .5f)).x, S(pv + d * (L * .5f) + n * 1.3f).y, .9f * s, "PAYPAL", WHITE, 1); } break;
    case 3: {   // ludicrous rail
        Col red = hexc(0xcc2222); for (int i = 0; i < 3; i++) { v2 f = V2(pv.x - 3 + i * 3, 0); b.line(S(f), S(pv + d * (i * L * .3f) - n * .2f), w * .7f, hexc(0x40444c)); }
        b.line(S(pv - d * 1.0f), S(pv + d * L), w * 1.6f, hexc(0x30343a)); b.line(S(pv - d * 1.0f + n * .15f), S(pv + d * L + n * .15f), w * .5f, red);
        for (int i = 0; i < 7; i++) { float ph = fmodf(time * 2 + i / 7.0f, 1.0f); b.circle(S(pv + d * (L * i / 6.0f) - n * .18f), w * .3f, hdr(hexc(0xffd040), 1 + 2.5f * (ph < .15f))); } } break;
    case 4: {   // Mechazilla tower with chopsticks
        Col st = hexc(0x50565e); for (int i = 0; i < 9; i++) { float y0 = i * 4.0f; b.line(S(V2(pv.x - 8, y0)), S(V2(pv.x - 4, y0 + 4)), w * .4f, st); b.line(S(V2(pv.x - 4, y0)), S(V2(pv.x - 8, y0 + 4)), w * .4f, st); }
        b.line(S(V2(pv.x - 8, 0)), S(V2(pv.x - 8, 36)), w * .9f, st); b.line(S(V2(pv.x - 4, 0)), S(V2(pv.x - 4, 36)), w * .9f, st);
        b.line(S(V2(pv.x - 4, pv.y + 1.5f)), S(pv + d * (L * .7f) + n * 1.3f), w * 1.3f, hexc(0x8a9099)); b.line(S(V2(pv.x - 4, pv.y - 1.5f)), S(pv + d * (L * .7f) - n * 1.3f), w * 1.3f, hexc(0x8a9099));
        b.line(S(pv - d * 1.0f), S(pv + d * L), w * 1.3f, hexc(0x9aa0a8));
        if (fmodf(time, 1.4f) < .15f) b.glow(S(V2(pv.x - 6, 37)), w * 2, hdr(hexc(0xff3020), 3)); } break;
    default: {   // hyperloop mass driver
        b.line(S(pv - d * 3), S(pv + d * L), w * 3.6f, hexc(0xc8ced8)); b.line(S(pv - d * 3), S(pv + d * L), w * 2.4f, hexc(0x2a303c));
        for (int i = 0; i < 10; i++) { float ph = fmodf(time * 3 - i * .1f, 1.0f); b.lineG(S(pv + d * (L * i / 10.0f) + n * .45f), S(pv + d * (L * i / 10.0f) - n * .45f), w * .35f, hdr(hexc(0x40c8ff), 1 + 3 * sq(1 - ph) * power), hdr(hexc(0x40c8ff), 1 + 3 * sq(1 - ph) * power)); }
        for (int i = 0; i < 3; i++) { v2 f = V2(pv.x - 2 + i * 4, 0); b.line(S(f), S(pv + d * (i * L * .35f) - n * .3f), w * .9f, hexc(0x8a9099)); }
        if (s > 5) b.P(S(pv + d * (L * .5f)).x, S(pv + d * (L * .5f) + n * 1.6f).y, .9f * s, "HYPERLOOP", WHITE, 1); } break;
    }
    b.circle(S(pv), w * 1.1f, dk); b.circle(S(pv), w * .5f, hexc(0x8a8f99));
}

// ---------------------------------------------------------------- objects
static void drawObj(Batch& b, const View& v, const Obj& o, float time) {
    v2 s = v.toS(o.p); float R = tmax(o.r * v.scale, o.minpx); if (b.off(s, R * 2.5f)) return; float ph = h01(o.h) * 6.28f;
    const Col OL = hexc(0x0b0c12); float ow = tmax(1.2f, R * .1f);
    switch (o.type) {
    case OB_COIN: { float sx = fabsf(cosf(time * 3 + ph)); b.glow(s, R * 2.2f, C4(1.6f, 1.1f, .2f, .35f)); b.ellipse(s, R * tmax(sx, .12f) + ow, R + ow, OL); b.ellipse(s, R * tmax(sx, .12f), R, hexc(0xc8920f));
        b.ellipse(s, R * .78f * tmax(sx, .1f), R * .78f, hexc(0xf8cc48)); b.ellipse(s + V2(-R * .2f * sx, -R * .3f), R * .2f * sx, R * .3f, C4(2.2f, 2.0f, 1.4f, .7f));
        if (R > 7 && sx > .5f) b.H(s.x, s.y - R * .45f, R * 1.25f, "D", hexc(0xb8860b), 1, C4(-1, 0, 0, 0), C4(0, 0, 0, 0), 0); } break;
    case OB_FUEL: b.rrect(s.x - R * .6f - ow, s.y - R * .8f - ow, R * 1.2f + 2 * ow, R * 1.6f + 2 * ow, R * .2f, OL); b.rrectG(s.x - R * .6f, s.y - R * .8f, R * 1.2f, R * 1.6f, R * .18f, hexc(0xf04040), hexc(0xa01818));
        b.rect(s.x - R * .25f, s.y - R * 1.1f, R * .5f, R * .32f, hexc(0x333333)); if (R > 8) b.H(s.x, s.y - R * .35f, R * .9f, "F", WHITE, 1); break;
    case OB_RING: { float pu = 1 + .08f * sinf(time * 6 + ph); b.glow(s, R * 1.6f, C4(.4f, 1.6f, 2.0f, .3f)); b.ringE(s, R * .5f * pu, R * pu, R * .2f, hexc(0x1a90c8)); b.ringE(s, R * .47f * pu, R * .97f * pu, R * .08f, C4(1.6f, 2.4f, 2.6f, 1)); } break;
    case OB_SHORT:
        b.ellipse(s, R * 1.5f + ow, R * .7f + ow, OL); b.ellipse(s, R * 1.5f, R * .7f, hexc(0xb3202a)); b.ellipse(V2(s.x - R * .2f, s.y - R * .28f), R * 1.0f, R * .22f, hexc(0xe0454f));
        b.tri(V2(s.x + R * 1.2f, s.y), V2(s.x + R * 1.9f, s.y - R * .75f), V2(s.x + R * 1.75f, s.y), hexc(0x7a121a)); b.tri(V2(s.x + R * 1.2f, s.y), V2(s.x + R * 1.9f, s.y + R * .75f), V2(s.x + R * 1.75f, s.y), hexc(0x7a121a));
        b.rect(s.x - R * .4f, s.y + R * .62f, R * .8f, R * .25f, hexc(0x3a3a3a)); if (R > 9) b.H(s.x - R * .1f, s.y - R * .2f, R * .5f, "SHORT", WHITE, 1); break;
    case OB_INVEST: b.line(s, V2(s.x + R * .2f, s.y + R * 2.4f), 1.5f, hexc(0x555555)); b.ellipse(s, R * .9f + ow, R + ow, OL); b.ellipse(s, R * .9f, R, hexc(0x2fae4f)); b.ellipse(V2(s.x - R * .3f, s.y - R * .35f), R * .2f, R * .3f, hexc(0x9cf0b0));
        if (R > 7) b.H(s.x, s.y - R * .45f, R * 1.2f, "$", WHITE, 1); break;
    case OB_BIRD: { float fl = sinf(time * 14 + ph); Col bc = hexc(0x1d9bf0);
        b.ellipse(s, R * 1.1f + ow, R * .75f + ow, OL); b.circle(V2(s.x - R * .9f, s.y - R * .45f), R * .52f + ow, OL);
        b.ellipse(s, R * 1.1f, R * .75f, bc); b.circle(V2(s.x - R * .9f, s.y - R * .45f), R * .52f, bc);
        b.tri(V2(s.x - R * 1.35f, s.y - R * .55f), V2(s.x - R * 1.95f, s.y - R * .38f), V2(s.x - R * 1.35f, s.y - R * .25f), hexc(0xffb000));
        b.tri(V2(s.x - R * .4f, s.y - R * .1f), V2(s.x + R * .6f, s.y - R * .1f), V2(s.x + R * .1f, s.y - R * (.2f + 1.3f * fl)), hexc(0x0f6db0)); b.circle(V2(s.x - R * 1.0f, s.y - R * .55f), R * .12f, BLACK); } break;
    case OB_SAT: {
        float rot = sinf(time * .7f + ph) * .3f; v2 ax = dir(rot), ay = perp(ax);
        auto Q = [&](float x0, float y0, float x1, float y1, Col c) { b.quad(s + ax * (x0 * R) + ay * (y0 * R), s + ax * (x1 * R) + ay * (y0 * R), s + ax * (x1 * R) + ay * (y1 * R), s + ax * (x0 * R) + ay * (y1 * R), c); };
        Q(-1.75f, -.33f, 1.75f, .33f, OL); Q(-1.7f, -.28f, -.5f, .28f, hexc(0x2a4fa8)); Q(.5f, -.28f, 1.7f, .28f, hexc(0x2a4fa8));
        for (int i = 0; i < 3; i++) { Q(-1.6f + i * .4f, -.26f, -1.58f + i * .4f, .26f, hexc(0x6a8ad8)); Q(.6f + i * .4f, -.26f, .62f + i * .4f, .26f, hexc(0x6a8ad8)); }
        Q(-.5f, -.04f, .5f, .04f, hexc(0x888888)); Q(-.42f, -.42f, .42f, .42f, OL); Q(-.38f, -.38f, .38f, .38f, hexc(0xd9b24a));
        b.circle(s - ay * (R * .58f), R * .22f, hexc(0xeeeeee)); if (fmodf(time + ph, 1.2f) < .12f) b.glow(s + ay * (R * .4f), R * .5f, C4(3, .6f, .4f, 1)); } break;
    case OB_ROCK: { v2 p[10]; p[0] = s; float rot = time * .3f + ph; for (int i = 0; i < 8; i++) { float rr = R * (.75f + .25f * h01(hash32(o.h + i))); p[i + 1] = s + dir(rot + i * 2 * PI / 8) * rr; } p[9] = p[1];
        v2 q[10]; for (int i = 0; i < 10; i++) q[i] = s + (p[i] - s) * (1 + ow / R);
        b.fan(q, 10, OL); b.fan(p, 10, hexc(0x7d7468)); b.circle(s + V2(-R * .2f, -R * .2f), R * .55f, hexc(0x91887b));
        b.circle(s + dir(rot + 1) * (R * .35f), R * .18f, hexc(0x5d554b)); b.circle(s + dir(rot + 3.5f) * (R * .4f), R * .12f, hexc(0x5d554b)); } break;
    case OB_HOLE: { b.glow(s, R * 1.8f, C4(1.4f, .6f, 2.4f, .4f));
        for (int i = 0; i < 6; i++) { float rr = R * (1 - i * .15f); b.circle(s, rr, mixc(hexc(0x8030c0), hexc(0x05000a), i / 5.0f)); }
        for (int i = 0; i < 8; i++) { float a = time * 2.5f + i * PI / 4; b.lineG(s + dir(a) * (R * .2f), s + dir(a + .9f) * (R * .98f), tmax(2.0f, R * .06f), C4(.2f, 0, .4f, 0), C4(2.2f, 1.6f, 3.0f, .8f)); } } break;
    case OB_UFO: { b.glow(V2(s.x, s.y + R * .5f), R * 1.2f, C4(.5f, 2.0f, 1.0f, .25f));
        b.ellipse(V2(s.x, s.y - R * .25f), R * .45f, R * .4f, hexc(0x9fe8ff, .85f)); b.ellipse(s, R + ow, R * .32f + ow, OL); b.ellipse(s, R, R * .32f, hexc(0x8a8f99)); b.ellipse(V2(s.x, s.y + R * .08f), R * .8f, R * .14f, hexc(0x5a5f69));
        for (int i = 0; i < 5; i++) { bool on = ((int)(time * 6) + i) % 2 == 0; b.circle(V2(s.x - R * .6f + i * R * .3f, s.y + R * .02f), R * .07f, on ? C4(.6f, 3, .6f, 1) : hexc(0x206020)); }
        if (R > 12) b.H(s.x, s.y - R * .45f, R * .32f, "SEC", hexc(0x103040), 1); } break;
    case OB_VAULT: { b.glow(s, R * 2.2f, C4(2.0f, 1.5f, .3f, .4f)); b.circle(s, R + ow, OL); b.circle(s, R, hexc(0xb8860b)); b.circle(s, R * .85f, hexc(0x1a1a1a)); float w = R * .16f;
        b.line(s + V2(-R * .45f, -R * .45f), s + V2(R * .45f, R * .45f), w, hdr(hexc(0xffcc33), 1.5f)); b.line(s + V2(R * .45f, -R * .45f), s + V2(-R * .45f, R * .45f), w, hdr(hexc(0xffcc33), 1.5f)); } break;
    case OB_ROADSTER: { float rot = time * .8f + ph; v2 ax = dir(rot), ay = perp(ax);
        auto L2 = [&](float x, float y) { return s + ax * (x * R) + ay * (y * R); };
        v2 body[8] = { L2(0, .1f), L2(-1.2f, .25f), L2(-1.2f, -.1f), L2(-.5f, -.2f), L2(-.1f, -.45f), L2(.5f, -.45f), L2(1.2f, -.1f), L2(1.2f, .25f) };
        b.glow(s, R * 2, C4(2.0f, .4f, .4f, .3f)); b.fan(body, 8, hexc(0xd01c24)); b.circle(L2(-.7f, .25f), R * .22f, OL); b.circle(L2(.7f, .25f), R * .22f, OL);
        b.circle(L2(.05f, -.62f), R * .17f, WHITE); b.capsule(L2(.05f, -.45f), L2(.05f, -.15f), R * .2f, WHITE); b.capsule(L2(.05f, -.35f), L2(.45f, -.4f), R * .1f, WHITE);
        b.circle(L2(.08f, -.64f), R * .1f, C4(.3f, .5f, 1.2f, .9f)); } break;
    }
}

// ---------------------------------------------------------------- shop icons (UI layer: colours stay <= 1)
static void drawIcon(Batch& b, int u, v2 c, float s, int lvl, float time) {
    const Col OL = hexc(0x0b0c12);
    b.circleG(c, s, hexc(0x2a3550), hexc(0x141a2a)); b.ring(c, s, 2, hexc(0xffffff, .12f));
    float bob = sinf(time * 3) * s * .04f; c.y += bob;
    switch (u) {
    case U_LAUNCH: { b.line(c + V2(-s * .65f, s * .45f), c + V2(s * .6f, -s * .45f), s * .22f, OL); b.line(c + V2(-s * .65f, s * .45f), c + V2(s * .6f, -s * .45f), s * .14f, hexc(0xcc3333));
        b.tri(c + V2(s * .35f, -s * .62f), c + V2(s * .75f, -s * .55f), c + V2(s * .55f, -s * .22f), hexc(0xffd040)); b.line(c + V2(-s * .3f, s * .55f), c + V2(-s * .3f, s * .2f), s * .1f, hexc(0x888888)); } break;
    case U_WINGS: b.tri(c + V2(-s * .7f, s * .2f), c + V2(s * .5f, s * .2f), c + V2(-s * .3f, -s * .65f), OL); b.tri(c + V2(-s * .6f, s * .15f), c + V2(s * .4f, s * .15f), c + V2(-s * .3f, -s * .55f), hexc(0xc8ced6));
        b.rect(c.x - s * .65f, c.y + s * .15f, s * 1.2f, s * .14f, hexc(0x9aa0a8)); break;
    case U_ENGINE: b.rrect(c.x - s * .25f, c.y - s * .6f, s * .5f, s * .8f, s * .1f, hexc(0xb8c0cc)); b.tri(c + V2(-s * .3f, s * .2f), c + V2(s * .3f, s * .2f), c + V2(0, s * .35f), hexc(0x30343c));
        { float f = .5f + .5f * sinf(time * 30); b.tri(c + V2(-s * .2f, s * .35f), c + V2(s * .2f, s * .35f), c + V2(0, s * (.7f + .15f * f)), hexc(0xff8a20)); b.tri(c + V2(-s * .1f, s * .35f), c + V2(s * .1f, s * .35f), c + V2(0, s * .55f), hexc(0xfff0a0)); } break;
    case U_FUEL: b.rrect(c.x - s * .35f, c.y - s * .5f, s * .7f, s * .95f, s * .15f, hexc(0xd42a2a)); b.rect(c.x - s * .12f, c.y - s * .65f, s * .24f, s * .18f, hexc(0x333333)); b.H(c.x, c.y - s * .25f, s * .55f, "F", WHITE, 1); break;
    case U_LIFE: { float p = 1 + .08f * sinf(time * 6); b.circle(c + V2(-s * .22f, -s * .12f) * p, s * .3f * p, hexc(0xe03050)); b.circle(c + V2(s * .22f, -s * .12f) * p, s * .3f * p, hexc(0xe03050));
        b.tri(c + V2(-s * .5f, -s * .02f) * p, c + V2(s * .5f, -s * .02f) * p, c + V2(0, s * .55f) * p, hexc(0xe03050)); if (lvl >= 5) b.H(c.x, c.y - s * .3f, s * .4f, "8", WHITE, 1); } break;
    case U_WARP: for (int i = 0; i < 5; i++) { float a = time * 2 + i * 2 * PI / 5; b.line(c, c + dir(a) * (s * .7f), s * .08f, hexc(0xffd040)); } b.circle(c, s * .28f, hexc(0xfff0c0)); b.circle(c, s * .16f, hexc(0xffc020)); break;
    case U_ARMOR: { v2 p[6] = { c + V2(0, s * .65f), c + V2(-s * .55f, s * .1f), c + V2(-s * .55f, -s * .5f), c + V2(0, -s * .62f), c + V2(s * .55f, -s * .5f), c + V2(s * .55f, s * .1f) }; b.fan(p, 6, hexc(0xc8ced6));
        b.tri(c + V2(0, s * .45f), c + V2(-s * .38f, -s * .35f), c + V2(0, -s * .45f), hexc(0xe8ecf0)); } break;
    case U_MAGNET: b.arc(c + V2(0, -s * .05f), s * .5f, s * .22f, PI, 2 * PI, hexc(0xd42a2a)); b.rect(c.x - s * .5f, c.y - s * .05f, s * .22f, s * .45f, hexc(0xd42a2a)); b.rect(c.x + s * .28f, c.y - s * .05f, s * .22f, s * .45f, hexc(0xd42a2a));
        b.rect(c.x - s * .5f, c.y + s * .25f, s * .22f, s * .15f, hexc(0xe8e8e8)); b.rect(c.x + s * .28f, c.y + s * .25f, s * .22f, s * .15f, hexc(0xe8e8e8));
        for (int i = 0; i < 3; i++) { float t = fmodf(time + i / 3.0f, 1.0f); b.ring(c + V2(0, s * .3f), s * (.2f + t * .6f), 1.5f, hexc(0x60c0ff, .5f * (1 - t))); } break;
    }
}
