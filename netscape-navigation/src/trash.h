// trash.h - what comes out of Binny when he is sick: banana peels, paper, slime and other things he was keeping.
// Each thing is a little 3D model, rendered once in 12 positions like Binny himself, and then thrown around the desktop as a flat picture.
// sick.h decides when; this file has the models, the slime, and how all of it falls, piles up and gets kicked by the mouse.
#pragma once

enum { JK_BANANA, JK_PAPER, JK_LETTER, JK_CAN, JK_FISH, JK_CORE, JK_SANDWICH, JK_FLOPPY, JK_SOCK, JK_EGG, JK_BOTTLE, JK_COG, JK_BRASS, JK_SCREW, JK_SPRING, JK_NUT, JK_CONDOM, JK_KINDS };
static const int JK_SIZE = 42, JK_TURNS = 12;                // dots, and pictures for one full turn
static const float JK_HALF = 1.18f;                          // half of the picture, in the units of the models
static const float JK_RADIUS[JK_KINDS] = { 13, 12, 12, 11, 10, 10, 11, 12, 11, 11, 11, 14, 10, 9, 10, 9, 11 };   // how much room each one takes, in dots
static bool jkFlat(int k) { return k == JK_LETTER || k == JK_FLOPPY || k == JK_FISH || k == JK_COG || k == JK_BRASS || k == JK_NUT; }   // never seen from the edge
static bool jkMetal(int k) { return k == JK_CAN || (k >= JK_COG && k <= JK_NUT); }
// What he brings up depends on the color of the slime: his dinner, then a desk drawer, then parts of something
static const std::vector<int> JK_MEAL[] = {
    { JK_BANANA, JK_BANANA, JK_CORE, JK_FISH, JK_SANDWICH, JK_EGG, JK_CAN },
    { JK_PAPER, JK_PAPER, JK_LETTER, JK_FLOPPY, JK_SOCK, JK_BOTTLE, JK_BOTTLE },
    { JK_COG, JK_BRASS, JK_SCREW, JK_SCREW, JK_SPRING, JK_SPRING, JK_NUT },
};

// ------------------------------------------------------------------ the models: how far away, and which part (m)
static PHit jkBanana(V3 p) {
    // Four strips that hang from the stem, and no two alike: each follows its own curve, drifts to a side and twists
    static const int N = 7;
    struct Strip { float turn, bend[4][2], sway, twist, wide; float x[N + 1], y[N + 1], c, s; };
    static const std::vector<Strip> STRIPS = [] {
        std::vector<Strip> v = {
            { .15f, { { .04f, .46f }, { .62f, .66f }, { 1.05f, .02f }, { .70f, -.62f } }, .18f, .5f, .27f },     // falls over and curls back under
            { 1.75f, { { .04f, .46f }, { .50f, .42f }, { .30f, -.45f }, { .74f, -.66f } }, -.26f, -.9f, .25f },   // hangs down, the end lies on the floor
            { 3.30f, { { .04f, .46f }, { .42f, .52f }, { .66f, -.70f }, { 1.12f, -.34f } }, -.16f, 1.5f, .26f },  // the end turned up, inside out
            { 4.75f, { { .04f, .46f }, { .52f, .50f }, { .62f, -.10f }, { .46f, -.68f } }, .24f, .7f, .24f } };
        for (auto& s : v) {
            s.c = cosf(s.turn); s.s = sinf(s.turn);
            for (int i = 0; i <= N; i++) { const float t = i / (float)N, k = 1 - t, w[4] = { k * k * k, 3 * k * k * t, 3 * k * t * t, t * t * t }; s.x[i] = s.y[i] = 0; for (int j = 0; j < 4; j++) { s.x[i] += w[j] * s.bend[j][0]; s.y[i] += w[j] * s.bend[j][1]; } }
        }
        return v;
    }();
    PHit h = { 9, 0 };
    for (auto& s : STRIPS) {
        const float x = p.x * s.c + p.z * s.s, side = p.z * s.c - p.x * s.s;
        float best = 1e9f, u = 0, up = 0, over = 0;           // up: above or below the skin. over: past the end of the strip
        for (int i = 0; i < N; i++) {
            const float ax = s.x[i], ay = s.y[i], dx = s.x[i + 1] - ax, dy = s.y[i + 1] - ay, l = hypotf(dx, dy), raw = ((x - ax) * dx + (p.y - ay) * dy) / (l * l), t = sat(raw), ex = x - ax - dx * t, ey = p.y - ay - dy * t, d = ex * ex + ey * ey;
            if (d < best) { best = d; u = (i + t) / N; up = (ey * dx - ex * dy) / l; over = i == N - 1 ? std::max(0.f, raw - 1) * l : i == 0 ? std::max(0.f, -raw) * l : 0; }
        }
        const float z0 = side - s.sway * u * u, a = s.twist * u * u, ca = cosf(a), sa = sinf(a), z = z0 * ca - up * sa;
        const float wide = s.wide * (.75f + 1.0f * u - 1.45f * u * u * u), n = z0 * sa + up * ca + (.9f - 1.6f * u) * z * z;   // round like the banana near the stem, slack further out
        h = pMin(h, { std::max(std::max(fabsf(n) - .030f, fabsf(z) - wide), over) * .55f, u > .95f ? 2 : n > 0 ? 0 : 1 });
    }
    h.d = pSmin(h.d, pEl(p, { 0, .44f, 0 }, { .17f, .15f, .17f }), .06f);
    h = pMin(h, { sdCaps(p, { 0, .50f, 0 }, { .10f, .84f, .03f }, .075f), 0 });
    return pMin(h, { len(p - V3{ .12f, .90f, .04f }) - .085f, 2 });
}
static PHit jkPaper(V3 p) {   // a ball with many flat sides
    static V3 side[26]; static float far_[26];
    static const bool ready = [] {
        for (int i = 0; i < 26; i++) { const float y = 1 - (i + .5f) / 13, r = sqrtf(1 - y * y), a = i * 2.39996f; side[i] = { r * cosf(a), y, r * sinf(a) }; far_[i] = .56f + .22f * hashf(i, 3, 5); }
        return true;
    }();
    (void)ready;
    float d = len(p) - .84f;
    for (int i = 0; i < 26; i++) d = std::max(d, dot(p, side[i]) - far_[i]);
    return { d * .9f, 0 };
}
static PHit jkLetter(V3 p) { p.z += .17f * sinf(p.y * 3.3f + .5f) + .10f * sinf(p.x * 3.6f); return { (sdBox(p, { .62f, .80f, .008f }) - .012f) * .65f, 0 }; }
static PHit jkCan(V3 p) {
    const float r = hypotf(p.x, p.z);
    const float wall = std::max(r - .45f - .014f * sinf(p.y * 34), fabsf(p.y) - .66f), hole = std::max(r - .40f, -.40f - p.y);
    PHit h = { std::max(wall, -hole) * .8f, r < .42f && p.y > -.5f ? 2 : fabsf(p.y) < .46f ? 1 : 0 };
    h = pMin(h, { (hypotf(r - .45f, p.y - .66f) - .03f), 0 });
    V3 q = p - V3{ 0, .68f, -.42f };                          // the lid, still hanging on at the back
    const float c = cosf(1.15f), s = sinf(1.15f); q = { q.x, q.y * c - q.z * s, q.y * s + q.z * c };
    return pMin(h, { std::max(hypotf(q.x, q.z - .42f) - .42f - .03f * sinf(atan2f(q.z - .42f, q.x) * 14), fabsf(q.y) - .02f) * .8f, 0 });
}
static PHit jkFish(V3 p) {
    PHit h = { pEl(p, { -.70f, 0, 0 }, { .33f, .28f, .15f }), 0 };
    h = pMin(h, { sdCaps(p, { -.5f, 0, 0 }, { .72f, 0, 0 }, .05f), 0 });
    for (int i = 0; i < 4; i++) { const float x = -.26f + i * .25f, l = .40f - .07f * i; h = pMin(h, { sdCaps(p, { x + .07f, l, .03f }, { x, 0, 0 }, .042f), 0 }); h = pMin(h, { sdCaps(p, { x + .07f, -l, .03f }, { x, 0, 0 }, .042f), 0 }); }
    for (int s = -1; s <= 1; s += 2) h = pMin(h, { sdCaps(p, { .72f, 0, 0 }, { 1.02f, s * .32f, 0 }, .06f), 0 });
    return pMin(h, { len(p - V3{ -.78f, .08f, .13f }) - .065f, 1 });
}
static PHit jkCore(V3 p) {
    const float r = hypotf(p.x, p.z), y = fabsf(p.y);
    PHit h = { std::max(r - .19f - .95f * y * y, y - .62f) * .62f - .03f, y > .43f ? 0 : 1 };
    return pMin(h, { sdCaps(p, { 0, .55f, 0 }, { .12f, .92f, 0 }, .04f), 2 });
}
static PHit jkSandwich(V3 p) {
    const float edge = std::max(-p.z - .42f, std::max(.866f * p.x + .5f * p.z, -.866f * p.x + .5f * p.z) - .46f);
    PHit h = { 9, 0 };
    for (int s = -1; s <= 1; s += 2) h = pMin(h, { (slab(edge, p.y - s * .23f, .14f, .06f)) * .9f, edge > -.05f ? 1 : 0 });
    return pMin(h, { std::max(edge - .06f - .05f * sinf(p.x * 13 + p.z * 9), fabsf(p.y + .03f * sinf(p.x * 8)) - .05f) * .7f, 2 });
}
static PHit jkFloppy(V3 p) { return pMin({ sdBox(p, { .68f, .70f, .045f }) - .02f, 0 }, { sdBox(p - V3{ -.05f, .47f, 0 }, { .36f, .23f, .075f }) - .01f, 1 }); }
static PHit jkSock(V3 p) {
    p.z *= 1.25f;
    const float leg = sdCaps(p, { -.24f, .74f, 0 }, { -.16f, -.28f, 0 }, .25f), foot = sdCaps(p, { -.12f, -.36f, 0 }, { .52f, -.50f, .04f }, .25f);
    return { std::max(pSmin(leg, foot, .18f), p.y - .74f) * .75f, 0 };
}
static PHit jkEgg(V3 p) {   // half a shell, and what is left in it
    const float l = len({ p.x / .82f, p.y / 1.0f, p.z / .82f }), a = atan2f(p.z, p.x) / TAU * 9;
    PHit h = { std::max((fabsf(l - .72f) - .035f) * .8f, p.y - .12f - .20f * fabsf(fractf(a) - .5f)) * .8f, l > .72f ? 0 : 1 };
    return pMin(h, { pEl(p, { .05f, -.26f, .05f }, { .36f, .24f, .36f }), 2 });
}
static PHit jkBottle(V3 p) {
    const float r = hypotf(p.x, p.z), s = sat((p.y - .10f) / .36f), wide = .37f - .23f * s * s * (3 - 2 * s);
    PHit h = { std::max(r - wide, fabsf(p.y) - .98f) * .7f - .02f, p.y > .97f && r < .10f ? 2 : p.y > -.68f && p.y < -.02f ? 1 : 0 };
    return pMin(h, { std::max(r - .19f, fabsf(p.y - .90f) - .07f) * .9f, r < .10f ? 2 : 0 });
}
static PHit jkCog(V3 p, int teeth) {
    const float r = hypotf(p.x, p.y), tooth = clampv(cosf(atan2f(p.y, p.x) * teeth) * 2.4f, -1.f, 1.f), rim = .80f + .15f * tooth;
    const float thick = r > .34f && r < .56f ? .07f : .17f;   // a groove between the hub and the rim
    return { std::max(std::max(r - rim, .17f - r), fabsf(p.z) - thick) * .6f, r > .34f && r < .56f ? 1 : 0 };
}
static PHit jkScrew(V3 p) {
    const float r = hypotf(p.x, p.z), point = .20f * sat((p.y + 1.02f) / .34f), a = atan2f(p.z, p.x);
    const float thread = std::max(r - point - .055f * sinf(p.y * 30 + a) * sat((.45f - p.y) * 8), std::max(p.y - .70f, -1.02f - p.y));
    PHit h = { thread * .5f, 0 };
    const float head = std::max(len(V3{ p.x, (p.y - .60f) * 1.25f, p.z }) - .46f, .60f - p.y), slot = std::max(fabsf(p.x) - .08f, .80f - p.y);
    return pMin(h, { std::max(head, -slot) * .7f, slot < .02f ? 1 : 0 });
}
static PHit jkSpring(V3 p) {   // the nearest winding of one long wire
    static const float RISE = .36f;
    const float a = atan2f(p.z, p.x) / TAU, k = floorf(p.y / RISE - a + .5f), y = (k + a) * RISE;
    return { std::max(hypotf(hypotf(p.x, p.z) - .44f, p.y - y) - .085f, fabsf(p.y) - .92f) * .7f, 0 };
}
static PHit jkNut(V3 p) {
    const float x = fabsf(p.x), y = fabsf(p.y), r = hypotf(p.x, p.y);
    return { std::max(std::max(std::max(y, x * .866f + y * .5f) - .62f, .33f + .03f * sinf(p.z * 30) - r), fabsf(p.z) - .24f) * .7f, r < .37f ? 1 : 0 };
}
static PHit jkCondom(V3 p) {   // used: out of the foil, stretched and limp. It is empty
    const V3 q = { p.x, p.y, p.z * 1.2f };                    // it lies a little flat
    const V3 top = { -.50f, .48f, 0 }, a = { -.40f, .06f, 0 }, b = { -.04f, -.40f, 0 }, end = { .50f, -.46f, 0 };
    float tube = pSmin(sdCaps(q, top, a, .24f), sdCaps(q, a, b, .23f), .06f);
    tube = pSmin(tube, sdCaps(q, b, end, .28f), .08f);
    tube = pSmin(tube, sdCaps(q, end, { .90f, -.34f, 0 }, .09f), .06f);   // the tip
    const V3 o = p - V3{ -.55f, .68f, .05f }; const float cs = cosf(.85f), sn = sinf(.85f), y = o.y * cs + o.z * sn, z = o.z * cs - o.y * sn, r = hypotf(o.x, z);
    tube = std::max(tube, y);                                 // cut off where the ring is
    PHit h = { tube * .75f, 0 };
    h = pMin(h, { std::max(r - .28f, fabsf(y) - .02f) * .8f, 2 });   // looking into it
    return pMin(h, { hypotf(r - .32f, y) - .075f, 1 });
}
static PHit jkAt(int k, V3 p) {
    switch (k) {
    case JK_BOTTLE: return jkBottle(p); case JK_COG: return jkCog(p, 9); case JK_BRASS: { PHit h = jkCog(p * 1.4f, 7); h.d /= 1.4f; return h; }
    case JK_SCREW: return jkScrew(p); case JK_SPRING: return jkSpring(p); case JK_NUT: return jkNut(p); case JK_CONDOM: return jkCondom(p);
    case JK_BANANA: return jkBanana(p); case JK_PAPER: return jkPaper(p); case JK_LETTER: return jkLetter(p); case JK_CAN: return jkCan(p); case JK_FISH: return jkFish(p);
    case JK_CORE: return jkCore(p); case JK_SANDWICH: return jkSandwich(p); case JK_FLOPPY: return jkFloppy(p); case JK_SOCK: return jkSock(p); default: return jkEgg(p);
    }
}
// the color of a spot, and how much it shines
static C4 jkColor(int k, int m, V3 p, float& shine) {
    const float n = pnoise(p.x * 5 + 40, p.y * 5 + p.z * 4 + 40, 4096, 4096, k + 2);
    shine = .08f;
    switch (k) {
    case JK_BANANA: {
        const float spot = pnoise(p.x * 11 + 40, p.y * 9 + p.z * 10 + 40, 4096, 4096, 21);
        shine = m ? .05f : .25f; if (m == 2) return hex(0x4A3014);
        if (m == 1) return spot > .72f ? hex(0xD8BC78) : hex(0xF8EDC4);
        return spot > .74f ? hex(0x6A4412) : n > .66f ? hex(0xD8A424) : hex(0xFFD42A);
    }
    case JK_PAPER: return fabsf(fractf(p.y * 3.4f + p.x * .8f) - .5f) < .07f ? hex(0x9CB4E0) : hex(0xFFFFFF);
    case JK_LETTER: { if (p.x > .28f && p.y > .42f) return hex(0xD83030); const float row = fractf(p.y * 5.5f); const bool ink = p.y < .36f && p.y > -.62f && fabsf(p.x) < .46f && row < .30f && !(p.y < -.45f && p.x > .1f); return ink ? hex(0x50586C) : hex(0xFFFFFF); }
    case JK_CAN: shine = m == 1 ? .3f : .9f; if (m == 2) return hex(0x5C5046); if (m == 1) return fabsf(p.y) > .38f ? hex(0xF0C020) : hypotf(atan2f(p.x, p.z), p.y * 2) < .55f ? hex(0xFFF4DC) : hex(0xC82020); return hex(0xC4CCD6);
    case JK_FISH: return m ? hex(0x101014) : hex(0xF0EAD4);
    case JK_CORE: shine = .4f; if (m == 2) return hex(0x5A3A1A); if (m == 0) return hex(0xD81C1C); return hypotf(fabsf(p.x) - .08f, p.y * .7f) < .075f && fabsf(p.z) > .05f ? hex(0x4A2A10) : n > .60f ? hex(0xD0A45C) : hex(0xF8ECBC);
    case JK_SANDWICH: if (m == 2) return hex(0x3C9C28); if (n > .60f) return hex(0x5E9468); return m ? hex(0x9C6428) : hex(0xEAD2A0);
    case JK_FLOPPY: shine = .5f; if (m) return p.x > .02f && p.x < .18f ? hex(0x303848) : hex(0xC8D0D8); if (p.y < .08f && fabsf(p.x) < .52f && p.z > 0) return p.y > -.08f ? hex(0xE03030) : fractf(p.y * 6) < .25f ? hex(0x8890A0) : hex(0xFFFFFF); if (p.z < 0 && hypotf(p.x, p.y + .05f) < .2f) return hex(0xC8D0D8); return hex(0x2A44C0);
    case JK_SOCK: if (p.x > .46f || (p.y > .40f && fractf(p.y * 4.4f) < .5f)) return hex(0xD03048); if (hypotf(p.x + .20f, p.y + .46f) < .20f) return hex(0xD03048); return n > .66f ? hex(0xA8A07C) : hex(0xF0EEE2);
    case JK_BOTTLE: shine = m == 1 ? .1f : 1; if (m == 2) return hex(0x0C2410); if (m == 1) return fabsf(p.y + .35f) > .27f ? hex(0xC89020) : fabsf(p.x) < .16f && fabsf(p.y + .35f) < .12f ? hex(0xB02020) : hex(0xFFF4D8); return hex(0x2C9040);
    case JK_COG: shine = .8f; return n > .66f ? hex(0xA0623C) : m ? hex(0x7C8694) : hex(0xBCC6D2);
    case JK_BRASS: shine = .8f; return m ? hex(0xA87820) : hex(0xECBC48);
    case JK_SCREW: shine = .9f; return m ? hex(0x505864) : hex(0xC8D0DA);
    case JK_SPRING: shine = .9f; return hex(0xB4C0D0);
    case JK_NUT: shine = .7f; return m ? hex(0x5A6270) : n > .64f ? hex(0xA0623C) : hex(0xB0B8C4);
    case JK_CONDOM: shine = .9f; return m == 2 ? hex(0x8C8450) : m ? hex(0xE0D898) : hex(0xF0ECCC);
    default: shine = m == 2 ? .8f : .15f; return m == 2 ? hex(0xFFB010) : m == 1 ? hex(0xFFF8EC) : hex(0xE8CDA8);
    }
}

// ------------------------------------------------------------------ the pictures
struct JkPic { u32 c[JK_SIZE * JK_SIZE]; u8 a[JK_SIZE * JK_SIZE]; };
static struct JkArt {
    std::vector<JkPic> pic; std::atomic<bool> ok{ false }; bool up = false; double ms = 0;
    const JkPic& at(int kind, float turn) const { const int f = (int)floorf(turn / TAU * JK_TURNS + .5f); return pic[(size_t)kind * JK_TURNS + ((f % JK_TURNS) + JK_TURNS) % JK_TURNS]; }
    static void paint(int k, int f, JkPic& o) {
        const float turn = f * TAU / JK_TURNS, thin = k == JK_CONDOM ? 0 : jkFlat(k) ? .75f * sinf(turn) : turn, tip = jkFlat(k) ? .25f : .55f;
        const float cz = cosf(turn), sz = sinf(turn), cy = cosf(thin), sy = sinf(thin), cx = cosf(tip), sx = sinf(tip);
        auto own = [&](V3 p) {   // from the picture into the model
            p = { p.x, p.y * cx + p.z * sx, p.z * cx - p.y * sx };
            p = { p.x * cz - p.y * sz, p.x * sz + p.y * cz, p.z };
            return V3{ p.x * cy - p.z * sy, p.y, p.x * sy + p.z * cy };
        };
        auto map = [&](V3 p) { return jkAt(k, own(p)); };
        const V3 L = norm({ -.50f, .80f, .62f });
        for (int y = 0; y < JK_SIZE; y++) for (int x = 0; x < JK_SIZE; x++) {
            const int at_ = y * JK_SIZE + x; o.a[at_] = 0;
            V3 p = { ((x + .5f) / JK_SIZE * 2 - 1) * JK_HALF, (1 - (y + .5f) / JK_SIZE * 2) * JK_HALF, 1.5f };
            PHit h = {}; bool hit = false;
            for (int i = 0; i < 70 && p.z > -1.5f; i++) { h = map(p); if (h.d < .004f) { hit = true; break; } p.z -= h.d; }
            if (!hit) continue;
            V3 n = pNormal(map, p, .012f); if (n.z < 0) n = n * -1;
            float shine; const C4 c = jkColor(k, h.m, own(p), shine);
            const float lit = pShadow(map, p + n * .05f, L, 1.6f, 14), up = n.y * .5f + .5f;
            float v = .34f + .16f * up + .66f * std::max(0.f, dot(n, L)) * (lit > .5f ? 1 : .15f);
            v = floorf(v * 9 + .5f) / 9;                      // few shades, like the rest of him
            const V3 r = n * (2 * n.z) - V3{ 0, 0, 1 }; const float s = floorf(powf(std::max(0.f, dot(r, L)), 18) * lit * shine * 4 + .5f) / 4;
            o.a[at_] = 1; o.c[at_] = toU({ c.r * v + s, c.g * v + s, c.b * v + s, 1 });
        }
    }
    void start() {
        if (up) return;
        up = true;
        std::thread([this] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
            const double t = nowMs(); pic.resize(JK_KINDS * JK_TURNS);
            for (int i = 0; i < JK_KINDS * JK_TURNS; i++) paint(i / JK_TURNS, i % JK_TURNS, pic[i]);
            ms = nowMs() - t; ok = true;
        }).detach();
    }
} JKART;

// ------------------------------------------------------------------ how it falls
struct Junk { int kind; float x, y, vx, vy, turn, spin; double born; bool asleep = false, home = false; float still = 0, go = 0, hx = 0, hy = 0; };   // home: it is on its way back into him
struct Goo { float x, y, vx, vy, r, stick, top; double born; int st = 0, color = 0; };   // st: 0 flies, 1 runs down the glass, 2 a puddle on the task bar
static struct { std::vector<Junk> v; std::vector<Goo> goo; float mx = -1, my = -1; } JK;
static const float JK_PULL = 900;                            // dots per second, per second
static const double GOO_DRY = 15000, GOO_GONE = 21000;       // when slime starts to dry, and when nothing is left

static void junkWake(Junk& a) { a.asleep = false; a.still = 0; }
static void junkStep(float dt) {
    const float floor_ = (float)(SH - BAR);
    for (auto& a : JK.v) {
        if (a.home || a.asleep) continue;
        const float r = JK_RADIUS[a.kind];
        a.vy += JK_PULL * dt; a.x += a.vx * dt; a.y += a.vy * dt; a.turn += a.spin * dt;
        if (a.x < r) { a.x = r; a.vx = fabsf(a.vx) * .5f; } if (a.x > SW - r) { a.x = SW - r; a.vx = -fabsf(a.vx) * .5f; }
        if (a.y > floor_ - r) {
            if (a.vy > 220 && (jkMetal(a.kind) || a.kind == JK_FLOPPY || a.kind == JK_BOTTLE)) sfx(a.kind == JK_BOTTLE ? 2300.f : jkMetal(a.kind) ? 1500.f : 700.f, a.kind == JK_BOTTLE ? 1900.f : 500.f, .06f, .05f, WV_FM);
            a.y = floor_ - r; a.vy = a.vy > 70 ? -a.vy * .32f : 0;
            a.vx *= std::max(0.f, 1 - 5 * dt); a.spin += (a.vx / r - a.spin) * std::min(1.f, 14 * dt);
        }
    }
    for (size_t i = 0; i < JK.v.size(); i++) for (size_t j = i + 1; j < JK.v.size(); j++) {   // they lie on each other
        Junk &a = JK.v[i], &b = JK.v[j];
        if (a.home || b.home || (a.asleep && b.asleep)) continue;
        const float dx = b.x - a.x, dy = b.y - a.y, r = JK_RADIUS[a.kind] + JK_RADIUS[b.kind], d2 = dx * dx + dy * dy;
        if (d2 >= r * r || d2 < 1e-4f) continue;
        const float d = sqrtf(d2), nx = dx / d, ny = dy / d, v = (b.vx - a.vx) * nx + (b.vy - a.vy) * ny;
        if (v < -120) { junkWake(a); junkWake(b); }
        const float wa = a.asleep ? 0.f : 1.f, wb = b.asleep ? 0.f : 1.f, w = std::max(1.f, wa + wb), push = std::max(0.f, r - d - .6f) * .5f / w;
        a.x -= nx * push * wa; a.y -= ny * push * wa; b.x += nx * push * wb; b.y += ny * push * wb;
        if (v < 0) { const float k = -v * 1.15f / w; a.vx -= nx * k * wa; a.vy -= ny * k * wa; b.vx += nx * k * wb; b.vy += ny * k * wb; }
        a.vx *= 1 - 1.5f * dt; b.vx *= 1 - 1.5f * dt; a.spin *= 1 - 5 * dt; b.spin *= 1 - 5 * dt;
    }
    for (auto& a : JK.v) if (!a.asleep && !a.home) { a.still = hypotf(a.vx, a.vy) < 34 ? a.still + dt : 0; if (a.still > .5f) { a.asleep = true; a.vx = a.vy = a.spin = 0; } }
}
static void gooStep(float dt) {
    const float floor_ = (float)(SH - BAR);
    for (auto& g : JK.goo) {
        if (g.st == 0) {
            g.vy += JK_PULL * dt; g.x += g.vx * dt; g.y += g.vy * dt; g.stick -= dt;
            if (g.x < 4 || g.x > SW - 4) { g.x = clampv(g.x, 4.f, SW - 4.f); g.vx = 0; }
            if (g.stick < 0 && g.vy > -60) { g.st = 1; g.top = g.y; g.vy = 34 + g.r * 5; g.r *= 1.25f; if (g.r > 7) sfx(320, 80, .08f, .05f, WV_SINE); }
        } else if (g.st == 1) { g.vy *= 1 - .9f * dt; if (g.vy > 3) g.y += g.vy * dt; }
        if (g.st < 2 && g.y > floor_ - 3) { g.y = floor_ - 3; if (g.st == 0) g.top = g.y; g.st = 2; g.vx = g.vy = 0; }
    }
    for (size_t i = 0; i < JK.goo.size();) if (g_now - JK.goo[i].born > GOO_GONE) JK.goo.erase(JK.goo.begin() + i); else i++;
}
// everything that moves by itself. A fast mouse kicks what it hits
static void trashTick() {
    if (JK.v.empty() && JK.goo.empty()) { JK.mx = -1; return; }
    const float dt = std::min(g_dt, .1f), mx = (float)IN_.mx, my = (float)IN_.my;
    if (IN_.mx >= 0 && JK.mx >= 0 && dt > .001f) {
        const float vx = (mx - JK.mx) / dt, vy = (my - JK.my) / dt, l2 = std::max(1.f, (mx - JK.mx) * (mx - JK.mx) + (my - JK.my) * (my - JK.my));
        if (hypotf(vx, vy) > 450) for (auto& a : JK.v) {
            if (a.home) continue;
            const float u = sat(((a.x - JK.mx) * (mx - JK.mx) + (a.y - JK.my) * (my - JK.my)) / l2);
            if (hypotf(JK.mx + (mx - JK.mx) * u - a.x, JK.my + (my - JK.my) * u - a.y) > JK_RADIUS[a.kind]) continue;
            junkWake(a); a.vx = clampv(vx * .45f, -700.f, 700.f); a.vy = clampv(vy * .45f - 90, -700.f, 400.f); a.spin = a.vx / 18;
            for (auto& b : JK.v) if (b.asleep && hypotf(b.x - a.x, b.y - a.y) < 34) junkWake(b);   // what was lying on it
        }
    }
    JK.mx = mx; JK.my = my;
    const int n = std::max(1, (int)ceilf(dt * 120));
    for (int i = 0; i < n; i++) { junkStep(dt / n); gooStep(dt / n); }
}

// ------------------------------------------------------------------ on the screen
static void drawJunk(const Junk& a, float size = 1) {
    if (!JKART.ok) return;
    const JkPic& p = JKART.at(a.kind, a.turn); const int n = (int)(JK_SIZE * size), X = (int)floorf(a.x + .5f) - n / 2, Y = (int)floorf(a.y + .5f) - n / 2;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const int q = y * JK_SIZE / n * JK_SIZE + x * JK_SIZE / n; if (p.a[q]) dot1(X + x, Y + y, p.c[q]); }
}
// The slime: every drop adds a soft hill to one field, and where the field is high enough there is slime. So drops run together.
// Every color has a field of its own, so blue slime lies on what is left of the green instead of turning into it.
enum { GOO_GREEN, GOO_BLUE, GOO_RED, GOO_COLORS };
struct GooLook { u32 shade[6], shine; };                     // from the dark edge to the light side, and the wet spot
static const GooLook GOO_LOOK[GOO_COLORS] = {
    { { 0x1E4A0A, 0x34700E, 0x4E9A14, 0x6CC020, 0x92DC34, 0xC0F060 }, 0xF8FFE0 },
    { { 0x0A1C5C, 0x10348C, 0x1850C0, 0x2878E8, 0x50A4FF, 0x98D0FF }, 0xF0FAFF },
    { { 0x5A0810, 0x8C0C14, 0xBC141C, 0xE42828, 0xFF5848, 0xFF9C88 }, 0xFFF4EC },
};
static void drawGoo(int color) {
    static std::vector<float> f; if (f.size() != (size_t)SW * SH) f.assign((size_t)SW * SH, 0);
    int x0 = SW, y0 = SH, x1 = -1, y1 = -1; const int bottom = SH - BAR;
    for (auto& g : JK.goo) {
        if (g.color != color) continue;
        const float dry = 1 - sat((float)((g_now - g.born - GOO_DRY) / (GOO_GONE - GOO_DRY))), r = g.r * dry * 1.9f; if (r < 1) continue;
        const float top = g.st ? g.top : g.y, wide = g.st == 2 ? 1.9f : 1;
        const int a0 = std::max(1, (int)(g.x - r * wide) - 2), a1 = std::min(SW - 2, (int)(g.x + r * wide) + 3), b0 = std::max(1, (int)(top - r)), b1 = std::min(bottom - 1, (int)(g.y + r) + 1);
        const bool trail = g.st && g.y - top > 2;
        for (int y = b0; y <= b1; y++) {   // three round hills: the drop, its trail, and the spot where it hit the glass
            struct { float x, k, v; } h[3]; int n = 0;
            auto hill = [&](float cx, float cy, float rx, float ry) { const float v = (y - cy) / ry; if (v * v < 1) h[n++] = { cx, 1 / (rx * rx), 1 - v * v }; };
            hill(g.x, g.y, r * wide, g.st == 2 ? r * .8f : r);
            if (trail) { const float k = clampv((y - top) / (g.y - top), 0.f, 1.f), cy = top + (g.y - top) * k, w = r * (.34f + .34f * k * k); hill(g.x + 1.5f * sinf(cy * .11f + g.r), cy, w, w); hill(g.x, top, r * .72f, r * .72f); }
            float* o = &f[(size_t)y * SW];
            for (int x = a0; x <= a1; x++) { float best = 0; for (int i = 0; i < n; i++) { const float u = x - h[i].x; best = std::max(best, h[i].v - u * u * h[i].k); } o[x] += best * best; }
        }
        x0 = std::min(x0, a0); x1 = std::max(x1, a1); y0 = std::min(y0, b0); y1 = std::max(y1, b1);
    }
    const GooLook& look = GOO_LOOK[color];
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        const float* h = &f[(size_t)y * SW + x]; if (*h < .22f) continue;
        const float gx = h[1] - h[-1], gy = (y + 1 < bottom ? h[SW] : h[0]) - h[-SW], light = (gx * .5f + gy * .8f) * 2.2f;   // the lamp is up on the left, as for Binny
        const int k = clampv((int)floorf(3.f + light * 5 + ((x + y) & 1 ? .25f : -.25f)), 0, 5);
        dot1(x, y, *h < .29f ? look.shade[0] : light > .42f && *h > .4f && *h < .8f ? look.shine : look.shade[k]);
    }
    for (int y = y0; y <= y1; y++) std::fill(f.begin() + (size_t)y * SW + x0, f.begin() + (size_t)y * SW + x1 + 1, 0.f);
}
static void drawAllGoo() {                                   // the oldest color first, the newest on top
    int last[GOO_COLORS] = { -1, -1, -1 }; for (size_t i = 0; i < JK.goo.size(); i++) last[JK.goo[i].color] = (int)i;
    int order[GOO_COLORS] = { 0, 1, 2 }; std::sort(order, order + GOO_COLORS, [&](int a, int b) { return last[a] < last[b]; });
    for (int c : order) if (last[c] >= 0) drawGoo(c);
}
