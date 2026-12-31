// hazard_models.h - goochie: how the things that turn up in the lane look (hazards.h says what they do).
#pragma once

enum { HZ_LOG, HZ_TIP, HZ_GEYSER, HZ_ARCH, HZ_COCO, HZ_VINES, HZ_CRYSTAL, HZ_TOTEM, HZ_RINGS, HZ_BUG, HZ_SHELL, HZ_THIEF, HZ_SPLIT, HZ_WIND, HZ_STAMPEDE, HZ_N, HZ_COIN = HZ_N, HZ_ALL_N };   // HZ_COIN: loose gold, only ever put there by the others
static const char* HZ_NAME[HZ_N] = { "SWINGING LOGS", "FALLING TRUNK", "GEYSERS", "LOW ARCH", "COCONUT BOMB", "VINE WALL", "SPLIT CRYSTAL", "TOTEM HEAD", "SPEED RINGS", "BATTERY BUG", "SPARE SHELL", "THIEF MONKEY", "SPLIT PATH", "GUST", "STAMPEDE" };
struct Haz { int k = 0; vec3 p = { 0, 0, 0 }, v = { 0, 0, 0 }; float t = 0, hp = 1, flash = 0, a = 0, b = 0, cd = 0, prevZ = -1e9f; int n = 0, mask = 0; u32 seed = 1; bool hit = false, dead = false; u8 cell[54] = {}; };
static const int VCX = 9, VCY = 6; static const float VCW = 2.1f, VCH = 1.8f, VX0 = -9.45f, VY0 = -5.2f;   // the vine wall's cells
static const float SPLIT_L = 130, RING_GAP = 26, RING_R = 2.4f; static const int RING_N = 6;
static const float LOG_HW = 2.6f, LOG_R = .85f, LOG_L = 27;

static vec3 hzRock(int look, int i) {
    static const vec3 A[8] = { { .5f, .5f, .5f }, { .80f, .60f, .40f }, { .46f, .44f, .36f }, { .6f, .55f, .45f }, { .66f, .63f, .54f }, { .27f, .22f, .22f }, { .70f, .54f, .95f }, { .4f, .45f, .6f } };
    int k = look >= 0 && look < 8 ? look : 0; return A[k] * (i & 1 ? 1.0f : .8f);
}
static vec3 hzCap(int look) { return look == 1 ? V(.95f, .85f, .62f) : look == 5 ? V(.40f, .29f, .26f) : look == 6 ? V(.55f, .92f, 1) : V(.38f, .60f, .24f); }
// everything dissolves as it goes past you, vertex by vertex, so nothing ever fills the screen
static void hzMelt(std::vector<Vtx>& o, size_t s0) { for (size_t i = s0; i < o.size(); i++) { float d = clampf((o[i].z - .5f) / 3.2f, 0, 1); if (d > 0) o[i].pad = (i8)(d * 127); } }

static float logAng(const Haz& h, int j, float time) { return .27f * sinf(time * 1.9f + (h.seed % 628) * .01f + j * PI); }
static vec3 logAt(const Haz& h, int j, float time) { float a = logAng(h, j, time); return V(sinf(a) * LOG_L, (j ? 2.7f : -2.3f) + LOG_L - cosf(a) * LOG_L, 0); }
// the falling trunk: upright at the side of the lane, tipping over as it nears. From its foot, which way it points
static float tipElev(float z) { float u = clampf((z + 80) / 56, 0, 1); return (90 - 56 * u * u) * PI / 180; }
static vec3 tipFoot(const Haz& h) { return V(h.a * 11.5f, -6.5f, 0); }
static vec3 tipDir(const Haz& h, float z) { float e = tipElev(z); return V(-h.a * cosf(e), sinf(e), 0); }
static const float TIP_L = 17;
static float geyserH(float z) { return 20 * smooth(-54, -40, z); }   // how high it's shooting by the time it's this near
static vec3 ringAt(const Haz& h, int i) { return V(sinf(i * .95f + (h.seed % 7)) * 5.2f, .7f + sinf(i * .8f + (h.seed % 5)) * 2.6f, h.p.z - i * RING_GAP); }

static void hzFronds(std::vector<Vtx>& o, vec3 c, vec3 ax, float s, float t) {   // a palm's crown at the end of a trunk pointing along ax
    vec3 U = norm(cross(ax, V(0, 0, 1))), W = cross(ax, U);
    for (int i = 0; i < 9; i++) { float a = i * 2 * PI / 9; vec3 d = U * cosf(a) + W * sinf(a), sd = cross(ax, d), m = c + d * (2.4f * s) + ax * (1.0f * s), e = c + d * (4.8f * s) - ax * ((.6f + .2f * sinf(t * 3 + i)) * s); vec3 g1 = i & 1 ? V(.30f, .66f, .24f) : V(.38f, .76f, .30f);
        tri(o, c, m + sd * (.8f * s), m - sd * (.8f * s), g1, M_LIT); tri(o, m + sd * (.8f * s), e, m - sd * (.8f * s), g1 * .8f, M_LIT); }
}
static void hzBoar(std::vector<Vtx>& o, vec3 p, float ph, float s, bool hot) {   // galloping away from you
    vec3 c = hot ? V(.28f, .16f, .14f) : V(.42f, .29f, .20f), d = c * .65f; float hop = fabsf(sinf(ph)) * .5f * s; vec3 b = p + V(0, 1.5f * s + hop, 0); Xf x = xfRot(xfAt(b, s), V(1, 0, 0), sinf(ph) * .16f);
    ellip(o, x, V(0, 0, 0), V(.85f, .85f, 1.6f), 8, 5, c, d); ellip(o, x, V(0, .55f, -.5f), V(.55f, .5f, .9f), 7, 4, d, d); ellip(o, x, V(0, .1f, -1.7f), V(.55f, .55f, .7f), 7, 4, c, d);
    for (int e = -1; e <= 1; e += 2) { spike(o, x, V(e * .4f, -.1f, -2.1f), V(e * .7f, .5f, -2.7f), .13f, 5, V(.95f, .9f, .78f)); spike(o, x, V(e * .4f, .5f, -1.6f), V(e * .6f, 1.1f, -1.5f), .2f, 4, d);
        for (int f = 0; f < 2; f++) { float sw = sinf(ph + f * PI) * .8f; limb(o, x, V(e * .5f, -.5f, f ? .9f : -.9f), V(e * .5f, -1.5f, (f ? .9f : -.9f) + sw), .17f, .17f, d); } }
    limb(o, x, V(0, .3f, 1.5f), V(.2f * sinf(ph * 2), .8f, 1.9f), .06f, .06f, d);
}

static void drawHaz(FrameDesc& F, const Haz& h, int look, float time, vec3 cam) {
    std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; size_t s0 = o.size(); const vec3 WH = V(1, 1, 1); auto H = [&](int i, int j) { return hashf(h.seed, i, 300 + j); };
    if (h.p.z < -RUN_Z_DODGE - 60 && h.k != HZ_RINGS) return; const float z = h.p.z;
    switch (h.k) {
    case HZ_LOG: if (z < cam.z + 2) for (int j = 0; j < 2; j++) {
        vec3 c = logAt(h, j, time) + V(0, 0, z); float a = logAng(h, j, time); vec3 ax = V(cosf(a), sinf(a), 0), bk = V(.50f, .34f, .20f), en = V(.86f, .68f, .42f);
        for (int s = -1; s <= 1; s += 2) { iTube(o, c, c + ax * (s * LOG_HW), LOG_R, LOG_R * .94f, 9, bk, M_LIT, true, en); vec3 k = c + ax * (s * LOG_HW * .7f); iTube(o, k - ax * .18f, k + ax * .18f, LOG_R * 1.08f, LOG_R * 1.08f, 9, V(.36f, .52f, .20f), M_LIT, true);
            vec3 top = V(s * LOG_HW * .7f, (j ? 2.7f : -2.3f) + LOG_L, z - j * .5f); drawLiana(o, top, k + V(0, LOG_R, 0), V(-a * 6, 0, 0), .2f, 0, time, h.seed + s + j * 5); }
        for (int q = 0; q < 4; q++) { vec3 b = c + ax * ((H(q, j) - .5f) * 4) + V(0, 0, LOG_R * .8f); spike(o, JI, b, b + V((H(q, 3) - .5f) * .6f, (H(q, 4) - .3f) * .8f, .9f), .2f, 5, bk * .8f); } } break;
    case HZ_TIP: { vec3 f = tipFoot(h) + V(0, 0, z), d = tipDir(h, z); iRock(o, f - V(0, 1.2f, 0), V(3, 2.2f, 2.6f), h.seed, hzRock(look, 1), hzCap(look), .9f);
        if (look == 1 || look == 2) { for (int i = 0; i < 7; i++) iTube(o, f + d * (i * TIP_L / 7), f + d * ((i + 1) * TIP_L / 7 + .1f), .95f - i * .05f, .84f - i * .05f, 8, i & 1 ? V(.60f, .42f, .25f) : V(.48f, .33f, .19f), M_LIT, false); hzFronds(o, f + d * TIP_L, d, 1.1f, time); }
        else { vec3 c = hzRock(look, 1); for (int i = 0; i < 6; i++) { vec3 a = f + d * (i * TIP_L / 6), b = f + d * ((i + 1) * TIP_L / 6 - .15f); iTube(o, a, b, 1.0f, 1.0f, look == 5 ? 6 : 10, c * (.85f + .25f * H(i, 1))); } iTube(o, f + d * (TIP_L - .4f), f + d * (TIP_L + .6f), 1.4f, 1.4f, 8, c); }
        if (z > -78 && z < -24) for (int k = 0; k < 5; k++) sprite(g, f + V((H(k, 5) - .5f) * 4, H(k, 6) * 2, 1.5f), 1 + H(k, 7), G_SOFT, V(.8f, .7f, .55f), .25f); break; }
    case HZ_GEYSER: { bool lava = look == 5; vec3 c = lava ? V(1, .42f, .08f) : look == 6 ? V(.45f, .85f, 1) : V(.85f, .96f, 1), b = V(h.p.x, SEA_Y, z);
        for (int k = 0; k < 7; k++) { float a = k * 2 * PI / 7; iRock(o, b + V(cosf(a) * 2.1f, 0, sinf(a) * 1.8f), V(.9f, .8f + H(k, 1) * .7f, .8f), h.seed + k, hzRock(look, k), hzCap(look), .6f); }
        float gh = geyserH(z), pre = smooth(-130, -56, z);
        for (int k = 0; k < 8; k++) { float f = fmodf(time * 1.6f + k / 8.0f, 1.0f); sprite(g, b + V((H(k, 2) - .5f) * 2.4f, f * (1 + 2.5f * pre), 1), (.35f + .5f * f) * (.4f + pre), G_RING, c, (1 - f) * pre); }   // bubbling before it goes
        sprite(g, b + V(0, .6f, 1), 3.2f, G_SOFT, c, .35f * pre);
        if (gh > .3f) { vec3 top = b + V(0, gh, 0); beam(g, b, top, 1.25f, c * .85f, .75f, cam, G_SOLIDBEAM); beam(g, b, top, .6f, mix(c, WH, .6f), .9f, cam, G_SOLIDBEAM);
            for (int k = 0; k < 14; k++) { float f = fmodf(time * 1.4f + H(k, 3), 1.0f), a = H(k, 4) * 6.28f; sprite(g, b + V(cosf(a) * (1 + f * .5f), f * gh, 1), .9f + f * .9f, G_SOFT, mix(WH, c, .5f), .55f); }
            for (int k = 0; k < 10; k++) { float f = fmodf(time * .9f + H(k, 5), 1.0f), a = H(k, 6) * 6.28f; sprite(g, top + V(cosf(a) * f * 4.5f, 2 * f - 6 * f * f, sinf(a) * f * 3), 1.4f - f * .7f, G_SOFT, c, 1 - f); }
            if (lava) jLight(F, b + V(0, 6, 2), 22, c * 1.6f); } break; }
    case HZ_ARCH: { bool over = h.n == 1; float y0 = over ? SEA_Y : h.a, y1 = over ? h.a : h.a + 7; int i = 0; vec3 cc = hzCap(look);   // goochie: over this one, under that one
        for (float y = y0 + 1.4f; y < y1 + 1.2f; y += 2.5f, i++) for (int k = -4; k <= 4; k++) { float yy = tmin(y, y1 - 1.35f); if (!over && y > y0 + 2) yy = y; iRock(o, V(k * 2.8f + (i & 1) * 1.2f, yy, z - (i & 1) * .5f), V(1.9f, 1.42f, 1.5f), h.seed + k * 13 + i * 7, hzRock(look, k + i), cc, .9f, 7, 5); }
        for (int s = -1; s <= 1; s += 2) for (float y = SEA_Y; y < (over ? 4.0f : y1 + 1); y += 3) iRock(o, V(s * 13.2f, y + 1.5f, z), V(2.2f, 2.1f, 2), h.seed + (int)y * 3 + s, hzRock(look, (int)y), cc, .9f, 7, 5);
        if (look != 5) for (int k = 0; k < 7; k++) { float x = -9.0f + k * 3; if (over) jBush(o, V(x, y1 - .2f, z + .4f), .6f, look == 6 ? V(.3f, .8f, .9f) : V(.32f, .58f, .22f), h.seed % 31 + k); else jVine(o, V(x, y0 + 1, z + 1.3f), 1.8f + H(k, 1), time, h.seed % 77 + k, look == 6 ? V(.3f, .7f, .85f) : V(.26f, .50f, .18f)); }
        if (look == 5 || look == 6) beam(g, V(-11, over ? y1 : y0, z + 1.5f), V(11, over ? y1 : y0, z + 1.5f), look == 6 ? .34f : .22f, look == 6 ? V(1, .35f, .75f) : V(1, .45f, .1f), .9f, cam);   // a lit edge, or it's lost among the crystals and the lava
        for (int k = -1; k <= 1; k++) { float f = fmodf(time * 1.5f, 1.0f), y = over ? y1 + 1 + f * 2 : y0 - 1 - f * 2, d = over ? -.8f : .8f; vec3 m = V(k * 5.5f, y, z + 1); float w = .16f + (cam.z - z) * .0022f; beam(g, m + V(-1, d, 0), m, w, V(1, .9f, .35f), 1 - f, cam, G_SOLIDBEAM); beam(g, m + V(1, d, 0), m, w, V(1, .9f, .35f), 1 - f, cam, G_SOLIDBEAM); }   // which way to go
        break; }
    case HZ_COCO: { vec3 p = h.p; drawLiana(o, V(p.x, p.y + 40, z), p + V(0, 1.6f, 0), V(sinf(time * 1.7f) * 2, 0, 0), .24f, 0, time, h.seed); bool fl = h.flash > 0; vec3 c = fl ? WH : V(.44f, .28f, .14f);
        static const vec3 Q[7] = { { 0, 0, .7f }, { -1.1f, .2f, .2f }, { 1.1f, .1f, .3f }, { -.6f, -1.0f, .4f }, { .6f, -1.0f, .3f }, { 0, 1.0f, 0 }, { 0, -.4f, -.8f } };
        for (int k = 0; k < 7; k++) { sphere(o, p + Q[k], .85f, c * (k & 1 ? .85f : 1.0f), fl ? M_EMIT : M_LIT); if (k < 5) sphere(o, p + Q[k] + V(.1f, .15f, .72f), .16f, V(.12f, .07f, .04f), M_LIT); }
        limb(o, JI, p + V(0, 1.4f, 0), p + V(.5f, 2.4f, .2f), .09f, .09f, V(.9f, .8f, .5f)); float k = .6f + .4f * sinf(time * 16); sprite(g, p + V(.5f, 2.5f, .3f), .9f * k, G_SOFT, V(1, .7f, .2f), 1); sprite(g, p + V(.5f, 2.5f, .4f), .35f, G_SOFT, WH, 1);   // a lit fuse, so it reads as a bomb
        sprite(g, p, 3.4f, G_RING, V(1, .55f, .2f), .35f + .25f * sinf(time * 6)); break; }
    case HZ_VINES: { vec3 gr = look == 6 ? V(.26f, .62f, .78f) : V(.28f, .52f, .18f);
        for (int s = -1; s <= 1; s += 2) iTube(o, V(s * 11.4f, SEA_Y - 1, z), V(s * 10.8f, 11, z), 1.5f, 1.1f, 8, V(.40f, .29f, .19f)); iTube(o, V(-12, 7.2f, z), V(12, 8.2f, z), 1.0f, .9f, 8, V(.36f, .26f, .17f));
        for (int j = 0; j < VCY; j++) for (int i = 0; i < VCX; i++) { int hp = h.cell[j * VCX + i]; if (!hp) continue; vec3 c = V(VX0 + (i + .5f) * VCW, VY0 + (j + .5f) * VCH, z); float w = .24f, q = (H(i + j * 9, 1) - .5f) * .7f; vec3 k = hp < 4 ? V(.60f, .46f, .16f) : gr * (.8f + .4f * H(i + j * 9, 2));
            limb(o, JI, c + V(-1.05f, -.9f + q, .1f), c + V(1.05f, .9f + q * .5f, .1f), w, w, k); limb(o, JI, c + V(1.05f, -.9f, -.1f), c + V(-1.05f, .9f - q, -.1f), w, w, k * .8f); limb(o, JI, c + V(q, -1, .2f), c + V(-q, 1, .2f), w * .8f, w * .8f, k * 1.15f);
            if (H(i + j * 9, 3) < .6f) ellip(o, xfAt(c + V(q, q, .4f)), V(0, 0, 0), V(.55f, .3f, .2f), 6, 3, k * 1.5f, k); if (H(i + j * 9, 4) < .12f) sphere(o, c + V(-q, q, .5f), .3f, V(1, .4f, .6f), M_LIT); }
        break; }
    case HZ_CRYSTAL: { vec3 p = h.p, c = V(.55f, .95f, 1); float a = time * .8f; for (int k = 0; k < 6; k++) { float b = a + k * PI / 3; jCrystal(o, p, V(cosf(b), sinf(b * 1.3f) * .5f, sinf(b)), 2.0f, .55f, k & 1 ? c : V(1, .6f, .95f), h.seed % 991 + k); } jCrystal(o, p, V(0, 1, 0), 2.9f, .8f, h.flash > 0 ? WH : c, 3); jCrystal(o, p, V(0, -1, 0), 2.9f, .8f, h.flash > 0 ? WH : c, 4);
        sprite(g, p, 4.5f, G_SOFT, c, h.flash > 0 ? .8f : .35f); sprite(g, p, 3.0f + .2f * sinf(time * 5), G_RING, V(.8f, 1, 1), .5f); break; }
    case HZ_TOTEM: { vec3 p = h.p, st = look == 5 ? V(.36f, .28f, .27f) : look == 6 ? V(.56f, .46f, .80f) : V(.60f, .57f, .47f), dk = V(.09f, .07f, .07f); Xf x = xfAt(p); bool fl = h.flash > 0; if (fl) st = WH; int m = fl ? M_EMIT : M_LIT;
        iBox(o, x, V(0, -6.5f, -.3f), V(2.1f, 3.6f, 1.7f), st * .8f, st, m); iBox(o, x, V(0, -4.6f, 0), V(2.5f, .4f, 2.1f), st * .95f, st, m); iBox(o, x, V(0, 0, 0), V(2.7f, 3.0f, 2.1f), st, st * 1.1f, m); iBox(o, x, V(0, 2.2f, 2.2f), V(2.9f, .5f, .5f), st * 1.12f, st * 1.2f, m); iBox(o, x, V(0, .4f, 2.3f), V(.5f, 1.2f, .5f), st * 1.1f, m);
        for (int s = -1; s <= 1; s += 2) { iBox(o, x, V(s * 3.0f, .2f, 0), V(.5f, 1.6f, .8f), st * .9f, m); iBox(o, x, V(s * 1.5f, 1.0f, 2.12f), V(.85f, .75f, .1f), dk); spike(o, x, V(s * 1.8f, 2.8f, 0), V(s * 2.8f, 5.2f, 0), .7f, 6, V(.85f, .30f, .16f));
            bool on = (s < 0 ? h.a : h.b) > 0; if (on) { vec3 e = p + V(s * 1.5f, 1.0f, 2.4f); sphere(o, e, .62f, V(1, .35f, .15f), M_EMIT); sphere(o, e + V(0, 0, .45f), .26f, V(1, .95f, .7f), M_EMIT); sprite(g, e, 1.9f, G_SOFT, V(1, .35f, .1f), .6f + .25f * sinf(time * 7)); } else for (int q = 0; q < 2; q++) sprite(g, p + V(s * 1.5f, 1.2f + fmodf(time + q * .5f, 1.0f) * 2, 2.6f), .8f, G_SOFT, V(.3f, .3f, .32f), .3f); }
        float op = h.cd < .4f ? 1.0f : .45f; iBox(o, x, V(0, -1.6f, 2.12f), V(1.7f, .8f * op, .1f), dk); if (h.cd < .4f) sprite(g, p + V(0, -1.6f, 2.6f), 2.2f, G_SOFT, V(1, .3f, .1f), .8f); for (int q = -2; q <= 2; q++) { iBox(o, x, V(q * .68f, -1.6f + .75f * op, 2.25f), V(.24f, .28f, .1f), V(.9f, .86f, .7f)); }
        break; }
    case HZ_RINGS: for (int i = 0; i < RING_N; i++) { vec3 c = ringAt(h, i); if (c.z > cam.z - .6f || c.z < -300) continue; bool got = h.mask >> i & 1; vec3 col = got ? V(.4f, 1, .6f) : mix(V(1, .85f, .25f), V(1, .45f, .9f), i / (RING_N - 1.0f)); float w = .15f + (cam.z - c.z) * .0028f, al = smooth(-300, -220, c.z) * clampf((cam.z - c.z) / 4, 0, 1);
            for (int k = 0; k < 20; k++) { float a0 = k * PI / 10, a1 = (k + 1.15f) * PI / 10; beam(g, c + V(cosf(a0), sinf(a0), 0) * RING_R, c + V(cosf(a1), sinf(a1), 0) * RING_R, w * (1 + .3f * sinf(time * 9 - k * .63f)), col, al, cam, G_SOLIDBEAM); } sprite(g, c, RING_R * 1.35f, G_RING, col, .45f * al); } break;
    case HZ_BUG: { vec3 p = h.p; bool fl = h.flash > 0; float fp = sinf(time * 60) * .7f; vec3 y = fl ? WH : V(1, .84f, .12f), k = fl ? WH : V(.12f, .11f, .14f); Xf x = xfRot(xfAt(p, 1.15f), V(0, 1, 0), h.v.x * .05f + .5f); int m = fl ? M_EMIT : M_LIT;   // a battery with wings
        vec3 a = x(V(0, 0, -1.1f)), b = x(V(0, 0, .35f)), c = x(V(0, 0, 1.1f)), d = x(V(0, 0, 1.35f)); iTube(o, a, b, .62f, .62f, 10, y, m); iTube(o, b, c, .64f, .64f, 10, k, m); iTube(o, c, d, .26f, .26f, 8, V(.8f, .82f, .86f), m);
        for (int e = -1; e <= 1; e += 2) { sphere(o, x(V(e * .38f, .42f, 1.0f)), .27f, WH, M_EMIT); sphere(o, x(V(e * .40f, .44f, 1.22f)), .13f, k, M_LIT); vec3 r = x(V(e * .3f, .5f, -.1f)); for (int q = 0; q < 2; q++) { vec3 tp = x(V(e * 1.9f, .9f + fp, -.6f + q * .9f)); tri(o, r, tp, x(V(e * 1.0f, .5f + fp * .5f, -.9f + q)), V(.75f, .95f, 1), M_EMIT); } for (int q = 0; q < 3; q++) limb(o, x, V(e * .4f, -.4f, -.6f + q * .55f), V(e * .7f, -1.0f, -.7f + q * .55f), .05f, .05f, k); }
        for (int q = 0; q < 3; q++) { float s = floorf(time * 14) + q * 7; vec3 e = p; for (int i = 0; i < 3; i++) { vec3 f = e + V(hashf((int)s, i, 1) - .5f, hashf((int)s, i, 2) - .5f, .2f) * 1.6f; beam(g, e, f, .09f, V(.7f, .9f, 1), 1, cam, G_SOLIDBEAM); e = f; } } sprite(g, p, 3, G_SOFT, V(1, .9f, .3f), .5f); break; }
    case HZ_SHELL: { vec3 p = h.p + V(0, sinf(time * 3) * .25f, 0); Xf x = xfRot(xfAt(p, 1.25f), V(0, 1, 0), sinf(time * 1.6f) * .7f); for (int r = -4; r <= 4; r++) { float a = PI / 2 + r * .27f; limb(o, x, V(0, -.8f, 0), V(cosf(a) * 1.25f, -.8f + sinf(a) * 1.75f, .12f * (r & 1)), .17f, .20f, r & 1 ? V(1, .50f, .38f) : V(1, .72f, .58f)); } box(o, x, V(0, -.85f, 0), V(.45f, .2f, .2f), V(1, .60f, .48f));
        sprite(g, p, 3.2f, G_SOFT, V(1, .5f, .4f), .45f); sprite(g, p, 2.2f + .2f * sinf(time * 5), G_RING, V(1, .85f, .7f), .8f); break; }
    case HZ_THIEF: { Xf x = xfRot(xfAt(h.p, 1.45f), V(0, 0, 1), h.v.x * .02f); drawLiana(o, V(h.p.x * .6f, h.p.y + 42, z), x(MONKEY_GRIP), V(-h.v.x * .2f, 0, 0), .27f, 5.5f, time, h.seed); drawMonkey(o, x, time * 1.6f, h.flash > 0 ? 1.0f : 0.0f, true); drawChest(o, g, x(V(.55f, -.55f, .75f)), .95f, 0, h.flash > 0, time, true); break; }
    case HZ_SPLIT: { vec3 cc = hzCap(look); for (float s = 0; s < SPLIT_L; s += 5.2f) { float zz = z - s; if (zz > cam.z + 3 || zz < -RUN_Z_DODGE - 60) continue; int i = (int)(s / 5.2f); float w = 1.15f * smooth(-4, 7, s) + .35f, hh = 5.5f + H(i, 1) * 3 - 5 * smooth(6, -3, s); vec3 c = V((H(i, 2) - .5f) * .3f, 0, zz);
            iRock(o, c + V(0, SEA_Y + hh * .55f, 0), V(w * 1.5f, hh * .75f, 3.6f), h.seed + i * 5, hzRock(look, i), cc, .9f, 8, 5); iRock(o, c + V(0, SEA_Y + hh * 1.5f, 0), V(w * 1.15f, hh * .75f, 3.2f), h.seed + i * 5 + 2, hzRock(look, i + 1), cc, .9f, 8, 5); }
        if (z < cam.z) for (int s = -1; s <= 1; s += 2) { bool risky = s == h.n; vec3 c = risky ? V(1, .22f, .12f) : V(.25f, 1, .45f), b = V(s * 2.3f, 2.2f, z); limb(o, JI, V(0, 2.8f, z), b + V(0, .6f, 0), .1f, .1f, V(.35f, .25f, .15f)); box(o, JI, b, V(.38f, .5f, .38f), c, M_EMIT); sprite(g, b, 2.4f + (cam.z - z) * .012f, G_SOFT, c, .8f); }   // a green lantern on the safe side, a red one on the rich side
        break; }
    case HZ_WIND: { float k = smooth(.2f, 1.2f, h.t) * smooth(5.6f, 4.8f, h.t); for (int i = 0; i < 70; i++) { float sp = 30 + H(i, 1) * 30, f = fmodf(time * sp + H(i, 2) * 90, 90.0f) - 45, zz = -2 - H(i, 3) * 60; vec3 p = V(cam.x + f * h.a, SEA_Y + 1 + H(i, 4) * 26 + sinf(time * 3 + i), zz); beam(g, p, p + V(h.a * (3 + H(i, 5) * 4), 0, 1.5f), .05f + .001f * -zz, V(.9f, 1, 1), .55f * k, cam); if (i < 14 && look != 5) { Xf x = xfRot(xfAt(p, .5f), V(1, 1, 0), time * 7 + i); box(o, x, V(0, 0, 0), V(.8f, .05f, .4f), look == 6 ? V(.4f, .8f, 1) : V(.42f, .66f, .22f)); } } break; }
    case HZ_STAMPEDE: { bool hot = look == 5; for (int i = 0; i < 30; i++) { float zz = 22 - h.t * 30 + H(i, 1) * 36, x = (H(i, 2) - .5f) * 34; if (zz > cam.z - 2 || zz < -190) continue; hzBoar(o, V(x, SEA_Y - .2f, zz), time * 13 + i, 1.15f + H(i, 3) * .5f, hot); for (int q = 0; q < 2; q++) sprite(g, V(x + (H(i, q + 4) - .5f) * 2, SEA_Y + .6f, zz + 2 + q), 1.6f + q, G_SOFT, look == 1 ? V(.95f, .85f, .65f) : V(.7f, .66f, .58f), .22f); }
        if (h.cd < .9f) { float u = h.cd / .9f, y = h.v.y - 1.6f; hzBoar(o, V(h.v.x, u < .25f ? y : y + (SEA_Y - y) * ((u - .25f) / .75f) * ((u - .25f) / .75f), h.v.z - h.cd * 24), time * 13, 1.5f, hot); } break; }   // the one that leapt up at an enemy, dropping back
    case HZ_COIN: drawCoin(o, g, h.p + V(0, sinf(time * 3 + h.seed % 6) * .2f, 0), 1.15f, time * 5); sprite(g, h.p, 2.4f, G_SOFT, V(1, .8f, .3f), .4f); break;
    }
    hzMelt(o, s0);
}
