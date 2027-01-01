// pose.h - how the stick figures bend. A pose is 16 numbers; skeleton() turns it into 3D joints.
// Angles are degrees seen from the side, looking to the right: 0 hangs down, 90 points forward, 180 points up, -90 points back.
// F is the limb nearer to the viewer, B the one behind.
#pragma once
#include "base.h"

enum { PX, PY, ROT, YAW, TWIST, SPINE, HEAD, ARMF, ELBF, ARMB, ELBB, LEGF, KNEF, LEGB, KNEB, WPN, PN };
static const char* const PNAME[PN] = { "shift x", "shift y", "lean", "turn", "twist", "spine", "head", "arm F", "elbow F", "arm B", "elbow B", "leg F", "knee F", "leg B", "knee B", "weapon" };
struct Pose { float v[PN]; };
static inline Pose mix(const Pose& a, const Pose& b, float t) { Pose r; for (int i = 0; i < PN; i++) r.v[i] = lerpf(a.v[i], b.v[i], t); return r; }
// same picture, but with the full turns taken out that separate it from another pose
static inline Pose nearTo(Pose p, const Pose& to) { for (int i = ROT; i <= YAW; i++) p.v[i] -= 360 * floorf((p.v[i] - to.v[i]) / 360 + .5f); return p; }

enum { ROGUE, KNIGHT, MYSTIC, BRAWLER };
struct Body { const char* name; float size, limb, arm, head, torso; };
static const Body BODY[4] = {
    { "ROGUE", .95f, .052f, .050f, .175f, .050f },
    { "KNIGHT", 1.07f, .082f, .080f, .180f, .110f },
    { "MYSTIC", 1.00f, .055f, .052f, .175f, .058f },
    { "BRAWLER", 1.03f, .070f, .084f, .172f, .095f } };
enum { W_DAGGERS, W_SWORD, W_SPEAR, W_GAUNTLETS };
static const float WLEN[4] = { .46f, 1.38f, 1.22f, .2f };   // from the hand to the tip
static const float GRIP2[4] = { 0, .24f, .48f, 0 };         // how far behind the front hand the other one holds on

struct Skel { vec3 hip, chest, neck, head, sh[2], el[2], ha[2], hp[2], kn[2], an[2], toe[2], wd, wn, face; };

static inline vec3 dirA(float deg) { return V3(sinf(deg * RAD), -cosf(deg * RAD)); }
static inline vec3 turnY(vec3 v, float deg) { float c = cosf(deg * RAD), s = sinf(deg * RAD); return V3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c); }
// gnd 1: the lowest point of the body stands on the floor. gnd 0: the hip hangs at a fixed height
static Skel skeleton(const Pose& p, const Body& b, float gnd, int grip = -1) {
    Skel s; const float* v = p.v; const float L = v[ROT], T = L + v[SPINE]; const float yaw = v[YAW], ys = yaw + v[TWIST]; auto up = [](float a) { return dirA(a) * -1; };
    auto U = [&](float a) { return dirA(a - L); }; auto A = [&](float a) { return dirA(a - T); };
    s.hip = V3(0, 0, 0); s.chest = s.hip + V3(sinf((L + v[SPINE] * .5f) * RAD), cosf((L + v[SPINE] * .5f) * RAD)) * .27f; s.neck = s.chest + V3(sinf(T * RAD), cosf(T * RAD)) * .27f; const float H = T + v[HEAD]; s.head = s.neck + V3(sinf(H * RAD), cosf(H * RAD)) * (b.head + .035f); (void)up;
    for (int k = 0; k < 2; k++) {
        const float sd = k ? -1.f : 1.f, *a = v + (k ? ARMB : ARMF), *l = v + (k ? LEGB : LEGF); s.sh[k] = mixv(s.neck, s.chest, .12f) + turnY(V3(0, 0, sd * (.07f + b.torso)), ys);
        s.el[k] = s.sh[k] + turnY(A(a[0]), ys) * .30f; s.ha[k] = s.el[k] + turnY(A(a[0] + a[1]), ys) * .29f; s.hp[k] = s.hip + turnY(V3(0, 0, sd * (.035f + b.torso * .5f)), yaw);
        s.kn[k] = s.hp[k] + turnY(U(l[0]), yaw) * .42f; s.an[k] = s.kn[k] + turnY(U(l[0] - l[1]), yaw) * .42f; s.toe[k] = s.an[k] + turnY(U(l[0] - l[1] + 78), yaw) * .12f;
    }
    s.face = turnY(V3(cosf(H * RAD), -sinf(H * RAD)), ys); s.wd = turnY(dirA(v[WPN] - L), ys); s.wn = turnY(dirA(v[WPN] - L + 90), ys);
    if (grip >= 0 && GRIP2[grip] > 0) {   // the back hand really holds the shaft: bend that arm to reach it
        vec3 t = s.ha[0] - s.wd * GRIP2[grip] + V3(0, 0, -.02f), d = t - s.sh[1]; float l = len(d); const float a = .30f, c = .29f, m = a + c - .005f; if (l > m) { d = d * (m / l); l = m; } if (l < .08f) { d = norm(d) * .08f; l = .08f; }
        vec3 n = norm(d), h = V3(0, -1, 0) - turnY(V3(.5f, 0, 0), ys); h = norm(h - n * dot(h, n)); float x = (a * a - c * c + l * l) / (2 * l), y = sqrtf(tmax(0.f, a * a - x * x)); s.el[1] = s.sh[1] + n * x + h * y; s.ha[1] = s.sh[1] + d;
    }
    float lo = 1e9f; for (int k = 0; k < 2; k++) { lo = tmin(lo, tmin(s.an[k].y, tmin(s.toe[k].y, s.kn[k].y)) - b.limb); lo = tmin(lo, s.ha[k].y - b.arm); lo = tmin(lo, s.el[k].y - b.arm); } lo = tmin(lo, tmin(s.head.y - b.head, s.hip.y - b.torso)); const vec3 o = V3(v[PX], lerpf(.90f, -lo, gnd) + v[PY], 0);
    vec3* all = (vec3*)&s; const int n = (int)(offsetof(Skel, wd) / sizeof(vec3)); for (int i = 0; i < n; i++) all[i] = (all[i] + o) * b.size; return s;
}

// ---- the pose library the built-in moves are made of
#define PO static const Pose
//               x    y    lean yaw twist spine head  armF elbF armB elbB  legF knF legB knB  weapon
PO GUARD    = { { 0,   0,   0,   0,   0,   6,   0,   52,  78,  22,  98,  30,  34, -18,  22, 130 } };
PO JAB_W    = { { -.06f,0,  -5,  0,  22,   0,   0,    5, 125,  50,  80,  26,  34, -20,  24, 150 } };
PO JAB_A    = { { .16f,0,   6,   0, -30,  10,   0,   96,   0,  10, 120,  44,  42, -36,   6,  92 } };
PO CROSS_W  = { { -.06f,0, -6,   0, -35,  -6,   0,   62,  80, -35, 125,  26,  38, -14,  28, 205 } };
PO CROSS_A  = { { .24f,0,  12,   0,  48,  14,  -8,   15, 118, 110,   0,  56,  52, -42,   4,  90 } };
PO UPPER_W  = { { 0,   0,  10,   0,  30,  38,   5,  -20,  60,  40,  90,  55,  92,   5,  82, -10 } };
PO UPPER_A  = { { .16f,0,  -6,   0, -30, -14, -12,  166,   6, -30,  70,  14,   6, -24,  10, 178 } };
PO HAMMER_W = { { -.05f,0, -10,  0,   0, -24,  -5,  195,  35, 190,  35,  22,  28, -22,  18, 235 } };
PO HAMMER_A = { { .18f,0,  14,   0,   0,  40,   5,   88,   4,  82,   4,  60,  66, -34,  22,  78 } };
PO PALM_W   = { { -.05f,0, -4,  20,  40,   0,   0,  -10, 130,  60,  60,  28,  44, -14,  36, 180 } };
PO PALM_A   = { { .18f,0,   4,   0, -40,   4,   0,   94,   4, -70,  10,  50,  50, -44,   4,  90 } };
PO SHOULD_W = { { -.10f,0, -6,   0, -30,  10,   0,  -20, 100,  30, 110,  34,  60, -12,  50, 200 } };
PO SHOULD_A = { { .20f,0,  22,   0,  55,  24, -20,   20, 130, -20, 110,  70,  62, -34,   4,  60 } };
PO STAMP_W  = { { 0,   0,  -8,   0,   0,   0,  10,  100,  40, -60,  40, 110, 110, -10,  10, 200 } };
PO STAMP_A  = { { .10f,0,   4,   0,   0,  22,  10,   40,  20, -60,  30,  42,  44, -38,  30,  40 } };
PO KICK_W   = { { 0,   0,  -6,   0,   0,   8,   0,   50,  90,  10,  90, 100, 130,  -8,  14, 150 } };
PO SIDEK_A  = { { .10f,0, -26,   0,   0,   0,  18,   30,  70, -60,  40,  72,   0, -28,   6, 120 } };
PO ROUND_W  = { { 0,   0,  -4,-150,   0,   6,   0,   60,  90,  30,  90,  60, 100,  -6,  16, 150 } };
PO ROUND_A  = { { .05f,0, -28,   0,   0,  -4,  20,  -50,  20,  80,  40,  92,   0, -30,   6, 120 } };
PO ROUND_B  = { { .05f,0, -18, 110,   0,   0,  10,  -20,  60,  60,  70,  80,  20, -20,  10, 120 } };
PO SWEEP_W  = { { 0,   0,   6, -90,   0,  34,   0,   40,  70,  40,  70,  80, 130,  46, 130, 120 } };
PO SWEEP_A  = { { 0,   0, -14,   0,   0,  26,  10,   40,  60, -55,   8,  70,   0,  34, 130,  90 } };
PO SWEEP_B  = { { 0,   0, -10, 120,   0,  26,  10,   40,  60, -50,  10,  70,   6,  38, 130,  90 } };
PO SLIDE_A  = { { .05f,0, -52,   0,   0,  22,  26,   30,  60, -18,  10,  40,   4,  52, 110,  90 } };
PO HSTAND_W = { { 0,   0,  30,   0,   0,  70,   0,   90,  20,  80,  20,  40,  90,  10,  90,  60 } };
PO HSTAND_A = { { .05f,0, 172,   0,   0,   0, -30,  172,   4, 190,   4,  20,   4,  -6,  40,   0 } };
// in the air
PO AIRG     = { { 0,   0,   4,   0,   0,  10,   0,   60,  60, -25,  70,  62,  92, -12,  64, 120 } };
PO TUCK     = { { 0,   0,   0,   0,   0,  50,  20,   70,  80,  60,  90, 110, 140, 100, 140, 120 } };
PO ROLL_A   = { { 0,   0, -60,   0,   0,  30,  10,   60,  60, -60,  40,  60,   6,  92, 120, 120 } };
PO ROLL_B   = { { 0,   0,-420,   0,   0,  30,  10,   60,  60, -60,  40,  60,   6,  92, 120, 120 } };
PO AKNEE_A  = { { .10f,0, -10,   0,   0,  -6,   0,   40,  60, -50,  50, 108, 125, -22,  14, 120 } };
PO FLYK_A   = { { .05f,0, -18,   0,   0,   4,  12,   30,  90, -50,  70,  76,   0,  40, 120, 120 } };
PO BACKK_W  = { { 0,   0,  16,   0,   0,  26, -20,   60,  90,  50,  90,  84, 120,  80, 130,  90 } };
PO BACKK_A  = { { -.05f,0, 44,   0,   0,  10, -40,   70,  50,  60,  70,  70, 110, -48,   0,  60 } };
PO UPK_W    = { { 0,   0,  10,   0,   0,  30,   0,   60,  80,  40,  80,  80, 120,  40, 110, 120 } };
PO UPK_A    = { { 0,  .08f,-74,  0,   0,  10,  30,   30,  40, -50,  20, 100,   0,  40,  90, 120 } };
PO UPK_B    = { { 0,  .08f,-150, 0,   0,  10,  30,   30,  40, -50,  20,  80,   0,  60,  90, 120 } };
PO STOMP_W  = { { 0,  .05f, 0,   0,   0,  22,   0,  120,  60, 120,  60, 105, 145, 100, 145, 150 } };
PO STOMP_A  = { { 0,   0,   4,   0,   0,   0,  10,  150,  20, -140, -10,  8,   0,  60, 110,   0 } };
PO STAR_W   = { { 0,   0,   0,   0,   0,  40,  20,   60, 110,  60, 110,  90, 130,  80, 130,  90 } };
PO STAR_A   = { { 0,   0,   0,   0,   0, -10, -10,   95,   0, -95,   0,  52,   0, -52,   0,  90 } };
PO SPLIT_A  = { { 0,   0,   0,   0,   0,   0,   0,  100,   0,-100,   0,  92,   0, -92,   0,  90 } };
PO SPLIT_B  = { { 0,   0,   0, 720,   0,   0,   0,  100,   0,-100,   0,  92,   0, -92,   0,  90 } };
PO DRILL_A  = { { 0,   0, 176,   0,   0,   0,   0,  172,   0, 188,   0,   4,   0,  -4,  30, 180 } };
PO DRILL_B  = { { 0,   0, 176, 900,   0,   0,   0,  172,   0, 188,   0,   4,   0,  -4,  30, 180 } };
PO HEADB_W  = { { 0,   0, -10,   0,   0, -26, -20,  -40,  60, -50,  60,  30,  90,  10,  90, 200 } };
PO HEADB_A  = { { .05f,.10f,0,   0,   0,  16,   0,  -60,  10, -70,  10,  10,  20, -20,  30,  90 } };
PO ELBOW_A  = { { -.05f,0,  0,   0,  40,  -8,   0,   40, 110, -100, 130, 60,  92, -14,  60,  90 } };
PO APUN_W   = { { -.05f,0,-10,   0, -40,  -8,   0,   60,  80, -60, 110,  70, 100,  10,  80, 220 } };
PO APUN_A   = { { .12f,0,  20,   0,  50,  16, -10,   10, 110, 106,   0,  40,  80, -34,  40,  80 } };
PO AHAM_W   = { { 0,  .05f,-16,  0,   0, -26,  -5,  200,  30, 195,  30,  40, 100,  10, 100, 240 } };
PO AHAM_A   = { { .05f,0,  24,   0,   0,  44,   0,   70,   4,  64,   4,  30,  80, -30,  60,  50 } };
PO LARI_A   = { { 0,   0,   0,   0,   0,   0,   0,   92,   0, -92,   0,  50,  80, -10,  70,  90 } };
PO LARI_B   = { { 0,   0,   0, 540,   0,   0,   0,   92,   0, -92,   0,  50,  80, -10,  70,  90 } };
// with something in the hand
PO THR_W    = { { -.10f,0, -6,   0, -40,   0,   0,  -50, 110,  70,  40,  26,  44, -14,  34,  90 } };
PO THR_A    = { { .26f,0,  10,   0,  10,  14,  -6,   86,   6, -60,  20,  62,  58, -46,   2,  92 } };
PO CUT_W    = { { -.06f,0, -8,   0, -30, -10,   0,  150,  50,  20,  90,  26,  34, -18,  24, 232 } };
PO CUT_A    = { { .20f,0,  14,   0,  16,  30,   0,   84,   6, -40,  40,  60,  60, -40,   6,  86 } };
PO CUT_B    = { { .22f,0,  16,   0,  24,  40,   0,   46,   6, -50,  30,  62,  66, -40,  10,  34 } };
PO LOW_W    = { { -.06f,0,  4,   0, -40,  24,   0,  -30,  30,  30,  80,  40,  76, -10,  66, -70 } };
PO LOW_A    = { { .16f,0,   8,   0,  10,  34, -10,   58,   6, -60,  20,  68,  90, -20,  70,  72 } };
PO RISE_W   = { { -.05f,0,  8,   0, -20,  34,   0,   10,  10,  30,  50,  48,  84,  -4,  74, -30 } };
PO RISE_A   = { { .14f,0,  -4,   0,  10,  -8, -10,  120,  10, -50,  30,  32,  20, -28,  10, 120 } };
PO RISE_B   = { { .10f,0, -12,   0,  10, -22, -20,  176,  10, -50,  30,  20,  12, -26,  14, 208 } };
PO SWING_W  = { { -.08f,0, -4, -70, -40,   4,   0,   70,  10,  30,  60,  26,  44, -22,  30,  96 } };
PO SWING_A  = { { .16f,0,  12,   0,   0,  14,   0,   88,   4,  40,  40,  58,  58, -42,   6,  88 } };
PO SWING_B  = { { .18f,0,  12,  70,  30,  16,   0,   84,   6,  40,  40,  56,  56, -42,   8,  84 } };
PO ACUT_W   = { { 0,   0, -14,   0, -30, -14,   0,  160,  40,  20,  90,  60, 100, -10,  80, 235 } };
PO ACUT_A   = { { .08f,0,  16,   0,  16,  26,   0,   84,   6, -50,  30,  34,  70, -34,  40,  80 } };
PO ACUT_B   = { { .08f,0,  22,   0,  20,  38,   0,   30,   6, -50,  30,  30,  76, -34,  50,  14 } };
PO ABCK_W   = { { 0,   0,  10,   0,  30,  16, -20,   90,  40,  40,  80,  70, 100,  10,  90, 110 } };
PO ABCK_A   = { { -.05f,0, -6,   0, -40, -12, -20,  -84, -10,  60,  60,  60,  92, -20,  50, -92 } };
PO AUP_W    = { { 0,   0,   0,   0,   0,  16,   0,   20, 100,  30,  90,  70, 110,  20, 100, 176 } };
PO AUP_A    = { { 0,  .06f,-4,   0,   0, -12, -24,  174,   0, -30,  40,  10,  30, -20,  40, 180 } };
PO AARC_A   = { { 0,  .04f,-6,   0,   0,  -8, -20,  130,   6, -40,  40,  20,  50, -20,  50, 120 } };
PO AARC_B   = { { 0,  .04f,-16,  0,   0, -20, -24,  210,   6, -40,  40,  20,  50, -20,  50, 250 } };
PO ADWN_W   = { { 0,  .05f, 0,   0,   0,  10,   0,  150,  60,  60,  90,  90, 130,  60, 130,   6 } };
PO ADWN_A   = { { 0,   0,  10,   0,   0,  24,   0,   24,   4,  20,  40,  70, 130, -20, 100,   2 } };
PO WHEEL_A  = { { 0,   0,   0,   0,   0,   6,   0,   92,   0, -60,  20,  60, 100, -10,  80,  90 } };
PO WHEEL_B  = { { 0,   0,-720,   0,   0,   6,   0,   92,   0, -60,  20,  60, 100, -10,  80,  90 } };
PO SPINW_B  = { { 0,   0,   0, 720,   0,   6,   0,   92,   0, -60,  20,  60, 100, -10,  80,  90 } };
PO RISEA_W  = { { 0,   0,   6,   0,   0,  30,   0,   20,  40,  20,  60,  70, 120,  40, 120,  60 } };
PO RISEA_A  = { { 0,  .05f,-2,   0,   0,  -8, -16,  172,   0, -20,  20,   6,  20, -24,  40, 176 } };
PO RISEA_S  = { { 0,  .05f,-2, 720,   0,  -8, -16,  172,   0, -20,  20,   6,  20, -24,  40, 176 } };
PO PLUNGE_A = { { 0,   0,  10,   0,   0,  22,   0,   26,   2,  20,  20,  84, 140,  10,  90,   2 } };
PO PLUNGE_B = { { 0,   0,  14,   0,   0,  46,   0,   40,  10,  34,  20,  70, 110,  10, 100,   4 } };
// the body itself
PO CROUCH_P = { { 0,   0,   8,   0,   0,  34, -14,   50,  90,  30, 100,  78, 120,  14, 118, 110 } };
PO SQUAT_P  = { { 0,   0,  10,   0,   0,  26,   0,  -20,  40, -30,  40,  62, 100,  10, 100, 110 } };
PO RISE_P   = { { 0,   0,   4,   0,   0,  -4, -10,  120,  30, -40,  40,  50,  80, -18,  20, 150 } };
PO DJUMP_P  = { { 0,   0,  10,   0,   0,  30,   0,   60,  70,  40,  90, 100, 130,  80, 130, 120 } };
PO FALL_P   = { { 0,   0,   0,   0,   0,   8,   6,  105,  40,-100, -30,  42,  56, -14,  50, 150 } };
PO DODGE_P  = { { 0,   0, -20, -40,   0, -12,   0,  100,  90,  80, 100,  70, 110,  20, 100, 200 } };
PO HURT_P   = { { -.06f,0,-16,  10,   0, -24, -22,   70,  30,  40,  20,  34,  20,   2,  30, 170 } };
PO HURT2_P  = { { -.04f,0,  8, -10,   0,  46,  20,   30,  40,  10,  50,  34,  40, -10,  36,  60 } };
PO TUMBLE_P = { { 0,   0, -80,   0,   0, -24, -24,  140,  10, 160,  20,  40,  20,  10,  50, 190 } };
PO LYING_P  = { { 0,   0, -90,   0,   0,   0,  -6,  120,  10,  30,  10,  18,  40,   0,   4, 170 } };
PO WALL_P   = { { 0,   0,  14,   0,   0,  10,   0,  120,  20, -70,  40,  80, 110, -40,  10, 150 } };
