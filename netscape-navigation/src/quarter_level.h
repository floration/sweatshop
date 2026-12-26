// quarter_level.h - the part of the Blue Mesa Research Facility that Dr. Pruitt still uses: the tram, the lobby, two corridors, his office.
// Meters. x goes east, y north, z up. The tram comes from the west and stops at x = 0.
//
//   y 27  +--------------+           office, he sits at (5.4, 24) and looks south, through the window
//   y 22  |corridor B    |
//   y 20  +--+-----------+
//         |A |   10 m
//   y 10  +--+
//         |lobby|  y 5.6
//         |platform| y 2.4
//   ======== tram ========  y 0
#pragma once
#include "quarter_people.h"

enum { QX_FLOOR, QX_WALL, QX_CEIL, QX_LAMP, QX_METAL, QX_HAZARD, QX_ROCK, QX_TRACK, QX_DOOR, QX_SHUT, QX_WOOD, QX_LOGO, QX_SAFE, QX_POSTER1 = QX_SAFE + QL_DAYS, QX_POSTER2, QX_OFFICES, QX_VENDING, QX_SCREEN, QX_GOO, QX_BARREL,
    QX_BLACK, QX_BURNT, QX_CABINET, QX_CARPET, QX_SEAT, QX_PIPE, QX_BOARD, QX_PLAIN, QX_CRATE, QX_GRATE, QX_LAMBDA, QX_HEAL, QX_POWER, QX_ALL };   // PLAIN: the upper part of WALL, for above doors

struct QlSigns {                                             // words for the walls
    HvWord blue, mesa, level, days, no[QL_DAYS], lift, knees, eyes, have, offices, soup, sector, name;
    QlSigns() {
        Face &big = face(TF_IMPACT, 64), &mid = face(TF_IMPACT, 40), &ar = face(TF_ARIAL, 28, true); blue = rmWord(big, "BLUE MESA"); mesa = rmWord(ar, "RESEARCH FACILITY"); level = rmWord(big, "C"); days = rmWord(ar, "DAYS WITHOUT INCIDENT"); sector = rmWord(ar, "SECTOR E");
        static const char* const N[QL_DAYS] = { "3", "4", "5", "0", "?" }; for (int i = 0; i < QL_DAYS; i++) no[i] = rmWord(big, N[i]);
        lift = rmWord(mid, "LIFT WITH"); knees = rmWord(mid, "SOMEBODY ELSE"); eyes = rmWord(mid, "SAFETY GOGGLES"); have = rmWord(mid, "ARE NOT A HAT"); offices = rmWord(mid, "OFFICES"); soup = rmWord(big, "SOUP"); name = rmWord(ar, "DR. E. PRUITT");
    }
};
static C4 qxGrime(C4 c, float u, float v, int s, float k = .35f) { return mulc(c, 1 - k * smooth(.45f, .8f, pfbm(u * 4, v * 4, 4, 4, s, 4))); }
// poured concrete with long seams, holes from the molds, and brown water that has been running down for 40 years. 2.7 m wide and high
static C4 qxConcrete(float u, float v, float n) {
    C4 c = mixc(hex(0x8C8068), hex(0xAC9C80), .2f + .8f * pfbm(u * 6, v * 6, 6, 6, 545, 4)); const float b = fractf(v * 4 + .25f), a = fractf(u * 2 + .5f * ((int)(v * 4 + .25f) & 1)); const float run = smooth(.52f, .74f, pfbm(u * 14, v * 1.5f, 14, 1 << 12, 546, 3)); c = mixc(c, hex(0x54402C), .60f * run);
    if (std::min(b, 1 - b) < .035f || std::min(a, 1 - a) < .008f) c = mulc(c, .58f); else if (b < .075f) c = mulc(c, 1.14f); if (hypotf(std::min(a, 1 - a) - .09f, (fabsf(b - .5f) - .22f) * .5f) < .012f) c = mulc(c, .5f); return mulc(c, .90f + .16f * n);
}
static C4 qxPaint(int t, float u, float v, const QlSigns& W) {
    const float e = hvEdge(u, v), n = hvNoise(u, v, 48, 520 + t);
    if (t >= QX_SAFE && t < QX_SAFE + QL_DAYS) { if (e < .03f) return hex(0x205030); if (v > .72f) return rmInk(W.days, u, v, .06f, .76f, .94f, .93f) ? hex(0xF8F8F0) : hex(0x187838); return rmInk(W.no[t - QX_SAFE], u, v, .32f, .05f, .68f, .70f) ? hex(t == QX_SAFE + 3 ? 0xD02018 : 0x202020) : hex(0xF0F0E0); }
    switch (t) {
    case QX_FLOOR: { const float a = u * 4, b = v * 4; const bool odd = ((int)a + (int)b) & 1; C4 c = mulc(hex(odd ? 0xA8A898 : 0x8C9488), .88f + .18f * n); if (hvEdge(fractf(a), fractf(b)) < .02f) c = mulc(c, .6f); return qxGrime(c, u, v, 521); }
    case QX_WALL: {                                          // steel panels with rivets below, two colored lines to follow, concrete above. The picture is 2.7 m high
        if (v > .40f) return qxConcrete(u, v, n); if (v < .035f) return mulc(hex(0x24282C), .8f + .3f * n); if (v > .385f) return mulc(hex(0x30343C), .9f); if (v > .352f) return mulc(hex(0xC87C20), .8f + .3f * n); if (v > .320f) return mulc(hex(0x284C94), .8f + .3f * n);
        C4 c = mulc(mixc(hex(0x3C4858), hex(0x586474), pfbm(u * 6, v * 6, 6, 6, 547, 4)), .85f + .25f * n); const float a = fractf(u * 3), e = std::min(std::min(a, 1 - a) / 3, std::min(v - .035f, .320f - v)); if (e < .008f) return mulc(c, .45f); if (e < .016f) c = mulc(c, 1.3f); if (hypotf(std::min(a, 1 - a) / 3 - .032f, fractf((v - .035f) / .095f) * .095f - .0475f) < .009f) c = mulc(c, 1.5f);
        return mixc(c, hex(0x5C3820), .65f * smooth(.55f, .75f, pfbm(u * 9, v * 5, 9, 1 << 12, 548, 4))); }
    case QX_PLAIN: return qxConcrete(u, v, n);
    case QX_GRATE: {                                         // one walks on it and sees through it
        const float a = fractf(u * 10), b = fractf(v * 10); C4 c = mulc(mixc(hex(0x6C5038), hex(0x94846C), pfbm(u * 5, v * 5, 5, 5, 549, 4)), .8f + .3f * n); if (e < .03f) return mulc(c, e < .008f ? .4f : .75f); if (a > .24f && b > .24f) return hex(0x0C1010); return a < .07f || b < .07f ? mulc(c, 1.35f) : c; }
    case QX_LAMBDA: { const int s = qlLambda(u * 2.3f - 1.15f, v * 2.3f - 1.15f); C4 c = s ? hex(0xE88818) : hex(0x2C3440); if (e < .02f) c = hex(0x181C20); return qxGrime(mulc(c, .85f + .25f * n), u, v, 550, .5f); }
    case QX_HEAL: case QX_POWER: {                           // the boxes on the wall. One is for the knees, one for the suit
        const bool heal = t == QX_HEAL; C4 c = mulc(heal ? hex(0xC8C8C0) : hex(0x98703C), .85f + .2f * n); if (e < .05f) return mulc(c, .45f); if (e < .08f) return mulc(c, 1.2f); if (v > .56f && v < .88f && u > .18f && u < .82f) { if (heal) { const float a = fabsf(u - .5f), b = fabsf(v - .72f) * 1.5f; c = std::min(a, b) < .055f && std::max(a, b) < .18f ? hex(0xF03020) : hex(0x203038); } else { const float q = fabsf(fractf(u * 6) - .5f); c = v < .60f || v > .84f || q > .32f ? hex(0x282018) : mixc(hex(0xFFE080), hex(0xF08010), q * 3); } }
        if (v > .14f && v < .44f && fabsf(u - .5f) < .24f) { c = hex(0x24282C); if (hypotf(u - .5f, (v - .29f) * 1.5f) < .13f) c = heal ? hex(0x40A0D8) : hex(0xE89020); if (hypotf(u - .46f, (v - .33f) * 1.5f) < .035f) c = hex(0xFFFFFF); } return c; }
    case QX_CEIL: { const float q = hvEdge(fractf(u * 2), fractf(v * 2)); if (q < .02f) return hex(0x707478); C4 c = mulc(hex(0xC0C0B8), .9f + .1f * n); if (hvNoise(u, v, 64, 523) > .80f) c = mulc(c, .72f); return c; }
    case QX_LAMP: { const float a = fabsf(fractf(u * 2) - .5f); return e < .05f ? hex(0x909490) : mixc(hex(0xFFFFFF), hex(0xC0D8D8), smooth(.15f, .5f, a)); }
    case QX_METAL: { const float a = u * 8, b = v * 8, k = fractf(a), l = fractf(b); C4 c = mulc(hex(0x6C7478), .85f + .25f * n); const bool x = ((int)a + (int)b) & 1; if (x ? fabsf(k - l) < .16f && fabsf(k - .5f) < .3f : fabsf(k + l - 1) < .16f && fabsf(k - .5f) < .3f) c = mulc(c, 1.4f); return qxGrime(c, u, v, 524); }
    case QX_HAZARD: return qxGrime(fractf((u + v) * 4) < .5f ? hex(0xE0A818) : hex(0x202020), u, v, 525);
    case QX_ROCK: { const float a = pfbm(u * 5, v * 5, 5, 5, 526, 5), b = fabsf(pfbm(u * 3, v * 3, 3, 3, 530, 4) - .5f); C4 c = mixc(hex(0x4C3420), hex(0xB88454), a * 1.3f - .15f); if (fractf(v * 3 + .2f * a) < .08f) c = mulc(c, .7f); return b < .010f ? mulc(c, .74f) : c; }
    case QX_TRACK: { C4 c = mulc(hex(0x5C5850), .7f + .4f * n); if (fractf(u * 4) < .3f) c = mulc(hex(0x4C3828), .8f + .3f * n); for (float y : { .30f, .70f }) if (fabsf(v - y) < .025f) c = hex(0xA8ACB0); if (fabsf(v - .5f) < .03f) c = hex(0x383C40); return c; }
    case QX_DOOR: { C4 c = mulc(mixc(hex(0x587890), hex(0x7898A8), .5f + .4f * (n - .5f)), v < .12f ? .7f : 1); if (e < .03f) return hex(0x283038); if (v > .60f && v < .82f && u > .18f && u < .82f) { c = v > .62f && v < .80f && u > .21f && u < .79f ? mixc(hex(0x182830), hex(0x385868), fractf(u * 2 + v)) : hex(0x202428); } if (fabsf(u - .5f) < .008f) c = hex(0x182028); if (v > .40f && v < .52f && rmInk(W.sector, u, v, .12f, .42f, .88f, .50f)) c = hex(0xF0E8D0); return c; }
    case QX_SHUT: { C4 c = mulc(hex(0x988058), .9f + .15f * n); if (e < .03f) return hex(0x403828); if (hypotf((u - .86f) * .45f, v - .46f) < .022f) return hex(0xE0D8C0); if (v > .62f && v < .84f && u > .30f && u < .70f) c = u > .33f && u < .67f && v > .635f && v < .825f ? hex(0x202820) : hex(0x504830); return qxGrime(c, u, v, 527); }
    case QX_WOOD: return hvWood(v, u, 0x6C4424, 0xA87440, 528);
    case QX_LOGO: {                                          // a flat mountain in the evening
        C4 c = mulc(hex(0x343C48), .85f + .25f * n); if (e < .02f) return hex(0x181C20); const float x = fabsf(u - .5f) * 1.33f, y = v - .66f, r = hypotf(x, y); if (r < .285f) { c = hex(0xE8E0CC); if (r < .255f) { const float top = x < .10f ? .07f : x < .125f ? .07f - (x - .10f) * 5 : -.055f - (x - .125f) * .55f; c = y < top ? hex(0x18243C) : mixc(hex(0xE8A050), hex(0x3C68A8), smooth(-.02f, .22f, y)); if (y < top && y > top - .016f) c = hex(0xF0C080); if (y < -.13f) c = fabsf(y + .155f) < .008f ? hex(0xE8E0CC) : hex(0x3C68A8); } }
        if (rmInk(W.blue, u, v, .16f, .13f, .84f, .34f)) c = hex(0xE8E0CC); if (rmInk(W.mesa, u, v, .22f, .045f, .78f, .115f)) c = hex(0xC89048); return qxGrime(c, u, v, 551, .25f); }
    case QX_POSTER1: { if (e < .02f) return hex(0x303030); C4 c = hex(0xF0D868); if (v > .32f && v < .90f) { const float a = hypotf(u - .38f, (v - .78f)); if (a < .055f || (fabsf(u - .38f - .10f * sat((.74f - v) * 4)) < .045f && v > .56f && v < .73f) || (fabsf(u - .42f) < .035f && v > .38f && v < .57f)) c = hex(0x202020); if (u > .56f && u < .80f && v > .38f && v < .56f) c = hex(0xB06828); } if (rmInk(W.lift, u, v, .10f, .17f, .90f, .29f) || rmInk(W.knees, u, v, .08f, .04f, .92f, .16f)) c = hex(0xB02018); return c; }
    case QX_POSTER2: { if (e < .02f) return hex(0x303030); C4 c = hex(0x3870A8); for (float x : { .33f, .67f }) { const float a = hypotf(u - x, (v - .62f) * 1.2f); if (a < .15f) c = a < .12f ? mixc(hex(0xC0F0E0), hex(0x60A890), fractf(u * 3 + v * 3)) : hex(0xF0F0F0); } if (fabsf(v - .64f) < .025f && (fabsf(u - .5f) < .03f || fabsf(u - .5f) > .32f)) c = hex(0xF0F0F0); if (rmInk(W.eyes, u, v, .06f, .22f, .94f, .34f) || rmInk(W.have, u, v, .06f, .08f, .94f, .20f)) c = hex(0xF8F0D0); return c; }
    case QX_OFFICES: { if (e < .05f) return hex(0xF0F0F0); C4 c = hex(0x2850A0); if (rmInk(W.offices, u, v, .06f, .20f, .70f, .84f)) c = hex(0xFFFFFF); const float a = u - .76f, b = fabsf(v - .5f); if (a > 0 && a < .18f && ((a < .09f && b < .12f) || (a >= .09f && b < (.18f - a) * 3.4f))) c = hex(0xFFFFFF); return c; }
    case QX_VENDING: { if (e < .02f) return hex(0x401010); C4 c = hex(0xB82820); if (v > .74f) return rmInk(W.soup, u, v, .14f, .77f, .86f, .95f) ? hex(0xFFF0C0) : c; if (u < .70f && u > .06f && v > .22f && v < .72f) { const float a = fractf((u - .06f) / .16f), b = fractf((v - .22f) / .125f); c = hex(0x303840); if (a > .2f && a < .8f && b > .1f && b < .8f) { static const u32 T[] = { 0xE0C040, 0xC03030, 0x40A050, 0xE08030 }; c = b > .35f && b < .6f ? hex(0xF0F0E0) : hex(T[((int)((u - .06f) / .16f) + (int)((v - .22f) / .125f)) & 3]); } } if (u > .76f && u < .92f && v > .40f && v < .60f) c = fractf(u * 18) > .4f && fractf(v * 15) > .4f ? hex(0xE8E8E0) : hex(0x202020); if (v > .06f && v < .16f && u > .1f && u < .66f) c = hex(0x181818); return c; }
    case QX_SCREEN: { if (e < .06f) return hex(0x303030); const float row = fractf(v * 11); C4 c = hex(0x041408); if (row > .35f && row < .75f && fractf(u * 23 + (int)(v * 11) * .37f) > .3f && u < .3f + .6f * hashf((int)(v * 11), 3, 529)) c = hex(0x40F070); return c; }
    case QX_GOO: { const float a = pfbm(u * 4, v * 4, 4, 4, 531, 4); C4 c = mixc(hex(0x20340C), hex(0x708C28), smooth(.3f, .72f, a)); return a > .68f ? hex(0xB4D850) : c; }
    case QX_BARREL: { C4 c = mulc(hex(0xC8A020), .8f + .3f * n); if (fabsf(v - .33f) < .02f || fabsf(v - .67f) < .02f || v < .03f || v > .97f) c = mulc(c, .5f); if (hypotf(fractf(u * 3) - .5f, (v - .5f) * 1.4f) < .22f) c = hex(0x202020); return c; }
    case QX_BLACK: return hex(0);
    case QX_BURNT: { C4 c = qxPaint(QX_WALL, u, v, W); const float d = hypotf(u - .5f, (v - .48f) * 1.1f) + .22f * (pfbm(u * 6, v * 6, 6, 6, 533, 4) - .5f); c = mixc(hex(0x080604), c, smooth(.16f, .46f, d)); if (d < .13f) c = mixc(hex(0x40FF60), hex(0x0C2810), smooth(.0f, .13f, d)); return c; }
    case QX_CABINET: { const float b = fractf(v * 3); C4 c = mulc(hex(0x788478), .9f + .1f * n); if (std::min(b, 1 - b) < .04f || std::min(u, 1 - u) < .04f) c = mulc(c, .5f); if (fabsf(u - .5f) < .12f && fabsf(b - .45f) < .04f) c = hex(0xD8D8D0); if (fabsf(u - .5f) < .16f && b > .62f && b < .82f) c = hex(0xF0ECD8); return c; }
    case QX_CARPET: return qxGrime(mulc(mixc(hex(0x485468), hex(0x606C80), n), .9f + .2f * hvNoise(u, v, 64, 532)), u, v, 534);
    case QX_SEAT: return mulc(hex(0x9C4028), fractf(u * 5) < .06f ? .6f : .9f + .15f * n);
    case QX_PIPE: { const float a = sinf(sat(v) * PI_); C4 c = mulc(hex(0xB06830), .35f + .75f * a); if (fractf(u * 2) < .06f) c = mulc(c, .5f); return c; }
    case QX_BOARD: { if (e < .03f) return hex(0x986838); C4 c = hex(0xC09860); static const float P[][5] = { { .08f, .55f, .24f, .30f, 0 }, { .36f, .60f, .20f, .28f, 1 }, { .62f, .50f, .28f, .36f, 0 }, { .12f, .12f, .30f, .32f, 1 }, { .50f, .12f, .22f, .26f, 0 }, { .76f, .14f, .16f, .24f, 1 } }; for (auto& q : P) if (u > q[0] && u < q[0] + q[2] && v > q[1] && v < q[1] + q[3]) { c = q[4] ? hex(0xF0E880) : hex(0xF4F4EC); if (fractf(v * 26) < .35f && u > q[0] + .03f && u < q[0] + q[2] - .04f) c = mulc(c, .6f); if (hypotf(u - q[0] - q[2] / 2, v - q[1] - q[3] + .02f) < .013f) c = hex(0xD02020); } return mulc(c, .92f + .1f * n); }
    default: {                                               // a crate: pale boards in a dark frame with bolts
        if (e < .13f) { C4 c = mulc(mixc(hex(0x3C3834), hex(0x5C5448), n), e > .115f || e < .012f ? .5f : 1.f); if (hypotf(std::min(u, 1 - u) - .065f, std::min(v, 1 - v) - .065f) < .022f) c = hex(0x9C9484); return c; }
        const float b = fractf(v * 5); C4 c = mulc(hvWood(v, u, 0x80582C, 0xBC9058, 535), b < .06f ? .4f : b < .12f ? 1.15f : 1.f); return qxGrime(c, u, v, 552, .45f); }
    }
}

struct QlLevel : QuadWorld {
    static constexpr float TRAM_FROM = -53, HALF = 1.2f, SIT_X = 5.4f, SIT_Y = 24.0f, EYE_UP = 1.50f, EYE_SIT = 1.18f, HEAL_Y = 12.9f, POWER_Y = 17.7f;   // HEAL, POWER: the boxes on the east wall of corridor A
    struct Lamp { float x, y, z, k; }; std::vector<Lamp> lamps; struct Hole { char side; float a, b, z0, z1; };   // side: n, s, e or w; from a to b along the wall
    struct Slide { size_t q0, q1, ob; float x, y, how = 0; V3 way; std::vector<V3> was; }; std::vector<Slide> doors;
    size_t tram0 = 0, tram1 = 0, tramOb0 = 0, tramOb1 = 0; std::vector<V3> tramWas; std::vector<size_t> safe, burnt, lampQuads; std::atomic<int> done{ 0 }; const int all = QX_ALL + 3;

    void block(float x0, float y0, float x1, float y1, float z0, float z1) { boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, z0, z1, 1, 0 }); if (z0 < 1.5f) solid(x0, y0, x1, y1, z1); }
    // the inside of one side of a room, with holes for doors and windows
    void side(char s, float x0, float y0, float x1, float y1, float z0, float z1, int t, float size, const std::vector<Hole>& holes) {
        const bool ns = s == 'n' || s == 's'; const float from = ns ? x0 : y0, to = ns ? x1 : y1, T = .2f;
        const int own = t;
        auto part = [&](float a, float b, float c, float d) {   // a to b along the wall, c to d up
            const int t = own == QX_WALL && c > z0 + .5f ? QX_PLAIN : own;
            if (b - a < .01f || d - c < .01f) return; const V3 up = { 0, 0, d - c }; const float su = (b - a) / size, sv = (d - c) / size; const int n = std::max(1, (int)ceilf((b - a) / 9));
            for (int i = 0; i < n; i++) { const float p = a + (b - a) * i / n, q = a + (b - a) * (i + 1) / n; if (s == 'n') quad({ p, y1, c }, { q - p, 0, 0 }, up, t, su / n, sv); if (s == 's') quad({ q, y0, c }, { p - q, 0, 0 }, up, t, su / n, sv); if (s == 'e') quad({ x1, q, c }, { 0, p - q, 0 }, up, t, su / n, sv); if (s == 'w') quad({ x0, p, c }, { 0, q - p, 0 }, up, t, su / n, sv); }
            if (s == 'n') block(a, y1, b, y1 + T, c, d); if (s == 's') block(a, y0 - T, b, y0, c, d); if (s == 'e') block(x1, a, x1 + T, b, c, d); if (s == 'w') block(x0 - T, a, x0, b, c, d);
        };
        float at = from; for (auto& h : holes) if (h.side == s) { part(at, h.a, z0, z1); part(h.a, h.b, z0, h.z0); part(h.a, h.b, h.z1, z1); at = h.b; } part(at, to, z0, z1);
    }
    void flat(float x0, float y0, float x1, float y1, float z, int t, float size, bool up) {
        const int n = std::max(1, (int)ceilf((x1 - x0) / 8)), m = std::max(1, (int)ceilf((y1 - y0) / 8)); const float a = (x1 - x0) / n, b = (y1 - y0) / m; boxes.push_back({ (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, up ? z - .3f : z, up ? z : z + .3f, 1, 0 });
        for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) { const float X = x0 + i * a, Y = y0 + j * b; if (up) quad({ X, Y, z }, { a, 0, 0 }, { 0, b, 0 }, t, a / size, b / size); else quad({ X, Y + b, z }, { a, 0, 0 }, { 0, -b, 0 }, t, a / size, b / size); }
    }
    void room(float x0, float y0, float x1, float y1, float z0, float z1, int wall, int floor_, int ceil_, float size, const std::vector<Hole>& holes) { for (char s : { 'n', 's', 'e', 'w' }) side(s, x0, y0, x1, y1, z0, z1, wall, size, holes); flat(x0, y0, x1, y1, z0, floor_, 2, true); flat(x0, y0, x1, y1, z1, ceil_, 1.8f, false); }
    // what one sees inside a hole through a wall that runs east to west: its floor, its ceiling, and two sides
    void through(float x0, float x1, float y0, float y1, float z0, float z1, int t) { quad({ x0, y0, z0 }, { x1 - x0, 0, 0 }, { 0, y1 - y0, 0 }, t, x1 - x0, .2f); quad({ x0, y1, z1 }, { x1 - x0, 0, 0 }, { 0, y0 - y1, 0 }, t, x1 - x0, .2f); quad({ x0, y0, z0 }, { 0, y1 - y0, 0 }, { 0, 0, z1 - z0 }, t, .2f, z1 - z0); quad({ x1, y1, z0 }, { 0, y0 - y1, 0 }, { 0, 0, z1 - z0 }, t, .2f, z1 - z0); }
    void lamp(float x, float y, float z, float hx, float hy, float k = 1) { lampQuads.push_back(quads.size()); quad({ x - hx, y + hy, z - .02f }, { 2 * hx, 0, 0 }, { 0, -2 * hy, 0 }, QX_LAMP, 1, 1, true); lamps.push_back({ x, y, z - .06f, k }); }
    void hang(V2 a, V2 b, float z, float h, int t, bool glow = false) { quad({ a.x, a.y, z }, { b.x - a.x, b.y - a.y, 0 }, { 0, 0, h }, t, 1, 1, glow); }
    void thing(float x0, float y0, float z0, float x1, float y1, float z1, int t, float size, int side_ = -1, int front = 0) { box(x0, y0, z0, x1, y1, z1, t, size, side_, front); if (z0 < 1) solid(x0, y0, x1, y1, z1); }
    void sliding(float x0, float x1, float y, float h) {     // a door that goes up, seen from both sides
        Slide d; d.q0 = quads.size(); quad({ x0, y, 0 }, { x1 - x0, 0, 0 }, { 0, 0, h }, QX_DOOR, 1, 1); quad({ x1, y + .06f, 0 }, { x0 - x1, 0, 0 }, { 0, 0, h }, QX_DOOR, 1, 1); d.q1 = quads.size(); d.ob = obs.size(); solid(x0, y, x1, y + .06f, 9); d.x = (x0 + x1) / 2; d.y = y; d.way = { 0, 0, h - .04f }; doors.push_back(d);
    }

    void build() {
        eyeTop = 1.7f; eyeLow = 1.0f; lid = QX_METAL;
        // the tunnel, and four caves beside it
        const float L = -58, R = 6, S = 2.2f, D = -.9f, H = 3.6f; std::vector<Hole> h; for (float x : { -50.f, -38.f, -26.f, -14.f }) h.push_back({ 'n', x - 3, x + 3, D, 2.9f }); h.push_back({ 'n', -2.6f, 2.6f, -.15f, 2.8f });
        room(L, -S, R, S, D, H, QX_ROCK, QX_TRACK, QX_ROCK, 3.2f, h); for (size_t i = 0; i < quads.size(); i++) if (quads[i].tex == QX_TRACK) { quads[i].su = 8 / 2.f; quads[i].sv = 1; }
        for (float x = -54; x < 4; x += 8) lamp(x, 0, H, .8f, .25f, x == -30 ? .0f : 1.1f);
        for (float x : { -44.f, -32.f, -20.f, -8.f }) { thing(x - .25f, -S, D, x + .25f, -S + .35f, H, QX_METAL, 1); thing(x - .25f, S - .35f, D, x + .25f, S, H, QX_METAL, 1); } hang({ -4.6f, S - .02f }, { -3.0f, S - .02f }, 1.2f, 1.0f, QX_OFFICES);
        quad({ R, -S + .2f, 2.6f }, { L - R, 0, 0 }, { 0, 0, .24f }, QX_PIPE, 40, 1);
        for (int i = 0; i < 4; i++) {
            const float x = -50.f + 12 * i, y = S + .2f, b = y + 4.2f; room(x - 3, y, x + 3, b, D, 2.9f, i & 1 ? QX_WALL : QX_ROCK, QX_METAL, QX_ROCK, 3.8f, { { 's', x - 3, x + 3, D, 2.9f } }); through(x - 3, x + 3, S, y, D, 2.9f, QX_METAL); lamp(x, y + 2, 2.9f, .5f, .5f, i == 2 ? .7f : 1.2f);
            if (i == 0) { thing(x - 2.2f, y + 1.2f, D, x + 2.2f, y + 3.4f, .1f, QX_METAL, 1); quad({ x - 2.0f, y + 1.4f, .11f }, { 4, 0, 0 }, { 0, 1.8f, 0 }, QX_GOO, 2, 1, true); for (float z : { .75f, 1.3f }) quad({ x - 3, b - .3f, z }, { 6, 0, 0 }, { 0, 0, .26f }, QX_PIPE, 4, 1); }   // the soup of level 2
            if (i == 1) { hang({ x - 1.6f, b - .02f }, { x + 1.6f, b - .02f }, -.1f, 2.4f, QX_LOGO); for (float q : { -2.4f, 2.4f }) barrel(x + q, y + 2.6f, .36f, D, .2f, QX_BARREL, 2); }
            if (i == 2) { for (int j = 0; j < 7; j++) { static const float B[7][3] = { { -2.1f, 1.2f, 0 }, { -1.2f, 1.5f, 0 }, { -.3f, 1.1f, 0 }, { -1.7f, 1.4f, 1 }, { -.8f, 1.3f, 1 }, { 1.4f, 2.4f, 0 }, { 2.2f, 1.8f, 0 } }; barrel(x + B[j][0], y + B[j][1], .38f, D + B[j][2] * 1.12f, D + (B[j][2] + 1) * 1.12f - .01f, QX_BARREL, 2); } thing(x + .4f, y + 3, D, x + 2, y + 4, .5f, QX_CRATE, 1.4f); }
            if (i == 3) { for (int j = 0; j < 3; j++) { const float a = x - 2.4f + j * 1.7f; thing(a, y + 2.4f, D, a + 1.3f, y + 3.2f, -.15f, QX_WOOD, 1.5f); box(a + .3f, y + 2.6f, -.15f, a + 1.0f, y + 3.1f, .42f, QX_CABINET, 1, 0, QX_SCREEN); } hang({ x - 2, b - .02f }, { x + 2, b - .02f }, .7f, 1.5f, QX_BOARD); }
        }
        // the ledge in front of the platform, and the platform
        box(-2.6f, HALF + .05f, -.16f, 2.6f, 2.4f, 0, QX_HAZARD, .8f); quads.back().tex = QX_METAL; quad({ -2.6f, HALF + .06f, .004f }, { 5.2f, 0, 0 }, { 0, .22f, 0 }, QX_HAZARD, 8, .35f); solid(-2.85f, HALF, -2.6f, S, 9); solid(2.6f, HALF, 2.85f, S, 9);
        room(-3, 2.4f, 3, 5.4f, 0, 3, QX_WALL, QX_GRATE, QX_CEIL, 3, { { 's', -2.6f, 2.6f, 0, 2.8f }, { 'n', -.75f, .75f, 0, 2.2f } }); through(-2.6f, 2.6f, 2.2f, 2.4f, 0, 2.8f, QX_METAL); lamp(-1.5f, 3.9f, 3, .6f, .3f); lamp(1.5f, 3.9f, 3, .6f, .3f);
        hang({ -2.8f, 5.38f }, { -1.2f, 5.38f }, 1.1f, 1.2f, QX_LOGO); safe.push_back(quads.size()); hang({ 1.2f, 5.38f }, { 2.7f, 5.38f }, 1.1f, 1.2f, QX_SAFE); through(-.75f, .75f, 5.4f, 5.6f, 0, 2.2f, QX_METAL); sliding(-.75f, .75f, 5.47f, 2.2f);
        // the lobby with the guard
        room(-3, 5.6f, 3, 9.6f, 0, 3, QX_WALL, QX_FLOOR, QX_CEIL, 3, { { 's', -.75f, .75f, 0, 2.2f }, { 'n', -.95f, .95f, 0, 2.4f } }); lamp(-1.5f, 7.6f, 3, .3f, .8f); lamp(1.5f, 7.6f, 3, .3f, .8f); through(-.95f, .95f, 9.6f, 9.8f, 0, 2.4f, QX_METAL);
        thing(-1.75f, 6.6f, 0, -1.25f, 8.4f, 1.02f, QX_WOOD, 1.4f); thing(-3, 8.2f, 0, -1.75f, 8.4f, 1.02f, QX_WOOD, 1.4f); box(-1.68f, 7.7f, 1.02f, -1.34f, 8.15f, 1.36f, QX_CABINET, 1, 3, QX_SCREEN); thing(2.0f, 6.0f, 0, 2.9f, 7.0f, 1.95f, QX_METAL, 1, 3, QX_VENDING); hang({ 2.98f, 8.9f }, { 2.98f, 7.7f }, 1.0f, 1.4f, QX_POSTER1); hang({ -2.9f, 9.58f }, { -1.3f, 9.58f }, 1.3f, .55f, QX_OFFICES);
        hang({ 1.35f, 9.58f }, { 2.45f, 9.58f }, 1.25f, 1.1f, QX_LAMBDA); auto crate = [&](float x, float y, float z, float s) { thing(x, y, z, x + s, y + s, z + s, QX_CRATE, s); };
        crate(2.15f, 4.55f, 0, .8f); crate(-2.95f, 5.65f, 0, .8f); crate(-2.80f, 5.72f, .8f, .6f); crate(1.6f, 20.03f, 0, .7f); crate(1.66f, 20.05f, .7f, .55f); crate(9.35f, 21.55f, 0, .6f);   // nobody knows what is in them
        for (float y : { 10.3f, 13.75f, 17.1f }) { box(-1.1f, y, 2.50f, 1.1f, y + .18f, 2.70f, QX_HAZARD, 1); for (float x : { -1.1f, 1.0f }) box(x, y, 0, x + .1f, y + .18f, 2.50f, QX_METAL, 1); } for (float x : { 3.35f, 7.75f }) { box(x, 20, 2.50f, x + .18f, 22.2f, 2.70f, QX_HAZARD, 1); box(x, 20, 0, x + .18f, 20.1f, 2.50f, QX_METAL, 1); box(x, 22.1f, 0, x + .18f, 22.2f, 2.50f, QX_METAL, 1); }
        box(1.0f, HEAL_Y - .21f, .95f, 1.1f, HEAL_Y + .21f, 1.55f, QX_METAL, 1, 3, QX_HEAL); box(1.0f, POWER_Y - .21f, .95f, 1.1f, POWER_Y + .21f, 1.55f, QX_METAL, 1, 3, QX_POWER);
        // corridor A, straight north
        room(-1.1f, 9.8f, 1.1f, 19.8f, 0, 2.7f, QX_WALL, QX_FLOOR, QX_CEIL, 2.7f, { { 's', -.95f, .95f, 0, 2.4f }, { 'n', -1.1f, 1.1f, 0, 2.7f } }); for (float y : { 11.5f, 14.8f, 18.1f }) lamp(0, y, 2.7f, .25f, .7f, .9f); through(-1.1f, 1.1f, 19.8f, 20.f, 0, 2.7f, QX_WALL);
        for (float y : { 11.0f, 16.0f }) { hang({ -1.08f, y }, { -1.08f, y + 1 }, 0, 2.1f, QX_SHUT); hang({ 1.08f, y + 1 }, { 1.08f, y }, 0, 2.1f, QX_SHUT); } hang({ 1.08f, 15.2f }, { 1.08f, 14.2f }, .95f, 1.2f, QX_POSTER2); burnt.push_back(quads.size()); hang({ -1.085f, 12.4f }, { -1.085f, 15.1f }, 0, 2.7f, QX_WALL);        // corridor B, to the east. The window of the office is in its north wall
        room(-1.1f, 20, 10, 22.2f, 0, 2.7f, QX_WALL, QX_FLOOR, QX_CEIL, 2.7f, { { 's', -1.1f, 1.1f, 0, 2.7f }, { 'n', 3.8f, 7.0f, .98f, 2.15f }, { 'n', 8.1f, 9.2f, 0, 2.1f } }); for (float x : { 1.6f, 5.0f, 8.4f }) lamp(x, 21.1f, 2.7f, .7f, .25f, .9f); through(3.8f, 7.0f, 22.2f, 22.4f, .98f, 2.15f, QX_METAL); through(8.1f, 9.2f, 22.2f, 22.4f, 0, 2.1f, QX_METAL); sliding(8.1f, 9.2f, 22.27f, 2.1f);
        hang({ -1.08f, 20.4f }, { -1.08f, 21.9f }, 1.1f, 1.1f, QX_LOGO); hang({ 4.6f, 20.02f }, { 3.6f, 20.02f }, 0, 2.1f, QX_SHUT); burnt.push_back(quads.size()); hang({ 7.6f, 20.015f }, { 4.9f, 20.015f }, 0, 2.7f, QX_WALL); hang({ 1.4f, 22.18f }, { 3.0f, 22.18f }, 1.2f, .6f, QX_OFFICES); hang({ 9.98f, 21.7f }, { 9.98f, 20.5f }, 1.0f, 1.4f, QX_POSTER1);
        // the office
        room(2.6f, 22.4f, 9.8f, 27, 0, 2.7f, QX_WALL, QX_CARPET, QX_CEIL, 2.7f, { { 's', 3.8f, 7.0f, .98f, 2.15f }, { 's', 8.1f, 9.2f, 0, 2.1f } }); for (float x : { 4.4f, 7.8f }) lamp(x, 24.6f, 2.7f, .7f, .3f, .9f);
        box(4.2f, 22.42f, .70f, 6.6f, 23.35f, .76f, QX_WOOD, 1.2f); thing(4.25f, 22.45f, 0, 4.85f, 23.3f, .70f, QX_CABINET, .7f, 2, QX_CABINET); thing(5.95f, 22.45f, 0, 6.55f, 23.3f, .70f, QX_CABINET, .7f, 2, QX_CABINET); solid(4.2f, 22.4f, 6.6f, 23.35f, .76f);
        for (int i = 0; i < 4; i++) thing(2.65f, 23.2f + i * .62f, 0, 3.25f, 23.78f + i * .62f, 1.35f, QX_CABINET, 1.35f, 1, QX_CABINET); hang({ 4.2f, 26.98f }, { 6.4f, 26.98f }, 1.0f, 1.2f, QX_BOARD); hang({ 9.78f, 25.9f }, { 9.78f, 24.9f }, 1.0f, 1.2f, QX_POSTER2); thing(8.8f, 26.1f, 0, 9.7f, 26.9f, .8f, QX_CRATE, .8f);
        // the chair: a seat on one leg, and its back
        box(5.15f, 23.78f, .44f, 5.65f, 24.26f, .52f, QX_SEAT, .5f); box(5.17f, 24.24f, .62f, 5.63f, 24.30f, 1.12f, QX_SEAT, .5f); box(5.36f, 23.98f, .08f, 5.44f, 24.06f, .44f, QX_METAL, 1); box(5.36f, 24.20f, .48f, 5.44f, 24.25f, .66f, QX_METAL, 1); box(5.16f, 23.98f, .03f, 5.64f, 24.06f, .08f, QX_METAL, 1); box(5.36f, 23.78f, .03f, 5.44f, 24.26f, .08f, QX_METAL, 1);
        // the tram, where it stops
        tram0 = quads.size(); tramOb0 = obs.size(); const float W = 2.1f; box(-W, -HALF, -.14f, W, HALF, 0, QX_METAL, 1); eyeTop = 9; box(-W, -HALF, 2.35f, W, HALF, 2.5f, QX_METAL, 1); eyeTop = 1.7f;
        for (float x : { -W, W - .1f }) { box(x, -HALF, 0, x + .1f, HALF, .85f, QX_HAZARD, 1.2f); for (float y : { -HALF, HALF - .1f }) box(x, y, .85f, x + .1f, y + .1f, 2.35f, QX_METAL, 1); } box(-W, -HALF, 0, W, -HALF + .06f, .85f, QX_METAL, 1.2f); for (float x : { -W, .75f }) box(x, HALF - .06f, 0, x + W - .75f, HALF, .85f, QX_METAL, 1.2f);
        for (float x : { -.80f, .72f }) box(x, HALF - .08f, .0f, x + .08f, HALF, 2.35f, QX_HAZARD, .5f); box(-W + .1f, -HALF + .06f, .0f, -W + .6f, HALF - .5f, .46f, QX_SEAT, .8f); lamps.push_back({ 0, 0, 2.3f, .5f }); quad({ -.5f, .3f, 2.345f }, { 1, 0, 0 }, { 0, -.6f, 0 }, QX_LAMP, 1, 1, true); hang({ -.75f, -HALF + .07f }, { -1.7f, -HALF + .07f }, .1f, .68f, QX_LOGO); tram1 = quads.size();
        solid(-W, -HALF - .2f, W, -HALF + .06f, 9); solid(-W - .1f, -HALF, -W + .55f, HALF, 9); solid(W - .1f, -HALF, W + .1f, HALF, 9); solid(-W, HALF - .08f, -.75f, HALF + .05f, 9); solid(.75f, HALF - .08f, W, HALF + .05f, 9); tramOb1 = obs.size(); (void)tramOb1;
        for (size_t i = tram0; i < tram1; i++) tramWas.push_back(quads[i].o); for (auto& d : doors) for (size_t i = d.q0; i < d.q1; i++) d.was.push_back(quads[i].o);
    }
    float lit(V3 p, V3 n, u32 seed) const {
        p = p + n * .012f; float o = 0, sum = 0;
        for (auto& l : lamps) { if (l.k <= 0 || fabsf(l.x - p.x) > 8 || fabsf(l.y - p.y) > 8) continue; for (int i = 0; i < 3; i++) { const V3 d = V3{ l.x + (hashf(i, seed, 1) - .5f) * .7f, l.y + (hashf(i, seed, 2) - .5f) * .5f, l.z } - p; const float r = len(d); const V3 e = d * (1 / r); const float c = dot(n, e); if (c <= 0) continue; if (far_(p, e, r) >= r - 1e-3f) o += l.k * c * (.35f + .65f * sat(e.z)) * .95f / (.45f + .13f * r * r) / 3; } }
        const int N = 8; const V3 a = norm(fabsf(n.z) > .5f ? hvCross(n, { 1, 0, 0 }) : hvCross(n, { 0, 0, 1 })), b = hvCross(n, a); const float turn = (seed & 1023) / 1023.f; for (int i = 0; i < N; i++) { const float r = sqrtf((i + .5f) / N), w = i * 2.39996f + turn * TAU; sum += sqrtf(sat(far_(p, a * (r * cosf(w)) + b * (r * sinf(w)) + n * sqrtf(1 - r * r), 1.6f) / 1.6f)); }
        return std::min(1.5f, o + .36f * sum / N);
    }
    int light(float x, float y) const { return std::max<int>(40, pack(lit({ x, y, 1.1f }, { 0, 0, 1 }, 5) * .7f + .25f)); }
    void make(const QlSigns& W) {
        tex.resize(QX_ALL); for (int t = 0; t < QX_ALL; t++) { tex[t].make([&](float u, float v) { return qxPaint(t, u, v, W); }, t == QX_BLACK ? 3 : t == QX_LAMP ? 5 : 7); ++done; } build(); ++done; bake([this](V3 p, V3 n, u32 s) { return lit(p, n, s); }, .28f, 120); done += 2;
    }

    // ---- what changes
    void setDay(int day) { for (size_t i : safe) quads[i].tex = QX_SAFE + day; for (size_t i : burnt) quads[i].tex = day >= 3 ? QX_BURNT : QX_WALL; for (auto& d : doors) open(d, 0); }
    void tramAt(float x) { for (size_t i = tram0; i < tram1; i++) quads[i].o = tramWas[i - tram0] + V3{ x, 0, 0 }; }
    void open(Slide& s, float how) { s.how = how; for (size_t i = s.q0; i < s.q1; i++) quads[i].o = s.was[i - s.q0] + s.way * how; obs[s.ob].top = how > .85f ? -9.f : 9.f; }
};
