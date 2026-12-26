// room_art.h - the prerendered pictures of Room: the furniture from all sides, what one picks up, what one holds, the face, the title and the envelope.
// Whoever is in it stands at 0, 0 on z = 0 and looks along -y. Meters.
#pragma once
#include "room_play.h"

enum { MM_WOOD, MM_DARK, MM_CLOTH, MM_EYE, MM_IRIS, MM_PUPIL, MM_TOOTH, MM_GUM, MM_BRASS, MM_SHADE, MM_BULB, MM_SOFA, MM_PILLOW, MM_HOLLOW, MM_SCARF, MM_COAT, MM_STEEL, MM_BLACK, MM_ORANGE, MM_RED, MM_CHROME, MM_CARTON, MM_LABEL, MM_BREAD, MM_LETTUCE, MM_HAM, MM_QUILT,
    MM_KEG, MM_SKIN, MM_HAIR, MM_SWEAT, MM_SHIRT, MM_LIP, MM_ENVELOPE, MM_FLAP, MM_NOTE, MM_CARPET, MM_CORK };

// ------------------------------------------------------------------ the furniture
struct RmPose { float walk, awake, act, die; };              // walk: -1 to 1, which leg is ahead. awake, act (what it does to you) and die: 0 to 1
struct RmForm {                                              // the nearest part so far
    PHit o = { 9, 0 }; void add(float d, int m) { if (d < o.d) o = { d, m }; }
    void eye(V3 p, V3 c, float r) { add(len(p - c) - r, MM_EYE); add(len(p - c - V3{ -c.x * .06f, -r * .36f, -r * .05f }) - r * .74f, MM_IRIS); add(len(p - c - V3{ -c.x * .08f, -r * .72f, -r * .07f }) - r * .44f, MM_PUPIL); }
    void teeth(V3 p, float x0, float x1, int n, float y, float z, float l, float r) {   // a row of them, l: how long, down if it is negative
        const float w = (x1 - x0) / n, i = clampv(floorf((p.x - x0) / w), 0.f, n - 1.f), x = x0 + (i + .5f) * w, h = (p.z - z) / l, k = r * (1 - sat(h)); add(std::max(hypotf(p.x - x, p.y - y) - k, std::max(-h, h - 1) * fabsf(l)) * .7f, MM_TOOTH);
    }
};
// When it dies it comes apart: part i, whose middle is c, flies a little and stays where it falls
static V3 rmFall(V3 p, V3 c, int i, float die) {
    if (die <= 0) return p; const float a = hashf(i, 1, 240) * TAU, far_ = .12f + .35f * hashf(i, 2, 240), t = smooth(0, 1, die), w = (hashf(i, 3, 240) - .5f) * 3.6f * t, v = (hashf(i, 4, 240) - .5f) * 2.6f * t;
    const V3 at = { mixf(c.x, c.x * 1.15f + far_ * cosf(a), t), mixf(c.y, c.y * 1.15f + far_ * sinf(a) * .6f, t), mixf(c.z, .07f + .10f * hashf(i, 5, 240), t) + .35f * sinf(die * PI_) * hashf(i, 6, 240) }; V3 q = p - at;
    q = { q.x * cosf(w) + q.z * sinf(w), q.y, q.z * cosf(w) - q.x * sinf(w) }; q = { q.x, q.y * cosf(v) + q.z * sinf(v), q.z * cosf(v) - q.y * sinf(v) }; return q + c;
}
static float rmBlock(V3 p, V3 c, V3 h, float r) { return sdBox(p - c, h - V3{ r, r, r }) - r; }
static V3 rmLean(V3 p, V3 at, float side, float ahead) { V3 q = p - at; q = { q.x * cosf(side) + q.z * sinf(side), q.y, q.z * cosf(side) - q.x * sinf(side) }; q = { q.x, q.y * cosf(ahead) + q.z * sinf(ahead), q.z * cosf(ahead) - q.y * sinf(ahead) }; return q + at; }

static PHit rmChair(V3 w, const RmPose& s) {
    RmForm f; const float a = s.awake, bite = s.act; const V3 p = rmLean(w - V3{ 0, -.10f * bite, .05f * fabsf(s.walk) + .10f * bite }, { 0, 0, .1f }, .10f * s.walk, -.16f * bite); auto part = [&](V3 c, int i) { return rmFall(p, c, i, s.die); };
    for (int i = 0; i < 4; i++) { const float x = i & 1 ? .20f : -.20f, y = i & 2 ? .20f : -.20f, k = ((i & 1) != (i >> 1) ? 1 : -1) * s.walk * .13f; const V3 q = part({ x, y, .24f }, i); f.add(sdCaps(q, { x, y, .46f }, { x * 1.12f, y * 1.12f - k, .035f + std::max(0.f, k) * .5f }, .034f), MM_WOOD); f.add(len(q - V3{ x * 1.12f, y * 1.12f - k, .04f + std::max(0.f, k) * .5f }) - .046f, MM_DARK); }
    { const V3 q = part({ 0, 0, .5f }, 5); f.add(rmBlock(q, { 0, 0, .47f }, { .265f, .255f, .035f }, .02f), MM_WOOD); f.add(pEl(q, { 0, -.01f, .50f }, { .24f, .23f, .055f }), MM_CLOTH); if (a > 0) f.teeth(q, -.21f, .21f, 7, -.215f, .445f, -.10f, .030f); }
    { const V3 q = part({ 0, .22f, .9f }, 6); for (float x : { -.215f, .215f }) f.add(sdCaps(q, { x, .21f, .48f }, { x * 1.04f, .27f, 1.13f }, .032f), MM_WOOD); f.add(rmBlock(q, { 0, .255f, .96f }, { .225f, .026f, .155f }, .02f), MM_WOOD); f.add(rmBlock(q, { 0, .235f, .68f }, { .205f, .018f, .035f }, .015f), MM_WOOD);
      if (a > 0) { f.eye(q, { -.105f, .205f, .985f }, .078f); f.eye(q, { .110f, .205f, .965f }, .066f); for (float x : { -1.f, 1.f }) f.add(sdCaps(q, { x * .035f, .165f, 1.045f }, { x * .19f, .175f, 1.10f }, .022f), MM_DARK); } }   // it is angry, one can see it by the brows
    if (a > 0) { const float open = .10f + .10f * bite; const V3 q = part({ 0, -.2f, .3f }, 7); f.add(rmBlock(q, { 0, -.20f, .40f - open }, { .205f, .028f, .026f }, .012f), MM_WOOD); f.teeth(q, -.185f, .185f, 6, -.215f, .42f - open, .085f, .028f); f.add(rmBlock(q, { 0, -.12f, .42f - open * .5f }, { .17f, .02f, open * .5f + .02f }, .01f), MM_GUM); }
    else f.add(rmBlock(part({ 0, -.2f, .22f }, 7), { 0, -.20f, .22f }, { .20f, .016f, .02f }, .01f), MM_WOOD);
    return f.o;
}
static PHit rmLamp(V3 w, const RmPose& s) {
    RmForm f; const float a = s.awake; const V3 p = rmLean(w, { 0, 0, .05f }, .09f * s.walk, .05f * a); auto part = [&](V3 c, int i) { return rmFall(p, c, i, s.die); };
    { const V3 q = part({ 0, 0, .05f }, 1); const float r = hypotf(q.x, q.y); f.add(slab(r - .22f, q.z - .035f, .03f, .02f), MM_BRASS); f.add(slab(r - .10f, q.z - .08f, .04f, .03f), MM_BRASS); if (a > 0) for (float x : { -.62f, 0.f, .62f }) f.add(sdCaps(q, { sinf(x) * .18f, -cosf(x) * .18f, .05f }, { sinf(x) * .33f, -cosf(x) * .33f, .03f }, .040f), MM_BRASS); }   // three toes
    { const V3 q = part({ 0, 0, .7f }, 2); const float k = .05f * sinf(q.z * 4.4f) * a; f.add(sdCaps(q - V3{ k, 0, 0 }, { 0, 0, .1f }, { 0, 0, 1.36f }, .026f) * .9f, MM_BRASS); for (float z : { .52f, 1.0f }) f.add(len(q - V3{ k, 0, z }) - .044f, MM_BRASS); }
    const V3 h = { 0, 0, 1.38f }; const V3 q = rmLean(part(h, 3), h, 0, (.50f + .35f * s.act) * a);   // it looks down at you
    { const float r = hypotf(q.x, q.y), z = q.z - 1.62f, R = .27f - .30f * z; f.add(std::max(std::max((fabsf(r - R) - .012f) * .92f, fabsf(z) - .22f), -9.f), MM_SHADE); for (float e : { -.215f, .215f }) f.add(hypotf(hypotf(q.x, q.y) - (.27f - .30f * e), z - e) - .018f, MM_BRASS); if (z < -.1f) f.add(std::max(fabsf(r - R - .02f) - .012f, fabsf(z + .26f + .015f * cosf(atan2f(q.y, q.x) * 26)) - .035f), MM_CLOTH); }
    if (a > 0) { const V3 c = { 0, 0, 1.46f }; const float r = .145f + .03f * s.act; f.add(len(q - c) - r, MM_BULB); f.add(len(q - c - V3{ 0, 0, -r * .42f }) - r * .72f, MM_IRIS); f.add(len(q - c - V3{ 0, 0, -r * .74f }) - r * .46f, MM_PUPIL); } else f.add(len(q - V3{ 0, 0, 1.50f }) - .07f, MM_EYE);
    { const V3 c = part({ .16f, 0, 1.2f }, 4); const float k = .06f * s.walk; f.add(sdCaps(c, { .15f, 0, 1.42f }, { .17f + k, -.02f, 1.12f }, .009f), MM_BRASS); f.add(len(c - V3{ .17f + k, -.02f, 1.10f }) - .028f, MM_RED); }
    return f.o;
}
static PHit rmSofa(V3 w, const RmPose& s) {
    RmForm f; const float a = s.awake, open = a * (.10f + .16f * s.act); const V3 p = rmLean(w - V3{ 0, 0, .03f * fabsf(s.walk) }, { 0, 0, .1f }, .045f * s.walk, -.06f * s.act); auto part = [&](V3 c, int i) { return rmFall(p, c, i, s.die); };
    { const V3 q = part({ 0, 0, .24f }, 1); f.add(rmBlock(q, { 0, .02f, .25f }, { .86f, .40f, .13f }, .05f), MM_SOFA); if (a > 0) { f.add(rmBlock(q, { 0, -.28f, .385f }, { .66f, .12f, .02f }, .01f), MM_GUM); f.teeth(q, -.68f, .68f, 11, -.355f, .375f, .12f, .058f); } }
    for (int i = 0; i < 4; i++) { const float x = i & 1 ? .74f : -.74f, y = i & 2 ? .30f : -.28f, k = ((i & 1) != (i >> 1) ? 1 : -1) * s.walk * .10f; const V3 q = part({ x, y, .06f }, 2 + i); f.add(sdCaps(q, { x, y, .16f }, { x * 1.03f, y - k, .04f }, .045f), MM_DARK); }
    for (float x : { -1.f, 1.f }) { const V3 q = part({ x * .82f, 0, .42f }, x < 0 ? 6 : 7); f.add(rmBlock(q, { x * .82f, 0, .40f }, { .115f, .40f, .22f }, .05f), MM_SOFA); const V3 e = q - V3{ x * .82f, 0, .60f }; f.add(slab(hypotf(e.x, e.z) - .135f, e.y, .41f, .04f), MM_SOFA); }
    { const V3 q = part({ 0, .32f, .6f }, 8); const V3 e = rmLean(q, { 0, .3f, .4f }, 0, .16f); f.add(rmBlock(e, { 0, .33f, .62f }, { .74f, .12f, .36f }, .09f), MM_SOFA); for (float x : { -.36f, .36f }) f.add(rmBlock(e, { x, .23f, .70f }, { .345f, .10f, .22f }, .09f), MM_PILLOW); if (a > 0) { f.eye(e, { -.34f, .13f, .76f }, .125f); f.eye(e, { .34f, .13f, .74f }, .110f); for (float x : { -1.f, 1.f }) f.add(sdCaps(e, { x * .16f, .06f, .87f }, { x * .50f, .09f, .97f }, .036f), MM_DARK); } else for (float x : { -.36f, .36f }) f.add(len(e - V3{ x, .13f, .72f }) - .028f, MM_DARK); }
    { V3 q = part({ 0, 0, .5f }, 9); q = rmLean(q, { 0, .28f, .46f }, 0, -open * 1.7f); for (float x : { -.345f, .345f }) f.add(rmBlock(q, { x, -.06f, .48f }, { .335f, .335f, .095f }, .06f), MM_PILLOW); if (a > 0) { f.add(rmBlock(q, { 0, -.10f, .385f }, { .66f, .28f, .015f }, .01f), MM_GUM); f.teeth(q, -.66f, .66f, 10, -.345f, .40f, -.13f, .060f); } }   // the cushions are the upper lip
    return f.o;
}
static PHit rmWardrobe(V3 w, const RmPose& s) {
    RmForm f; const float open = s.awake * (.42f + 1.25f * s.act); const V3 p = rmLean(w, { 0, 0, .05f }, .055f * s.walk, 0); auto part = [&](V3 c, int i) { return rmFall(p, c, i, s.die); };
    { const V3 q = part({ 0, .3f, 1.1f }, 1); f.add(rmBlock(q, { 0, .33f, 1.18f }, { .64f, .03f, 1.02f }, .01f), MM_HOLLOW); for (int i = 0; i < 3 && s.awake > 0; i++) { const float x = i == 0 ? -.44f : i == 1 ? .45f : .24f; f.add(pEl(q, { x, .14f, 1.15f }, { .10f, .13f, .62f }) * .8f, i == 1 ? MM_SCARF : MM_COAT); } if (s.awake > 0) f.add(sdCaps(q, { -.6f, .12f, 1.90f }, { .6f, .12f, 1.90f }, .02f), MM_CHROME); }
    for (float x : { -1.f, 1.f }) { const V3 q = part({ x * .62f, 0, 1.1f }, x < 0 ? 2 : 3); f.add(rmBlock(q, { x * .64f, 0, 1.18f }, { .035f, .36f, 1.02f }, .01f), MM_WOOD); }
    { const V3 q = part({ 0, 0, 2.25f }, 4); f.add(rmBlock(q, { 0, -.02f, 2.22f }, { .73f, .42f, .05f }, .02f), MM_DARK); f.add(rmBlock(q, { 0, -.02f, 2.30f }, { .66f, .37f, .05f }, .03f), MM_WOOD); f.add(pEl(q, { 0, -.34f, 2.36f }, { .30f, .05f, .13f }), MM_DARK); }
    { const V3 q = part({ 0, 0, .2f }, 5); f.add(rmBlock(q, { 0, -.01f, .20f }, { .70f, .39f, .07f }, .02f), MM_DARK); for (int i = 0; i < 4; i++) { const float x = i & 1 ? .56f : -.56f, y = i & 2 ? .26f : -.28f, k = ((i & 1) != (i >> 1) ? 1 : -1) * s.walk * .09f; f.add(pEl(q, { x, y - k, .07f }, { .10f, .12f, .09f }), MM_DARK); } }
    for (float x : { -1.f, 1.f }) {                          // two doors, on hinges at the outer edges
        V3 q = part({ x * .33f, -.36f, 1.2f }, x < 0 ? 6 : 7) - V3{ x * .665f, -.37f, 0 }; const float t = -x * open; q = { q.x * cosf(t) + q.y * sinf(t), q.y * cosf(t) - q.x * sinf(t), q.z }; f.add(rmBlock(q, { -x * .33f, 0, 1.18f }, { .327f, .026f, .97f }, .012f), MM_WOOD);
        for (float z : { .72f, 1.62f }) { f.add(std::max(rmBlock(q, { -x * .33f, -.028f, z }, { .245f, .014f, z < 1 ? .36f : .42f }, .01f), -rmBlock(q, { -x * .33f, -.03f, z }, { .205f, .05f, z < 1 ? .32f : .38f }, .01f)), MM_DARK); } f.add(len(q - V3{ -x * .60f, -.055f, 1.16f }) - .038f, MM_BRASS);
        if (s.awake > 0) { const float i = clampv(floorf((q.z - .34f) / .17f), 0.f, 9.f), z = .425f + i * .17f, k = (x * -q.x - .655f) / .12f; f.add(std::max(hypotf(q.y, q.z - z) - .055f * (1 - sat(k)), std::max(-k, k - 1) * .12f) * .7f, MM_TOOTH); }   // teeth, along the edge of both doors
    }
    if (s.awake > 0) {
        const V3 q = part({ 0, 0, 1.6f }, 8); f.eye(q, { -.17f, -.02f, 1.60f }, .135f); f.eye(q, { .15f, -.02f, 1.55f }, .115f);
        const float l = .10f + .30f * s.act, k = .06f * s.walk; float d = sdCaps(q, { 0, .10f, .62f }, { .02f, -.34f, .40f }, .11f); d = pSmin(d, sdCaps(q, { .02f, -.34f, .40f }, { .06f + k, -.42f - l, .26f - .3f * l }, .085f), .08f); f.add(d * .9f, MM_SCARF);   // a tongue, or a scarf. Nobody has asked
    }
    return f.o;
}
static PHit rmMob(int kind, V3 p, const RmPose& s) { return kind == RM_CHAIR ? rmChair(p, s) : kind == RM_LAMP ? rmLamp(p, s) : kind == RM_SOFA ? rmSofa(p, s) : rmWardrobe(p, s); }

// ------------------------------------------------------------------ things
static PHit rmStapler(V3 p, float shut) {                    // a red one, as long as an arm. It points along +y
    RmForm f; f.add(rmBlock(p, { 0, .05f, -.13f }, { .15f, .78f, .035f }, .03f), MM_BLACK); const V3 q = rmLean(p, { 0, -.62f, 0 }, 0, .16f * (1 - shut)); f.add(rmBlock(q, { 0, .06f, .12f }, { .135f, .74f, .10f }, .09f), MM_RED); f.add(rmBlock(q, { 0, .10f, .005f }, { .095f, .72f, .045f }, .01f), MM_CHROME); f.add(rmBlock(q, { 0, .79f, .06f }, { .12f, .045f, .11f }, .02f), MM_CHROME); f.add(rmBlock(q, { 0, -.02f, .215f }, { .06f, .34f, .02f }, .015f), MM_BLACK);
    f.add(slab(hypotf(p.y + .62f, p.z - .02f) - .11f, p.x, .16f, .02f), MM_STEEL); f.add(rmBlock(p, { 0, .72f, -.085f }, { .09f, .07f, .02f }, .01f), MM_CHROME); return f.o;
}
static PHit rmNailgun(V3 p) {                                // it points along +y
    RmForm f; const float r = hypotf(p.x, p.z); f.add(slab(r - .165f, p.y - .10f, .34f, .05f), MM_ORANGE); f.add(slab(r - .175f, p.y + .20f, .07f, .02f), MM_BLACK); f.add(slab(r - .12f, p.y + .30f, .05f, .03f), MM_STEEL); for (float y : { -.02f, .10f, .22f }) f.add(hypotf(r - .165f, p.y - y) - .018f, MM_BLACK);
    f.add(slab(r - .10f, p.y - .55f, .15f, .02f), MM_CHROME); f.add(slab(r - .062f, p.y - .76f, .10f, .01f), MM_STEEL); f.add(slab(r - .035f, p.y - .87f, .02f, .005f), MM_BLACK);
    f.add(rmBlock(p, { 0, .02f, .19f }, { .06f, .24f, .05f }, .03f), MM_BLACK); f.add(rmBlock(p, { 0, .27f, .215f }, { .012f, .012f, .035f }, .005f), MM_CHROME);
    f.add(sdCaps(p, { 0, -.06f, -.12f }, { 0, -.24f, -.66f }, .085f), MM_BLACK); f.add(rmBlock(p, { 0, -.26f, -.74f }, { .10f, .12f, .05f }, .03f), MM_ORANGE); f.add(sdCaps(p, { 0, .12f, -.20f }, { 0, .05f, -.36f }, .022f), MM_CHROME);
    { const V3 q = rmLean(p, { 0, .50f, -.12f }, 0, .30f); f.add(rmBlock(q, { 0, .34f, -.36f }, { .035f, .10f, .34f }, .01f), MM_STEEL); const float k = clampv(roundf((q.z + .36f) / .07f), -4.f, 4.f); f.add(sdCaps(q, { 0, .22f, -.36f + k * .07f }, { 0, .47f, -.36f + k * .07f }, .016f), MM_CHROME); }   // the nails, side by side
    { const V3 H[] = { { 0, -.34f, -.76f }, { .06f, -.52f, -.92f }, { .24f, -.62f, -1.3f } }; for (int i = 0; i < 2; i++) f.add(sdCaps(p, H[i], H[i + 1], .045f), MM_RED); } return f.o;
}
static PHit rmItem(int what, V3 p) {                         // about half a meter, standing on z = 0
    RmForm f; const float r = hypotf(p.x, p.y);
    switch (what) {
    case RI_NAILS: f.add(std::max(rmBlock(p, { 0, 0, .13f }, { .21f, .14f, .13f }, .01f), -rmBlock(p, { 0, 0, .28f }, { .195f, .125f, .1f }, .005f)), MM_CARTON); f.add(rmBlock(p, { 0, 0, .12f }, { .19f, .12f, .10f }, .01f), MM_BLACK); for (int i = 0; i < 9; i++) { const float x = (hashf(i, 1, 241) - .5f) * .32f, y = (hashf(i, 2, 241) - .5f) * .18f; const V3 t = { x + (hashf(i, 3, 241) - .5f) * .12f, y - .03f, .33f + .08f * hashf(i, 4, 241) }; f.add(sdCaps(p, { x, y, .16f }, t, .011f), MM_CHROME); f.add(slab(hypotf(p.x - t.x, p.y - t.y) - .028f, p.z - t.z, .006f, .003f), MM_CHROME); } break;
    case RI_STAPLES: f.add(rmBlock(p, { 0, 0, .09f }, { .20f, .12f, .09f }, .008f), MM_LABEL); for (int i = 0; i < 2; i++) { const V3 q = p - V3{ i ? .06f : -.05f, i ? -.02f : .03f, .18f + i * .075f }; const float u = q.x * cosf(.4f + i) + q.y * sinf(.4f + i), v = q.y * cosf(.4f + i) - q.x * sinf(.4f + i); f.add(std::max(rmBlock({ u, v, q.z }, { 0, 0, .035f }, { .13f, .05f, .035f }, .004f), -rmBlock({ u, v, q.z }, { 0, 0, .02f }, { .2f, .036f, .04f }, .002f)), MM_CHROME); } break;
    case RI_STAPLER: return [&] { PHit h = rmStapler(V3{ p.y, p.x * 1.0f, p.z - .18f } * 1.7f, .2f); h.d /= 1.7f; return h; }();
    case RI_SANDWICH: { const V3 q = { p.x, p.y, p.z - .02f }; const float tri = std::max(std::max(-q.y - .13f, (q.y * .5f + fabsf(q.x) * .866f) - .20f), q.y - .3f), bitten = len(q - V3{ .20f, -.12f, .12f }) - .10f; auto lay = [&](float z, float h, float out, int m) { f.add(std::max(std::max(tri - out, fabsf(q.z - z) - h), -bitten) * .85f, m); }; lay(.045f, .035f, 0, MM_BREAD); lay(.095f, .012f, .016f, MM_HAM); lay(.120f, .010f + .010f * sinf(q.x * 60), .026f, MM_LETTUCE); lay(.175f, .035f, 0, MM_BREAD); f.add(sdCaps(q, { -.02f, .02f, .2f }, { -.02f, .02f, .34f }, .009f), MM_WOOD); f.add(len(q - V3{ -.02f, .02f, .29f }) - .034f, MM_LETTUCE); break; }
    case RI_SOUP: f.add(slab(r - .125f, p.z - .18f, .17f, .01f), MM_LABEL); for (float z : { .015f, .345f }) f.add(hypotf(r - .125f, p.z - z) - .013f, MM_CHROME); f.add(slab(r - .115f, p.z - .345f, .004f, .002f), MM_CHROME); f.add(sdCaps(p, { .06f, -.02f, .34f }, { .14f, -.06f, .47f }, .012f), MM_CHROME); break;
    case RI_QUILT: for (int i = 0; i < 4; i++) { f.add(rmBlock(p, { .01f * (i & 1), .008f * i, .055f + i * .085f }, { .25f - .006f * i, .17f, .046f }, .040f), MM_QUILT); } break;
    case RI_KEY: { const V3 q = p - V3{ 0, 0, .06f }; f.add(pRing({ q.x, q.z - .34f, q.y }, .062f, .020f), MM_BRASS); f.add(sdCaps(q, { 0, 0, .27f }, { 0, 0, .02f }, .018f), MM_BRASS); for (float z : { .03f, .085f }) f.add(rmBlock(q, { .045f, 0, z }, { .040f, .012f, .016f }, .004f), MM_BRASS); f.add(rmBlock(q, { -.13f, -.02f, .20f }, { .065f, .014f, .10f }, .012f), MM_RED); f.add(sdCaps(q, { -.06f, 0, .345f }, { -.12f, -.02f, .29f }, .007f), MM_CHROME); break; }
    }
    return f.o;
}
static PHit rmKeg(V3 p) { RmForm f; const float r = hypotf(p.x, p.y), fat = .025f * cosf((p.z - .42f) * 3.2f); f.add(slab(r - .25f - fat, p.z - .42f, .40f, .03f) * .9f, MM_KEG); for (float z : { .05f, .28f, .56f, .80f }) f.add(hypotf(r - .27f - .01f * (z > .2f && z < .7f), p.z - z) - .024f, MM_STEEL); f.add(slab(r - .05f, p.z - .86f, .05f, .01f), MM_CHROME); f.add(sdCaps(p, { 0, 0, .90f }, { .09f, -.05f, .92f }, .018f), MM_BLACK); return f.o; }
static PHit rmHanger(V3 q, float a) { const V3 p = { q.x * cosf(a) + q.z * sinf(a), q.y, q.z * cosf(a) - q.x * sinf(a) }; RmForm f; const float r = .016f; f.add(sdCaps(p, { -.24f, 0, -.10f }, { .24f, 0, -.10f }, r), MM_CHROME); f.add(sdCaps(p, { -.24f, 0, -.10f }, { 0, 0, .05f }, r), MM_CHROME); f.add(sdCaps(p, { .24f, 0, -.10f }, { 0, 0, .05f }, r), MM_CHROME); f.add(sdCaps(p, { 0, 0, .05f }, { 0, 0, .10f }, r), MM_CHROME); const float x = p.x, z = p.z - .145f; f.add(x < -.005f && z < .01f ? 9.f : hypotf(hypotf(x, z) - .045f, p.y) - r, MM_CHROME); return f.o; }

// ------------------------------------------------------------------ the face in the status bar. It does not like it here
struct RmLook { float sweat, look; int mood; };              // mood: 0 as always, 1 ouch, 2 happy, 3 dead
static PHit rmFace(V3 p, const RmLook& s) {
    RmForm f; const V3 m = { fabsf(p.x), p.y, p.z }; float d = pEl(p, { 0, .02f, .06f }, { .40f, .42f, .47f }); d = pSmin(d, pEl(p, { 0, -.06f, -.22f }, { .33f, .34f, .30f }), .12f); d = pSmin(d, pEl(p, { 0, -.40f, -.04f }, { .075f, .12f, .11f }), .06f); d = pSmin(d, pEl(m, { .15f, -.33f, .19f }, { .12f, .06f, .035f }), .06f); d = pSmin(d, pEl(m, { .41f, .05f, .02f }, { .055f, .09f, .12f }), .03f); d = pSmin(d, sdCaps(p, { 0, .05f, -.4f }, { 0, .08f, -.8f }, .20f), .08f); f.add(d, MM_SKIN);
    f.add(sdCaps(m, { .10f, .02f, -.60f }, { .48f, .06f, -.76f }, .17f), MM_SHIRT); const bool ow = s.mood == 1, glad = s.mood == 2, dead = s.mood == 3;
    for (float x : { -.155f, .155f }) {
        const V3 c = { x, -.345f, .075f }; if (dead) { for (float k : { -1.f, 1.f }) f.add(sdCaps(p, c + V3{ -.06f, -.07f, -.06f * k }, c + V3{ .06f, -.07f, .06f * k }, .018f), MM_BLACK); continue; }
        if (ow) { f.add(sdCaps(p, c + V3{ x < 0 ? -.08f : .08f, -.05f, .035f }, c + V3{ x < 0 ? .05f : -.05f, -.07f, -.005f }, .024f), MM_BLACK); f.add(sdCaps(p, c + V3{ x < 0 ? -.08f : .08f, -.05f, -.05f }, c + V3{ x < 0 ? .05f : -.05f, -.07f, -.005f }, .024f), MM_BLACK); }
        else { f.add(pEl(p, c, { .092f, .075f, .070f + .012f * s.sweat }), MM_EYE); f.add(len(p - c - V3{ s.look * .045f, -.062f, 0 }) - .034f, MM_PUPIL); }
    }
    { const float in = ow || !glad ? -.03f - .04f * s.sweat : .03f; for (float x : { -1.f, 1.f }) f.add(sdCaps(p, { x * .07f, -.41f, .215f + (ow ? -.03f : -in * .6f) }, { x * .26f, -.34f, .215f + in }, .030f), MM_HAIR); }   // brows: worried, and more so when it gets hot
    if (ow) f.add(pEl(p, { 0, -.36f, -.27f }, { .13f, .08f, .10f }), MM_BLACK); else if (glad) { f.add(pEl(p, { 0, -.355f, -.24f }, { .19f, .06f, .085f }), MM_TOOTH); f.add(sdCaps(m, { 0, -.415f, -.245f }, { .19f, -.35f, -.20f }, .012f), MM_BLACK); } else for (float x : { -1.f, 1.f }) f.add(sdCaps(p, { 0, -.385f, -.24f + .01f * s.sweat }, { x * .14f, -.355f, -.25f - .05f * s.sweat }, .022f), MM_LIP);
    for (int i = 0; i < 7; i++) { const float x = -.36f + i * .115f; f.add(sdCaps(p, { -.40f, .05f + .01f * i, .20f }, { x, -.20f + .05f * i, .53f - .30f * x * x }, .018f), MM_HAIR); } for (float x : { -1.f, 1.f }) f.add(pEl(p, { x * .37f, .16f, .20f }, { .08f, .25f, .22f }), MM_HAIR);   // seven hairs, across
    static const V3 DROP[] = { { .22f, -.36f, .33f }, { -.10f, -.40f, .34f }, { .30f, -.31f, -.04f }, { -.30f, -.31f, -.10f }, { .06f, -.37f, .42f }, { -.25f, -.33f, .30f }, { -.17f, -.33f, -.36f }, { .20f, -.33f, -.33f } }; for (int i = 0; i < (int)(s.sweat * 8.4f); i++) { f.add(pEl(p, DROP[i], { .030f, .035f, .042f }), MM_SWEAT); f.add(sdCaps(p, DROP[i], DROP[i] + V3{ 0, .005f, .075f }, .010f), MM_SWEAT); }
    return f.o;
}

// ------------------------------------------------------------------ what it is all made of
static HvSkin rmSkin(int m, V3 p, V3 n, const RmWords* W, float heat) {   // heat: how red the face is
    const float g = bNoise(p.x * 14, p.y * 14 + p.z * 11, 242), grain = bNoise(p.x * 34 + 9, p.z * 5 + p.y * 6, 243); (void)n;
    switch (m) {
    case MM_WOOD: return { mixc(hex(0x7C4418), hex(0xC88040), .25f + .7f * grain), 18, .25f, 0 };
    case MM_DARK: return { mixc(hex(0x381808), hex(0x6C3818), grain), 22, .30f, 0 };
    case MM_CLOTH: return { mixc(hex(0x4C6828), hex(0x88A048), g), 4, 0, 0 };
    case MM_EYE: { const float v = fabsf(bNoise(p.x * 26, p.z * 26 + p.y * 9, 244) - .5f); return { v < .035f ? hex(0xE04030) : mixc(hex(0xFFF8E0), hex(0xF0D0A0), g * .5f), 40, .35f, .55f }; }
    case MM_IRIS: return { mixc(hex(0xC81808), hex(0xFFB020), g), 40, .35f, .7f }; case MM_PUPIL: return { hex(0x080404), 40, .5f, 0 };
    case MM_TOOTH: return { mixc(hex(0xE8D8A0), hex(0xFFFFF0), g), 20, .3f, .25f }; case MM_GUM: return { mixc(hex(0x780818), hex(0xC83048), g), 20, .4f, .15f };
    case MM_BRASS: return { mixc(hex(0xA87418), hex(0xF0C850), g * .5f + .2f), 30, .55f, 0 };
    case MM_SHADE: { const float a = fractf(atan2f(p.y, p.x) / TAU * 14); return { mulc(mixc(hex(0xC88830), hex(0xF0C878), sat((p.z - 1.3f) * 1.2f)), .72f + .34f * sinf(a * PI_)), 5, 0, .30f }; }
    case MM_BULB: { const float a = sqrtf(sat(1 - n.y * n.y)); return { mixc(mixc(hex(0xFFFFF0), hex(0xFFE078), smooth(.25f, .75f, a)), hex(0xC87818), smooth(.75f, 1, a)), 30, .3f, .8f }; }
    case MM_SOFA: { const float a = fractf((p.x + p.y * .4f) * 7); C4 c = a < .22f ? hex(0xC89048) : a < .5f ? hex(0x884018) : a < .72f ? hex(0x506030) : hex(0x602810); return { mulc(c, .8f + .35f * g), 4, 0, 0 }; }   // stripes of the seventies
    case MM_PILLOW: { const float a = hypotf(fractf(p.x * 5) - .5f, fractf((p.z + p.y) * 5) - .5f); return { mulc(a < .2f ? hex(0xE0A848) : a < .34f ? hex(0x6C2C10) : hex(0xA85820), .8f + .35f * g), 4, 0, 0 }; }
    case MM_HOLLOW: return { mixc(hex(0x100806), hex(0x281410), grain), 4, 0, 0 }; case MM_SCARF: return { fractf((p.y - p.z) * 6) < .5f ? hex(0xD82028) : hex(0xA01020), 8, .1f, .15f }; case MM_COAT: return { mixc(hex(0x283858), hex(0x405888), g), 4, 0, 0 };
    case MM_STEEL: return { hex(0x707880), 30, .6f, 0 }; case MM_CHROME: return { hex(0xC8D0DC), 40, 1, 0 }; case MM_BLACK: return { hex(0x1C1C20), 24, .45f, 0 }; case MM_ORANGE: return { mixc(hex(0xE05808), hex(0xFF8020), g * .5f + .3f), 36, .5f, 0 }; case MM_RED: return { mixc(hex(0xB80C18), hex(0xE82830), g * .5f + .3f), 40, .55f, 0 };
    case MM_CARTON: { C4 c = mixc(hex(0xC89850), hex(0xE8C078), g); if (p.z > .06f && p.z < .20f && n.y < -.5f) c = fabsf(fractf(p.x * 11) - .5f) < .16f && p.z > .09f && p.z < .17f ? hex(0xF8F0D0) : hex(0xD86010); return { c, 6, 0, .12f }; }
    case MM_LABEL: { C4 c = hex(0xD02020); if (p.z > .13f && p.z < .24f) c = fabsf(fractf(atan2f(p.x, -p.y) * 3) - .5f) < .2f ? hex(0xC82020) : hex(0xF8F0D8); else if (p.z < .03f) c = hex(0xE8C040); return { c, 20, .2f, .12f }; }
    case MM_BREAD: { const float e = fabsf(n.z) > .7f ? 1.f : .4f; return { mixc(hex(0xB06820), hex(0xF8E0A8), e * (.6f + .4f * g)), 5, 0, .15f }; } case MM_LETTUCE: return { mixc(hex(0x58A020), hex(0xA0E050), g), 10, .1f, .15f }; case MM_HAM: return { hex(0xF08878), 14, .2f, .15f };
    case MM_QUILT: { static const u32 C[] = { 0xD83048, 0xF0C840, 0x3878C8, 0xF0E8D8, 0x48A058, 0xB058B0 }; const int a = (int)floorf(p.x * 9 + 40), b = (int)floorf((p.y + p.z * 1.4f) * 9 + 40); const float e = std::min(fractf(p.x * 9), fractf((p.y + p.z * 1.4f) * 9)); return { e < .10f ? hex(0xF8F0E0) : hex(C[hash2(a, b, 245) % 6]), 4, 0, .22f }; }
    case MM_KEG: { C4 c = mixc(hex(0xB01020), hex(0xE02838), g * .5f + .2f); if (W && n.y < -.2f && rmInk(W->soda, p.x, p.z, -.20f, .31f, .20f, .53f)) c = hex(0xFFF8E8); return { c, 30, .4f, 0 }; }
    case MM_SKIN: { const float beard = smooth(-.05f, -.20f, p.z) * smooth(.45f, .62f, bNoise(p.x * 40, p.z * 40, 246)) * (p.z > -.52f); return { mixc(mixc(mixc(hex(0xF0B890), hex(0xF06050), heat * .75f), hex(0xE05848), .35f * smooth(.10f, .02f, fabsf(p.z + .06f)) * (fabsf(p.x) > .14f)), hex(0x806858), beard * .6f), 16, .12f + .2f * heat, 0 }; }
    case MM_HAIR: return { mixc(hex(0x4C2C10), hex(0x845428), g), 14, .2f, 0 }; case MM_SWEAT: return { hex(0xA8E0FF), 50, .5f, .5f }; case MM_SHIRT: return { hex(0xE8E4D0), 4, 0, 0 }; case MM_LIP: return { hex(0x7C2820), 8, .1f, 0 };
    case MM_ENVELOPE: { C4 c = mixc(hex(0xF0E4C4), hex(0xFFF8E4), g); if (n.y < -.5f) { for (int i = 0; i < 4; i++) if (fabsf(p.z + .02f + i * .10f - .012f * sinf(p.x * 60 + i * 9)) < .012f && p.x > -.22f && p.x < .34f - .09f * i) c = hex(0x203078); if (p.x > .48f && p.x < .68f && p.z > .16f && p.z < .38f) { c = hvEdge((p.x - .48f) / .2f, (p.z - .16f) / .22f) < .1f ? hex(0xF8F8F0) : hex(0xC03028); if (hypotf(p.x - .58f, p.z - .27f) < .05f) c = hex(0xF0D060); } if (p.z > .20f && p.z < .34f && p.x < -.40f && fabsf(fractf(p.z * 22) - .5f) < .2f) c = hex(0x505058); } return { c, 6, .05f, .15f }; }
    case MM_FLAP: return { mixc(hex(0xD8C8A0), hex(0xE8DCB8), g), 6, .05f, .1f };
    case MM_NOTE: {                                          // money, as it is remembered: a chair is on it
        const float x = p.x, z = p.z - .52f; C4 c = mixc(hex(0x90B080), hex(0xB8D0A0), .5f + .5f * sinf(x * 160 + 6 * sinf(z * 50))); const float e = std::min(.62f - fabsf(x), .34f - fabsf(z)); if (e < .025f) c = hex(0xE8E8D0); else if (e < .05f) c = hex(0x386038);
        const float o = hypotf(x / .16f, z / .24f); if (o < 1) { c = hex(o > .88f ? 0x305030 : 0xD8E0C0); if ((fabsf(x + .05f) < .012f && z < .14f && z > -.15f) || (fabsf(x - .06f) < .012f && z < -.02f && z > -.15f) || (fabsf(z + .02f) < .014f && x > -.05f && x < .07f) || (fabsf(z - .09f) < .05f && x > -.06f && x < -.02f)) c = hex(0x305030); }
        if (W) for (float a : { -1.f, 1.f }) if (rmInk(W->twenty, x, z, a * .43f - .13f, -.13f, a * .43f + .13f, .20f)) c = hex(0x204020); return { c, 6, 0, .2f }; }
    case MM_CARPET: { const C4 c = rmPaint(RT_CARPET, fractf(p.x / 1.6f), fractf(p.y / 1.6f), *W); return { c, 4, 0, 0 }; }
    }
    return { hex(0xFF00FF), 5, 0, 0 };
}

// ------------------------------------------------------------------ the title: everything in the room has turned around
struct RmTitle {
    struct At { int kind; V3 at; float yaw, s; RmPose pose; }; const RmWords* W;
    static const std::vector<At>& who() { static const std::vector<At> L = { { RM_WARDROBE, { .15f, 1.5f, 0 }, .06f, 1.22f, { .5f, 1, .62f, 0 } }, { RM_SOFA, { -1.95f, .15f, 0 }, -.50f, 1.12f, { 1, 1, .9f, 0 } }, { RM_CHAIR, { 1.55f, -1.35f, .28f }, .42f, 1.15f, { 1, 1, 1, 0 } }, { RM_LAMP, { 2.6f, .6f, 0 }, .55f, 1.2f, { -1, 1, .7f, 0 } }, { RM_CHAIR, { -3.3f, 2.6f, .1f }, -.6f, 1.2f, { -1, 1, .4f, 0 } }, { RM_LAMP, { -2.0f, 3.4f, 0 }, -.3f, 1.3f, { 1, 1, .2f, 0 } }, { RM_CHAIR, { 3.6f, 3.0f, .2f }, .6f, 1.2f, { 1, 1, .5f, 0 } } }; return L; }
    PHit map(V3 p) const { PHit o = { p.z, MM_CARPET }; for (auto& w : who()) { static const float TALL[] = { 1.2f, 1.9f, 1.05f, 2.45f }, WIDE[] = { .55f, .55f, 1.15f, 1.45f }; const V3 q = hvSpin(p - w.at, w.yaw) * (1 / w.s); const float b = std::max(hypotf(q.x, q.y) - WIDE[w.kind], std::max(-q.z, q.z - TALL[w.kind])) * w.s; if (b > .3f) { if (b < o.d) o = { b, MM_WOOD }; continue; } PHit h = rmMob(w.kind, q, w.pose); h.d *= w.s; if (h.d < o.d) o = h; } return o; }
    static C4 sky(float u, float v) {                        // it burns, somewhere behind the wallpaper
        const float n = pfbm(u * 4 + 30, v * 6 + 30, 4096, 4096, 247, 5), m = pfbm(u * 9 + 10 + n, v * 12 + 10, 4096, 4096, 248, 5); C4 c = mixc(hex(0x200404), hex(0xB02008), smooth(.25f, .75f, n) * (.35f + v)); c = mixc(c, hex(0xFF8818), smooth(.52f, .80f, m) * smooth(.1f, .75f, v)); return mixc(c, hex(0xFFD860), .8f * smooth(.60f, .85f, m) * smooth(.35f, .8f, v));
    }
    void make(BShot& o, int w, int h, std::atomic<int>& done) const {
        o.w = w; o.h = h; o.c.assign((size_t)w * h, 0); const HvCamera C = hvLook({ 0, -6.2f, 1.15f }, { 0, 0, 1.45f }, 0, h * 1.10f, w * .5f, h * .5f); const V3 sun = norm(V3{ -.55f, -.65f, .75f }), back = norm(V3{ .3f, .9f, .35f }); auto me = [this](V3 p) { return map(p); };
        pRows(h, [&](int y) {
            for (int x = 0; x < w; x++) {
                C4 s = { 0, 0, 0, 1 };
                for (int k = 0; k < 4; k++) {
                    const float X = x + .25f + .5f * (k & 1), Y = y + .25f + .5f * (k >> 1); const V3 d = norm(C.fwd + C.right * ((X - C.cx) / C.f) + C.up * ((C.cy - Y) / C.f)); C4 c = sky(X / w, Y / h); float t = 1.5f; PHit g = { 0, 0 }; bool hit = false;
                    for (int i = 0; i < 130 && t < 26; i++) { g = map(C.eye + d * t); if (g.d < .001f * t + .001f) { hit = true; break; } t += g.d * .85f; }
                    if (hit) {
                        const V3 p = C.eye + d * t, n = g.m == MM_CARPET ? V3{ 0, 0, 1 } : pNormal(me, p, .002f + t * .0005f); V3 q = p; if (g.m != MM_CARPET) { float best = 9; for (auto& a : who()) { const V3 e = hvSpin(p - a.at, a.yaw) * (1 / a.s); const float r = hypotf(e.x, e.y); if (r < best) { best = r; q = e; } } }
                        const HvSkin m = rmSkin(g.m, q, n, W, 0); c = hvLit(m, d, n, sun, t < 13 ? pShadow(me, p + n * .03f, sun, 6, 7) : 1); const float fire = std::max(0.f, dot(n, back)) + .5f * powf(1 - sat(-dot(d, n)), 3); c = { c.r + fire * .85f * m.c.r + fire * .12f, c.g + fire * .32f * m.c.g, c.b + fire * .05f * m.c.b, 1 }; c = mixc(c, hex(0xA02808), .75f * smooth(8, 22, t));
                    }
                    c = satc(c); s = { s.r + c.r / 4, s.g + c.g / 4, s.b + c.b / 4, 1 };
                }
                o.c[(size_t)y * w + x] = toU(s);
            }
            ++done;
        });
    }
};
// The name: thick letters with wallpaper above and wood below, like the walls. The ones at the ends are longer
static void rmLogo(BShot& s, const HvWord& m, float x0, float y0, float wide, float tall, const RmWords& W) {
    const int D = std::max(5, (int)(tall * .11f)); auto ink = [&](float x, float y) { const float u = (x - x0) / wide, e = 2 * u - 1, v = (y - y0) / (tall * (.80f + .20f * e * e)); return u < 0 || u > 1 || v < 0 || v > 1 ? 0.f : m.at(u * m.w, (.17f + .70f * v) * m.h); };
    std::vector<float> dark((size_t)s.w * s.h, 0); pRows(s.h, [&](int y) { for (int x = 0; x < s.w; x++) { float g = 0; for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) g += ink(x + i * D * .32f, y - D * .5f + j * D * .32f); dark[(size_t)y * s.w + x] = g / 49; } });
    for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) {
        u32& o = s.c[(size_t)y * s.w + x]; float a = 0; for (int i = 0; i < 4; i++) a += ink(x + .25f + .5f * (i & 1), y + .25f + .5f * (i >> 1)) / 4; o = mixu(o, 0x100000, sat(dark[(size_t)y * s.w + x] * 1.5f)); int deep = 0; for (int i = 1; i <= D && !deep; i++) if (ink(x + .5f, y + .5f - i) > 0) deep = i;
        if (deep) o = toU(mulc(hvWood(fractf(x * .021f), .3f, 0x4C2408, 0xA05C20, 249), 1.05f - .7f * deep / D)); if (a <= 0) continue;
        const float u = (x - x0) / wide, e = 2 * u - 1, v = (y - y0) / (tall * (.80f + .20f * e * e)); const float px = fractf(u * 2.2f), py = 1 - v; C4 c = v < .56f ? rmPaint(RT_PAPER, px, fractf(py * 1.1f), W) : v < .62f ? mulc(hex(0xE8A848), v < .58f ? 1.2f : .55f) : rmPaint(RT_PANEL, px, .15f + .7f * fractf(py * 2), W);
        c = mulc(c, 1.35f - .35f * v); const float l = ink(x - 1.3f, y - 1.6f), r = ink(x + 1.6f, y + 1.8f); if (l <= 0) c = mixc(c, hex(0xFFF0B0), .85f); else if (r <= 0) c = mulc(c, .42f); o = mixu(o, toU(satc(c)), a);
    }
}

// ------------------------------------------------------------------ all of it
struct RmArt {
    static const int DIRS = 5, POSES = 8; enum { P_SLEEP, P_WALK1, P_WALK2, P_ACT, P_PAIN, P_DIE1, P_DIE2, P_DIE3 }; static constexpr float LOW = .17f;   // so much of the picture of a broken one is below the floor it lies on, for the parts in front
    static const int MOODS = 4, HEAT = 5, LOOKS = 3;
    int w, h; float k; int bar; RmWords words; HvWord logo; RoomLevel room; BShot title, panel; HvSpr mob[RM_KINDS][POSES][DIRS], item[RI_ALL], keg, bulb, hanger[6], gun[2], face_[HEAT][LOOKS], mood[HEAT][3], envelope; std::atomic<int> done{ 0 }; int all; std::atomic<bool> ok{ false }; double ms = 0;
    RmArt(int W, int H) : w(W), h(H), k(H / 200.f) { bar = (int)ceilf(34 * k); logo = rmWord(face(TF_IMPACT, 150), "ROOM"); all = h + room.all + RM_KINDS * 28 + 40; }
    HvSpr shot(int n, const std::function<PHit(V3)>& map, V3 from, V3 mid, float size, int fine = 2, float heat = 0) { const RmWords* q = &words; HvSpr s = hvSprite(n, map, from, { 0, 0, 1 }, mid, size, [q, heat](int m, V3 p, V3 nn) { return rmSkin(m, p, nn, q, heat); }, fine); ++done; return s; }
    void furniture() {
        static const RmPose P[POSES] = { { 0, 0, 0, 0 }, { 1, 1, 0, 0 }, { -1, 1, 0, 0 }, { 0, 1, 1, 0 }, { .4f, 1, .55f, 0 }, { 0, 1, .5f, .30f }, { 0, 1, .3f, .65f }, { 0, 1, 0, 1 } };
        for (int i = 0; i < RM_KINDS; i++) for (int q = 0; q < POSES; q++) for (int d = 0; d < DIRS; d++) {   // it dies the same way from all sides
            if (q >= P_PAIN && d) continue; const float a = d * PI_ / 4, S = RM_KIND[i].size; const RmPose s = P[q]; mob[i][q][d] = shot(96, [i, s](V3 p) { return rmMob(i, p, s); }, { sinf(a), -cosf(a), .14f }, { 0, 0, S * (q >= P_DIE2 ? .50f - LOW : .44f) }, S);
        }
    }
    void little() {
        const V3 from = { -.35f, -1, .42f }; for (int i = 0; i < RI_ALL; i++) item[i] = shot(56, [i](V3 p) { return rmItem(i, p); }, i == RI_KEY ? V3{ -.15f, -1, .2f } : from, { 0, 0, .22f }, i == RI_STAPLER ? .98f : .56f, 3);
        keg = shot(72, [](V3 p) { return rmKeg(p); }, { -.2f, -1, .18f }, { 0, 0, .46f }, 1.06f); bulb = shot(24, [](V3 p) { RmForm f; f.add(len(p) - .13f, MM_BULB); f.add(slab(hypotf(p.x, p.y) - .06f, p.z - .14f, .05f, .01f), MM_BRASS); return f.o; }, { 0, -1, 0 }, { 0, 0, .03f }, .40f);
        for (int i = 0; i < 6; i++) { const float a = i * TAU / 6; hanger[i] = shot(40, [a](V3 p) { return rmHanger(p, a); }, { .2f, -1, .1f }, { 0, 0, 0 }, .60f, 3); }
        const int G = (int)(104 * k); gun[0] = shot(G, [](V3 p) { return rmNailgun(p); }, { .20f, -1, .62f }, { 0, .10f, -.12f }, 1.30f); gun[1] = shot(G, [](V3 p) { return rmStapler(p, 0); }, { .16f, -1, .55f }, { 0, .02f, -.05f }, 1.30f);
        envelope = shot((int)(100 * k), [](V3 p) { RmForm f; f.add(rmBlock(p, { 0, 0, 0 }, { .74f, .035f, .44f }, .02f), MM_ENVELOPE); const float t = (p.z - .42f) / .40f; f.add(std::max(std::max(fabsf(p.x) - .72f * (1 - t), fabsf(p.y - .05f - .10f * t) - .010f), std::max(.40f - p.z, p.z - .82f)) * .6f, MM_FLAP); const V3 q = rmLean(p, { 0, 0, .4f }, .09f, 0); f.add(rmBlock(q, { 0, .012f + .02f * sinf(q.x * 5), .52f }, { .62f, .008f, .34f }, .004f) * .8f, MM_NOTE); return f.o; }, { -.28f, -1, .10f }, { 0, 0, .20f }, 1.72f, 3);
    }
    void faces() {
        const int F = (int)(30 * k); const V3 from = { 0, -1, .04f }, mid = { 0, 0, -.06f };
        for (int i = 0; i < HEAT; i++) { const float s = i / (HEAT - 1.f); for (int l = 0; l < LOOKS; l++) face_[i][l] = shot(F, [=](V3 p) { return rmFace(p, { s, l - 1.f, 0 }); }, from, mid, 1.22f, 4, s); for (int m = 0; m < 3; m++) mood[i][m] = shot(F, [=](V3 p) { return rmFace(p, { s, 0, m + 1 }); }, from, mid, 1.22f, 4, m == 2 ? 0 : s); }
    }
    // the status bar, in the units of 320 x 34: cheap veneer, and holes in it
    static const Box& hole(int i) { static const Box H[] = { { 4, 4, 58, 26 }, { 66, 4, 70, 26 }, { 140, 2, 40, 30 }, { 184, 4, 62, 26 }, { 250, 4, 26, 26 }, { 280, 4, 36, 26 } }; return H[i]; }
    void board() {
        panel.w = w; panel.h = bar; panel.c.assign((size_t)w * bar, 0);
        for (int y = 0; y < bar; y++) for (int x = 0; x < w; x++) {
            const float u = (x + .5f) / w * 320, v = (y + .5f) / k; C4 c = hvWood(fractf(v / 30), fractf(u / 90), 0x5C3414, 0xA06C34, 250); if (v < 1.2f) c = hex(0xE0B068); else if (v > 32.8f) c = hex(0x281408);
            for (int i = 0; i < 6; i++) { const Box& b = hole(i); const float l = u - b.x, r = b.x + b.w - u, t = v - b.y, q = b.y + b.h - v, in = std::min(std::min(l, r), std::min(t, q)); if (in > 1) c = mulc(hex(0x2C1C10), .75f + .4f * bNoise(u * .9f, v * .9f, 251)); else if (in > 0) c = in == l || in == t ? hex(0x140A04) : hex(0xD8A060); }
            panel.c[(size_t)y * w + x] = bDither(satc(c), x, y);
        }
    }
    void make() {
        const double t0 = nowMs(); room.make(words); done = room.all; furniture(); little(); faces(); board(); done = all - h;
        RmTitle{ &words }.make(title, w, h, done); rmLogo(title, logo, w * .07f, h * .035f, w * .86f, h * .46f, words); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u32& c = title.c[(size_t)y * w + x]; c = bDither(hex(c), x, y); } ms = nowMs() - t0; ok = true;
    }
};
static std::shared_ptr<RmArt> rmArt(int w, int h) {          // the last one made is kept
    static std::shared_ptr<RmArt> last; if (last && last->w == w && last->h == h) return last; auto a = last = std::make_shared<RmArt>(w, h);
    std::thread([a] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); a->make(); }).detach(); return a;
}
