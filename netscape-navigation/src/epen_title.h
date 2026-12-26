// epen_title.h - the title of Epenstein3D: a corner in New York at night, the owner on this side of it, a lady in red on the other.
// Meters. x to the right, y into the picture, z up. The walls and the street are flat and found by calculation, people and the cab are marched.
#pragma once
#include "epen_logo.h"

struct EpWords { HvWord squeak, bar, open, deli, disco, hotel, pizza, taxi, oi, a, line1, line2; EpWords() {
    Face &big = face(TF_IMPACT, 64), &mid = face(TF_IMPACT, 40), &small_ = face(TF_IMPACT, 40); squeak = rmWord(big, "CLUB SQUEAK"); bar = rmWord(big, "BAR"); open = rmWord(mid, "OPEN"); deli = rmWord(big, "DELI"); disco = rmWord(big, "DISCO"); hotel = rmWord(big, "HOTEL"); pizza = rmWord(big, "PIZZA"); taxi = rmWord(mid, "TAXI"); oi = rmWord(big, "OI"); a = rmWord(small_, "AN"); line1 = rmWord(small_, "SOFTWARE INC."); line2 = rmWord(small_, "PRODUCTION"); } };

struct EpTitle {
    const EpWords& W; int w, h; float f; V3 eye = { 0, 0, 1.45f };
    static constexpr float FRONT = 2.15f, CORNER = -.66f, LEFT_END = 9.6f, RIGHT = 4.3f, RIGHT_END = 17.f, HORIZON = .5625f, CURB = 1.75f;
    EpTitle(const EpWords& q, int a, int b) : W(q), w(a), h(b), f(b * 1.10f) {}
    static V3 hostAt() { return { -.785f, 1.90f, 0 }; } static V3 ladyAt() { return { .62f, 5.0f, 0 }; } static V3 cabAt() { return { 2.80f, 10.6f, 0 }; }
    enum { M_CAB = 60, M_CABGLASS, M_CABDARK, M_CABLAMP, M_CABCHROME, M_CABSIGN, M_HYDRANT, M_ROPE, M_POST };

    // ---- what is marched
    static PHit cab(V3 p) {                                  // it looks along -y, too
        RmForm q; const V3 s = { fabsf(p.x), p.y, p.z }; float d = rmBlock(p, { 0, 0, .62f }, { .90f, 2.2f, .30f }, .12f); const float in = .16f * sat((p.z - .9f) / .5f); d = pSmin(d, rmBlock({ p.x * (1 + in), p.y, p.z }, { 0, .45f, 1.12f }, { .74f, 1.05f, .34f }, .14f), .08f); d = std::max(d, .37f - hypotf(p.y + 1.35f, p.z - .34f) - .4f * (s.x < .6f));
        q.add(d, p.z > .98f && p.z < 1.34f && (s.x < .62f || p.y > -.45f) ? M_CABGLASS : M_CAB); q.add(rmBlock(p, { 0, -2.20f, .42f }, { .92f, .08f, .08f }, .03f), M_CABCHROME); q.add(rmBlock(p, { 0, -2.17f, .68f }, { .42f, .06f, .10f }, .02f), M_CABDARK); q.add(pEl(s, { .66f, -2.17f, .69f }, { .13f, .07f, .11f }), M_CABLAMP);
        q.add(rmBlock(p, { 0, .30f, 1.54f }, { .26f, .08f, .09f }, .03f), M_CABSIGN); for (float y : { -1.35f, 1.35f }) q.add(pEl(s, { .80f, y, .33f }, { .12f, .33f, .33f }), M_CABDARK); return q.o;
    }
    static PHit street(V3 p) {                               // two posts with a rope in front of the club, and a hydrant
        RmForm q; const V3 a = { 3.92f, 7.30f, 0 }, b = { 3.92f, 8.25f, 0 }; for (const V3& c : { a, b }) { const V3 o = p - c; q.add(slab(hypotf(o.x, o.y) - .035f, o.z - .5f, .5f, .01f), M_POST); q.add(slab(hypotf(o.x, o.y) - .15f, o.z - .02f, .02f, .01f), M_POST); q.add(len(o - V3{ 0, 0, 1.03f }) - .06f, M_POST); }
        const float t = sat((p.y - a.y) / (b.y - a.y)); q.add(len(p - V3{ a.x, mixf(a.y, b.y, t), .92f - 1.0f * t * (1 - t) }) * .8f - .035f, M_ROPE);
        const V3 o = p - V3{ -.30f, 7.6f, 0 }; q.add(slab(hypotf(o.x, o.y) - .11f, o.z - .30f, .30f, .02f), M_HYDRANT); q.add(pEl(o, { 0, 0, .60f }, { .13f, .13f, .13f }), M_HYDRANT); q.add(sdCaps(o, { -.19f, 0, .42f }, { .19f, 0, .42f }, .055f), M_HYDRANT); q.add(slab(hypotf(o.x, o.y) - .15f, o.z - .03f, .03f, .01f), M_HYDRANT); return q.o;
    }
    struct Thing { V3 mid; float r; int who; };              // a ball around each of them. who: 0 the owner, 1 the lady, 2 the cab, 3 the street
    static PHit one(int who, V3 p) {
        switch (who) { case 0: return EpHost::map(p - hostAt()); case 1: { static const EpBody lady{ EP_CAST[EP_RED], .55f }; return lady.map(hvSpin(p - ladyAt(), -.10f)); } case 2: return cab(p - cabAt()); default: return street(p); }
    }
    static const Thing* things() { static const Thing T[4] = { { hostAt() + V3{ 0, 0, 1.25f }, .95f, 0 }, { ladyAt() + V3{ 0, 0, .90f }, 1.02f, 1 }, { cabAt() + V3{ 0, 0, .8f }, 2.6f, 2 }, { { 1.8f, 7.7f, .5f }, 2.5f, 3 } }; return T; }

    // ---- what is painted on the flat things
    static C4 stones(float u, float v, u32 lo, u32 hi, int salt) {   // large blocks with deep joints, as the houses here have them at the bottom
        const float H = .36f; const int j = (int)floorf(v / H); float x = u + 40 + .37f * j; int i = (int)floorf(x / .74f); float a = x / .74f - i; const float cutAt = .35f + .4f * hashf(i, j, salt); float l = .74f; if (hashf(i, j, salt + 1) < .45f) { if (a < cutAt) { a /= cutAt; l *= cutAt; } else { a = (a - cutAt) / (1 - cutAt); l *= 1 - cutAt; i += 500; } }
        const float b = v / H - j, e = std::min(std::min(a, 1 - a) * l, std::min(b, 1 - b) * H); C4 c = mixc(hex(lo), hex(hi), .25f + .5f * hashf(i, j, salt + 2) + .55f * (pfbm(u * 5 + 60, v * 5 + 60, 4096, 4096, salt + 3, 4) - .5f)); if (e < .014f) return mulc(c, .12f); if (e < .034f) c = mulc(c, a * l < e + .001f || b * H > H - e - .001f ? 1.5f : .55f); return c;
    }
    static C4 bricks(float u, float v, int salt) { const float H = .085f; const int j = (int)floorf(v / H); const float x = (u + 40) / .24f + .5f * (j & 1); const int i = (int)floorf(x); const float a = x - i, b = v / H - j; C4 c = mixc(hex(0x3A1418), hex(0x7C3428), .2f + .6f * hashf(i, j, salt)); return a < .05f || b < .12f ? mulc(c, .4f) : c; }
    struct Neon { int wall; float a0, a1, z0, z1; const HvWord* word; u32 c; bool tube; };   // wall 0: on the left side wall, 1: on the right one, 2: a board that sticks out at y = a1, from x = a0, .55 wide. tube: only a frame
    std::vector<Neon> neon() const { static std::vector<Neon> v; std::vector<Neon> o = {
        { 1, 7.35f, 9.75f, 2.02f, 2.42f, &W.squeak, 0xFF40A0, false }, { 1, 11.3f, 13.1f, 2.10f, 2.65f, &W.pizza, 0xFFB030, false }, { 1, 14.0f, 16.2f, 2.10f, 2.8f, &W.disco, 0x40E0FF, false }, { 1, 8.35f, 9.45f, .0f, 1.92f, nullptr, 0x30F0E0, true }, { 1, 14.6f, 15.6f, .0f, 2.0f, nullptr, 0xFF60C0, true },
        { 0, 5.75f, 6.75f, .0f, 2.10f, nullptr, 0x30F0E0, true }, { 0, 3.6f, 4.9f, 1.62f, 1.98f, &W.open, 0xFF5030, false }, { 0, 8.4f, 9.2f, .0f, 2.05f, nullptr, 0x30F0E0, true }, { 2, CORNER, 7.5f, 1.80f, 2.12f, &W.bar, 0xFF3030, false }, { 2, CORNER, 9.4f, 2.3f, 2.62f, &W.deli, 0x50FF70, false } }; return o; }
    std::vector<Neon> N;
    static bool ink(const Neon& n, float a, float z, bool flip) { float u = (a - n.a0) / (n.a1 - n.a0); if (flip) u = 1 - u; const float v = (z - n.z0) / (n.z1 - n.z0); if (n.tube) return u >= 0 && u <= 1 && v <= 1 && std::min(std::min(u, 1 - u) * (n.a1 - n.a0), (1 - v) * (n.z1 - n.z0)) < .035f; return rmInk(*n.word, u, v, .02f, .04f, .98f, .96f); }
    C4 glow(int wall, float a, float z) const {              // the light that the signs throw onto their own wall
        C4 o = { 0, 0, 0, 1 }; for (auto& n : N) if (n.wall == wall) { const float da = std::max(0.f, std::max(n.a0 - a, a - n.a1)), dz = std::max(0.f, std::max(n.z0 - z, z - n.z1)), k = .75f * expf(-(da * da + dz * dz) * 3.2f); const C4 c = hex(n.c); o = { o.r + c.r * k, o.g + c.g * k, o.b + c.b * k, 1 }; } return o;
    }
    C4 lane(int wall, float y, float z) const {              // the two long walls
        for (auto& n : N) if (n.wall == wall && ink(n, y, z, wall == 1)) return mixc(hex(n.c), hex(0xFFFFFF), .45f);
        C4 c = wall ? bricks(y, z, 330) : stones(y, z, 0x0C1470, 0x3850E0, 320); float lit = wall ? .30f : .46f + .30f * smooth(9, 2, y);
        for (auto& n : N) if (n.wall == wall && n.tube && y > n.a0 && y < n.a1 && z < n.z1) { const float u = (y - n.a0) / (n.a1 - n.a0); c = mulc(hex(0x18A8A8), .75f + .25f * (fabsf(u - .5f) < .02f ? -1.f : 1.f)); if (fabsf(fabsf(u - .5f) - .25f) < .17f && fabsf(fabsf(z - 1.0f) - .48f) < .36f) c = mulc(c, .62f); lit = .85f; if (hypotf((u - .58f) * (n.a1 - n.a0), z - 1.0f) < .05f) return hex(0xF8E090); }   // teal doors. Some things have to be
        auto window_ = [&](float a0, float a1, float z0, float z1, u32 warm) { if (y < a0 || y > a1 || z < z0 || z > z1) return false; const float u = (y - a0) / (a1 - a0), v = (z - z0) / (z1 - z0); const float e = std::min(std::min(u, 1 - u) * (a1 - a0), std::min(v, 1 - v) * (z1 - z0)); if (e < .05f) { c = hex(0x181018); lit = 1; return true; } c = mulc(hex(warm), .55f + .6f * v); const float who = hashf((int)(u * 7), (int)a0, 340); if (v < .30f + .35f * who && fabsf(fractf(u * 7) - .5f) < .30f) c = mulc(c, .25f); lit = 1; return true; };
        if (wall) { window_(11.2f, 13.2f, .7f, 1.95f, 0xFFC860) || window_(6.0f, 7.4f, .7f, 1.95f, 0xE060A0) || window_(16.3f, 16.9f, .7f, 1.9f, 0x60C0E0); for (float a = 6.2f; a < 17; a += 1.7f) window_(a, a + .9f, 3.4f, 4.9f, hashf((int)(a * 10), 1, 341) < .5f ? 0xF0C070 : 0x283048); }
        else window_(3.55f, 4.95f, .75f, 1.52f, 0xFFA850);
        const C4 g = glow(wall, y, z); return { c.r * (lit + g.r * 1.7f) + g.r * .10f, c.g * (lit + g.g * 1.7f) + g.g * .10f, c.b * (lit + g.b * 1.7f) + g.b * .10f, 1 };
    }
    static C4 sky(float a, float e, float X, float Y) {      // a: to the right, e: up, both for one meter ahead
        C4 c = mixc(hex(0x503058), hex(0x303034), smooth(.0f, .34f, e)); c = mixc(c, hex(0x787080), .5f * smooth(.55f, .75f, pfbm(a * 5 + 40, e * 11 + 40, 4096, 4096, 350, 4)) * smooth(.05f, .4f, e));
        for (int k = 0; k < 3; k++) {                        // three rows of buildings, the nearest one is the darkest
            const float n = 13.f - 3 * k; const int i = (int)floorf(a * n + 50 + k * 7); const float u = a * n + 50 + k * 7 - i, top = (.10f + .20f * hashf(i, k, 351)) * (1 - .22f * k); const bool step = hashf(i, k, 352) < .5f && (u < .2f || u > .8f); if (e > top * (step ? .8f : 1)) continue;
            c = mulc(hex(k == 0 ? 0x383050 : k == 1 ? 0x282440 : 0x181628), 1); const float du = fractf(u * 5), dv = fractf(e * 85 + .3f); if (du > .3f && du < .75f && dv > .35f && hashf(i * 9 + (int)(u * 5), (int)floorf(e * 85 + .3f), 353 + k) < .42f) c = mixc(hex(0xF8D070), hex(0x90B0E0), hashf(i, (int)(e * 85), 356) < .25f ? 1.f : 0.f);
        }
        { const float u = fabsf(a - .118f), W_ = e < .20f ? .036f : e < .27f ? .027f : e < .31f ? .017f : .0025f; if (e < .39f && u < W_) { c = hex(e > .27f ? 0xD8D0E8 : 0x5C5078); if (e < .27f && fractf(u * 110) < .5f && fractf(e * 85) > .4f && hashf((int)(a * 110 + 90), (int)(e * 85), 357) < .55f) c = hex(0xF8E0A0); } if (hypotf(u, e - .392f) < .006f) c = hex(0xFF3030); }   // the tall one
        (void)X; (void)Y; return c;
    }
    C4 ground(V3 p) const {
        if (p.x < CURB) { const float j = std::min(fractf(p.x * 1.1f + 9), fractf(p.y * .8f)); C4 c = mixc(hex(0x50505C), hex(0x74747C), pfbm(p.x * 9 + 60, p.y * 9 + 60, 4096, 4096, 360, 3)); if (j < .03f) c = mulc(c, .45f); if (p.x > CURB - .16f) c = mulc(hex(0x9090A0), .9f); const float gum = hypotf(fractf(p.x * 2.1f) - hashf((int)floorf(p.x * 2.1f), (int)floorf(p.y * 1.3f), 361), (fractf(p.y * 1.3f) - .5f) * 1.6f); return gum < .035f ? mulc(c, .5f) : c; }
        C4 c = mixc(hex(0x202028), hex(0x3C3C46), pfbm(p.x * 14 + 60, p.y * 14 + 60, 4096, 4096, 362, 3)); if (fabsf(p.x - 3.95f) < .05f) c = hex(0x605020); return c;
    }
    static float puddle(V3 p) { return smooth(.50f, .60f, pfbm(p.x * .8f + 60, p.y * .45f + 60, 4096, 4096, 363, 3)); }

    // ---- light on people and things: warm neon from the street on the right, blue night, and pink from behind
    static C4 lit(const HvSkin& k, V3 d, V3 n, float sh, float open, bool near_) {
        const V3 key = norm(near_ ? V3{ .85f, -.42f, .32f } : V3{ .45f, -.70f, .55f }), back = norm(V3{ -.7f, .55f, .2f }), r = d - n * (2 * dot(d, n)); const float a = std::max(0.f, dot(n, key)) * sh, b = std::max(0.f, dot(n, back)), rim = powf(1 - sat(-dot(d, n)), 3), up = .5f + .5f * n.z;
        const float base = (near_ ? .20f : .34f) * open; C4 l = { base * (.85f + .2f * up) + a * 1.02f + b * .30f + rim * .35f, base * (.85f + .25f * up) + a * .92f + b * .05f + rim * .10f, base * (1.15f + .3f * up) + a * .78f + b * .28f + rim * .32f, 1 }; l = mixc(l, { 1.15f, 1.15f, 1.15f, 1 }, k.glow);
        C4 c = { k.c.r * l.r, k.c.g * l.g, k.c.b * l.b, 1 }; const float spec = powf(std::max(0.f, dot(r, key)), k.gloss) * sh; if (k.spark > .7f) { const C4 e = r.x > 0 ? mixc(hex(0x40204C), hex(0xFFC8A0), smooth(.1f, .8f, r.x)) : mixc(hex(0x101430), hex(0x5060C0), sat(r.z + .3f)); c = mixc(c, { k.c.r * e.r * 1.6f, k.c.g * e.g * 1.6f, k.c.b * e.b * 1.6f, 1 }, .6f); } return addc(c, spec * k.spark);
    }
    static HvSkin skin(int who, int m, V3 p, V3 n) {
        if (who == 0) { const V3 q = p - hostAt(); return epSkin(m, EpHost::isHead(m) ? EpHost::head(q) : q, n, nullptr); } if (who == 1) return epSkin(m, hvSpin(p - ladyAt(), -.10f), n, &EP_CAST[EP_RED]);
        switch (m) { case M_CAB: { const V3 q = p - cabAt(); C4 c = hex(0xF8B810); if (fabsf(n.x) > .6f && q.z > .60f && q.z < .72f && ((int)floorf(q.y * 14 + 90) + (q.z > .66f)) & 1) c = hex(0x101010); return { c, 30, .4f, .10f }; } case M_CABGLASS: return { hex(0x202838), 50, .9f, 0 }; case M_CABDARK: return { hex(0x141418), 20, .4f, 0 }; case M_CABLAMP: return { hex(0xFFFCE0), 10, 0, 1 }; case M_CABCHROME: return { hex(0xC0C4D0), 40, .9f, 0 }; case M_CABSIGN: return { hex(0xFFF0B0), 10, 0, 1 }; case M_HYDRANT: return { hex(0xD02020), 24, .4f, 0 }; case M_ROPE: return { hex(0xB01030), 10, .15f, .2f }; default: return { hex(0xF0C050), 30, .8f, 0 }; }
    }

    // What one sees from o along d. deep: how often it may still be mirrored on the wet street
    C4 look(V3 o, V3 d, int deep) const {
        float t = 1e6f; C4 c = d.y > .02f ? sky(d.x / d.y, std::max(0.f, d.z / d.y), 0, 0) : hex(0x101018); auto at = [&](float s) { return o + d * s; };
        if (d.y > 0) {
            float s = (21 - o.y) / d.y; V3 p = at(s); if (p.x > RIGHT && p.z < 7) { t = s; c = mulc(bricks(p.x, p.z, 370), .35f); if (fractf(p.x * .8f) > .4f && fractf(p.z * .5f) > .45f) c = hex(0xC89848); }
            s = (13.6f - o.y) / d.y; p = at(s); if (p.x < CORNER && p.z < 9 && s < t) { t = s; c = mulc(stones(p.x, p.z, 0x101030, 0x384090, 371), .5f); if (fractf(p.x * 1.1f) > .45f && fractf(p.z * .6f) > .45f) c = hex(0xD8B060); }
            s = (FRONT - o.y) / d.y; p = at(s); if (s > 0 && s < t && p.x < CORNER) { t = s; const float shade = mixf(.40f, .17f, smooth(-.75f, -1.35f, p.x)); c = mulc(stones(p.x, p.z, 0x0C1470, 0x3850E0, 320), shade); }
            for (auto& n : N) if (n.wall == 2) { s = (n.a1 - o.y) / d.y; p = at(s); const float u = (p.x - n.a0) / .78f, v = (p.z - n.z0) / (n.z1 - n.z0); if (s > 0 && s < t && u > 0 && u < 1 && v > 0 && v < 1) { t = s; c = rmInk(*n.word, u, v, .08f, .08f, .92f, .92f) ? mixc(hex(n.c), hex(0xFFFFFF), .5f) : hvEdge(u, v) < .05f ? hex(n.c) : hex(0x180C1C); } }
        }
        if (d.x < 0) { const float s = (CORNER - o.x) / d.x; const V3 p = at(s); if (s > 0 && s < t && p.z < 11 && ((p.y > FRONT && p.y < LEFT_END) || p.y > 13.6f)) { t = s; c = p.y > 13 ? mulc(stones(p.y, p.z, 0x101030, 0x384090, 372), .5f) : lane(0, p.y, p.z); } }
        if (d.x > 0) { const float s = (RIGHT - o.x) / d.x; const V3 p = at(s); if (s > 0 && s < t && p.y < RIGHT_END && p.z < 10) { t = s; c = lane(1, p.y, p.z); } }
        bool floor_ = false; if (d.z < 0) { const float s = -o.z / d.z; if (s < t && s < 60) { t = s; floor_ = true; } }
        int who = -1; PHit hit = { 9, 0 };
        for (int i = 0; i < 4; i++) {
            const Thing& T = things()[i]; const V3 q = T.mid - o; const float b = dot(q, d), e = dot(q, q) - b * b; if (e > T.r * T.r) continue; const float k = sqrtf(T.r * T.r - e); float s = std::max(.02f, b - k); const float end = std::min(t, b + k);
            for (int j = 0; j < 110 && s < end; j++) { const PHit g = one(T.who, at(s)); if (g.d < .0007f * s + .0005f) { t = s; who = T.who; hit = g; floor_ = false; break; } s += g.d * .9f; }
        }
        const V3 p = at(t);
        if (who >= 0) {
            auto m = [who](V3 q) { return one(who, q); }; const V3 n = pNormal(m, p, who == 0 ? .0022f : .004f), key = norm(who ? V3{ .45f, -.70f, .55f } : V3{ .85f, -.42f, .32f }); float shut = 0; for (float r : { .03f, .07f, .14f }) shut += std::max(0.f, 1 - m(p + n * r).d / r) / 3;
            return satc(lit(skin(who, hit.m, p, n), d, n, deep ? pShadow(m, p + n * .012f, key, 1.6f, 9) : 1, 1 - .75f * shut, who == 0));
        }
        if (floor_) {
            c = ground(p); float dark = 1; const V3 a = p - ladyAt(); dark -= .65f * smooth(.62f, .10f, hypotf(a.x + .16f, a.y * .8f - .06f)); const V3 b = p - cabAt(); dark -= .7f * smooth(.3f, .0f, rmFlat(b.x, b.y, .85f, 2.1f, .2f));
            const C4 l = glow(0, p.y, 1.0f), r = glow(1, p.y, 1.0f); const float kl = .8f * expf(-1.4f * fabsf(p.x - CORNER)), kr = .8f * expf(-1.0f * fabsf(p.x - RIGHT)); c = { c.r * (.62f + l.r * kl + r.r * kr) * dark, c.g * (.62f + l.g * kl + r.g * kr) * dark, c.b * (.70f + l.b * kl + r.b * kr) * dark, 1 };
            if (deep > 0 && p.y < 40) { const float wet = p.x < CURB - .16f ? .10f + .34f * puddle(p) : .20f + .38f * puddle(p); const V3 n = norm(V3{ .05f * (pnoise(p.x * 9 + 60, p.y * 5 + 60, 4096, 4096, 364) - .5f), .10f * (pnoise(p.x * 7 + 90, p.y * 7 + 60, 4096, 4096, 365) - .5f), 1 }); const V3 m = d - n * (2 * dot(d, n)); if (m.z > 0) c = mixc(c, look(p + V3{ 0, 0, .004f }, norm(m), deep - 1), wet); }
        }
        return c;
    }
    void steam(BShot& s) const {                             // out of a manhole on the road, in front of the cab
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float d = 7.6f, X = (x - w * .5f) / f * d, Z = eye.z + (h * HORIZON - y) / f * d, z = Z / 2.3f; if (z < 0 || z > 1) continue; const float mid = 2.55f + .35f * z + .15f * sinf(z * 7), wide = .10f + .45f * z, k = sat(1 - fabsf(X - mid) / wide), n = pfbm(X * 3 + 60, Z * 2.2f + 60, 4096, 4096, 366, 4); u32& c = s.c[(size_t)y * w + x]; c = mixu(c, 0xB8A8C8, .62f * smooth(0, .7f, k) * smooth(.36f, .62f, n) * (1 - z) * smooth(0, .06f, z)); }
    }
    void badge(BShot& s) const {                             // bottom right: who made this
        const float a = h * .092f, x0 = w * .772f, y0 = h * .838f;
        for (int y = (int)(y0 - 2); y < h; y++) for (int x = (int)(x0 - h * .10f); x < w; x++) {
            C4 o = { 0, 0, 0, 0 }; for (int k = 0; k < 16; k++) {
                const float u = (x + (k % 4 + .5f) / 4 - x0) / a, v = (y + (k / 4 + .5f) / 4 - y0) / a; C4 c; const float r = hypotf(u - .5f, v - .5f);
                if (r < .52f) c = rmInk(W.oi, u, 1 - v, .20f, .10f, .80f, .92f) ? hex(0xFFF0C0) : r > .45f ? hex(0xFFF0C0) : hex(0xB01020); else if (rmInk(W.a, u, 1 - v, -.55f, .28f, -.12f, .72f) || rmInk(W.line1, u, 1 - v, 1.16f, .50f, 3.05f, .98f) || rmInk(W.line2, u, 1 - v, 1.16f, .02f, 2.75f, .50f)) c = hex(0xF03030); else continue; o = { o.r + c.r, o.g + c.g, o.b + c.b, o.a + 1 };
            }
            if (o.a > 0) { u32& c = s.c[(size_t)y * w + x]; c = mixu(c, toU(mulc(o, 1 / o.a)), o.a / 16); }
        }
    }
    void make(BShot& o, std::atomic<int>& done) {
        N = neon(); o.w = w; o.h = h; o.c.assign((size_t)w * h, 0);        pRows(h, [&](int y) { for (int x = 0; x < w; x++) {
            auto part = [&](int i, int j) { return satc(look(eye, norm(V3{ (x + .25f + .5f * i - w * .5f) / f, 1, (h * HORIZON - y - .25f - .5f * j) / f }), 1)); };
            C4 a = part(0, 0), b = part(1, 1); const float off = fabsf(a.r - b.r) + fabsf(a.g - b.g) + fabsf(a.b - b.b); a = { (a.r + b.r) / 2, (a.g + b.g) / 2, (a.b + b.b) / 2, 1 };
            if (off > .06f) { const C4 c = part(1, 0), d = part(0, 1); a = { a.r / 2 + (c.r + d.r) / 4, a.g / 2 + (c.g + d.g) / 4, a.b / 2 + (c.b + d.b) / 4, 1 }; }   /* only where something happens it looks twice */
            auto harder = [](float v) { return mixf(v, v * v * (3 - 2 * v), .45f); }; o.c[(size_t)y * w + x] = toU({ harder(a.r), harder(a.g), harder(a.b), 1 });
        } ++done; });
        steam(o); EpLogo(w, (int)(h * .52f), 4).draw(o); badge(o); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u32& c = o.c[(size_t)y * w + x]; c = bDither(hex(c), x, y); }
    }
};
