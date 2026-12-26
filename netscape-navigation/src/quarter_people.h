// quarter_people.h - who works at Blue Mesa, for Quarter-Life. They stand at 0, 0 on z = 0 and look along -y. Meters.
// One row in QL_CAST for each of them, except for Kevin, who is built differently.
#pragma once
#include "quarter_hand.h"

enum { QW_COAT, QW_GUARD, QW_SUIT, QW_RUBBER }; enum { QA_BALD, QA_BUN, QA_CURLY, QA_CAP, QA_FLAT };
struct QlLook { float tall, belly; int wears, hair; u32 skin, hairs, shirt, tie, pants; bool glasses, mustache; };
static const QlLook QL_CAST[QC_ALL - 1] = {
    { 1.72f, .035f, QW_COAT, QA_BALD, 0xE8B898, 0xC8C8C0, 0xC8D8E8, 0x802030, 0x504840, true, false },
    { 1.66f, .010f, QW_COAT, QA_BUN, 0xD8A080, 0x807068, 0x58889C, 0x58889C, 0x303848, true, false },
    { 1.80f, .000f, QW_COAT, QA_CURLY, 0x9C6844, 0x201410, 0xE8E0C0, 0x207050, 0x5C5048, false, true },
    { 1.78f, .045f, QW_GUARD, QA_CAP, 0xE0A888, 0x503020, 0x5C7CA8, 0x101828, 0x202838, false, false },
    { 1.86f, -.02f, QW_SUIT, QA_FLAT, 0xD8C8B8, 0x181818, 0xF0F0F0, 0x6C1830, 0x283C68, false, false },
    { 1.80f, .010f, QW_RUBBER, QA_FLAT, 0xE0B090, 0x4C3018, 0xE8C020, 0x303030, 0xE8C020, true, true },
};
enum { QB_SKIN = 240, QB_HAIR, QB_EYE, QB_DARK, QB_FRAME, QB_COAT, QB_SHIRT, QB_TIE, QB_PANTS, QB_SHOE, QB_BADGE, QB_METAL, QB_FOLDER, QB_MOUTH, QB_ALIEN, QB_ALIENEYE, QB_BELLY };

// step: 0 stands, 1 and 2 are the two halves of a run
static PHit qlPerson(const QlLook& K, int who, int step, V3 p) {
    RmForm o; const float k = K.tall / 1.76f; p = p * (1 / k); if (step) { p.z -= .03f; p = { p.x, p.y * .985f + (p.z - .9f) * .17f, p.z }; }   // running, he leans forward
    const V3 s = { fabsf(p.x), p.y, p.z }; const float run = step == 0 ? 0.f : step == 1 ? 1.f : -1.f; const bool coat = K.wears == QW_COAT;
    // legs and shoes
    for (int i = 0; i < 2; i++) {
        const float e = i ? 1.f : -1.f, go = run * e; const V3 hip = { e * .095f, 0, .90f }, knee = { e * .105f, -.02f - .26f * std::max(0.f, go) + .10f * std::max(0.f, -go), .49f + .06f * std::max(0.f, go) }, foot = { e * .110f, .02f - .20f * std::max(0.f, go) + .44f * std::max(0.f, -go), .09f + .16f * std::max(0.f, -go) };
        o.add(pSmin(rmTube(p, hip, knee, .092f, .066f), rmTube(p, knee, foot, .066f, .052f), .02f), QB_PANTS); o.add(pSmin(pEl(p, foot + V3{ 0, -.03f, -.045f }, { .048f, .085f, .042f }), pEl(p, foot + V3{ .004f * e, -.11f, -.060f }, { .050f, .075f, .030f }), .03f), QB_SHOE);
    }
    // the body, a shirt, a tie
    float d = pEl(p, { 0, .0f - K.belly * .5f, 1.02f }, { .165f, .125f + K.belly, .20f }); d = pSmin(d, pEl(p, { 0, .015f, 1.27f }, { .190f, .118f, .19f }), .08f); d = pSmin(d, sdCaps(s, { 0, .02f, 1.425f }, { .150f, .02f, 1.400f }, .066f), .05f);
    const float body = d; const int top = K.wears == QW_RUBBER ? QB_PANTS : QB_SHIRT; o.add(d, top);
    if (K.wears != QW_RUBBER) { const float w = .016f + .020f * smooth(1.40f, 1.08f, p.z); o.add(std::max(std::max(body - .010f, s.x - w), std::max(1.06f - p.z, p.y)), QB_TIE); }
    if (coat || K.wears == QW_SUIT) {                         // open in front. A lab coat goes down to the knees
        const float low = coat ? .56f : .86f, gap = coat ? .040f + .075f * smooth(1.05f, .6f, p.z) + .05f * smooth(1.2f, 1.42f, p.z) : .012f + .085f * smooth(1.15f, 1.40f, p.z), skirt = pEl(p, { 0, .0f, .84f }, { .195f + .03f * fabsf(run), .150f + .05f * fabsf(run), .44f });
        const float all = pSmin(body - .020f, std::max(skirt, p.z - 1.0f), .05f); o.add(std::max(std::max(all, -(all + .022f)), std::max(low - p.z, p.y < 0 ? gap - s.x : -1.f)) * .8f, QB_COAT);
        o.add(rmBlock(p, { -.105f, -.128f - K.belly * .2f, 1.255f }, { .028f, .012f, .018f }, .004f), QB_BADGE);
    }
    if (K.wears == QW_GUARD) { o.add(std::max(body - .008f, fabsf(p.z - .925f) - .025f), QB_DARK); o.add(rmBlock(p, { .09f, -.125f, 1.28f }, { .022f, .010f, .026f }, .006f), QB_BADGE); }
    if (K.wears == QW_RUBBER) { o.add(rmBlock(p, { 0, -.115f, 1.27f }, { .085f, .035f, .075f }, .02f), QB_DARK); o.add(len(p - V3{ 0, -.150f, 1.27f }) - .034f, QB_METAL); for (float z : { .92f, 1.12f }) o.add(std::max(body - .012f, fabsf(p.z - z) - .018f), QB_DARK); }
    // arms. The one with the folder or the wrench is bent
    for (int i = 0; i < 2; i++) {
        const float e = i ? 1.f : -1.f, go = -run * e; const bool holds = !i && (K.wears == QW_SUIT || K.wears == QW_RUBBER); const V3 a = { e * .205f, .02f, 1.395f }, b = step ? V3{ e * .255f, .02f - .13f * go, 1.13f } : V3{ e * .250f, .05f, 1.12f }, c = step ? V3{ e * .20f, -.10f - .20f * go, 1.12f + .10f * go } : holds ? V3{ e * .19f, -.17f, 1.05f } : V3{ e * .262f, -.02f, .875f };
        const float puff = coat || K.wears == QW_SUIT ? .012f : 0; o.add(pSmin(rmTube(p, a, b, .058f + puff, .046f + puff), rmTube(p, b, c, .046f + puff, .036f + puff), .02f), coat || K.wears == QW_SUIT ? QB_COAT : top);
        const V3 w = norm(c - b), h = c + w * .055f; float g = pEl(p, h, { .032f, .036f, .042f }); g = pSmin(g, sdCaps(p, h + w * .02f, h + w * .075f, .022f), .02f); g = pSmin(g, sdCaps(p, h + V3{ -e * .02f, -.01f, .0f }, h + V3{ -e * .034f, -.030f, 0 } + w * .025f, .012f), .01f); o.add(g, K.wears == QW_RUBBER ? QB_DARK : QB_SKIN);
        if (holds && K.wears == QW_SUIT) o.add(rmBlock(p, h + V3{ .075f, -.012f, .075f }, { .110f, .012f, .145f }, .004f), QB_FOLDER);
        if (holds && K.wears == QW_RUBBER) { const V3 t = h + V3{ -.02f, -.24f, .17f }; o.add(sdCaps(p, h + V3{ .006f, .07f, -.05f }, t, .016f), QB_METAL); const V3 q = p - t; o.add(std::max(hypotf(hypotf(q.y, q.z) - .040f, q.x) - .017f, -(q.y * .8f - q.z * .55f + .046f)), QB_METAL); }
    }
    // neck and head
    const V3 q = (p - V3{ 0, -.015f, 1.615f }) * (1 / .115f), m = { fabsf(q.x), q.y, q.z }; const float S = .115f; o.add(sdCaps(p, { 0, .02f, 1.42f }, { 0, .0f, 1.54f }, .052f), QB_SKIN); if (len(q) > 2.6f) { o.add((len(q) - 2.2f) * S, QB_SKIN); o.o.d *= k; return o.o; }
    float h = pEl(q, { 0, .10f, .22f }, { .72f, .84f, .82f }); h = pSmin(h, pEl(q, { 0, -.16f, -.46f }, { .54f, .60f, .52f }), .25f); h = pSmin(h, rmTube(q, { 0, -.74f, .12f }, { 0, -.98f, -.16f }, .10f, .15f), .09f); h = pSmin(h, pEl(m, { .74f, .10f, .02f }, { .09f, .16f, .23f }), .05f); o.add(h * S, QB_SKIN);
    for (float x : { -.27f, .27f }) { o.add(pEl(q, { x, -.63f, .13f }, { .13f, .10f, .085f }) * S, QB_EYE); o.add((len(q - V3{ x, -.725f, .13f }) - .050f) * S, QB_DARK); o.add(sdCaps(q, { x * .5f, -.76f, .33f }, { x * 1.5f, -.67f, .32f }, .045f) * S, QB_HAIR); }
    o.add(sdCaps(m, { 0, -.735f, -.50f }, { .20f, -.68f, -.49f }, .040f) * S, QB_MOUTH);
    if (K.glasses) for (float x : { -.28f, .28f }) { const V3 e = q - V3{ x, -.80f, .13f }; o.add((hypotf(hypotf(e.x, e.z) - .22f, e.y) - .038f) * S, QB_FRAME); o.add(sdCaps(m, { .50f, -.78f, .14f }, { .74f, .06f, .14f }, .03f) * S, QB_FRAME); }
    if (K.glasses) o.add(sdCaps(q, { -.07f, -.84f, .15f }, { .07f, -.84f, .15f }, .03f) * S, QB_FRAME);
    if (K.mustache) o.add(sdCaps(m, { .04f, -.80f, -.34f }, { .26f, -.70f, -.42f }, .075f) * S, QB_HAIR);
    const float cap = pEl(q, { 0, .16f, .26f }, { .80f, .92f, .86f });
    switch (K.hair) {
    case QA_BALD: o.add(std::max(std::max(pEl(q, { 0, .22f, .06f }, { .84f, .84f, .62f }), q.z - .46f), std::max(-.12f - q.y, -.36f - q.z)) * S * .9f, QB_HAIR); break;
    case QA_BUN: o.add(std::max(cap, .16f - q.z - q.y * .9f) * S * .75f, QB_HAIR); o.add((len(q - V3{ 0, .92f, .72f }) - .34f) * S, QB_HAIR); break;
    case QA_CURLY: o.add((std::max(cap - .10f, .16f - q.z - q.y * .9f) + .05f * sinf(q.x * 11) * sinf(q.y * 11) * sinf(q.z * 11)) * S * .7f, QB_HAIR); break;
    case QA_FLAT: o.add(std::max(cap, .20f - q.z - q.y * .9f) * S * .75f, QB_HAIR); break;
    case QA_CAP: o.add(std::max(pEl(q, { 0, .10f, .44f }, { .84f, .92f, .66f }), .46f - q.z) * S * .9f, QB_DARK); o.add(rmFlat(rmFlat(q.x, q.y + .86f, .50f, .34f, .3f), q.z - .50f + .12f * (q.y + .86f), .02f, .045f, .03f) * S * .8f, QB_DARK); o.add(std::max(std::max(cap - .02f, q.z - .46f), std::max(-.05f - q.y, -.30f - q.z)) * S * .8f, QB_HAIR); o.add((len(q - V3{ 0, -.76f, .74f }) - .10f) * S, QB_BADGE); break;
    }
    o.o.d *= k; (void)who; return o.o;
}

// Kevin, from Accounting. A wet pear on three legs, three eyes on top of each other, a tie, a badge, and a paper cup
static PHit qlKevin(int step, V3 p) {
    RmForm o; const float w = step == 0 ? 0.f : step == 1 ? 1.f : -1.f; p.z -= step ? .04f : 0; float d = pEl(p, { 0, .02f, .66f }, { .27f, .25f, .36f }); d = pSmin(d, pEl(p, { 0, -.01f, 1.06f }, { .17f, .165f, .30f }), .14f); d = pSmin(d, pEl(p, { 0, -.02f, 1.36f }, { .155f, .15f, .17f }), .06f);
    for (int i = 0; i < 3; i++) { const float a = -PI_ / 2 + i * TAU / 3 + PI_ / 3, go = (i == 1 ? -1.f : 1.f) * w; const V3 f = { .27f * cosf(a), .27f * sinf(a) - .16f * go, .05f + .07f * std::max(0.f, go) }, kn = { .25f * cosf(a), .25f * sinf(a) - .08f * go, .28f }; d = pSmin(d, pSmin(rmTube(p, { .13f * cosf(a), .13f * sinf(a), .48f }, kn, .085f, .060f), rmTube(p, kn, f, .060f, .046f), .03f), .05f); d = pSmin(d, pEl(p, f + V3{ .02f * cosf(a), -.03f, -.022f }, { .075f, .085f, .030f }), .03f); }
    // two arms: one holds the cup, one waves
    const V3 e1 = { -.33f, -.06f, .82f }, h1 = { -.25f, -.26f, .88f }, e2 = { .36f, -.02f, .92f }, h2 = { .40f, -.08f, 1.16f }; d = pSmin(d, pSmin(rmTube(p, { -.17f, 0, .98f }, e1, .050f, .038f), rmTube(p, e1, h1, .038f, .032f), .02f), .04f); d = pSmin(d, pSmin(rmTube(p, { .17f, 0, .98f }, e2, .050f, .038f), rmTube(p, e2, h2, .038f, .032f), .02f), .04f);
    for (int i = -1; i <= 1; i++) d = pSmin(d, rmTube(p, h2, h2 + V3{ i * .055f, -.01f, .095f - .02f * abs(i) }, .024f, .015f), .015f);
    for (int i = -1; i <= 1; i++) d = pSmin(d, sdCaps(p, h1 + V3{ 0, 0, i * .034f }, h1 + V3{ .055f, -.062f, i * .034f }, .016f), .012f);   // around the cup
    d += .006f * sinf(p.x * 34) * sinf(p.y * 31) * sinf(p.z * 29); o.add(d * .8f, QB_ALIEN);
    for (int i = 0; i < 3; i++) { const V3 c = { 0, -.150f + .012f * (i == 0), 1.27f + i * .085f }; const float r = i == 1 ? .046f : .037f; o.add(len(p - c) - r, QB_ALIENEYE); o.add(len(p - c - V3{ 0, -r * .82f, 0 }) - r * .42f, QB_DARK); }
    o.add(sdCaps({ fabsf(p.x), p.y, p.z }, { 0, -.170f, 1.155f }, { .075f, -.150f, 1.175f }, .012f), QB_MOUTH);
    { const float y = p.y + .165f + .115f * smooth(1.08f, .74f, p.z), t = 1.085f - p.z; o.add(std::max(std::max(fabsf(y) - .012f, fabsf(p.x) - .018f - .030f * smooth(.03f, .28f, t)), std::max(-t, t - .34f + fabsf(p.x) * .7f)) * .6f, QB_TIE); o.add(std::max(pEl(p, { 0, -.01f, 1.06f }, { .178f, .173f, .31f }), fabsf(p.z - 1.09f) - .013f), QB_TIE); }
    o.add(rmBlock(p, { .125f, -.205f, .83f }, { .040f, .016f, .028f }, .004f), QB_BADGE);
    { const V3 c = h1 + V3{ .036f, -.040f, 0 }; const V3 q = p - c; o.add(slab(hypotf(q.x, q.y) - .034f - .12f * q.z, q.z, .055f, .004f) * .95f, QB_EYE); }
    return o.o;
}
static PHit qlAnybody(int who, int step, V3 p) { return who == QC_KEVIN ? qlKevin(step, p) : qlPerson(QL_CAST[who], who, step, p); }
static HvSkin qlPeopleSkin(int who, int m, V3 p, V3 n) {
    static const QlLook KEV = { 1.5f, 0, 0, 0, 0x8CA030, 0, 0, 0xC03060, 0, false, false }; const QlLook& K = who == QC_KEVIN ? KEV : QL_CAST[who]; const float g = bNoise(p.x * 24, p.z * 24 + p.y * 9, 510); (void)n;
    switch (m) {
    case QB_SKIN: return { mixc(hex(K.skin), mulc(hex(K.skin), .85f), g * .6f), 12, .10f, .03f }; case QB_HAIR: return { mulc(hex(K.hairs), .75f + .4f * bNoise(p.x * 90, p.z * 60, 511)), 12, .15f, 0 };
    case QB_EYE: return { hex(0xFFFFFF), 30, .3f, .25f }; case QB_DARK: return { hex(0x1C1C24), 24, .35f, 0 }; case QB_FRAME: return { hex(0x302820), 30, .5f, 0 };
    case QB_COAT: return { mulc(hex(K.wears == QW_SUIT ? 0x304880 : 0xF0F0EA), .9f + .12f * g), 6, .04f, .04f }; case QB_SHIRT: return { hex(K.shirt), 6, .04f, 0 }; case QB_TIE: return { hex(K.tie), 12, .12f, .05f };
    case QB_PANTS: return { mulc(hex(K.pants), .85f + .2f * g), K.wears == QW_RUBBER ? 26.f : 6.f, K.wears == QW_RUBBER ? .5f : .03f, 0 }; case QB_SHOE: return { hex(0x20180F), 26, .4f, 0 };
    case QB_BADGE: return { fabsf(fractf(p.z * 60) - .5f) < .2f ? hex(0x5070A0) : hex(0xF8F8F0), 10, .1f, .15f }; case QB_METAL: return { hex(0xC0C4CC), 34, .9f, 0 }; case QB_FOLDER: return { hex(0xC8A060), 6, .05f, .05f }; case QB_MOUTH: return { hex(0x703028), 14, .1f, 0 };
    case QB_ALIEN: return { mixc(mixc(hex(0x6C8020), hex(0xB8C048), smooth(.35f, .7f, g)), hex(0xE8C880), .7f * smooth(.10f, -.20f, p.y) * smooth(.22f, .05f, fabsf(p.x)) * smooth(1.05f, .7f, p.z)), 30, .5f, .04f }; case QB_ALIENEYE: return { hex(0xFFE060), 40, .6f, .3f };
    default: return { hex(0xFF00FF), 4, 0, 0 };
    }
}
static HvSpr qlPeoplePicture(int who, int step, int dir, int n) {   // dir: from how many eighths of a turn to the side one looks, 0 is from the front
    const float a = dir * PI_ / 4; return hvSprite(n, [who, step](V3 p) { return qlAnybody(who, step, p); }, { sinf(a), -cosf(a), .10f }, { 0, 0, 1 }, { 0, 0, .96f }, 2.02f, [who](int m, V3 p, V3 nn) { return qlPeopleSkin(who, m, p, nn); }, 2);
}
