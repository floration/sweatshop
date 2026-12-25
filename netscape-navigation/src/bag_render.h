// bag_render.h - the small ray marcher that prerenders the table of Face Baguette, the way pinball tables were made in 1995:
// one large picture with the distance of every dot, plus a small patch for everything that can move or light up.
// Coordinates: x to the right, y down the table towards the player, z up from the table. One unit is the width of the ball.
#pragma once

enum { BM_FELT, BM_SKIN, BM_NOSE, BM_NOSELIT, BM_HAIR, BM_EYE, BM_SKIRT, BM_SKIRTLIT, BM_RAIL, BM_SHIRT, BM_CHEESE, BM_CHEESEHOT, BM_BRIE, BM_BLUE, BM_TABAC, BM_BREAD, BM_CORK,
    BM_FILTER, BM_PAPER, BM_ASH, BM_EMBER, BM_LIP, BM_TOOTH, BM_TONGUE, BM_DARK, BM_GOLD, BM_STEEL, BM_GLASS, BM_EAR, BM_EARIN };
enum { BP_CAPS, BP_ELL, BP_LID, BP_BOX, BP_WALL, BP_CYL, BP_TRI, BP_OWN };   // OWN: a shape that the scene knows itself

struct BPrim {
    int type; V3 a, b; float r, r2; int mat;
    int grp = -1; u32 when = ~0u;                            // which moving part it belongs to, and in which of its states it is there
    int melt = 0;                                            // parts with the same number above 0 flow into each other
    V2 c = { 0, 0 };                                         // the third corner of a triangle
};
struct BCam {
    V3 eye, right, up, fwd; float f, cx, cy;
    bool at(V3 p, float& x, float& y, float& z) const { const V3 q = p - eye; z = dot(q, fwd); x = cx + f * dot(q, right) / z; y = cy - f * dot(q, up) / z; return z > 0; }
    V3 ray(float x, float y) const { return norm(fwd + right * ((x - cx) / f) + up * ((cy - y) / f)); }
};
struct BPaint { C4 off, on; int light; };                    // what is painted on the table at a place, and which lamp is below it
struct BEyeDot { int at, eye; V3 dir; float shade; };        // a dot that shows the white of an eye: the pupil is drawn later, where he is looking
struct BDot { int at; u32 c; float z; };
struct BPatch { int grp, state; std::vector<BDot> dots; std::vector<BEyeDot> eyes; };

static const int BGROUPS = 20;
static const V3 BLIGHT = { -.44f, -.42f, .794f };            // where the light comes from: above, from the left

static float bSeg(float x, float y, float ax, float ay, float bx, float by) {
    const float dx = bx - ax, dy = by - ay, t = sat(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy));
    return hypotf(x - ax - dx * t, y - ay - dy * t);
}
static float bTri(float x, float y, V2 a, V2 b, V2 c) {      // below 0 is inside
    const float d = std::min(bSeg(x, y, a.x, a.y, b.x, b.y), std::min(bSeg(x, y, b.x, b.y, c.x, c.y), bSeg(x, y, c.x, c.y, a.x, a.y)));
    auto side = [&](V2 p, V2 q) { return (q.x - p.x) * (y - p.y) - (q.y - p.y) * (x - p.x); };
    const float u = side(a, b), v = side(b, c), w = side(c, a);
    return (u >= 0 && v >= 0 && w >= 0) || (u <= 0 && v <= 0 && w <= 0) ? -d : d;
}
static float bDist(const BPrim& q, V3 p) {
    switch (q.type) {
    case BP_CAPS: { const V3 e = p - q.a, d = q.b - q.a; const float t = sat(dot(e, d) / dot(d, d)); return len(e - d * t) - mixf(q.r, q.r2, t); }
    case BP_ELL: { V3 e = p - q.a; const float c = cosf(q.r), s = sinf(q.r); return pEl({ e.x * c + e.y * s, e.y * c - e.x * s, e.z }, { 0, 0, 0 }, q.b); }
    case BP_LID: { const float cut = (p.y - q.a.y) + .45f * (p.z - q.a.z) - q.r; return std::max(pEl(p, q.a, q.b), q.r2 * cut); }
    case BP_BOX: { V3 e = p - q.a; const float c = cosf(q.r2), s = sinf(q.r2); return sdBox({ e.x * c + e.y * s, e.y * c - e.x * s, e.z }, q.b - V3{ q.r, q.r, q.r }) - q.r; }
    case BP_WALL: return slab(bSeg(p.x, p.y, q.a.x, q.a.y, q.b.x, q.b.y) - q.r, p.z - (q.a.z + q.b.z) / 2, (q.b.z - q.a.z) / 2, q.r2);
    case BP_CYL: return slab(hypotf(p.x - q.a.x, p.y - q.a.y) - q.r, p.z - (q.a.z + q.b.z) / 2, (q.b.z - q.a.z) / 2, q.r2);
    default: return slab(bTri(p.x, p.y, { q.a.x, q.a.y }, { q.b.x, q.b.y }, q.c), p.z - q.r / 2, q.r / 2, q.r2);
    }
}

struct BScene {
    std::vector<BPrim> v;
    float (*own)(V3) = nullptr;                              // the shape of BP_OWN; a and b of the part are two corners around it
    float (*ground)(V3) = nullptr;                          // the distance to the table itself
    BPaint (*paint)(float, float) = nullptr;                 // and what is painted on it
    u32 (*back)(float, float) = nullptr;                     // what is behind everything, 0 to 1 across the picture
    // Only what is near is looked at: a grid of cells that know which parts can be closer than REACH
    static constexpr float REACH = 1.2f; static const int GX = 40, GY = 56, OX = 9, OY = 8; std::vector<u16> cell[GX * GY];
    void sort() {
        for (size_t i = 0; i < v.size(); i++) {
            const BPrim& q = v[i]; float x0 = std::min(q.a.x, q.b.x), x1 = std::max(q.a.x, q.b.x), y0 = std::min(q.a.y, q.b.y), y1 = std::max(q.a.y, q.b.y), m = std::max(q.r, q.r2);
            if (q.type == BP_ELL || q.type == BP_LID || q.type == BP_BOX) { m = q.type == BP_ELL ? std::max(q.b.x, q.b.y) : hypotf(q.b.x, q.b.y); x0 = x1 = q.a.x; y0 = y1 = q.a.y; }
            if (q.type == BP_CYL) { x0 = x1 = q.a.x; y0 = y1 = q.a.y; m = q.r; }
            if (q.type == BP_TRI) { x0 = std::min(x0, q.c.x); x1 = std::max(x1, q.c.x); y0 = std::min(y0, q.c.y); y1 = std::max(y1, q.c.y); m = .1f; }
            m += REACH;
            for (int b = std::max(0, (int)floorf(y0 - m) + OY); b <= std::min(GY - 1, (int)floorf(y1 + m) + OY); b++)
                for (int a = std::max(0, (int)floorf(x0 - m) + OX); a <= std::min(GX - 1, (int)floorf(x1 + m) + OX); a++) cell[b * GX + a].push_back((u16)i);
        }
    }
    float map(V3 p, const u8* st, int& id) const {
        float d = ground ? ground(p) : REACH; id = -1;
        const int a = (int)floorf(p.x) + OX, b = (int)floorf(p.y) + OY;
        if (a >= 0 && b >= 0 && a < GX && b < GY) {
            float all[4] = { 9, 9, 9, 9 }, one[4] = { 9, 9, 9, 9 }; int who[4] = {};
            for (u16 i : cell[b * GX + a]) {
                const BPrim& q = v[i]; if (q.grp >= 0 && !(q.when >> st[q.grp] & 1)) continue;
                const float e = q.type == BP_OWN ? own(p) : bDist(q, p);
                if (q.melt) { const int m = q.melt; all[m] = all[m] > 8 ? e : pSmin(all[m], e, m == 3 ? .14f : .55f); if (e < one[m]) { one[m] = e; who[m] = i; } }
                else if (e < d) { d = e; id = i; }
            }
            for (int m = 1; m < 4; m++) if (all[m] < d) { d = all[m]; id = who[m]; }
        }
        return std::min(d, REACH);
    }
    V3 normal(V3 p, const u8* st) const {
        const float h = .012f; int i; V3 n = { 0, 0, 0 };
        static const V3 K[4] = { { 1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, 1 } };
        for (const V3& k : K) n = n + k * map(p + k * h, st, i);
        return norm(n);
    }
    float shadow(V3 p, const u8* st) const {
        float res = 1, t = .06f; int i;
        for (int k = 0; k < 22 && p.z + BLIGHT.z * t < 4.2f; k++) { const float h = map(p + BLIGHT * t, st, i); if (h < .004f) return 0; res = std::min(res, 9 * h / t); t += clampv(h, .05f, .7f); }
        return res;
    }
    float open(V3 p, V3 n, const u8* st) const { float o = 0, w = 1; int i; for (float h : { .15f, .42f, .85f }) { o += std::max(0.f, h - map(p + n * h, st, i)) * w; w *= .6f; } return sat(1 - .85f * o); }
};

// ------------------------------------------------------------------ what things are made of
struct BSkin { C4 c; float gloss, spark, glow; };
static float bNoise(float x, float y, int s) { return pnoise(x + 200, y + 200, 4096, 4096, s); }
static BSkin bMaterial(const BPrim& q, V3 p, V3 n) {
    const float grain = bNoise(p.x * 5 + p.z * 3, p.y * 5, 3); int mat = q.mat;
    // along and around a long thing: baguettes, cigarettes and corks
    float along = 0, round = 0;
    if (q.type == BP_CAPS) { const V3 d = q.b - q.a, e = p - q.a; const float l = len(d); along = dot(e, d) / l; const V3 s = norm(V3{ -d.y, d.x, 0 }); round = dot(n, s); }
    if (mat == BM_RAIL) mat = p.y < 11.3f ? BM_FELT : p.y < 26.9f ? BM_SKIN : BM_SHIRT;
    switch (mat) {
    case BM_FELT: { const float f = bNoise(p.x * 14, p.y * 14 + p.z * 9, 7); return { mixc(hex(0x15151E), hex(0x33344A), f * .7f), 6, .10f, 0 }; }
    case BM_SKIN: return { mixc(hex(0xD99A6E), hex(0xEDB98F), .25f + .75f * grain), 18, .16f, 0 };
    case BM_EAR: { const float out = smooth(.6f, 2.8f, std::max(.6f - p.x, p.x - 19.6f)); return { mixc(mixc(hex(0xD99A6E), hex(0xEDB98F), .25f + .75f * grain), hex(0xD8604C), .12f + .38f * out), 22, .22f, 0 }; }
    case BM_EARIN: return { mixc(hex(0x9C4C3C), hex(0xB8644E), grain), 14, .08f, 0 };
    case BM_NOSE: { const float k = smooth(13.5f, 18.5f, p.y), vein = fabsf(bNoise(p.x * 3, p.y * 3, 12) - .5f); C4 c = mixc(hex(0xE4A87E), hex(0xDB6A52), k * .85f); return { vein < .035f && k > .5f ? mixc(c, hex(0xA02838), .5f) : c, 26, .38f, 0 }; }
    case BM_NOSELIT: { const float k = smooth(12.5f, 17.5f, p.y); return { mixc(hex(0xF0A878), hex(0xFF2A1C), k), 26, .5f, .75f * k }; }
    case BM_HAIR: return { mixc(hex(0x08080C), hex(0x24222C), bNoise(p.x * 9, p.y * 9, 5)), 30, .55f, 0 };
    case BM_EYE: return { hex(0xF6F2E6), 60, .7f, 0 };
    case BM_SKIRT: case BM_SKIRTLIT: { const float a = atan2f(p.y - q.a.y, p.x - q.a.x); const bool red = fractf(a / TAU * 9) < .5f; return { hex(red ? 0xC22430 : 0xF2EBDD), 30, .3f, mat == BM_SKIRTLIT ? .8f : 0 }; }
    case BM_SHIRT: { const float s = fractf((p.y + p.x * .05f) / 1.5f); return { mixc(hex(s < .5f ? 0x1E2A52 : 0xF0EDE4), hex(0x808898), .12f * grain), 8, .08f, 0 }; }
    case BM_CHEESE: case BM_CHEESEHOT: {
        C4 c = mixc(hex(0xF2B830), hex(0xFFD868), grain);
        for (int i = 0; i < 9; i++) { const float hx = q.a.x + hashf(i, 1, 4) * 2.6f - .2f, hy = q.a.y + hashf(i, 2, 4) * 4.8f, r = .14f + .26f * hashf(i, 3, 4), d = hypotf(p.x - hx, p.y - hy + p.z * .3f); if (d < r) c = mixc(hex(0x9A6410), hex(0xD8942A), sat((p.y - hy) / r * .5f + .5f)); }
        return { c, 14, .2f, mat == BM_CHEESEHOT ? .45f : 0 };
    }
    case BM_BRIE: return { n.z > .5f || p.z < .75f ? mixc(hex(0xF4EFE2), hex(0xD8D0BC), grain) : hex(0xF0DC98), 10, .1f, 0 };
    case BM_BLUE: { const float b = bNoise(p.y * 5, p.z * 6 + p.x * 4, 21); return { b > .60f ? hex(0x3C6884) : mixc(hex(0xE8E4D0), hex(0xF8F6EA), grain), 12, .12f, 0 }; }
    case BM_TABAC: { const float u = fabsf(p.y - q.a.y) / q.b.y, w = fabsf(p.z - q.a.z) / q.b.z; return { u * .8f + w * .8f < .72f ? hex(0xF6F0E4) : hex(0xD0182C), 30, .4f, 0 }; }
    case BM_BREAD: {
        // a crust with four cuts that opened in the oven
        const float l = len(q.b - q.a), cut = fractf(along / l * 4.2f + round * .42f + .1f), in = smooth(.10f, .22f, cut) * (1 - smooth(.42f, .54f, cut)) * smooth(.98f, .55f, fabsf(round)) * smooth(-.1f, .25f, along) * smooth(l + .15f, l - .25f, along);
        const C4 crust = mixc(hex(0xB8661C), hex(0xE2A044), .15f + .85f * bNoise(p.x * 4 + 31, p.y * 4, 9)), crumb = mixc(hex(0xF3D48E), hex(0xFFEDBE), grain);
        C4 c = mixc(crust, crumb, in); if (cut > .05f && cut < .13f) c = mixc(c, hex(0x7A3C0C), .55f * smooth(1, .5f, fabsf(round)));
        return { c, 12, .16f, 0 };
    }
    case BM_CORK: return { mixc(hex(0x9A6C3C), hex(0xD8AA70), bNoise(p.x * 11, p.y * 11, 15)), 8, .05f, 0 };
    case BM_FILTER: { const float s = bNoise(p.x * 13, p.y * 13 + p.z * 7, 17); return { s > .66f ? hex(0xA8641C) : mixc(hex(0xD8913C), hex(0xE8AC5C), grain), 14, .15f, 0 }; }
    case BM_PAPER: return { mixc(hex(0xF8F6F0), hex(0xE2DED4), grain * .6f), 10, .08f, 0 };
    case BM_ASH: return { mixc(hex(0x54545A), hex(0xB8B6B8), bNoise(p.x * 12, p.y * 12 + p.z * 12, 19)), 5, 0, 0 };
    case BM_EMBER: return { hex(0xFF6A18), 5, 0, 1 };
    case BM_LIP: return { mixc(hex(0xB24A48), hex(0xC86058), grain), 30, .45f, 0 };
    case BM_TOOTH: return { mixc(hex(0xF0E2A8), hex(0xD8BC70), hashf((int)floorf(p.x * 1.9f), 3, 8)), 40, .5f, 0 };
    case BM_TONGUE: return { hex(0xD0585C), 30, .5f, 0 };
    case BM_DARK: return { hex(0x30100E), 6, 0, 0 };
    case BM_GOLD: return { hex(0xD8A838), 30, .9f, 0 };
    case BM_STEEL: return { hex(0xA8B0BC), 34, 1.0f, 0 };
    default: return { hex(0x1C5A34), 50, .9f, 0 };
    }
}

// ------------------------------------------------------------------ taking the picture
struct BShot { int w = 0, h = 0; std::vector<u32> c; std::vector<float> z; std::vector<BEyeDot> eyes; std::vector<std::vector<BDot>> lamps; };
struct BLook { C4 off, on; float z; int lamp, eye; V3 dir; float shade; };
static float bEyeX = 9.3f;                                   // left of it is the left eye

static BLook bLook(const BScene& S, const BCam& C, const u8* st, float x, float y, C4 back) {
    const V3 d = C.ray(x, y); V3 p = C.eye; float t = 0; int id = -1; bool hit = false;
    if (d.z < 0) t = std::max(0.f, (4.4f - p.z) / d.z);
    for (int k = 0; k < 140; k++) { p = C.eye + d * t; if (p.z < -2.5f) break; const float h = S.map(p, st, id); if (h < .008f) { hit = true; break; } t += h * .92f; }
    BLook o = { back, back, 1e9f, -1, -1, { 0, 0, 0 }, 1 };
    if (!hit) return o;
    const V3 n = S.normal(p, st); BSkin m; C4 lit = { 0, 0, 0, 1 }; o.z = dot(p - C.eye, C.fwd);
    if (id < 0) { const BPaint a = S.paint(p.x, p.y); m = { p.z < -.05f ? mulc(hex(0x5A1418), sat(1.2f + p.z)) : a.off, 40, p.z < -.05f ? .05f : .10f, 0 }; if (p.z > -.05f) { o.lamp = a.light; lit = a.on; } }
    else m = bMaterial(S.v[id], p, n);
    const float sh = S.shadow(p + n * .03f, st), ao = S.open(p, n, st), diff = std::max(0.f, dot(n, BLIGHT)) * sh;
    const V3 r = d - n * (2 * dot(d, n)); const float spec = powf(std::max(0.f, dot(r, BLIGHT)), m.gloss) * (.3f + .7f * sh);
    const float lamp = (.40f + .16f * n.z) * ao + .78f * diff, rim = powf(1 - sat(-dot(d, n)), 3) * .12f;
    o.shade = lamp; C4 c = mulc(m.c, mixf(lamp, 1.25f, m.glow));
    if (m.spark > .8f) { const float e = .5f + .5f * r.z, band = smooth(.42f, .5f, e) * (1 - smooth(.72f, .95f, e)); c = mulc(m.c, (.25f + 1.0f * band + .5f * e) * (.4f + .6f * ao)); }   // polished metal shows the room
    o.off = addc(c, spec * m.spark + rim * m.spark); o.on = o.off;
    if (o.lamp >= 0) o.on = addc(mulc(lit, 1.06f), spec * .1f);
    if (id >= 0 && S.v[id].mat == BM_EYE) { o.eye = p.x > bEyeX; o.dir = norm(p - S.v[id].a); }
    return o;
}
static u32 bDither(C4 c, int x, int y) {   // a palette of its time: few steps, and a pattern between them
    static const int B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; const float e = (B[(y & 3) * 4 + (x & 3)] - 7.5f) / 16, L = 30;
    auto q = [&](float v) { return (u32)(clampv(floorf(sat(v) * L + .5f + e * .9f), 0.f, L) * 255 / L + .5f); };
    return q(c.r) << 16 | q(c.g) << 8 | q(c.b);
}
// Renders a part of the picture; four looks for each dot
static void bRender(const BScene& S, const BCam& C, const u8* st, BShot& o, Box b, int lamps, std::atomic<int>* done = nullptr) {
    std::mutex put; if (lamps) o.lamps.resize(lamps);
    pRows(b.h, [&](int row) {
        const int y = b.y + row; std::vector<BEyeDot> eyes; std::vector<std::pair<int, BDot>> lp;
        for (int x = b.x; x < b.x + b.w; x++) {
            C4 a = { 0, 0, 0, 1 }, e = a; float z = 1e9f; int lamp = -1, eye = -1; V3 dir = {}; float shade = 1;
            const C4 back = S.back ? hex(S.back(x / (float)o.w, y / (float)o.h)) : C4{ 0, 0, 0, 1 };
            for (int k = 0; k < 4; k++) {
                const BLook l = bLook(S, C, st, x + .25f + .5f * (k & 1), y + .25f + .5f * (k >> 1), back);
                a = { a.r + l.off.r / 4, a.g + l.off.g / 4, a.b + l.off.b / 4, 1 }; e = { e.r + l.on.r / 4, e.g + l.on.g / 4, e.b + l.on.b / 4, 1 };
                z = std::min(z, l.z); if (l.lamp >= 0) lamp = l.lamp; if (l.eye >= 0) { eye = l.eye; dir = l.dir; shade = l.shade; }
            }
            const int at = y * o.w + x; o.c[at] = bDither(a, x, y); o.z[at] = z;
            if (eye >= 0) eyes.push_back({ at, eye, dir, shade }); if (lamps && lamp >= 0) lp.push_back({ lamp, { at, bDither(e, x, y), z } });
        }
        { std::lock_guard<std::mutex> l(put); o.eyes.insert(o.eyes.end(), eyes.begin(), eyes.end()); for (auto& q : lp) o.lamps[q.first].push_back(q.second); }
        if (done) ++*done;
    });
}
