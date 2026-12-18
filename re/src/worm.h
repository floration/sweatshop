// worm.h - the bone worm: a long body of overlapping bony plates, its front end reared up into an S with a human skull
// for a head, a beard of red root-like tendrils hanging from under the neck, and rows of short legs along the belly that
// ripple like a centipede's. It slithers (a wave runs down the body side to side, with a hump rolling up and down), and
// spits a stream of green bile. Built like the crawler: textured boxes along a procedural spine, a lathed skull, one
// 8-bit 256x128 atlas.
#pragma once
#include "crawler.h"

static const ARect WM_SKULL = { 0, 0, 128, 64 }, WM_PLATE = { 128, 0, 64, 64 }, WM_FLESH = { 192, 0, 32, 64 }, WM_LEG = { 224, 0, 32, 64 },
    WM_JAW = { 0, 64, 32, 32 }, WM_BELLY = { 32, 64, 64, 32 }, WM_PLATE2 = { 96, 64, 64, 64 };

struct Worm : Crawler {
    static constexpr int N = 26;            // spine nodes, head to tail
    static constexpr float LEN = 4.2f;      // body length (m)
    static constexpr float SKW = 2.1f;      // skull scale
    static constexpr float DEATH_T = 1.1f;  // the death collapse; after it the body lies still
    static constexpr float NECK = 2.0f;     // how far along the body the reared neck comes down to the ground
    struct Spine { vec3 p[N]; float r[N]; float ground[N]; vec3 headP; mat3 headR; float jaw; };

    void build(psx::TexMgr& tm, int tpx, int tpy) {
        static const float SK[8][4] = { { 0, .052f, .07f, .02f }, { .035f, .058f, .082f, -.012f }, { .07f, .076f, .094f, -.008f }, { .11f, .084f, .1f, 0 },
            { .15f, .09f, .106f, .01f }, { .19f, .092f, .112f, .02f }, { .225f, .076f, .094f, .025f }, { .25f, .042f, .052f, .025f } };
        lathe(skull, SK, 8, 12, skullTop, WM_SKULL, [](int i, int j, float th, vec3& p) {
            if (cosf(th) > 0 && i >= 3 && i <= 6) p.z += .012f; if ((j == 5 || j == 7) && i == 3) p.z += .018f; if ((j == 4 || j == 8) && i == 2) p.x *= 1.12f; if (i <= 1) p.x *= .86f; });
        for (auto& v : skull.v) v = v * SKW;
        ZPaint P(57); paintWorm(P);
        glb = skullFromGlb(skull, P, WM_SKULL, -.065f * SKW, skullTop * SKW, glbEye, SKULL_FLIP);
        std::vector<u8> idx; u16 pal[256]; medianCut(P.c, idx, pal); atlas = tm.upload8(tpx, tpy, 256, 128, idx.data(), pal);
    }
    static void plateFill(ZPaint& P, ARect r, u32 k, vec3 base) {
        for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < r.x + r.w; x++) { int lx = x - r.x, ly = y - r.y;
            float a = P.n((float)x, (float)y, .08f, k), b = P.n((float)x, (float)y, .45f, k + 1, 3); vec3 c = base * (.7f + .45f * a + .2f * (b - .45f));
            float st = P.n((float)x, (float)y, .05f, k + 2); if (st > .55f) c = mix(c, V(.30f, .16f, .12f), clampf((st - .55f) * 3, 0, .6f));     // dried blood / rot
            if (fabsf(P.n((float)x, (float)y, .18f, k + 3, 3) - .47f) < .009f) c = c * .5f;                                                  // cracks
            float band = fabsf((lx % 32) - 15.5f) / 15.5f; if (band > .9f) c = c * .5f; else if (band > .78f) c = c * .82f; else if (band < .3f) c = c * 1.08f;                // the grooves between blocks
            if (ly < 5) c = c * (.55f + ly * .08f); else if (ly > r.h - 8) c = c * 1.15f;                                                      // the plate's front edge sits under the one before
            P.at(x, y) = c; }
    }
    void paintWorm(ZPaint& P) {
        Crawler::boneFill(P, WM_SKULL, 10, false); Crawler::boneFill(P, WM_JAW, 40, false); Crawler::boneFill(P, WM_LEG, 80, true);
        plateFill(P, WM_PLATE, 20, V(.62f, .47f, .40f)); plateFill(P, WM_PLATE2, 25, V(.56f, .44f, .39f));
        auto vOf = [&](float y) { return (1 - y / skullTop) * 63; };
        for (int s = -1; s <= 1; s += 2) { P.mul(64 + s * 25.0f, vOf(.13f), 6, 7, .72f); P.mul(64 + s * 10.0f, vOf(.125f), 9.5f, 8, .5f);
            P.ell(64 + s * 10.0f, vOf(.125f), 7, 6.5f, V(.04f, .03f, .02f), 1, .45f); P.ell(64 + s * 10.0f, vOf(.12f), 2.2f, 2, V(.25f, .55f, .12f), 1, .5f); }   // sockets, a sick green glint deep inside
        P.ell(64, vOf(.08f), 2.6f, 4.2f, V(.04f, .03f, .03f), 1, .4f);
        { int vt0 = (int)vOf(.045f), vt1 = (int)vOf(.012f); for (int x = 51; x <= 77; x++) for (int y = vt0; y <= vt1; y++) { bool gap = (x - 51) % 3 == 2; P.at(x, y) = gap ? V(.06f, .05f, .02f) : V(.80f, .74f, .52f) * (y == vt1 ? .8f : 1.0f); } }
        for (int i = 0; i < 9; i++) { int x = 52 + (int)(P.h(i, 1, 5) * 24), L = 3 + (int)(P.h(i, 2, 5) * 8), y0 = (int)vOf(.012f); for (int j = 0; j < L; j++) P.at(x, y0 + j) = mix(P.at(x, y0 + j), V(.30f, .55f, .10f), .75f); }   // bile drooling off the teeth
        for (int x = WM_JAW.x + 2; x < WM_JAW.x + 30; x++) for (int y = WM_JAW.y; y < WM_JAW.y + 7; y++) { bool gap = (x % 3) == 0; P.at(x, y) = gap ? V(.06f, .05f, .02f) : V(.80f, .74f, .52f) * (y == WM_JAW.y + 6 ? .7f : 1.0f); }
        // the tendrils: dark raw meat, veined, paler toward the tips
        for (int y = WM_FLESH.y; y < WM_FLESH.y + 64; y++) for (int x = WM_FLESH.x; x < WM_FLESH.x + 32; x++) { float m = P.n((float)x, (float)y, .15f, 200); float tip = (y - WM_FLESH.y) / 63.0f;
            vec3 c = mix(V(.34f, .08f, .06f), V(.62f, .38f, .30f), tip * .7f) * (.65f + .6f * m); if (fabsf(P.n((float)x, (float)y, .3f, 201, 3) - .47f) < .02f) c = V(.55f, .05f, .04f); P.at(x, y) = c; }
        // the belly: soft ridged hide
        for (int y = WM_BELLY.y; y < WM_BELLY.y + 32; y++) for (int x = WM_BELLY.x; x < WM_BELLY.x + 64; x++) { float m = P.n((float)x, (float)y, .2f, 210); vec3 c = V(.48f, .34f, .28f) * (.7f + .5f * m); if ((x % 8) < 2) c = c * .6f; P.at(x, y) = c; }
        // legs: dirt-black hooked tips
        for (int y = WM_LEG.y; y < WM_LEG.y + 64; y++) for (int x = WM_LEG.x; x < WM_LEG.x + 32; x++) { float t = smooth(30, 63, (float)(y - WM_LEG.y)); P.at(x, y) = mix(P.at(x, y), V(.10f, .08f, .05f), t * .85f); }
        ARect all[] = { WM_PLATE, WM_PLATE2, WM_LEG, WM_JAW, WM_BELLY }; for (auto& r : all) P.seams(r, .8f);
    }

    // the body's shape this moment, in world space. Everything (drawing, where the spit comes from) uses this.
    // pos: where the reared neck meets the ground; the skull is ahead of it, the tail trails 3 m behind.
    static Spine spine(vec3 pos, float yaw, int st, float t, float seed, float gait) {
        Spine S; mat3 Yw = yawMat(yaw); float ds = LEN / (N - 1);
        if (st == Z_DEAD) t = tmin(t, DEATH_T);   /* once it has collapsed, time stops for it: no sway, no head turning */
        float rear = 1.38f, sway = .5f, hump = 1, jaw = .08f, look = 0, lunge = 0, deadF = 0;
        float walk = st == Z_WALK ? 1.0f : 0.0f;
        rear += .06f * sinf(t * 1.1f + seed); look = .25f * sinf(t * .45f + seed) * (1 - walk * .5f); if (fmodf(t * .27f + seed, 1.0f) < .2f) jaw += .18f * tmax(0.0f, sinf(t * 18));
        if (st == Z_ATTACK) { float back = smooth(0, .35f, t) * (1 - smooth(.38f, .5f, t)), spit = smooth(.38f, .5f, t) * (1 - smooth(1.0f, 1.3f, t));
            rear += .3f * back - .25f * spit; jaw += .25f * back + .55f * spit; lunge = .35f * spit - .15f * back; }
        if (st == Z_HURT) { float r = sinf(tmin(t / .55f, 1.0f) * PI); rear += .3f * r; jaw += .3f * r; }
        if (st == Z_DEAD) { deadF = smooth(0, 1.1f, t); rear = lerpf(rear, .05f, deadF); sway *= 1 - deadF; hump *= 1 - deadF; jaw += .4f * deadF; }
        float ph = gait * 2 * PI * 1.1f + seed, idleW = t * .6f + seed;   // the slither wave runs tail-ward as it moves
        // walk back from the skull: pitch angle th (down-slope), heading phi (side to side)
        vec3 q[N]; q[0] = V(0, 0, 0); float phi = 0;
        for (int i = 1; i < N; i++) { float s = i * ds;
            float th = rear * smooth(0, .5f, s) * (1 - smooth(.8f, NECK, s)) - (.75f - .4f * deadF) * (1 - smooth(0, .45f, s));   // an arch: up from the ground, over, and the head hanging forward off the top
            float side = sway * (walk * sinf(s * 2 * PI / 1.7f - ph) + (1 - walk) * .35f * sinf(s * 2.4f - idleW)) * (.25f + .75f * smooth(.6f, 1.8f, s));
            phi = side + look * (1 - smooth(0, 1.2f, s));
            vec3 d = V(sinf(phi) * cosf(th), -sinf(th), cosf(phi) * cosf(th)); q[i] = q[i - 1] + d * ds; }
        // sit it on the ground: the flat part rests on its belly; the neck meets the ground at ~1.75 m along
        int kg = (int)(NECK / ds); float yLow = 1e9f; for (int i = kg; i < N; i++) yLow = tmin(yLow, q[i].y);
        vec3 anchor = V(q[kg].x, yLow, q[kg].z);
        for (int i = 0; i < N; i++) { float s = i * ds;
            float r = (.10f + .12f * smooth(0, .7f, s)) * (1 - .78f * smooth(1.8f, LEN, s)); S.r[i] = r;
            vec3 l = q[i] - anchor + V(0, r * .85f, -lunge * (1 - smooth(0, 1.6f, s)));
            float g = smooth(NECK - .5f, NECK + .2f, s); S.ground[i] = g;
            l.y += hump * g * (walk * .09f + .02f) * tmax(0.0f, sinf(s * 2 * PI / 1.1f - ph * 1.6f));   // the hump rolling down the back
            l.y = tmax(l.y, r * .7f);
            S.p[i] = pos + mvec(Yw, l); }
        // the skull: on the end of the neck, looking along its heading and a little down; nods forward to spit
        vec3 nd = S.p[0] - S.p[1]; float nl = len(nd); nd = nl > 1e-4f ? nd * (1 / nl) : V(0, 1, 0);
        float hy = atan2f(-(S.p[0].x - S.p[2].x), -(S.p[0].z - S.p[2].z)); (void)hy;
        mat3 Rb = mmul(Yw, rotY(-look * 1.3f)); float pitch = -.5f +(st == Z_ATTACK ? -.3f * smooth(.38f, .5f, t) * (1 - smooth(1.0f, 1.3f, t)) + .25f * smooth(0, .35f, t) * (1 - smooth(.38f, .5f, t)) : 0) + .5f * deadF;
        S.headR = mmul(Rb, rotX(pitch)); S.headP = S.p[0] + nd * .05f + mvec(S.headR, V(0, -.06f, .02f) * SKW); S.jaw = jaw;
        return S;
    }
    // where the bile comes out (between the jaws)
    static vec3 mouth(vec3 pos, float yaw, int st, float t, float seed, float gait) { Spine S = spine(pos, yaw, st, t, seed, gait); return S.headP + mvec(S.headR, V(0, .02f, -.14f) * SKW); }

    vec3 draw(psx::OT& ot_, psx::Gte& g_, const psx::LightRig& L_, vec3 pos, float yaw, int st, float t, float seed, float gait) {
        if (st == Z_DEAD) t = tmin(t, DEATH_T);   /* the tendrils stop swaying too */
        ot = &ot_; g = &g_; L = &L_; groundY = pos.y; maxUp = 0; Spine S = spine(pos, yaw, st, t, seed, gait); mat3 Yw = yawMat(yaw);
        vec3 up = V(0, 1, 0), back = mvec(Yw, V(0, 0, 1)); float walk = st == Z_WALK ? 1.0f : 0.0f, ph = gait * 2 * PI * 3.2f;
        // plates: each a band of bone over the next one back, dorsal side up (back-facing on the upright neck)
        for (int i = 0; i + 1 < N; i++) { vec3 a = S.p[i], b = S.p[i + 1], d = b - a; float l = len(d); if (l < 1e-4f) continue; float r = S.r[i], r1 = S.r[i + 1];
            vec3 hint = up * (S.ground[i] + .2f) + back * (1.2f - S.ground[i]); mat3 R = alongY(d, hint);
            float grow = (r1 > 1e-4f ? r1 / r : 1); box(R, a - d * .05f, V(-r * 1.1f, 0, -r * .7f), V(r * 1.1f, l * 1.12f, r * 1.0f), .8f, tclamp(grow * 1.16f, .7f, 1.3f), (i & 1) ? WM_PLATE2 : WM_PLATE);   // each plate flares at its back edge: a saw-toothed back
            box(R, a + mvec(R, V(0, 0, -r * .55f)), V(-r * .8f, 0, -r * .3f), V(r * .8f, l, r * .1f), 1, 1, WM_BELLY);   // the soft belly between the plates
            // centipede legs: a pair per segment once it's on the ground, rippling in a wave down the body
            if (S.ground[i] > .5f && i % 1 == 0 && i < N - 3) { vec3 side = norm(cross(d, up)); vec3 fwd = norm(V(-d.x, 0, -d.z));
                for (int sgi = -1; sgi <= 1; sgi += 2) { float lp = ph - i * .9f + (sgi > 0 ? PI : 0); float swing = walk * .07f * sinf(lp), lift = walk * .05f * tmax(0.0f, cosf(lp)) + (st == Z_DEAD ? .08f : 0);
                    vec3 root = a + d * .5f + side * (sgi * r * .85f) - up * (r * .35f); vec3 tip = V(0, groundY, 0) + root * 1.0f; tip.y = groundY + lift; tip = tip + side * (sgi * (r * .6f + .14f)) + fwd * swing;
                    vec3 knee = (root + tip) * .5f + side * (sgi * .06f) + up * (.08f + lift * .5f); bone(root, knee, .016f, WM_LEG, .8f); bone(knee, tip, .012f, WM_LEG, .4f); } } }
        // the beard: root-like tendrils hanging from under the reared neck, swaying, curling where they touch the ground
        for (int i = 2; i <= 8; i++) { vec3 a = S.p[i], d = S.p[i + 1] - a; float r = S.r[i]; vec3 fwd = norm(V(-d.x, 0, -d.z)); vec3 side = norm(cross(V(0, 1, 0), fwd));
            for (int k = 0; k < 2; k++) { float o = (k ? .5f : -.5f) * r * 1.1f + (i & 1 ? .02f : -.02f); vec3 cur = a + side * o + fwd * (r * .6f) - V(0, r * .3f, 0); int links = 3 + (i * 7 + k * 3) % 3;
                for (int j = 0; j < links; j++) { float sw = sinf(t * 1.6f + i * 1.3f + k * 2 + j * .7f) * (.04f + .02f * j); vec3 nx = cur + V(0, -.13f, 0) + side * sw + fwd * (.015f * j);
                    if (nx.y < groundY + .03f) { nx.y = groundY + .03f; nx = nx + fwd * .05f; } bone(cur, nx, .028f - j * .005f, WM_FLESH, .75f); cur = nx; } } }
        // skull and jaw
        mesh(S.headR, S.headP, skull);
        if (!glb) { const float K = SKW; mat3 Rj = mmul(S.headR, rotX(-S.jaw)); vec3 Pj = S.headP + mvec(S.headR, V(0, .045f, .015f) * K);
          box(Rj, Pj, V(-.042f, -.065f, -.1f) * K, V(.042f, -.035f, -.072f) * K, 1, 1, WM_JAW);
          for (int s = -1; s <= 1; s += 2) { box(Rj, Pj, V(s < 0 ? -.062f : .046f, -.06f, -.09f) * K, V(s < 0 ? -.046f : .062f, -.035f, -.01f) * K, 1, 1, WM_JAW); } }
        for (int s = 0; s < 2; s++) eye[s] = S.headP + mvec(S.headR, glb ? glbEye[s] : V(s ? .056f : -.056f, .152f, -.092f) * (SKW / Crawler::SKS));
        eyeFwd = mvec(S.headR, V(0, 0, -1));
        return S.headP + mvec(S.headR, V(0, .02f, -.14f) * SKW);
    }
};
