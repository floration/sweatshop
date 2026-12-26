// hoover_title.h - the prerendered pictures of Hoover!: the vacuum cleaner, the title, the things that lie around, and the cockpit.
// The vacuum cleaner: x to its right, y ahead, z up. Its body is about two units long.
#pragma once
#include "hoover_draw.h"

enum { VM_RED, VM_BLUE, VM_CHROME, VM_RUBBER, VM_DOME, VM_LAMP, VM_HOSE, VM_BRISTLE, VM_FLOOR, VM_CORD, VM_CRUMB, VM_CARTON, VM_BOTTLE, VM_CHINA, VM_COPPER, VM_ROOF, VM_HILL, VM_PAPER, VM_COLLAR, VM_BATTERY, VM_WOOL, VM_PLUG };
struct HvCamera { V3 eye, right, up, fwd; float f, cx, cy; };

static HvCamera hvLook(V3 eye, V3 to, float roll, float f, float cx, float cy) {
    HvCamera C; C.eye = eye; C.fwd = norm(to - eye); const V3 r = norm(hvCross(C.fwd, { 0, 0, 1 })), u = hvCross(r, C.fwd);
    C.right = r * cosf(roll) + u * sinf(roll); C.up = u * cosf(roll) - r * sinf(roll); C.f = f; C.cx = cx; C.cy = cy; return C;
}
static bool hvPlace(const HvCamera& C, V3 p, float& x, float& y, float& z) { const V3 q = p - C.eye; z = dot(q, C.fwd); x = C.cx + C.f * dot(q, C.right) / z; y = C.cy - C.f * dot(q, C.up) / z; return z > .05f; }

// ------------------------------------------------------------------ the vacuum cleaner
static PHit hvVacuum(V3 p, int paint) {
    PHit o = { 9, VM_CHROME }; auto add = [&](float d, int m) { if (d < o.d) o = { d, m }; }; const V3 s = { fabsf(p.x), p.y, p.z };   // both sides are the same
    const float shell = pEl(p, { 0, 0, .46f }, { .80f, 1.20f, .50f });
    add(std::max(shell, .12f - p.z), paint); add(std::max(fabsf(shell - .012f) - .022f, fabsf(p.z - .44f) - .035f), VM_CHROME);                      // a strip of chrome around it
    add(std::max(pEl(p, { 0, 0, .30f }, { .74f, 1.12f, .34f }), p.z - .30f), VM_RUBBER);
    add(pEl(p, { 0, .34f, .78f }, { .47f, .54f, .34f }), VM_DOME); { const float a = pEl(p, { 0, .34f, .78f }, { .50f, .57f, .36f }); add(std::max(a, fabsf(p.z - .80f) - .025f), VM_CHROME); }
    // the bumper: a thick black tube all around it, on four arms
    { const float u = s.x / 1.06f, v = p.y / 1.44f, f = hypotf(u, v), g = hypotf(u / 1.06f, v / 1.44f), d = g > 1e-4f ? f * (f - 1) / g : -1.f; add(hypotf(d, p.z - .40f) - .115f, VM_RUBBER); }
    for (float y : { -.62f, .62f }) add(sdCaps(s, { .60f, y, .40f }, { .93f, y * 1.12f, .40f }, .055f), VM_CHROME);
    // two lamps
    add(pEl(s, { .42f, .90f, .58f }, { .145f, .13f, .135f }), VM_LAMP); add(std::max(pEl(s, { .42f, .86f, .58f }, { .185f, .13f, .175f }), p.y - .90f), VM_CHROME);
    // two hoses over the bumper, down to the nozzle
    { const V3 H[] = { { .17f, .95f, .66f }, { .19f, 1.34f, .74f }, { .21f, 1.62f, .60f }, { .23f, 1.84f, .22f } }; for (int i = 0; i < 3; i++) { const float d = sdCaps(s, H[i], H[i + 1], .085f), along = dot(s - H[i], norm(H[i + 1] - H[i])); add((d + .014f * sinf(along * 60)) * .8f, VM_HOSE); } add(sdCaps(s, { .165f, .84f, .645f }, { .17f, .98f, .665f }, .12f), VM_CHROME); }
    add(sdBox(p - V3{ 0, 1.92f, .17f }, { .64f, .13f, .055f }) - .045f, paint); add(sdBox(p - V3{ 0, 1.92f, .11f }, { .67f, .165f, .015f }) - .01f, VM_CHROME); add(sdBox(p - V3{ 0, 1.92f, .055f }, { .63f, .11f, .05f }), VM_BRISTLE);
    // the handle, the wheels, and two pipes for what is left of the air
    { const V3 H[] = { { 0, -.80f, .74f }, { 0, -.72f, 1.10f }, { 0, -.42f, 1.24f }, { 0, -.10f, 1.16f }, { 0, -.02f, .94f } }; for (int i = 0; i < 4; i++) add(sdCaps(p, H[i], H[i + 1], i == 1 || i == 2 ? .075f : .055f), i == 1 || i == 2 ? VM_RUBBER : VM_CHROME); }
    for (float y : { -.70f, .55f }) add(pEl(s, { .52f, y, .10f }, { .07f, .11f, .11f }), VM_RUBBER);
    { const float r = hypotf(s.x - .30f, p.z - .52f); add(std::max(fabsf(r - .125f) - .025f, fabsf(p.y + 1.14f) - .19f), VM_CHROME); add(std::max(r - .11f, fabsf(p.y + 1.10f) - .12f), VM_BRISTLE); }
    return o;
}
static float hvAround(V3 p) { return len(p - V3{ 0, .3f, .5f }) - 1.95f; }   // nothing of it is outside of this ball

// ------------------------------------------------------------------ what things are made of
struct HvSkin { C4 c; float gloss, spark, glow; };
static HvSkin hvSkin(int m, V3 p, V3 n) {                    // p: in the coordinates of the thing itself
    const float g = bNoise(p.x * 9, p.y * 9 + p.z * 7, 81);
    switch (m) {
    case VM_RED: return { mixc(hex(0xD01028), hex(0xF02840), g * .5f + .3f), 46, .75f, 0 };
    case VM_BLUE: return { mixc(hex(0x1428B8), hex(0x2C50F0), g * .5f + .3f), 46, .75f, 0 };
    case VM_CHROME: return { hex(0xC8D0DC), 40, 1, 0 };
    case VM_RUBBER: return { hex(0x18181E), 26, .55f, 0 };
    case VM_DOME: { const float d = bNoise(p.x * 7, p.y * 7, 82); C4 c = mixc(hex(0x186858), hex(0x58D8B0), sat((p.z - .74f) * 3)); if (p.z < .92f && d > .46f) c = mixc(hex(0x5C4A34), hex(0xA08860), g); return { c, 60, .9f, .1f }; }   // one can see what it has eaten
    case VM_LAMP: return { hex(0xFFD040), 30, .6f, .8f };
    case VM_HOSE: return { hex(0xA8AEB8), 24, .7f, 0 };
    case VM_BRISTLE: return { mixc(hex(0x100C0C), hex(0x40383C), fractf(p.x * 24)), 4, 0, 0 };
    case VM_CORD: return { hex(0x7038B0), 24, .5f, .1f };
    case VM_PLUG: return { hex(0x50208C), 24, .5f, .1f };
    case VM_CRUMB: return { mixc(hex(0xA06828), hex(0xF0C880), g), 8, .1f, .1f };
    case VM_PAPER: { C4 c = mixc(hex(0xB88C54), hex(0xE0B880), g); if (fabsf(p.x) < .30f && fabsf(p.z - .62f) < .17f && p.y < 0) c = fabsf(p.x) < .25f && fabsf(p.z - .62f) < .12f ? hex(0xF8F0E0) : hex(0xC82028); if (fabsf(p.x) < .20f && fabsf(p.z - .62f) < .025f && p.y < 0) c = hex(0xC82028); return { c, 6, .05f, .1f }; }
    case VM_COLLAR: return { hex(0xF0E8D8), 6, .05f, .1f };
    case VM_BATTERY: { C4 c = p.z > .92f ? hex(0xD87830) : hex(0x202028); const float u = p.x * 6, v = (p.z - .56f) * 6; if (p.y < 0 && p.z < .92f && ((v > 0 && fabsf(u - v * .5f + .3f) < .42f && v < 1.7f) || (v <= .25f && fabsf(u + -v * .5f - .3f) < .42f && v > -1.7f))) c = hex(0xFFF020); return { c, 40, .6f, .15f }; }
    case VM_WOOL: { const float s = fractf((p.x + p.z * .6f) * 5); return { mulc(hex(s < .34f ? 0xE03838 : s < .67f ? 0xF4F0E4 : 0x3058C8), .8f + .35f * g), 4, 0, .1f }; }
    }
    return { hex(0xFF00FF), 5, 0, 0 };
}
static C4 hvRoom(float z) { return mixc(mixc(hex(0x382840), hex(0x7060A8), sat(z * 2 + 1)), hex(0xFFFFFF), smooth(.35f, .62f, z) * (1 - smooth(.80f, .98f, z))); }   // what shiny things mirror: dark below, a bright window above
static C4 hvLit(const HvSkin& k, V3 d, V3 n, V3 sun, float shade) {
    const V3 r = d - n * (2 * dot(d, n)); const float dif = std::max(0.f, dot(n, sun)) * shade, light = .36f + .16f * n.z + .82f * dif, spec = powf(std::max(0.f, dot(r, sun)), k.gloss) * (.25f + .75f * shade), rim = powf(1 - sat(-dot(d, n)), 3);
    C4 c = mulc(k.c, mixf(light, 1.2f, k.glow)); if (k.spark > .95f) { const C4 e = hvRoom(r.z); c = { k.c.r * e.r * 1.1f, k.c.g * e.g * 1.1f, k.c.b * e.b * 1.1f, 1 }; } else if (k.spark > .4f) c = mixc(c, hvRoom(r.z), k.spark * (.10f + .5f * rim));
    return addc(c, spec * k.spark);
}
// a small picture of one thing, seen straight from a direction, on nothing. size: how many units are from edge to edge; low: the height at the lower edge
// skin: what the thing is made of. fine: how many times each dot is looked at, across and down
template <class M, class S> static HvSpr hvSprite(int n, const M& map, V3 from, V3 up, V3 mid, float size, S skin, int fine) {
    HvSpr s; s.n = n; s.c.assign((size_t)n * n, 0); const V3 d = norm(from) * -1, r = norm(hvCross(d, up)), u = hvCross(r, d), sun = norm(V3{ -.5f, -.55f, .75f });
    pRows(n, [&](int y) { for (int x = 0; x < n; x++) {
        C4 a = { 0, 0, 0, 0 }; int hits = 0;
        for (int k = 0; k < fine * fine; k++) {
            const float X = ((x + (k % fine + .5f) / fine) / n - .5f) * size, Y = (.5f - (y + (k / fine + .5f) / fine) / n) * size; V3 p = mid + r * X + u * Y - d * 5; float t = 0; bool hit = false; PHit h = { 0, 0 };
            for (int i = 0; i < 90 && t < 10; i++) { h = map(p + d * t); if (h.d < .003f) { hit = true; break; } t += h.d * .85f; }
            if (!hit) continue; hits++; const V3 q = p + d * t, m = pNormal(map, q, .006f); const C4 c = satc(hvLit(skin(h.m, q, m), d, m, sun, pShadow(map, q + m * .02f, sun, 3, 9))); a = { a.r + c.r, a.g + c.g, a.b + c.b, 0 };
        }
        if (hits * 2 >= fine * fine && hits) s.c[(size_t)y * n + x] = bDither(mulc(a, 1.f / hits), x, y) | 0xFF000000u;
    } });
    return s;
}
template <class M> static HvSpr hvSprite(int n, const M& map, V3 from, V3 up, V3 mid, float size) { return hvSprite(n, map, from, up, mid, size, hvSkin, 3); }
static V3 hvSpin(V3 p, float a) { const float c = cosf(a), s = sinf(a); return { p.x * c + p.y * s, p.y * c - p.x * s, p.z }; }
static void hvItems(std::vector<HvSpr>* o, std::atomic<int>& done) {
    const V3 from = { 0, -1, .22f }, up = { 0, 0, 1 }, mid = { 0, 0, .56f }; const int n = 72, TURN = 12;
    for (int i = 0; i < TURN; i++) {
        const float a = i * TAU / TURN;
        // A: a battery. B: a spring between two plates. C: a new bag
        o[HI_TURBO].push_back(hvSprite(n, [a](V3 q) { const V3 p = hvSpin(q, a); return pMin({ slab(hypotf(p.x, p.y) - .29f, p.z - .56f, .44f, .04f), VM_BATTERY }, { slab(hypotf(p.x, p.y) - .11f, p.z - 1.02f, .06f, .02f), VM_CHROME }); }, from, up, mid, 1.25f));
        o[HI_SPRING].push_back(hvSprite(n, [a](V3 q) { const V3 p = hvSpin(q, a); const float r = hypotf(p.x, p.y), P = .185f, w = atan2f(p.y, p.x) / TAU * P, z = p.z - .16f - w, k = clampv(roundf(z / P), 0.f, 4.f); return pMin({ (hypotf(r - .28f, z - k * P) - .052f) * .8f, VM_CHROME }, pMin({ slab(r - .36f, p.z - .06f, .05f, .02f), VM_RED }, { slab(r - .36f, p.z - 1.06f, .05f, .02f), VM_RED })); }, from, up, mid, 1.25f));
        o[HI_BAG].push_back(hvSprite(n, [a](V3 q) { const V3 p = hvSpin(q, a); const float fat = .10f * (1 - sat(fabsf(p.z - .45f) / .45f)); const float hole = hypotf(p.x, p.z - .93f) - .085f; return pMin({ (sdBox(p - V3{ 0, 0, .44f }, { .36f, .08f + fat, .38f }) - .05f) * .8f, VM_PAPER }, pMin({ std::max(sdBox(p - V3{ 0, -.02f, .93f }, { .30f, .035f, .15f }) - .01f, -hole), VM_COLLAR }, { sdBox(p - V3{ 0, .0f, .93f }, { .10f, .01f, .10f }), VM_BRISTLE })); }, from, up, mid, 1.25f));
        done += 3;
    }
    // a sock, as it was thrown there: the leg folded over, the heel, the toe
    o[HI_ALL].push_back(hvSprite(n, [](V3 p) { float d = sdCaps(p, { .46f, .05f, .16f }, { .02f, .05f, .20f }, .15f); d = pSmin(d, sdCaps(p, { .02f, .05f, .20f }, { -.12f, -.05f, .36f }, .15f), .12f); d = pSmin(d, sdCaps(p, { -.12f, -.05f, .36f }, { -.44f, -.12f, .15f }, .145f), .12f); d += .018f * sinf(p.x * 23 + p.z * 9); return PHit{ std::max(d, -p.z) * .8f, VM_WOOL }; }, { 0, -1, .5f }, up, { 0, 0, .52f }, 1.3f));
}

// ------------------------------------------------------------------ the title: at night, on the kitchen floor. The blue one is only on the box
struct HvTitle {
    static constexpr float S = 1.12f, S2 = 1.0f; V3 at = { .62f, .25f, .05f }, at2 = { -3.3f, 4.7f, .10f }; float yaw = PI_ + .42f, yaw2 = PI_ + .52f; std::vector<V3> cord; V3 plug, plugTo;
    static V3 to(V3 p, V3 o, float yaw, float s) { return hvSpin(p - o, yaw) * (1 / s); }
    V3 out(V3 q, V3 o, float yaw, float s) const { const float c = cosf(yaw), n = sinf(yaw); return o + V3{ q.x * c - q.y * n, q.x * n + q.y * c, q.z } * s; }
    HvTitle() {
        const V3 r = out({ 0, -1.16f, .32f }, at, yaw, S); const V3 P[] = { r, { r.x - .5f, r.y + .7f, .10f }, { -1.6f, 2.6f, .10f }, { -2.7f, 1.9f, .10f }, { -2.4f, .7f, .10f }, { -3.6f, .3f, .10f }, { -4.2f, 1.7f, .10f }, { -5.6f, 2.2f, .10f }, { 0, 0, 0 } };
        auto spline = [&](const std::vector<V3>& v) { for (size_t i = 0; i + 1 < v.size(); i++) for (int k = 0; k < 7; k++) { const V3 a = v[i ? i - 1 : 0], b = v[i], c = v[i + 1], d = v[std::min(v.size() - 1, i + 2)]; const float t = k / 7.f; cord.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * .5f); } cord.push_back(v.back()); };
        const V3 e = { 2.85f, -1.55f, .13f }; spline({ P[0], P[1], { .9f, 3.1f, .10f }, { 2.2f, 3.4f, .10f }, { 3.4f, 2.7f, .10f }, { 2.7f, 1.6f, .10f }, { 3.5f, .7f, .10f }, { 3.6f, -.3f, .10f }, { 3.2f, -1.05f, .11f }, e }); plug = e; plugTo = norm(V3{ -.45f, -.55f, 0 });
    }
    static float crumbs(V3 p) {                              // some of them on the floor
        float d = .35f; const float C = .62f; const int a = (int)floorf(p.x / C), b = (int)floorf(p.y / C); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const int u = a + i, v = b + j; if (hashf(u, v, 84) > .42f) continue; const float r = .03f + .06f * hashf(u, v, 85); const V3 q = { (u + .2f + .6f * hashf(u, v, 86)) * C, (v + .2f + .6f * hashf(u, v, 87)) * C, r * .6f }; if (wiped(q.x, q.y) > .1f) continue; d = std::min(d, len(p - q) - r); }
        return d;
    }
    static float wiped(float x, float y) {                   // how clean it is: a lane behind each of them
        static const V3 A = { .62f, .25f, 0 }, B = { -3.3f, 4.7f, 0 }; const V3 p = hvSpin(V3{ x, y, 0 } - A, PI_ + .42f), q = hvSpin(V3{ x, y, 0 } - B, PI_ + .52f);
        const float e = .10f * bNoise(x * 3, y * 3, 88), a = smooth(1.02f, .92f, fabsf(p.x + .02f * p.y * p.y * (p.y < 0)) + e) * (p.y < 1.9f), b = smooth(1.02f, .92f, fabsf(q.x) + e) * (q.y < 1.7f); return std::max(a, b);
    }
    PHit city(V3 p) const {                                  // left: what is in the cupboard. Right: what is in the sink
        PHit o = { 9, VM_CARTON }; auto add = [&](float d, int m) { if (d < o.d) o = { d, m }; };
        struct B { float x, y, w, h; int k; }; static const B L[] = { { -17.5f, 19, 1.5f, 5.2f, 0 }, { -14.6f, 20.5f, 1.1f, 6.6f, 1 }, { -12.4f, 18, 1.3f, 4.3f, 0 }, { -10.2f, 20, .75f, 6.2f, 2 }, { -8.3f, 18.5f, 1.2f, 5.0f, 1 }, { -6.0f, 20, .7f, 4.6f, 2 }, { -4.4f, 21, 1.1f, 3.3f, 0 }, { -20.5f, 21, 1.4f, 6.4f, 1 }, { -2.4f, 22, .8f, 2.5f, 1 } };
        for (const B& b : L) {
            const V3 q = p - V3{ b.x, b.y, 0 }; if (b.k < 2) { add(sdBox(q - V3{ 0, 0, b.h / 2 }, { b.w, .7f, b.h / 2 }), VM_CARTON); if (b.k) { const float z = q.z - b.h; add(std::max(std::max(fabsf(q.x) - b.w, fabsf(q.y) + z * .8f - .72f), -z) * .75f, VM_ROOF); add(sdBox(q - V3{ 0, 0, b.h + 1.0f }, { b.w, .07f, .25f }), VM_ROOF); } }
            else { const float r = hypotf(q.x, q.y); add(slab(r - b.w, q.z - b.h * .35f, b.h * .35f, .2f), VM_BOTTLE); add(slab(r - mixf(b.w, .25f, smooth(b.h * .66f, b.h * .82f, q.z)), q.z - b.h * .8f, b.h * .2f, .05f) * .7f, VM_BOTTLE); add(slab(r - .33f, q.z - b.h - .1f, .2f, .05f), VM_ROOF); }
        }
        add(pEl(p, { 12.5f, 23, -1.2f }, { 12, 8, 3.8f }) * .9f, VM_HILL);
        struct T { float x, y, r, z0, z1; int m, top; }; static const T W[] = { { 8.6f, 19.2f, .80f, 1.8f, 4.4f, VM_CHINA, 1 }, { 10.4f, 19.4f, 1.15f, 2.0f, 3.9f, VM_COPPER, 2 }, { 12.3f, 19.6f, .85f, 2.0f, 6.4f, VM_CHINA, 1 }, { 14.0f, 19.2f, .95f, 2.0f, 4.8f, VM_CHINA, 3 }, { 15.9f, 19.6f, 1.1f, 1.9f, 5.6f, VM_COPPER, 1 }, { 17.8f, 19.2f, .8f, 1.6f, 4.2f, VM_CHINA, 1 } };
        for (const T& t : W) {
            const V3 q = p - V3{ t.x, t.y, 0 }; const float r = hypotf(q.x, q.y), lip = t.m == VM_CHINA ? .10f * smooth(.25f, .42f, fabsf(fractf(q.z * 1.25f) - .5f)) : 0; add(slab(r - t.r - lip, q.z - (t.z0 + t.z1) / 2 + .5f, (t.z1 - t.z0) / 2 + .5f, .04f) * .7f, t.m);   // cups on cups, and pots
            const float z = q.z - t.z1; if (t.top == 1) { add(std::max(r - (t.r + .25f) * (1 - z / 1.7f), std::max(-z, z - 1.55f)) * .75f, VM_ROOF); add(sdCaps(q, { 0, 0, t.z1 + 1.4f }, { 0, 0, t.z1 + 2.0f }, .06f), VM_CHROME); } else if (t.top == 2) { add(pEl(q, { 0, 0, t.z1 }, { t.r + .08f, t.r + .08f, .45f }), VM_COPPER); add(len(q - V3{ 0, 0, t.z1 + .58f }) - .2f, VM_ROOF); add(sdCaps(q, { -t.r - .1f, -.2f, t.z1 - .5f }, { -t.r - 1.3f, -.4f, t.z1 - .35f }, .12f), VM_ROOF); } else { const float a = fractf(atan2f(q.y, q.x) / TAU * 8); add(std::max(slab(r - t.r - .1f, z - .2f, .25f, .02f), (a < .5f ? .12f : 0) - r * 0), VM_CHINA); }
        }
        return o;
    }
    PHit map(V3 p) const {
        PHit o = { p.z, VM_FLOOR }; auto add = [&](PHit h) { if (h.d < o.d) o = h; };
        for (int i = 0; i < 2; i++) { const float s = i ? S2 : S; const V3 q = to(p, i ? at2 : at, i ? yaw2 : yaw, s); const float b = hvAround(q) * s; if (b > .4f) add({ b, VM_RED }); else { PHit h = hvVacuum(q, i ? VM_BLUE : VM_RED); h.d *= s; add(h); } }
        if (p.y > 9) add(city(p)); else add({ 10.5f - p.y, VM_HILL });
        if (p.z < .34f && p.y < 9) add({ crumbs(p), VM_CRUMB }); else if (p.y < 9) add({ p.z - .18f, VM_CRUMB });
        if (p.z < 1.0f && p.y < 5) { float d = 9; for (size_t i = 0; i + 1 < cord.size(); i++) d = std::min(d, sdCaps(p, cord[i], cord[i + 1], .085f)); add({ d, VM_CORD }); }
        { const float b = len(p - plug) - .75f; if (b > .3f) add({ b, VM_PLUG }); else { const V3 q = p - plug, side = { -plugTo.y, plugTo.x, 0 }; const V3 l = { dot(q, side), dot(q, plugTo), q.z }; add({ sdBox(l - V3{ 0, .20f, 0 }, { .13f, .18f, .08f }) - .04f, VM_PLUG }); add({ sdCaps(V3{ fabsf(l.x), l.y, l.z }, { .075f, .40f, 0 }, { .075f, .64f, 0 }, .028f), VM_CHROME }); } }
        return o;
    }
    static C4 sky(float u, float v) {                        // u, v: 0 to 1 across the picture
        const float n = pfbm(u * 5 + v * 2 + 40, v * 7 - u * 2 + 40, 4096, 4096, 91, 5), m = pfbm(u * 9 + 20, v * 9 + 60, 4096, 4096, 92, 4); C4 c = mixc(hex(0x140830), hex(0x6828A0), smooth(.30f, .75f, n)); c = mixc(c, hex(0xC058B0), .6f * smooth(.52f, .85f, m) * smooth(.0f, .5f, v)); c = mixc(c, hex(0xF08848), .55f * smooth(.22f, .48f, v) * smooth(.45f, 1.f, u));
        auto beam = [&](float a, float b, float k, float w, u32 h) { const float d = fabsf(v - a - b * u - k * (u - .5f) * (u - .5f)) / (w * (.25f + 1.4f * u)), g = expf(-d * d) + .35f * expf(-d * .8f); const C4 q = hex(h); c = { c.r + q.r * g * .8f, c.g + q.g * g * .8f, c.b + q.b * g * .8f, 1 }; };
        beam(.44f, -.34f, .35f, .010f, 0x40FFB0); beam(.40f, -.17f, .25f, .007f, 0xFF60D0); beam(.47f, -.52f, .55f, .012f, 0x60FFE8); beam(.33f, .10f, -.35f, .008f, 0xC080FF); beam(.52f, -.36f, -.10f, .006f, 0x80FF80); return c;
    }
    C4 skin(PHit h, V3 p, V3 d, V3 n, V3 sun, float shade, float far_) const {
        HvSkin k; V3 q = p; if (h.m <= VM_BRISTLE) { const V3 a = to(p, at, yaw, S), b = to(p, at2, yaw2, S2); q = hvAround(a) < hvAround(b) ? a : b; }
        const int id = (int)floorf(p.x * .37f + 90); switch (h.m) {
        case VM_FLOOR: {
            const float T = 1.15f, a = fractf(p.x / T), b = fractf(p.y / T), e = hvEdge(a, b), g = bNoise(p.x * 7, p.y * 7, 93); const bool odd = ((int)floorf(p.x / T) + (int)floorf(p.y / T)) & 1; C4 c = odd ? hex(0x5098E0) : hex(0xF4F0F8); if (e < .022f + far_ * .0006f) c = hex(0x505068);
            const float w = wiped(p.x, p.y), f = pfbm(p.x * 1.3f + 200, p.y * 1.3f + 200, 4096, 4096, 94, 5); C4 dirt = mixc(hex(0x382850), hex(0x9C7860), .4f * f + .6f * g); if (g > .74f) dirt = hex(0x201420); dirt = mixc(dirt, c, .24f); c = mixc(dirt, c, w); k = { mulc(c, 1 - .35f * smooth(12, 30, far_)), 30, .32f * w, 0 }; break; }
        case VM_CARTON: { static const u32 C[] = { 0xD03880, 0x7038C8, 0x3850D8, 0xE06830, 0xB02890 }; const float u = p.x * 1.55f, v = p.z * 1.7f, x = fractf(u), z = fractf(v); C4 c = mulc(hex(C[id % 5]), .55f); const bool win = x > .25f && x < .72f && z > .3f && z < .75f && hashf((int)floorf(u), (int)floorf(v), 95) > .42f; k = { win ? hex(hashf((int)floorf(u), (int)floorf(v), 96) > .5f ? 0xFFE070 : 0xFF80D8) : c, 10, .1f, win ? .95f : .15f }; break; }
        case VM_BOTTLE: { const bool label = p.z > 1.4f && p.z < 2.7f; k = { label ? (fabsf(fractf(p.z * 3) - .5f) < .14f ? hex(0xC02850) : hex(0xF8E8C0)) : hex(id & 1 ? 0x189868 : 0x9848E0), 50, .8f, .2f }; break; }
        case VM_CHINA: { const float z = fractf(p.z * 1.25f), a = fractf(p.x * 1.7f); const bool win = z > .38f && z < .66f && fabsf(a - .5f) < .13f; k = { win ? hex(0xFFD860) : z > .86f || z < .06f ? hex(0x3048C0) : hex(0xE8D8D0), 40, .3f, win ? 1.f : .06f }; break; }
        case VM_COPPER: k = { hex(0xC86830), 24, .6f, .08f }; break; case VM_ROOF: k = { mixc(hex(0x903060), hex(0xD86038), hashf(id, 2, 97)), 20, .3f, .08f }; break;
        case VM_HILL: { const float g = pfbm(p.x * 1.4f + 100, p.z * 2.5f + p.y + 100, 4096, 4096, 98, 5); k = { mixc(hex(0x402018), hex(0xC87838), smooth(.25f, .75f, g)), 6, .05f, 0 }; break; }
        default: k = hvSkin(h.m, q, n);
        }
        return hvLit(k, d, n, sun, shade);
    }
    bool hit(V3 o, V3 d, float t, float end, int steps, PHit& h, float& at_) const { for (int i = 0; i < steps && t < end; i++) { h = map(o + d * t); if (h.d < .0012f * t + .002f) { at_ = t; return true; } t += h.d * .85f; } return false; }
    void make(BShot& o, int w, int h, std::atomic<int>& done) const {
        o.w = w; o.h = h; o.c.assign((size_t)w * h, 0); const float pitch = .125f; const HvCamera C = hvLook({ .15f, -6.1f, 2.25f }, { .15f, 0, 2.25f - 6.1f * tanf(pitch) }, -.13f, h * 1.02f, w * .5f, h * .5f); const V3 sun = norm(V3{ -.55f, -.45f, .75f }); auto me = [this](V3 p) { return map(p); };
        struct Fire { float x0, y0, x1, y1, z, r; } F[4]; for (int i = 0; i < 4; i++) { const bool b = i > 1; const float s = b ? S2 : S, e = i & 1 ? .30f : -.30f; float z; const V3 a = out({ e, -1.32f, .52f }, b ? at2 : at, b ? yaw2 : yaw, s), c = out({ e * 2.2f, -5.6f, 2.5f }, b ? at2 : at, b ? yaw2 : yaw, s); hvPlace(C, c, F[i].x1, F[i].y1, z); hvPlace(C, a, F[i].x0, F[i].y0, z); F[i].z = len(a - C.eye); F[i].r = .26f * s * C.f / z; }
        pRows(h, [&](int y) {
            for (int x = 0; x < w; x++) {
                C4 s = { 0, 0, 0, 1 };
                for (int k = 0; k < 4; k++) {
                    const float X = x + .25f + .5f * (k & 1), Y = y + .25f + .5f * (k >> 1); const V3 d = norm(C.fwd + C.right * ((X - C.cx) / C.f) + C.up * ((C.cy - Y) / C.f)); C4 c = sky(X / w, Y / h); PHit g; float t = 60;
                    if (hit(C.eye, d, .5f, 44, 170, g, t)) {
                        const V3 p = C.eye + d * t, n = g.m == VM_FLOOR ? V3{ 0, 0, 1 } : pNormal(me, p, .002f + t * .0006f); c = skin(g, p, d, n, sun, t < 13 ? pShadow(me, p + n * .03f, sun, 6, 7) : 1, t);
                        if (g.m == VM_FLOOR && t < 20) { const float m = wiped(p.x, p.y) * .34f; if (m > .02f) { const V3 e = { d.x, d.y, -d.z }; PHit q; float u; C4 r = hex(0x502878); if (hit(p, e, .06f, 16, 60, q, u)) { const V3 a = p + e * u; r = skin(q, a, e, pNormal(me, a, .004f), sun, 1, t + u); } c = mixc(c, satc(r), m); } }
                        c = mixc(c, hex(0x583078), .55f * smooth(14, 40, t));
                    }
                    for (const Fire& f : F) if (t > f.z - .15f) {   // flames, behind whatever is in front of them
                        const float dx = f.x1 - f.x0, dy = f.y1 - f.y0, l = sqrtf(dx * dx + dy * dy), q = ((X - f.x0) * dx + (Y - f.y0) * dy) / (l * l), v = ((X - f.x0) * -dy + (Y - f.y0) * dx) / l; if (q < -.12f || q > 1.15f) continue;
                        const float wave_ = (bNoise(q * 6 + f.z, v / f.r * 1.2f, 99) - .5f) * 1.3f * q, r = f.r * (.7f + 1.5f * q) , e = fabsf(v / r + wave_), a = sat(1.25f - e) * smooth(1.15f, .25f, q + .5f * bNoise(q * 9, v / f.r * 2.5f, 100)) * smooth(-.12f, .02f, q); const C4 hot = a > .75f ? mixc(hex(0xFFD040), hex(0xFFFFF0), (a - .75f) * 4) : mixc(hex(0xE02808), hex(0xFFD040), a / .75f); c = mixc(satc(c), hot, sat(a * 1.5f));
                    }
                    c = satc(c); s = { s.r + c.r / 4, s.g + c.g / 4, s.b + c.b / 4, 1 };
                }
                o.c[(size_t)y * w + x] = toU(s);
            }
            ++done;
        });
    }
};
// The name, tilted, with a long black side and light behind it. m: the letters, white on black, made with the font of the system
struct HvWord { int w = 0, h = 0; std::vector<u8> b; float at(float x, float y) const { const int i = (int)floorf(x), j = (int)floorf(y); return i < 0 || j < 0 || i >= w || j >= h ? 0.f : b[(size_t)j * w + i]; } };
static HvWord hvWord(int size) {
    Face& F = face(TF_IMPACT, size); const char* s = "HOOVER!"; HvWord o; o.w = textW(F, s) + 40 + size / 2; o.h = F.h + size / 3 + 8; o.b.assign((size_t)o.w * o.h, 0); int x = 10;
    for (int i = 0; s[i]; i++) { const Gly& g = F.g[(int)s[i]]; const int dy = 4 + size / 6 + (int)(size * .055f * sinf(i * 2.1f + .6f)); for (int j = 0; j < g.h; j++) for (int k = 0; k < g.w; k++) if (g.b[(size_t)j * g.w + k]) { const int X = x + g.ox + k + 2, Y = dy + j; if (X >= 0 && Y >= 0 && X < o.w && Y < o.h) o.b[(size_t)Y * o.w + X] = 1; } x += g.adv + size / 14; }
    return o;
}
static void hvLogo(BShot& s, const HvWord& m, float wide, float x0, float y0, float tilt) {   // wide: how many dots it takes on the picture; x0, y0: its upper left corner
    const float k = m.w / wide, c = cosf(tilt), n = sinf(tilt); const int D = std::max(4, (int)(wide * .034f)); auto look = [&](float x, float y) { const float X = x - x0, Y = y - y0; return m.at((X * c - Y * n) * k, (X * n + Y * c) * k); };
    std::vector<float> near_((size_t)s.w * s.h, 0); const int R = std::max(3, D);
    pRows(s.h, [&](int y) { for (int x = 0; x < s.w; x++) { float g = 0; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) g += look(x + i * R * .55f, y + j * R * .55f); near_[(size_t)y * s.w + x] = g / 25; } });
    for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) {
        u32& o = s.c[(size_t)y * s.w + x]; const float g = near_[(size_t)y * s.w + x]; float a = 0; for (int i = 0; i < 4; i++) a += look(x + .25f + .5f * (i & 1), y + .25f + .5f * (i >> 1)); a /= 4;
        if (a <= 0 && g > 0) o = mixu(o, 0xFF8020, sat(g * 1.5f)); float e = 0; for (int i = 1; i <= D && e < 1; i++) e = std::max(e, look(x + .5f - i * .45f, y + .5f - i * .9f)); if (e > 0) o = mixu(0x080408, 0x382030, sat(g * .8f)); if (a > 0) { const float v = ((x - x0) * n + (y - y0) * c) * k / m.h, l = look(x - 1.2f, y - 1.6f), r = look(x + 1.2f, y + 1.6f); u32 w = mixu(0xFFFFFF, 0xC8B8E0, smooth(.30f, .85f, v)); if (l <= 0) w = 0xFFFFFF; else if (r <= 0) w = 0x9080B0; o = mixu(o, w, a); }
    }
}

// ------------------------------------------------------------------ the cockpit, in the units of 640 x 480: a kitchen counter, brass, and a red bumper
static const Box HP_TILES = { 53, 10, 120, 35 }, HP_MIRROR = { 199, 10, 226, 62 }, HP_LED = { 452, 10, 164, 35 }, HP_MAP = { 249, 361, 142, 104 }, HP_TOP = { 446, 392, 74, 66 };
static const int HP_SLOT[3] = { 42, 101, 160 };
static float hvArcT(float x) { const float u = (x - 320) / 320; return 98 - 55 * u * u; } static float hvArcB(float x) { const float u = (x - 320) / 320; return 336 + 50 * u * u; }
static const int HV_Y0 = 38, HV_Y1 = 392;                    // the part of the screen where the kitchen can be seen
struct HvArt {
    int w, h, vh, v0; float k; BShot title, over; std::vector<HvSpr> items[HI_ALL + 1]; HvKitchen room; HvWord word; HvSpr top; std::atomic<int> done{ 0 }; int all; std::atomic<bool> ok{ false }; double ms = 0;   // over: the cockpit, 0x01000000 is a hole
    HvArt(int W, int H) : w(W), h(H), k(H / 480.f) { v0 = (int)(HV_Y0 * k); vh = (int)ceilf(HV_Y1 * k) - v0; word = hvWord(H / 4); all = H * 2 + room.all + 50; }
    static float rbox(float x, float y, float x0, float y0, float x1, float y1, float r) { const float a = fabsf(x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, b = fabsf(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r; return hypotf(std::max(a, 0.f), std::max(b, 0.f)) + std::min(0.f, std::max(a, b)) - r; }
    static C4 granite(float x, float y) { const float a = pfbm(x * .035f + 9, y * .035f + 9, 4096, 4096, 101, 5), b = bNoise(x * .55f, y * .55f, 102), v = fabsf(pfbm(x * .018f + 50, y * .03f + 50, 4096, 4096, 103, 5) - .5f); C4 c = mixc(hex(0x141A28), hex(0x485468), smooth(.25f, .8f, a)); if (b > .72f) c = mixc(c, hex(0x98A0B0), .55f); if (b < .22f) c = mulc(c, .5f); if (v < .016f) c = mixc(c, hex(0xC8D0D8), .65f); return c; }
    static C4 brass(float x, float y, float t, V2 n) {       // t: 0 to 1 across the frame, n: which way its outside looks
        const float s = (t - .5f) * 2, l = -.45f * n.x * -s - .8f * n.y * -s + .35f * sqrtf(std::max(0.f, 1 - s * s)); return addc(mixc(hex(0x4A3008), hex(0xFFE070), sat(.45f + .62f * l + .10f * (bNoise(x * .5f, y * .5f, 104) - .5f))), .5f * powf(sat(l), 8));
    }
    static C4 copper(float x, float y) { const float a = pfbm(x * .09f + 30, y * .09f + 30, 4096, 4096, 105, 4), b = bNoise(x * .9f, y * .9f, 106); C4 c = mixc(hex(0x5C2C14), hex(0xB8683C), .6f * a + .4f * b); return b > .78f ? mixc(c, hex(0xE0A070), .5f) : c; }
    static float panelL(float x, float y) { return std::max(rbox(x, y, 6, 330, 224, 473, 16), (hvArcB(x) + 21 - y) * .93f); }
    static bool cockpit(float x, float y, C4& c) {           // false: a hole
        const float t = hvArcT(x), b = hvArcB(x), slope = .34f * (x - 320) / 320; const float dt = (y - t) / sqrtf(1 + slope * slope), db = (y - b) / sqrtf(1 + slope * slope);
        auto tube = [&](float d) {                           // a red rubber tube, with a clip of chrome in the middle
            const float s = d / 5.6f; if (fabsf(x - 320) < 17) { const float e = d / 7.4f; if (fabsf(e) > 1) return false; const float l = sqrtf(1 - e * e) * .55f - e * .6f; c = mixc(hex(0x30343C), hex(0xFFFFFF), sat(.15f + l)); if (fabsf(x - 320) > 15.4f) c = mulc(c, .45f); return true; }
            if (fabsf(s) > 1) return false; const float l = sqrtf(1 - s * s) * .7f - s * .55f; c = addc(mixc(hex(0x4C0408), hex(0xF02028), sat(.1f + l)), .65f * smooth(.80f, .92f, l)); return true;
        };
        if (fabsf(dt) < 8 && tube(dt)) return true; if (fabsf(db) < 8 && tube(db)) return true; if (y > t && y < b) return false;
        c = mulc(granite(x, y), .62f + .38f * smooth(4, 20, fabsf(y < 240 ? dt : db)));   // the tube throws a shadow on the counter
        auto framed = [&](Box q, float w) { const float d = rbox(x, y, (float)q.x, (float)q.y, (float)(q.x + q.w), (float)(q.y + q.h), 1); if (d > w + 3) return false; if (d > w) { c = mulc(c, .4f); return true; } if (d <= 0) { c = { 0, 0, 0, 1 }; return true; } const float ax = std::max(q.x - x, x - q.x - q.w), ay = std::max(q.y - y, y - q.y - q.h); const V2 n = ax > ay ? V2{ x < q.x + q.w / 2 ? -1.f : 1.f, 0 } : V2{ 0, y < q.y + q.h / 2 ? -1.f : 1.f }; c = brass(x, y, d / w, n); return true; };
        if (y < 240) { if (framed(HP_TILES, 7) || framed(HP_MIRROR, 8) || framed(HP_LED, 7)) return true; return true; }
        { const float d = rbox(x, y, 249, 361, 391, 465, 7); if (d < 15) { if (d > 12) { c = mulc(c, .4f); return true; } if (d <= 0) { c = { 0, 0, 0, 1 }; return true; } const float e = .6f, gx = rbox(x + e, y, 249, 361, 391, 465, 7) - d, gy = rbox(x, y + e, 249, 361, 391, 465, 7) - d; c = brass(x, y, d / 12, { gx / e, gy / e }); return true; } }
        const float X = x < 320 ? x : 640 - x, d = panelL(X, y); if (d > 3) return true; if (d > 0) { c = mulc(c, .4f); return true; }
        if (d > -8) { const float e = .6f, gx = (panelL(X + e, y) - d) * (x < 320 ? 1 : -1), gy = panelL(X, y + e) - d; c = brass(x, y, (d + 8) / 8, { gx / e, gy / e }); return true; }
        c = mulc(copper(x, y), d > -11 ? .55f : 1.f);
        auto well = [&](Box q) { const float e = rbox(x, y, (float)q.x, (float)q.y, (float)(q.x + q.w), (float)(q.y + q.h), 0); if (e > 2) return false; if (e > 0) { const bool dark = (x < q.x || y < q.y); c = hex(dark ? 0x2C1408 : 0xF0B080); return true; } c = { 0, 0, 0, 1 }; return true; };
        auto button = [&](Box q) { const float e = rbox(x, y, (float)q.x, (float)q.y, (float)(q.x + q.w), (float)(q.y + q.h), 0); if (e > 0) return false; const bool hi = x < q.x + 2 || y < q.y + 2; c = hex(e > -2 ? (hi ? 0xD0D4DC : 0x303440) : 0x747C88); return true; };
        for (int s : HP_SLOT) { if (s < 0) break; const float o = s == HP_SLOT[0] ? 12.f : 0.f; if (well({ s, 402 + (int)o / 2, 34, 36 }) || well({ s + 38, 402 + (int)o / 2, 9, 36 }) || button({ s, 446, 20, 17 }) || well({ s + 24, 446, 23, 17 })) return true; }
        if (well({ 428, 394, 8, 66 }) || well({ 544, 409, 56, 13 }) || well({ 544, 438, 56, 13 })) return true;
        { const float e = rbox(x, y, (float)HP_TOP.x, (float)HP_TOP.y, (float)(HP_TOP.x + HP_TOP.w), (float)(HP_TOP.y + HP_TOP.h), 2); if (e <= 0) {   // a steel plate with four screws
            c = mulc(mixc(hex(0x6C747C), hex(0xB4BCC4), .35f + .65f * pnoise(x * .15f + 9, y * 1.4f + 9, 4096, 4096, 107)), e > -2 ? (x < HP_TOP.x + 2 || y < HP_TOP.y + 2 ? 1.4f : .5f) : 1); for (int i = 0; i < 4; i++) { const float u = x - (i & 1 ? HP_TOP.x + HP_TOP.w - 7 : HP_TOP.x + 7), v = y - (i > 1 ? HP_TOP.y + HP_TOP.h - 7 : HP_TOP.y + 7), r = hypotf(u, v); if (r < 3.6f) c = fabsf(u + v) < 1 ? hex(0x303438) : mixc(hex(0xF0F4F8), hex(0x50585F), sat((u + v) / 7 + .5f)); } return true; } }
        // a dust bag, and an arrow of air: what the two bars mean
        { const float u = x - 531, v = y - 415; if (fabsf(u) < 7.5f && fabsf(v) < 8.5f) { const bool in = fabsf(u) < 6 && fabsf(v) < 7; if (in) c = v < -4 ? (fabsf(u) < 2 ? hex(0x100808) : hex(0xF8F0E0)) : hex(0xD8AC70); else c = hex(0x201008); return true; } }
        { const float u = x - 531, v = y - 444; if (fabsf(u) < 7.5f && fabsf(v) < 7.5f) { const float a = fabsf(u), r = fabsf(fractf((v + a * .7f) / 5 + 20) - .5f); c = r < .22f && a < 6 && fabsf(v) < 6.5f ? hex(0x90F0FF) : hex(0x101820); return true; } }
        return true;
    }
    void make() {
        const double t0 = nowMs(); room.make(); done = room.all; hvItems(items, done); top = hvSprite((int)(60 * k), [](V3 p) { return hvVacuum(p, VM_RED); }, { 0, 0, 1 }, { 0, 1, 0 }, { 0, .28f, .5f }, 3.75f); done = room.all + 50;
        over.w = w; over.h = h; over.c.assign((size_t)w * h, 0);
        pRows(h, [&](int y) { for (int x = 0; x < w; x++) { C4 s = { 0, 0, 0, 1 }; int n = 0; for (int i = 0; i < 4; i++) { C4 c; if (!cockpit((x + .25f + .5f * (i & 1)) / k, (y + .25f + .5f * (i >> 1)) / k, c)) continue; c = satc(c); s = { s.r + c.r, s.g + c.g, s.b + c.b, 1 }; n++; } over.c[(size_t)y * w + x] = n < 2 ? 0x01000000u : bDither(mulc(s, 1.f / n), x, y); } ++done; });
        HvTitle().make(title, w, h, done); hvLogo(title, word, w * .60f, w * .035f, h * .185f, .21f); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u32& c = title.c[(size_t)y * w + x]; c = bDither(hex(c), x, y); }
        ms = nowMs() - t0; ok = true;
    }
};
// The last one made is kept, so closing and opening the game costs nothing
static std::shared_ptr<HvArt> hvArt(int w, int h) {
    static std::shared_ptr<HvArt> last; if (last && last->w == w && last->h == h) return last; auto a = last = std::make_shared<HvArt>(w, h);
    std::thread([a] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); a->make(); }).detach(); return a;
}
