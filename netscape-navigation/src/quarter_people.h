// quarter_people.h - who works at Blue Mesa, for Quarter-Life. They stand at 0, 0 on z = 0 and look along -y. Meters.
// One row in QL_CAST for each of them, except for Kevin, who is built differently.
#pragma once
#include "quarter_hand.h"

enum { QW_COAT, QW_GUARD, QW_SUIT, QW_RUBBER, QW_ARMY }; enum { QA_BALD, QA_BUN, QA_CURLY, QA_CAP, QA_FLAT, QA_GUEST };   // GUEST: something sits on the head
struct QlLook { float tall, belly; int wears, hair; u32 skin, hairs, shirt, tie, pants; bool glasses, mustache; };
static const QlLook QL_CAST[QC_KEVIN] = {
    { 1.72f, .035f, QW_COAT, QA_BALD, 0xE8B898, 0xC8C8C0, 0xC8D8E8, 0x802030, 0x504840, true, false },
    { 1.66f, .010f, QW_COAT, QA_BUN, 0xD8A080, 0x807068, 0x58889C, 0x58889C, 0x303848, true, false },
    { 1.80f, .000f, QW_COAT, QA_CURLY, 0x9C6844, 0x201410, 0xE8E0C0, 0x207050, 0x5C5048, false, true },
    { 1.78f, .045f, QW_GUARD, QA_CAP, 0xE0A888, 0x503020, 0x5C7CA8, 0x101828, 0x202838, false, false },
    { 1.86f, -.02f, QW_SUIT, QA_FLAT, 0xD8C8B8, 0x181818, 0xF0F0F0, 0x6C1830, 0x283C68, false, false },
    { 1.80f, .010f, QW_RUBBER, QA_FLAT, 0xE0B090, 0x5C3414, 0xE06808, 0x303030, 0xE06808, true, true },
    { 1.80f, .000f, QW_COAT, QA_GUEST, 0x9C8458, 0x201410, 0xE8E0C0, 0x207050, 0x5C5048, false, false },
    { 1.80f, .020f, QW_ARMY, QA_CAP, 0x2C2C2C, 0x202020, 0x6C7050, 0x303030, 0x5C6044, false, false },
};
enum { QB_SKIN = 240, QB_HAIR, QB_EYE, QB_DARK, QB_FRAME, QB_COAT, QB_SHIRT, QB_TIE, QB_PANTS, QB_SHOE, QB_BADGE, QB_METAL, QB_FOLDER, QB_MOUTH, QB_ALIEN, QB_ALIENEYE, QB_BELLY, QB_CASE, QB_RED, QB_SIGN, QB_RUBBER, QB_CRAB, QB_CLAW, QB_COLLAR };

// a pale lump with four legs. In its own size, 1 is half of its width. It looks along -y. up: it stands, otherwise it holds on to a head
static void qlCrab(RmForm& o, V3 p, float size, bool up) {
    const V3 m = { fabsf(p.x), p.y, p.z }; float d = pEl(p, { 0, .10f, .10f }, { 1.0f, 1.12f, .70f }); d = pSmin(d, pEl(p, { 0, -.62f, .02f }, { .62f, .55f, .46f }), .25f); d = pSmin(d, pEl(m, { .42f, .72f, .16f }, { .42f, .46f, .44f }), .20f); d += .03f * sinf(p.x * 9) * sinf(p.y * 8) * sinf(p.z * 9);
    const V3 a = { .66f, -.62f, .02f }, b = up ? V3{ 1.10f, -1.25f, .42f } : V3{ .95f, -1.05f, -.05f }, c = up ? V3{ .92f, -1.70f, -.60f } : V3{ .50f, -1.12f, -1.05f }, e = { .74f, .60f, .02f }, f = up ? V3{ 1.25f, .90f, .30f } : V3{ 1.10f, .55f, -.35f }, g = up ? V3{ 1.40f, 1.10f, -.60f } : V3{ .86f, .40f, -1.05f };
    d = pSmin(d, rmTube(m, a, b, .24f, .17f), .12f); d = pSmin(d, rmTube(m, e, f, .22f, .15f), .12f); d = pSmin(d, rmTube(m, f, g, .15f, .06f), .06f); o.add(d * size * .75f, QB_CRAB); o.add(rmTube(m, b, c, .16f, .03f) * size * .8f, QB_CLAW);
    o.add(std::max(pEl(p, { 0, -1.06f, -.10f }, { .34f, .16f, .20f }), -.30f - p.z) * size * .8f, QB_MOUTH); o.add(rmTube(m, { .16f, -1.16f, .06f }, { .10f, -1.24f, -.22f }, .05f, .015f) * size * .8f, QB_EYE);
}

// step: 0 stands, 1 and 2 are the two halves of a run, 3 leans back and laughs, with a smoke bomb in the raised left hand
static PHit qlPerson(const QlLook& K, int who, int step, V3 p) {
    const bool laughs = step == 3; if (laughs) step = 0;
    RmForm o; const float k = K.tall / 1.76f; p = p * (1 / k); if (laughs) p.y -= std::max(0.f, p.z - .9f) * .13f; if (step) { p.z -= .03f; p = { p.x, p.y * .985f + (p.z - .9f) * .17f, p.z }; }   // running, he leans forward
    const V3 s = { fabsf(p.x), p.y, p.z }; const float run = step == 0 ? 0.f : step == 1 ? 1.f : -1.f; const bool coat = K.wears == QW_COAT;
    // legs and shoes
    for (int i = 0; i < 2; i++) {
        const float e = i ? 1.f : -1.f, go = run * e; const V3 hip = { e * .095f, 0, .90f }, knee = { e * .105f, -.02f - .26f * std::max(0.f, go) + .10f * std::max(0.f, -go), .49f + .06f * std::max(0.f, go) }, foot = { e * .110f, .02f - .20f * std::max(0.f, go) + .44f * std::max(0.f, -go), .09f + .16f * std::max(0.f, -go) };
        o.add(pSmin(rmTube(p, hip, knee, .092f, .066f), rmTube(p, knee, foot, .066f, .052f), .02f), QB_PANTS); o.add(pSmin(pEl(p, foot + V3{ 0, -.03f, -.045f }, { .048f, .085f, .042f }), pEl(p, foot + V3{ .004f * e, -.11f, -.060f }, { .050f, .075f, .030f }), .03f), QB_SHOE);
    }
    // the body, a shirt, a tie
    float d = pEl(p, { 0, .0f - K.belly * .5f, 1.02f }, { .165f, .125f + K.belly, .20f }); d = pSmin(d, pEl(p, { 0, .015f, 1.27f }, { .190f, .118f, .19f }), .08f); d = pSmin(d, sdCaps(s, { 0, .02f, 1.425f }, { .150f, .02f, 1.400f }, .066f), .05f);
    const float body = d; const int top = K.wears == QW_RUBBER ? QB_PANTS : QB_SHIRT; o.add(d, p.z < .93f ? QB_PANTS : top);
    if (K.wears != QW_RUBBER && K.wears != QW_ARMY) { const float w = .016f + .020f * smooth(1.40f, 1.08f, p.z); o.add(std::max(std::max(body - .010f, s.x - w), std::max(1.06f - p.z, p.y)), QB_TIE); }
    if (coat || K.wears == QW_SUIT) {                         // open in front. A lab coat goes down to the knees
        const float low = coat ? .56f : .86f, gap = coat ? .040f + .075f * smooth(1.05f, .6f, p.z) + .05f * smooth(1.2f, 1.42f, p.z) : p.z < 1.10f ? -.05f : .002f + .095f * smooth(1.10f, 1.40f, p.z), skirt = pEl(p, { 0, .0f, .84f }, { .195f + .03f * fabsf(run), .150f + .05f * fabsf(run), .44f });
        const float all = pSmin(body - .020f, std::max(skirt, p.z - 1.0f), .05f); o.add(std::max(std::max(all, -(all + .022f)), std::max(low - p.z, p.y < 0 ? gap - s.x : -1.f)) * .8f, QB_COAT);
        o.add(rmBlock(p, { -.105f, -.128f - K.belly * .2f, 1.255f }, { .028f, .012f, .018f }, .004f), QB_BADGE);
    }
    if (K.wears == QW_GUARD || K.wears == QW_ARMY) {          // a belt, a vest, a badge
        o.add(std::max(body - .010f, fabsf(p.z - .925f) - .025f), QB_DARK); o.add(std::max(body - .024f, std::max(1.03f - p.z, std::max(p.z - 1.38f, s.x - .155f))) * .8f, QB_RUBBER); for (float z : { 1.10f, 1.19f }) o.add(std::max(body - .032f, std::max(fabsf(p.z - z) - .012f, s.x - .15f)) * .8f, QB_DARK);
        if (K.wears == QW_GUARD) o.add(rmBlock(p, { .085f, -.142f, 1.29f }, { .022f, .012f, .026f }, .006f), QB_BADGE); o.add(rmBlock(p, { .185f, -.01f, .84f }, { .030f, .055f, .085f }, .02f), QB_DARK);
    }
    if (K.wears == QW_RUBBER) {                               // the protective suit: an orange shell, black rubber where it bends, the sign on the chest
        o.add(std::max(body - .008f, fabsf(p.z - 1.055f) - .070f) * .9f, QB_RUBBER); o.add(std::max(body - .020f, fabsf(p.z - .925f) - .022f) * .9f, QB_DARK); o.add(pEl(s, { .195f, .02f, 1.415f }, { .085f, .085f, .070f }), QB_PANTS); o.add(std::max(body - .020f, hypotf(p.x, p.z - 1.275f) - .066f + (p.y > 0 ? 9.f : 0.f)) * .8f, QB_SIGN);
        for (int i = 0; i < 2; i++) { const float e = i ? 1.f : -1.f, go = run * e; o.add(len(p - V3{ e * .105f, -.045f - .26f * std::max(0.f, go) + .10f * std::max(0.f, -go), .49f + .06f * std::max(0.f, go) }) - .062f, QB_RUBBER); }
    }
    // arms. The one with the folder or the crowbar is bent
    for (int i = 0; i < 2; i++) {
        const float e = i ? 1.f : -1.f, go = -run * e; const bool holds = !i && (K.wears == QW_ARMY || K.wears == QW_RUBBER), gropes = K.hair == QA_GUEST; const V3 a = { e * .205f, .02f, 1.395f }, b = laughs && i ? V3{ .43f, -.02f, 1.33f } : gropes ? V3{ e * .245f, -.17f, 1.27f } : step ? V3{ e * .255f, .02f - .13f * go, 1.13f } : V3{ e * .250f, .05f, 1.12f }, c = laughs && i ? V3{ .40f, -.10f, 1.58f } : gropes ? V3{ e * .170f, -.40f, 1.34f - .10f * i } : step ? V3{ e * .20f, -.10f - .20f * go, 1.12f + .10f * go } : holds ? V3{ e * .19f, -.17f, 1.05f } : V3{ e * .262f, -.02f, .875f };
        const float puff = coat || K.wears == QW_SUIT ? .012f : 0; o.add(pSmin(rmTube(p, a, b, .058f + puff, .046f + puff), rmTube(p, b, c, .046f + puff, .036f + puff), .02f), coat || K.wears == QW_SUIT ? QB_COAT : top);
        const V3 w = norm(c - b), h = c + w * .055f; float g = pEl(p, h, { .032f, .036f, .042f }); g = pSmin(g, sdCaps(p, h + w * .02f, h + w * .075f, .022f), .02f); g = pSmin(g, sdCaps(p, h + V3{ -e * .02f, -.01f, .0f }, h + V3{ -e * .034f, -.030f, 0 } + w * .025f, .012f), .01f); o.add(g, K.wears == QW_RUBBER || K.wears == QW_ARMY ? QB_DARK : QB_SKIN); if (K.wears == QW_RUBBER) o.add(rmTube(p, a + V3{ 0, 0, -.06f }, b, .064f, .054f), QB_RUBBER);
        if (laughs && i) {   // the bomb, with a fuse. Four fingers come from behind it and bend over its top, the thumb is on the side of his head
            const V3 b0 = h + w * .070f + V3{ 0, -.056f, 0 }; o.add(len(p - b0) - .042f, QB_DARK); o.add(sdCaps(p, b0, b0 + V3{ -.052f, -.012f, .058f }, .007f), QB_CLAW);
            for (int n = 0; n < 4; n++) { const float x = -.026f + .0215f * n, top_ = n == 0 || n == 3 ? .040f : .048f; const V3 k0 = h + w * .050f + V3{ x, -.004f, 0 }, k1 = b0 + V3{ x, .034f, top_ }, k2 = b0 + V3{ x * .95f, -.012f, top_ + .008f }, k3 = b0 + V3{ x * .85f, -.040f, top_ - .020f }; o.add(std::min(std::min(sdCaps(p, k0, k1, .0115f), sdCaps(p, k1, k2, .0110f)), sdCaps(p, k2, k3, .0100f)), QB_SKIN); }
            const V3 t1 = b0 + V3{ -.050f, .002f, -.020f }; o.add(std::min(sdCaps(p, h + V3{ -.024f, -.012f, .010f }, t1, .0125f), sdCaps(p, t1, b0 + V3{ -.036f, -.036f, -.002f }, .0110f)), QB_SKIN);
        }
        if (!i && K.wears == QW_SUIT) { const V3 q = p - h; o.add(rmBlock(q, { 0, .01f, -.225f }, { .040f, .205f, .135f }, .012f), QB_CASE); o.add(std::max(hypotf(hypotf(q.y - .01f, (q.z + .090f) * 1.1f) - .055f, q.x) - .011f, -.10f - q.z), QB_CASE); for (float y : { -.11f, .13f }) o.add(rmBlock(q, { 0, y, -.115f }, { .044f, .018f, .022f }, .004f), QB_BADGE); }
        if (holds && K.wears == QW_ARMY) o.add(rmBlock(p, h + V3{ .075f, -.012f, .075f }, { .110f, .012f, .145f }, .004f), QB_FOLDER);
        if (holds && K.wears == QW_RUBBER) { const V3 t = h + V3{ -.02f, -.10f, .38f }, l = h + V3{ .006f, .03f, -.14f }; o.add(sdCaps(p, l, t, .019f), QB_RED); o.add(pSmin(sdCaps(p, t, t + V3{ -.004f, -.055f, .050f }, .019f), rmTube(p, t + V3{ -.004f, -.055f, .050f }, t + V3{ -.01f, -.155f, .010f }, .019f, .009f), .015f), QB_METAL); }   // the crowbar
    }
    // neck and head
    const V3 q = (p - V3{ 0, -.015f, 1.615f }) * (1 / .115f), m = { fabsf(q.x), q.y, q.z }; const float S = .115f; o.add(sdCaps(p, { 0, .02f, 1.42f }, { 0, .0f, 1.54f }, .052f), QB_SKIN); if (len(q) > 2.6f) { o.add((len(q) - 2.2f) * S, QB_SKIN); o.o.d *= k; return o.o; }
    float h = pEl(q, { 0, .10f, .22f }, { .72f, .84f, .82f }); h = pSmin(h, pEl(q, { 0, -.16f, -.46f }, { .54f, .60f, .52f }), .25f); h = pSmin(h, rmTube(q, { 0, -.74f, .12f }, { 0, -.98f, -.16f }, .10f, .15f), .09f); h = pSmin(h, pEl(m, { .74f, .10f, .02f }, { .09f, .16f, .23f }), .05f); o.add(h * S, QB_SKIN);
    for (float x : { -.27f, .27f }) { o.add(pEl(q, { x, -.63f, .13f }, { .13f, .10f, .085f }) * S, QB_EYE); o.add((len(q - V3{ x, -.725f, .13f }) - .050f) * S, QB_DARK); o.add(sdCaps(q, { x * .5f, -.76f, .33f }, { x * 1.5f, -.67f, .32f }, .045f) * S, QB_HAIR); }
    o.add(sdCaps(m, { 0, -.765f, -.50f }, { .18f, -.715f, -.50f }, .036f) * S, QB_MOUTH);
    if (laughs) { o.add(pEl(q, { 0, -.735f, -.53f }, { .22f, .11f, .17f }) * S, QB_MOUTH); o.add(sdCaps(m, { 0, -.835f, -.415f }, { .13f, -.80f, -.42f }, .036f) * S, QB_EYE); }   // wide open, with teeth
    if (K.glasses) for (float x : { -.28f, .28f }) { const V3 e = q - V3{ x, -.80f, .13f }; o.add((hypotf(hypotf(e.x, e.z) - .22f, e.y) - .038f) * S, QB_FRAME); o.add(sdCaps(m, { .50f, -.78f, .14f }, { .74f, .06f, .14f }, .03f) * S, QB_FRAME); }
    if (K.glasses) o.add(sdCaps(q, { -.07f, -.84f, .15f }, { .07f, -.84f, .15f }, .03f) * S, QB_FRAME);
    if (K.mustache) o.add(sdCaps(m, { .04f, -.80f, -.34f }, { .26f, -.70f, -.42f }, .075f) * S, QB_HAIR);
    if (K.wears == QW_RUBBER) o.add(pSmin(pEl(q, { 0, -.46f, -.80f }, { .36f, .30f, .22f }), sdCaps(m, { .30f, -.70f, -.44f }, { .30f, -.58f, -.74f }, .075f), .08f) * S, QB_HAIR);   // a small beard
    if (K.wears == QW_ARMY) { for (float x : { -.27f, .27f }) o.add(pEl(q, { x, -.76f, .13f }, { .19f, .10f, .15f }) * S, QB_SIGN); o.add(rmTube(q, { 0, -.70f, -.34f }, { 0, -1.02f, -.46f }, .24f, .19f) * S, QB_RUBBER); }   // a gas mask
    const float cap = pEl(q, { 0, .16f, .26f }, { .80f, .92f, .86f });
    switch (K.hair) {
    case QA_BALD: o.add(std::max(std::max(pEl(q, { 0, .22f, .06f }, { .84f, .84f, .62f }), q.z - .46f), std::max(-.12f - q.y, -.36f - q.z)) * S * .9f, QB_HAIR); break;
    case QA_BUN: o.add(std::max(cap, .16f - q.z - q.y * .9f) * S * .75f, QB_HAIR); o.add((len(q - V3{ 0, .92f, .72f }) - .34f) * S, QB_HAIR); break;
    case QA_CURLY: o.add((std::max(cap - .10f, .16f - q.z - q.y * .9f) + .05f * sinf(q.x * 11) * sinf(q.y * 11) * sinf(q.z * 11)) * S * .7f, QB_HAIR); break;
    case QA_FLAT: o.add(std::max(cap, .20f + (K.wears == QW_SUIT ? .10f + .34f * smooth(.10f, .34f, m.x) * smooth(.74f, .55f, m.x) : 0.f) - q.z - q.y * .9f) * S * .7f, QB_HAIR); break;   // the man with the briefcase has less of it at the temples
    case QA_GUEST: qlCrab(o, (q - V3{ 0, .02f, .52f }) * (1 / .95f), S * .95f, false); break;
    case QA_CAP: {                                            // a helmet, and its strap
        o.add(std::max(pEl(q, { 0, .10f, .34f }, { .98f, 1.10f, .92f }), .36f - q.z - .42f * std::max(0.f, q.y)) * S * .85f, K.wears == QW_ARMY ? QB_PANTS : QB_RUBBER); o.add(std::max(std::max(pEl(q, { 0, .10f, .34f }, { 1.03f, 1.16f, .96f }), fabsf(q.z - .40f + .42f * std::max(0.f, q.y)) - .045f), -.55f - q.z) * S * .8f, QB_DARK); o.add(sdCaps(m, { .80f, .02f, .30f }, { .30f, -.30f, -.96f }, .045f) * S, QB_DARK); o.add(std::max(std::max(cap - .02f, q.z - .46f), std::max(-.05f - q.y, -.30f - q.z)) * S * .8f, QB_HAIR); break; }
    }
    o.o.d *= k; (void)who; return o.o;
}

// Kevin, from Accounting. He walks bent over, on two legs with a knee too many. One large red eye, a few small ones, a third arm in the
// middle of the chest, a green collar, a tie, a badge, and a paper cup
static PHit qlKevin(int step, V3 p) {
    RmForm o; const float w = step == 0 ? 0.f : step == 1 ? 1.f : -1.f; p.z -= step ? .04f : 0; const V3 m = { fabsf(p.x), p.y, p.z };
    float d = pEl(p, { 0, .09f, .76f }, { .135f, .120f, .15f }); d = pSmin(d, pEl(p, { 0, .06f, 1.05f }, { .195f, .160f, .21f }), .10f); d = pSmin(d, pEl(p, { 0, .10f, 1.24f }, { .170f, .150f, .13f }), .07f); d += .010f * sinf(p.z * 62) * smooth(.02f, .0f, p.y) * smooth(1.12f, 1.0f, p.z) * smooth(.80f, .88f, p.z);   // ribs
    for (int i = 0; i < 2; i++) { const float e = i ? 1.f : -1.f, go = e * w, f = std::max(0.f, go), b = std::max(0.f, -go); const V3 hip = { e * .085f, .07f, .72f }, kn = { e * .150f, -.12f - .16f * f + .10f * b, .47f + .05f * f }, hk = { e * .125f, .12f - .24f * f + .20f * b, .24f + .10f * b }, ft = { e * .140f, -.01f - .24f * f + .26f * b, .05f + .12f * b }; d = pSmin(d, pSmin(rmTube(p, hip, kn, .088f, .056f), pSmin(rmTube(p, kn, hk, .056f, .036f), rmTube(p, hk, ft, .036f, .040f), .02f), .02f), .05f); d = pSmin(d, pEl(p, ft + V3{ 0, -.035f, -.020f }, { .052f, .080f, .032f }), .03f); }
    // the head hangs forward on a long neck. Below it: small teeth
    const V3 H = { 0, -.215f, 1.355f }; d = pSmin(d, rmTube(p, { 0, .02f, 1.24f }, H + V3{ 0, .05f, 0 }, .085f, .085f), .05f); d = pSmin(d, pEl(p, H, { .122f, .140f, .115f }), .04f); d = pSmin(d, pEl(p, H + V3{ 0, -.075f, -.060f }, { .078f, .070f, .050f }), .03f); d = scSmax(d, -(len(p - H - V3{ 0, -.135f, .030f }) - .050f), .015f);
    // three arms: one holds the cup, one waves, the small one does the paperwork
    const V3 e1 = { -.37f, -.02f, .86f }, h1 = { -.27f, -.28f, .90f }, e2 = { .39f, .02f, .98f }, h2 = { .43f, -.08f, 1.24f }; d = pSmin(d, pSmin(rmTube(p, { -.17f, .05f, 1.18f }, e1, .056f, .036f), rmTube(p, e1, h1, .040f, .030f), .02f), .04f); d = pSmin(d, pSmin(rmTube(p, { .17f, .05f, 1.18f }, e2, .056f, .036f), rmTube(p, e2, h2, .040f, .030f), .02f), .04f);
    const V3 e3 = { .115f, -.21f, .93f }, h3 = { .100f, -.31f, 1.02f }; d = pSmin(d, pSmin(rmTube(p, { .070f, -.07f, 1.03f }, e3, .034f, .024f), rmTube(p, e3, h3, .024f, .020f), .01f), .02f); for (int i = -1; i <= 1; i += 2) d = pSmin(d, rmTube(p, h3, h3 + V3{ i * .024f, -.045f, .030f }, .014f, .007f), .01f);
    for (int i = -1; i <= 1; i++) d = pSmin(d, rmTube(p, h2, h2 + V3{ i * .055f, -.01f, .095f - .02f * abs(i) }, .024f, .015f), .015f);
    for (int i = -1; i <= 1; i++) d = pSmin(d, sdCaps(p, h1 + V3{ 0, 0, i * .034f }, h1 + V3{ .055f, -.062f, i * .034f }, .016f), .012f);   // around the cup
    d += .006f * sinf(p.x * 34) * sinf(p.y * 31) * sinf(p.z * 29); o.add(d * .8f, QB_ALIEN);
    { const V3 c = H + V3{ 0, -.110f, .030f }; o.add(len(p - c) - .046f, QB_ALIENEYE); o.add(len(p - c - V3{ 0, -.036f, 0 }) - .017f, QB_DARK); } for (V3 c : { V3{ .062f, -.100f, .070f }, V3{ .082f, -.080f, .020f } }) o.add(len(m - H - c) - .017f, QB_ALIENEYE); o.add(len(p - H - V3{ 0, -.095f, .092f }) - .017f, QB_ALIENEYE);
    o.add(pEl(p, H + V3{ 0, -.132f, -.062f }, { .052f, .018f, .017f }), QB_MOUTH); for (int i = 0; i < 4; i++) o.add(rmTube(m, H + V3{ .010f + .022f * (i & 1), -.147f, i < 2 ? -.046f : -.079f }, H + V3{ .010f + .022f * (i & 1), -.150f, i < 2 ? -.063f : -.064f }, .007f, .002f), QB_CLAW);
    { const V3 c = { 0, -.075f, 1.285f }, ax = norm(V3{ 0, -.80f, .45f }), q = p - c; const float along = dot(q, ax), r = len(q - ax * along); o.add((hypotf(r - .100f, along * .7f) - .022f) * .9f, QB_COLLAR); } o.add(rmTube(p, h1 + (e1 - h1) * .22f, h1 + (e1 - h1) * .42f, .043f, .045f), QB_COLLAR); o.add(rmTube(p, h2 + (e2 - h2) * .22f, h2 + (e2 - h2) * .42f, .043f, .045f), QB_COLLAR);
    { const float t = 1.225f - p.z, y = p.y + .150f - .045f * smooth(.0f, .30f, t); o.add(std::max(std::max(fabsf(y) - .010f, fabsf(p.x) - .018f - .028f * smooth(.03f, .28f, t)), std::max(-t, t - .40f + fabsf(p.x) * .7f)) * .6f, QB_TIE); }
    o.add(rmBlock(p, { -.105f, -.095f, 1.08f }, { .036f, .016f, .026f }, .004f), QB_BADGE);
    { const V3 c = h1 + V3{ .036f, -.040f, 0 }; const V3 q = p - c; o.add(slab(hypotf(q.x, q.y) - .034f - .12f * q.z, q.z, .055f, .004f) * .95f, QB_EYE); }
    return o.o;
}
static PHit qlAnybody(int who, int step, V3 p) { if (who == QC_CRAB) { RmForm o; p.z -= .125f + (step ? .05f : 0); if (step == 2) { const float c = .94f, s = .34f; p = { p.x, p.y * c - p.z * s, p.z * c + p.y * s }; } qlCrab(o, p * (1 / .165f), .165f, true); return o.o; } return who == QC_KEVIN ? qlKevin(step, p) :qlPerson(QL_CAST[who], who, step, p); }
static HvSkin qlPeopleSkin(int who, int m, V3 p, V3 n) {
    static const QlLook KEV = { 1.5f, 0, 0, 0, 0x8CA030, 0, 0, 0xC03060, 0, false, false }; const QlLook& K = who >= QC_KEVIN ? KEV : QL_CAST[who]; const float g = bNoise(p.x * 24, p.z * 24 + p.y * 9, 510); (void)n; const bool army = K.wears == QW_ARMY; const float spot = army ? pfbm(p.x * 5 + 40, p.z * 5 + p.y * 3 + 40, 4096, 4096, 512, 3) : 0;
    if (army && (m == QB_SHIRT || m == QB_PANTS)) return { hex(spot > .58f ? 0x383C2C : spot > .47f ? 0x7C7C5C : spot > .38f ? 0xA8A080 : 0x585C40), 6, .03f, 0 };
    switch (m) {
    case QB_CASE: return { mulc(hex(0x54341C), .85f + .3f * g), 24, .3f, 0 }; case QB_RED: return { g > .74f ? hex(0x787068) : hex(0xC01C18), 26, .45f, 0 }; case QB_RUBBER: return { mulc(hex(army || K.wears == QW_GUARD ? 0x343C48 : 0x2C2C34), fractf(p.z * 34) < .25f && !army ? .75f : 1.f), 14, .25f, 0 };
    case QB_SIGN: { if (army) return { hex(0x506878), 34, .9f, .1f }; const float k = K.tall / 1.76f; const int s = qlLambda(p.x / (.062f * k), (p.z / k - 1.275f) / .062f); return { hex(s ? 0xFFC850 : 0x281C14), 24, .3f, s ? .5f : 0.f }; }
    case QB_CRAB: return { mixc(mixc(hex(0xB08858), hex(0xE0BC88), smooth(.3f, .7f, g)), hex(0xC86858), .5f * smooth(.62f, .85f, bNoise(p.x * 40 + 5, p.y * 40 + p.z * 20, 513))), 24, .30f, .05f }; case QB_CLAW: return { hex(0xE8DCB4), 26, .4f, .05f }; case QB_COLLAR: return { hex(0x30A048), 30, .7f, .12f };
    case QB_SKIN: return { mixc(hex(K.skin), mulc(hex(K.skin), .85f), g * .6f), 12, .10f, .03f }; case QB_HAIR: return { mulc(hex(K.hairs), .75f + .4f * bNoise(p.x * 90, p.z * 60, 511)), 12, .15f, 0 };
    case QB_EYE: return { hex(0xFFFFFF), 30, .3f, .25f }; case QB_DARK: return { hex(0x1C1C24), 24, .35f, 0 }; case QB_FRAME: return { hex(0x302820), 30, .5f, 0 };
    case QB_COAT: return { mulc(hex(K.wears == QW_SUIT ? 0x304880 : 0xF0F0EA), .9f + .12f * g), 6, .04f, .04f }; case QB_SHIRT: return { hex(K.shirt), 6, .04f, 0 }; case QB_TIE: return { hex(K.tie), 12, .12f, .05f };
    case QB_PANTS: return { mulc(hex(K.pants), .85f + .2f * g), K.wears == QW_RUBBER ? 26.f : 6.f, K.wears == QW_RUBBER ? .5f : .03f, 0 }; case QB_SHOE: return { hex(0x20180F), 26, .4f, 0 };
    case QB_BADGE: return { fabsf(fractf(p.z * 60) - .5f) < .2f ? hex(0x5070A0) : hex(0xF8F8F0), 10, .1f, .15f }; case QB_METAL: return { hex(0xC0C4CC), 34, .9f, 0 }; case QB_FOLDER: return { hex(0xC8A060), 6, .05f, .05f }; case QB_MOUTH: return { hex(0x703028), 14, .1f, 0 };
    case QB_ALIEN: return { mixc(mixc(hex(0x5C6830), hex(0x9CA058), smooth(.35f, .7f, g)), hex(0xC8A078), .6f * smooth(.05f, -.12f, p.y) * smooth(.18f, .04f, fabsf(p.x)) * smooth(1.2f, .9f, p.z)), 26, .4f, .04f }; case QB_ALIENEYE: return { hex(0xF02818), 40, .8f, .45f };
    default: return { hex(0xFF00FF), 4, 0, 0 };
    }
}
static HvSpr qlPeoplePicture(int who, int step, int dir, int n) {   // dir: from how many eighths of a turn to the side one looks, 0 is from the front
    const float a = dir * PI_ / 4; return hvSprite(n, [who, step](V3 p) { return qlAnybody(who, step, p); }, { sinf(a), -cosf(a), .10f }, { 0, 0, 1 }, { 0, 0, .96f }, 2.02f, [who](int m, V3 p, V3 nn) { return qlPeopleSkin(who, m, p, nn); }, 2);
}
