// simp_faces.h - the profile pictures of the twelve streamers in SimpCity 2027. They are 3D models, looked at from straight ahead, painted
// like the airbrushed creatures in the games of 1996: on black, both halves the same, eyes that are too large, few colors.
// Only the right half is computed. SC_FACES has one row for each of them, and what only one of them has is in scExtras().
#pragma once

static const int SC_FACE = 160, SC_THUMB = 46;               // how large a picture is, and the small one of it
enum { FM_SKIN, FM_LIP, FM_EYE, FM_HAIR, FM_TOOTH, FM_GOLD, FM_DARK, FM_CLOTH, FM_PLASTIC, FM_METAL, FM_PINK, FM_RED };
enum { FH_NONE, FH_CURLS, FH_HIVE, FH_LONG, FH_PIPES, FH_ROLLERS, FH_BUNS, FH_SWEPT };
enum { FN_SLITS, FN_SNOUT, FN_LONG, FN_BUTTON };
enum { FO_LIPS, FO_GRIN, FO_ARMS, FO_POUT, FO_FANGS };
enum { FP_ROUND, FP_SLIT, FP_GOAT };

struct ScFace {
    V3 head, jaw; float jawY, jawZ;                          // the radii of the two halves of the skull, and where the lower one is
    V3 eye; float eyeR, lid, bag; int pupil; u32 iris;       // lid: how far it is shut. bag: the one below
    int nose, mouth; float mouthY, mouthW, mouthO;           // O: how far it is open
    int hair; float warts, wrinkles;
    u32 dark, mid, light, hairA, hairB, lip, cloth;
};
static const ScFace SC_FACES[SC_GIRLS] = {
    { { .62f, .62f, .60f }, { .56f, .44f, .50f }, -.50f, .10f, { .31f, .16f, .44f }, .235f, .34f, .5f, FP_ROUND, 0x8FB4B0, FN_SLITS, FO_LIPS, -.36f, .30f, .02f, FH_CURLS, 1.0f, .3f, 0x3A1804, 0xB87420, 0xFFE088, 0x4A1606, 0xE08040, 0xA83020, 0x503018 },   // Mildred
    { { .52f, .60f, .55f }, { .36f, .42f, .42f }, -.46f, .10f, { .25f, .12f, .44f }, .20f, .42f, .7f, FP_ROUND, 0x70A040, FN_LONG, FO_POUT, -.56f, .15f, .0f, FH_HIVE, .0f, .7f, 0x241430, 0x9080A0, 0xF0E0EC, 0x401018, 0xC04048, 0x982048, 0x305048 },          // Brenda
    { { .64f, .56f, .56f }, { .66f, .46f, .52f }, -.38f, .06f, { .32f, .22f, .46f }, .17f, .30f, .6f, FP_ROUND, 0x4080C0, FN_SNOUT, FO_GRIN, -.60f, .34f, .10f, FH_CURLS, .15f, .5f, 0x4A1018, 0xC86860, 0xFFD0B8, 0x705010, 0xF8E070, 0xB01838, 0x602060 },      // Gristle
    { { .56f, .60f, .56f }, { .50f, .42f, .50f }, -.48f, .12f, { .28f, .15f, .46f }, .21f, .28f, .4f, FP_ROUND, 0xF08020, FN_BUTTON, FO_GRIN, -.50f, .36f, .09f, FH_PIPES, .1f, .2f, 0x2C1408, 0xA85028, 0xF8B070, 0x202428, 0xA8B0B8, 0x702010, 0x283848 },   // Carburetta
    { { .70f, .74f, .62f }, { .46f, .34f, .46f }, -.42f, .12f, { .38f, .02f, .46f }, .21f, .36f, .3f, FP_GOAT, 0xE8C030, FN_SLITS, FO_ARMS, -.46f, .26f, .0f, FH_NONE, .55f, .2f, 0x101838, 0x5868A0, 0xD8C8F0, 0x102040, 0x6080C0, 0x803060, 0x184848 },        // Mollusca
    { { .58f, .62f, .56f }, { .40f, .40f, .46f }, -.48f, .10f, { .00f, .12f, .42f }, .37f, .22f, .5f, FP_ROUND, 0x9048C0, FN_SLITS, FO_POUT, -.60f, .15f, .0f, FH_LONG, .0f, .2f, 0x30201C, 0xC09878, 0xFFF0D8, 0x08080C, 0x586078, 0x901828, 0x383848 },         // Cheryl
    { { .66f, .46f, .56f }, { .78f, .42f, .56f }, -.36f, .10f, { .36f, .42f, .30f }, .24f, .36f, .3f, FP_GOAT, 0xF0A020, FN_SLITS, FO_GRIN, -.34f, .60f, .11f, FH_NONE, .8f, .3f, 0x102008, 0x688828, 0xE8F090, 0x304010, 0x90A040, 0x604020, 0x702048 },          // Phlegm
    { { .46f, .74f, .52f }, { .30f, .48f, .38f }, -.52f, .10f, { .22f, .10f, .40f }, .165f, .46f, 1.f, FP_ROUND, 0xA0A890, FN_LONG, FO_LIPS, -.66f, .20f, .03f, FH_ROLLERS, .0f, 1.f, 0x28200C, 0x989058, 0xF4F0C0, 0x503828, 0xD8C8B8, 0xA04030, 0x583070 },        // Soupina
    { { .56f, .60f, .55f }, { .42f, .40f, .44f }, -.44f, .10f, { .25f, .10f, .45f }, .22f, .20f, .4f, FP_ROUND, 0x5090D8, FN_BUTTON, FO_POUT, -.54f, .09f, .0f, FH_BUNS, .0f, .2f, 0x182438, 0x7890A8, 0xE8F4F8, 0x502838, 0xD890A0, 0xC04868, 0x705838 },         // Gwendolyn
    { { .54f, .64f, .54f }, { .32f, .46f, .42f }, -.52f, .12f, { .26f, .10f, .43f }, .185f, .40f, .6f, FP_SLIT, 0xE01810, FN_LONG, FO_FANGS, -.60f, .24f, .06f, FH_SWEPT, .0f, .6f, 0x201418, 0x8C8488, 0xF8F0E8, 0x08060C, 0x504868, 0x980810, 0x700810 },          // the Baroness
    { { .60f, .60f, .60f }, { .50f, .42f, .56f }, -.42f, .14f, { .42f, .16f, .36f }, .25f, .14f, .2f, FP_ROUND, 0xE0C840, FN_SLITS, FO_LIPS, -.44f, .24f, .08f, FH_NONE, .35f, .0f, 0x08202C, 0x3C8898, 0xD0F8E8, 0x104858, 0x50C0B0, 0xE07858, 0x284880 },         // Gillian
    { { .58f, .62f, .56f }, { .44f, .40f, .44f }, -.48f, .08f, { .27f, .10f, .42f }, .19f, .80f, 1.f, FP_ROUND, 0x90A0B0, FN_LONG, FO_GRIN, -.58f, .24f, .05f, FH_BUNS, .1f, 1.3f, 0x382018, 0xB08870, 0xFFE8D0, 0x706870, 0xF4F0F4, 0x904848, 0x7888A8 },          // Old Pam
};

// how far the nearest of many random points is: scales and warts
static float scCells(float x, float y, int salt) {
    const int ix = (int)floorf(x), iy = (int)floorf(y); float best = 9;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const float u = ix + i + hashf(ix + i, iy + j, salt), v = iy + j + hashf(ix + i, iy + j, salt + 1); best = std::min(best, (u - x) * (u - x) + (v - y) * (v - y)); }
    return sqrtf(best);
}
static float scSmax(float a, float b, float k) { return -pSmin(-a, -b, k); }
static float scRingY(V3 p, float R, float r) { return hypotf(hypotf(p.x, p.z) - R, p.y) - r; }   // a ring that lies flat

struct ScModel {
    const ScFace& f; int id;
    V3 eyeAt() const { return f.eye; }

    PHit hair(V3 p) const {
        float d = 9;
        switch (f.hair) {
        case FH_CURLS: for (int i = 0; i < 9; i++) { const float a = 1.62f - i * .33f, r = .74f + (i & 1 ? .10f : 0); d = pSmin(d, len(p - V3{ r * cosf(a), .10f + (r + .04f) * sinf(a), -.12f + (i % 3) * .05f }) - (.21f + .03f * (i % 2)), .05f); } break;
        case FH_HIVE: { d = pEl(p, { 0, .58f, -.12f }, { .60f, .34f, .50f }); d = pSmin(d, pEl(p, { 0, .84f, -.14f }, { .50f, .30f, .44f }), .06f); d = pSmin(d, pEl(p, { 0, 1.08f, -.16f }, { .36f, .24f, .34f }), .06f); d = pSmin(d, pEl(p, { .54f, .10f, -.14f }, { .16f, .42f, .26f }), .06f); break; }
        case FH_LONG: { d = std::max(pEl(p, { 0, .20f, -.10f }, { .74f, .66f, .60f }), -(p.y - .46f + p.x * .20f)); d = std::min(d, sdCaps(p, { .66f, .40f, -.06f }, { .74f, -.96f, .02f }, .20f)); break; }
        case FH_PIPES: for (int i = 0; i < 5; i++) { const float a = 1.45f - i * .36f; const V3 b = { .50f * cosf(a), .12f + .52f * sinf(a), -.05f }, e = { 1.02f * cosf(a), .16f + 1.04f * sinf(a) + (i & 1 ? .08f : 0), -.10f }; d = std::min(d, sdCaps(p, b, e, .085f)); d = std::min(d, len(p - e) - .125f); } break;
        case FH_ROLLERS: for (int i = 0; i < 3; i++) { const float y = .56f + i * .19f, w = .40f - i * .09f; d = std::min(d, sdCaps(p, { 0, y, .16f - i * .15f }, { w, y - .03f, .12f - i * .15f }, .105f)); } for (int i = 0; i < 3; i++) d = std::min(d, sdCaps(p, { .50f, .42f - i * .23f, -.10f }, { .74f, .40f - i * .23f, -.12f }, .10f)); break;
        case FH_BUNS: d = std::max(pEl(p, { 0, .18f, -.10f }, { .64f, .64f, .58f }), -(p.y - .40f + p.x * .35f)); d = std::min(d, len(p - V3{ .50f, .74f, -.10f }) - .26f); break;
        case FH_SWEPT: d = std::max(pEl(p, { 0, .22f, -.12f }, { .62f, .68f, .58f }), -(p.y - .30f - p.x * .5f)); d = pSmin(d, sdCaps(p, { .52f, .20f, -.12f }, { .84f, -.70f, -.10f }, .16f), .1f); d = pSmin(d, sdCaps(p, { .30f, .66f, -.10f }, { .62f, 1.02f, -.14f }, .15f), .12f); break;
        default: break;
        }
        return { d, FM_HAIR };
    }
    void extras(V3 p, PHit& h) const {                       // what only one of them has
        auto add = [&](float d, int m) { if (d < h.d) h = { d, m }; };
        auto headset = [&](bool cat) { const float r = hypotf(p.x, p.y - .10f); add(std::max(hypotf(r - .80f, p.z + .02f) - .045f, -(p.y + .02f)), FM_PLASTIC); add(pEl(p, { .72f, .02f, .02f }, { .14f, .22f, .22f }), FM_PINK); add(pEl(p, { .82f, .02f, .02f }, { .10f, .17f, .17f }), FM_PLASTIC); if (cat) { const V3 q = p - V3{ .46f, .86f, .0f }; add(std::max(std::max(fabsf(q.x - .02f) + q.y * .62f - .17f, -q.y - .06f), fabsf(q.z) - .06f) * .8f, FM_PLASTIC); add(std::max(std::max(fabsf(q.x - .02f) + q.y * .62f - .10f, -q.y - .01f), fabsf(q.z - .04f) - .05f) * .8f, FM_PINK); } };
        switch (id) {
        case 0: headset(true); break;
        case 1: { for (int s = 0; s < 1; s++) { const V3 q = p - V3{ .25f, .10f, .62f }; add(hypotf(sdBox({ q.x, q.y, 0 }, { .17f, .11f, 0 }) - .06f, q.z) - .024f, FM_GOLD); } add(sdCaps(p, { 0, .14f, .66f }, { .05f, .14f, .64f }, .022f), FM_GOLD); add(sdCaps(p, { .47f, .16f, .58f }, { .56f, .16f, .10f }, .02f), FM_GOLD); for (int i = 0; i < 4; i++) add(len(p - V3{ .56f, -.32f - i * .10f, .10f }) - .045f, FM_GOLD); break; }
        case 2: { const float a = atan2f(p.x, .001f + fabsf(p.z + .10f)); add(std::max(hypotf(hypotf(p.x, p.z + .10f) - .44f, 0) - .03f, fabsf(p.y - .74f) - .05f - .11f * powf(fabsf(cosf(a * 3.f)), 3)) * .7f, FM_GOLD); add(len(p - V3{ 0, .86f, .36f }) - .055f, FM_RED); for (int i = 1; i < 6; i++) { const float b = i * .30f; add(len(p - V3{ .52f * sinf(b), -.90f - .02f * i, .08f + .42f * cosf(b) }) - .062f, FM_TOOTH); } add(sdCaps(p, { .26f, -.62f, .50f }, { .33f, -.40f, .60f }, .040f), FM_TOOTH); break; }
        case 3: { for (int i = 0; i < 3; i++) add(pEl(p, { .40f - i * .03f, -.32f - i * .17f, .45f - i * .05f }, { .045f, .045f, .04f }), FM_METAL); add(std::max(pEl(p, { 0, -.80f, .10f }, { .46f, .20f, .46f }), -(p.z - .1f)), FM_METAL); add(sdCaps(p, { .60f, .16f, .05f }, { .72f, .16f, .05f }, .11f), FM_METAL); add(scRingY(p - V3{ 0, .56f, .02f }, .53f, .05f), FM_METAL); add(len(p - V3{ 0, .62f, .53f }) - .11f, FM_RED); break; }
        case 4: for (int i = 0; i < 5; i++) for (int k = 0; k < 2; k++) { const float x = .60f - i * .11f, y = .46f + i * .08f - k * .17f; add(pEl(p, { x + k * .07f, y, .30f + i * .06f }, { .045f, .045f, .05f }), FM_LIP); } break;
        case 5: headset(false); add(sdCaps(p, { .62f, -.14f, .20f }, { .22f, -.70f, .64f }, .022f), FM_PLASTIC); add(pEl(p, { .20f, -.72f, .64f }, { .07f, .05f, .05f }), FM_PLASTIC); break;
        case 6: add(sdCaps(p, { 0, -1.30f, .62f }, { 0, -.92f, .76f }, .06f), FM_METAL); add(len(p - V3{ 0, -.84f, .78f }) - .15f, FM_DARK); add(scRingY(p - V3{ 0, -.90f, .77f }, .13f, .025f), FM_GOLD); add(len(p - V3{ 0, .56f, .50f }) - .06f, FM_GOLD); break;
        case 7: { add(sdCaps(p, { .50f, -.30f, .06f }, { .56f, -.60f, .08f }, .018f), FM_METAL); add(std::max(len(p - V3{ .57f, -.70f, .10f }) - .115f, p.y + .68f), FM_METAL); for (int i = 0; i < 5; i++) add(len(p - V3{ .10f * i + .02f, -.98f + .012f * i * i, .36f - .03f * i }) - .055f, FM_TOOTH); break; }
        case 8: { add(std::max(pEl(p, { .82f, .06f, -.10f }, { .38f, .46f, .15f }), -pEl(p, { .84f, .06f, .06f }, { .27f, .34f, .14f })), FM_SKIN); add(pEl(p, { .72f, .02f, -.02f }, { .12f, .18f, .10f }), FM_SKIN); for (int i = 0; i < 3; i++) add(pRing(p - V3{ .98f - i * .07f, -.30f - i * .06f, -.04f }, .05f, .016f), FM_GOLD); add(sdBox(p - V3{ .13f, -1.02f, .55f }, { .10f, .16f, .06f }) - .03f, FM_DARK); break; }
        case 9: { V3 a = { .34f, .60f, .06f }, b = { .62f, .92f, .0f }, c = { .54f, 1.28f, .10f }; add(std::min(sdCaps(p, a, b, .10f - .02f), sdCaps(p, b, c, .055f)), FM_TOOTH); add(std::max(fabsf(pEl(p, { 0, -.72f, -.34f }, { 1.10f, .96f, .50f })) - .03f, std::max(-(p.y + .98f), p.y + .10f - p.x * .5f)) * .6f, FM_CLOTH); add(pEl(p, { 0, -1.02f, .42f }, { .09f, .11f, .06f }), FM_RED); add(scRingY(p - V3{ 0, -.92f, .05f }, .40f, .03f), FM_GOLD); break; }
        case 10: { const V3 q = p - V3{ .58f, .02f, -.10f }; const float a = atan2f(q.y, q.x), r = hypotf(q.x, q.y); add(std::max(fabsf(q.z + r * .12f) - .022f - .022f * cosf(a * 14), r - .58f - .07f * cosf(a * 14)) * .55f, FM_LIP); const V3 t = p - V3{ 0, .62f, -.10f }; const float b = atan2f(t.x, t.y), s = hypotf(t.x, t.y); add(std::max(fabsf(t.z) - .03f - .02f * cosf(b * 16), s - .56f - .07f * cosf(b * 16)) * .55f, FM_LIP); for (int i = 0; i < 3; i++) add(sdCaps(p, { .40f + i * .06f, -.30f - i * .04f, .40f - i * .11f }, { .34f + i * .06f, -.58f, .38f - i * .11f }, .020f), FM_LIP); break; }
        case 11: { for (int i = 0; i < 3; i++) add(sdCaps(p, { .10f + i * .17f, .56f - i * .05f, .32f - i * .10f }, { .16f + i * .17f, .78f - i * .08f, .18f - i * .10f }, .035f), FM_PINK); add(hypotf(len(V3{ p.x - .27f, p.y - .07f, 0 }) - .235f, p.z - .60f) - .016f, FM_GOLD); add(sdCaps(p, { 0, .10f, .64f }, { .05f, .10f, .62f }, .016f), FM_GOLD); break; }
        }
    }
    PHit at(V3 p, bool fine) const {
        p.x = fabsf(p.x); const V3 E = f.eye; const bool one = E.x == 0; PHit h = { 9, FM_SKIN }; auto add = [&](float d, int m) { if (d < h.d) h = { d, m }; };
        // the skull
        float d = pSmin(pEl(p, { 0, .10f, 0 }, f.head), pEl(p, { 0, f.jawY, f.jawZ }, f.jaw), .22f);
        d = pSmin(d, pEl(p, { f.head.x * .62f, -.17f, .34f }, { .20f, .17f, .18f }), .12f);                                             // cheek
        d = pSmin(d, sdCaps(p, { E.x * .35f, E.y + f.eyeR * 1.05f, E.z + .06f }, { E.x + f.eyeR * 1.05f, E.y + f.eyeR * 1.0f, E.z - .06f }, .075f), .10f);   // brow
        d = pSmin(d, sdCaps(p, { 0, -.70f, -.10f }, { 0, -1.4f, -.16f }, .27f), .16f);
        // the hole for the eye, the lids around it
        const float er = len(p - E); d = scSmax(d, -(er - f.eyeR * 1.10f), .07f);
        const float up = (p.y - E.y) + (p.x - E.x) * (one ? 0 : -.16f), cut = f.eyeR * (1 - 2 * f.lid * .92f);
        d = pSmin(d, std::max(er - f.eyeR * 1.13f, cut - up), .035f); d = pSmin(d, std::max(er - f.eyeR * 1.12f, up + f.eyeR * .62f), .035f);
        d = pSmin(d, sdCaps(p, { std::max(0.f, E.x - f.eyeR * .7f), E.y - f.eyeR * 1.06f, E.z + f.eyeR * .52f }, { E.x + f.eyeR * .7f, E.y - f.eyeR * 1.0f, E.z + f.eyeR * .36f }, .03f + .05f * f.bag), .06f);
        // nose
        switch (f.nose) {
        case FN_SNOUT: d = pSmin(d, sdCaps(p, { 0, -.12f, .40f }, { 0, -.15f, .74f }, .18f), .10f); d = pSmin(d, pEl(p, { 0, -.15f, .84f }, { .25f, .20f, .09f }), .04f); d = scSmax(d, -pEl(p, { .10f, -.15f, .93f }, { .055f, .085f, .10f }), .03f); break;
        case FN_LONG: d = pSmin(d, sdCaps(p, { 0, .12f, .50f }, { 0, -.26f, .76f }, .065f), .10f); d = pSmin(d, len(p - V3{ 0, -.30f, .76f }) - .11f, .06f); d = pSmin(d, len(p - V3{ .10f, -.28f, .66f }) - .07f, .05f); d = scSmax(d, -(len(p - V3{ .06f, -.38f, .73f }) - .04f), .03f); break;
        case FN_BUTTON: d = pSmin(d, len(p - V3{ 0, -.16f, .64f }) - .10f, .08f); d = scSmax(d, -(len(p - V3{ .05f, -.21f, .72f }) - .03f), .03f); break;
        default: d = pSmin(d, sdCaps(p, { 0, .06f, .52f }, { 0, -.10f, .62f }, .07f), .12f); d = scSmax(d, -sdCaps(p, { .045f, -.07f, .70f }, { .075f, -.13f, .66f }, .026f), .03f); break;
        }
        // mouth
        const float my = f.mouthY, mw = f.mouthW, curve = f.mouth == FO_GRIN ? .35f : -.12f, bend = my + curve * p.x * p.x / std::max(.1f, mw);
        const float front = f.jawZ + f.jaw.z * sqrtf(std::max(.05f, 1 - (p.x * p.x) / (f.jaw.x * f.jaw.x) - (my - f.jawY) * (my - f.jawY) / (f.jaw.y * f.jaw.y)));
        const V3 q = { p.x, p.y - bend, p.z - front };
        if (f.mouth != FO_ARMS) {
            const float in = 1 - sat(p.x / mw), o = f.mouthO * sqrtf(sat(in * 1.6f)) + .012f; d = scSmax(d, -std::max(sdBox(q, { mw, o, .16f }) - .01f, p.x - mw), .025f);
            if (f.mouth != FO_GRIN) { const float r = (f.mouth == FO_POUT ? .058f : .064f) * sqrtf(sat(in * 1.5f + .05f)); add(sdBox({ q.x, q.y - o - r * .8f + (p.x < .06f ? (.06f - p.x) * .5f : 0), q.z + .01f }, { mw * .96f, 0, 0 }) - r, FM_LIP); add(sdBox({ q.x, q.y + o + r, q.z + .02f }, { mw * .86f, 0, 0 }) - r * 1.25f, FM_LIP); }
            if (f.mouthO > .01f) { add(sdBox(q + V3{ 0, 0, .16f }, { mw, o + .04f, .03f }), FM_DARK); const float n = id == 6 ? .13f : id == 11 ? .15f : .10f, k = floorf(p.x / n), x = p.x - (k + .5f) * n; const bool gone = id == 11 && k == 1; if (p.x < mw * .94f && !gone) { const int m = id == 6 && k < 5 && ((int)k & 1) ? FM_GOLD : FM_TOOTH; add(sdBox(V3{ x, q.y - o * .55f, q.z + .075f }, { n * .32f, o * .55f, .02f }) - .018f, m); if (f.mouth == FO_GRIN) add(sdBox(V3{ x, q.y + o * .75f, q.z + .095f }, { n * .30f, o * .45f, .02f }) - .018f, m); } }
            if (f.mouth == FO_FANGS) add(sdCaps(p, { .11f, my - .01f, front - .02f }, { .10f, my - .15f, front + .03f }, .024f), FM_TOOTH);
        } else for (int i = 0; i < 4; i++) { const float s = i * .16f, a = i * .8f; const V3 r = { .05f + s, my, front - .06f - s * .4f }, m = { .07f + s * 1.6f, my - .34f, front + .02f - s * .3f }, e = { .02f + s * 2.0f + .10f * cosf(a), my - .62f + .07f * i, front + .02f - s * .3f }; d = pSmin(d, pSmin(sdCaps(p, r, m, .085f), sdCaps(p, m, e, .055f), .05f), .05f); if (fine) for (int k = 0; k < 4; k++) add(len(p - (m + (e - m) * (k * .28f) + V3{ 0, 0, .055f })) - .028f, FM_LIP); }
        if (fine) {                                          // what lies on the skin is only looked at up close
            const float low = smooth(-.05f, -.40f, p.y), w = f.warts * (.35f + .65f * low);
            if (w > .02f) { const float c = scCells(p.x * 9 + 40, p.y * 9 + 40, 31 + id); d -= w * .040f * sqrtf(std::max(0.f, 1 - c * c * 1.7f)); }
            // folds: along the forehead, around the mouth and a few on the neck
            const float old = f.wrinkles, brow = smooth(.24f, .34f, p.y - E.y) * smooth(.62f, .50f, p.y - E.y), wave = .06f * pnoise(p.x * 4 + 9, p.y * 3 + 9, 256, 256, 3), round_ = hypotf(p.x * .85f, p.y + .12f);
            d += .0060f * old * brow * sinf((p.y + .20f * p.x * p.x + wave) * 58); d += .0050f * old * smooth(.20f, .30f, p.x) * smooth(-.16f, -.30f, p.y) * smooth(-.80f, -.62f, p.y) * sinf((round_ + wave) * 52); d += .0045f * old * smooth(-.84f, -.94f, p.y) * sinf((p.y + wave) * 44); d += .0035f * old * smooth(E.x + f.eyeR * .9f, E.x + f.eyeR * 1.3f, p.x) * smooth(.22f, .08f, fabsf(p.y - E.y)) * sinf(atan2f(p.y - E.y, p.x - E.x) * 22); d -= .010f * (pfbm(p.x * 14 + 50, p.y * 14 + 50, 512, 512, 7 + id, 3) - .5f);
        }
        add(d, FM_SKIN); add(er - f.eyeR, FM_EYE);
        for (int i = 0; i < 6; i++) { const float a = (i - (one ? 0 : 1.6f)) * (one ? .26f : .27f), c = E.y + cut, R = f.eyeR * 1.10f, x = E.x + R * sinf(a) * .92f, z2 = R * R - (x - E.x) * (x - E.x) - (cut - (x - E.x) * .16f) * (cut - (x - E.x) * .16f); if (z2 < .001f || (one && i == 6)) continue; const V3 b = { x, c + (one ? 0 : (x - E.x) * .16f), E.z + sqrtf(z2) }; add(sdCaps(p, b, b + V3{ sinf(a) * .10f + (one ? 0 : .02f), .075f + .02f * f.lid, .07f }, .0085f), FM_DARK); }   // lashes
        PHit k = hair(p);
        if (fine && k.d < .2f) switch (f.hair) { case FH_CURLS: k.d += .022f * sinf(scCells(p.x * 4.2f + 9, p.y * 4.2f + 9, 77) * 26); break; case FH_HIVE: k.d += .013f * sinf((p.y - p.x * .25f) * 62); break; case FH_LONG: case FH_SWEPT: k.d += .009f * sinf((p.x + .10f * sinf(p.y * 3)) * 95); break; case FH_PIPES: case FH_ROLLERS: k.d += .012f * sinf((f.hair == FH_PIPES ? hypotf(p.x, p.y - .1f) : p.x) * 70); break; case FH_BUNS: k.d += .010f * sinf(hypotf(p.x - .50f, p.y - .74f) * 90); break; default: break; }
        add(k.d, k.m);
        add(pEl(p, { 0, -1.72f, -.16f }, { 1.16f, .62f, .56f }), FM_CLOTH); extras(p, h); return h;
    }
};

struct ScPortrait { std::vector<u32> big, small_, soft; };   // soft: before the colors were crushed. Only the newspaper prints from it
// What a disk had room for: every portrait gets 10 colors of its own, and all that lies between them is a pattern of two
template <int COLORS> struct ScCrushT {
    static const int STEPS = 4; C4 pal[COLORS];
    static float off(C4 a, C4 b) { const float r = a.r - b.r, g = a.g - b.g, l = a.b - b.b; return .9f * r * r + 1.4f * g * g + .7f * l * l; }
    static C4 punch(C4 c) { auto k = [](float v) { v = sat(v); return mixf(v, v * v * (3 - 2 * v), .85f); }; return { k(c.r), k(c.g), k(c.b), 1 }; }   // more contrast first
    int nearest(C4 c) const { int b = 0; for (int i = 1; i < COLORS; i++) if (off(c, pal[i]) < off(c, pal[b])) b = i; return b; }
    ScCrushT(const std::vector<C4>& px) {
        std::vector<C4> s; for (size_t i = 0; i < px.size(); i += 3) if (px[i].r + px[i].g + px[i].b > .03f) s.push_back(punch(px[i]));
        pal[0] = { 0, 0, 0, 1 }; std::vector<float> d(s.size()); for (size_t i = 0; i < s.size(); i++) d[i] = off(s[i], pal[0]);
        for (int k = 1; k < COLORS; k++) { size_t m = 0; for (size_t i = 1; i < s.size(); i++) if (d[i] > d[m]) m = i; pal[k] = s.empty() ? pal[0] : s[m]; for (size_t i = 0; i < s.size(); i++) d[i] = std::min(d[i], off(s[i], pal[k])); }
        for (int t = 0; t < 10; t++) { C4 sum[COLORS] = {}; int n[COLORS] = {}; for (auto& c : s) { const int k = nearest(c); sum[k].r += c.r; sum[k].g += c.g; sum[k].b += c.b; n[k]++; } for (int k = 1; k < COLORS; k++) if (n[k]) pal[k] = mulc(sum[k], 1.f / n[k]); }
        for (auto& c : pal) { auto q = [](float v) { return floorf(sat(v) * 15 + .5f) / 15; }; c = { q(c.r), q(c.g), q(c.b), 1 }; }   // 4 bits for each of red, green and blue
    }
    u32 at(C4 c, int x, int y) const {                       // the best pair, and which of the two this dot gets
        if (c.r + c.g + c.b < .02f) return 0; c = punch(c); int A = 0, B = 0, N = 0; float best = 99;
        for (int a = 0; a < COLORS; a++) for (int b = a; b < COLORS; b++) {
            const C4 p = pal[a], q = pal[b]; const float w = off(p, q); const float dr = q.r - p.r, dg = q.g - p.g, db = q.b - p.b, t = w < 1e-6f ? 0 : sat((.9f * (c.r - p.r) * dr + 1.4f * (c.g - p.g) * dg + .7f * (c.b - p.b) * db) / w); const int n = (int)(t * STEPS + .5f); const float k = n / (float)STEPS;
            const float e = off(c, { p.r + dr * k, p.g + dg * k, p.b + db * k, 1 }) + (n && n < STEPS ? .035f * w : 0); if (e < best) { best = e; A = a; B = b; N = n; }
        }
        static const int M[4] = { 0, 2, 3, 1 }; const C4 o = M[(y & 1) * 2 + (x & 1)] < N ? pal[B] : pal[A]; return (u32)(o.r * 255 + .5f) << 16 | (u32)(o.g * 255 + .5f) << 8 | (u32)(o.b * 255 + .5f);
    }
};
using ScCrush = ScCrushT<10>;
static C4 scSkinned(const ScModel& M, PHit h, V3 p, V3 n) {
    const ScFace& f = M.f; C4 a, b, c; float shine = .5f, tight = 26; auto three = [&](u32 x, u32 y, u32 z) { a = hex(x); b = hex(y); c = hex(z); };
    switch (h.m) {
    case FM_LIP: { const C4 l = hex(f.lip); a = mulc(l, .22f); b = l; c = mixc(l, hex(0xFFE8E0), .55f); shine = .9f; tight = 40; break; }
    case FM_HAIR: a = mulc(hex(f.hairA), .5f); b = mixc(hex(f.hairA), hex(f.hairB), .55f); c = mixc(hex(f.hairB), hex(0xFFFFFF), .30f); break;
    case FM_TOOTH: three(0x382410, 0xC8B080, 0xFFFCE8); shine = .8f; break;
    case FM_GOLD: three(0x301800, 0xC08818, 0xFFF0A0); shine = 1.2f; tight = 34; break;
    case FM_DARK: three(0x000000, 0x140C10, 0x40383C); shine = .25f; break;
    case FM_CLOTH: { const C4 l = hex(f.cloth); a = mulc(l, .15f); b = mulc(l, .8f); c = mixc(l, hex(0xFFFFFF), .25f); shine = .1f; break; }
    case FM_PLASTIC: three(0x100C14, 0x50485C, 0xD8D0E8); shine = .9f; tight = 44; break;
    case FM_METAL: three(0x10141C, 0x707C88, 0xF4F8FF); shine = 1.2f; tight = 30; break;
    case FM_PINK: three(0x401020, 0xD05080, 0xFFC0D0); break;
    case FM_RED: three(0x300000, 0xC01010, 0xFFA080); shine = 1.3f; tight = 50; break;
    default: three(f.dark, f.mid, f.light); break;
    }
    if (h.m == FM_EYE) {
        const V3 q = (V3{ fabsf(p.x), p.y, p.z } - f.eye) * (1 / f.eyeR); const float x = q.x + (f.eye.x ? .10f : 0), r = hypotf(x, q.y), iris = f.eye.x ? .50f : .46f; C4 k = mixc(hex(0xF4EEE0), hex(0xC07050), sat((r - .55f) * 1.1f) * (.5f + .7f * pnoise(atan2f(q.y, x) * 7 + 30, r * 3 + 9, 256, 256, 5)));
        if (r < iris) { const float ray = .75f + .5f * pnoise(atan2f(q.y, x) * 9 + 40, r * 2, 256, 256, 9); k = mulc(hex(f.iris), (.45f + .8f * r / iris) * ray); if (r > iris * .88f) k = mulc(k, .35f); }
        const float pu = f.pupil == FP_SLIT ? hypotf(x * 3.4f, q.y * .62f) : f.pupil == FP_GOAT ? hypotf(x * .70f, q.y * 2.6f) : r; if (pu < iris * .46f) k = hex(0x040204);
        const float lit = .35f + .75f * sat(dot(n, norm({ 0, .35f, 1 }))) - .55f * smooth(.25f, .85f, q.y + f.lid * .5f); k = mulc(k, lit);
        const float ring = fabsf(hypotf(q.x, q.y - .24f) - .155f); if (ring < .048f) k = hex(0xFFFFFF); return k;   // the ring light, in every eye
    }
    const V3 key = norm({ .0f, .72f, .80f }), side = norm({ p.x < 0 ? -1.f : 1.f, .10f, -.25f }), v = { 0, 0, 1 }, hv = norm(key + v);
    const float open = .45f + .55f * sat(M.at(p + n * .16f, false).d / .16f), dif = sat(dot(n, key)) * open, t = sat(.05f + .95f * powf(dif, 1.15f) - .22f * sat(-p.y - .55f)); C4 k = t < .5f ? mixc(a, b, t * 2) : mixc(b, c, t * 2 - 1); k = mulc(k, .28f + .72f * smooth(.0f, .35f, t) + .12f * t);
    const float sp = powf(sat(dot(n, hv)), tight) * shine * open, rim = powf(1 - sat(n.z), 2.2f) * sat(dot(n, side)) * .55f; k.r += sp * .8f + rim * b.r; k.g += sp * .75f + rim * b.g; k.b += sp * .6f + rim * b.b; return k;
}
static ScPortrait scPortrait(int id) {
    const ScModel M = { SC_FACES[id], id }; const int N = SC_FACE, S = 2; ScPortrait o; o.big.assign((size_t)N * N, 0); const float span = 1.24f, mid = -.02f; auto fine = [&](V3 p) { return M.at(p, true); };
    std::vector<C4> px((size_t)N * N / 2);
    pRows(N, [&](int y) {
        for (int x = 0; x < N / 2; x++) {
            C4 sum = { 0, 0, 0, 1 }; int hits = 0;
            for (int s = 0; s < S * S; s++) {
                V3 p = { (x + (s % S + .5f) / S) / (N / 2) * span, mid + span - (y + (s / S + .5f) / S) / (N / 2) * span, 1.3f }; const float k = 1 + (p.x * p.x + p.y * p.y) * .0f; (void)k; bool hit = false; PHit h = {};
                for (int i = 0; i < 90 && p.z > -.9f; i++) { h = M.at(p, false); if (h.d < .006f) { hit = true; break; } p.z -= h.d * .82f; }
                if (!hit) continue; hits++;
                for (int i = 0; i < 3; i++) p.z -= fine(p).d * .8f;   // down to the wart
                h.m = M.at(p, false).m; const C4 c = satc(scSkinned(M, h, p, pNormal(fine, p, .005f))); sum.r += c.r; sum.g += c.g; sum.b += c.b;
            }
            px[(size_t)y * (N / 2) + x] = hits * 2 < S * S ? C4{ 0, 0, 0, 1 } : mulc(sum, 1.f / hits);   // a hard edge against the black
        }
    });
    auto at = [&](int x, int y) { return px[(size_t)y * (N / 2) + (x < N / 2 ? N / 2 - 1 - x : x - N / 2)]; };
    const ScCrush few(px); o.soft.assign((size_t)N * N, 0); pRows(N, [&](int y) { for (int x = N / 2; x < N; x++) o.big[(size_t)y * N + x] = o.big[(size_t)y * N + N - 1 - x] = few.at(at(x, y), x, y); });
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) o.soft[(size_t)y * N + x] = bDither(at(x, y), x < N / 2 ? N - 1 - x : x, y);
    const int T = SC_THUMB; o.small_.assign((size_t)T * T, 0);   // the small one shows the face, without the shoulders
    const int from = 14, size = N - 28; for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) { C4 c = { 0, 0, 0, 1 }; int n = 0; for (int j = from + y * size / T; j < from + (y + 1) * size / T; j++) for (int i = from + x * size / T; i < from + (x + 1) * size / T; i++) { const C4 q = at(i, j); c.r += q.r; c.g += q.g; c.b += q.b; n++; } o.small_[(size_t)y * T + x] = few.at(satc(mulc(c, 1.12f / std::max(1, n))), x, y); }
    return o;
}
