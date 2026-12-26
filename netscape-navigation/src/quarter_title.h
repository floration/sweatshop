// quarter_title.h - the title of Quarter-Life: Dr. Pruitt stamps a form while the laboratory behind him is torn open. He has not noticed.
// Meters. x to the right, y into the picture, z up. He sits at 0, 0 and looks at us, along -y. Ray traced, then crushed to 48 colors.
#pragma once
#include "quarter_play.h"

struct QlOldMan {
    enum { M_SKIN = 270, M_HAIR, M_EYE, M_PUPIL, M_FRAME, M_SHELL, M_RUBBER, M_SIGN, M_BOW, M_BAR, M_IRON, M_DESK, M_SHEET, M_PILE, M_MUG, M_MOUTH };
    const QlHand grip{ QH_YES }, flat{ QH_POINT }; static constexpr float TOP = .757f, S = .124f;
    struct Hold { V3 o, x, f; bool left; V3 to(V3 p) const { const V3 q = p - o; return V3{ dot(q, x) * (left ? -1.f : 1.f), dot(q, f), q.z } * 10; } };
    static Hold hold(V3 o, V3 f, bool left) { f = norm(f); return { o, hvCross(f, { 0, 0, 1 }), f, left }; }
    const Hold R = hold({ -.150f, -.475f, TOP }, { .10f, -1, 0 }, false), Lh = hold({ .165f, -.420f, TOP + .002f }, { -.50f, -1, 0 }, true);
    static V3 headAt() { return { .005f, -.075f, 1.292f }; }
    static V3 head(V3 p) { V3 q = p - headAt(); q = hvSpin(q, -.16f); const float a = .20f, c = cosf(a), s = sinf(a); q = { q.x, q.y * c + q.z * s, q.z * c - q.y * s }; const float r = .06f; return V3{ q.x * cosf(r) + q.z * sinf(r), q.y, q.z * cosf(r) - q.x * sinf(r) } * (1 / S); }

    static void face(RmForm& o, V3 q) {                      // q: in heads. He looks along -y
        const V3 m = { fabsf(q.x), q.y, q.z }; float d = pEl(q, { 0, .12f, .27f }, { .70f, .84f, .80f }); d = pSmin(d, pEl(q, { 0, -.20f, -.40f }, { .50f, .55f, .48f }), .22f); d = pSmin(d, pEl(m, { .31f, -.36f, -.56f }, { .17f, .22f, .22f }), .16f); d = pSmin(d, pEl(q, { 0, -.56f, -.79f }, { .19f, .17f, .13f }), .13f);
        d = pSmin(d, rmTube(m, { .07f, -.70f, .36f }, { .42f, -.58f, .33f }, .085f, .075f), .10f); d = pSmin(d, rmTube(q, { 0, -.70f, .22f }, { 0, -.98f, -.10f }, .085f, .13f), .07f); d = pSmin(d, len(q - V3{ 0, -1.01f, -.17f }) - .150f, .06f); d = pSmin(d, len(m - V3{ .125f, -.90f, -.21f }) - .080f, .05f);
        d = pSmin(d, pEl(m, { .29f, -.66f, -.075f }, { .13f, .07f, .050f }), .04f); d = pSmin(d, pEl(m, { .43f, -.42f, -.12f }, { .16f, .20f, .14f }), .12f); d = pSmin(d, pEl(m, { .74f, .12f, -.02f }, { .075f, .20f, .32f }), .05f); d = scSmax(d, -pEl(m, { .81f, .06f, .02f }, { .055f, .11f, .19f }), .03f);
        d = scSmax(d, -(sdCaps(m, { .20f, -.86f, -.12f }, { .37f, -.66f, -.50f }, .016f)), .05f); if (q.y < -.2f && q.z > .46f) d += .012f * sinf(q.z * 46 + 1.2f * cosf(q.x * 4)) * smooth(.46f, .56f, q.z) * smooth(1.0f, .8f, q.z) * smooth(.58f, .30f, m.x); if (q.z < -.72f) d = pSmin(d, sdCaps(m, { .09f, -.40f, -.86f }, { .10f, -.22f, -1.5f }, .07f), .10f);
        d = pSmin(d, sdCaps(q, { 0, .06f, -.6f }, { 0, .22f, -1.7f }, .34f), .10f); o.add(d, M_SKIN);
        for (float x : { -.275f, .275f }) { const V3 e = { x, -.60f, .125f }; o.add(len(q - e) - .150f, M_EYE); o.add(len(q - e - V3{ 0, -.118f, -.050f }) - .062f, M_PUPIL); o.add(std::max(len(q - e) - .168f, std::min(.055f - (q.z - e.z), 9.f)), M_SKIN); const V3 g = q - V3{ x, -.86f, .115f }; o.add(hypotf(hypotf(g.x, g.z) - .250f, g.y) - .038f, M_FRAME); }
        o.add(sdCaps(q, { -.05f, -.90f, .15f }, { .05f, -.90f, .15f }, .032f), M_FRAME); o.add(sdCaps(m, { .50f, -.84f, .15f }, { .76f, .10f, .16f }, .030f), M_FRAME);
        const float fur = .020f * sinf(q.x * 41 + q.z * 13) * sinf(q.z * 37 - q.y * 11); o.add((rmTube(m, { .10f, -.83f, .44f }, { .47f, -.66f, .47f }, .070f, .055f) + fur) * .8f, M_HAIR); o.add((pSmin(rmTube(m, { .0f, -.94f, -.33f }, { .20f, -.86f, -.40f }, .085f, .095f), rmTube(m, { .20f, -.86f, -.40f }, { .38f, -.70f, -.53f }, .095f, .045f), .04f) + fur) * .8f, M_HAIR); o.add(sdCaps(m, { 0, -.74f, -.525f }, { .15f, -.70f, -.545f }, .035f), M_MOUTH);
        o.add((pSmin(pEl(q, { 0, -.60f, -.86f }, { .21f, .16f, .19f }), rmTube(m, { .33f, -.66f, -.52f }, { .20f, -.60f, -.84f }, .055f, .080f), .06f) + fur) * .8f, M_HAIR);   // the beard around the chin
        const float wild = .045f * sinf(q.y * 15 + q.z * 9) * sinf(q.z * 17 - q.y * 6) + .025f * sinf(q.z * 41 + q.y * 33); float h = pEl(m, { .67f, .30f, .20f }, { .20f, .40f, .36f }); h = pSmin(h, pEl(m, { .84f, .34f, .36f }, { .17f, .26f, .22f }), .08f); h = pSmin(h, pEl(q, { 0, .80f, .10f }, { .62f, .26f, .46f }), .12f); o.add((h + wild) * .7f, M_HAIR);
        for (int i = 0; i < 6; i++) { const float x = -.34f + i * .13f; o.add(sdCaps(q, { x * 1.1f, .62f, .84f - x * x * .5f }, { x * .9f + .07f, -.05f - .06f * (i % 3), 1.11f - .50f * x * x + .04f * (i % 2) }, .012f), M_HAIR); }
    }
    PHit body(V3 p) const {
        RmForm o; const V3 s = { fabsf(p.x), p.y, p.z }; float d = pEl(p, { 0, .06f, .96f }, { .205f, .150f, .30f }); d = pSmin(d, sdCaps(s, { 0, .05f, 1.115f }, { .170f, .045f, 1.085f }, .070f), .07f); d = pSmin(d, pEl(p, { 0, .10f, 1.12f }, { .16f, .10f, .10f }), .06f); d = pSmin(d, rmTube(p, { 0, .06f, .92f }, { 0, .06f, .60f }, .150f, .165f), .08f);
        // the protective suit: black rubber, and orange plates over it. One for the chest with the sign on it, one around the belly, two on the shoulders, a ring for a helmet that nobody has found
        o.add((d - .002f * sinf(p.z * 190)) * .9f, M_RUBBER); const float low = .955f + .9f * std::max(0.f, s.x - .10f); o.add(scSmax(scSmax(d - .024f, low - p.z, .012f), p.z - 1.128f, .012f) * .8f, M_SHELL); o.add(scSmax(d - .020f, fabsf(p.z - .845f + .25f * s.x) - .036f, .010f) * .8f, M_SHELL); o.add(std::max(d - .026f, std::max(fabsf(p.z - 1.045f), s.x) - .052f + (p.y > 0 ? 9.f : 0.f)) * .8f, M_SIGN); o.add(std::max(d - .027f, std::max(fabsf(s.x - .098f) - .004f, fabsf(p.z - 1.045f) - .075f)) * .8f, M_RUBBER);
        o.add(pEl(s, { .205f, .045f, 1.090f }, { .098f, .100f, .078f }), M_SHELL); { const V3 q = p - V3{ 0, .050f, 1.150f }; o.add(hypotf((hypotf(q.x, q.y) - .108f), q.z - .15f * q.y) - .022f, M_SHELL); }
        o.add(sdCaps(s, { .012f, -.108f, 1.128f }, { .048f, -.106f, 1.130f }, .006f + .30f * std::max(0.f, s.x - .008f)) * .75f, M_BOW); o.add(len(p - V3{ 0, -.114f, 1.128f }) - .013f, M_BOW);
        auto arm = [&](V3 a, V3 b, V3 c) { const V3 w = norm(c - b), u = norm(b - a); o.add((rmTube(p, a, b, .070f, .058f) + .002f * sinf(dot(p - a, u) * 210)) * .85f, M_RUBBER); o.add(len(p - b) - .064f, M_SHELL); o.add(rmTube(p, b + w * .055f, c - w * .030f, .062f, .044f), M_SHELL); o.add(rmTube(p, c - w * .030f, c + w * .004f, .034f, .031f), M_RUBBER); };
        arm({ -.195f, .045f, 1.075f }, { -.360f, -.120f, .880f }, R.o - R.f * .108f + V3{ 0, 0, .056f }); arm({ .195f, .045f, 1.075f }, { .370f, -.090f, .870f }, Lh.o - Lh.f * .108f + V3{ 0, 0, .036f });
        for (int i = 0; i < 2; i++) { const Hold& H = i ? Lh : R; const V3 q = H.to(p); const float far_ = QlHand::around(q); if (far_ > 1.2f) { o.add(far_ * .1f, QM_SKIN); continue; } RmForm h; (i ? flat : grip).add(h, q, false); if (!i) qlTool(h, q, QH_YES); o.add(std::max(h.o.d, -1.32f - q.y) * .1f, h.o.m); }
        const V3 q = head(p); const float away = len(q - V3{ 0, 0, -.1f }) - 1.9f; if (away > .5f) o.add(away * S, M_SKIN); else { RmForm f; face(f, q); o.add(f.o.d * S, f.o.m); } return o.o;
    }
    static PHit things(V3 p) {                               // the desk, and what has not been done yet
        RmForm o; o.add(rmBlock(p, { .1f, -.56f, .73f }, { .95f, .38f, .020f }, .006f), M_DESK); { const V3 q = hvSpin(p - V3{ -.10f, -.51f, .752f }, .10f); o.add(rmBlock(q, {}, { .125f, .155f, .002f }, .001f), M_SHEET); }
        if (p.x > .25f) for (int i = 0; i < 15; i++) { const V3 q = hvSpin(p - V3{ .56f + .018f * sinf(i * 2.1f), -.46f + .014f * cosf(i * 1.7f), .762f + i * .0225f }, .5f * sinf(i * 1.3f) * .4f); o.add(rmBlock(q, {}, { .108f, .145f, .0100f }, .003f), M_PILE); }
        if (p.x > .2f) { const V3 a = { .360f, -.625f, .764f }, b = { .438f, -.620f, 1.120f }, c = { .462f, -.615f, 1.172f }, e = { .502f, -.612f, 1.176f }, f = { .540f, -.612f, 1.135f }; o.add(sdCaps(p, a, b, .0115f), M_BAR); o.add(pSmin(sdCaps(p, b, c, .0115f), pSmin(sdCaps(p, c, e, .0115f), rmTube(p, e, f, .0115f, .005f), .008f), .008f), M_IRON); }   // the crowbar leans on the pile
        const V3 m = p - V3{ -.47f, -.60f, .80f }; const float r = hypotf(m.x, m.y); o.add(std::max(slab(r - .038f, m.z, .048f, .004f), -slab(r - .032f, m.z - .012f, .048f, .003f)), M_MUG); o.add(std::max(hypotf(hypotf(m.x + .044f, m.z) - .024f, m.y) - .006f, .034f - r), M_MUG); return o.o;
    }
};

struct QlTitle {
    int w, h; HvCamera C; QlOldMan man; ScInk ink; struct Guest { int who, step; V3 at; float turn, small_; }; const Guest guest[2] = { { QC_CURLY, 1, { 2.18f, 2.25f, 0 }, 1.12f, .78f }, { QC_KEVIN, 0, { -.86f, 3.0f, 0 }, .20f, .95f } };   // small: so that the heads stay below the lettering
 static constexpr float WALL = 4.4f; const V3 HOLE = { -1.32f, WALL, 1.62f }, KEY = norm(V3{ .62f, -.60f, .72f }), GREEN = norm(V3{ -.62f, .62f, .28f });
    float lx0, ly0, lw, lh;                                  // where the lettering is, in dots
    QlTitle(int W, int H) : w(W), h(H) {
        C = hvLook({ -.50f, -1.52f, 1.52f }, { .045f, 0, 1.115f }, .085f, H * 1.16f, W * .535f, H * .56f); lx0 = W * .035f; ly0 = H * .035f; lw = W * .93f; lh = H * .25f;
        ink.word("QU^RTER-LIFE", 9, [&](float u, float v) { const float tall = .60f + .40f * u; return PV{ lw * u + (1 - v) * lh * .10f, lh * (.02f + (1 - tall) * .30f + v * tall * .92f) }; }); ink.sample(lw + 12, lh, .5f);
    }
    bool isGuest(const Guest& G, V3 o, V3 d, float& t, PHit& hit) const { const V3 q = G.at + V3{ 0, 0, .9f } - o; const float b = dot(q, d), k = 1.05f * 1.05f - dot(q, q) + b * b; if (k <= 0) return false; float s = std::max(.01f, b - sqrtf(k)); const float end = std::min(t, b + sqrtf(k)); for (int i = 0; i < 90 && s < end; i++) { const PHit g = who(G, o + d * s); if (g.d < .003f) { t = s; hit = g; return true; } s += g.d * .85f; } return false; }
    static V3 inside(const Guest& G, V3 p) { return hvSpin(p - G.at, G.turn) * (1 / G.small_); } static PHit who(const Guest& G, V3 p) { PHit g = qlAnybody(G.who, G.step, inside(G, p)); g.d *= G.small_; return g; }
    static C4 add(C4 a, C4 b, float k) { return { a.r + b.r * k, a.g + b.g * k, a.b + b.b * k, 1 }; }
    // the torn wall: how far one is inside of the hole, more than 0 outside
    float hole(float x, float z) const { const float a = atan2f(z - HOLE.z, x - HOLE.x), r = hypotf(x - HOLE.x, (z - HOLE.z) * .82f); return r - .98f - .16f * sinf(a * 5 + 1) - .10f * sinf(a * 11) - .30f * (pfbm(x * 1.7f + 40, z * 1.7f + 40, 4096, 4096, 560, 4) - .5f); }
    C4 behind(V3 p) const {
        const float k = hole(p.x, p.z); if (k < 0) { const float a = atan2f(p.z - HOLE.z, p.x - HOLE.x), r = hypotf(p.x - HOLE.x, p.z - HOLE.z), s = pfbm(a * 1.6f + 40 + r * 1.9f, r * 3.2f + 40, 4096, 4096, 565, 4); C4 c = mixc(hex(0x083818), hex(0x60FF50), smooth(.32f, .66f, s)); c = mixc(c, hex(0xF8FFD8), smooth(.62f, .05f, r) + .7f * smooth(.60f, .70f, s)); return k > -.07f ? mixc(hex(0xF0FFB0), c, smooth(0, -.07f, k)) : c; }
        const float u = p.x + 20, z = p.z; const int j = (int)floorf(z / .36f); const float x = u / .72f + .5f * (j & 1), a = fractf(x), b = fractf(z / .36f); C4 c = mixc(hex(0x40485C), hex(0x788098), .3f + .4f * hashf((int)x, j, 566) + .3f * bNoise(u * 4, z * 4, 567)); if (std::min(a, 1 - a) * .72f < .012f || std::min(b, 1 - b) * .36f < .012f) c = mulc(c, .45f); if (fabsf(z - 1.16f) < .05f) c = hex(0xD88820);
        if (k < .5f) { const float cr = fabsf(pfbm(p.x * 2.6f + 40, z * 2.6f + 40, 4096, 4096, 568, 3) - .5f); if (cr < .035f * (1 - k * 2)) return hex(0xA0FF70); } for (float q : { 2.42f, 2.66f }) if (fabsf(z - q) < .085f) c = mulc(hex(0xB06830), .3f + .9f * sinf(sat((z - q) / .17f + .5f) * PI_));
        const float g = 1.25f / (1 + 2.6f * std::max(0.f, k) * std::max(.4f, k)); return { c.r * (.10f + .45f * g), c.g * (.12f + 1.15f * g), c.b * (.18f + .42f * g), 1 };
    }
    C4 lit(const HvSkin& k, V3 d, V3 n, float sh, float open) const { const V3 r = d - n * (2 * dot(d, n)); const float a = std::max(0.f, dot(n, KEY)) * sh, b = std::max(0.f, dot(n, GREEN)), rim = powf(1 - sat(-dot(d, n)), 2.5f) * sat(.5f - n.x * .7f), base = .17f * open; C4 l = { base + a * 1.10f + b * .18f + rim * .25f, base * 1.15f + a * .96f + b * 1.05f + rim * 1.0f, base * 1.5f + a * .70f + b * .22f + rim * .25f, 1 }; l = mixc(l, { 1, 1, 1, 1 }, k.glow * .5f); C4 c = { k.c.r * l.r, k.c.g * l.g, k.c.b * l.b, 1 }; return addc(c, powf(std::max(0.f, dot(r, KEY)), k.gloss) * sh * k.spark); }
    static HvSkin skin(int m, V3 p, V3 n, const QlOldMan& M) {
        const float g = bNoise(p.x * 40, p.z * 40 + p.y * 30, 570); typedef QlOldMan O;
        switch (m) {
        case O::M_SKIN: { const V3 q = O::head(p); const float s = bNoise(q.x * 5 + 9, q.y * 5 + q.z * 3, 571); C4 c = mixc(hex(0xE0A888), hex(0xF4CCB0), g); c = mixc(c, hex(0xD07060), .55f * smooth(.30f, .10f, len(q - V3{ 0, -1.05f, -.16f })) + .25f * smooth(.25f, .05f, len(V3{ fabsf(q.x) - .43f, q.y + .5f, q.z + .14f }))); if (q.z > .5f) c = mixc(c, hex(0xA06848), .6f * smooth(.70f, .76f, s)); return { c, 14, .20f, 0 }; }
        case O::M_HAIR: return { mulc(hex(0xF4F2EC), .80f + .3f * g), 10, .1f, .1f }; case O::M_EYE: return { hex(0xFFFFF4), 30, .4f, .3f }; case O::M_PUPIL: return { hex(0x203040), 30, .6f, 0 }; case O::M_FRAME: return { hex(0x301C10), 30, .7f, 0 };
        case O::M_SHELL: { const float s = bNoise(p.x * 60 + 5, p.z * 60 + p.y * 45, 573); return { s > .80f ? hex(0x9C8878) : mulc(hex(0xE87010), .84f + .22f * g), 26, .40f, 0 }; } case O::M_RUBBER: return { hex(0x30303C), 16, .30f, 0 }; case O::M_SIGN: { const int s = qlLambda(p.x / .049f, (p.z - 1.045f) / .049f); return { hex(s ? 0xFFD868 : 0x20140C), 24, .2f, s ? .7f : 0.f }; }
        case O::M_BAR: return { bNoise(p.x * 130, p.z * 70 + p.y * 90, 574) > .72f ? hex(0x807870) : hex(0xC01814), 26, .5f, 0 }; case O::M_IRON: return { mulc(hex(0x909490), .7f + .4f * g), 26, .6f, 0 }; case O::M_BOW: return { hypotf(fractf(p.x * 70) - .5f, fractf(p.z * 70) - .5f) < .28f ? hex(0xF8E8B0) : hex(0x204890), 12, .1f, 0 };        case O::M_DESK: { C4 c = hvWood(p.y * 1.2f + 3, p.x * .8f + 3, 0x5C3414, 0xA86C34, 572); return { c, 26, .20f, 0 }; }
        case O::M_SHEET: { const V3 q = hvSpin(p - V3{ -.10f, -.51f, .752f }, .10f); C4 c = hex(0xF8F2DC); if (fabsf(q.x) < .105f && fabsf(q.y) < .135f && fractf(q.y * 58) < .34f && fractf(q.x * 31 + (int)floorf(q.y * 58) * .37f) > .2f) c = hex(0x606878); return { c, 5, 0, .12f }; } case O::M_PILE: return { fabsf(n.z) < .5f ? mulc(hex(0xE8DCB8), fractf(p.z * 220) < .4f ? .66f : 1.f) : hex(0xF4EED8), 5, 0, .05f }; case O::M_MUG: return { fabsf(p.z - .80f) < .012f ? hex(0x2850A0) : hex(0xF0EEE4), 30, .4f, 0 }; case O::M_MOUTH: return { hex(0x90443C), 14, .1f, 0 };
        } { const V3 q = M.R.to(p); return qlSkin(m, dot(p - M.R.o, p - M.R.o) < dot(p - M.Lh.o, p - M.Lh.o) ? q : M.Lh.to(p), n); }
    }
    C4 look(float X, float Y, bool& far_) const {
        const V3 o = C.eye, d = norm(C.fwd * C.f + C.right * (X - C.cx) + C.up * (C.cy - Y)); float t = 1e6f; C4 c = hex(0); far_ = true; if (d.y > 0) { t = (WALL - o.y) / d.y; c = behind(o + d * t); }
        if (d.z < 0) { const float s = -o.z / d.z; if (s < t) { t = s; const V3 p = o + d * s; const bool odd = ((int)floorf(p.x * 2) + (int)floorf(p.y * 2)) & 1; const float r = hypotf(p.x - HOLE.x, p.y - WALL), g = 1.6f / (1 + .8f * r * r); c = hex(odd ? 0x606878 : 0x404858); c = { c.r * (.12f + .3f * g), c.g * (.13f + 1.1f * g), c.b * (.18f + .3f * g), 1 }; for (auto& G : guest) { const V3 a = p - G.at; c = mulc(c, 1 - .6f * smooth(.5f, .1f, hypotf(a.x - .1f, a.y * .7f))); } } }
        PHit hit = { 9, 0 }; for (auto& G : guest) if (isGuest(G, o, d, t, hit)) { far_ = false; const V3 p = o + d * t; auto m = [&](V3 q) { return who(G, q); }; const V3 n = pNormal(m, p, .004f); c = lit(qlPeopleSkin(G.who, hit.m, inside(G, p), n), d, n, G.who == QC_KEVIN ? .85f : .35f, .8f); }
        float glass = -1; { const V3 a = QlOldMan::head(o), b = QlOldMan::head(o + d); const V3 e = b - a; const float s = (-.89f - a.y) / e.y; const V3 q = a + e * s; for (float x : { -.275f, .275f }) if (s > 0 && hypotf(q.x - x, q.z - .115f) < .235f) glass = fractf((q.x - x) * 1.1f + (q.z - .115f) * .9f + .5f); }
        auto all = [this](V3 q) { return pMin(man.body(q), QlOldMan::things(q)); }; const V3 q = V3{ .1f, -.35f, 1.0f } - o; const float b = dot(q, d), k = 1.25f * 1.25f - dot(q, q) + b * b; if (k <= 0) return c; float s = std::max(.05f, b - sqrtf(k)); const float end = std::min(t, b + sqrtf(k));
        for (int i = 0; i < 150 && s < end; i++) {
            const PHit g = all(o + d * s); if (g.d > .0006f) { s += g.d * .85f; continue; } far_ = false; const V3 p = o + d * s, n = pNormal(all, p, .0013f); float shut = 0; for (float r : { .012f, .03f, .07f }) shut += std::max(0.f, 1 - all(p + n * r).d / r) / 3;
            c = lit(skin(g.m, p, n, man), d, n, pShadow(all, p + n * .006f - KEY * .03f, KEY, 1.1f, 10), 1 - .8f * shut); const bool inHead = g.m >= QlOldMan::M_SKIN && g.m <= QlOldMan::M_PUPIL; if (glass >= 0 && inHead) { c = mixc(c, hex(0xB0F0D0), .12f); if (fabsf(glass - .72f) < .07f || fabsf(glass - .86f) < .025f) c = mixc(c, hex(0xF0FFF0), .65f); } break;
        }
        return c;
    }
    void bolt(std::vector<C4>& px, const std::vector<u8>& far_, float x0, float y0, float x1, float y1, int seed, float wide) const {   // from the hole into the room
        const int N = 14; float X[N + 1], Y[N + 1]; for (int i = 0; i <= N; i++) { const float t = i / (float)N, k = sinf(t * PI_) * len(V3{ x1 - x0, y1 - y0, 0 }) * .16f; X[i] = mixf(x0, x1, t) + (hashf(i, seed, 1) - .5f) * k * 2; Y[i] = mixf(y0, y1, t) + (hashf(i, seed, 2) - .5f) * k * 2; }
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { if (!far_[(size_t)y * w + x]) continue; float best = 99; for (int i = 0; i < N; i++) { const float a = X[i + 1] - X[i], b = Y[i + 1] - Y[i], t = sat(((x - X[i]) * a + (y - Y[i]) * b) / std::max(.01f, a * a + b * b)); best = std::min(best, hypotf(x - X[i] - a * t, y - Y[i] - b * t)); } C4& c = px[(size_t)y * w + x]; if (best < wide) c = hex(0xF4FFE0); else c = add(c, { .35f, 1, .30f, 1 }, .55f * expf(-(best - wide) / (h * .012f))); }
    }
    void make(std::vector<u32>& out, std::atomic<int>& done) {
        std::vector<C4> px((size_t)w * h); std::vector<u8> back(px.size()); pRows(h, [&](int y) { for (int x = 0; x < w; x++) { bool a, b, e; C4 p = look(x + .25f, y + .25f, a), q = look(x + .75f, y + .75f, b); C4 c = { (p.r + q.r) / 2, (p.g + q.g) / 2, (p.b + q.b) / 2, 1 }; if (fabsf(p.r - q.r) + fabsf(p.g - q.g) + fabsf(p.b - q.b) > .09f) { p = look(x + .75f, y + .25f, e); q = look(x + .25f, y + .75f, e); c = { c.r / 2 + (p.r + q.r) / 4, c.g / 2 + (p.g + q.g) / 4, c.b / 2 + (p.b + q.b) / 4, 1 }; } px[(size_t)y * w + x] = c; back[(size_t)y * w + x] = a && b; } ++done; });
        float hx, hy, z; hvPlace(C, HOLE, hx, hy, z); bolt(px, back, hx, hy, w * .02f, h * .74f, 5, h * .0035f); bolt(px, back, hx, hy, w * .72f, h * .30f, 9, h * .0030f); bolt(px, back, hx, hy, w * .96f, h * .52f, 12, h * .0025f); bolt(px, back, hx, hy, w * .30f, h * .27f, 14, h * .0025f);
        // the lettering: a flat orange face, a cut edge, and a dark glow around it so that it stays readable
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const float u = x + .5f - lx0, v = y + .5f - ly0; if (u < -8 || v < -8 || u > lw + 20 || v > lh + 12) continue; const float d = u < 0 || v < 0 || v > lh - 1 || u > lw + 10 ? 9.f : ink.at(u, v); C4& c = px[(size_t)y * w + x]; const float e = h * .010f; const float under = ink.at(std::max(0.f, u - e), clampv(v - e, 0.f, lh - 1)); if (v > lh + e || u > lw + 11) continue;
            if (d > 0) { c = under < 0 ? hex(0x180800) : mulc(c, 1 - .72f * smooth(std::min(h * .030f, 7.5f), 0, d)); continue; } const float gx = ink.at(u + 1, v) - ink.at(std::max(0.f, u - 1), v), gy = ink.at(u, v + 1) - ink.at(u, std::max(0.f, v - 1)); const bool edge = d > -h * .0085f; const float side_ = -(gx * .45f + gy * .85f) * .5f; c = edge ? mixc(hex(0x6C2C00), hex(0xFFF0A0), sat(.42f + side_)) : mixc(hex(0xFFB428), hex(0xE06C08), sat(v / lh));
        }
        // the sign at the lower left. Only one quarter of its ring is lit
        const float bx = w * .088f, by = h * .875f, R = h * .082f; for (int y = (int)(by - R - 3); y < std::min(h, (int)(by + R + 4)); y++) for (int x = std::max(0, (int)(bx - R - 3)); x < bx + R + 4; x++) { const float u = (x + .5f - bx) / R, v = (y + .5f - by) / R, r = hypotf(u, v); C4& c = px[(size_t)y * w + x]; if (r > 1.06f) continue; const int s = qlLambda(u, -v); c = s == 2 ? hex(0x8C4408) : s ? mixc(hex(0xFFC040), hex(0xE07010), v * .5f + .5f) : mulc(c, .25f); }
        out.resize(px.size()); const ScCrushT<48> few(px); pRows(h, [&](int y) { for (int x = 0; x < w; x++) out[(size_t)y * w + x] = few.at(px[(size_t)y * w + x], x, y); });
    }
};
