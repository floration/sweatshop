// room_level.h - the room of Room: its pictures, everything that is built in it, the light, and who and what waits where.
// Meters. x goes east, y north, z up. It is 30 x 22 m and 5 m high, and there is only one of it.
#pragma once
#include "hoover_title.h"

static const float RX = 30, RY = 22, RZ = 5, RSTEP = .45f;   // the room, and the highest step anybody can take

// ------------------------------------------------------------------ words for the walls, made with the fonts of the system
static HvWord rmWord(Face& F, const char* s) {
    HvWord o; o.w = textW(F, s) + 8; o.h = F.h; o.b.assign((size_t)o.w * o.h, 0); int x = 3;
    for (int i = 0; s[i]; i++) {
        const Gly& g = F.g[(int)s[i]];
        for (int j = 0; j < g.h; j++) for (int k = 0; k < g.w; k++) { const int X = x + g.ox + k; if (g.b[(size_t)j * g.w + k] && X >= 0 && X < o.w && j < o.h) o.b[(size_t)j * o.w + X] = 1; }
        x += g.adv;
    }
    return o;
}
struct RmWords {
    HvWord exit, room, fragile, here, soda, twenty;
    RmWords() {
        Face &big = face(TF_IMPACT, 64), &mid = face(TF_IMPACT, 40);
        exit = rmWord(big, "EXIT"); room = rmWord(big, "ROOM"); fragile = rmWord(mid, "FRAGILE"); here = rmWord(face(TF_ARIAL, 24), "YOU ARE HERE"); soda = rmWord(mid, "SODA"); twenty = rmWord(big, "20");
    }
};
// is there ink at u, v when the word fills the field x0 to x1, y0 to y1? v goes up
static bool rmInk(const HvWord& w, float u, float v, float x0, float y0, float x1, float y1) {
    return u > x0 && u < x1 && v > y0 && v < y1 && w.at((u - x0) / (x1 - x0) * w.w, (y1 - v) / (y1 - y0) * w.h) > 0;
}

// ------------------------------------------------------------------ the pictures on everything
enum { RT_CARPET, RT_PAPER, RT_PANEL, RT_CEIL, RT_LAMP, RT_LAMPOFF, RT_CARD, RT_CARDFRONT, RT_PARQUET, RT_STAGE, RT_PILLAR, RT_DOOR, RT_EXIT, RT_BLACK, RT_ART1, RT_ART2, RT_ART3, RT_SECRET,
    RT_MAP, RT_OUTLET, RT_METAL, RT_POOL, RT_PLANK, RT_COFFEE, RT_ALL = RT_COFFEE + 4 };
static C4 rmFramed(float u, float v, float w, C4 inside) {   // a gold frame around it
    const float e = hvEdge(u, v); if (e > w) return inside;
    const bool light = v > 1 - w && e == 1 - v || (u < w && e == u); return mixc(hex(0x4A3008), hex(0xE8B848), sat(.25f + (light ? .45f : .05f) + .4f * sinf(e / w * PI_)));
}
static C4 rmPaint(int t, float u, float v, const RmWords& W) {
    switch (t) {
    case RT_CARPET: {                                        // brown and orange, from a year when that was allowed
        const float a = fractf(u * 2) - .5f, b = fractf(v * 2) - .5f, r = hypotf(a, b), q = hypotf(fabsf(a) - .5f, fabsf(b) - .5f), fluff = .62f + .55f * hvNoise(u, v, 64, 201);
        C4 c = r < .13f ? hex(0xD89030) : r < .22f ? hex(0x401C10) : r < .34f ? hex(0xA84818) : q < .20f ? hex(0x7C5C20) : hex(0x552810);
        return mulc(mixc(c, hex(0x302018), .55f * smooth(.55f, .8f, hvNoise(u, v, 5, 202))), fluff);
    }
    case RT_PAPER: {                                         // ovals on ovals, and it has been damp
        const float a = fractf(u * 3) - .5f, b = fractf(v * 3 + .5f * ((int)(u * 3) & 1)) - .5f, r = hypotf(a / .42f, b / .55f), damp = pfbm(u * 5, v * 5, 5, 5, 203, 4);
        C4 c = r < .35f ? hex(0x9C7830) : r < .5f ? hex(0xD8C078) : r < .85f ? hex(0x788048) : r < 1 ? hex(0xD8C078) : hex(0xB09850);
        return mulc(mixc(c, hex(0x4C4020), .6f * smooth(.48f, .72f, damp)), .86f + .2f * hvNoise(u, v, 48, 204));
    }
    case RT_PANEL: {                                         // wooden boards with a rail on top and a foot below
        if (v > .90f) return mulc(hvWood(v, u, 0x5C3010, 0xA86830, 205), v > .97f ? 1.35f : v < .92f ? .45f : 1);
        if (v < .10f) return mulc(hvWood(v, u, 0x3C1C08, 0x6C3C18, 206), v > .085f ? 1.3f : .9f);
        const float a = fractf(u * 6); C4 c = hvWood(fractf(u * 6 * .17f + hashf((int)(u * 6), 3, 7)), v, 0x643410, 0xA8682C, 207); return mulc(c, a < .05f ? .30f : a < .11f ? 1.2f : a > .95f ? .6f : 1);
    }
    case RT_CEIL: {
        const float a = fractf(u * 2), b = fractf(v * 2), e = hvEdge(a, b), damp = pfbm(u * 4, v * 4, 4, 4, 208, 4); if (e < .03f) return hex(e < .015f ? 0x504C44 : 0xC8C4B4);
        C4 c = mulc(hex(0xB8B09C), .86f + .16f * hvNoise(u, v, 48, 209)); if (hvNoise(u, v, 64, 210) > .84f) c = mulc(c, .55f); return mixc(c, hex(0x7C5C28), .7f * smooth(.56f, .66f, damp) * smooth(.80f, .68f, damp));
    }
    case RT_LAMP: { const float a = fabsf(fractf(u * 3) - .5f), e = hvEdge(u, v); return e < .04f ? hex(0x989890) : mixc(hex(0xFFFFF0), hex(0xD8E0C0), smooth(.12f, .5f, a)); }
    case RT_LAMPOFF: { const float a = fabsf(fractf(u * 3) - .5f), e = hvEdge(u, v); C4 c = e < .04f ? hex(0x989890) : mixc(hex(0x8C8C80), hex(0x585850), smooth(.12f, .5f, a)); const float d = hypotf(u - .3f, v - .6f); return d < .05f + .03f * hvNoise(u, v, 16, 211) ? hex(0x181410) : c; }
    case RT_CARD: case RT_CARDFRONT: {
        const float wave = .5f + .5f * sinf(u * TAU * 40); C4 c = mulc(mixc(hex(0x9C7040), hex(0xC89C64), .5f * hvNoise(u, v, 24, 212) + .3f), .93f + .07f * wave); if (hvEdge(u, v) < .012f) c = mulc(c, .45f);
        if (fabsf(v - .5f) < .055f || (t == RT_CARD && fabsf(u - .5f) < .055f)) c = mixc(c, hex(0xE0C890), .6f);
        if (t == RT_CARD) return c;
        if (rmInk(W.room, u, v, .10f, .62f, .62f, .93f) && hvNoise(u, v, 48, 213) < .74f) c = hex(0x3C2010); if (rmInk(W.fragile, u, v, .10f, .10f, .72f, .36f) && hvNoise(u, v, 48, 214) < .72f) c = hex(0xB02818);
        for (float x : { .80f, .90f }) { const float a = fabsf(u - x), b = v - .72f; if ((b > 0 && b < .14f && a < (.14f - b) * .35f) || (b <= 0 && b > -.09f && a < .012f)) c = hex(0x3C2010); }   // this side up
        return c;
    }
    case RT_PARQUET: {                                       // the stage: short boards, four this way, four that way
        const float a = u * 4, b = v * 4; const bool turn = ((int)a + (int)b) & 1; const float x = fractf(a), y = fractf(b), s = fractf((turn ? x : y) * 4), l = turn ? y : x; const int id = (int)a * 97 + (int)b * 31 + (int)((turn ? x : y) * 4);
        C4 c = hvWood(fractf(s * .2f + hashf(id, 5, 6)), l, 0x7C4818, 0xC08848, 215); return mulc(c, s < .07f || l < .02f ? .35f : .8f + .35f * hashf(id, 1, 2));
    }
    case RT_STAGE: { const float a = fractf(u * 2); C4 c = hvWood(v, u, 0x4C2810, 0x88542C, 216); if (v > .90f) return mulc(c, 1.7f); if (hvEdge(a, v) < .05f) return mulc(c, .4f); const float m = std::min(std::min(a, 1 - a) * .9f, std::min(v, .9f - v)); return m > .13f && m < .17f ? mulc(c, a < .5f ? 1.5f : .5f) : c; }
    case RT_PILLAR: { const float g = fractf(u * 3); C4 c = mulc(mixc(hex(0xA49474), hex(0xC8B894), hvNoise(u, v, 24, 217)), .72f + .36f * sinf(sat(g) * PI_)); if (fabsf(fractf(v * 1) - .06f) < .012f) c = mulc(c, .5f); return hvNoise(u, v, 9, 218) > .82f ? mixc(c, hex(0x685838), .5f) : c; }
    case RT_DOOR: {                                          // steel, two leaves, yellow and black at the bottom, a keyhole for a large key
        C4 c = mulc(mixc(hex(0x5C6870), hex(0x8C98A0), .3f + .5f * hvNoise(u, v, 16, 219)), .9f + .15f * hvNoise(u, v, 64, 220)); if (hvEdge(u, v) < .02f) return hex(0x303840); if (fabsf(u - .5f) < .010f) return hex(0x101418);
        for (float x : { .06f, .55f }) for (float y : { .24f, .60f }) if (u > x && u < x + .39f && v > y && v < y + .31f) { const float m = std::min(std::min(u - x, x + .39f - u), std::min(v - y, y + .31f - v)); if (m < .02f) return mulc(c, m == x + .39f - u || m == v - y ? .5f : 1.35f); }
        if (v < .17f) return fractf((u + v * .8f) * 5) < .5f ? hex(0xD8A818) : hex(0x181410);
        const float d = hypotf(u - .60f, (v - .50f) * 1.5f); if (d < .055f) return d < .018f || (fabsf(u - .60f) < .010f && v < .50f && v > .462f) ? hex(0x080808) : mixc(hex(0x8C6010), hex(0xFFE070), sat((v - .47f) * 14)); return c;
    }
    case RT_EXIT: return hvEdge(u, v) < .05f ? hex(0x501010) : rmInk(W.exit, u, v, .06f, .02f, .94f, .98f) ? hex(0xFFF0D0) : hex(0xD01818);
    case RT_BLACK: return hex(0x000000);
    case RT_ART1: {                                          // a very good horse
        C4 c = v < .36f ? mixc(hex(0x304818), hex(0x607830), hvNoise(u, v, 24, 221)) : mixc(hex(0xD8B878), hex(0x5C7890), v); auto el = [&](float x, float y, float a, float b) { return hypotf((u - x) / a, (v - y) / b) < 1; }; bool h = el(.50f, .48f, .20f, .11f) || el(.74f, .68f, .09f, .06f);
        for (float x : { .34f, .41f, .59f, .66f }) h |= fabsf(u - x) < .018f && v > .22f && v < .46f; h |= fabsf(v - .57f - (u - .66f) * 1.6f) < .09f && u > .60f && u < .74f; if (h) c = mixc(hex(0x4C2810), hex(0x7C4820), hvNoise(u, v, 24, 222)); if (hypotf(u - .75f, v - .70f) < .013f) c = hex(0xF8F0E0); return rmFramed(u, v, .07f, c);
    }
    case RT_ART2: { C4 c = mixc(hex(0x182028), hex(0x4C3830), v); const float f = hypotf((u - .5f) / .20f, (v - .56f) / .25f), b = hypotf((u - .5f) / .40f, (v - .08f) / .32f); if (b < 1) c = hex(0x201820); if (f < 1) c = mixc(hex(0xD8A880), hex(0x8C5C40), smooth(.4f, 1, f) + (u > .5f ? .2f : 0)); if (fabsf(v - .60f) < .02f && fabsf(fabsf(u - .5f) - .08f) < .03f) c = hex(0x100808); if (fabsf(v - .40f - .12f * fabsf(u - .5f)) < .008f && fabsf(u - .5f) < .08f) c = hex(0x481810); if (v > .72f && f < 1.12f && f > .5f) c = hex(0x382818); return rmFramed(u, v, .07f, c); }   // the landlord
    case RT_ART3: { const float a = bNoise(u * 5 + 9, v * 5, 223), b = bNoise(u * 5, v * 5 + 9, 224); C4 c = a > .55f ? hex(0xC83020) : b > .55f ? hex(0xE8B830) : a < .35f ? hex(0x204880) : hex(0xE8E0C8); if (fabsf(a - .55f) < .02f || fabsf(b - .55f) < .02f) c = hex(0x101010); return rmFramed(u, v, .07f, c); }   // somebody's nephew made it
    case RT_SECRET: {                                        // a painting of this room, with a door where there is none
        C4 c = v < .34f ? mixc(hex(0x502810), hex(0x90481C), hvNoise(u, v, 24, 225)) : mixc(hex(0x586030), hex(0xA89848), v); if (fabsf(v - .34f) < .008f) c = hex(0x301808); const float x = fabsf(u - .5f); if (x < .15f && v > .22f && v < .72f) c = x > .13f || v > .69f ? hex(0x4C2810) : mixc(hex(0x100808), hex(0x302018), v); if (hypotf(u - .5f, (v - .42f) * .8f) < .03f || (x < .02f && v > .22f && v < .40f)) c = hex(0xE8D8A8); return rmFramed(u, v, .06f, c);
    }
    case RT_MAP: { C4 c = hex(0xF0E8D0); if (u > .12f && u < .88f && v > .34f && v < .86f) { const float e = std::min(std::min(u - .12f, .88f - u), std::min(v - .34f, .86f - v)); if (e < .018f) c = hex(0x202020); if (hypotf(u - .22f, (v - .43f)) < .035f) c = hex(0xE01818); } if (rmInk(W.here, u, v, .10f, .10f, .90f, .27f)) c = hex(0x202020); return hvEdge(u, v) < .012f ? hex(0x807860) : c; }   // it is one room
    case RT_OUTLET: { C4 c = hex(0xE0D8C0); if (hvEdge(u, v) < .05f) return hex(0x887C60); for (float y : { .30f, .70f }) { if (fabsf(v - y) < .07f && fabsf(fabsf(u - .5f) - .14f) < .03f) c = hex(0x201810); if (hypotf(u - .5f, v - y + .12f) < .05f) c = hex(0x201810); } return c; }
    case RT_METAL: return mulc(hex(0x8C9098), .75f + .3f * pnoise(u * 4, v * 48, 4, 48, 226));
    case RT_POOL: return mulc(hex(0xB8A888), hvEdge(fractf(u * 4), fractf(v * 4)) < .05f ? .55f : .8f + .2f * hvNoise(u, v, 24, 227));
    case RT_PLANK: return mulc(hvWood(v, u, 0x8C5C28, 0xD0A060, 228), v < .05f || v > .95f ? .5f : 1);
    }
    // coffee, four pictures of it, going around
    const float a = (t - RT_COFFEE) / 4.f, n = hvNoise(fractf(u + .06f * sinf((a + v) * TAU)), fractf(v + .06f * cosf((a + u) * TAU)), 6, 229), m = hvNoise(fractf(u + a), v, 12, 230);
    C4 c = mixc(hex(0x381808), hex(0x7C3C10), n); if (fabsf(n - .5f) < .045f) c = hex(0xD89850); if (m > .80f) c = hex(0xF0D098); return c;
}

// ------------------------------------------------------------------ who and what
enum { RM_CHAIR, RM_LAMP, RM_SOFA, RM_WARDROBE, RM_KINDS };
enum { RI_NAILS, RI_STAPLES, RI_STAPLER, RI_SANDWICH, RI_SOUP, RI_QUILT, RI_KEY, RI_ALL };
struct RmSpot { int what; float x, y, deg; int skill; };     // skill: from which one on it is there
static const RmSpot RM_WHO[] = {
    { RM_CHAIR, 7.5f, 9.5f, 200, 0 }, { RM_CHAIR, 10.5f, 6.8f, 180, 0 }, { RM_CHAIR, 4.0f, 13.0f, 260, 0 }, { RM_CHAIR, 19.5f, 4.2f, 170, 0 }, { RM_CHAIR, 20.5f, 13.6f, 200, 0 }, { RM_CHAIR, 9.5f, 17.0f, 250, 0 }, { RM_CHAIR, 27.0f, 6.5f, 180, 1 }, { RM_CHAIR, 6.0f, 19.8f, 300, 1 },
    { RM_CHAIR, 15.5f, 15.2f, 220, 1 }, { RM_CHAIR, 25.0f, 13.5f, 200, 2 }, { RM_CHAIR, 17.0f, 6.2f, 190, 2 }, { RM_CHAIR, 11.0f, 20.5f, 270, 2 },
    { RM_LAMP, 1.2f, 16.0f, 300, 0 }, { RM_LAMP, 22.6f, 2.0f, 150, 0 }, { RM_LAMP, 16.0f, 20.8f, 260, 0 }, { RM_LAMP, 28.6f, 13.8f, 200, 1 }, { RM_LAMP, 24.0f, 21.0f, 250, 1 }, { RM_LAMP, 10.4f, 13.6f, 220, 2 },
    { RM_SOFA, 15.0f, 3.0f, 170, 0 }, { RM_SOFA, 26.5f, 9.2f, 180, 0 }, { RM_SOFA, 9.0f, 20.2f, 270, 1 }, { RM_SOFA, 20.0f, 20.8f, 250, 2 },
    { RM_WARDROBE, 28.3f, 20.4f, 225, 0 } };
static const RmSpot RM_WHAT[] = {
    { RI_NAILS, 5.0f, 5.2f, 0, 0 }, { RI_NAILS, 3.8f, 11.2f, 0, 0 }, { RI_NAILS, 12.9f, 2.0f, 0, 0 }, { RI_NAILS, 27.4f, 2.6f, 0, 0 }, { RI_NAILS, 14.8f, 17.6f, 0, 0 }, { RI_NAILS, 2.4f, 20.8f, 0, 0 }, { RI_NAILS, 21.8f, 9.0f, 0, 0 }, { RI_NAILS, 23.2f, 16.6f, 0, 0 },
    { RI_STAPLER, 15.0f, 10.5f, 0, 0 }, { RI_STAPLES, 19.4f, 8.2f, 0, 0 }, { RI_STAPLES, 11.0f, 15.6f, 0, 0 }, { RI_STAPLES, 23.0f, 21.2f, 0, 0 }, { RI_STAPLES, 28.8f, 4.6f, 0, 0 }, { RI_STAPLES, 14.4f, -1.5f, 0, 0 },
    { RI_SANDWICH, 8.6f, 3.0f, 0, 0 }, { RI_SANDWICH, 2.6f, 11.2f, 0, 0 }, { RI_SANDWICH, 18.8f, 18.0f, 0, 0 }, { RI_SANDWICH, 22.8f, 11.4f, 0, 0 }, { RI_SOUP, 28.4f, 1.4f, 0, 0 }, { RI_SOUP, 13.0f, 20.6f, 0, 0 }, { RI_SOUP, 24.0f, 18.8f, 0, 0 },
    { RI_QUILT, 15.2f, -1.6f, 0, 0 }, { RI_KEY, 28.6f, 18.6f, 0, 0 } };
static const V2 RM_KEGS[] = { { 8.2f, 8.4f }, { 8.8f, 8.9f }, { 21.6f, 4.0f }, { 19.2f, 12.6f }, { 19.7f, 13.1f }, { 5.2f, 18.2f }, { 12.2f, 16.8f }, { 27.8f, 10.2f }, { 23.0f, 14.6f } };

// ------------------------------------------------------------------ the room itself
struct RoomLevel : QuadWorld {
    static constexpr float DOOR_Y0 = 10.2f, DOOR_Y1 = 11.8f, DOOR_H = 2.4f, SECRET_X0 = 14.0f, SECRET_X1 = 15.6f, SECRET_H = 2.3f, START_X = 2.4f, START_Y = 2.4f;
    static constexpr float PX0 = 12, PY0 = 8, PX1 = 18, PY1 = 13, DEEP = -.35f;   // the coffee
    static constexpr float CELL = .25f; static const int GX = 128, GY = 98; static constexpr float OX = 0, OY = -2.5f;   // a grid to find the way
    // something that slides up when it is opened: which quads, which obstacle, which box
    struct Slide { size_t quad0, quad1, ob, box; float high; std::vector<V3> was; };
    Slide door, secret; std::vector<size_t> coffee;
    std::vector<u8> glow; std::vector<float> ground, room;   // for each cell: the light, how high the floor is, and how far it is to the next thing in the way
    std::atomic<int> done{ 0 }; const int all = RT_ALL + 3;

    struct Lamp { float x, y, k; }; static constexpr int LAMPS = 12;
    static const Lamp& lamp(int i) { static const Lamp L[LAMPS] = { { 4, 4, 1 }, { 11, 5, 1 }, { 18, 4, 0 }, { 24, 5, 1 }, { 4, 11, .8f }, { 26, 11, 1.1f }, { 4, 18, 0 }, { 11, 17, 1 }, { 17.5f, 18.5f, .8f }, { 27, 19, 1.2f }, { 22, 11.5f, 0 }, { 14.8f, -1, .35f } }; return L[i]; }

    // ---- building
    void slabFloor(float x0, float y0, float x1, float y1, float z, int t, float size) {   // in pieces, so that every piece gets a good map of light
        boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, z - 1, z, 1, 0 });
        const int n = std::max(1, (int)ceilf((x1 - x0) / 8)), m = std::max(1, (int)ceilf((y1 - y0) / 8)); const float a = (x1 - x0) / n, b = (y1 - y0) / m;
        for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) quad({ x0 + i * a, y0 + j * b, z }, { a, 0, 0 }, { 0, b, 0 }, t, a / size, b / size);
    }
    void wallFace(V2 a, V2 b, float z0 = 0, float z1 = RZ) {  // seen from inside: a is on the left
        const V3 u = { b.x - a.x, b.y - a.y, 0 }; const float l = len(u), R = 1.2f; auto up = [&](float z) { return V3{ a.x, a.y, z }; };
        if (z0 < R) { quad(up(z0), u, { 0, 0, R - z0 }, RT_PANEL, l / 1.2f, 1); z0 = R; } quad(up(z0), u, { 0, 0, z1 - z0 }, RT_PAPER, l / 1.8f, (z1 - z0) / 1.8f);
    }
    void thick(float x0, float y0, float x1, float y1) { boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, -1, RZ + 1, 1, 0 }); solid(x0, y0, x1, y1, 9); }
    void carton(float x, float y, float z, float a, float b, float h, float turn, int side) { box(x - a / 2, y - b / 2, z, x + a / 2, y + b / 2, z + h, RT_CARD, std::max(a, b), side, RT_CARDFRONT, 1, turn); if (z == 0) solid(x - a / 2, y - b / 2, x + a / 2, y + b / 2, h, turn); }
    void hang(V2 a, V2 b, float z, float h, int t) { quad({ a.x, a.y, z }, { b.x - a.x, b.y - a.y, 0 }, { 0, 0, h }, t, 1, 1); }   // flat on a wall, a on the left
    Slide slide(size_t q0, float x0, float y0, float x1, float y1, float h) { Slide s; s.quad0 = q0; s.quad1 = quads.size(); s.ob = obs.size(); solid(x0, y0, x1, y1, 9); s.box = boxes.size(); s.high = h; boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, 0, h, 1, 0 }); for (size_t i = q0; i < s.quad1; i++) s.was.push_back(quads[i].o); return s; }

    void build() {
        eyeTop = 9; lid = RT_METAL;
        // the floor goes around the coffee
        slabFloor(0, 0, RX, PY0, 0, RT_CARPET, 1.6f); slabFloor(0, PY0, PX0, PY1, 0, RT_CARPET, 1.6f); slabFloor(PX1, PY0, RX, PY1, 0, RT_CARPET, 1.6f); slabFloor(0, PY1, RX, RY, 0, RT_CARPET, 1.6f);
        slabFloor(PX0, PY0, PX1, PY1, DEEP, RT_POOL, 1); const float s = -DEEP; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { coffee.push_back(quads.size()); quad({ PX0 + i * 3.f, PY0 + j * 2.5f, -.16f }, { 3, 0, 0 }, { 0, 2.5f, 0 }, RT_COFFEE, 1.5f, 1.25f, true); }
        quad({ PX0, PY1, DEEP }, { PX1 - PX0, 0, 0 }, { 0, 0, s }, RT_POOL, 6, s); quad({ PX1, PY0, DEEP }, { PX0 - PX1, 0, 0 }, { 0, 0, s }, RT_POOL, 6, s); quad({ PX0, PY0, DEEP }, { 0, PY1 - PY0, 0 }, { 0, 0, s }, RT_POOL, 5, s); quad({ PX1, PY1, DEEP }, { 0, PY0 - PY1, 0 }, { 0, 0, s }, RT_POOL, 5, s);
        box(14.4f, 9.9f, DEEP, 15.6f, 11.1f, .02f, RT_STAGE, 1.2f); solid(14.4f, 9.9f, 15.6f, 11.1f, .02f); box(11.6f, 10.25f, .0f, 14.55f, 10.75f, .06f, RT_PLANK, .5f); solid(11.6f, 10.25f, 14.55f, 10.75f, .06f);   // an island, and a plank to it
        // the ceiling
        boxes.push_back({ RX / 2, RY / 2, RX / 2 + 2, RY / 2 + 3, RZ, RZ + 1, 1, 0 }); for (int j = 0; j < 3; j++) for (int i = 0; i < 4; i++) quad({ i * 7.5f, (j + 1) * RY / 3, RZ }, { 7.5f, 0, 0 }, { 0, -RY / 3, 0 }, RT_CEIL, 3, 3);
        for (int i = 0; i < LAMPS - 1; i++) { const Lamp& l = lamp(i); box(l.x - .7f, l.y - .7f, RZ - .08f, l.x + .7f, l.y + .7f, RZ, RT_METAL, 1.4f); boxes.pop_back(); HvQuad& q = quads.back(); q.tex = l.k > 0 ? RT_LAMP : RT_LAMPOFF; q.su = q.sv = 1; q.glow = l.k > 0; }
        // the walls. The south one has a closet behind it, the east one the way out
        const float d = DOOR_H, e = SECRET_H, deep = 1.7f; wallFace({ 0, RY }, { RX, RY }); wallFace({ 0, 0 }, { 0, RY }); thick(-1, RY, RX + 1, RY + 1); thick(-1, -1, 0, RY + 1);
        wallFace({ RX, 0 }, { SECRET_X1, 0 }); wallFace({ SECRET_X0, 0 }, { 0, 0 }); wallFace({ SECRET_X1, 0 }, { SECRET_X0, 0 }, e); thick(SECRET_X1, -3, RX + 1, 0); thick(-1, -3, SECRET_X0, 0);
        wallFace({ RX, RY }, { RX, DOOR_Y1 }); wallFace({ RX, DOOR_Y0 }, { RX, 0 }); wallFace({ RX, DOOR_Y1 }, { RX, DOOR_Y0 }, d); thick(RX, DOOR_Y1, RX + 3, RY + 1); thick(RX, -1, RX + 3, DOOR_Y0);
        auto over = [&](float x0, float y0, float x1, float y1, float z) { boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, z, RZ, 1, 0 }); quad({ x0, y1, z }, { x1 - x0, 0, 0 }, { 0, y0 - y1, 0 }, RT_STAGE, 1, 1); };
        // the way out: a short passage, a door in it, and behind it nothing
        slabFloor(RX, DOOR_Y0, RX + deep, DOOR_Y1, 0, RT_METAL, 1); over(RX, DOOR_Y0, RX + deep, DOOR_Y1, d); quad({ RX, DOOR_Y1, 0 }, { deep, 0, 0 }, { 0, 0, d }, RT_METAL, 1.7f, 2.4f); quad({ RX + deep, DOOR_Y0, 0 }, { -deep, 0, 0 }, { 0, 0, d }, RT_METAL, 1.7f, 2.4f);
        quad({ RX + deep, DOOR_Y1, 0 }, { 0, DOOR_Y0 - DOOR_Y1, 0 }, { 0, 0, d }, RT_BLACK, 1, 1, true); thick(RX + deep, DOOR_Y0 - 1, RX + 3, DOOR_Y1 + 1);
        size_t q0 = quads.size(); quad({ RX + .5f, DOOR_Y1, 0 }, { 0, DOOR_Y0 - DOOR_Y1, 0 }, { 0, 0, d }, RT_DOOR, 1, 1); quad({ RX + .5f, DOOR_Y0, 0 }, { .12f, 0, 0 }, { 0, DOOR_Y1 - DOOR_Y0, 0 }, RT_BLACK, 1, 1); quads.back().n = quads.back().n * -1.f; door = slide(q0, RX + .5f, DOOR_Y0, RX + .62f, DOOR_Y1, d);
        for (float y : { DOOR_Y0 - .16f, DOOR_Y1 }) box(RX - .10f, y, 0, RX, y + .16f, d, RT_METAL, .8f); box(RX - .10f, DOOR_Y0 - .16f, d, RX, DOOR_Y1 + .16f, d + .16f, RT_METAL, .8f);
        box(RX - .16f, 10.45f, 2.72f, RX, 11.55f, 3.22f, RT_METAL, 1); quad({ RX - .165f, 11.55f, 2.72f }, { 0, -1.1f, 0 }, { 0, 0, .5f }, RT_EXIT, 1, 1, true);
        // the closet. The painting stands back a little, which is all one gets as a hint
        const float cy = -2.3f; slabFloor(SECRET_X0, cy, SECRET_X1, 0, 0, RT_PARQUET, 1.2f); box(14.5f, -1.4f, e - .05f, 15.1f, -.8f, e, RT_METAL, 1); boxes.pop_back(); quads.back().tex = RT_LAMP; quads.back().glow = true;
        over(SECRET_X0, cy, SECRET_X1, 0, e); quad({ SECRET_X0, cy, 0 }, { 0, -cy, 0 }, { 0, 0, e }, RT_PANEL, 2, 1); quad({ SECRET_X1, 0, 0 }, { 0, cy, 0 }, { 0, 0, e }, RT_PANEL, 2, 1); quad({ SECRET_X1, cy, 0 }, { SECRET_X0 - SECRET_X1, 0, 0 }, { 0, 0, e }, RT_PAPER, 1, 1.3f); thick(SECRET_X0 - 1, cy - 1, SECRET_X1 + 1, cy);
        q0 = quads.size(); quad({ SECRET_X1, -.10f, 0 }, { SECRET_X0 - SECRET_X1, 0, 0 }, { 0, 0, e }, RT_SECRET, 1, 1); secret = slide(q0, SECRET_X0, -.2f, SECRET_X1, -.10f, e);
        // the stage in the corner, with stairs
        box(22, 15.5f, 0, RX, RY, 1.2f, RT_STAGE, 1.2f); quads[quads.size() - 1].tex = RT_PARQUET; quads.back().su = 5; quads.back().sv = 4; solid(22, 15.5f, RX, RY, 1.2f);
        for (int i = 0; i < 3; i++) { const float x = 20.2f + i * .6f, h = .3f * (i + 1); box(x, 17.2f, 0, 22, 20.2f, h, RT_STAGE, 1.2f); quads.back().tex = RT_PARQUET; solid(x, 17.2f, 22, 20.2f, h); }
        // pillars, and what the last people left when they moved
        for (V2 p : { V2{ 7, 6.4f }, V2{ 7, 15.4f }, V2{ 21.6f, 7.2f }, V2{ 17.6f, 15.8f } }) { barrel(p.x, p.y, .55f, .30f, RZ - .25f, RT_PILLAR, 3); quads.pop_back(); box(p.x - .65f, p.y - .65f, 0, p.x + .65f, p.y + .65f, .30f, RT_STAGE, 1.3f); box(p.x - .65f, p.y - .65f, RZ - .25f, p.x + .65f, p.y + .65f, RZ, RT_STAGE, 1.3f); solid(p.x - .65f, p.y - .65f, p.x + .65f, p.y + .65f, 9); }
        carton(2.6f, 9.4f, 0, 1.2f, 1.2f, 1.1f, .1f, 0); carton(3.9f, 9.5f, 0, 1.0f, 1.0f, .9f, -.2f, 0); carton(2.7f, 9.45f, 1.1f, .9f, .9f, .8f, -.25f, 0); carton(10.5f, 3.2f, 0, 1.4f, 1.4f, 1.3f, .15f, 3); carton(11.8f, 3.6f, 0, .9f, .9f, .8f, -.3f, 3); carton(10.6f, 3.2f, 1.3f, 1, 1, .8f, .5f, 3);
        carton(24.6f, 2.6f, 0, 1.4f, 1.4f, 1.3f, -.1f, 3); carton(26.0f, 2.4f, 0, 1.1f, 1, 1, .2f, 2); carton(24.6f, 2.6f, 1.3f, 1, 1, .9f, .3f, 3); carton(12.6f, 18.6f, 0, 1.4f, 1.4f, 1.3f, .2f, 0); carton(13.9f, 18.8f, 0, 1, 1, .9f, -.15f, 0); carton(20.4f, 10.2f, 0, 1.1f, 1.1f, 1.0f, .35f, 3); carton(1.0f, 21.0f, 0, 1.2f, 1.2f, 1.1f, 0, 0); carton(29.1f, 7.9f, 0, 1.1f, 1.1f, 1.0f, .1f, 3);
        // on the walls. The landlord looks at you
        const float o = .015f; hang({ o, 1.9f }, { o, 3.1f }, 1.5f, 1.1f, RT_MAP); hang({ 9.6f, RY - o }, { 11.4f, RY - o }, 1.7f, 1.5f, RT_ART1); hang({ 18.2f, RY - o }, { 19.4f, RY - o }, 1.7f, 1.5f, RT_ART2); hang({ o, 14.2f }, { o, 15.9f }, 1.7f, 1.4f, RT_ART3); hang({ 21.4f, o }, { 19.8f, o }, 1.7f, 1.4f, RT_ART1); hang({ 7.4f, o }, { 6.2f, o }, 1.7f, 1.5f, RT_ART2); hang({ RX - o, 5.9f }, { RX - o, 4.3f }, 1.7f, 1.4f, RT_ART3);
        for (float x : { 4.0f, 13.5f }) hang({ x, RY - o }, { x + .14f, RY - o }, .32f, .2f, RT_OUTLET); hang({ RX - o, 8.94f }, { RX - o, 8.8f }, .32f, .2f, RT_OUTLET);
    }

    // ---- light
    float lit(V3 p, V3 n, u32 seed) const {
        p = p + n * .01f; float o = 0, sum = 0;
        for (int l = 0; l < LAMPS; l++) {
            const Lamp& L = lamp(l); if (L.k <= 0) continue; const bool closet = l == LAMPS - 1; if (closet != (p.y < -.12f)) continue; const float top = closet ? SECRET_H - .05f : RZ - .1f;
            for (int i = 0; i < 4; i++) {
                const V3 d = V3{ L.x + ((i & 1) + hashf(i, seed, 1) - 1) * .7f, L.y + ((i >> 1) + hashf(i, seed, 2) - 1) * .7f, top } - p; const float r = len(d); const V3 e = d * (1 / r); const float c = dot(n, e); if (c <= 0 || e.z <= 0) continue;
                if (far_(p, e, r) >= r - 1e-3f) o += L.k * c * (.3f + .7f * e.z) * 1.15f / (.4f + .055f * r * r) / 4;
            }
        }
        const int N = 12; const V3 a = norm(fabsf(n.z) > .5f ? hvCross(n, { 1, 0, 0 }) : hvCross(n, { 0, 0, 1 })), b = hvCross(n, a); const float turn = (seed & 1023) / 1023.f;
        for (int i = 0; i < N; i++) { const float r = sqrtf((i + .5f) / N), w = i * 2.39996f + turn * TAU; const V3 d = a * (r * cosf(w)) + b * (r * sinf(w)) + n * sqrtf(1 - r * r); sum += sqrtf(sat(far_(p, d, 2) / 2)); }   // corners are darker
        return o + .30f * sum / N;
    }

    // ---- the grid
    static int cell(float x, float y) { return clampv((int)((y - OY) / CELL), 0, GY - 1) * GX + clampv((int)((x - OX) / CELL), 0, GX - 1); }
    static V2 mid(int c) { return { OX + (c % GX + .5f) * CELL, OY + (c / GX + .5f) * CELL }; }
    static bool wet(float x, float y) { return x > PX0 && x < PX1 && y > PY0 && y < PY1; }
    // how high the floor is for somebody whose feet are at z
    float floorAt(float x, float y, float z) const { float g = wet(x, y) ? DEEP : 0; V2 n; for (auto& b : obs) if (b.top <= z + RSTEP && b.top > g && hvObDist(b, x, y, n) < .10f) g = b.top; return g; }
    void survey() {                                          // again whenever something opens
        ground.assign((size_t)GX * GY, 0); room.assign((size_t)GX * GY, 0);
        for (int i = 0; i < GX * GY; i++) { const V2 p = mid(i); float g = wet(p.x, p.y) ? DEEP : 0, d = 9; V2 n; for (auto& b : obs) if (b.top < 1.25f && hvObDist(b, p.x, p.y, n) < 0) g = std::max(g, b.top); for (auto& b : obs) if (b.top > g + RSTEP) d = std::min(d, hvObDist(b, p.x, p.y, n)); ground[i] = g; room[i] = d; }
        // from below nobody gets onto the stage except by the stairs, so its edge counts as a wall for whoever is lower. That is what `room` says already
    }
    int light(float x, float y) const { return glow[cell(x, y)]; }
    void open(Slide& s, float how) {                         // how: 0 is closed, 1 is open
        for (size_t i = s.quad0; i < s.quad1; i++) quads[i].o = s.was[i - s.quad0] + V3{ 0, 0, how * (s.high - .02f) };
        boxes[s.box].z0 = how * s.high; const float top = how > .75f ? -9.f : 9.f; if (obs[s.ob].top != top) { obs[s.ob].top = top; survey(); }
    }
    void make(const RmWords& W) {
        tex.resize(RT_ALL); for (int t = 0; t < RT_ALL; t++) { tex[t].make([&](float u, float v) { return rmPaint(t, u, v, W); }, t == RT_BLACK ? 3 : t == RT_LAMP || t == RT_LAMPOFF ? 5 : 7); ++done; }
        build(); survey(); ++done; bake([this](V3 p, V3 n, u32 s) { return lit(p, n, s); }, .22f, 160); ++done;
        glow.assign((size_t)GX * GY, 0); pRows(GY, [&](int y) { for (int x = 0; x < GX; x++) { const int c = y * GX + x; const V2 p = mid(c); glow[c] = std::max<u8>(34, pack(lit({ p.x, p.y, ground[c] + .5f }, { 0, 0, 1 }, hash2(x, y, 7)))); } }); ++done;
    }
};
