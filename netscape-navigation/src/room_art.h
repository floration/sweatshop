// room_art.h - the prerendered pictures of Room: the plastic chair, the man on it, his face, the title and the envelope.
// Whoever is in it stands (or sits) at 0, 0 on z = 0 and looks along -y. Meters.
#pragma once
#include "room_play.h"
#include "room_logo.h"

enum { MM_PLASTIC, MM_ARM, MM_TEE, MM_JEANS, MM_SOCK, MM_SHOE, MM_SOLE, MM_ROCK, MM_STRAP, MM_DIAL,   // the chair, the man, and what is under him
    MM_SKIN, MM_HAIR, MM_EYE, MM_PUPIL, MM_LIP, MM_TOOTH, MM_BLACK, MM_SWEAT, MM_SHIRT,              // his face
    MM_ENVELOPE, MM_FLAP, MM_NOTE };

struct RmForm { PHit o = { 9, 0 }; void add(float d, int m) { if (d < o.d) o = { d, m }; } };   // the nearest part so far
static float rmBlock(V3 p, V3 c, V3 h, float r) { return sdBox(p - c, h - V3{ r, r, r }) - r; }
static float rmFlat(float x, float y, float hx, float hy, float r) {   // a rectangle with round corners, hx and hy from its middle to its edges
    const float a = fabsf(x) - hx + r, b = fabsf(y) - hy + r; return hypotf(std::max(a, 0.f), std::max(b, 0.f)) + std::min(std::max(a, b), 0.f) - r;
}
static float rmTube(V3 p, V3 a, V3 b, float r0, float r1) {   // from a to b, r0 thick at a and r1 at b
    const V3 d = b - a; const float t = sat(dot(p - a, d) / dot(d, d)); return (len(p - a - d * t) - mixf(r0, r1, t)) * .95f;
}
static V3 rmLean(V3 p, V3 at, float side, float ahead) {
    V3 q = p - at; q = { q.x * cosf(side) + q.z * sinf(side), q.y, q.z * cosf(side) - q.x * sinf(side) };
    q = { q.x, q.y * cosf(ahead) + q.z * sinf(ahead), q.z * cosf(ahead) - q.y * sinf(ahead) }; return q + at;
}

// ------------------------------------------------------------------ the chair: one piece of white plastic, as there are a billion of
static PHit rmChair(V3 p) {
    // Pressed in one go: thin walls everywhere, and nothing is a tube. After a photo from goochie
    const V3 s = { fabsf(p.x), p.y, p.z }; float all = 9;
    // the seat: round corners, a hollow in the middle, and a skirt below its edge that gets deeper toward the legs
    {
        const float o = rmFlat(s.x, s.y + .02f, .252f, .238f, .085f), dip = .020f * (1 - sat(hypotf(p.x, p.y) / .24f)), low = .392f - .040f * smooth(.06f, .24f, std::max(s.x, fabsf(s.y + .02f)));
        all = std::min(rmFlat(std::max(o, -.2f) + .2f, s.z + dip - .431f, .2f, .010f, .008f) * .9f, std::max(fabsf(o + .007f) - .007f, std::max(low - s.z, s.z - .432f)));
    }
    // the legs: an angle of two plates, wide at the seat and narrow at the floor. The front ones go on up to the arms
    auto leg = [&](float cx, float cy, float front, float wx, float wy, float top) {
        const float a = cx - s.x, b = front * (s.y - cy), d = pSmin(rmFlat(a - wx / 2, b - .007f, wx / 2, .007f, .006f), rmFlat(a - .007f, b - wy / 2, .007f, wy / 2, .006f), .012f); return std::max(d, std::max(-s.z, s.z - top)) * .9f;
    };
    const float up = s.z / .64f, w = mixf(.036f, .088f, smooth(.0f, .40f, s.z)), over = smooth(.40f, .50f, s.z);
    all = pSmin(all, leg(mixf(.312f, .296f, up), mixf(-.300f, -.236f, up), 1, mixf(w, .040f, over), mixf(w, .070f, over), .650f), .012f);
    all = pSmin(all, leg(mixf(.292f, .246f, s.z / .43f), mixf(.335f, .222f, s.z / .43f), -1, w * .85f, w * .95f, .432f), .012f);
    // the back: a round fan that is bent around whoever sits there. Five ribs that spread toward the top, and a broad rim
    {
        const V3 q = rmLean(s, { 0, .21f, .44f }, 0, -.15f); const float bent = q.y - .21f + 1.25f * q.x * q.x, wide = q.z > .62f ? .270f : mixf(.215f, .270f, smooth(.42f, .62f, q.z));
        const float o = (hypotf(q.x / wide, std::max(0.f, q.z - .62f) / .285f) - 1) * wide, foot = .425f - q.z, fan = mixf(.120f, .262f, smooth(.42f, .90f, q.z)), rib = fabsf(fractf(q.x / fan * 3) - .5f) * fan / 3;
        const float slot = std::max(std::max(rib - .155f * fan * .5f, .495f - q.z), o + .046f); float d = std::max(std::max(fabsf(bent) - .007f, std::max(o, foot)), -slot);
        d = std::min(d, std::max(rmFlat(bent, o + .020f, .013f, .022f, .010f), foot)); all = pSmin(all, d * .62f, .008f);
    }
    // the arms: flat bands that run out of the rim, forward, and over the edge into the front legs
    static const std::vector<V3> A = [] {
        std::vector<V3> o; const V3 a = { .200f, .212f, .800f }, b = { .290f, .125f, .655f }, c = { .290f, -.03f, .652f }, d = { .294f, -.13f, .650f }, e = { .264f, -.204f, .645f };
        for (int i = 0; i <= 8; i++) { const float t = i / 8.f, r = 1 - t; o.push_back(a * (r * r) + b * (2 * r * t) + c * (t * t)); }
        for (int i = 1; i <= 4; i++) { const float t = i / 4.f, r = 1 - t; o.push_back(c * (r * r) + d * (2 * r * t) + e * (t * t)); }
        return o;
    }();
    float arm = 9; for (size_t i = 0; i + 1 < A.size(); i++) { const V3 a = s - A[i], b = A[i + 1] - A[i], v = a - b * sat(dot(a, b) / dot(b, b)), over = norm(hvCross(norm(hvCross(b, { 0, 0, 1 })), b)); const float high = dot(v, over); arm = std::min(arm, rmFlat(len(v - over * high), high, .034f, .011f, .009f)); }   // over: straight up from the band, also where it climbs
    return { pSmin(all, arm * .85f, .016f), MM_PLASTIC };
}

// ------------------------------------------------------------------ his face
struct RmLook { float sweat, look; bool glad; float lids = 0; bool bust = true; };   // lids: how far his eyes are shut. bust: with a bit of shirt below
static PHit rmFace(V3 p, const RmLook& s) {
    RmForm f; const V3 m = { fabsf(p.x), p.y, p.z };
    // skull, jaw, nose, brow, ears, neck
    float d = pEl(p, { 0, .02f, .06f }, { .40f, .42f, .47f }); d = pSmin(d, pEl(p, { 0, -.06f, -.22f }, { .33f, .34f, .30f }), .12f);
    d = pSmin(d, pEl(p, { 0, -.40f, -.04f }, { .075f, .12f, .11f }), .06f); d = pSmin(d, pEl(m, { .15f, -.33f, .19f }, { .12f, .06f, .035f }), .06f);
    d = pSmin(d, pEl(m, { .41f, .05f, .02f }, { .055f, .09f, .12f }), .03f); d = pSmin(d, sdCaps(p, { 0, .05f, -.4f }, { 0, .08f, -.8f }, .20f), .08f); f.add(d, MM_SKIN);
    if (s.bust) f.add(sdCaps(m, { .10f, .02f, -.60f }, { .48f, .06f, -.76f }, .17f), MM_SHIRT);
    for (float x : { -.155f, .155f }) {
        const V3 c = { x, -.345f, .075f }; f.add(pEl(p, c, { .092f, .075f, .070f + .012f * s.sweat }), MM_EYE); f.add(len(p - c - V3{ s.look * .045f, -.062f, 0 }) - .034f, MM_PUPIL);
        if (s.lids > 0) f.add(std::max(pEl(p, c, { .104f, .106f, .084f }), c.z + .075f - .12f * s.lids - p.z), MM_SKIN);
    }
    // brows: worried, and more so when it gets hot. When he is glad they go up
    const float mid = s.glad ? .270f : .233f + .024f * s.sweat, end = s.glad ? .245f : .185f - .04f * s.sweat; for (float x : { -1.f, 1.f }) f.add(sdCaps(p, { x * .07f, -.41f, mid }, { x * .26f, -.34f, end }, .030f), MM_HAIR);
    if (s.glad) { f.add(pEl(p, { 0, -.355f, -.24f }, { .19f, .06f, .085f }), MM_TOOTH); f.add(sdCaps(m, { 0, -.415f, -.245f }, { .19f, -.35f, -.20f }, .012f), MM_BLACK); }
    else for (float x : { -1.f, 1.f }) f.add(sdCaps(p, { 0, -.385f, -.24f + .01f * s.sweat }, { x * .14f, -.355f, -.25f - .05f * s.sweat }, .022f), MM_LIP);
    // seven hairs, across, and what is left at the sides
    for (int i = 0; i < 7; i++) { const float x = -.36f + i * .115f; f.add(sdCaps(p, { -.40f, .05f + .01f * i, .20f }, { x, -.20f + .05f * i, .53f - .30f * x * x }, .018f), MM_HAIR); }
    for (float x : { -1.f, 1.f }) f.add(pEl(p, { x * .37f, .16f, .20f }, { .08f, .25f, .22f }), MM_HAIR);
    static const V3 DROP[] = { { .22f, -.36f, .33f }, { -.10f, -.40f, .34f }, { .30f, -.31f, -.04f }, { -.30f, -.31f, -.10f }, { .06f, -.37f, .42f }, { -.25f, -.33f, .30f }, { -.17f, -.33f, -.36f }, { .20f, -.33f, -.33f } };
    for (int i = 0; i < (int)(s.sweat * 8.4f); i++) { f.add(pEl(p, DROP[i], { .030f, .035f, .042f }), MM_SWEAT); f.add(sdCaps(p, DROP[i], DROP[i] + V3{ 0, .005f, .075f }, .010f), MM_SWEAT); }
    return f.o;
}

// ------------------------------------------------------------------ the man himself, sitting. He is made to measure for the chair
struct RmJoe {
    static constexpr float HEAD = .24f, LOOKS = -.34f;       // how large his head is, and how far it is turned
    static V3 head(V3 p) { return hvSpin(p - V3{ 0, .055f, 1.215f }, LOOKS) * (1 / HEAD); }
    static bool isHead(int m) { return m >= MM_SKIN && m <= MM_SWEAT; }
    static void leg(RmForm& f, V3 q, float fwd) {            // q.x: outward. fwd: how far he has put the foot forward
        const V3 knee = { .205f, -.44f, .530f }, ankle = { .225f, -.43f - fwd, .115f }, shoe = { .235f, ankle.y - .065f, 0 };
        f.add(pSmin(rmTube(q, { .09f, .02f, .535f }, knee, .092f, .074f), rmTube(q, knee, ankle, .072f, .062f), .03f), MM_JEANS);
        f.add(slab(hypotf(q.x - ankle.x, q.y - ankle.y) - .062f, q.z - .118f, .012f, .006f), MM_JEANS); f.add(sdCaps(q, { ankle.x, ankle.y, .06f }, ankle, .043f), MM_SOCK);
        f.add(pSmin(pEl(q, shoe + V3{ 0, .045f, .062f }, { .046f, .080f, .052f }), pEl(q, shoe + V3{ .004f, -.065f, .045f }, { .052f, .085f, .038f }), .03f), MM_SHOE);
        const V3 o = q - shoe; f.add(slab(hypotf(o.x, std::max(0.f, fabsf(o.y) - .085f)) - .054f, o.z - .014f, .014f, .006f), MM_SOLE);
        for (int i = 0; i < 3; i++) f.add(sdCaps(o, { -.022f, -.045f - i * .022f, .084f - i * .006f }, { .024f, -.045f - i * .022f, .084f - i * .006f }, .005f), MM_SOLE);   // laces
    }
    static void arm(RmForm& f, V3 q) {                       // from the sleeve, over the arm of the chair, onto the knee
        const V3 elbow = { .272f, .06f, .722f }, wrist = { .192f, -.25f, .655f }; float d = pSmin(rmTube(q, { .235f, .08f, .86f }, elbow, .043f, .039f), rmTube(q, elbow, wrist, .040f, .027f), .02f);
        d = pSmin(d, rmBlock(q, { .178f, -.318f, .640f }, { .041f, .046f, .016f }, .014f), .025f);
        static const float LONG[] = { .052f, .068f, .073f, .062f };   // four fingers, the first one is on the inside, next to the thumb
        for (int i = 0; i < 4; i++) { const float x = .1455f + i * .0215f; const V3 a = { x, -.355f, .640f }, b = { x + (i - 1.5f) * .004f, -.355f - LONG[i] * .55f, .639f }, c = { x + (i - 1.5f) * .006f, -.355f - LONG[i], .622f }; d = pSmin(d, std::min(sdCaps(q, a, b, .0100f), sdCaps(q, b, c, .0092f)), .004f); }
        d = pSmin(d, std::min(rmTube(q, { .150f, -.290f, .637f }, { .117f, -.325f, .622f }, .0145f, .0125f), rmTube(q, { .117f, -.325f, .622f }, { .106f, -.360f, .602f }, .0125f, .0100f)), .008f);
        f.add(d, MM_ARM);
    }
    static PHit map(V3 p) {
        RmForm f; const V3 s = { fabsf(p.x), p.y, p.z };
        // the shirt: a belly, a chest, shoulders and short sleeves
        float d = pEl(p, { 0, .0f, .700f }, { .188f, .165f, .165f }); d = pSmin(d, pEl(p, { 0, .085f, .885f }, { .198f, .125f, .175f }), .07f);
        d = pSmin(d, sdCaps(s, { 0, .09f, .995f }, { .165f, .09f, .975f }, .062f), .05f); d = pSmin(d, rmTube(s, { .175f, .09f, .965f }, { .247f, .078f, .835f }, .064f, .060f), .03f);
        d += .004f * sinf(p.z * 60 + p.x * 14) * smooth(.80f, .68f, p.z); f.add(std::max(d, .560f - p.z) * .9f, MM_TEE);
        f.add(pEl(p, { 0, .03f, .555f }, { .175f, .15f, .105f }), MM_JEANS);
        leg(f, { p.x, p.y, p.z }, .06f); leg(f, { -p.x, p.y, p.z }, -.03f); arm(f, s);
        // a watch, on his left wrist
        { const V3 a = { .200f, -.219f, .662f }, b = { .196f, -.235f, .658f }; f.add(sdCaps(p, a, b, .031f), MM_STRAP); f.add(pEl(p, { .200f, -.229f, .690f }, { .016f, .016f, .007f }), MM_DIAL); }
        const V3 h = head(p); const float away = len(h - V3{ 0, .05f, -.05f }) - .75f; if (away > .4f) f.add(away * HEAD, MM_SKIN); else { const PHit g = rmFace(h, { 0, 0, false, .52f, false }); f.add(g.d * HEAD, g.m); }
        const PHit c = rmChair(p); f.add(c.d, c.m); return f.o;
    }
    static float around(V3 p) { return sdBox(p - V3{ 0, -.10f, .68f }, { .36f, .50f, .72f }); }   // nothing of him is outside of this
};

// ------------------------------------------------------------------ what it is all made of
static float rmCrack(float x, float y) { return fabsf(pfbm(x * 1.3f + 50, y * 1.3f + 50, 4096, 4096, 254, 4) - .5f); }   // 0 in the middle of a crack
static V3 rmRockN(float x, float y) {                        // the ground is rough
    auto high = [](float a, float b) { return .10f * pfbm(a * 5 + 90, b * 5 + 90, 4096, 4096, 265, 4) + .05f * smooth(.0f, .035f, rmCrack(a, b)); };
    const float e = .012f, h = high(x, y); return norm(V3{ (h - high(x + e, y)) / e, (h - high(x, y + e)) / e, 1 });
}
// The man and his chair on the title have no pattern of dirt (goochie's wish): what is dramatic about them is the light.
// lit: how much of the sun arrives, 0 to 1. open: how open it is around that spot, 0 in a fold
static float rmDrama(float lit, float open) { return mixf(.32f, .98f, smooth(.0f, .80f, lit)) * mixf(.30f, 1, open); }
// Only soft wear: cuffs, soles and the feet of the chair are darker toward the ground
static float rmWear(int m, V3 p) { return m == MM_JEANS ? 1 - .35f * smooth(.32f, .08f, p.z) : m == MM_SHOE ? 1 - .30f * smooth(.08f, .02f, p.z) : m == MM_PLASTIC ? 1 - .35f * smooth(.35f, .0f, p.z) : 1; }
static HvSkin rmSkin(int m, V3 p, V3 n, const RmWords* W, float heat) {   // heat: how red the face is
    const float g = bNoise(p.x * 14, p.y * 14 + p.z * 11, 242);
    switch (m) {
    case MM_PLASTIC: { const float dirt = pfbm(p.x * 9 + 40, (p.y + p.z) * 9 + 40, 4096, 4096, 251, 3); return { mixc(hex(0xF0F3F2), hex(0xC4C2B4), .30f * smooth(.45f, .80f, dirt) + .3f * smooth(.10f, .0f, p.z)), 34, .34f, .06f }; }
    case MM_ARM: return { mixc(hex(0xF0B890), hex(0xD89068), .5f * bNoise(p.x * 40, p.y * 40 + p.z * 30, 246)), 14, .10f, 0 };
    case MM_TEE: { const float a = bNoise(p.x * 18, p.z * 26 + p.y * 8, 243); return { mulc(mixc(hex(0x2C7828), hex(0x50A840), .3f + .5f * a), .85f + .25f * g), 5, .03f, 0 }; }   // green, like somebody else's armor
    case MM_JEANS: { const float a = bNoise(p.x * 60, (p.z + p.y) * 60, 244), b = bNoise(p.x * 9, (p.z + p.y) * 9, 245); return { mulc(mixc(hex(0x283C70), hex(0x6C88B8), .25f + .5f * b), .8f + .35f * a), 5, .02f, 0 }; }
    case MM_SOCK: return { mulc(hex(0xF0ECE0), fractf(p.z * 90) < .4f ? .8f : 1.f), 4, 0, 0 }; case MM_SHOE: return { mixc(hex(0xE8E6E0), hex(0xB0ACA4), .6f * g), 18, .15f, 0 }; case MM_SOLE: return { hex(0x8C8880), 8, .05f, 0 };
    case MM_STRAP: return { hex(0x20180F), 20, .3f, 0 }; case MM_DIAL: return { hex(0xE8D890), 40, .5f, .2f };
    case MM_ROCK: {                                          // burnt ground: soot, gravel, and cracks with something hot in them
        const float a = pfbm(p.x * 2.2f + 90, p.y * 2.2f + 90, 4096, 4096, 253, 5), c = rmCrack(p.x, p.y), grit = bNoise(p.x * 34, p.y * 34, 262), soot = pfbm(p.x * .9f + 70, p.y * .9f + 70, 4096, 4096, 263, 4);
        C4 k = mixc(hex(0x240604), hex(0xB8481C), smooth(.30f, .72f, a)); k = mulc(k, (.62f + .7f * grit) * (1 - .6f * smooth(.46f, .66f, soot)));
        if (c < .030f) k = mixc(hex(0x0C0202), k, c / .030f); const float hot = smooth(.009f, .0f, c) * smooth(.46f, .60f, pfbm(p.x * .8f + 30, p.y * .8f + 30, 4096, 4096, 264, 3));
        return { mixc(k, hex(0xFF7818), hot), 6, .03f, hot * .9f };
    }
    case MM_EYE: { const float v = fabsf(bNoise(p.x * 26, p.z * 26 + p.y * 9, 244) - .5f); return { v < .035f ? hex(0xE04030) : mixc(hex(0xFFF8E0), hex(0xF0D0A0), g * .5f), 40, .35f, .55f }; }
    case MM_PUPIL: return { hex(0x080404), 40, .5f, 0 }; case MM_TOOTH: return { mixc(hex(0xE8D8A0), hex(0xFFFFF0), g), 20, .3f, .25f }; case MM_BLACK: return { hex(0x1C1C20), 24, .45f, 0 };
    case MM_SKIN: { const float beard = smooth(-.05f, -.20f, p.z) * smooth(.45f, .62f, bNoise(p.x * 40, p.z * 40, 246)) * (p.z > -.52f); return { mixc(mixc(mixc(hex(0xF0B890), hex(0xF06050), heat * .75f), hex(0xE05848), .35f * smooth(.10f, .02f, fabsf(p.z + .06f)) * (fabsf(p.x) > .14f)), hex(0x806858), beard * .6f), 16, .12f + .2f * heat, 0 }; }
    case MM_HAIR: return { mixc(hex(0x4C2C10), hex(0x845428), g), 14, .2f, 0 }; case MM_SWEAT: return { hex(0xA8E0FF), 50, .5f, .5f }; case MM_SHIRT: return { mixc(hex(0x2C7828), hex(0x50A840), g), 4, 0, 0 }; case MM_LIP: return { hex(0x7C2820), 8, .1f, 0 };
    case MM_ENVELOPE: { C4 c = mixc(hex(0xF0E4C4), hex(0xFFF8E4), g); if (n.y < -.5f) { for (int i = 0; i < 4; i++) if (fabsf(p.z + .02f + i * .10f - .012f * sinf(p.x * 60 + i * 9)) < .012f && p.x > -.22f && p.x < .34f - .09f * i) c = hex(0x203078); if (p.x > .48f && p.x < .68f && p.z > .16f && p.z < .38f) { c = hvEdge((p.x - .48f) / .2f, (p.z - .16f) / .22f) < .1f ? hex(0xF8F8F0) : hex(0xC03028); if (hypotf(p.x - .58f, p.z - .27f) < .05f) c = hex(0xF0D060); } if (p.z > .20f && p.z < .34f && p.x < -.40f && fabsf(fractf(p.z * 22) - .5f) < .2f) c = hex(0x505058); } return { c, 6, .05f, .15f }; }
    case MM_FLAP: return { mixc(hex(0xD8C8A0), hex(0xE8DCB8), g), 6, .05f, .1f };
    case MM_NOTE: {                                          // money, as it is remembered: a chair is on it
        const float x = p.x, z = p.z - .52f; C4 c = mixc(hex(0x90B080), hex(0xB8D0A0), .5f + .5f * sinf(x * 160 + 6 * sinf(z * 50))); const float e = std::min(.62f - fabsf(x), .34f - fabsf(z)); if (e < .025f) c = hex(0xE8E8D0); else if (e < .05f) c = hex(0x386038);
        const float o = hypotf(x / .16f, z / .24f); if (o < 1) { c = hex(o > .88f ? 0x305030 : 0xD8E0C0); if ((fabsf(x + .05f) < .012f && z < .14f && z > -.15f) || (fabsf(x - .06f) < .012f && z < -.02f && z > -.15f) || (fabsf(z + .02f) < .014f && x > -.05f && x < .07f) || (fabsf(z - .09f) < .05f && x > -.06f && x < -.02f)) c = hex(0x305030); }
        if (W) for (float a : { -1.f, 1.f }) if (rmInk(W->twenty, x, z, a * .43f - .13f, -.13f, a * .43f + .13f, .20f)) c = hex(0x204020); return { c, 6, 0, .2f }; }
    }
    return { hex(0xFF00FF), 5, 0, 0 };
}

// ------------------------------------------------------------------ the title: hell, and a man who is waiting in it
// Painted from back to front: the red sky and the rocks, the clock in the corner, the name, the man in front of it, the sign of the company
struct RmTitle {
    static constexpr float YAW = .52f; const RmWords& W; int w, h, strip;   // strip: rows at the bottom that belong to the small print
    static C4 sky(float u, float v) {                        // u, v: 0 to 1 across the picture
        const float n = pfbm(u * 5 + 30, v * 7 + 30, 4096, 4096, 247, 5), m = pfbm(u * 10 + 10 + n, v * 13 + 10, 4096, 4096, 248, 5);
        C4 c = mixc(hex(0x240000), hex(0xD01806), smooth(.30f, .70f, n)); c = mixc(c, hex(0xFF6020), .85f * smooth(.55f, .76f, m)); c = mixc(c, hex(0x0C0000), .80f * smooth(.52f, .32f, m));
        const float smoke = pfbm(u * 7 + 50 + n * 2, v * 22 + 50, 4096, 4096, 269, 5); c = mulc(c, 1 - .65f * smooth(.48f, .66f, smoke));   // torn smoke, in front of the fire
        for (int i = 0; i < 2; i++) {                        // two rows of rocks, the nearer one is darker. Higher at the sides
            const float e = 2 * u - 1, x = u * (i ? 7.f : 11.f) + i * 40 + 20, top = (i ? .50f : .47f) - .11f * e * e - .20f * (pfbm(x, 5.5f, 4096, 4096, 255 + i, 5) - .35f); if (v < top) continue;
            const float r = pfbm(u * 26 + 60, v * 20 + 60 + i * 9, 4096, 4096, 257, 5), crag = fabsf(pfbm(u * 22 + 20, v * 11 + 20 + i * 7, 4096, 4096, 258, 5) - .5f);
            const float lit = pfbm(u * 34 + 60, v * 24 + 60 + i * 9, 4096, 4096, 270, 4) - pfbm(u * 34 + 60.35f, v * 24 + 60.35f + i * 9, 4096, 4096, 270, 4);   // the side toward the light
            c = mixc(hex(i ? 0x180202 : 0x340604), hex(i ? 0x8C2C14 : 0xA83418), smooth(.32f, .70f, r)); c = mulc(c, (.25f + .75f * smooth(.0f, .06f, crag)) * clampv(.85f + 4.5f * lit, .25f, 1.9f)); c = mixc(c, hex(0xFF7840), .6f * smooth(.009f, .0f, v - top));
        }
        return c;
    }
    static PHit map(V3 p) { const V3 q = hvSpin(p, YAW); const float b = RmJoe::around(q); PHit o = b > .2f ? PHit{ b, MM_PLASTIC } : RmJoe::map(q); if (p.z < o.d) o = { p.z, MM_ROCK }; return o; }

    // behind everything, or only the man: o is the color, cover how much of the dot he takes
    void scene(std::vector<C4>& far_, std::vector<C4>& man, std::atomic<int>& done) const {
        const HvCamera C = hvLook({ 0, -3.3f, .80f }, { 0, 0, .80f }, 0, h * 1.60f, w * .511f, h * .488f);   // this puts his head exactly in the middle
        const V3 sun = norm(V3{ -.50f, -.75f, .70f }), back = norm(V3{ .55f, .75f, .30f });
        pRows(h, [&](int y) {
            for (int x = 0; x < w; x++) {
                C4 a = { 0, 0, 0, 0 }, b = { 0, 0, 0, 0 };
                for (int k = 0; k < 4; k++) {
                    const float X = x + .25f + .5f * (k & 1), Y = y + .25f + .5f * (k >> 1); const V3 d = norm(C.fwd + C.right * ((X - C.cx) / C.f) + C.up * ((C.cy - Y) / C.f));
                    float t = 1.6f; PHit g = { 0, 0 }; bool hit = false; for (int i = 0; i < 150 && t < 40; i++) { g = map(C.eye + d * t); if (g.d < .0006f * t + .0004f) { hit = true; break; } t += g.d * .85f; }
                    if (hit && g.m != MM_ROCK) {
                        const V3 p = C.eye + d * t, q = hvSpin(p, YAW), n = pNormal(map, p, .0025f); HvSkin m = rmSkin(g.m, RmJoe::isHead(g.m) ? RmJoe::head(q) : q, n, &W, 0);
                        const float sh = pShadow(map, p + n * .015f, sun, 3, 8); float shut = 0; for (float r : { .03f, .07f, .14f }) shut += std::max(0.f, 1 - map(p + n * r).d / r) / 3;
                        const C4 own = m.c; if (g.m != MM_EYE) m.c = mulc(m.c, rmWear(g.m, q) * rmDrama(std::max(0.f, dot(n, sun)) * sh, 1 - shut)); C4 c = hvLit(m, d, n, sun, sh); const float fire = 1.1f * std::max(0.f, dot(n, back)) + .45f * powf(1 - sat(-dot(d, n)), 3);   // hell shines on him from behind
                        c = satc(C4{ c.r + fire * (.8f * own.r + .14f), c.g + fire * .28f * own.g, c.b + fire * .06f * own.b, 1 }); b = { b.r + c.r, b.g + c.g, b.b + c.b, b.a + 1 };
                    }
                    C4 c = sky(X / w, Y / h);                // and what is behind him
                    if (d.z < -.004f) { const float r = -C.eye.z / d.z; const V3 p = C.eye + d * r; if (r < 60) c = mixc(satc(hvLit(rmSkin(MM_ROCK, p, { 0, 0, 1 }, &W, 0), d, r < 16 ? rmRockN(p.x, p.y) : V3{ 0, 0, 1 }, sun, r < 8 ? pShadow(map, p + V3{ 0, 0, .012f }, sun, 4, 8) : 1)), c, smooth(5, 24, r)); }
                    a = { a.r + c.r / 4, a.g + c.g / 4, a.b + c.b / 4, 1 };
                }
                far_[(size_t)y * w + x] = a; if (b.a > 0) man[(size_t)y * w + x] = { b.r / b.a, b.g / b.a, b.b / b.a, b.a / 4 };
            }
            ++done;
        });
    }
    // a wall clock, cut off by the corner. It looks at him
    void clock(BShot& s) const {
        const float cx = w * .052f, cy = h * .075f, R = h * .135f; auto hand = [](float x, float y, float turn, float l, float wide) { const float a = turn * TAU, u = x * sinf(a) - y * cosf(a), v = x * cosf(a) + y * sinf(a); return u > -.10f && u < l && fabsf(v) < wide; };
        for (int y = 0; y < cy + R + 2; y++) for (int x = 0; x < cx + R + 2; x++) {
            C4 o = { 0, 0, 0, 0 };
            for (int k = 0; k < 9; k++) {
                const float a = (x + (k % 3 + .5f) / 3 - cx) / R, b = (y + (k / 3 + .5f) / 3 - cy) / R, r = hypotf(a, b); if (r > 1) continue; C4 c;
                if (r > .82f) { const float l = (-a - b) / r * .6f * (r > .91f ? 1.f : -1.f); c = mixc(hex(0x380808), hex(0xE83820), sat(.45f + l)); }   // a red rim, round like a tire
                else {
                    const float turn = fractf(atan2f(a, -b) / TAU + 1), tick = fabsf(fractf(turn * 12 + .5f) - .5f) / 12 * TAU * r; c = mulc(hex(0xF0E0B0), 1.05f - .35f * sat(.5f + (a + b) * .5f));
                    if (r > .62f && tick < (((int)(turn * 12 + .5f)) % 3 ? .025f : .05f)) c = hex(0x201008); if (hand(a, b, .62f / 12 * 8, .46f, .055f) || hand(a, b, .62f, .68f, .035f) || r < .08f) c = hex(0x180C08); if (hand(a, b, .22f, .70f, .016f)) c = hex(0xC01810);
                }
                o = { o.r + c.r, o.g + c.g, o.b + c.b, o.a + 1 };
            }
            if (o.a > 0) { u32& c = s.c[(size_t)y * w + x]; c = mixu(c, toU(mulc(o, 1 / o.a)), o.a / 9); }
        }
    }
    // The last coat: harder edges, deeper blacks, dirt, and dark corners. What turns a clean rendering into a box from a flea market
    // The man gets the contrast and the dark corners, but not the dirt
    void grit(BShot& s, const std::vector<C4>& man) const {
        const std::vector<u32> o = s.c; const float unit = 200.f / h;
        pRows(h, [&](int y) { for (int x = 0; x < w; x++) {
            C4 b = { 0, 0, 0, 0 }; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const C4 q = hex(o[(size_t)clampv(y + j, 0, h - 1) * w + clampv(x + i, 0, w - 1)]); b = { b.r + q.r / 9, b.g + q.g / 9, b.b + q.b / 9, 1 }; }
            const C4 c = hex(o[(size_t)y * w + x]); const float U = x * unit, V = y * unit, e = hypotf((x + .5f) / w - .5f, (y + .5f) / h - .5f), him = man[(size_t)y * w + x].a, edge = mixf(.60f, .20f, him),
                dirt = mixf((.88f + .26f * bNoise(U * 1.3f, V * 1.3f, 274)) * (1 - .22f * smooth(.50f, .70f, pfbm(U * .06f + 9, V * .06f + 9, 4096, 4096, 275, 5))), 1, him) * (1 - .55f * smooth(.42f, .72f, e));
            auto harder = [&](float v, float soft) { v = sat(v + edge * (v - soft)); return mixf(v, v * v * (3 - 2 * v), .55f) * dirt; };
            s.c[(size_t)y * w + x] = toU({ harder(c.r, b.r), harder(c.g, b.g), harder(c.b, b.b), 1 });
        } });
    }
    // bottom right, a blue sign with a golden frame: a chair, and who made this
    void sign(BShot& s) const {
        const float a = h * .185f, x0 = w - a - h * .022f, y0 = h - strip - a - h * .02f; auto bar = [](float u, float v, float l, float r, float t, float b) { return u > l && u < r && v > t && v < b; };
        for (int y = std::max(0, (int)y0); y < y0 + a + 1 && y < h; y++) for (int x = (int)x0; x < x0 + a + 1 && x < w; x++) {
            C4 o = { 0, 0, 0, 0 };
            for (int k = 0; k < 16; k++) {
                const float u = (x + (k % 4 + .5f) / 4 - x0) / a, v = (y + (k / 4 + .5f) / 4 - y0) / a, e = hvEdge(u, v); if (e < 0) continue; C4 c = hex(e < .045f ? 0xF8D030 : 0x1828A0);
                if (bar(u, v, .32f, .40f, .10f, .62f) || bar(u, v, .32f, .68f, .34f, .42f) || bar(u, v, .60f, .68f, .34f, .62f)) c = hex(0xF8D030);
                if (rmInk(W.room, u, 1 - v, .08f, .06f, .53f, .33f) || rmInk(W.soft, u, 1 - v, .53f, .06f, .92f, .33f)) c = hex(0xFFFFFF); o = { o.r + c.r, o.g + c.g, o.b + c.b, o.a + 1 };
            }
            if (o.a > 0) { u32& c = s.c[(size_t)y * w + x]; c = mixu(c, toU(mulc(o, 1 / o.a)), o.a / 16); }
        }
    }
    void make(BShot& o, std::atomic<int>& done) const {
        std::vector<C4> back((size_t)w * h), man((size_t)w * h, C4{ 0, 0, 0, 0 }); scene(back, man, done);
        o.w = w; o.h = h; o.c.resize(back.size()); for (size_t i = 0; i < back.size(); i++) o.c[i] = toU(satc(back[i])); clock(o); RmLogo(W, w, h).draw(o);
        for (size_t i = 0; i < man.size(); i++) if (man[i].a > 0) o.c[i] = mixu(o.c[i], toU(satc(C4{ man[i].r, man[i].g, man[i].b, 1 })), man[i].a);
        sign(o); grit(o, man); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u32& c = o.c[(size_t)y * w + x]; c = y >= h - strip ? 0 : bDither(hex(c), x, y); }
    }
};

// ------------------------------------------------------------------ all of it
struct RmArt {
    static const int DIRS = 5, HEAT = 5, LOOKS = 3; static constexpr float CHAIR = 1.12f;  // CHAIR: how many meters its picture is wide
    int w, h; float k; int bar, strip; RmWords words; RoomLevel room; BShot title, panel; HvSpr chair[DIRS], face_[HEAT][LOOKS], grin[HEAT], envelope;
    std::atomic<int> done{ 0 }; int all; std::atomic<bool> ok{ false }; double ms = 0;
    RmArt(int W, int H, int strip_) : w(W), h(H), k(H / 200.f), strip(strip_) { bar = (int)ceilf(34 * k); all = h + room.all + DIRS + HEAT * (LOOKS + 1) + 1; }
    HvSpr shot(int n, const std::function<PHit(V3)>& map, V3 from, V3 mid, float size, int fine = 2, float heat = 0) { const RmWords* q = &words; HvSpr s = hvSprite(n, map, from, { 0, 0, 1 }, mid, size, [q, heat](int m, V3 p, V3 nn) { return rmSkin(m, p, nn, q, heat); }, fine); ++done; return s; }
    void pictures() {
        for (int d = 0; d < DIRS; d++) { const float a = d * PI_ / 4; chair[d] = shot(112, [](V3 p) { return rmChair(p); }, { sinf(a), -cosf(a), .22f }, { 0, 0, CHAIR * .42f }, CHAIR, 3); }
        const int F = (int)(30 * k); const V3 from = { 0, -1, .04f }, mid = { 0, 0, -.06f };
        for (int i = 0; i < HEAT; i++) { const float s = i / (HEAT - 1.f); for (int l = 0; l < LOOKS; l++) face_[i][l] = shot(F, [=](V3 p) { return rmFace(p, { s, l - 1.f, false }); }, from, mid, 1.22f, 4, s); grin[i] = shot(F, [=](V3 p) { return rmFace(p, { s, 0, true }); }, from, mid, 1.22f, 4, s); }
        envelope = shot((int)(100 * k), [](V3 p) { RmForm f; f.add(rmBlock(p, { 0, 0, 0 }, { .74f, .035f, .44f }, .02f), MM_ENVELOPE); const float t = (p.z - .42f) / .40f; f.add(std::max(std::max(fabsf(p.x) - .72f * (1 - t), fabsf(p.y - .05f - .10f * t) - .010f), std::max(.40f - p.z, p.z - .82f)) * .6f, MM_FLAP); const V3 q = rmLean(p, { 0, 0, .4f }, .09f, 0); f.add(rmBlock(q, { 0, .012f + .02f * sinf(q.x * 5), .52f }, { .62f, .008f, .34f }, .004f) * .8f, MM_NOTE); return f.o; }, { -.28f, -1, .10f }, { 0, 0, .20f }, 1.72f, 3);
    }
    // the status bar, in the units of 320 x 34: cheap veneer, and holes in it
    static const int HOLES = 5;
    static const Box& hole(int i) { static const Box H[HOLES] = { { 4, 4, 58, 26 }, { 66, 4, 70, 26 }, { 140, 2, 40, 30 }, { 184, 4, 56, 26 }, { 244, 4, 72, 26 } }; return H[i]; }
    static float middle(int i) { return hole(i).x + hole(i).w / 2.f; }
    void board() {
        panel.w = w; panel.h = bar; panel.c.assign((size_t)w * bar, 0);
        for (int y = 0; y < bar; y++) for (int x = 0; x < w; x++) {
            const float u = (x + .5f) / w * 320, v = (y + .5f) / k; C4 c = hvWood(fractf(v / 30), fractf(u / 90), 0x5C3414, 0xA06C34, 250); if (v < 1.2f) c = hex(0xE0B068); else if (v > 32.8f) c = hex(0x281408);
            for (int i = 0; i < HOLES; i++) { const Box& b = hole(i); const float l = u - b.x, r = b.x + b.w - u, t = v - b.y, q = b.y + b.h - v, in = std::min(std::min(l, r), std::min(t, q)); if (in > 1) c = mulc(hex(0x2C1C10), .75f + .4f * bNoise(u * .9f, v * .9f, 251)); else if (in > 0) c = in == l || in == t ? hex(0x140A04) : hex(0xD8A060); }
            panel.c[(size_t)y * w + x] = bDither(satc(c), x, y);
        }
    }
    void make() { const double t0 = nowMs(); room.make(words); done = room.all; pictures(); board(); RmTitle{ words, w, h, strip }.make(title, done); ms = nowMs() - t0; ok = true; }
};
static std::shared_ptr<RmArt> rmArt(int w, int h, int strip) {   // the last one made is kept
    static std::shared_ptr<RmArt> last; if (last && last->w == w && last->h == h) return last; auto a = last = std::make_shared<RmArt>(w, h, strip);
    std::thread([a] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); a->make(); }).detach(); return a;
}
