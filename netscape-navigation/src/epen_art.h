// epen_art.h - everything in Epenstein3D that is painted before one can play: the walls, whoever and whatever stands around, the bottles, his face.
#pragma once
#include "epen_title.h"

// ------------------------------------------------------------------ the walls: 64 x 64 dots, and a dark version for those that run north to south
static const int ET = 64, ET_DOOR = EW_BASES * ED_ALL, ET_JAMB = ET_DOOR + 1, ET_COUNT = ET_JAMB + 1;
struct EpWalls {
    std::vector<u32> t[ET_COUNT][2];
    static C4 wall(int base, int x, int y) {
        const float n = hashf(x, y, 380 + base), soft = pfbm(x / 9.f, y / 9.f, 7, 7, 384 + base, 3);
        if (base == EW_BLUE || base == EW_GRAY) {            // stones that do not quite match
            const int j = y / 16, X = (x + (j & 1) * 11 + j * 7) & 63; static const int CUT[4][4] = { { 0, 22, 43, 64 }, { 0, 14, 44, 64 }, { 0, 30, 50, 64 }, { 0, 19, 38, 64 } }; int i = 0; while (X >= CUT[j][i + 1]) i++; const int a = X - CUT[j][i], b = CUT[j][i + 1] - 1 - X, c = y & 15; const bool blue = base == EW_BLUE;
            C4 q = mixc(hex(blue ? 0x000068 : 0x505058), hex(blue ? 0x2430E0 : 0xA0A0A8), .30f + .30f * hashf(i, j, 387) + .55f * (soft - .5f) + .22f * (n - .5f)); if (b == 0 || c == 15) return hex(blue ? 0x000018 : 0x202024); if (a == 0 || c == 0) return mixc(q, hex(0xFFFFFF), .22f); if (b == 1 || c == 14) return mulc(q, .6f); return q;
        }
        if (base == EW_WOOD) { const int i = x & 15; const float g = pfbm(x / 3.f, y / 22.f, 21, 3, 388, 3); C4 q = mixc(hex(0x4C2408), hex(0xB06828), g * .9f + .1f * n); if (i == 0) q = mulc(q, .35f); if (i == 1) q = mulc(q, 1.35f); if (y < 5 || y > 56) q = mixc(hex(0x5C2C0C), hex(0x9C5820), g); if (y == 5 || y == 56 || y == 63) q = hex(0x200C04); if (y == 0 || y == 57) q = hex(0xD89048); return q; }
        const int j = y / 8, X = x + (j & 1) * 8; C4 q = mixc(hex(0x5C2018), hex(0xA85038), .3f + .5f * hashf(X / 16 & 3, j, 389) + .25f * (n - .5f)); if ((X & 15) == 15 || (y & 7) == 7) return hex(0x382C28); if (!(X & 15) || !(y & 7)) q = mulc(q, 1.25f); return q;
    }
    static C4 framed(int x, int y, int x0, int y0, int x1, int y1, C4 in) { const int e = std::min(std::min(x - x0, x1 - x), std::min(y - y0, y1 - y)); if (e >= 4) return in; return e == 0 || e == 3 ? hex(0x603808) : hex((x - x0 == e || y - y0 == e) ? 0xF8D868 : 0xB87C20); }
    static C4 paint(int k, int x, int y) {
        const float n = hashf(x, y, 390);
        if (k == ET_DOOR) {                                  // steel, painted teal, and with hinges that have seen no oil
            C4 q = mixc(hex(0x088080), hex(0x18A8A8), .5f + .3f * (n - .5f)); if (x < 2 || y < 2) q = hex(0x58E0E0); if (x > 61 || y > 61) q = hex(0x044444);
            for (int p = 0; p < 2; p++) { const int y0 = p ? 35 : 7, y1 = p ? 57 : 29; if (x >= 12 && x <= 51 && y >= y0 && y <= y1) { q = mixc(hex(0x087070), hex(0x109494), n); if (x == 12 || y == y0) q = hex(0x044040); if (x == 51 || y == y1) q = hex(0x60E8E8); } }
            if (x >= 53 && x <= 58 && y >= 28 && y <= 37) q = x == 53 || y == 28 ? hex(0xF8F8F8) : hex(y == 32 ? 0x404040 : 0xA8A8A8); if (x >= 2 && x <= 7 && (abs(y - 14) < 5 || abs(y - 50) < 5)) q = mixc(hex(0x702808), hex(0xC86020), hashf(x, y, 391)); if (x == 4 && y > 18 && y < 27 && n < .7f) q = hex(0x904010); return q;   // rust has run down from them
        }
        if (k == ET_JAMB) { C4 q = mixc(hex(0x065C5C), hex(0x0C8080), n); if ((x & 31) < 2) q = hex(0x40C8C8); if ((x & 31) > 29) q = hex(0x033030); if (x > 26 && x < 38) q = hex(0x102020); return q; }
        const int base = k / ED_ALL, pic = k % ED_ALL; C4 q = wall(base, x, y); if (pic == ED_PLAIN) return q;
        if (pic == ED_PORTRAIT) {                            // him. Always him
            if (x < 13 || x > 50 || y < 7 || y > 53) return x > 13 && x < 54 && y > 9 && y < 57 ? mulc(q, .45f) : q; const float u = (x - 31.5f) / 14, v = (y - 28.f) / 19; C4 c = mixc(hex(0x302010), hex(0x604820), 1 - hypotf(u, v) * .6f);
            if (v > .42f && fabsf(u) < .45f + .6f * (v - .42f)) c = hex(fabsf(u) < .24f - .30f * (v - .42f) ? 0xF8F8FC : fabsf(u) < .30f - .30f * (v - .42f) ? 0x807458 : 0xC8B890); const float jaw = v < .20f ? .54f - .06f * sat(v / .20f) : .48f - 1.45f * (v - .20f);   // straight down, a corner, and in to the chin
            if (v < .06f ? hypotf(u / .56f, (v + .12f) / .50f) < 1 : v < .39f && fabsf(u) < jaw) c = v > .06f && fabsf(u) > jaw - .10f ? hex(0x9C5830) : mixc(hex(0xB06838), hex(0xE09C68), sat(.6f - u)); if (hypotf(u / .60f, (v + .20f) / .54f) < 1 && v < -.38f + .15f * u * u) c = mixc(hex(0x9098A4), hex(0xF0F0F0), n); if (fabsf(u) > .50f && fabsf(u) < .60f && v < .05f && v > -.45f) c = hex(0xA8B0B8);
            if (fabsf(fabsf(u) - .23f) < .10f && fabsf(v + .16f) < .035f) c = hex(0x201008); if (fabsf(fabsf(u) - .23f) < .15f && fabsf(v + .26f) < .03f) c = hex(0x504844); if (fabsf(fabsf(u) - .23f) < .11f && fabsf(v + .07f) < .025f) c = hex(0x985034);   // eyebrows, bags, and three days without a razor
            if (v > .07f && v < .39f && fabsf(u) < jaw && ((x + y) & 1)) c = mixc(c, hex(0x605850), .45f); if (fabsf(u) < .21f && fabsf(v - .17f) < .03f) c = hex(0x783428); if (fabsf(u) < .06f && v > -.12f && v < .04f) c = hex(0xC07848); return framed(x, y, 13, 7, 50, 53, c);
        }
        if (pic == ED_BANNER) {                              // the family crest: a drop, and nobody has any
            const int low = 56 - abs(x - 32) / 2; if (x < 16 || x > 47 || y < 3 || y > low) return y == 2 && x > 12 && x < 51 ? hex(0xE0B040) : x > 16 && x < 51 && y < low + 3 && y > 5 ? mulc(q, .5f) : q; C4 c = mixc(hex(0x481068), hex(0x8038A8), .5f + .4f * sinf(x * .7f) * .6f + .2f * (n - .5f)); if (x < 18 || x > 45 || y > low - 2) c = hex(0xE0B040); if (abs(y - 9) < 1 || abs(y - 47) < 1) c = hex(0xE0B040);
            const float u = x - 31.5f, v = (y - 27.f) * .62f; const float w = v < 2 ? 7.6f * sat((v + 10) / 12) : sqrtf(std::max(0.f, 58.f - (v - 2) * (v - 2))); if (fabsf(u) < w) c = u < -1 && v > 0 && u > -4.5f && v < 6 ? hex(0xFFF8C0) : mixc(hex(0xB07818), hex(0xF8C840), sat(.6f - u * .08f)); return c;
        }
        if (x < 10 || x > 53 || y < 8 || y > 54) return x >= 8 && x <= 55 && y >= 55 && y <= 58 ? hex(y == 55 ? 0xF0F0F0 : 0x909090) : q;   // the window, and what the house is in the middle of
        if (x < 13 || x > 50 || y < 11 || y > 51 || abs(x - 32) < 1 || y == 30) return hex(x == 10 || y == 8 ? 0xFFFFFF : 0xB8B8C0); C4 c = mixc(hex(0x080818), hex(0x502858), (y - 8) / 46.f); if (hashf(x, y, 392) < .015f && y < 30) c = hex(0xE0E0FF);
        for (int d = 0; d < 2; d++) { const int i = (x + d * 3) / (d ? 7 : 5), top = 42 - (int)((d ? 14 : 26) * hashf(i, d, 393)); if (y > top) { c = hex(d ? 0x101020 : 0x282848); if (((x + d) & 1) && (y & 1) && hashf(x, y, 394 + d) < .5f) c = hex(0xF8D868); } } if (x == 24 && y > 14 && y < 20) c = hex(0xE0E0F0); if (x == 24 && y == 14) c = hex(0xFF2020); if (abs(x - 24) < 2 && y >= 20 && y < 24) c = hex(0x9090B0); if (abs(x - 24) < 3 && y >= 24) c = (x & 1) && (y & 1) ? hex(0xF8E090) : hex(0x505078); return c;
    }
    void make() { for (int k = 0; k < ET_COUNT; k++) for (int d = 0; d < 2; d++) { t[k][d].resize((size_t)ET * ET); for (int y = 0; y < ET; y++) for (int x = 0; x < ET; x++) t[k][d][(size_t)y * ET + x] = bDither(satc(mulc(paint(k, x, y), d ? .60f : 1.f)), x, y); } }
};

// ------------------------------------------------------------------ what stands around
enum { PX_POT = 1, PX_TRUNK, PX_LEAF, PX_STONE, PX_CHINA, PX_CLOTH, PX_WAX, PX_FLAME, PX_BRASS, PX_SHADE, PX_BULB, PX_PLATE,
    OM_GLASS, OM_CORK, OM_LABEL, OM_CAN, OM_CAP };
static PHit epProp(int kind, V3 p) {
    RmForm f; const float r = hypotf(p.x, p.y);
    switch (kind) {
    case EP_PALM: {
        f.add(std::max(slab(r - .17f - .10f * sat(p.z / .4f), p.z - .20f, .20f, .02f) * .9f, r > .05f ? -1.f : -1.f), PX_POT); f.add(slab(r - .29f, p.z - .40f, .035f, .015f), PX_POT); f.add(rmTube(p, { 0, 0, .40f }, { .05f, 0, 1.25f }, .055f, .035f) + .006f * sinf(p.z * 60), PX_TRUNK);
        for (int i = 0; i < 9; i++) { const float a = i * TAU / 9 + .3f, l = .52f + .10f * (i % 3), up = .22f + .10f * (i % 2); const V3 q = hvSpin(p - V3{ .05f, 0, 1.25f }, a); const float t = sat(q.x / l), z = up * sinf(t * 2.6f) * 1.4f - .30f * t * t; const float w = .075f * sinf(PI_ * sat(t * .92f + .06f)) + .004f; f.add(std::max(std::max(fabsf(q.z - z + fabsf(q.y) * .7f) - .010f, fabsf(q.y) - w * (.75f + .25f * sinf(q.x * 90))), std::max(-q.x, q.x - l)) * .5f, PX_LEAF); } break; }
    case EP_VASE: f.add(slab(r - .12f - .010f * cosf(atan2f(p.y, p.x) * 12), p.z - .42f, .38f, .01f) * .8f, PX_STONE); f.add(rmBlock(p, { 0, 0, .04f }, { .20f, .20f, .045f }, .01f), PX_STONE); f.add(rmBlock(p, { 0, 0, .83f }, { .19f, .19f, .040f }, .01f), PX_STONE); f.add(pSmin(pEl(p, { 0, 0, 1.08f }, { .17f, .17f, .19f }), rmTube(p, { 0, 0, 1.22f }, { 0, 0, 1.36f }, .055f, .085f), .05f), PX_CHINA); break;
    case EP_ARMOR: { static const EpBody knight{ EP_CAST[EP_KNIGHT], 0 }; return knight.map(p); }
    case EP_TABLE: { const float a = atan2f(p.y, p.x); f.add(std::max(r - .52f - .03f * sat((.74f - p.z) * 2) - .020f * sinf(a * 9) * sat((.70f - p.z) * 3), fabsf(p.z - .39f) - .36f) * .7f, PX_CLOTH); for (int i = 0; i < 3; i++) { const float x = (i - 1) * .10f; f.add(sdCaps(p, { x, 0, .92f }, { x, 0, 1.02f }, .016f), PX_WAX); f.add(pEl(p, { x, 0, 1.075f }, { .015f, .015f, .035f }), PX_FLAME); f.add(sdCaps(p, { x, 0, .90f }, { 0, 0, .84f }, .010f), PX_BRASS); } f.add(sdCaps(p, { 0, 0, .75f }, { 0, 0, .88f }, .013f), PX_BRASS); for (float x : { -.32f, .32f }) f.add(slab(hypotf(p.x - x, p.y + .10f) - .13f, p.z - .76f, .010f, .005f), PX_PLATE); break; }
    case EP_LAMP: f.add(sdCaps(p, { 0, 0, .30f }, { 0, 0, .60f }, .010f), PX_BRASS); f.add(std::max(fabsf(r - mixf(.30f, .05f, sat((p.z - .12f) / .18f))) - .012f, fabsf(p.z - .21f) - .09f) * .7f, PX_SHADE); f.add(pEl(p, { 0, 0, .12f }, { .09f, .09f, .07f }), PX_BULB); break;
    }
    return f.o;
}
static PHit epOil(int kind, V3 p) {                          // all of them are about .3 high
    RmForm f; const float r = hypotf(p.x, p.y); auto bottle = [&](float R, float body, float neck, float n) { return pSmin(slab(r - R, p.z - body / 2 - .005f, body / 2, .012f), slab(r - n, p.z - body - neck / 2, neck / 2, .004f), .035f); };
    switch (kind) {
    case 0: f.add(bottle(.052f, .19f, .10f, .017f), OM_GLASS); f.add(slab(r - .020f, p.z - .305f, .020f, .004f), OM_CORK); f.add(slab(r - .054f, p.z - .10f, .045f, .001f), OM_LABEL); break;
    case 1: f.add(rmBlock(p, { 0, 0, .125f }, { .085f, .045f, .12f }, .008f), OM_CAN); f.add(slab(hypotf(p.x - .045f, p.y) - .022f, p.z - .262f, .018f, .004f), OM_CAP); f.add(std::max(rmBlock(p, { -.03f, 0, .262f }, { .045f, .010f, .022f }, .006f), -rmBlock(p, { -.03f, 0, .254f }, { .028f, .05f, .014f }, .004f)), OM_CAN); break;
    case 2: f.add(bottle(.045f, .13f, .05f, .020f), OM_GLASS); f.add(slab(r - .026f, p.z - .20f, .022f, .004f), OM_CAP); f.add(slab(r - .047f, p.z - .07f, .040f, .001f), OM_LABEL); break;
    case 3: f.add(pSmin(pEl(p, { 0, 0, .085f }, { .085f, .060f, .080f }), slab(r - .018f, p.z - .20f, .055f, .004f), .03f), OM_GLASS); f.add(slab(r - .022f, p.z - .262f, .016f, .004f), OM_CORK); for (int i = 0; i < 8; i++) { const float a = i * .9f, b = a + .9f; f.add(sdCaps(p, { .030f * cosf(a), .030f * sinf(a), .13f + i * .012f }, { .030f * cosf(b), .030f * sinf(b), .142f + i * .012f }, .009f), OM_LABEL); } break;
    case 4: f.add(bottle(.060f, .15f, .07f, .022f), OM_GLASS); f.add(sdCaps(p, { 0, 0, .23f }, { 0, 0, .26f }, .010f), OM_CORK); f.add(pEl(p, { 0, 0, .295f }, { .018f, .018f, .035f }), PX_FLAME); break;
    default: f.add(pSmin(rmBlock(p, { 0, 0, .105f }, { .068f, .042f, .10f }, .035f), slab(r - .026f, p.z - .215f, .020f, .004f), .025f), OM_GLASS); f.add(slab(r - .036f, p.z - .250f, .030f, .008f), OM_CAP); f.add(rmBlock(p, { 0, -.022f, .100f }, { .052f, .022f, .056f }, .010f), OM_LABEL); break;
    }
    return f.o;
}
static HvSkin epThing(int m, V3 p, V3 n, int kind, const HvWord* oil) {
    const float g = bNoise(p.x * 30, p.z * 30 + p.y * 20, 310); static const u32 GL[EP_OILS] = { 0x90A020, 0x101010, 0xC08020, 0x8030B0, 0x1828A0, 0xF8E8E0 }, CP[EP_OILS] = { 0, 0xF0C020, 0x202020, 0, 0, 0xF8A0C0 };
    switch (m) {
    case PX_POT: return { mixc(hex(0xA04820), hex(0xD07040), g), 10, .1f, 0 }; case PX_TRUNK: return { mixc(hex(0x503010), hex(0x907040), fractf(p.z * 9)), 5, 0, 0 }; case PX_LEAF: return { mixc(hex(0x107018), hex(0x50C838), g), 14, .15f, .05f }; case PX_STONE: return { mixc(hex(0xB8B4B0), hex(0xF0ECE8), g), 10, .1f, 0 };
    case PX_CHINA: { C4 c = hex(0xF4F8FC); if (fabsf(p.z - 1.08f) < .09f && fabsf(sinf(atan2f(p.y, p.x) * 5) * .07f - p.z + 1.08f) < .014f) c = hex(0x1838B8); if (fabsf(fabsf(p.z - 1.08f) - .11f) < .008f || p.z > 1.345f) c = hex(0x1838B8); return { c, 40, .5f, .05f }; }
    case PX_CLOTH: return { mixc(hex(0xE8E8F0), hex(0xFFFFFF), g), 4, 0, .05f }; case PX_WAX: return { hex(0xF8F0D0), 10, .1f, .3f }; case PX_FLAME: return { hex(0xFFD848), 5, 0, 1 }; case PX_BRASS: return { hex(0xE0A830), 30, .7f, 0 }; case PX_SHADE: return { hex(0x10A030), 30, .4f, .15f }; case PX_BULB: return { hex(0xF0FFC0), 5, 0, 1 }; case PX_PLATE: return { hex(0xD0D8F0), 40, .5f, .1f };
    case OM_GLASS: return { hex(GL[kind]), 50, kind == EP_BABY ? .45f : .7f, .18f }; case OM_CORK: return { hex(0xC89058), 5, 0, 0 }; case OM_CAP: return { hex(CP[kind]), 30, .4f, .1f };
    case OM_CAN: return { fabsf(p.z - .12f) < .045f && p.y < 0 ? hex(0xF0C020) : hex(0xC01818), 30, .5f, .05f };
    case OM_LABEL: { if (kind == 3) return { hex(0x40C040), 20, .3f, .1f }; C4 c = hex(kind == EP_BABY ? 0xF87CA8 : 0xF8F0D8); if (kind == EP_BABY) { if (n.y < -.5f && rmInk(*oil, p.x, p.z, -.042f, .058f, .042f, .142f)) c = hex(0xFFFFFF); } else if (kind == 2) { if (hypotf(p.x / .026f, (p.z - .07f) / .014f) < 1 || (p.x > .02f && fabsf(p.z - .07f) < (p.x - .018f) * .9f && p.x < .036f)) c = hex(0x2060C0); } else if (hypotf(p.x / .014f, (p.z - .10f) / .022f) < 1) c = hex(0x487018); return { c, 8, .05f, .12f }; }
    }
    return { hex(0xFF00FF), 5, 0, 0 };
}

// ------------------------------------------------------------------ all of it
struct EpArt {
    static const int DIRS = 5, STEPS = 3, WHO = EpGame::SERVANTS + EpGame::MODELS; static constexpr float TALL = 2.06f, CELL = 2.35f;   // TALL: how many meters the picture of a person is high. CELL: how many meters there are to a cell
    int w, h; float k; EpWords words; HvWord oilWord; EpWalls walls; BShot title; HvSpr who[WHO][DIRS][STEPS], prop[EP_PROPS], oil[EP_OILS], face_[4], held, icon;   // STEPS: standing, and two of walking. face_: to the left, ahead, to the right, glad
    std::atomic<int> done{ 0 }; int all; std::atomic<bool> ok{ false }; double ms = 0;
    EpArt(int W, int H) : w(W), h(H), k(H / 200.f) { oilWord = rmWord(face(TF_IMPACT, 40), "OIL"); all = h + WHO * DIRS * STEPS + EP_PROPS + EP_OILS + 5; }
    void cast() {
        const int N = 104; const V3 mid = { 0, 0, TALL / 2 - .02f };
        for (int i = 0; i < WHO; i++) for (int d = 0; d < DIRS; d++) for (int s = 0; s < STEPS; s++) {
            const EpBody b{ EP_CAST[i], s == 0 ? 0.f : s == 1 ? 1.f : -1.f }; const EpLook* L = &EP_CAST[i]; const float a = d * PI_ / 4; who[i][d][s] = hvSprite(N, [&](V3 p) { return b.map(p); }, { sinf(a), -cosf(a), .05f }, { 0, 0, 1 }, mid, TALL, [L](int m, V3 p, V3 n) { return epSkin(m, p, n, L); }, 2); ++done;
        }
        static const float SIZE[EP_PROPS] = { TALL, TALL, TALL, TALL, .8f };
        for (int i = 0; i < EP_PROPS; i++) { prop[i] = hvSprite(104, [i](V3 p) { return epProp(i, p); }, { 0, -1, i == EP_LAMP ? -.10f : .16f }, { 0, 0, 1 }, { 0, 0, SIZE[i] / 2 - .02f }, SIZE[i], [&, i](int m, V3 p, V3 n) { return i == EP_ARMOR ? epSkin(m, p, n, &EP_CAST[EP_KNIGHT]) : epThing(m, p, n, 0, &oilWord); }, 2); ++done; }
        for (int i = 0; i < EP_OILS; i++) { oil[i] = hvSprite(72, [i](V3 p) { return epOil(i, p); }, { .25f, -1, .25f }, { 0, 0, 1 }, { 0, 0, .16f }, .36f, [&, i](int m, V3 p, V3 n) { return epThing(m, p, n, i, &oilWord); }, 3); ++done; }
        auto him = [](int m, V3 p, V3 n) { return epSkin(m, p, n, nullptr); }; for (int i = 0; i < 4; i++) { const EpFace s = { i == 3 ? 0.f : 1.f - i, i == 3 ? .30f : .42f, i == 3 }; face_[i] = hvSprite((int)(31 * k), [s](V3 p) { return epHead(p, s); }, { 0, -1, .02f }, { 0, 0, 1 }, { 0, 0, .02f }, 1.22f, him, 4); ++done; }
        held = hvSprite((int)(96 * k), [](V3 p) { return epHeld(hvSpin(p, .12f)); }, { -.10f, 1, .62f }, { 0, 0, 1 }, { -.055f, .02f, .055f }, .50f, him, 3); ++done;
    }
    void make() { const double t0 = nowMs(); walls.make(); cast(); EpTitle(words, w, h).make(title, done); ms = nowMs() - t0; ok = true; }
};
static std::shared_ptr<EpArt> epArt(int w, int h) {          // the last one made is kept
    static std::shared_ptr<EpArt> last; if (last && last->w == w && last->h == h) return last; auto a = last = std::make_shared<EpArt>(w, h);
    std::thread([a] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); a->make(); }).detach(); return a;
}
