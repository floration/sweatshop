// actor.h - AnimationSystem and the character: a 16-part rigid-skinned skeleton (one matrix per part, the way PS1
// characters were built), keyframed clips sampled from authored curves, one small vertex animation (breathing chest),
// and a 4-bit CLUT texture atlas painted procedurally into VRAM.
#pragma once
#include "psx.h"
#include "model.h"

enum { B_PELVIS, B_CHEST, B_HEAD, B_UARM_L, B_FARM_L, B_HAND_L, B_UARM_R, B_FARM_R, B_HAND_R, B_THIGH_L, B_SHIN_L, B_FOOT_L, B_THIGH_R, B_SHIN_R, B_FOOT_R, B_GUN, B_COUNT };
enum { R_SKIN, R_FACE, R_HAIR, R_JACKET, R_PANTS, R_BOOTS, R_BELT, R_METAL };
struct BoneDef { int parent; vec3 off, mn, mx; float taper; int region; };
static const BoneDef BONES[B_COUNT] = {
    { -1, { 0, .97f, 0 },      { -.15f, -.07f, -.10f }, { .15f, .10f, .10f },   1.0f, R_BELT },
    { 0,  { 0, .10f, 0 },      { -.16f, 0, -.105f },   { .16f, .44f, .11f },   1.15f, R_JACKET },
    { 1,  { 0, .46f, 0 },      { -.095f, 0, -.11f },   { .095f, .25f, .10f },  .85f, R_HAIR },
    { 1,  { -.235f, .40f, 0 }, { -.055f, -.29f, -.055f }, { .055f, .03f, .055f }, .85f, R_JACKET },
    { 3,  { 0, -.29f, 0 },     { -.045f, -.26f, -.045f }, { .045f, 0, .045f }, .80f, R_JACKET },
    { 4,  { 0, -.26f, 0 },     { -.035f, -.10f, -.03f }, { .035f, 0, .03f },   .9f, R_SKIN },
    { 1,  { .235f, .40f, 0 },  { -.055f, -.29f, -.055f }, { .055f, .03f, .055f }, .85f, R_JACKET },
    { 6,  { 0, -.29f, 0 },     { -.045f, -.26f, -.045f }, { .045f, 0, .045f }, .80f, R_JACKET },
    { 7,  { 0, -.26f, 0 },     { -.035f, -.10f, -.03f }, { .035f, 0, .03f },   .9f, R_SKIN },
    { 0,  { -.095f, -.05f, 0 },{ -.075f, -.43f, -.08f }, { .075f, 0, .08f },   .78f, R_PANTS },
    { 9,  { 0, -.43f, 0 },     { -.06f, -.42f, -.06f },  { .06f, 0, .065f },   .82f, R_PANTS },
    { 10, { 0, -.42f, 0 },     { -.05f, -.075f, -.17f }, { .05f, .02f, .05f }, 1.0f, R_BOOTS },
    { 0,  { .095f, -.05f, 0 }, { -.075f, -.43f, -.08f }, { .075f, 0, .08f },   .78f, R_PANTS },
    { 12, { 0, -.43f, 0 },     { -.06f, -.42f, -.06f },  { .06f, 0, .065f },   .82f, R_PANTS },
    { 13, { 0, -.42f, 0 },     { -.05f, -.075f, -.17f }, { .05f, .02f, .05f }, 1.0f, R_BOOTS },
    { 8,  { 0, -.07f, -.01f }, { -.018f, -.03f, -.19f }, { .018f, .06f, .02f }, 1.0f, R_METAL },
};

// ---- animation clips: keyframes (root height + one euler rotation per bone), authored from curves at load ----
struct Key { float rootY; vec3 rot[B_COUNT]; };
struct Clip { std::vector<Key> keys; float dur = 1; bool loop = true; };
enum { A_IDLE, A_WALK, A_RUN, A_AIM, A_BACK, A_COUNT };
struct Anims {
    Clip clip[A_COUNT];
    static inline float AIM[11] = { 1.5f, -.26f, .05f, 1.57f, -.359f, 1.525f, .391f, .034f, -1.589f, .138f, -.006f };   /* the aim pose's arm angles (tuned by the stage test) */
    static Key pose(int a, float ph) {   // ph 0..1 around the cycle
        Key k; k.rootY = 0; for (auto& r : k.rot) r = V(0, 0, 0); float s = sinf(ph * 2 * PI), c = cosf(ph * 2 * PI), s2 = sinf(ph * 4 * PI);
        k.rot[B_UARM_L].z = -.10f; k.rot[B_UARM_R].z = .10f; k.rot[B_FARM_L].x = .15f; k.rot[B_FARM_R].x = .15f;
        k.rot[B_HAND_R].y = 1.45f;   /* the gun hand turned thumb-forward: the Colt hangs at your side, slide to the front */
        if (a == A_IDLE) { k.rootY = -.005f + .006f * s; k.rot[B_CHEST].x = .02f * s; k.rot[B_HEAD].x = -.03f * s; k.rot[B_HEAD].y = .12f * sinf(ph * 2 * PI + 1); k.rot[B_UARM_L].x = .04f * s; k.rot[B_UARM_R].x = .04f * s; }
        if (a == A_WALK || a == A_RUN || a == A_BACK) {
            float A = a == A_RUN ? .75f : .45f, kneeA = a == A_RUN ? 1.25f : .7f, dir = a == A_BACK ? -1.0f : 1.0f;
            k.rot[B_THIGH_L].x = A * s * dir; k.rot[B_THIGH_R].x = -A * s * dir;
            k.rot[B_SHIN_L].x = -kneeA * tmax(0.0f, sinf(ph * 2 * PI - .9f * dir)) - .05f; k.rot[B_SHIN_R].x = -kneeA * tmax(0.0f, -sinf(ph * 2 * PI - .9f * dir)) - .05f;
            k.rot[B_FOOT_L].x = .2f * c; k.rot[B_FOOT_R].x = -.2f * c;
            k.rot[B_UARM_L].x = -A * .8f * s * dir; k.rot[B_UARM_R].x = A * .8f * s * dir; k.rot[B_FARM_L].x = a == A_RUN ? 1.2f : .35f; k.rot[B_FARM_R].x = a == A_RUN ? 1.2f : .35f;
            k.rot[B_PELVIS].y = .10f * s * dir; k.rot[B_CHEST].y = -.14f * s * dir; k.rot[B_CHEST].x = a == A_RUN ? .18f : .04f; k.rootY = (a == A_RUN ? .045f : .025f) * fabsf(s2) - (a == A_RUN ? .04f : .01f);
        }
        if (a == A_AIM) {   /* two-handed: the gun arm straight out and angled in so the gun sits in front of the right eye, its forearm
                               rolled thumb-up; the left arm bent across to cup the right hand round the grip */
            k.rootY = -.01f; k.rot[B_HAND_R].y = 0; k.rot[B_UARM_R].x = AIM[0]; k.rot[B_UARM_R].z = AIM[1]; k.rot[B_FARM_R].x = AIM[2]; k.rot[B_FARM_R].y = AIM[3]; k.rot[B_HAND_R].x = AIM[4];
            k.rot[B_UARM_L].x = AIM[5]; k.rot[B_UARM_L].z = AIM[6]; k.rot[B_FARM_L].x = AIM[7]; k.rot[B_FARM_L].y = AIM[8]; k.rot[B_FARM_L].z = AIM[9]; k.rot[B_HAND_L].z = AIM[10];
            k.rot[B_CHEST].y = .05f; k.rot[B_THIGH_L].x = .12f; k.rot[B_THIGH_R].x = -.15f; k.rot[B_SHIN_R].x = -.1f; k.rot[B_HEAD].x = .05f * s; }
        return k;
    }
    void build() {
        int nk[A_COUNT] = { 4, 8, 8, 2, 8 }; float dur[A_COUNT] = { 3.0f, 1.05f, .62f, 1.0f, 1.3f };
        for (int a = 0; a < A_COUNT; a++) { clip[a].dur = dur[a]; clip[a].keys.clear(); for (int i = 0; i < nk[a]; i++) clip[a].keys.push_back(pose(a, (float)i / nk[a])); }
    }
    // sample with linear blending between keys, or snapped to 15 keys a second when S.stepAnim
    Key sample(int a, float t) const {
        const Clip& c = clip[a]; if (psx::S.stepAnim) t = floorf(t * 15) / 15; float ph = fmodf(t / c.dur, 1.0f); if (ph < 0) ph += 1;
        float f = ph * c.keys.size(); int i = (int)f % (int)c.keys.size(), j = (i + 1) % (int)c.keys.size(); float w = f - floorf(f);
        Key k; k.rootY = lerpf(c.keys[i].rootY, c.keys[j].rootY, w); for (int b = 0; b < B_COUNT; b++) k.rot[b] = mix(c.keys[i].rot[b], c.keys[j].rot[b], w); return k;
    }
    static Key blend(const Key& a, const Key& b, float w) { Key k; k.rootY = lerpf(a.rootY, b.rootY, w); for (int i = 0; i < B_COUNT; i++) k.rot[i] = mix(a.rot[i], b.rot[i], w); return k; }
};

// ---- zombie motion, straight from curves: (state, seconds in it, a per-zombie seed so two never move in step) ----
// rot.x > 0 tips a part backward (its +y toward +z); forward is -z. The death pose is shared with the player.
enum { Z_IDLE, Z_WALK, Z_ATTACK, Z_HURT, Z_DEAD };
static Key zombiePose(int st, float t, float seed) {
    Key k; k.rootY = 0; for (auto& r : k.rot) r = V(0, 0, 0); auto sm = [](float a, float b, float x) { return smooth(a, b, x); };
    k.rot[B_CHEST].x = -.28f; k.rot[B_HEAD].x = -.18f; k.rot[B_HEAD].z = .32f; k.rot[B_UARM_L].z = -.12f; k.rot[B_UARM_R].z = .14f; k.rot[B_FARM_L].x = .2f; k.rot[B_FARM_R].x = .3f;
    if (st == Z_IDLE) { float w = sinf(t * 1.3f + seed); k.rootY = -.025f; k.rot[B_CHEST].z = .07f * w; k.rot[B_PELVIS].z = -.03f * w; k.rot[B_HEAD].z = .32f + .12f * sinf(t * .9f + seed); k.rot[B_HEAD].y = .25f * sinf(t * .45f + seed * 2);
        k.rot[B_UARM_L].x = .22f + .06f * w; k.rot[B_UARM_R].x = .18f - .05f * w; k.rot[B_SHIN_R].x = -.12f; k.rot[B_THIGH_R].x = .08f; }
    if (st == Z_WALK) {   // a lurching shamble: arms out front, the right leg dragged
        float p = (t / 1.7f + seed) * 2 * PI, s = sinf(p);
        k.rot[B_THIGH_L].x = .34f * s; k.rot[B_THIGH_R].x = -.22f * s; k.rot[B_SHIN_L].x = -.75f * tmax(0.0f, sinf(p - .9f)) - .08f; k.rot[B_SHIN_R].x = -.22f * tmax(0.0f, -sinf(p - .9f)) - .05f;
        k.rot[B_FOOT_L].x = .15f * cosf(p); k.rot[B_FOOT_R].x = .25f;
        k.rot[B_PELVIS].z = .09f * s; k.rot[B_PELVIS].y = .12f * s; k.rot[B_CHEST].z = -.13f * s; k.rot[B_CHEST].x = -.32f; k.rot[B_HEAD].z = .3f - .16f * s; k.rot[B_HEAD].x = -.22f;
        k.rot[B_UARM_L].x = 1.5f + .12f * sinf(p + .5f); k.rot[B_UARM_R].x = 1.38f + .12f * sinf(p + 2); k.rot[B_FARM_L].x = .22f + .1f * s; k.rot[B_FARM_R].x = .38f;
        k.rootY = .03f * fabsf(s) - .045f;
    }
    if (st == Z_ATTACK) {   // lunge, grab, bite, let go
        float a = sm(0, .35f, t) * (1 - sm(.85f, 1.2f, t)), bite = sm(.4f, .6f, t) * (1 - sm(.85f, 1.1f, t));
        k.rot[B_CHEST].x = -.3f - .35f * a; k.rot[B_HEAD].x = -.2f - .45f * bite; k.rot[B_HEAD].z = .32f * (1 - bite);
        k.rot[B_UARM_L].x = 1.45f + .25f * a; k.rot[B_UARM_R].x = 1.4f + .25f * a; k.rot[B_UARM_L].z = -.12f + .3f * a; k.rot[B_UARM_R].z = .14f - .3f * a; k.rot[B_FARM_L].x = .2f + .6f * bite; k.rot[B_FARM_R].x = .3f + .6f * bite;
        k.rot[B_THIGH_L].x = .35f * a; k.rot[B_THIGH_R].x = -.2f * a; k.rot[B_SHIN_R].x = -.3f * a; k.rootY = -.06f * a;
    }
    if (st == Z_HURT) {   // knocked back by a shot
        float r = sinf(tmin(t / .55f, 1.0f) * PI);
        k.rot[B_CHEST].x = -.3f + .65f * r; k.rot[B_HEAD].x = -.2f + .55f * r; k.rot[B_UARM_L].x = .9f * (1 - r) + .2f; k.rot[B_UARM_R].x = .8f * (1 - r) + .3f; k.rot[B_UARM_L].z = -.12f - .4f * r; k.rot[B_UARM_R].z = .14f + .4f * r;
        k.rot[B_THIGH_R].x = .25f * r; k.rot[B_SHIN_L].x = -.2f * r; k.rootY = -.035f * r;
    }
    if (st == Z_DEAD) {   // knees go, then it topples backward and lies there
        float b = sm(0, .3f, t), f = clampf((t - .18f) / .62f, 0, 1); f *= f; float land = t > .8f ? .025f * sinf((t - .8f) * 18) * expf(-(t - .8f) * 7) : 0;
        k.rot[B_PELVIS].x = 1.5f * f; k.rootY = -.22f * b * (1 - f) - .86f * f + land;
        k.rot[B_THIGH_L].x = .55f * b * (1 - f) + .05f * f; k.rot[B_THIGH_R].x = .45f * b * (1 - f) - .1f * f; k.rot[B_SHIN_L].x = -.9f * b * (1 - f) - .1f * f; k.rot[B_SHIN_R].x = -.8f * b * (1 - f) - .25f * f;
        k.rot[B_CHEST].x = -.3f * (1 - f) + .05f * f; k.rot[B_HEAD].x = -.2f * (1 - f) + .1f * f; k.rot[B_HEAD].y = .7f * f; k.rot[B_HEAD].z = .32f * (1 - f);
        k.rot[B_UARM_L].x = .4f * (1 - f) - .2f * f; k.rot[B_UARM_R].x = .4f * (1 - f) + .3f * f; k.rot[B_UARM_L].z = -.12f - 1.1f * f; k.rot[B_UARM_R].z = .14f + .8f * f; k.rot[B_FARM_L].x = .2f + .3f * f; k.rot[B_FARM_R].x = .6f;
    }
    return k;
}

// ---- zombie kinds: each its own clothes, face, build and 256-colour atlas ----
enum { ZK_GUARD, ZK_CLERK, ZK_DRIFTER, ZK_JANITOR, ZK_COUNT, ZK_CRAWLER = ZK_COUNT, ZK_WORM, ZK_ALL };   // ZK_COUNT humanoid kinds, then the monsters
static const char* ZK_NAMES[ZK_ALL] = { "guard", "clerk", "drifter", "janitor", "crawler", "worm" };
static int zombieKind(const std::string& k, int idx) { for (int i = 0; i < ZK_ALL; i++) if (k == ZK_NAMES[i]) return i; return ((idx % ZK_COUNT) + ZK_COUNT) % ZK_COUNT; }   // "zombie" = the humanoid kinds take turns

// median cut down to a 256-colour CLUT (colours come out of rgb555, so never the transparent 0000)
static void medianCut(const std::vector<vec3>& img, std::vector<u8>& out, u16* pal) {
    std::vector<int> cnt(32768, 0); std::vector<u16> key(img.size());
    for (size_t i = 0; i < img.size(); i++) { int r = tclamp((int)(img[i].x * 255), 0, 255) >> 3, g = tclamp((int)(img[i].y * 255), 0, 255) >> 3, b = tclamp((int)(img[i].z * 255), 0, 255) >> 3; key[i] = (u16)(r | g << 5 | b << 10); cnt[key[i]]++; }
    std::vector<int> cols; for (int k = 0; k < 32768; k++) if (cnt[k]) cols.push_back(k);
    struct Bx { int a, b; }; std::vector<Bx> bx; bx.push_back({ 0, (int)cols.size() }); auto ch = [](int k, int c) { return (k >> (c * 5)) & 31; };
    while (bx.size() < 256) {
        int best = -1, bc = 0; float bs = 0;
        for (size_t i = 0; i < bx.size(); i++) { if (bx[i].b - bx[i].a < 2) continue; int mn[3] = { 31, 31, 31 }, mx[3] = { 0, 0, 0 }; long n = 0;
            for (int j = bx[i].a; j < bx[i].b; j++) { for (int c = 0; c < 3; c++) { int v = ch(cols[j], c); mn[c] = tmin(mn[c], v); mx[c] = tmax(mx[c], v); } n += cnt[cols[j]]; }
            for (int c = 0; c < 3; c++) { float s = (float)(mx[c] - mn[c]) * sqrtf((float)n); if (mx[c] > mn[c] && s > bs) { bs = s; best = (int)i; bc = c; } } }
        if (best < 0) break; Bx B = bx[best];
        std::sort(cols.begin() + B.a, cols.begin() + B.b, [&](int p, int q) { return ch(p, bc) < ch(q, bc); });
        long tot = 0; for (int j = B.a; j < B.b; j++) tot += cnt[cols[j]]; long acc = 0; int m = B.a + 1; for (int j = B.a; j < B.b - 1; j++) { acc += cnt[cols[j]]; if (acc * 2 >= tot) { m = j + 1; break; } }
        bx[best] = { B.a, m }; bx.push_back({ m, B.b });
    }
    std::vector<u8> map(32768, 0);
    for (int i = 0; i < 256; i++) pal[i] = 0x0421;
    for (size_t i = 0; i < bx.size(); i++) { double s[3] = { 0, 0, 0 }; long n = 0; for (int j = bx[i].a; j < bx[i].b; j++) { int c = cnt[cols[j]]; for (int q = 0; q < 3; q++) s[q] += ch(cols[j], q) * c; n += c; map[cols[j]] = (u8)i; }
        if (n) pal[i] = psx::rgb555((int)(s[0] / n * 8.25), (int)(s[1] / n * 8.25), (int)(s[2] / n * 8.25)); }
    out.resize(img.size()); for (size_t i = 0; i < img.size(); i++) out[i] = map[key[i]];
}

// the zombie atlas, 256x128: a cylinder-wrapped head (front at u=64) and a region per part
struct ARect { int x, y, w, h; };
static const ARect ZA_HEAD = { 0, 0, 128, 64 }, ZA_CHF = { 128, 0, 64, 64 }, ZA_CHB = { 192, 0, 64, 64 }, ZA_CHS = { 0, 64, 32, 64 }, ZA_SLV = { 32, 64, 32, 32 }, ZA_FARM = { 32, 96, 32, 32 },
    ZA_HAND = { 64, 64, 32, 32 }, ZA_PELV = { 64, 96, 32, 32 }, ZA_THIGH = { 96, 64, 32, 64 }, ZA_SHIN = { 128, 64, 32, 64 }, ZA_SHOE = { 160, 64, 32, 32 }, ZA_SKIN = { 160, 96, 32, 32 };
struct ZPaint {
    std::vector<vec3> c; u32 sd;
    explicit ZPaint(u32 seed) : c(256 * 128, V(.5f, .5f, .5f)), sd(seed) {}
    vec3& at(int x, int y) { return c[(size_t)tclamp(y, 0, 127) * 256 + tclamp(x, 0, 255)]; }
    float n(float x, float y, float s, u32 k, int o = 4) { return fbm(x * s, y * s, sd * 131 + k, o); }
    float h(int x, int y, u32 k) { return hashf(x, y, sd * 977 + k); }
    // cloth: big blotches, a weave, folds running across
    void cloth(ARect r, vec3 base, u32 k, float fold = 1, float dirt = 1) {
        for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < r.x + r.w; x++) { int ly = y - r.y;
            float a = n((float)x, (float)y, .09f, k), w = n((float)x, (float)y, .7f, k + 1, 2), f = sinf(ly * .5f + n((float)x, (float)y, .06f, k + 2) * 10) * .5f + .5f;
            vec3 col = base * (.8f + .38f * a + .14f * (w - .45f) - .16f * fold * f * f); float g = n((float)x, (float)y, .05f, k + 3); if (g > .55f) col = col * (1 - dirt * (g - .55f) * 1.4f);
            if (h(x, y, k + 4) > .97f) col = col * .82f; at(x, y) = col; }
    }
    void seams(ARect r, float k = .7f) { for (int x = r.x; x < r.x + r.w; x++) { at(x, r.y) = at(x, r.y) * k; at(x, r.y + r.h - 1) = at(x, r.y + r.h - 1) * k; } for (int y = r.y; y < r.y + r.h; y++) { at(r.x, y) = at(r.x, y) * k; at(r.x + r.w - 1, y) = at(r.x + r.w - 1, y) * k; } }
    // dead skin: mottled, bruised, veined
    void skin(ARect r, vec3 base, u32 k) {
        for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < r.x + r.w; x++) {
            float a = n((float)x, (float)y, .12f, k), b = n((float)x, (float)y, .45f, k + 1, 3); vec3 col = base * (.8f + .35f * a + .16f * (b - .45f));
            float br = n((float)x, (float)y, .08f, k + 2); if (br > .6f) col = mix(col, V(.30f, .22f, .30f), clampf((br - .6f) * 4, 0, .65f));
            float v = fabsf(n((float)x, (float)y, .17f, k + 3, 3) - .46f); if (v < .011f) col = mix(col, V(.26f, .28f, .40f), .55f);
            at(x, y) = col; }
    }
    // blood: soaked patches, darker where it's dried, runs dripping down from them
    void blood(ARect r, float amt, u32 k) {
        float th = 1.0f - amt * .5f;
        for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < r.x + r.w; x++) { float b = n((float)x, (float)y, .1f, k + 10) + .22f * n((float)x, (float)y, .5f, k + 11, 2);
            if (b > th) { float d = clampf((b - th) * 7, 0, 1); vec3 bc = mix(V(.50f, .06f, .05f), V(.20f, .02f, .02f), n((float)x, (float)y, .35f, k + 12, 2)); at(x, y) = mix(at(x, y), bc, d * .93f); } }
        int nd = (int)(amt * r.w * .4f); for (int i = 0; i < nd; i++) { int x = r.x + (int)(h(i, 1, k + 13) * r.w), y0 = r.y + (int)(h(i, 2, k + 13) * r.h * .7f), L = 3 + (int)(h(i, 3, k + 13) * r.h * .45f);
            for (int j = 0; j < L && y0 + j < r.y + r.h; j++) { float t = (float)j / L; at(x, y0 + j) = mix(at(x, y0 + j), V(.40f, .04f, .03f), .85f * (1 - t * .5f)); if (h(i, 4, k) > .55f && j < L * 2 / 3) at(x + 1, y0 + j) = mix(at(x + 1, y0 + j), V(.32f, .03f, .03f), .6f); }
            at(x, y0 + L) = mix(at(x, y0 + L), V(.30f, .02f, .02f), .9f); }
    }
    void ell(float cx, float cy, float rx, float ry, vec3 col, float a, float soft = .35f) {
        for (int y = (int)(cy - ry - 1); y <= (int)(cy + ry + 1); y++) for (int x = (int)(cx - rx - 1); x <= (int)(cx + rx + 1); x++) { float d = sqrtf(((x + .5f - cx) / rx) * ((x + .5f - cx) / rx) + ((y + .5f - cy) / ry) * ((y + .5f - cy) / ry));
            float w = 1 - smooth(1 - soft, 1, d); if (w > 0) at(x, y) = mix(at(x, y), col, w * a); }
    }
    void mul(float cx, float cy, float rx, float ry, float k) { for (int y = (int)(cy - ry - 1); y <= (int)(cy + ry + 1); y++) for (int x = (int)(cx - rx - 1); x <= (int)(cx + rx + 1); x++) { float d = sqrtf(((x + .5f - cx) / rx) * ((x + .5f - cx) / rx) + ((y + .5f - cy) / ry) * ((y + .5f - cy) / ry)); float w = 1 - smooth(.5f, 1, d); if (w > 0) at(x, y) = at(x, y) * (1 + (k - 1) * w); } }
    // an open wound: raw red flesh, a dark middle, a yellowed rim
    void wound(float cx, float cy, float rx, float ry, u32 k) {
        ell(cx, cy, rx + 1.2f, ry + 1.2f, V(.55f, .45f, .25f), .5f); ell(cx, cy, rx, ry, V(.62f, .10f, .08f), 1, .5f);
        for (int y = (int)(cy - ry); y <= (int)(cy + ry); y++) for (int x = (int)(cx - rx); x <= (int)(cx + rx); x++) if (h(x, y, k) > .6f) { float d = ((x - cx) / rx) * ((x - cx) / rx) + ((y - cy) / ry) * ((y - cy) / ry); if (d < .8f) at(x, y) = mix(V(.80f, .25f, .18f), V(.25f, .02f, .02f), h(x, y, k + 1)); }
        ell(cx, cy, rx * .4f, ry * .4f, V(.16f, .01f, .01f), .9f);
    }
    void rect(int x0, int y0, int w, int hh, vec3 col, float a = 1) { for (int y = y0; y < y0 + hh; y++) for (int x = x0; x < x0 + w; x++) at(x, y) = mix(at(x, y), col, a); }
};

#include "zphoto.h"
static std::vector<vec3> g_zSheet[ZK_COUNT];   // each zombie's finished sheet before the CLUT (the self test writes them out)

// ---- the part meshes ----
struct PartFace { int v[4]; vec3 n; u8 u[4], vv[4]; };
struct Part { vec3 vert[8], vnrm[8]; PartFace face[6]; };
struct HeadFace { int n, v[4]; vec3 nrm; u8 u[4], vv[4]; };
struct Character {
    Part part[B_COUNT]; psx::Tex atlas, blob, glow; Anims anims; bool zombie = false;
    struct MeshPart { std::vector<vec3> v, n; std::vector<HeadFace> f; };
    MeshPart mp[B_COUNT];   // a shaped mesh for the part; empty = the plain box
    static void rectUV(ARect r, u8* u, u8* v) { u8 a = (u8)(r.x + 1), b = (u8)(r.x + r.w - 2), c = (u8)(r.y + 1), d = (u8)(r.y + r.h - 2); u[0] = a; v[0] = c; u[1] = b; v[1] = c; u[2] = a; v[2] = d; u[3] = b; v[3] = d; }

    // ---- shaped parts, after the build of late-90s PS1 survival-horror people: each part a loft of rounded 8-sided
    // rings (tapering chest with pecs, shoulder blades and sloped shoulders; hips; limbs with knees, calves and
    // forearm swell; flat hands; shoes with a heel and a toe), the texture wrapped round it in sectors ----
    struct Ring { vec3 c; float w, df, db; };          // centre, half-width (along right), depth to the front and to the back (along fwd)
    struct Sector { float a0, a1, u0, u1; ARect r; }; // faces whose centre angle (degrees, 0 = front) lies in [a0, a1) take u0..u1 of r
    // ext0 / ext1: how far the part reaches on past its first / last ring into the next part (a rounded, slightly narrower
    // ring, then a cap), so bent joints overlap instead of opening a gap
    void loft(int b, const std::vector<Ring>& rg0, vec3 right, vec3 fwd, const std::vector<Sector>& sec, float e, int capFirst, int capLast, ARect capR, float ext0 = 0, float ext1 = 0) {
        std::vector<Ring> rg = rg0;
        auto extend = [&](const Ring& end, const Ring& in, float d) { vec3 ax = end.c - in.c; float l = len(ax); Ring r = end; if (l > 1e-5f) r.c = end.c + ax * (d / l); r.w *= .8f; r.df *= .8f; r.db *= .8f; return r; };
        if (ext0 > 0 && rg0.size() >= 2) { rg.insert(rg.begin(), extend(rg0[0], rg0[1], ext0)); capFirst = 1; }
        if (ext1 > 0 && rg0.size() >= 2) { rg.push_back(extend(rg0.back(), rg0[rg0.size() - 2], ext1)); capLast = 1; }
        MeshPart& m = mp[b]; m.v.clear(); m.n.clear(); m.f.clear(); const int NS = 8; int nr = (int)rg.size();
        for (auto& r : rg) for (int j = 0; j < NS; j++) { float th = -PI + j * 2 * PI / NS, s = sinf(th), c = cosf(th);
            float sx = (s < 0 ? -1.0f : 1.0f) * powf(fabsf(s), e), cz = (c < 0 ? -1.0f : 1.0f) * powf(fabsf(c), e);
            m.v.push_back(r.c + right * (sx * r.w) + fwd * (cz > 0 ? cz * r.df : cz * r.db)); }
        std::vector<float> vt(nr, 0); for (int i = 1; i < nr; i++) vt[i] = vt[i - 1] + len(rg[i].c - rg[i - 1].c); for (int i = 0; i < nr; i++) vt[i] /= tmax(1e-5f, vt[nr - 1]);
        auto UV = [&](const ARect& r, float fu, float fv, u8& u, u8& v) { u = (u8)tclamp((int)lroundf(r.x + 1 + fu * (r.w - 2)), r.x, r.x + r.w - 1); v = (u8)tclamp((int)lroundf(r.y + 1 + fv * (r.h - 2)), r.y, r.y + r.h - 1); };
        auto orient = [&](HeadFace& f, vec3 axisPt, bool cap) { vec3 a = m.v[f.v[0]], bb = m.v[f.v[1]], c = m.v[f.v[2]]; vec3 nn = norm(cross(bb - a, c - a)); vec3 mm = (a + bb + c) * (1.0f / 3);
            if (dot(nn, mm - axisPt) < 0) nn = nn * -1.0f; f.nrm = nn; if (!cap) for (int q = 0; q < f.n; q++) m.n[f.v[q]] += nn; };
        m.n.assign(m.v.size(), V(0, 0, 0));
        for (int i = 0; i + 1 < nr; i++) for (int j = 0; j < NS; j++) {
            float a0 = -180 + j * 45.0f, ac = a0 + 22.5f; const Sector* S_ = &sec[0]; for (auto& s : sec) if (ac >= s.a0 && ac < s.a1) S_ = &s;
            float f0 = S_->u0 + (S_->u1 - S_->u0) * (a0 - S_->a0) / (S_->a1 - S_->a0), f1 = S_->u0 + (S_->u1 - S_->u0) * (a0 + 45 - S_->a0) / (S_->a1 - S_->a0);
            HeadFace f; f.n = 4; int j1 = (j + 1) % NS; f.v[0] = i * NS + j; f.v[1] = i * NS + j1; f.v[2] = (i + 1) * NS + j; f.v[3] = (i + 1) * NS + j1;
            UV(S_->r, f0, vt[i], f.u[0], f.vv[0]); UV(S_->r, f1, vt[i], f.u[1], f.vv[1]); UV(S_->r, f0, vt[i + 1], f.u[2], f.vv[2]); UV(S_->r, f1, vt[i + 1], f.u[3], f.vv[3]);
            orient(f, (rg[i].c + rg[i + 1].c) * .5f, false); m.f.push_back(f); }
        auto cap = [&](int ri, int inner) { if (ri < 0) return; vec3 ctr = rg[ri].c; m.v.push_back(ctr + (rg[ri].c - rg[inner].c) * .08f); m.n.push_back(norm(rg[ri].c - rg[inner].c)); int ci = (int)m.v.size() - 1;
            for (int j = 0; j < NS; j++) { HeadFace f; f.n = 3; int j1 = (j + 1) % NS; f.v[0] = ci; f.v[1] = ri * NS + j; f.v[2] = ri * NS + j1; f.v[3] = ci;
                auto cu = [&](int vi, u8& u, u8& v) { vec3 d = m.v[vi] - ctr; float fu = .5f + .45f * dot(d, right) / tmax(1e-4f, rg[ri].w), fv = .5f + .45f * dot(d, fwd) / tmax(1e-4f, tmax(rg[ri].df, rg[ri].db)); UV(capR, fu, fv, u, v); };
                cu(ci, f.u[0], f.vv[0]); cu(ri * NS + j, f.u[1], f.vv[1]); cu(ri * NS + j1, f.u[2], f.vv[2]); f.u[3] = f.u[0]; f.vv[3] = f.vv[0]; orient(f, rg[inner].c, true); m.f.push_back(f); } };
        if (capFirst) cap(0, 1); if (capLast) cap(nr - 1, nr - 2);
        for (auto& n : m.n) n = len(n) > 1e-6f ? norm(n) : V(0, 1, 0);
    }
    // shoes and the like: a side-on projection (u along the length, v top to bottom) instead of the wrap
    void planarUV(int b, ARect r, vec3 along) {
        MeshPart& m = mp[b]; float a0 = 1e9f, a1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (auto& v : m.v) { float a = dot(v, along); a0 = tmin(a0, a); a1 = tmax(a1, a); y0 = tmin(y0, v.y); y1 = tmax(y1, v.y); }
        for (auto& f : m.f) for (int q = 0; q < 4; q++) { const vec3& v = m.v[f.v[q]]; float fu = (dot(v, along) - a0) / tmax(1e-5f, a1 - a0), fv = (y1 - v.y) / tmax(1e-5f, y1 - y0);
            f.u[q] = (u8)tclamp((int)lroundf(r.x + 1 + fu * (r.w - 2)), r.x, r.x + r.w - 1); f.vv[q] = (u8)tclamp((int)lroundf(r.y + 1 + fv * (r.h - 2)), r.y, r.y + r.h - 1); }
    }
    // the whole body. regions: chest front/side/back, pelvis, upper arm, forearm, hand, thigh, shin, shoe; head face/rest (player only); cw..pd: build
    struct BodyRegions { ARect chF, chS, chB, pelv, uarm, farm, hand, thigh, shin, shoe, face, hair, skin; };
    void shapeBody(const BodyRegions& R, bool head, float cw = 1, float cd = 1, float pw = 1, float pd = 1) {
        const vec3 X = V(1, 0, 0), FW = V(0, 0, -1), UP = V(0, 1, 0);
        auto limb = [](ARect r) { return std::vector<Sector>{ { -90, 90, 0, 1, r }, { 90, 180.1f, 1, .5f, r }, { -180.1f, -90, .5f, 0, r } }; };
        std::vector<Sector> chest = { { -45, 45, 0, 1, R.chF }, { 45, 135, 0, 1, R.chS }, { -135, -45, 1, 0, R.chS }, { 135, 180.1f, 0, .5f, R.chB }, { -180.1f, -135, .5f, 1, R.chB } };
        auto rg = [](float y, float w, float df, float db, float zo = 0) { return Ring{ V(0, y, zo), w, df, db }; };
        // chest: waist up to the sloped shoulders and the base of the neck; pecs in front, shoulder blades behind
        loft(B_CHEST, { rg(.46f, .095f * cw, .045f * cd, .055f * cd, .01f), rg(.43f, .205f * cw, .065f * cd, .085f * cd, .005f), rg(.37f, .20f * cw, .095f * cd, .115f * cd), rg(.30f, .172f * cw, .112f * cd, .108f * cd),
            rg(.20f, .158f * cw, .10f * cd, .10f * cd), rg(.10f, .148f * cw, .088f * cd, .095f * cd), rg(0, .145f * pw, .085f * pd, .095f * pd) }, X, FW, chest, .72f, 1, 1, R.chS, .02f, .045f);
        // hips and seat, down to the crotch
        loft(B_PELVIS, { rg(.10f, .145f * pw, .085f * pd, .095f * pd), rg(.03f, .155f * pw, .09f * pd, .11f * pd), rg(-.035f, .15f * pw, .085f * pd, .10f * pd), rg(-.07f, .11f * pw, .065f * pd, .075f * pd) }, X, FW, limb(R.pelv), .7f, 1, 1, R.pelv, .045f, 0);
        for (int s = 0; s < 2; s++) {
            int ua = s ? B_UARM_R : B_UARM_L, fa = s ? B_FARM_R : B_FARM_L, ha = s ? B_HAND_R : B_HAND_L, th = s ? B_THIGH_R : B_THIGH_L, sh = s ? B_SHIN_R : B_SHIN_L, ft = s ? B_FOOT_R : B_FOOT_L;
            loft(ua, { rg(.005f, .03f, .036f, .036f, .004f), rg(-.025f, .052f, .054f, .054f), rg(-.08f, .056f, .056f, .056f), rg(-.17f, .05f, .05f, .052f), rg(-.27f, .044f, .044f, .046f), rg(-.295f, .041f, .041f, .043f) }, X, FW, limb(R.uarm), .75f, 1, 1, R.uarm, .02f, .035f);
            loft(fa, { rg(.0f, .043f, .043f, .045f), rg(-.06f, .047f, .045f, .046f), rg(-.17f, .039f, .036f, .036f), rg(-.255f, .033f, .028f, .028f) }, X, FW, limb(R.farm), .75f, 1, 1, R.farm, .035f, .025f);
            loft(ha, { rg(.0f, .031f, .022f, .022f), rg(-.035f, .043f, .021f, .02f), rg(-.07f, .042f, .017f, .017f, -.003f), rg(-.095f, .034f, .012f, .012f, -.006f), rg(-.105f, .02f, .007f, .007f, -.006f) }, X, FW, limb(R.hand), .7f, 1, 1, R.hand, .02f, 0);
            loft(th, { rg(.0f, .08f, .085f, .088f), rg(-.07f, .078f, .082f, .085f), rg(-.20f, .07f, .072f, .075f), rg(-.33f, .061f, .064f, .066f), rg(-.40f, .058f, .07f, .06f), rg(-.435f, .056f, .062f, .058f) }, X, FW, limb(R.thigh), .72f, 1, 1, R.thigh, .05f, .04f);
            loft(sh, { rg(.0f, .057f, .063f, .06f), rg(-.10f, .059f, .058f, .074f, .004f), rg(-.20f, .053f, .053f, .063f, .002f), rg(-.33f, .043f, .046f, .047f), rg(-.42f, .038f, .042f, .042f) }, X, FW, limb(R.shin), .72f, 1, 1, R.shin, .04f, .035f);
            // the shoe: lofted heel to toe; its cross-section is wider than tall, the toe box drops away
            auto fr = [](float z, float w, float top, float bot) { return Ring{ V(0, (top + bot) * .5f, z), w, (top - bot) * .5f, (top - bot) * .5f }; };
            loft(ft, { fr(.052f, .036f, -.005f, -.075f), fr(.03f, .046f, .018f, -.075f), fr(-.03f, .05f, .01f, -.075f), fr(-.09f, .053f, -.012f, -.075f), fr(-.145f, .048f, -.035f, -.075f), fr(-.175f, .033f, -.05f, -.074f) }, X, UP, limb(R.shoe), .6f, 1, 1, R.shoe);
            planarUV(ft, R.shoe, V(0, 0, 1));
        }
        if (head) loft(B_HEAD, { rg(-.0f, .05f, .05f, .05f, .01f), rg(.035f, .062f, .075f, .07f), rg(.075f, .074f, .095f, .09f), rg(.125f, .08f, .10f, .10f), rg(.175f, .08f, .095f, .10f, .004f), rg(.22f, .068f, .075f, .085f, .006f), rg(.25f, .035f, .04f, .048f, .008f) },
            X, FW, { { -45, 45, 0, 1, R.face }, { 45, 180.1f, 0, 1, R.hair }, { -180.1f, -45, 0, 1, R.hair } }, .8f, 1, 1, R.hair, .03f, 0);
    }

    // a low-poly human head: 12 around, 8 rings from the neck up, a jaw, a nose ridge, a fuller back of the skull. UVs wrap the cylinder.
    void buildHead() {
        auto& hv = mp[B_HEAD].v; auto& hn = mp[B_HEAD].n; auto& hf = mp[B_HEAD].f;
        hv.clear(); hn.clear(); hf.clear(); const int SEG = 12;
        struct Ring { float y, rx, rz, zo; } RG[8] = { { -.045f, .047f, .049f, .016f }, { .035f, .068f, .082f, -.006f }, { .07f, .082f, .098f, -.004f }, { .115f, .091f, .104f, 0 },
            { .155f, .095f, .106f, .004f }, { .195f, .09f, .101f, .008f }, { .228f, .07f, .08f, .01f }, { .25f, .036f, .042f, .008f } };
        const float YT = .258f;
        for (int i = 0; i < 8; i++) for (int j = 0; j < SEG; j++) { float th = -PI + j * 2 * PI / SEG; float s = sinf(th), c = cosf(th);
            float rz = RG[i].rz * (c < 0 ? 1.0f : (i >= 3 && i <= 6 ? 1.1f : 1.0f)), rx = RG[i].rx * (i <= 2 ? .92f : 1.0f) * .9f;   // jaw narrower, the skull fuller at the back; narrow and deep overall
            vec3 p = V(s * rx, RG[i].y, -c * rz + RG[i].zo);
            if (j == SEG / 2) { if (i == 3) p.z -= .022f; if (i == 2) p.z -= .008f; if (i == 1) p.z -= .012f; }   // nose, upper lip, chin
            if ((j == SEG / 2 - 1 || j == SEG / 2 + 1) && i == 4) p.z += .006f;   // the eyes sit back
            hv.push_back(p); }
        hv.push_back(V(0, YT, .006f)); int pole = (int)hv.size() - 1; float ymax = YT;
        auto U = [&](int j) { float th = -PI + j * 2 * PI / SEG; return (u8)tclamp((int)(64 + th / PI * 63.5f), 0, 127); };
        auto Vv = [&](float y) { return (u8)tclamp((int)((1 - y / ymax) * 63), 0, 63); };
        for (int i = 0; i < 7; i++) for (int j = 0; j < SEG; j++) { HeadFace f; f.n = 4; int j1 = (j + 1) % SEG; f.v[0] = (i + 1) * SEG + j; f.v[1] = (i + 1) * SEG + j1; f.v[2] = i * SEG + j; f.v[3] = i * SEG + j1;
            f.u[0] = U(j); f.u[1] = U(j + 1); f.u[2] = U(j); f.u[3] = U(j + 1); f.vv[0] = f.vv[1] = Vv(RG[i + 1].y); f.vv[2] = f.vv[3] = Vv(RG[i].y); hf.push_back(f); }
        for (int j = 0; j < SEG; j++) { HeadFace f; f.n = 3; int j1 = (j + 1) % SEG; f.v[0] = pole; f.v[1] = 7 * SEG + j; f.v[2] = 7 * SEG + j1; f.v[3] = pole;
            f.u[0] = (u8)((U(j) + U(j + 1)) / 2); f.u[1] = U(j); f.u[2] = U(j + 1); f.u[3] = f.u[0]; f.vv[0] = 0; f.vv[1] = f.vv[2] = Vv(RG[7].y); f.vv[3] = 0; hf.push_back(f); }
        // the neck end: closed with a cone reaching down into the chest, so a bent neck never shows a hole
        hv.push_back(V(0, RG[0].y - .045f, RG[0].zo)); int bpole = (int)hv.size() - 1;
        for (int j = 0; j < SEG; j++) { HeadFace f; f.n = 3; int j1 = (j + 1) % SEG; f.v[0] = bpole; f.v[1] = j1; f.v[2] = j; f.v[3] = bpole;
            f.u[0] = (u8)((U(j) + U(j + 1)) / 2); f.u[1] = U(j + 1); f.u[2] = U(j); f.u[3] = f.u[0]; f.vv[0] = f.vv[1] = f.vv[2] = f.vv[3] = 63; hf.push_back(f); }
        vec3 ctr = V(0, .13f, 0); hn.assign(hv.size(), V(0, 0, 0));
        for (auto& f : hf) { vec3 a = hv[f.v[0]], b = hv[f.v[1]], c = hv[f.v[2]]; vec3 nn = norm(cross(b - a, c - a)); vec3 m = (a + b + c) * (1.0f / 3); if (dot(nn, m - ctr) < 0) nn = nn * -1.0f; f.nrm = nn; for (int q = 0; q < f.n; q++) hn[f.v[q]] += nn; }
        for (auto& v : hn) v = norm(v);
    }
    // a zombie of one kind: same skeleton (a little bulkier or thinner), the round head, a hand-painted 8-bit atlas at VRAM (tpx, tpy)
    void buildZombieKind(psx::TexMgr& tm, int kind, int tpx, int tpy) {
        zombie = true; build(tm, false); buildHead();
        float cw = 1, cd = 1, pw = 1, pd = 1;
        if (kind == ZK_GUARD) { cw = 1.1f; cd = 1.12f; pw = 1.05f; pd = 1.08f; } if (kind == ZK_DRIFTER) { cw = .92f; cd = .88f; pw = .94f; pd = .92f; } if (kind == ZK_JANITOR) { cw = 1.05f; cd = 1.18f; pw = 1.04f; pd = 1.14f; }
        shapeBody({ ZA_CHF, ZA_CHS, ZA_CHB, ZA_PELV, ZA_SLV, ZA_FARM, ZA_HAND, ZA_THIGH, ZA_SHIN, ZA_SHOE, ZA_HEAD, ZA_HEAD, ZA_SKIN }, false, cw, cd, pw, pd);
        for (int i = 0; i < 8; i++) { part[B_CHEST].vert[i].x *= cw; part[B_CHEST].vert[i].z *= cd; part[B_PELVIS].vert[i].x *= pw; part[B_PELVIS].vert[i].z *= pd; }
        for (int b = 0; b < B_COUNT; b++) for (int f = 0; f < 6; f++) { ARect r = ZA_SKIN;
            switch (b) { case B_PELVIS: r = ZA_PELV; break; case B_CHEST: r = f == 0 ? ZA_CHF : f == 1 ? ZA_CHB : ZA_CHS; break; case B_UARM_L: case B_UARM_R: r = ZA_SLV; break; case B_FARM_L: case B_FARM_R: r = ZA_FARM; break;
                case B_HAND_L: case B_HAND_R: r = ZA_HAND; break; case B_THIGH_L: case B_THIGH_R: r = ZA_THIGH; break; case B_SHIN_L: case B_SHIN_R: r = ZA_SHIN; break; case B_FOOT_L: case B_FOOT_R: r = ZA_SHOE; break; }
            rectUV(r, part[b].face[f].u, part[b].face[f].vv); }
        ZPhoto P((u32)(kind * 7 + 3)); P.zombie(kind); std::vector<vec3> img = P.finish(); if (kind >= 0 && kind < ZK_COUNT) g_zSheet[kind] = img;
        std::vector<u8> idx; u16 pal[256]; medianCut(img, idx, pal); atlas = tm.upload8(tpx, tpy, 256, 128, idx.data(), pal);
    }
    static void paintZombie(ZPaint& P, int kind) {
        vec3 skinC, shirt, pants, shoe, hair; bool bald = false;
        switch (kind) {
        case ZK_GUARD:   skinC = V(.60f, .63f, .54f); shirt = V(.52f, .58f, .70f); pants = V(.21f, .23f, .29f); shoe = V(.07f, .07f, .08f); hair = V(.62f, .55f, .36f); break;
        case ZK_CLERK:   skinC = V(.64f, .65f, .68f); shirt = V(.80f, .77f, .70f); pants = V(.42f, .30f, .22f); shoe = V(.16f, .10f, .07f); hair = V(.20f, .14f, .10f); break;
        case ZK_DRIFTER: skinC = V(.66f, .62f, .50f); shirt = V(.28f, .33f, .17f); pants = V(.20f, .14f, .12f); shoe = V(.10f, .08f, .07f); hair = skinC; bald = true; break;
        default:         skinC = V(.56f, .58f, .52f); shirt = V(.30f, .40f, .42f); pants = V(.30f, .40f, .42f); shoe = V(.09f, .11f, .09f); hair = V(.52f, .52f, .50f); break;
        }
        // ---- head ----
        P.skin(ZA_HEAD, skinC, 40);
        for (int y = 50; y < 64; y++) for (int x = 0; x < 128; x++) P.at(x, y) = P.at(x, y) * (y < 57 ? .84f : .9f);   // under the jaw, the neck
        for (int s = -1; s <= 1; s += 2) {
            float ex = 64 + s * 9.0f, ey = 27;
            P.mul(64 + s * 13.0f, 39, 6, 5, .8f);                                    // hollow cheeks
            P.ell(64 + s * 31.75f, 30, 3.2f, 6, skinC * .72f, .9f); P.ell(64 + s * 31.75f, 30, 1.4f, 3, V(.22f, .14f, .14f), .8f);   // ears
            P.ell(ex, ey, 6, 4, V(.20f, .12f, .16f), .85f);                          // sunken, bruised sockets
            bool gone = (kind == ZK_CLERK && s < 0);
            if (gone) { P.wound(ex, ey, 3.2f, 2.2f, 50); }
            else { P.ell(ex, ey, 3.2f, 1.6f, V(.84f, .80f, .64f), 1, .25f); P.at((int)ex, (int)ey) = V(.62f, .66f, .66f); P.at((int)ex + s, (int)ey) = V(.50f, .54f, .55f);   // cloudy eye
                P.at((int)ex - 2 * s, (int)ey) = V(.70f, .25f, .22f); }
            P.ell(64 + s * 3.0f, 37, 1.2f, .8f, V(.10f, .04f, .04f), .9f);           // nostrils
        }
        for (int y = 22; y <= 23; y++) for (int x = 52; x <= 76; x++) P.at(x, y) = P.at(x, y) * .72f;   // brow shadow
        for (int y = 27; y <= 36; y++) { P.at(63, y) = P.at(63, y) * 1.12f; P.at(64, y) = P.at(64, y) * 1.08f; P.at(61, y) = P.at(61, y) * .84f; P.at(66, y) = P.at(66, y) * .84f; }   // nose ridge
        float mw = kind == ZK_DRIFTER ? 9.0f : 7.0f;
        P.ell(64, 46, mw + 1.5f, 3.6f, V(.40f, .10f, .10f), .8f); P.ell(64, 46, mw, 2.6f, V(.10f, .02f, .02f), 1, .3f);   // lips, the open mouth
        for (int x = (int)(64 - mw + 2); x <= (int)(64 + mw - 2); x++) { if ((x + (int)P.h(x, 0, 60) * 2) % 2 == 0 || P.h(x, 1, 61) > .4f) P.at(x, 44) = V(.78f, .72f, .52f); if (P.h(x, 2, 62) > .55f) P.at(x, 48) = V(.70f, .64f, .46f); }   // teeth
        for (int i = 0; i < 9; i++) { int x = 58 + (int)(P.h(i, 3, 63) * 13), L = 4 + (int)(P.h(i, 4, 63) * 15); for (int j = 0; j < L && 48 + j < 64; j++) P.at(x, 48 + j) = mix(P.at(x, 48 + j), V(.42f, .04f, .03f), .85f - j * .02f); }   // blood down the chin
        // hair (or a bald, blotched scalp)
        for (int y = 0; y < 50; y++) for (int x = 0; x < 128; x++) {
            float du = fabsf(x - 64.0f); float hl = du < 14 ? 11 : du < 30 ? 11 + (du - 14) * .8f : du < 44 ? 23.8f : 23.8f + (du - 44) * .9f; hl += P.n((float)x, 0, .3f, 70) * 4 - 2;
            if (kind == ZK_CLERK) hl += du < 20 ? 3 + 4 * P.h(x / 3, 0, 71) : 2;   // a messy fringe
            if (kind == ZK_JANITOR && du < 18) hl = -1;                             // receding
            if (bald) { if (y < hl) { float s = P.n((float)x, (float)y, .2f, 72); if (s > .6f) P.at(x, y) = mix(P.at(x, y), V(.45f, .35f, .28f), .5f); } continue; }
            if (y < hl) { float st = P.n(x * 1.6f, y * .25f, .5f, 73, 3), k = .55f + .7f * st; P.at(x, y) = mix(P.at(x, y), hair * k, clampf((hl - y) * .7f, 0, 1)); }
        }
        if (kind == ZK_GUARD) { P.wound(70, 15, 5, 4, 80); P.wound(82, 37, 2.5f, 2, 81); }
        if (kind == ZK_CLERK) { P.wound(80, 41, 4, 1.6f, 82); }
        if (kind == ZK_DRIFTER) { P.wound(56, 12, 4, 3, 83); P.wound(90, 24, 3, 5, 84); P.ell(44, 38, 4, 3, V(.45f, .40f, .30f), .7f); }
        if (kind == ZK_JANITOR) { P.wound(40, 58, 6, 4, 85); P.wound(96, 26, 2, 4, 86); }
        // ---- hands and bare forearms ----
        P.skin(ZA_HAND, skinC * .95f, 41); P.skin(ZA_SKIN, skinC, 42);
        for (int y = 64; y < 96; y++) for (int x = 64; x < 96; x++) { int lx = x - 64, ly = y - 64;
            if (ly > 12 && (lx == 8 || lx == 15 || lx == 22)) P.at(x, y) = P.at(x, y) * .55f;   // between the fingers
            if (ly == 12 || ly == 13) P.at(x, y) = P.at(x, y) * 1.1f;                         // knuckles
            if (ly > 26) P.at(x, y) = mix(P.at(x, y), V(.30f, .10f, .09f), .55f);             // filthy nails
        }
        P.blood(ZA_HAND, .7f, 43);
        // ---- clothes ----
        ARect body[3] = { ZA_CHF, ZA_CHB, ZA_CHS };
        for (int i = 0; i < 3; i++) P.cloth(body[i], shirt, 100 + i, 1, kind == ZK_JANITOR ? 1.5f : 1);
        P.cloth(ZA_SLV, shirt, 110); P.cloth(ZA_PELV, pants, 111); P.cloth(ZA_THIGH, pants, 112); P.cloth(ZA_SHIN, pants, 113, 1.3f); P.cloth(ZA_SHOE, shoe, 114, .3f);
        P.skin(ZA_FARM, skinC, 44);
        const ARect& F = ZA_CHF; int cx = F.x + 32;
        // collar: a V of skin at the throat, collar flaps either side
        for (int y = 0; y < 14; y++) for (int x = F.x; x < F.x + 64; x++) { float d = fabsf(x + .5f - cx); if (d < 6 - y * .45f) P.at(x, y) = skinC * (.75f + .3f * P.n((float)x, (float)y, .3f, 45)); else if (d < 12 - y * .3f && y < 10 && kind != ZK_DRIFTER) P.at(x, y) = P.at(x, y) * (d < 9 - y * .3f ? 1.1f : .72f); }
        if (kind == ZK_GUARD) {
            for (int y = 10; y < 64; y++) P.at(cx, y) = P.at(cx, y) * .72f; for (int y = 14; y < 64; y += 9) P.ell((float)cx + .5f, (float)y, 1, 1, V(.82f, .82f, .86f), 1, .2f);   // placket, buttons
            for (int s = -1; s <= 1; s += 2) { int px = cx + s * 15 - 6; P.rect(px, 17, 13, 1, shirt * .6f); P.rect(px, 17, 1, 11, shirt * .7f); P.rect(px + 12, 17, 1, 11, shirt * .7f); P.rect(px, 28, 13, 1, shirt * .7f); P.rect(px, 18, 13, 4, shirt * 1.05f, .6f); }   // pockets
            P.ell((float)cx + 16, 13, 3, 3.4f, V(.80f, .66f, .25f), 1, .2f); P.ell((float)cx + 16, 13, 1.4f, 1.6f, V(.45f, .30f, .10f), 1, .2f);   // a brass badge
            P.rect(cx - 21, 13, 9, 2, V(.75f, .75f, .72f));                                   // name bar
            for (int y = 64; y < 96; y++) for (int x = 32; x < 64; x++) { int ly = y - 64; if (ly >= 19) P.at(x, y) = skinC * (.8f + .35f * P.n((float)x, (float)y, .12f, 46)); else if (ly >= 17) P.at(x, y) = P.at(x, y) * .7f; }   // short sleeves
            P.blood(ZA_CHF, .75f, 120); P.blood(ZA_CHB, .3f, 121); P.blood(ZA_CHS, .4f, 122); P.blood(ZA_SLV, .3f, 123); P.blood(ZA_FARM, .6f, 124);
            P.blood(ZA_THIGH, .25f, 125); P.blood(ZA_SHIN, .15f, 126);
        }
        if (kind == ZK_CLERK) {
            for (int y = 6; y < 62; y++) { float w = 2.2f + (y - 6) * .05f; for (int x = (int)(cx - w); x <= (int)(cx + w); x++) { bool st = ((x + y) / 3) % 3 == 0; P.at(x, y) = (st ? V(.55f, .42f, .20f) : V(.42f, .09f, .11f)) * (.85f + .3f * P.n((float)x, (float)y, .3f, 47)); } }   // a striped tie
            P.ell((float)cx, 7, 3, 2, V(.36f, .07f, .09f), 1, .2f);
            P.rect(cx + 10, 17, 11, 12, P.at(cx + 10, 20) * .9f, .5f); P.rect(cx + 10, 17, 11, 1, shirt * .65f); P.rect(cx + 13, 12, 1, 7, V(.15f, .2f, .5f)); P.rect(cx + 16, 12, 1, 7, V(.08f, .08f, .08f));   // pocket, pens
            for (int y = 96; y < 128; y++) for (int x = 32; x < 64; x++) { int ly = y - 96; if (ly < 7) P.at(x, y) = shirt * (.75f + .3f * P.n((float)x, (float)y, .4f, 48) - (ly % 3 == 0 ? .15f : 0)); }   // rolled cuffs
            P.wound((float)cx - 12, 34, 7, 5, 127);
            P.blood(ZA_CHF, .85f, 130); P.blood(ZA_CHB, .25f, 131); P.blood(ZA_CHS, .45f, 132); P.blood(ZA_SLV, .45f, 133); P.blood(ZA_FARM, .5f, 134); P.blood(ZA_THIGH, .3f, 135); P.blood(ZA_PELV, .3f, 136);
        }
        if (kind == ZK_DRIFTER) {
            // an open, mottled army-surplus jacket over a rotted shirt; the ribs show through
            for (int i = 0; i < 6; i++) { ARect R = i == 0 ? ZA_CHF : i == 1 ? ZA_CHB : i == 2 ? ZA_CHS : i == 3 ? ZA_SLV : i == 4 ? ZA_FARM : ZA_PELV; if (i == 5) continue;
                for (int y = R.y; y < R.y + R.h; y++) for (int x = R.x; x < R.x + R.w; x++) { float m = P.n((float)x, (float)y, .14f, 140 + i); if (m > .52f) P.at(x, y) = P.at(x, y) * V(.75f, 1.15f, .65f); if (m < .36f) P.at(x, y) = P.at(x, y) * V(1.2f, 1.05f, .8f); } }
            for (int y = 0; y < 64; y++) for (int x = F.x + 15; x < F.x + 49; x++) { float d = fabsf(x + .5f - cx); float edge = 16 - (y < 20 ? (20 - y) * .2f : 0) + P.n(0, (float)y, .3f, 141) * 3; if (d < edge) { vec3 c = V(.30f, .20f, .16f) * (.7f + .5f * P.n((float)x, (float)y, .2f, 142)); P.at(x, y) = c; } else if (d < edge + 1.5f) P.at(x, y) = P.at(x, y) * .55f; }
            for (int r = 0; r < 5; r++) { int y = 20 + r * 5; for (int x = cx - 10; x <= cx + 10; x++) { float d = fabsf(x - (float)cx); if (d < 1.5f) continue; int yy = y + (int)(d * d * .03f); P.at(x, yy) = V(.80f, .74f, .62f) * (.85f + .2f * P.h(x, yy, 143)); P.at(x, yy + 1) = V(.35f, .08f, .07f); } }   // ribs
            for (int y = 18; y < 46; y++) P.at(cx, y) = V(.72f, .66f, .54f);   // breastbone
            for (int y = 96; y < 128; y++) for (int x = 32; x < 64; x++) if (y - 96 > 25) P.at(x, y) = skinC * (.8f + .3f * P.n((float)x, (float)y, .2f, 49));   // wrists out of the cuffs
            for (int x = 128; x < 160; x++) { int rag = 122 + (int)(P.h(x, 0, 144) * 6); for (int y = rag; y < 128; y++) P.at(x, y) = y > rag + 2 ? skinC * .6f : V(.08f, .06f, .05f); }   // torn trouser hems
            P.blood(ZA_CHF, .6f, 150); P.blood(ZA_CHB, .2f, 151); P.blood(ZA_FARM, .4f, 152); P.blood(ZA_THIGH, .2f, 153);
        }
        if (kind == ZK_JANITOR) {
            for (int y = 8; y < 64; y++) { P.at(cx, y) = V(.55f, .58f, .58f) * (y % 3 ? 1.0f : .7f); P.at(cx + 1, y) = P.at(cx + 1, y) * .7f; }   // zip
            P.rect(cx - 22, 14, 14, 7, V(.82f, .80f, .74f)); for (int x = cx - 20; x < cx - 10; x++) if (P.h(x, 0, 160) > .35f) P.at(x, 17 + (int)(P.h(x, 1, 160) * 2)) = V(.15f, .15f, .3f);   // a name patch, scrawled on
            P.rect(cx + 8, 18, 12, 10, shirt * .85f); P.rect(cx + 8, 18, 12, 1, shirt * .6f);   // pocket
            for (int y = 96; y < 128; y++) for (int x = 32; x < 64; x++) { int ly = y - 96; if (ly < 6) P.at(x, y) = shirt * (.8f + .3f * P.n((float)x, (float)y, .4f, 50) - (ly % 2 ? .15f : 0)); }   // rolled sleeves
            for (int y = 96; y < 128; y++) for (int x = 64; x < 96; x++) { P.at(x, y) = P.at(x, y) * (.95f + .1f * P.h(x, y, 161)); }   // the coverall carries on through the hips: no belt
            P.blood(ZA_CHF, .5f, 170); P.blood(ZA_CHS, .3f, 171); P.blood(ZA_SLV, .35f, 172); P.blood(ZA_FARM, .45f, 173); P.blood(ZA_SHIN, .3f, 174);
            for (int y = 64; y < 128; y++) for (int x = 128; x < 160; x++) if (y > 108) P.at(x, y) = V(.10f, .12f, .10f) * (.8f + .4f * P.n((float)x, (float)y, .3f, 175));   // rubber boots up the shins
        }
        if (kind != ZK_JANITOR) { for (int y = 96; y < 103; y++) for (int x = 64; x < 96; x++) P.at(x, y) = V(.09f, .07f, .06f) * (.8f + .4f * P.n((float)x, (float)y, .5f, 51)); P.rect(78, 97, 4, 5, V(.62f, .60f, .55f)); P.rect(79, 98, 2, 3, V(.15f, .14f, .12f)); }   // belt, buckle
        for (int y = 64; y < 96; y++) for (int x = 160; x < 192; x++) { int ly = y - 64; if (ly > 26) P.at(x, y) = P.at(x, y) * .55f; if (kind == ZK_GUARD && ly < 10 && (x % 4 == 0)) P.at(x, y) = V(.2f, .2f, .2f); }   // soles, laces
        for (int y = 64; y < 128; y++) for (int x = 128; x < 160; x++) if (y - 64 < 6) P.at(x, y) = P.at(x, y) * (y % 2 ? .82f : 1.0f);   // knee creases
        ARect all[] = { ZA_CHF, ZA_CHB, ZA_CHS, ZA_SLV, ZA_FARM, ZA_HAND, ZA_PELV, ZA_THIGH, ZA_SHIN, ZA_SHOE }; for (auto& r : all) P.seams(r, .8f);
    }
    static void regionUV(int region, u8* u, u8* v) { int rx = (region % 4) * 32, ry = (region / 4) * 32; u8 a = (u8)(rx + 1), b = (u8)(rx + 30), c = (u8)(ry + 1), d = (u8)(ry + 30); u[0] = a; v[0] = c; u[1] = b; v[1] = c; u[2] = a; v[2] = d; u[3] = b; v[3] = d; }
    // zombie: the same skeleton and meshes, its own atlas (page x640 y256): grey-green skin, a torn bloody shirt, stained trousers
    void buildZombie(psx::TexMgr& tm) {
        zombie = true; build(tm, false);
        static const int PAL[16][3] = { {0,0,0}, {150,160,128}, {116,126,98}, {78,86,64}, {168,160,138}, {126,118,98}, {86,80,68}, {136,22,16}, {74,10,10}, {84,76,60}, {56,50,40}, {34,28,24}, {38,34,28}, {26,18,18}, {206,200,168}, {16,6,6} };
        u16 pal[16]; for (int i = 0; i < 16; i++) pal[i] = psx::rgb555(PAL[i][0], PAL[i][1], PAL[i][2]);
        std::vector<u8> img(128 * 128, 1);
        for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
            int reg = (y / 32) * 4 + x / 32, lx = x % 32, ly = y % 32; float n = fbm(x * .3f, y * .3f, 7, 5); float h = hashf(x, y, 21); float bl = fbm(x * .12f + 3, y * .12f, 3, 8); int c = 1;
            switch (reg) {
            case R_SKIN: c = n > .66f ? 3 : n > .5f ? 2 : 1; if (bl > .7f) c = 8; break;
            case R_FACE: c = n > .6f ? 2 : 1;
                if (ly < 4) c = h > .5f ? 12 : 3;
                else if (ly >= 9 && ly <= 14 && ((lx >= 6 && lx <= 12) || (lx >= 19 && lx <= 25))) c = (ly >= 11 && ly <= 12 && (lx == 9 || lx == 22)) ? 14 : 13;   // sunken eyes, a pinprick of white
                else if (lx >= 15 && lx <= 16 && ly >= 14 && ly <= 18) c = 3;
                else if (ly >= 20 && ly <= 25 && lx >= 10 && lx <= 21) c = (ly == 20 && (lx & 1)) ? 14 : 15;   // a slack open mouth
                else if (ly > 25 && lx >= 11 && lx <= 20 && h > .35f) c = (h > .7f ? 7 : 8);                      // blood down the chin
                else if (lx < 3 || lx > 28) c = 3; break;
            case R_HAIR: c = h > .55f ? 12 : (n > .55f ? 3 : 2); if (ly > 24 && (lx < 6 || lx > 25)) c = 2; break;
            case R_JACKET: c = n > .62f ? 6 : n > .45f ? 5 : 4; if (bl > .62f) c = bl > .72f ? 8 : 7;   // the shirt, soaked in places
                if (h > .93f) c = 2; if ((lx + ly * 3) % 23 == 0 && ly > 18) c = 1; if (lx == 16 && ly > 4 && ly < 22) c = 6; break;   // tears showing skin, button line
            case R_PANTS: c = n > .6f ? 10 : 9; if (bl > .7f) c = 8; if (lx < 2 || lx > 29) c = 10; break;
            case R_BOOTS: c = n > .5f ? 11 : 12; if (ly > 27) c = 11; break;
            case R_BELT: c = n > .55f ? 5 : 4; if (ly < 7) c = 11; if (bl > .66f) c = 7; break;
            case R_METAL: c = 2; break;
            }
            img[y * 128 + x] = (u8)c;
        }
        atlas = tm.upload4(640, 256, 0, 0, 128, 128, img.data(), pal);
    }
    void build(psx::TexMgr& tm, bool full = true) {
        anims.build();
        for (int b = 0; b < B_COUNT; b++) {
            const BoneDef& d = BONES[b]; Part& p = part[b]; vec3 mn = d.mn, mx = d.mx; float cx = (mn.x + mx.x) * .5f, cz = (mn.z + mx.z) * .5f;
            for (int i = 0; i < 8; i++) { float x = i & 1 ? mx.x : mn.x, y = i & 2 ? mx.y : mn.y, z = i & 4 ? mx.z : mn.z; bool far_ = d.mn.y < 0 ? !(i & 2) : (i & 2); float tp = far_ ? d.taper : 1.0f; p.vert[i] = V(cx + (x - cx) * tp, y, cz + (z - cz) * tp); }
            vec3 c = (mn + mx) * .5f, hs = (mx - mn) * .5f; for (int i = 0; i < 8; i++) { vec3 q = p.vert[i] - c; p.vnrm[i] = norm(V(q.x / hs.x, q.y / hs.y * .6f, q.z / hs.z)); }
            // faces in Z order: front(-z) back(+z) left(-x) right(+x) top(+y) bottom(-y); index bits: x=1 y=2 z=4
            int F[6][4] = { {2, 3, 0, 1}, {7, 6, 5, 4}, {6, 2, 4, 0}, {3, 7, 1, 5}, {6, 7, 2, 3}, {0, 1, 4, 5} }; vec3 N[6] = { V(0,0,-1), V(0,0,1), V(-1,0,0), V(1,0,0), V(0,1,0), V(0,-1,0) };
            for (int f = 0; f < 6; f++) { for (int k = 0; k < 4; k++) p.face[f].v[k] = F[f][k]; p.face[f].n = N[f]; int reg = d.region;
                if (b == B_HEAD) reg = f == 0 ? R_FACE : (f == 5 ? R_SKIN : R_HAIR); if (b == B_PELVIS && f == 4) reg = R_JACKET; if ((b == B_FOOT_L || b == B_FOOT_R) && f == 5) reg = R_BOOTS;
                regionUV(reg, p.face[f].u, p.face[f].vv); }
        }
        { auto RR = [](int reg) { return ARect{ (reg % 4) * 32, (reg / 4) * 32, 32, 32 }; };
          for (auto& m : mp) { m.v.clear(); m.n.clear(); m.f.clear(); }
          shapeBody({ RR(R_JACKET), RR(R_JACKET), RR(R_JACKET), RR(R_BELT), RR(R_JACKET), RR(R_JACKET), RR(R_SKIN), RR(R_PANTS), RR(R_PANTS), RR(R_BOOTS), RR(R_FACE), RR(R_HAIR), RR(R_SKIN) }, true); }
        if (!full) return;
        // texture atlas: 128x128, 4-bit, 16 regions of 32x32
        static const int PAL[16][3] = { {0,0,0}, {226,178,146}, {192,140,106}, {140,96,72}, {96,100,74}, {72,76,56}, {48,52,40}, {56,62,92}, {42,46,70}, {28,30,48}, {46,36,30}, {24,20,18}, {84,56,36}, {52,34,24}, {18,14,14}, {206,202,192} };
        u16 pal[16]; for (int i = 0; i < 16; i++) pal[i] = psx::rgb555(PAL[i][0], PAL[i][1], PAL[i][2]);
        std::vector<u8> img(128 * 128, 1);
        for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
            int reg = (y / 32) * 4 + x / 32, lx = x % 32, ly = y % 32; float n = fbm(x * .3f, y * .3f, 7, 3); float h = hashf(x, y, 9); int c = 1;
            switch (reg) {
            case R_SKIN: c = n > .62f ? 2 : 1; break;
            case R_FACE: c = 1; if (ly < 5) c = h > .3f ? 12 : 13; else if (ly == 10 && ((lx >= 7 && lx <= 12) || (lx >= 19 && lx <= 24))) c = 13; else if (ly >= 12 && ly <= 13 && ((lx >= 8 && lx <= 11) || (lx >= 20 && lx <= 23))) c = (lx == 10 || lx == 21) ? 14 : 15;
                else if (lx >= 15 && lx <= 16 && ly >= 14 && ly <= 18) c = 2; else if (ly == 22 && lx >= 12 && lx <= 19) c = 3; else if (lx < 3 || lx > 28) c = 2; break;
            case R_HAIR: c = (h + n * .6f) > .75f ? 13 : 12; if (ly > 24 && (lx < 6 || lx > 25)) c = 1; break;
            case R_JACKET: c = n > .58f ? 5 : 4; if (lx < 2 || lx > 29) c = 6; if (ly > 26) c = 5; if (lx == 16 && ly > 4) c = 6; break;
            case R_PANTS: c = n > .6f ? 8 : 7; if (lx < 2 || lx > 29) c = 9; break;
            case R_BOOTS: c = n > .55f ? 11 : 10; if (ly > 27) c = 11; break;
            case R_BELT: c = n > .6f ? 8 : 7; if (ly < 9) c = 11; if (ly < 9 && lx >= 14 && lx <= 18) c = 15; if (ly < 2) c = 5; break;
            case R_METAL: c = (h > .8f) ? 9 : 11; if (lx < 2 || ly < 2) c = 15 - 6; break;
            }
            img[y * 128 + x] = (u8)c;
        }
        atlas = tm.upload4(640, 0, 0, 0, 128, 128, img.data(), pal);
        // shadow blob (semi-transparent texels: STP bit set) and an additive glow, 32x32 each, in the same page
        u8 bi[32 * 32], gi[32 * 32]; u16 bp[16], gp[16];
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { float d = sqrtf((x - 15.5f) * (x - 15.5f) + (y - 15.5f) * (y - 15.5f)) / 15.5f; bi[y * 32 + x] = (u8)tclamp((int)((1 - d) * 22), 0, 15); gi[y * 32 + x] = (u8)tclamp((int)(powf(tmax(0.0f, 1 - d), 1.6f) * 16), 0, 15); }
        for (int i = 0; i < 16; i++) { int v = tmin(31, i); bp[i] = i ? (u16)(0x8000 | v | v << 5 | v << 10) : 0; int r = tmin(31, i * 2 + 1), g = tmin(31, i * 2 - 1 + (i > 0)), b = tmin(31, i); gp[i] = i ? (u16)(0x8000 | r | tmax(0, g) << 5 | b << 10) : 0; }
        blob = tm.upload4(640, 0, 128, 0, 32, 32, bi, bp); glow = tm.upload4(640, 0, 160, 0, 32, 32, gi, gp);
        buildGun(tm);
    }

    // ---- the handgun: goochie's PSX Colt 1911 (models\psx_old_colt_1911.glb, read at run time). Its texture is box-
    // filtered down to 64x64, pulled toward the game's grimy palette and cut to 16 colours (a 4-bit CLUT, like the
    // character's own atlas) in the free corner of the character's texture page. The mesh is turned so the barrel
    // points down -z with the grip under the origin (the palm), and scaled to a real 1911's 22 cm.
    static constexpr const char* GUN_GLB = "psx_old_colt_1911.glb";
    static constexpr float GUN_LIFT = .05f, GUN_FWD = .022f;
    psx::Tex gunTex; bool gunGlb = false; vec3 gunMuzzle = { 0, .015f, -.21f }; int gunColors = 0;
    static void quantize16(const std::vector<vec3>& img, std::vector<u8>& idx, u16* pal, int& used) {
        struct Bx { std::vector<int> px; }; std::vector<Bx> bx(1); for (int i = 0; i < (int)img.size(); i++) bx[0].px.push_back(i);
        auto ch = [&](int i, int c) { return c == 0 ? img[i].x : c == 1 ? img[i].y : img[i].z; };
        while (bx.size() < 15) { int bi = -1, bc = 0; float br = 0;   /* split the box with the widest channel spread at its median */
            for (int b = 0; b < (int)bx.size(); b++) { if (bx[b].px.size() < 2) continue; for (int c = 0; c < 3; c++) { float lo = 1e9f, hi = -1e9f; for (int i : bx[b].px) { lo = tmin(lo, ch(i, c)); hi = tmax(hi, ch(i, c)); }
                float r = (hi - lo) * sqrtf((float)bx[b].px.size()); if (r > br) { br = r; bi = b; bc = c; } } }
            if (bi < 0 || br < 1e-4f) break; auto& v = bx[bi].px; std::sort(v.begin(), v.end(), [&](int a, int b) { return ch(a, bc) < ch(b, bc); });
            Bx nb; nb.px.assign(v.begin() + v.size() / 2, v.end()); v.resize(v.size() / 2); bx.push_back(nb); }
        std::vector<vec3> cols; for (auto& b : bx) { vec3 s = V(0, 0, 0); for (int i : b.px) s += img[i]; cols.push_back(s * (1.0f / tmax(1, (int)b.px.size()))); }
        used = (int)cols.size(); pal[0] = 0;   /* entry 0 stays transparent; the colours are 1..15 */
        for (int k = 0; k < 15; k++) { vec3 c = k < used ? cols[k] : V(0, 0, 0); int r = tclamp((int)lroundf(c.x * 31), 0, 31), g = tclamp((int)lroundf(c.y * 31), 0, 31), b = tclamp((int)lroundf(c.z * 31), 0, 31);
            if (!(r | g | b)) r = g = b = 1; pal[k + 1] = (u16)(r | g << 5 | b << 10); }
        idx.resize(img.size()); for (size_t i = 0; i < img.size(); i++) { int best = 0; float bd = 1e9f; for (int k = 0; k < used; k++) { vec3 d = img[i] - cols[k]; float dd = dot(d, d); if (dd < bd) { bd = dd; best = k; } } idx[i] = (u8)(best + 1); }
    }
    void buildGun(psx::TexMgr& tm) {
        MeshPart& m = mp[B_GUN]; m.v.clear(); m.n.clear(); m.f.clear(); gunGlb = false;
        const Model* md = g_models.get(GUN_GLB); if (!md || !md->ok || md->tris.empty()) { LOG("gun: %s not found in models\\ - the plain box stands in", GUN_GLB); return; }
        // the barrel runs along the model's longest horizontal axis; the grip is the low part, at the back
        vec3 mn = md->mn, mx = md->mx; bool alongZ = (mx.z - mn.z) >= (mx.x - mn.x); float H = mx.y - mn.y, L = alongZ ? mx.z - mn.z : mx.x - mn.x;
        vec3 g = V(0, 0, 0); int gn = 0; for (auto& t : md->tris) for (int k = 0; k < 3; k++) if (t.p[k].y < mn.y + H * .35f) { g += t.p[k]; gn++; } if (gn) g = g * (1.0f / gn);
        float ga = alongZ ? g.z : g.x, mid = alongZ ? (mn.z + mx.z) * .5f : (mn.x + mx.x) * .5f; float back = ga > mid ? 1.0f : -1.0f;   /* +1: the grip sits toward +axis, so the muzzle is toward -axis */
        float s = .22f / tmax(1e-4f, L);
        // gun space q: +y up the slide, -z out of the muzzle. In the hand's space the barrel runs down the fingers (-y) and
        // the slide's top is the hand's +x (the thumb side once the aiming forearm rolls the palm inward): (qy, qz, qx)
        auto toHand = [](vec3 q) { return V(q.y, q.z, q.x); };
        auto xf = [&](vec3 p) { float a = (alongZ ? p.z : p.x) - (alongZ ? g.z : g.x), c = (alongZ ? p.x : p.z) - (alongZ ? g.x : g.z);   /* a: along the barrel, c: across */
            vec3 q = V(c * (alongZ ? 1.0f : -1.0f) * back, p.y - (mn.y + H * .62f), a * back) * s; q.y += GUN_LIFT; q.z += GUN_FWD; return toHand(q); };   /* the top of the grip sits at the thumb */
        auto xn = [&](vec3 n) { float a = alongZ ? n.z : n.x, c = alongZ ? n.x : n.z; vec3 q = V(c * (alongZ ? 1.0f : -1.0f) * back, n.y, a * back); return len(q) > 1e-6f ? norm(toHand(q)) : V(1, 0, 0); };
        // texture: 64x64, box filtered from the model's image, a little darker and less saturated (the game's palette), 16 colours
        int img = md->tris[0].img; const int N = 64; std::vector<vec3> px(N * N);
        if (img >= 0 && img < (int)g_models.images.size()) { const MImage& im = g_models.images[img];
            for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { int x0 = x * im.w / N, x1 = tmax(x0 + 1, (x + 1) * im.w / N), y0 = y * im.h / N, y1 = tmax(y0 + 1, (y + 1) * im.h / N); vec3 a = V(0, 0, 0); int n = 0;
                for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) { u32 c = im.px[(size_t)yy * im.w + xx]; a += V((c & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c >> 16 & 255) / 255.0f); n++; }
                px[y * N + x] = a * (1.0f / tmax(1, n)); } }
        else for (auto& c : px) c = md->tris[0].tint * .5f;
        for (auto& c : px) { float l = c.x * .3f + c.y * .59f + c.z * .11f; c = (c * .72f + V(l, l, l) * .28f) * .9f + V(.004f, .004f, .008f); }   /* toward grey-blue gunmetal, the game's dim range */
        std::vector<u8> idx; u16 pal[16]; quantize16(px, idx, pal, gunColors);
        gunTex = tm.upload4(640, 0, 192, 0, N, N, idx.data(), pal);
        // the mesh
        for (auto& t : md->tris) {
            if (t.img != img && img >= 0 && t.img >= 0) continue;
            float u[3], v[3]; for (int k = 0; k < 3; k++) { u[k] = t.uv[k][0]; v[k] = t.uv[k][1]; }
            float fu = floorf(tmin(u[0], tmin(u[1], u[2]))), fv = floorf(tmin(v[0], tmin(v[1], v[2])));   /* a wrapped triangle comes back into the tile */
            HeadFace f; f.n = 3; int base = (int)m.v.size();
            for (int k = 0; k < 3; k++) { m.v.push_back(xf(t.p[k])); m.n.push_back(xn(t.n[k])); f.v[k] = base + k;
                f.u[k] = (u8)(192 + tclamp((int)((u[k] - fu) * N), 0, N - 1)); f.vv[k] = (u8)tclamp((int)((v[k] - fv) * N), 0, N - 1); }
            f.v[3] = f.v[0]; f.u[3] = f.u[0]; f.vv[3] = f.vv[0];
            vec3 a = m.v[f.v[0]], b = m.v[f.v[1]], c = m.v[f.v[2]]; vec3 fnr = cross(b - a, c - a); if (len(fnr) < 1e-9f) { m.v.resize(base); m.n.resize(base); continue; }
            fnr = norm(fnr); vec3 vn = m.n[base] + m.n[base + 1] + m.n[base + 2]; if (dot(fnr, vn) < 0) fnr = fnr * -1.0f; f.nrm = fnr; m.f.push_back(f); }
        float ymin = 0, xtop = -1, zc = 0; int zn = 0; for (auto& p : m.v) ymin = tmin(ymin, p.y); for (auto& p : m.v) if (p.y < ymin + .02f) { xtop = tmax(xtop, p.x); zc += p.z; zn++; }
        gunMuzzle = V(xtop - .012f, ymin - .005f, zn ? zc / zn : 0); gunGlb = true;
        LOG("gun: %s, %d triangles, %.0f cm long, texture 64x64 4-bit (%d colours), muzzle %.3f %.3f %.3f", GUN_GLB, (int)m.f.size(), L * s * 100, gunColors, gunMuzzle.x, gunMuzzle.y, gunMuzzle.z);
    }

    // world matrices for every part
    void skeleton(const Key& k, vec3 pos, float yaw, mat3* R, vec3* P) const {
        for (int b = 0; b < B_COUNT; b++) {
            const BoneDef& d = BONES[b]; mat3 local = mmul(rotY(k.rot[b].y), mmul(rotX(k.rot[b].x), rotZ(k.rot[b].z)));
            if (d.parent < 0) { R[b] = mmul(yawMat(yaw), local); P[b] = pos + V(0, d.off.y + k.rootY, 0); }
            else { R[b] = mmul(R[d.parent], local); P[b] = P[d.parent] + mvec(R[d.parent], d.off); }
        }
    }
    // GeometryRenderer, skinned part: one GTE matrix per part, lit by the rig, sorted into the OT and depth-tested against the mask
    void draw(psx::OT& ot, psx::Gte& g, const psx::LightRig& L, const Key& k, vec3 pos, float yaw, float breath) {
        mat3 R[B_COUNT]; vec3 P[B_COUNT]; skeleton(k, pos, yaw, R, P); drawParts(ot, g, L, R, P, breath, ~0u, 0); }
    // the parts in mask (bit per bone) with ready world matrices; zBias pulls them forward in the sort (the first-person arms)
    void drawParts(psx::OT& ot, psx::Gte& g, const psx::LightRig& L, const mat3* R, const vec3* P, float breath, unsigned mask, int zBias) {
        using namespace psx; OT& ot0 = ot; struct Biased { OT& o; int b; void add(int z, const Prim& p) { o.add(b ? 1 + tmax(0, z) / 64 : z, p); } } ob{ ot0, zBias };   /* biased: squeezed in front of everything, still in order among themselves */
        for (int b = 0; b < B_COUNT; b++) {
            if (zombie && b == B_GUN) continue; if (!(mask >> b & 1)) continue;
            if (!mp[b].f.empty()) {   // a shaped part (or the rounded head)
                const MeshPart& M = mp[b]; std::vector<vec3> hv = M.v; const std::vector<vec3>& hn = M.n; const std::vector<HeadFace>& hf = M.f;
                if (b == B_CHEST) for (auto& v : hv) if (v.z < 0 && v.y > .2f) v.z -= breath * .012f * tmin(1.0f, (v.y - .2f) / .15f);   // vertex animation: the chest rises and falls
                g.setObject(R[b], P[b]); size_t nv = hv.size(); std::vector<Vert> sv(nv); std::vector<char> ok(nv); std::vector<vec3> lc(nv);
                for (size_t i = 0; i < nv; i++) { ok[i] = g.rtp(hv[i], sv[i]); lc[i] = lightNormal(L, mvec(R[b], hn[i])); }
                for (auto& f : hf) { vec3 nw = mvec(R[b], f.nrm); vec3 c0 = P[b] + mvec(R[b], hv[f.v[0]]); if (dot(nw, g.camPos - c0) <= 0) continue;
                    Prim p; p.n = (u8)f.n; bool good = true; float zs = 0; vec3 fl = lightNormal(L, nw);
                    for (int q = 0; q < f.n; q++) { int vi = f.v[q]; if (!ok[vi]) { good = false; break; } p.v[q] = sv[vi]; zs += sv[vi].z; vec3 c = S.gouraud ? lc[vi] : fl;
                        p.v[q].r = (u8)tclamp((int)(c.x * 128), 0, 255); p.v[q].g = (u8)tclamp((int)(c.y * 128), 0, 255); p.v[q].b = (u8)tclamp((int)(c.z * 128), 0, 255); p.v[q].u = f.u[q]; p.v[q].v = f.vv[q]; fogVert(L, p.v[q]); }
                    if (!good) continue; p.flags = PF_3D | (S.gouraud ? PF_GOUR : 0); applyTex(p, b == B_GUN && gunGlb ? gunTex : atlas, false);
                    if (!S.textures) { p.flags &= ~PF_TEX; for (int q = 0; q < f.n; q++) { p.v[q].r = (u8)tmin(255, p.v[q].r * 170 / 128); p.v[q].g = (u8)tmin(255, p.v[q].g * 170 / 128); p.v[q].b = (u8)tmin(255, p.v[q].b * 150 / 128); } }
                    if (!sane(p)) continue; int z = (int)(zs / f.n); p.maskZ = (u16)tclamp(zBias ? 1 : z, 0, 65534); ob.add(z, p); }
                continue;
            }
            Part pt = part[b];
            if (b == B_CHEST) for (int i = 0; i < 8; i++) if (!(i & 4) && (i & 2)) pt.vert[i].z -= breath * .012f;   // vertex animation: the chest rises and falls
            g.setObject(R[b], P[b]); Vert sv[8]; bool ok[8]; for (int i = 0; i < 8; i++) ok[i] = g.rtp(pt.vert[i], sv[i]);
            vec3 lc[8]; for (int i = 0; i < 8; i++) lc[i] = lightNormal(L, mvec(R[b], pt.vnrm[i]));
            for (int f = 0; f < 6; f++) {
                const PartFace& pf = pt.face[f]; vec3 nw = mvec(R[b], pf.n); vec3 c0 = P[b] + mvec(R[b], pt.vert[pf.v[0]]); if (dot(nw, g.camPos - c0) <= 0) continue;
                Prim p; p.n = 4; bool good = true; float zs = 0; vec3 fl = lightNormal(L, nw);
                for (int q = 0; q < 4; q++) { int vi = pf.v[q]; if (!ok[vi]) { good = false; break; } p.v[q] = sv[vi]; zs += sv[vi].z; vec3 c = S.gouraud ? lc[vi] : fl;
                    p.v[q].r = (u8)tclamp((int)(c.x * 128), 0, 255); p.v[q].g = (u8)tclamp((int)(c.y * 128), 0, 255); p.v[q].b = (u8)tclamp((int)(c.z * 128), 0, 255); p.v[q].u = pf.u[q]; p.v[q].v = pf.vv[q]; fogVert(L, p.v[q]); }
                if (!good) continue;
                p.flags = PF_3D | (S.gouraud ? PF_GOUR : 0); applyTex(p, atlas, false);
                if (!S.textures) { p.flags &= ~PF_TEX; static const u8 RC[8][3] = { {200,150,120}, {200,150,120}, {70,50,36}, {90,96,70}, {56,62,92}, {40,32,28}, {50,50,60}, {30,30,34} }; int reg = BONES[b].region; for (int q = 0; q < 4; q++) { p.v[q].r = (u8)tmin(255, p.v[q].r * RC[reg][0] / 128); p.v[q].g = (u8)tmin(255, p.v[q].g * RC[reg][1] / 128); p.v[q].b = (u8)tmin(255, p.v[q].b * RC[reg][2] / 128); } }
                if (!sane(p)) continue; int z = (int)(zs / 4); p.maskZ = (u16)tclamp(zBias ? 1 : z, 0, 65534); ob.add(z, p);
            }
        }
    }
    // blob shadow: a subtractive textured quad lying on the floor
    void shadow(psx::OT& ot, psx::Gte& g, vec3 pos, float size) const {
        using namespace psx; g.setObject(mident(), V(pos.x, .012f, pos.z)); float h = size * .5f; vec3 c[4] = { V(-h, 0, -h), V(h, 0, -h), V(-h, 0, h), V(h, 0, h) };
        Prim p; p.n = 4; float zs = 0; for (int i = 0; i < 4; i++) { if (!g.rtp(c[i], p.v[i])) return; zs += p.v[i].z; p.v[i].r = p.v[i].g = p.v[i].b = 128; }
        u8 u[4] = { 128, 159, 128, 159 }, v[4] = { 0, 0, 31, 31 }; for (int i = 0; i < 4; i++) { p.v[i].u = u[i]; p.v[i].v = v[i]; }
        p.flags = PF_3D | PF_SEMI | PF_RAW; p.semi = 2; applyTex(p, blob, false); int z = (int)(zs / 4); p.maskZ = (u16)tclamp(z, 0, 65534); ot.add(z + 200, p);
    }
    // additive glow sprite at a world point; size in metres
    void glowAt(psx::OT& ot, const psx::Gte& g, vec3 w, float size, int semi = 1) const {
        using namespace psx; float sx, sy, z; if (!g.project(w, sx, sy, z)) return; float r = size * g.H / (z / 1000) * .5f; if (r < .5f) r = .5f;
        Prim p; p.n = 4; float xs[4] = { sx - r, sx + r, sx - r, sx + r }, ys[4] = { sy - r, sy - r, sy + r, sy + r }; u8 u[4] = { 160, 191, 160, 191 }, v[4] = { 0, 0, 31, 31 };
        for (int i = 0; i < 4; i++) { p.v[i].x = floorf(xs[i]); p.v[i].y = floorf(ys[i]); p.v[i].z = z; p.v[i].u = u[i]; p.v[i].v = v[i]; p.v[i].r = p.v[i].g = p.v[i].b = 128; }
        p.flags = PF_SEMI | PF_RAW; p.semi = (u8)semi; applyTex(p, glow, false); p.maskZ = (u16)tclamp((int)z, 0, 65534); ot.add((int)z - 50, p);
    }
};
