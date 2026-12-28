// quarter_hand.h - the hands of an 81 year old man, for After-Life. One unit is 10 centimeters.
// The right hand lies on a table at z = 0, palm down: x to the right, y toward the fingertips, z up. So the thumb is on the left, at -x.
// The left hand is the same one in the mirror. The joints are thick and the fingers lean away from the thumb, as arthritis does it.
#pragma once
#include "quarter_words.h"

enum { QM_SKIN = 200, QM_NAIL, QM_CUFF, QM_COAT, QM_BUTTON, QM_WOOD, QM_BRASS, QM_GREEN, QM_RED, QM_PEN, QM_NIB, QM_STEEL, QM_BLACK, QM_GLASS, QM_PAPER, QM_ORANGE, QM_LABEL, QM_CHINA, QM_COFFEE,
    QM_BEIGE, QM_BLUE, QM_WIRE, QM_CANE, QM_IRON, QM_FINGER, QM_PALM, QM_ARM, QM_SLEEVE };
enum { QH_POINT, QH_PEN, QH_YES, QH_NO, QH_STAPLE, QH_FIST, QH_ALL };   // what the hand is doing. QH_FIST holds the magnifying glass and the cane

// the sign of the laboratory: a lowercase gamma in a ring. u to the right, v up, both from -1 to 1. 1 the letter, 2 the ring, 3 the quarter of the ring that is lit
static int qlGamma(float u, float v) {
    auto seg = [&](float ax, float ay, float bx, float by) { const float dx = bx - ax, dy = by - ay, t = sat(((u - ax) * dx + (v - ay) * dy) / (dx * dx + dy * dy)); return hypotf(u - ax - dx * t, v - ay - dy * t); };
    const float r = hypotf(u, v); if (r > 1) return 0; if (r > .80f) return u > 0 && v > 0 ? 3 : 2; 
    const float arms = std::min(std::min(seg(-.52f, .36f, -.38f, .50f), seg(-.38f, .50f, -.24f, .42f)), std::min(seg(-.24f, .42f, .08f, -.24f), seg(.46f, .52f, .02f, -.24f))), drop = hypotf((u - .02f) / .17f, (v + .42f) / .26f), hole = hypotf((u - .02f) / .045f, (v + .46f) / .10f);   // two arms that cross, and the loop below them
    return arms < .100f || (drop < 1 && hole > 1) ? 1 : 0;
}
struct QlPose { float lift, bend[4][3], lean[4]; V3 thumb[4]; };   // bend: how far each joint is closed, lean: to the side, both in degrees
static const QlPose QL_POSE[QH_ALL] = {
    // one finger out, the others half closed
    { .12f, { { 8, 16, 10 }, { 38, 52, 28 }, { 44, 58, 30 }, { 46, 56, 30 } }, { 2, 6, 9, 13 }, { { -.20f, -.74f, .24f }, { -.47f, -.36f, .20f }, { -.50f, .02f, .14f }, { -.36f, .27f, .08f } } },
    // the pen lies between thumb, index and middle finger, and on the root of the index finger
    { .30f, { { 10, 35, 15 }, { 22, 48, 20 }, { 34, 60, 30 }, { 40, 62, 30 } }, { -7, -9, -2, 6 }, { { -.22f, -.72f, .50f }, { -.54f, -.25f, .45f }, { -.68f, .20f, .34f }, { -.610f, .54f, .20f } } },
    // around the round top of a rubber stamp, twice
    { .36f, { { 26, 52, 30 }, { 24, 56, 30 }, { 28, 58, 30 }, { 36, 56, 30 } }, { -7, 1, 5, 7 }, { { -.22f, -.72f, .50f }, { -.50f, -.34f, .50f }, { -.54f, .04f, .36f }, { -.36f, .28f, .22f } } },
    { .36f, { { 26, 52, 30 }, { 24, 56, 30 }, { 28, 58, 30 }, { 36, 56, 30 } }, { -7, 1, 5, 7 }, { { -.22f, -.72f, .50f }, { -.50f, -.34f, .50f }, { -.54f, .04f, .36f }, { -.36f, .28f, .22f } } },
    // flat on top of the stapler
    { .34f, { { 8, 18, 12 }, { 6, 18, 12 }, { 10, 22, 14 }, { 22, 30, 18 } }, { -4, 1, 5, 11 }, { { -.22f, -.72f, .50f }, { -.50f, -.36f, .44f }, { -.56f, .02f, .32f }, { -.42f, .30f, .20f } } },
    // closed around a stick that lies across (QL_GRIP is its middle), the thumb around the other side of it. The fingers are in QL_CLOSED
    { .0f, { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0, 0, 0, 0 }, { { -.16f, -.80f, .24f }, { -.38f, -.46f, .17f }, { -.50f, -.17f, -.02f }, { -.47f, .06f, -.15f } } },
};
static const V3 QL_GRIP = { 0, .04f, .07f }; static const float QL_CLOSED[3][2] = { { .31f, .07f }, { .11f, -.12f }, { -.09f, -.08f } };   // y and z of the joints: a stick with a radius of .1 fits in there
static const V3 QL_KNUCKLE[4] = { { -.30f, -.02f, .34f }, { -.09f, .04f, .36f }, { .125f, .0f, .345f }, { .325f, -.11f, .31f } };
static const float QL_LONG[4][3] = { { .45f, .27f, .21f }, { .50f, .30f, .22f }, { .46f, .28f, .21f }, { .36f, .21f, .19f } }, QL_THICK[4] = { .092f, .096f, .090f, .080f };

struct QlHand {
    V3 f[4][4], palm[4], thumb[4], wrist, tipOut[4]; float lift;
    explicit QlHand(int pose) {
        const QlPose& P = QL_POSE[pose]; lift = P.lift; wrist = { 0, -.98f, .27f + lift * .8f };
        for (int i = 0; i < 4; i++) {
            V3 p = QL_KNUCKLE[i]; p.z += lift; f[i][0] = p; palm[i] = { QL_KNUCKLE[i].x * .52f, -.80f, .30f + lift * .8f }; float a = 0; const float l = P.lean[i] * PI_ / 180;
            for (int j = 0; j < 3; j++) { a += P.bend[i][j] * PI_ / 180; p = p + V3{ sinf(l) * cosf(a), cosf(l) * cosf(a), -sinf(a) } * QL_LONG[i][j]; f[i][j + 1] = p; }
            tipOut[i] = V3{ sinf(l) * sinf(a), cosf(l) * sinf(a), cosf(a) };   // out of the back of the last joint: there the nail is
            thumb[i] = P.thumb[i]; if (pose == QH_FIST) { f[i][0].z = i == 3 ? .36f : std::max(f[i][0].z, .34f); f[i][0].y = std::max(f[i][0].y, -.06f); for (int j = 0; j < 3; j++) f[i][j + 1] = { QL_KNUCKLE[i].x, QL_CLOSED[j][0], QL_CLOSED[j][1] }; }
        }
    }
    static float around(V3 p) { return sdBox(p - V3{ 0, -.6f, .35f }, { .85f, 1.75f, .75f }); }
    void add(RmForm& o, V3 p) const {                        // as one smooth shape, for the title. Everywhere else the hands are triangles (quarter_poly.h)
        float d = 9, joints = 9;
        for (int i = 0; i < 4; i++) {
            const float r = QL_THICK[i]; d = pSmin(d, rmTube(p, palm[i], f[i][0], .155f, .118f), .09f);
            float g = rmTube(p, f[i][0], f[i][1], r * 1.08f, r * .92f); g = pSmin(g, rmTube(p, f[i][1], f[i][2], r * .94f, r * .84f), .02f); g = pSmin(g, rmTube(p, f[i][2], f[i][3], r * .86f, r * .72f), .02f);
            for (int j = 1; j < 3; j++) g = pSmin(g, len(p - f[i][j]) - r * (j == 1 ? 1.16f : 1.02f), .025f);   // the swollen joints
            joints = std::min(joints, g);
        }
        for (int i = 0; i < 4; i++) d = pSmin(d, len(p - f[i][0]) - .122f, .03f);   // knuckles
        d = pSmin(d, joints, .035f);
        float t = rmTube(p, thumb[0], thumb[1], .150f, .118f); t = pSmin(t, rmTube(p, thumb[1], thumb[2], .114f, .098f), .03f); t = pSmin(t, rmTube(p, thumb[2], thumb[3], .102f, .084f), .02f); t = pSmin(t, len(p - thumb[2]) - .112f, .03f); d = pSmin(d, t, .07f);
        d = pSmin(d, rmTube(p, { 0, -.80f, .30f + lift * .8f }, wrist + V3{ 0, -.3f, 0 }, .20f, .175f), .10f);
        // tendons and veins on the back of the hand
        if (p.y < .05f && p.y > -.85f && p.z > .25f) { float v = 9; for (int i = 0; i < 4; i++) { const V3 a = palm[i] + V3{ 0, 0, .145f }, b = f[i][0] + V3{ 0, 0, .115f }; v = std::min(v, sdCaps(p, a, b, .016f)); } v = std::min(v, sdCaps(p, palm[1] + V3{ -.05f, .02f, .150f }, (f[1][0] + f[2][0]) * .5f + V3{ 0, -.12f, .110f }, .018f)); v = std::min(v, sdCaps(p, palm[2] + V3{ .10f, .1f, .145f }, (f[2][0] + f[3][0]) * .5f + V3{ 0, -.14f, .108f }, .016f)); d = pSmin(d, v, .035f); }
        o.add(d * .9f, QM_SKIN);
        for (int i = 0; i < 4; i++) { const V3 a = f[i][2], b = f[i][3], along = norm(b - a), c = b + tipOut[i] * (QL_THICK[i] * .74f) - along * .015f, q = p - c; const V3 s = hvCross(along, tipOut[i]); const float x = dot(q, s), y = dot(q, along), z = dot(q, tipOut[i]) + x * x * 5; o.add(std::max((hypotf(x / .046f, y / .060f) - 1) * .046f, fabsf(z) - .012f) * .75f, QM_NAIL); }
    }
};

// ------------------------------------------------------------------ what it holds. Each of them touches the paper at QL_TOUCH
static const V3 QL_TOUCH[QH_ALL] = { { -.27f, .92f, .06f }, { -.53f, 1.0f, 0 }, { -.05f, .22f, 0 }, { -.05f, .22f, 0 }, { -.05f, 1.22f, 0 }, { -1.95f, .30f, .06f } };
static const V3 QL_LENS = { -2.02f, .30f, .06f }; static const float QL_LENS_R = .92f;
static void qlTool(RmForm& o, V3 p, int pose) {
    switch (pose) {
    case QH_PEN: { const V3 a = { -.53f, 1.0f, .0f }, b = { -.385f, -.54f, .79f }, d = norm(b - a); o.add(rmTube(p, a, a + d * .16f, .004f, .040f), QM_NIB); o.add(rmTube(p, a + d * .15f, b, .044f, .046f), QM_PEN); o.add(sdCaps(p, b, b + d * .05f, .034f), QM_BRASS); o.add(sdCaps(p, b - d * .34f + V3{ 0, .035f, .035f }, b + V3{ 0, .035f, .035f }, .012f), QM_BRASS); break; }
    case QH_YES: case QH_NO: {                                // a block of wood, a neck, and a knob that is under the hand
        const V3 c = QL_TOUCH[pose]; const int m = pose == QH_YES ? QM_GREEN : QM_RED; o.add(rmBlock(p, c + V3{ 0, .10f, .030f }, { .62f, .37f, .030f }, .008f), QM_BLACK); o.add(rmBlock(p, c + V3{ 0, .10f, .125f }, { .64f, .39f, .070f }, .025f), m); o.add(rmBlock(p, c + V3{ 0, .345f, .198f }, { .50f, .07f, .004f }, .002f), QM_PAPER);
        o.add(rmTube(p, c + V3{ 0, -.02f, .18f }, c + V3{ 0, -.02f, .42f }, .10f, .075f), QM_WOOD); o.add(pEl(p, c + V3{ 0, -.02f, .47f }, { .20f, .20f, .13f }), QM_WOOD); break; }
    case QH_STAPLE: { const float x = -.05f; o.add(rmBlock(p, { x, .30f, .035f }, { .165f, .98f, .035f }, .02f), QM_BLACK); const V3 q = { p.x, p.y, p.z - .045f * (p.y - .3f) * -1 }; o.add(rmBlock(q, { x, .30f, .185f }, { .135f, .97f, .055f }, .02f), QM_STEEL); o.add(rmBlock(q, { x, .28f, .265f }, { .150f, .93f, .045f }, .035f), QM_BLACK); break; }
    default: break;
    }
}
// what he walks with is a crowbar: a bare hook with a claw at the top, and the red shaft goes down from there. quarter_cane.h makes a model of it
static const float QL_BAR = 12;                              // how long it is
static PHit qlBarMap(V3 p) {
    RmForm o; const float hook = pSmin(sdCaps(p, { -.84f, .10f, .08f }, { .50f, .06f, .06f }, .090f), pSmin(sdCaps(p, { -.84f, .10f, .08f }, { -1.06f, .15f, -.04f }, .095f), sdCaps(p, { -1.06f, .15f, -.04f }, { -1.13f, .17f, -.34f }, .098f), .05f), .06f);
    { const V3 q = p - V3{ .62f, .055f, .02f }; const float claw = std::max(rmBlock(q, {}, { .20f, .115f - .02f * q.x, .055f - .15f * std::max(0.f, q.x) }, .012f), .035f - fabsf(q.y) - 2 * std::max(0.f, .06f - q.x)); o.add(pSmin(hook, claw, .05f) * .8f, QM_IRON); }   // flat at the end, with a notch
    const float x = fabsf(p.x + 1.13f), y = fabsf(p.y - .17f), six = std::max(x, .5f * x + .866f * y) - .098f; o.add(std::max(six, std::max(p.z + .30f, -QL_BAR + 1.1f - p.z)) * .9f, QM_CANE);
    { const float t = sat((-QL_BAR + 1.15f - p.z) / 1.15f); o.add(std::max(std::max(x - .098f - .05f * t, y - .092f * (1 - .75f * t)), std::max(p.z + QL_BAR - 1.12f, -QL_BAR - p.z)) * .8f, QM_IRON); }   // six sides, and flat steel at the lower end
    return o.o;
}

// ------------------------------------------------------------------ what lies and stands on the desk. The models are in quarter_desk.h
enum { QP_IN, QP_OUT0, QP_OUT1, QP_OUT2, QP_YES, QP_NO, QP_PEN, QP_STAPLER, QP_PILLS, QP_MUG, QP_PHONE, QP_ALL };

// ------------------------------------------------------------------ what it is made of. p: in the coordinates of the hand
// the skin of the hands that are made of triangles is a small painting, as in 1998: tan, washed out where the light comes from and dark brown on the
// sides, with worn places, creases that are never complete, and veins. up: 1 on the back of the hand, -1 on the inside. worn: from 0 to 1
static C4 qlPaintedSkin(float up, float worn) { return mixc(mixc(hex(0x94623F), hex(0xBE8A64), smooth(-1.1f, .30f, up)), hex(0xD6A782), smooth(.05f, 1.0f, up) * (.78f + .22f * worn)); }
// short hairs that lie next to each other. s: along the arm, x: across
static float qlHair(float s, float x) {
    float o = 0; for (int k = 0; k < 3; k++) { const float u = s * 8.5f + k * .37f + 20, v = x * 6.5f + k * .53f + 20; const int i = (int)floorf(u), j = (int)floorf(v); const float t = (u - i - .08f - .25f * hashf(i, j, 530 + k)) / .66f; if (t < 0 || t > 1) continue;
        const float y = .30f + .35f * hashf(i, j, 533 + k) + (.10f + .55f * hashf(i, j, 536 + k)) * (t * t - .35f) * .6f; o = std::max(o, smooth(.085f * (1.1f - .7f * t), .015f, fabsf(v - j - y)) * (.45f + .55f * hashf(i, j, 539 + k))); } return o;
}
static HvSkin qlPainted(int m, V3 p) {
    const auto near_ = [](float x, float at, float wide) { const float d = (x - at) / wide; return expf(-d * d); }; const auto cloud = [](float x, float y, int s, int oct) { return pfbm(x + 60, y + 60, 4096, 4096, s, oct); };
    if (m == QM_FINGER) {                                    // p: how far along (the joints are at 1 and 2, the end at 3), up, to the side
        const float s = p.x, up = p.y, worn = mixf(.5f, smooth(.30f, .70f, cloud(s * 1.5f, p.z * 1.1f + up, 506, 2)), smooth(.1f, .6f, s)), fine = bNoise(s * 14, p.z * 8 + up * 6, 508) - .5f; C4 c = qlPaintedSkin(up, worn); c = mulc(c, 1 + .10f * fine);
        c = mulc(c, 1 - .30f * smooth(.62f, 1.02f, fabsf(p.z)) * smooth(1.0f, .2f, up)); float crease = 0; for (int j = 1; j < 3; j++) { c = mixc(c, hex(0xB4704C), .34f * near_(s, j + .02f, .17f)); c = mulc(c, 1 + .10f * near_(s, j - .30f, .16f) * smooth(.3f, .9f, up)); for (int i = -1; i <= 1; i++) { if (fabsf(s - j - i * .10f) > .13f) continue; const float n = bNoise(p.z * 2.6f + i * 7, up * 2 + j * 5, 509); crease = std::max(crease, near_(s, j + i * .085f + .07f * (n - .5f), .022f) * smooth(.28f, .62f, bNoise(p.z * 3.4f + i * 9 + 3, j * 4.f + up, 510)) * (i ? .6f : 1.f)); } }
        c = mulc(c, 1 - .24f * crease); c = mulc(c, 1 - smooth(.50f, .05f, s) * (.10f + .20f * smooth(.9f, .1f, up))); c = mixc(c, hex(0xB46A4C), .30f * smooth(2.4f, 3.0f, s) * smooth(.95f, .2f, up));
        if (up > .84f && s > 2.40f && s < 3.02f) { const float x = fabsf(p.z) / .46f, y = (s - 2.44f) / .52f; if (x < 1 && y > .16f * x * x) return { mulc(mixc(hex(0xF0C6AC), hex(0xFFF0DC), smooth(.72f, .86f, y)), 1 - .26f * smooth(.78f, 1, x) - .22f * smooth(.16f, .02f, y - .16f * x * x)), 22, .16f, .24f }; } return { c, 14, .10f, .02f };
    }
    if (m == QM_PALM) {                                      // p: y, up, x
        const float up = p.y, on = smooth(.2f, .8f, up), row = .5f + .5f * cosf((p.z + .30f) / .21f * TAU), in = smooth(-.98f, -.72f, p.x), worn = mixf(.6f, smooth(.30f, .70f, cloud(p.x * 2.2f, p.z * 2.4f, 511, 2)), in), fine = bNoise(p.x * 22, p.z * 22 + up * 4, 512) - .5f; C4 c = mulc(qlPaintedSkin(up, worn), 1 + .13f * fine);
        c = mixc(c, hex(0xB4704C), on * .30f * row * near_(p.x, .0f, .10f)); c = mulc(c, 1 - on * .20f * (1 - row) * smooth(-.62f, -.12f, p.x) * smooth(.08f, -.06f, p.x)); c = mulc(c, 1 + on * .16f * row * near_(p.x, -.08f, .07f)); c = mulc(c, 1 - on * .34f * row * near_(p.x + .03f * (bNoise(p.z * 14, 3, 513) - .5f), .015f, .022f));   // tendons, the light on the knuckles, and the creases on them
        const float vein = std::max(near_(p.z + .09f * sinf(p.x * 7), .09f, .022f), .7f * near_(p.z - .05f * sinf(p.x * 9 + 2), -.13f, .017f)); c = mixc(c, hex(0x6C6460), on * .24f * vein * smooth(-.95f, -.7f, p.x) * smooth(-.12f, -.35f, p.x)); const float spot = cloud(p.x * 14, p.z * 14, 502, 2); return { mixc(c, hex(0x8C5434), .24f * in * on * smooth(.72f, .88f, spot)), 14, .10f, .02f };
    }
    if (m == QM_ARM) {                                       // p: how far from the wrist, up, to the side. Creases at the wrist, two veins, and hair that lies to one side
        const float s = p.x, up = p.y, x = p.z, on = smooth(-.15f, .5f, up), in = smooth(0, .26f, s), worn = mixf(.6f, smooth(.30f, .70f, cloud(s * 1.6f, x * 1.3f, 515, 2)), in), fine = bNoise(s * 17, x * 11 + up * 5, 516) - .5f; C4 c = mulc(qlPaintedSkin(up, worn), 1 + .13f * fine); c = mulc(c, 1 - .22f * smooth(.72f, 1.0f, fabsf(x)) * smooth(0, .4f, s));
        for (float a : { .045f, .105f }) c = mulc(c, 1 - .11f * smooth(.30f, .60f, bNoise(x * 3 + 20, a * 90, 523)) * near_(s, a + .03f * (bNoise(x * 3, a * 90, 517) - .5f), .012f)); c = mixc(c, hex(0x74685C), on * .20f * std::max(near_(x + .16f * sinf(s * 3.1f), .12f, .035f), near_(x - .12f * sinf(s * 2.3f + 1), -.30f, .030f)));
        if (on > 0 && s > .1f) c = mixc(c, hex(0x6A4832), .36f * on * smooth(.10f, .6f, s) * qlHair(s, x)); const float spot = cloud(s * 11, x * 4, 522, 2); return { mixc(c, hex(0x8C5434), .22f * in * on * smooth(.72f, .88f, spot)), 14, .10f, .02f };
    }
    // the coat: how far from its edge, up, to the side. White cotton that has been washed for 58 years: folds, a seam, and a gray edge
    const float fold = cloud(p.x * 1.3f + p.z * 1.1f, p.z * 1.6f + p.y, 507, 2); C4 c = mulc(hex(0xE2DED0), .78f + .26f * smooth(.30f, .70f, fold) + .06f * (bNoise(p.x * 24, p.z * 14 + p.y * 14, 514) - .5f)); if (p.x > .20f) c = mulc(c, 1 - .34f * near_(p.x, .27f, .020f)); c = mixc(c, hex(0x8C8068), .45f * smooth(.12f, .0f, p.x)); return { mulc(c, .70f + .30f * smooth(-1, .4f, p.y)), 4, 0, .02f };
}
static HvSkin qlSkin(int m, V3 p, V3 n) {
    if (m >= QM_FINGER && m <= QM_SLEEVE) return qlPainted(m, p);
    const float g = bNoise(p.x * 11, p.y * 11 + p.z * 7, 500);
    switch (m) {
    case QM_SKIN: {                                          // thin, a bit red at the joints, with spots
        C4 c = mixc(hex(0xDCA888), hex(0xF0C8A8), .3f + .5f * g); c = mixc(c, hex(0xC87860), .30f * smooth(.55f, .75f, bNoise(p.x * 4 + 3, p.y * 4, 501))); const float s = bNoise(p.x * 15 + 7, p.y * 15 + p.z * 5, 502); c = mixc(c, hex(0xA06848), .50f * smooth(.70f, .82f, s) * smooth(.15f, .35f, n.z)); return { c, 10, .10f, .03f }; }
    case QM_NAIL: return { hex(0xF0C8AC), 30, .30f, .05f };
    case QM_CUFF: return { mulc(hex(0x34343C), fractf(p.y * 14) < .3f ? .6f : 1.f), 14, .25f, 0 };
    case QM_COAT: { C4 c = mulc(hex(0xD8640C), .84f + .22f * g); if (fabsf(p.x) < .035f) c = hex(0x30241C); else if (bNoise(p.x * 13 + 5, p.y * 9, 503) > .76f) c = mixc(c, hex(0x8C7868), .6f); return { c, 26, .35f, .03f }; }   // scratched, with a dark seam
    case QM_BUTTON: return { hex(0xFFD040), 24, .3f, .7f };
    case QM_WOOD: return { mixc(hex(0x6C3814), hex(0xB87838), .5f + .5f * sinf(p.z * 40 + g * 5)), 22, .35f, 0 };
    case QM_CANE: return bNoise(p.x * 16 + p.y * 9, p.z * 7, 504) > .67f ? HvSkin{ hex(0x7C7468), 26, .38f, 0 } : HvSkin{ mulc(hex(0xBC1616), .80f + .30f * g), 26, .39f, .12f };   // red paint, and where it is gone
    case QM_IRON: return { mulc(hex(0x686C68), .75f + .4f * bNoise(p.x * 14, p.z * 12 + p.y * 5, 505)), 26, .55f, 0 };
    case QM_BRASS: return { hex(0xD8A848), 34, .75f, 0 }; case QM_GREEN: return { hex(0x2C9040), 24, .3f, .05f }; case QM_RED: return { hex(0xC03028), 24, .3f, .05f }; case QM_BLUE: return { hex(0x3058B8), 24, .3f, .05f };
    case QM_PEN: return { hex(0x182C78), 34, .6f, 0 }; case QM_NIB: return { hex(0xD0D4DC), 34, .8f, 0 }; case QM_STEEL: return { hex(0xB0B4BC), 34, .8f, 0 }; case QM_BLACK: return { hex(0x2C2C34), 24, .5f, 0 };
    case QM_PAPER: return { mulc(hex(0xF0ECD8), fractf(p.y * 9) < .22f && n.z > .7f ? .82f : 1.f), 4, 0, .1f };
    case QM_ORANGE: return { hex(0xF08018), 34, .55f, .15f }; case QM_LABEL: return { fabsf(fractf(p.z * 9) - .5f) < .18f && p.y < .1f ? hex(0x606060) : hex(0xF8F8F0), 6, 0, .1f }; case QM_CHINA: return { hex(0xF0EEE4), 30, .35f, .05f }; case QM_COFFEE: return { hex(0x382010), 30, .5f, 0 };
    case QM_BEIGE: return { mixc(hex(0xC8BC9C), hex(0xD8CCAC), g), 18, .2f, .03f };
    default: return { hex(0xA0A4AC), 24, .5f, 0 };
    }
}

// ------------------------------------------------------------------ the finished pictures
struct QlLooked { V3 from, up, mid; float size; };
