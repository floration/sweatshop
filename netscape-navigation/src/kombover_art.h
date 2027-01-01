// kombover_art.h - what MORTAL KOMBOVER could look like: two pictures for goochie, there is no game yet. Only the self test includes this.
// goochie: "that doesn't match what mortal kombat is", so the one that counts is filmed() near the end, kombover_3.png. The first two are older.
// Word kombover in obj\autotest writes test_results\kombover_1.png (the fight) and kombover_2.png (the end of it).
// Everybody is a 3D model that is treated like a person who was filmed in front of a wall in 1992. Meters, z is up, the camera looks along +y.
#pragma once

namespace kb {
enum { SKIN, SHIRT, VEST, BAND, TIE, PANTS, BELT, BUCKLE, SHOE, SOLE, HAIR, EYE, PUPIL, MOUTH, TOOTH, LIP, FRAME, BADGE, CORD, COMB, MUG, BLOW, TUBE, GRIP, CAR, GLASS, DARKCAR, LAMP, CHROME, PLATE };
enum { H_OVER, H_PULLED, H_GONE, H_FULL };                 // the hair: combed over, pulled out to a point, blown away, or somebody who still has some
static const int W = 400, H = 300;

struct Man {                                                // he looks along +x. flip: -1 for the one on the right, as they did it then. [0] is his left side
    V3 at; float flip, yaw, look, nod; V3 pelvis, chest, head, elbow[2], hand[2], dir[2], palm[2], knee[2], foot[2]; bool open[2], wide[2];   // wide: the hand is around something as thick as a pipe

    u32 vest, dark, hairC; int hair; bool glasses, stache, shout, mug, blower; V3 lock, grip; float far_;
    V3 F, S, hf, hl, hu;                                     // where his chest and his head point
    void ready() {
        F = { cosf(yaw), -sinf(yaw), 0 }; S = { sinf(yaw), cosf(yaw), 0 }; hf = norm(V3{ cosf(look), -sinf(look), nod }); hl = norm(hvCross({ 0, 0, 1 }, hf)); hu = hvCross(hf, hl);
        for (int i = 0; i < 2; i++) if (len(dir[i]) < .1f) dir[i] = norm(hand[i] - elbow[i]);
    }
    V3 shoulder(int i) const { return chest + S * (i ? -.185f : .185f) + V3{ 0, 0, .125f }; }
    V3 mine(V3 p) const { const V3 q = p - at; return { q.x * flip, q.y, q.z }; }
    V3 yours(V3 p) const { return V3{ p.x * flip, p.y, p.z } + at; }
    V3 inHead(V3 p) const { const V3 q = p - head; return V3{ dot(q, hl), -dot(q, hf), dot(q, hu) } * (1 / .245f); }

    // his face, in units of a quarter of a meter: -y is the front
    void face_(RmForm& f, V3 p) const {
        const float K = .245f; RmForm o; const V3 m = { fabsf(p.x), p.y, p.z };
        float d = pEl(p, { 0, .04f, .10f }, { .365f, .44f, .41f }); d = pSmin(d, pEl(p, { 0, -.09f, -.20f }, { .275f, .31f, .29f }), .13f); d = pSmin(d, pEl(p, { 0, -.31f, shout ? -.46f : -.41f }, { .12f, .09f, .08f }), .09f);
        d = pSmin(d, pEl(m, { .20f, -.25f, -.04f }, { .09f, .09f, .07f }), .07f); d = -pSmin(-d, pEl(m, { .155f, -.44f, .045f }, { .10f, .09f, .065f }), .05f); d = pSmin(d, pEl(m, { .13f, -.365f, .145f }, { .125f, .055f, .035f }), .04f);
        d = pSmin(d, rmTube(p, { 0, -.38f, .09f }, { 0, -.48f, -.08f }, .035f, .052f), .035f); d = pSmin(d, pEl(m, { .050f, -.43f, -.10f }, { .035f, .045f, .032f }), .025f); d = pSmin(d, pEl(m, { .375f, .06f, .0f }, { .045f, .10f, .13f }), .03f);
        if (shout) d = std::max(d, -pEl(p, { 0, -.40f, -.285f }, { .125f, .14f, .095f })); o.add(d, SKIN); d = sdCaps(p, { 0, .06f, -.3f }, { 0, .12f, -.72f }, .185f); o.add(d, SKIN);
        o.add(pEl(m, { .150f, -.300f, .045f }, { .080f, .070f, .062f }), EYE); o.add(len(m - V3{ .150f, -.352f, .040f }) - .034f, PUPIL);
        for (float x : { -1.f, 1.f }) o.add(sdCaps(p, { x * .055f, -.415f, shout ? .135f : .175f }, { x * .245f, -.345f, shout ? .205f : .150f }, .028f), HAIR);
        if (shout) { o.add(pEl(p, { 0, -.20f, -.29f }, { .13f, .12f, .10f }), MOUTH); o.add(sdBox(p - V3{ 0, -.345f, -.215f }, { .085f, .015f, .018f }) - .006f, TOOTH); o.add(sdBox(p - V3{ 0, -.340f, -.350f }, { .070f, .012f, .012f }) - .006f, TOOTH); }
        else o.add(sdCaps(m, { 0, -.385f, -.245f }, { .10f, -.350f, -.265f }, .018f), LIP);
        if (stache) o.add(pSmin(sdCaps(m, { .02f, -.435f, -.160f }, { .135f, -.375f, -.205f }, .038f), sdCaps(m, { .135f, -.375f, -.205f }, { .15f, -.35f, -.25f }, .026f), .02f), HAIR);
        if (glasses) { const V3 g = m - V3{ .155f, -.425f, .035f }; o.add(std::max(fabsf(rmFlat(g.x, g.z, .125f, .095f, .05f)) - .016f, fabsf(g.y - .25f * g.x * g.x) - .016f), FRAME); o.add(sdCaps(m, { .27f, -.40f, .06f }, { .39f, .04f, .07f }, .016f), FRAME); o.add(sdCaps(p, { -.04f, -.45f, .05f }, { .04f, -.45f, .05f }, .016f), FRAME); }
        // what has stayed: a wreath from ear to ear
        d = std::max(pEl(p, { 0, .07f, .06f }, { .405f, .455f, .34f }), std::max(p.z - .22f + .05f * sinf(p.y * 30), std::max(-.13f - p.z - .5f * std::max(0.f, p.y), -.06f - p.y - .35f * (p.z < .02f)))); o.add(d * .8f, HAIR);
        if (hair == H_FULL) o.add(std::max(pEl(p, { 0, .06f, .15f }, { .42f, .47f, .44f }), .24f + .35f * p.y * (p.y > 0 ? -1 : 0) - p.z), HAIR);
        if (hair == H_OVER) for (int i = 0; i < 9; i++) {   // the strands: up from his left ear, over the top, and glued down above the right one
            const float y = -.24f + .062f * i; V3 a = { .36f, .02f + y * .3f, .20f }; for (int k = 1; k <= 5; k++) { const float u = .62f - k * .30f, v = y * (1 - .15f * k / 5.f); const V3 b = { .385f * sinf(u), v, .10f + .425f * cosf(u) * sqrtf(std::max(.1f, 1 - (v - .04f) * (v - .04f) / .2f)) }; o.add(sdCaps(p, a, b, .022f), HAIR); a = b; }
        }
        f.add(o.o.d * K * .9f, o.o.m);
    }
    void arm(RmForm& f, V3 p, int i) const {
        const V3 a = shoulder(i), e = elbow[i], w = hand[i], D = dir[i], n = norm(palm[i] - D * dot(palm[i], D)), s = hvCross(D, n) * (i ? 1.f : -1.f); const V3 m = a + (e - a) * .78f;
        f.add(pSmin(len(p - a) - .068f, rmTube(p, a, m, .066f, .064f), .02f), SHIRT);
        float d = pSmin(rmTube(p, a, e, .046f, .040f), rmTube(p, e, w, .043f, .027f), .02f); const V3 o = p - w, q = { dot(o, s), dot(o, n), dot(o, D) };
        if (len(q) < .30f) {                                 // four fingers and a thumb
            d = pSmin(d, rmBlock(q, { 0, 0, .045f }, { .041f, .017f, .050f }, .014f), .025f); const bool up = open[i];
            for (int k = 0; k < 4; k++) { const float x = .0300f - k * .0200f, l = k == 0 ? .92f : k == 3 ? .80f : 1; const V3 A = { x, 0, .088f }, B = up ? V3{ x * 1.25f, .006f, .088f + .045f * l } : wide[i] ? V3{ x, .062f, .126f } : V3{ x, .046f, .090f }, C = up ? V3{ x * 1.5f, .020f, .088f + .083f * l } : wide[i] ? V3{ x, .109f, .086f } : V3{ x, .048f, .050f }; d = pSmin(d, std::min(sdCaps(q, A, B, .0112f), sdCaps(q, B, C, .0104f)), .003f); }
            const V3 A = { .032f, .006f, .025f }, B = up ? V3{ .070f, .014f, .060f } : wide[i] ? V3{ .046f, .060f, .010f } : V3{ .050f, .044f, .056f }, C = up ? V3{ .082f, .018f, .095f } : wide[i] ? V3{ .036f, .106f, .038f } : V3{ .012f, .066f, .068f }; d = pSmin(d, std::min(sdCaps(q, A, B, .0140f), sdCaps(q, B, C, .0120f)), .006f);
            if (!i) f.add(std::max(fabsf(len(V3{ q.x, q.y, 0 }) - .030f) - .006f, fabsf(q.z + .012f) - .011f), FRAME);   // a watch
        }
        f.add(d, SKIN); if (mug && i) { const V3 c = p - (w + D * .07f + n * .070f); const float r = hypotf(c.x, c.y); f.add(std::max(std::max(r - .045f, -(std::max(r - .038f, .0f - c.z))), fabsf(c.z) - .055f), MUG); f.add(std::max(r - .040f, fabsf(c.z - .038f) - .004f), SOLE); }
    }
    void leg(RmForm& f, V3 p, int i) const {
        const V3 h = pelvis + S * (i ? -.085f : .085f) + V3{ 0, 0, -.04f }, k = knee[i], a = foot[i] + V3{ 0, 0, .10f }; float d = pSmin(rmTube(p, h, k, .098f, .070f), rmTube(p, k, a, .068f, .066f), .03f);
        d += .004f * sinf(p.z * 46 + p.x * 20) * smooth(.45f, .12f, p.z); f.add(d, PANTS);
        const V3 t = i ? norm(V3{ .75f, -.66f, 0 }) : V3{ .98f, -.17f, 0 }, u = { -t.y, t.x, 0 }, o = p - foot[i], q = { dot(o, t), dot(o, u), o.z };
        f.add(pSmin(pEl(q, { -.01f, 0, .065f }, { .075f, .048f, .055f }), pEl(q, { .11f, 0, .045f }, { .105f, .050f, .036f }), .03f), SHOE); f.add(rmBlock(q, { .07f, 0, .012f }, { .150f, .048f, .013f }, .012f), SOLE);
    }
    PHit map(V3 p) const {
        RmForm f; const V3 c = p - chest, q = { dot(c, S), dot(c, F), c.z }; const V3 b = pelvis + (chest - pelvis) * .45f + F * .045f, v = p - b, w = { dot(v, S), dot(v, F), v.z }, g = p - pelvis, r = { dot(g, S), dot(g, F), g.z };
        float d = pSmin(pEl(q, { 0, 0, .02f }, { .190f, .122f, .190f }), pEl(w, { 0, 0, 0 }, { .178f, .158f, .155f }), .07f); d = pSmin(d, sdCaps(q, { -.13f, 0, .115f }, { .13f, 0, .115f }, .070f), .05f); f.add(d, SHIRT);
        const float neck = q.z - (.02f + 1.35f * fabsf(q.x)), low = r.z - .030f; d = std::max(d - .012f + .0007f * sinf(q.z * 210), std::max(fabsf(q.x) - .165f + .25f * std::max(0.f, q.z - .02f) - 1.2f * std::max(0.f, .02f - q.z), -low)); if (q.y > 0) d = std::max(d, neck * .6f); d = std::max(d, q.z - .165f); f.add(d * .85f, low < .045f || (q.y > 0 && neck > -.022f) ? BAND : VEST);
        f.add(pEl(r, { 0, 0, -.02f }, { .170f, .135f, .115f }), PANTS); f.add(std::max(pEl(r, { 0, .01f, .03f }, { .178f, .150f, .16f }), fabsf(r.z - .015f) - .018f), BELT); f.add(rmBlock(r, { 0, .158f, .015f }, { .024f, .008f, .017f }, .004f), BUCKLE);
        f.add(rmTube(q, { 0, .118f, .105f }, { 0, .138f, .0f }, .015f, .026f), TIE); f.add(len(q - V3{ 0, .112f, .118f }) - .022f, TIE); for (float x : { -1.f, 1.f }) f.add(sdCaps(q, { x * .020f, .100f, .135f }, { x * .065f, .075f, .150f }, .018f), SHIRT);
        if (!blower) { f.add(sdCaps({ fabsf(q.x), q.y, q.z }, { .085f, .065f, .165f }, { .012f, .160f, -.085f }, .0055f), CORD); f.add(rmBlock(q, { 0, .172f, -.125f }, { .030f, .004f, .040f }, .003f), BADGE); }
        for (int i = 0; i < 2; i++) { arm(f, p, i); leg(f, p, i); }
        const V3 h = inHead(p); const float away = (len(h) - .78f) * .245f; if (away > .12f) f.add(away, SKIN); else face_(f, h);
        if (hair == H_PULLED) for (int i = 0; i < 9; i++) {  // all of it, torn off his head and toward the comb
            const V3 a = head + (hl * (.30f - .03f * (i % 3)) + hf * (-.16f + .05f * i) + hu * (.24f + .03f * (i % 3))) * .245f, e = lock + V3{ -.10f + .025f * i, 0, 0 }, m = (a + e) * .5f + V3{ -.035f + .006f * i, 0, .055f - .012f * (i % 4) }; f.add(std::min(sdCaps(p, a, m, .0085f), sdCaps(p, m, e, .0075f)), HAIR);
        }
        if (blower) {
            const V3 o = p - grip; f.add(pSmin(pEl(o, { .03f, 0, -.155f }, { .170f, .095f, .100f }), rmBlock(o, { -.07f, 0, -.17f }, { .085f, .075f, .085f }, .03f), .03f), BLOW); f.add(std::min(std::min(sdCaps(o, { -.10f, 0, 0 }, { .10f, 0, .0f }, .018f), sdCaps(o, { -.10f, 0, 0 }, { -.11f, 0, -.11f }, .018f)), sdCaps(o, { .10f, 0, 0 }, { .12f, 0, -.10f }, .018f)), GRIP);
            f.add(rmTube(o, { .14f, 0, -.145f }, { .74f, 0, .070f }, .041f, .037f), TUBE); f.add(rmTube(o, { .72f, 0, .063f }, { .86f, 0, .113f }, .040f, .058f), GRIP); f.add(hypotf(hypotf(o.x - .03f, o.z + .155f) - .05f, o.y + .090f) - .008f, GRIP);
        }
        return f.o;
    }
    HvSkin skin(int m, V3 p) const {
        const float g = bNoise(p.x * 40, p.z * 40 + p.y * 30, 601); const V3 c = p - chest;
        switch (m) {
        case SKIN: { const V3 h = inHead(p); C4 k = mixc(hex(0xE8A880), hex(0xC87C58), .35f * g); if (len(h) < .8f) { k = mixc(k, hex(0xD86050), .45f * smooth(.16f, .03f, len(V3{ fabsf(h.x) - .22f, h.y + .28f, h.z + .09f })) + .4f * smooth(.09f, .02f, len(h - V3{ 0, -.49f, -.09f }))); const float beard = smooth(-.14f, -.26f, h.z) * smooth(.20f, -.02f, h.y) * (h.z > -.50f); k = mixc(k, hex(0x6C5850), .38f * beard); return { k, 26, h.z > .25f ? .55f : .14f, 0 }; } return { k, 12, .10f, 0 }; }
        case SHIRT: return { mixc(hex(0xF4F0E8), hex(0xD0D0D8), .5f * g), 5, .02f, 0 };
        case VEST: { const float x = dot(c, S) / .062f, z = c.z / .088f, a = fabsf(fractf(x * .5f + .5f) - .5f) * 2 + fabsf(fractf(z * .5f) - .5f) * 2, l = std::min(fabsf(fractf((x + z) * .5f + .25f) - .5f), fabsf(fractf((x - z) * .5f + .25f) - .5f)); C4 k = hex(a < 1 ? vest : dark); if (l < .045f) k = mixc(k, hex(0xFFF8D8), .75f); return { mulc(k, .86f + .28f * g), 4, .02f, 0 }; }   // argyle
        case BAND: return { mulc(hex(dark), fractf(dot(c, S) * 70) < .4f ? .75f : 1.05f), 4, 0, 0 }; case TIE: return { hex(0x181418), 14, .15f, 0 }; case PANTS: return { mixc(hex(0x383440), hex(0x54505C), .7f * g), 6, .03f, 0 };
        case BELT: return { hex(0x281810), 20, .3f, 0 }; case BUCKLE: return { hex(0xE8C860), 30, .8f, 0 }; case SHOE: return { hex(0x2C1C14), 24, .5f, 0 }; case SOLE: return { hex(0x14100C), 8, 0, 0 };
        case HAIR: return { mulc(hex(hairC), .65f + .8f * bNoise(p.x * 60 + p.z * 90, p.y * 60, 602)), 18, .28f, 0 }; case EYE: return { hex(0xF8F4F0), 30, .2f, .4f }; case PUPIL: return { hex(0x181010), 30, .3f, 0 }; case MOUTH: return { hex(0x481010), 8, 0, 0 }; case TOOTH: return { hex(0xF0ECD8), 20, .2f, .3f }; case LIP: return { hex(0x985048), 8, .1f, 0 };
        case FRAME: return { hex(0x201810), 30, .5f, 0 }; case BADGE: { return { hex(0xF8F8FF), 30, .4f, .2f }; } case CORD: return { hex(0x2050B0), 6, 0, .1f }; case MUG: return { hex(0xF8F0E0), 30, .3f, .1f };
        case BLOW: return { hex(0xF06010), 26, .45f, .05f }; case TUBE: return { hex(0x484850), 20, .35f, 0 }; case GRIP: return { hex(0x18181C), 20, .35f, 0 };
        }
        return { hex(0xFF00FF), 4, 0, 0 };
    }
};
// a hand that holds something at g that runs along axis, coming from the elbow
static void hold(Man& m, int i, V3 elbow, V3 g, V3 axis, float turn, bool wide = false) { m.wide[i] = wide; m.elbow[i] = elbow; V3 D = g - elbow; D = norm(D - axis * (dot(D, axis) * .8f)); const V3 n = norm(hvCross(axis, D)) * turn; m.dir[i] = D; m.palm[i] = n; m.hand[i] = g - D * .068f - n * (wide ? .057f : .024f); m.open[i] = false; }

static Man person(V3 at, float flip) {
    Man m = {}; m.at = at; m.flip = flip; m.yaw = 1.05f; m.look = .55f; m.pelvis = { 0, 0, .92f }; m.chest = { .03f, 0, 1.29f }; m.head = { .07f, -.01f, 1.645f };
    m.elbow[0] = { .36f, .10f, 1.18f }; m.hand[0] = { .46f, -.05f, 1.36f }; m.elbow[1] = { -.20f, -.26f, 1.18f }; m.hand[1] = { .03f, -.34f, 1.27f }; for (auto& p : m.palm) p = { 0, .3f, -1 };
    m.knee[0] = { .24f, .05f, .49f }; m.foot[0] = { .30f, .08f, 0 }; m.knee[1] = { -.13f, -.10f, .50f }; m.foot[1] = { -.32f, -.06f, 0 }; m.hairC = 0x6C4424; return m;
}
static Man scalpion() { Man m = person({ -1.28f, 0, 0 }, 1); m.vest = 0xF8C010; m.dark = 0x8C5808; m.shout = true; m.hair = H_OVER; return m; }
static Man subHairo() { Man m = person({ 1.28f, 0, 0 }, -1); m.vest = 0x3088F0; m.dark = 0x103880; m.glasses = m.stache = true; m.hairC = 0x484048; return m; }

// ------------------------------------------------------------------ the car park
struct Car { float x; u32 c; }; static const Car CARS[] = { { -4.15f, 0xB8A888 }, { -1.75f, 0x983038 }, { .75f, 0x388088 }, { 3.35f, 0xC8C8C0 } }; static constexpr float CAR_Y = 8.6f;
static PHit car(V3 p) {
    RmForm q; const V3 s = { fabsf(p.x), p.y, p.z }; float d = rmBlock(p, { 0, 0, .62f }, { .86f, 2.1f, .28f }, .09f); const float in = .22f * sat((p.z - .88f) / .5f); d = pSmin(d, rmBlock({ p.x * (1 + in), p.y, p.z }, { 0, .45f, 1.10f }, { .74f, 1.05f, .32f }, .09f), .05f);
    q.add(d, p.z > .96f && p.z < 1.33f && s.x < .62f ? GLASS : CAR); q.add(rmBlock(p, { 0, -2.10f, .42f }, { .88f, .08f, .07f }, .03f), CHROME); q.add(rmBlock(p, { 0, -2.08f, .68f }, { .40f, .05f, .08f }, .02f), DARKCAR); q.add(rmBlock(s, { .64f, -2.08f, .69f }, { .15f, .06f, .09f }, .02f), LAMP); q.add(rmBlock(p, { 0, -2.19f, .42f }, { .22f, .015f, .05f }, .01f), PLATE);
    for (float y : { -1.35f, 1.35f }) q.add(pEl(s, { .74f, y, .32f }, { .12f, .32f, .32f }), DARKCAR); return q.o;
}
static C4 wall(float x, float z, const HvWord& sign) {       // the office: concrete, and rows of windows behind which somebody is still at work
    C4 c = mixc(hex(0x58505C), hex(0x847880), pfbm(x * 1.5f + 60, z * .8f + 60, 4096, 4096, 610, 4)); const float u = x / .92f + 50, v = z / 1.42f; const int i = (int)floorf(u), j = (int)floorf(v); const float a = u - i, b = v - j;
    if (a < .03f || b < .04f) c = mulc(c, .55f); if (fabsf(x + .2f) < 3.05f && z > 2.94f && z < 3.50f) { c = hex(0x181428); if (rmInk(sign, (x + 3.15f) / 5.9f, (z - 2.98f) / .48f, 0, 0, 1, 1)) return hex(0xFF5040); return c; }
    if (a > .10f && a < .92f && b > .34f && b < .86f) { const bool on = hashf(i, j, 611) < .45f; c = on ? mixc(hex(0xD8F0C8), hex(0xF8FFE8), b) : mixc(hex(0x181830), hex(0x383860), b); if (on && hashf(i, j, 612) < .5f) { const float X = (a - .5f) * .92f, Z = (b - .34f) * 1.42f; if (hypotf(X, Z - .42f) < .085f || (fabsf(X) < .17f && Z < .32f)) c = hex(0x283038); } if (on && fabsf(fractf(b * 22) - .5f) < .14f && hashf(i, j, 613) < .5f) c = mulc(c, .6f); if (fabsf(a - .51f) < .02f) c = hex(0x302C38); }
    return c;
}
static C4 heaven(float X, float Y) {                         // dusk over the ring road
    const float v = Y / 150.f; C4 c = mixc(mixc(hex(0x180C38), hex(0x702860), smooth(.1f, .62f, v)), hex(0xF08040), smooth(.55f, 1.05f, v)); const float n = pfbm(X * .012f + 40, Y * .05f + 40, 4096, 4096, 620, 5); c = mixc(c, mixc(hex(0x281038), hex(0xD86050), smooth(.4f, 1, v)), .85f * smooth(.50f, .64f, n));
    const float r = hypotf(X - 352, Y - 84) / 23; if (r < 1) c = mixc(hex(0xF8F0D0), hex(0xC8B898), smooth(.45f, .62f, pfbm(X * .11f + 9, Y * .11f + 9, 4096, 4096, 621, 3))); else c = mixc(c, hex(0xF8C890), .5f * smooth(1.8f, 1, r)); return c;
}
static C4 ground(V3 p) {
    const float n = pfbm(p.x * 3 + 60, p.y * 3 + 60, 4096, 4096, 630, 4), g = bNoise(p.x * 30, p.y * 18, 631); C4 c = mulc(mixc(hex(0x403C4C), hex(0x686070), n), .75f + .45f * g);
    const float worn = .55f + .45f * smooth(.35f, .55f, pfbm(p.x * 5 + 20, p.y * 5 + 20, 4096, 4096, 632, 3)); const float bay = fabsf(fractf((p.x + 3.0f) / 2.5f + 20) - .5f) * 2.5f; if (p.y > 4.9f && bay > 1.19f) c = mixc(c, hex(0xE8E4D8), .85f * worn); if (fabsf(p.y - 2.75f) < .07f) c = mixc(c, hex(0xF0C020), .85f * worn);
    const float crack = fabsf(pfbm(p.x * .8f + 90, p.y * .8f + 90, 4096, 4096, 633, 4) - .5f); return crack < .004f ? mulc(c, .4f) : c;
}

struct Scene {
    std::vector<Man> men, crowd; std::vector<V3> rope; V3 comb = { 0, 0, 0 }; bool hasComb = false; float dim = 1; HvWord sign; std::vector<u8> who;
    static constexpr float EYE = 1.27f, AWAY = 7, F_ = 665;
    PHit extra(V3 p) const {                                 // the hair between them, and the comb at its end
        RmForm f; for (size_t i = 0; i + 1 < rope.size(); i++) f.add(sdCaps(p, rope[i], rope[i + 1], .0150f), HAIR);
        if (hasComb) { const V3 q = p - comb; f.add(rmBlock(q, { 0, 0, .030f }, { .150f, .012f, .022f }, .008f), COMB); const float t = fabsf(fractf(q.x / .024f) - .5f) * .024f; f.add(std::max(std::max(t - .0058f, fabsf(q.y) - .008f), std::max(fabsf(q.x) - .145f, fabsf(q.z + .030f) - .050f)) * .8f, COMB); } return f.o;
    }
    static C4 lit(const HvSkin& k, V3 d, V3 n, float sh, float open, float night) {
        const V3 key = norm(V3{ -.35f, -.80f, .62f }), rim_ = norm(V3{ .75f, .45f, .35f }), r = d - n * (2 * dot(d, n)); const float a = std::max(0.f, dot(n, key)) * sh, b = std::max(0.f, dot(n, rim_)), e = powf(1 - sat(-dot(d, n)), 3), base = (.20f + .10f * n.z) * open;
        const C4 l = mixc(C4{ base + a * 1.05f + b * .55f + e * .18f, base + a * .98f + b * .28f + e * .10f, base * 1.25f + a * .88f + b * .25f + e * .20f, 1 }, C4{ 1, 1, 1, 1 }, k.glow); C4 c = { k.c.r * l.r, k.c.g * l.g, k.c.b * l.b, 1 }; return mulc(addc(c, powf(std::max(0.f, dot(r, key)), k.gloss) * sh * k.spark), night);
    }
    template <class M> static bool march(const M& f, V3 o, V3 d, V3 mid, float R, float& t, PHit& hit) { const V3 q = mid - o; const float b = dot(q, d), e = dot(q, q) - b * b; if (e > R * R) return false; const float k = sqrtf(R * R - e); float s = b - k; const float end = std::min(t, b + k); for (int j = 0; j < 130 && s < end; j++) { const PHit g = f(o + d * s); if (g.d < .0012f) { t = s; hit = g; return true; } s += g.d * .85f; } return false; }
    C4 man(const Man& a, const PHit& h, V3 p, V3 d, float night) const { auto f = [&](V3 q) { return a.map(a.mine(q)); }; const V3 n = pNormal(f, p, .0035f); float shut = 0; for (float r : { .03f, .08f, .15f }) shut += std::max(0.f, 1 - f(p + n * r).d / r) / 3; return lit(a.skin(h.m, a.mine(p)), d, n, pShadow(f, p + n * .012f, norm(V3{ -.35f, -.80f, .62f }), 1.2f, 9), 1 - .8f * shut, night); }
    C4 front(V3 o, V3 d, bool& hit) const {                 // the two of them
        float t = 1e6f; PHit h = { 9, 0 }; int w = -1; for (size_t i = 0; i < men.size(); i++) { const Man& m = men[i]; if (march([&](V3 p) { return m.map(m.mine(p)); }, o, d, m.at + V3{ 0, 0, .98f }, 1.28f, t, h)) w = (int)i; }
        if ((rope.size() || hasComb) && march([&](V3 p) { return extra(p); }, o, d, { 0, 0, 1.6f }, 1.9f, t, h)) w = 99; hit = w >= 0; if (!hit) return {}; const V3 p = o + d * t; if (w < 99) return man(men[w], h, p, d, 1);
        const V3 n = pNormal([&](V3 q) { return extra(q); }, p, .003f); const HvSkin k = h.m == COMB ? HvSkin{ hex(0xF0E8D0), 20, .4f, .15f } : HvSkin{ mixc(hex(0x502C14), hex(0xB07C48), .5f + .5f * sinf(p.x * 95 + p.z * 60)), 20, .4f, 0 }; return lit(k, d, n, 1, 1, 1);
    }
    C4 back(V3 o, V3 d, float X, float Y) const {            // the place, and those who have come down to watch
        float t = 1e6f; C4 c = heaven(X, Y); const float T = (19 - o.y) / d.y; { const V3 p = o + d * T; if (p.x < 3.9f && p.z < 4.55f) { t = T; c = mulc(wall(p.x, p.z, sign), p.x > 3.75f || p.z > 4.42f ? 1.5f : 1); } }
        { const float s = (17.5f - o.y) / d.y; const V3 p = o + d * s; const float top = 1.55f + .25f * pfbm(p.x * 3 + 50, 3, 4096, 4096, 640, 3); if (p.z < top) { t = s; c = mulc(hex(0x1C3020), .5f + 1.0f * bNoise(p.x * 9, p.z * 9, 641)); } }   // a hedge
        for (float lx : { -3.75f, 4.30f }) { const float s = (10.9f - o.y) / d.y; const V3 p = o + d * s; if (s < t && fabsf(p.x - lx) < .055f && p.z < 4.05f) { t = s; c = hex(p.x < lx ? 0x807888 : 0x302C38); } if (s < t + 3 && fabsf(p.x - lx) < .42f && fabsf(p.z - 4.05f) < .09f) { t = s; c = hex(0xFFF0B0); } const float g = expf(-2.2f * hypotf((p.x - lx) * .8f, p.z - 4.0f)); c = { c.r + g * .55f, c.g + g * .40f, c.b + g * .18f, 1 }; }
        if (d.z < 0) { const float s = -o.z / d.z; if (s < t) { t = s; const V3 p = o + d * s; c = ground(p); for (auto* v : { &men, &crowd }) for (auto& m : *v) c = mulc(c, 1 - .62f * smooth(.75f, .12f, hypotf(p.x - m.at.x + .05f, (p.y - m.at.y - .05f) * 1.9f))); for (auto& k : CARS) c = mulc(c, 1 - .75f * smooth(.25f, 0, rmFlat(p.x - k.x, p.y - CAR_Y, .8f, 2.1f, .2f))); c = mulc(c, .72f + .55f * expf(-.18f * ((p.x + .3f) * (p.x + .3f) + (p.y - .4f) * (p.y - .4f)))); } }
        PHit h = { 9, 0 }; const Car* k = nullptr; for (auto& q : CARS) if (march([&](V3 p) { return car(p - V3{ q.x, CAR_Y, 0 }); }, o, d, { q.x, CAR_Y, .7f }, 2.5f, t, h)) k = &q; const Man* w = nullptr; for (auto& m : crowd) if (march([&](V3 p) { return m.map(m.mine(p)); }, o, d, m.at + V3{ 0, 0, .95f }, 1.1f, t, h)) w = &m;
        const V3 p = o + d * t; if (w) return man(*w, h, p, d, .62f);
        if (k) { auto f = [&](V3 q) { return car(q - V3{ k->x, CAR_Y, 0 }); }; const V3 n = pNormal(f, p, .004f), r = d - n * (2 * dot(d, n)); HvSkin s; switch (h.m) { case CAR: s = { hex(k->c), 24, .5f, 0 }; break; case GLASS: s = { mixc(hex(0x181828), hex(0x805878), smooth(-.1f, .7f, r.z)), 40, .6f, .5f }; break; case LAMP: s = { hex(0xE8E8D8), 30, .5f, .3f }; break; case CHROME: s = { hex(0x989898), 30, .5f, 0 }; break; case PLATE: s = { hex(0xF0E890), 5, 0, .3f }; break; default: s = { hex(0x18181C), 12, .1f, 0 }; } float shut = 0; for (float q : { .05f, .15f }) shut += std::max(0.f, 1 - f(p + n * q).d / q) / 2; return lit(s, d, n, 1, 1 - .7f * shut, .66f); }
        return c;
    }
    // Two layers: the place gets a pattern of dots, the people get hard edges and too few colors, like something that came out of a camcorder
    std::vector<u32> paint() {
        for (auto* v : { &men, &crowd }) for (auto& m : *v) m.ready(); std::vector<u32> o((size_t)W * H); who.assign(o.size(), 0); const V3 eye = { 0, -AWAY, EYE };
        pRows(H, [&](int y) { for (int x = 0; x < W; x++) {
            C4 a = { 0, 0, 0, 0 }, b = { 0, 0, 0, 0 }; for (int k = 0; k < 9; k++) { const float X = x + (k % 3 + .5f) / 3, Y = y + (k / 3 + .5f) / 3; const V3 d = norm(V3{ (X - W * .5f) / F_, 1, (H * .5f - Y) / F_ }); bool hit = false; C4 c = front(eye, d, hit); if (hit) { c = satc(c); b = { b.r + c.r, b.g + c.g, b.b + c.b, b.a + 1 }; } if (k % 2 == 0) { c = satc(back(eye, d, X, Y)); a = { a.r + c.r / 5, a.g + c.g / 5, a.b + c.b / 5, 1 }; } }
            u32& q = o[(size_t)y * W + x]; if (b.a >= 4) { who[(size_t)y * W + x] = 1; auto f = [&](float v, int s) { v /= b.a; v = mixf(v, v * v * (3 - 2 * v), .6f) + .035f * (hashf(x, y, 650 + s) - .5f); return floorf(sat(v) * 20 + .5f) / 20; }; q = toU({ f(b.r, 0), f(b.g, 0), f(b.b, 0), 1 }); } else q = bDither(mulc(a, dim), x, y);
        } }); return o;
    }
};

// ------------------------------------------------------------------ what is written on it
struct Sheet {
    std::vector<u32>& c; void dot(int x, int y, u32 k) { if (x >= 0 && y >= 0 && x < W && y < H) c[(size_t)y * W + x] = k; }
    void rect(int x, int y, int w, int h, u32 k) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) dot(x + i, y + j, k); }
    void word(const char* s, int mid, int y, int w, int h, u32 top, u32 low, int edge = 1) {   // as wide and as high as it is told to be
        const HvWord q = rmWord(face(TF_IMPACT, 64), s); std::vector<u8> on((size_t)W * H, 0); const int x0 = mid - w / 2; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int n = 0; for (int k = 0; k < 9; k++) n += rmInk(q, (i + (k % 3 + .5f) / 3) / w, 1 - (j + (k / 3 + .5f) / 3) / h, 0, 0, 1, 1); if (n >= 5 && x0 + i >= 0 && x0 + i < W && y + j < H) on[(size_t)(y + j) * W + x0 + i] = 1; }
        for (int j = y - edge; j < y + h + edge + 1; j++) for (int i = x0 - edge; i < x0 + w + edge + 1; i++) { bool near_ = false; for (int b = -edge; b <= edge; b++) for (int a = -edge; a <= edge; a++) { const int u = i - a, v = j - b; near_ |= u >= 0 && v >= 0 && u < W && v < H && on[(size_t)v * W + u]; } if (near_) dot(i, j, 0x100408); }
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (x0 + i >= 0 && x0 + i < W && y + j < H && on[(size_t)(y + j) * W + x0 + i]) dot(x0 + i, y + j, mixu(top, low, floorf(j * 6.f / h) / 5));
    }
    void small_(const char* s, int x, int y, u32 k, int al) { Face& F = face(TF_UI, 12, true); Surf q = { c.data(), W, H, { 0, 0, W, H } }, *was = SF; SF = &q; x -= al * textW(F, s) / 2; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) text(F, x + i, y + j, s, 0x100408); text(F, x, y, s, k); SF = was; }   // al: 0 from the left, 1 in the middle, 2 to the right
    void bar(int x, float left, bool right, const char* name) { const int w = 168, y = 24, h = 15; rect(x - 2, y - 2, w + 4, h + 4, 0x201008); rect(x - 1, y - 1, w + 2, h + 2, 0xE8B830); rect(x, y, w, h, 0xA81010); const int k = (int)(w * left), at = right ? x + w - k : x; for (int j = 0; j < h; j++) rect(at, y + j, k, 1, mixu(0x30D840, 0x087018, fabsf(j - 5.f) / 10)); small_(name, right ? x + w - 5 : x + 5, y + 1, 0xFFE060, right ? 2 : 0); }
    void curve(float x, float y, float a, float bend, int l, u32 k) { for (int i = 0; i < l; i++) { dot((int)x, (int)y, k); x += cosf(a); y += sinf(a); a += bend; } }   // a hair
    void hud(float a, float b, const char* time) { bar(12, a, false, "SCALPION"); bar(220, b, true, "SUB-HAIRO"); word(time, 200, 21, 24, 21, 0xFFF0A0, 0xE04010); small_("0047500", 12, 6, 0xFFFFFF, 0); small_("0012000", 388, 6, 0xFFFFFF, 2); small_("LUNCH BREAK 2", 200, 5, 0xF8C030, 1); }
};
static std::vector<Man> crowd() {                            // from the office. They look at the camera, more or less
    std::vector<Man> v; static const struct { float x; u32 a, b; int hair; u32 c; bool g; } P[] = { { -2.55f, 0x40A060, 0x185030, H_FULL, 0x281810, true }, { -.62f, 0xB05090, 0x582048, H_OVER, 0x504030, false }, { .28f, 0xC06830, 0x603010, H_FULL, 0x909090, true }, { 2.72f, 0x8878C0, 0x403070, H_FULL, 0x603018, false } };
    for (auto& q : P) { Man m = person({ q.x, 3.6f, 0 }, q.x > 0 ? -1.f : 1.f); m.yaw = 1.30f; m.look = .95f; m.vest = q.a; m.dark = q.b; m.hair = q.hair; m.hairC = q.c; m.glasses = q.g; m.mug = true; m.pelvis = { 0, 0, .93f }; m.chest = { 0, 0, 1.31f }; m.head = { .02f, -.02f, 1.67f }; m.knee[0] = { .11f, .0f, .5f }; m.foot[0] = { .13f, 0, 0 }; m.knee[1] = { -.11f, -.03f, .5f }; m.foot[1] = { -.13f, 0, 0 }; m.elbow[0] = { .27f, .05f, 1.16f }; m.hand[0] = { .24f, -.05f, .93f }; m.palm[0] = { -1, 0, 0 }; m.elbow[1] = { -.25f, -.12f, 1.17f }; m.hand[1] = { -.12f, -.32f, 1.26f }; m.palm[1] = { 1, 0, .1f }; v.push_back(m); } return v;
}
static V3 along(V3 a, V3 b, V3 c, float t) { return a * ((1 - t) * (1 - t)) + b * (2 * t * (1 - t)) + c * (t * t); }

static std::vector<u32> fight() {                            // COMB OVER HERE!
    Scene s; s.sign = rmWord(face(TF_IMPACT, 64), "RECEDE & SONS"); s.crowd = crowd(); Man a = scalpion(), b = subHairo();
    a.pelvis = { 0, 0, .88f }; a.chest = { .10f, 0, 1.24f }; a.head = { .19f, -.02f, 1.59f }; a.elbow[0] = { .53f, .06f, 1.37f }; a.hand[0] = { .79f, .01f, 1.43f }; a.palm[0] = { 0, -1, -.2f }; a.open[0] = true; a.elbow[1] = { -.25f, -.24f, 1.15f }; a.hand[1] = { -.04f, -.37f, 1.08f }; a.palm[1] = { .2f, 1, .3f }; a.knee[0] = { .36f, .05f, .47f }; a.foot[0] = { .44f, .09f, 0 }; a.knee[1] = { -.24f, -.12f, .48f }; a.foot[1] = { -.50f, -.05f, 0 };
    b.hair = H_PULLED; b.shout = true; b.pelvis = { -.10f, 0, .90f }; b.chest = { .08f, 0, 1.24f }; b.head = { .24f, -.02f, 1.55f }; b.nod = .18f; b.look = .75f; b.lock = { .55f, -.05f, 1.815f }; b.elbow[0] = { .44f, .12f, 1.16f }; b.hand[0] = { .66f, .04f, 1.30f }; b.palm[0] = { -.3f, -1, 0 }; b.elbow[1] = { -.32f, -.22f, 1.44f }; b.hand[1] = { -.44f, -.30f, 1.69f }; b.palm[1] = { .4f, -1, 0 }; b.open[0] = b.open[1] = true; b.knee[0] = { .24f, .05f, .48f }; b.foot[0] = { .40f, .08f, 0 }; b.knee[1] = { -.18f, -.10f, .49f }; b.foot[1] = { -.40f, -.05f, 0 };
    s.men = { a, b }; s.comb = b.yours(b.lock) + V3{ 0, 0, .0f }; s.hasComb = true; const V3 root = a.yours(a.head + V3{ -.03f, -.07f, .09f }), palm = a.yours(a.hand[0] + V3{ .075f, -.030f, .012f }), end = s.comb + V3{ -.15f, 0, .03f };
    for (int i = 0; i <= 9; i++) s.rope.push_back(along(root, root + V3{ .25f, -.06f, .24f }, palm, i / 9.f)); for (int i = 1; i <= 26; i++) { const float t = i / 26.f; V3 p = palm + (end - palm) * t; p.z += .060f * sinf(t * 16) * (1 - t) + .03f * sinf(t * PI_); s.rope.push_back(p); }
    std::vector<u32> o = s.paint(); Sheet q = { o }; q.hud(.86f, .41f, "47"); Rng g(5); for (int i = 0; i < 46; i++) { const float r = 16 + 40 * g.f(), t = g.f() * TAU; q.curve(292 + r * cosf(t) * 1.1f, 112 + r * sinf(t) * .6f, t, -.12f + .24f * g.f(), 4 + g.i(7), g.ch(.5f) ? 0x382C34 : 0x807078); }
    q.word("COMB OVER HERE", 192, 55, 170, 25, 0xFFF860, 0xF03808, 2);
    auto wide = [](int j) { return j < 0 || j > 24 || j == 17 || j == 18 ? 0 : j > 18 ? 6 : j < 8 ? 8 : j < 14 ? 6 : 4; }; for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 25; j++) if (const int w = wide(j)) { if (pass) q.rect(286 - w / 2, 55 + j, w, 1, mixu(0xFFF860, 0xF03808, floorf(j * 6.f / 25) / 5)); else q.rect(286 - w / 2 - 2, 53 + j, w + 4, 5, 0x100408); }   // the ! of this lettering has no gap when it is so small
    return o;
}
static std::vector<u32> finish() {                           // what one can do with a leaf blower
    Scene s; s.sign = rmWord(face(TF_IMPACT, 64), "RECEDE & SONS"); s.crowd = crowd(); s.dim = .50f; Man a = scalpion(), b = subHairo();
    a.blower = true; a.grip = { .12f, -.34f, 1.10f }; a.chest = { .02f, 0, 1.27f }; a.head = { .08f, -.01f, 1.62f }; hold(a, 1, { -.21f, -.27f, 1.20f }, a.grip, { 1, 0, 0 }, 1); { const V3 x = norm(V3{ .60f, 0, .215f }); hold(a, 0, { .36f, -.04f, 1.20f }, a.grip + V3{ .14f, 0, -.145f } + x * .26f, x, 1, true); } a.knee[0] = { .28f, .05f, .48f }; a.foot[0] = { .36f, .08f, 0 }; a.foot[1] = { -.38f, -.05f, 0 }; a.knee[1] = { -.18f, -.1f, .49f };
    b.hair = H_GONE; b.shout = true; b.at.x = 1.20f; b.look = .95f; b.chest = { -.03f, 0, 1.28f }; b.head = { -.04f, -.01f, 1.64f }; b.elbow[0] = { .33f, -.03f, 1.25f }; b.hand[0] = { .135f, -.11f, 1.475f }; b.dir[0] = norm(V3{ -.18f, .0f, 1 }); b.palm[0] = { -1, .35f, 0 }; b.elbow[1] = { -.36f, -.24f, 1.27f }; b.hand[1] = { -.215f, -.15f, 1.475f }; b.dir[1] = norm(V3{ .18f, .05f, 1 }); b.palm[1] = { 1, .35f, 0 }; b.open[0] = b.open[1] = true; b.knee[0] = { .15f, -.05f, .49f }; b.foot[0] = { .25f, .06f, 0 }; b.knee[1] = { -.06f, -.10f, .49f }; b.foot[1] = { -.24f, -.04f, 0 };
    s.men = { a, b }; std::vector<u32> o = s.paint(); Sheet q = { o }; q.hud(.86f, .0f, "12");
    Rng g(9); for (int i = 0; i < 54; i++) { const float t = g.f(), u = g.f() - .5f; const float x = 172 + 190 * t, y = 156 - 66 * t + u * (12 + 62 * t); const int l = 7 + g.i(20); for (int k = 0; k < l; k++) { const int X = (int)x + k, Y = (int)(y - k * .36f); if (X >= W || Y < 46 || s.who[(size_t)Y * W + X]) continue; u32& c = o[(size_t)Y * W + X]; c = mixu(c, 0xE8F0FF, .62f); } }   // the wind
    for (int i = 0; i < 200; i++) { const float t = (i * 37 % 200) / 200.f; q.curve(326 + 9 * t + 2 * g.f(), 92 - 7 * t, -1.35f + .55f * t + .10f * g.f(), .036f + .004f * t, 46 + g.i(16), i % 7 == 0 ? 0xA89CA4 : i % 3 == 0 ? 0x685860 : i % 3 == 1 ? 0x44363E : 0x281C24); }   // there it goes, all in one piece
    for (int i = 0; i < 22; i++) q.curve(300 + 50 * g.f(), 72 + 26 * g.f(), -.5f + .4f * g.f(), .2f * (g.f() - .5f), 5 + g.i(8), 0x6C5C64);
    q.word("SCALPION WINS", 200, 50, 108, 17, 0xFFFFFF, 0x90A0D0); q.word("BALDALITY", 200, 240, 210, 40, 0xFF5030, 0x780008, 2); return o;
}
static void yell(Sheet& q, int mid, int y) {                 // COMB OVER HERE! The ! of this lettering has no gap when it is so small, so it is made by hand
    q.word("COMB OVER HERE", mid, y, 170, 25, 0xFFF860, 0xF03808, 2);
    auto wide = [](int j) { return j < 0 || j > 24 || j == 17 || j == 18 ? 0 : j > 18 ? 6 : j < 8 ? 8 : j < 14 ? 6 : 4; }; const int x = mid + 94;
    for (int pass = 0; pass < 2; pass++) for (int j = 0; j < 25; j++) if (const int w = wide(j)) { if (pass) q.rect(x - w / 2, y + j, w, 1, mixu(0xFFF860, 0xF03808, floorf(j * 6.f / 25) / 5)); else q.rect(x - w / 2 - 2, y - 2 + j, w + 4, 5, 0x100408); }
}
static std::vector<u32> filmed() {                           // the same moment with people who look filmed: tools\kombover_shoot.py does that (word shoot in obj\autotest), here it only gets its lettering
    std::vector<u32> o; FILE* f = fopen("obj/kombover/fight.rgb", "rb"); if (!f) return o; std::vector<u8> b((size_t)W * H * 3); const size_t n = fread(b.data(), 1, b.size(), f); fclose(f); if (n != b.size()) return o;
    for (size_t i = 0; i < b.size(); i += 3) o.push_back(b[i] << 16 | b[i + 1] << 8 | b[i + 2]);
    Sheet q = { o }; q.hud(.86f, .41f, "47"); yell(q, 192, 51); return o;
}
static void save(const std::vector<u32>& d, const wchar_t* name) { const int z = 4; std::vector<u32> o((size_t)W * z * H * z); for (int y = 0; y < H * z; y++) for (int x = 0; x < W * z; x++) o[(size_t)y * W * z + x] = d[(size_t)(y / z) * W + x / z]; writePng(name, o.data(), W * z, H * z); }
} // namespace kb

static void komboverArt() {
    { const auto d = kb::filmed(); if (d.size()) { kb::save(d, L"test_results\\kombover_3.png"); LOGT("Kombover, the filmed one"); return; } }
    for (int i = 0; i < 2; i++) { const double t0 = nowMs(); const auto d = i ? kb::finish() : kb::fight(); const int z = 4; std::vector<u32> o((size_t)kb::W * z * kb::H * z); for (int y = 0; y < kb::H * z; y++) for (int x = 0; x < kb::W * z; x++) o[(size_t)y * kb::W * z + x] = d[(size_t)(y / z) * kb::W + x / z]; writePng(i ? L"test_results\\kombover_2.png" : L"test_results\\kombover_1.png", o.data(), kb::W * z, kb::H * z); LOGT("Kombover, picture %d: %.0f ms", i + 1, nowMs() - t0); }
}
