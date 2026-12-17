// actor.h - AnimationSystem and the character: a 16-part rigid-skinned skeleton (one matrix per part, the way PS1
// characters were built), keyframed clips sampled from authored curves, one small vertex animation (breathing chest),
// and a 4-bit CLUT texture atlas painted procedurally into VRAM.
#pragma once
#include "psx.h"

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
    static Key pose(int a, float ph) {   // ph 0..1 around the cycle
        Key k; k.rootY = 0; for (auto& r : k.rot) r = V(0, 0, 0); float s = sinf(ph * 2 * PI), c = cosf(ph * 2 * PI), s2 = sinf(ph * 4 * PI);
        k.rot[B_UARM_L].z = -.10f; k.rot[B_UARM_R].z = .10f; k.rot[B_FARM_L].x = .15f; k.rot[B_FARM_R].x = .15f;
        if (a == A_IDLE) { k.rootY = -.005f + .006f * s; k.rot[B_CHEST].x = .02f * s; k.rot[B_HEAD].x = -.03f * s; k.rot[B_HEAD].y = .12f * sinf(ph * 2 * PI + 1); k.rot[B_UARM_L].x = .04f * s; k.rot[B_UARM_R].x = .04f * s; }
        if (a == A_WALK || a == A_RUN || a == A_BACK) {
            float A = a == A_RUN ? .75f : .45f, kneeA = a == A_RUN ? 1.25f : .7f, dir = a == A_BACK ? -1.0f : 1.0f;
            k.rot[B_THIGH_L].x = A * s * dir; k.rot[B_THIGH_R].x = -A * s * dir;
            k.rot[B_SHIN_L].x = -kneeA * tmax(0.0f, sinf(ph * 2 * PI - .9f * dir)) - .05f; k.rot[B_SHIN_R].x = -kneeA * tmax(0.0f, -sinf(ph * 2 * PI - .9f * dir)) - .05f;
            k.rot[B_FOOT_L].x = .2f * c; k.rot[B_FOOT_R].x = -.2f * c;
            k.rot[B_UARM_L].x = -A * .8f * s * dir; k.rot[B_UARM_R].x = A * .8f * s * dir; k.rot[B_FARM_L].x = a == A_RUN ? 1.2f : .35f; k.rot[B_FARM_R].x = a == A_RUN ? 1.2f : .35f;
            k.rot[B_PELVIS].y = .10f * s * dir; k.rot[B_CHEST].y = -.14f * s * dir; k.rot[B_CHEST].x = a == A_RUN ? .18f : .04f; k.rootY = (a == A_RUN ? .045f : .025f) * fabsf(s2) - (a == A_RUN ? .04f : .01f);
        }
        if (a == A_AIM) { k.rootY = -.01f; k.rot[B_UARM_R].x = 1.5f; k.rot[B_UARM_R].z = -.05f; k.rot[B_FARM_R].x = .05f; k.rot[B_UARM_L].x = 1.35f; k.rot[B_UARM_L].z = -.35f; k.rot[B_FARM_L].x = .25f; k.rot[B_FARM_L].z = .3f;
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

// ---- the part meshes ----
struct PartFace { int v[4]; vec3 n; u8 u[4], vv[4]; };
struct Part { vec3 vert[8], vnrm[8]; PartFace face[6]; };
struct Character {
    Part part[B_COUNT]; psx::Tex atlas, blob, glow; Anims anims; bool zombie = false;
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
        using namespace psx; mat3 R[B_COUNT]; vec3 P[B_COUNT]; skeleton(k, pos, yaw, R, P);
        for (int b = 0; b < B_COUNT; b++) {
            if (zombie && b == B_GUN) continue; Part pt = part[b];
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
                int z = (int)(zs / 4); p.maskZ = (u16)tclamp(z, 0, 65534); ot.add(z, p);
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
