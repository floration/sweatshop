// quarter_tex.h - the textures of Quarter-Life, made the way they were in 1998: 256 x 256, 256 colors with an own palette for each, 4 sizes for the
// distance, and all dirt, bevels and shadows of a surface painted into the picture. Colors are faded, seams are dark, nothing shines.
// Close up a second, gray picture of 128 x 128 (QlDetail) adds grain.
#pragma once
#include "quarter_people.h"

enum {
    QX_SLAB, QX_TILE, QX_CARPET, QX_WALLA, QX_WALLB, QX_WALLC, QX_WALLD, QX_CONC, QX_ROCK, QX_CEIL,                       // floors, walls, ceilings
    QX_LAMP, QX_WARM, QX_COOL, QX_RED,                                                                                    // these glow
    QX_METAL, QX_TREAD, QX_TRIM, QX_DUCT, QX_VENT, QX_RAIL, QX_PIPE, QX_GREEN, QX_HAZARD, QX_GRATE, QX_TRACK,             // steel
    QX_DOOR, QX_SHUT, QX_WOOD, QX_LOGO, QX_SAFE, QX_POSTER1 = QX_SAFE + QL_DAYS, QX_POSTER2, QX_OFFICES, QX_VENDING, QX_SCREEN, QX_GOO, QX_BARREL,
    QX_CLEAR, QX_BURNT, QX_CABINET, QX_SEAT, QX_BOARD, QX_CRATE, QX_LAMBDA, QX_HEAL, QX_POWER, QX_ALL };                  // CLEAR: nothing at all, one sees through it

struct QlSigns {                                             // words for the walls
    HvWord blue, mesa, days, no[QL_DAYS], lift, knees, eyes, have, offices, soup, sector;
    QlSigns() {
        Face &big = face(TF_IMPACT, 64), &mid = face(TF_IMPACT, 40), &ar = face(TF_ARIAL, 28, true); blue = rmWord(big, "BLUE MESA"); mesa = rmWord(ar, "RESEARCH FACILITY"); days = rmWord(ar, "DAYS WITHOUT INCIDENT"); sector = rmWord(big, "SECTOR E");
        static const char* const N[QL_DAYS] = { "3", "4", "5", "0", "?" }; for (int i = 0; i < QL_DAYS; i++) no[i] = rmWord(big, N[i]);
        lift = rmWord(mid, "LIFT WITH"); knees = rmWord(mid, "SOMEBODY ELSE"); eyes = rmWord(mid, "SAFETY GOGGLES"); have = rmWord(mid, "ARE NOT A HAT"); offices = rmWord(mid, "OFFICES"); soup = rmWord(big, "SOUP");
    }
};

// ------------------------------------------------------------------ the brushes. u to the right, v up, both 0 to 1, and everything repeats
static float qn(float u, float v, int a, int b, int s) { return pnoise(u * a, v * b, a, b, s); }
static float qf(float u, float v, int a, int b, int s, int oct = 4) { return pfbm(u * a, v * b, a, b, s, oct); }
static C4 qxTone(float u, float v, u32 a, u32 b, int s) {    // paint is never one color: two pigments, warmer and colder places, strokes, grain
    C4 c = mixc(hex(a), hex(b), smooth(.30f, .70f, .6f * qf(u, v, 3, 3, s) + .4f * qf(u, v, 11, 11, s + 1, 3)));
    const float warm = qf(u, v, 2, 2, s + 2, 3) - .5f; c.r *= 1 + .16f * warm; c.b *= 1 - .22f * warm;
    return mulc(c, 1 + .16f * (qn(u, v, 10, 44, s + 3) - .5f) + .14f * (qn(u, v, 38, 12, s + 4) - .5f) + .13f * (qn(u, v, 120, 120, s + 5) - .5f));
}
static C4 qxStain(C4 c, float u, float v, int s, float k) {   // dark patches, and water that ran down
    return mulc(c, 1 - k * (.32f * smooth(.50f, .76f, qf(u, v, 5, 5, s)) + .22f * smooth(.52f, .80f, qf(u, v, 18, 2, s + 1, 3))));
}
static C4 qxCrack(C4 c, float u, float v, int s) {            // thin, and only in some places
    const float d = fabsf(qf(u, v, 4, 4, s, 5) - .5f), k = smooth(.50f, .58f, qf(u, v, 3, 3, s + 7, 2)); return d < .005f && k > .3f ? mulc(c, 1 - .5f * k) : d < .011f && k > .5f ? mulc(c, 1.09f) : c;
}
static C4 qxRust(C4 c, float u, float v, int s, float amount) {   // the paint comes off in patches with a dark rim
    const float m = qf(u, v, 5, 4, s, 5) + .22f * (qf(u, v, 24, 24, s + 1, 3) - .5f), at = .74f - .22f * amount; if (m < at - .025f) return c; if (m < at) return mulc(c, .72f);
    return mixc(mixc(hex(0x34201A), hex(0x84502E), smooth(.32f, .68f, qf(u, v, 22, 22, s + 2, 3))), hex(0x5C4438), .5f * qn(u, v, 7, 7, s + 3));
}
static C4 qxPits(C4 c, float u, float v, int n, int s, float r, float many) {   // small holes with a light lower lip
    const int i = (int)(u * n), j = (int)(v * n); if (hashf(i, j, s) > many * .5f) return c;const float x = fractf(u * n) - .3f - .4f * hashf(i, j, s + 1), y = fractf(v * n) - .3f - .4f * hashf(i, j, s + 2), d = hypotf(x, y * 1.3f); return d < r ? mulc(c, .45f) : d < r * 1.7f && y < 0 ? mulc(c, 1.14f) : c;
}
static C4 qxSeam(C4 c, float d, float w) { return d < w ? mulc(c, .36f) : d < w * 2 ? mulc(c, 1.13f) : mulc(c, .80f + .20f * smooth(w * 2, w * 9, d)); }   // d: how far from the gap. Dirt sits next to it
static C4 qxPlate(C4 c, float a, float b, float w) {          // a plate from 0 to 1 with a bent rim: the light comes from above
    if (std::min(std::min(a, 1 - a), std::min(b, 1 - b)) < w * .5f) return mulc(c, .34f); if (1 - b < w * 1.7f || a < w * 1.7f) return mulc(c, 1.24f); if (b < w * 1.7f || 1 - a < w * 1.7f) return mulc(c, .60f); return mulc(c, .92f + .14f * b);
}
static bool qxRivet(float x, float y, float r) { return hypotf(x, y) < r; }

static C4 qxGlow(float u, float v, u32 mid, u32 rim, bool slats) {
    const float e = hvEdge(u, v); if (e < .07f) return mulc(hex(0x34363A), e < .03f ? .6f : 1.3f); C4 c = mixc(hex(rim), hex(mid), smooth(.05f, .34f, e)); if (slats && fractf(u * 6 + .15f * (v - .5f)) < .16f) c = mulc(c, .62f); return c;
}
static C4 qxPaint(int t, float u, float v, const QlSigns& W) {
    const float e = hvEdge(u, v), n = hvNoise(u, v, 60, 520 + t); const int S = 700 + t * 12;
    if (t >= QX_SAFE && t < QX_SAFE + QL_DAYS) {
        if (e < .03f) return hex(0x2C3C30); C4 c = v > .72f ? rmInk(W.days, u, v, .06f, .76f, .94f, .93f) ? hex(0xD0D0C0) : hex(0x3C5C40) : rmInk(W.no[t - QX_SAFE], u, v, .32f, .05f, .68f, .70f) ? hex(t == QX_SAFE + 3 ? 0x9C2820 : 0x2C2A28) : hex(0xC4C0AC); return qxStain(mulc(c, .92f + .14f * n), u, v, S, .6f);
    }
    switch (t) {
    // ---- floors
    case QX_SLAB: {                                          // concrete slabs, gray with a bit of red in it
        const float a = fractf(u * 2), b = fractf(v * 2); C4 c = qxTone(u, v, 0x5C5858, 0x827C78, S); c = mulc(c, .92f + .16f * hashf((int)(u * 2), (int)(v * 2), S)); c = qxCrack(qxPits(c, u, v, 22, S + 9, .14f, .25f), u, v, S + 8); return qxSeam(qxStain(c, u, v, S + 6, .75f), std::min(std::min(a, 1 - a), std::min(b, 1 - b)) / 2, .0050f); }
    case QX_TILE: {                                          // yellowish tiles, the joints are wide and brown
        const float a = fractf(u * 4), b = fractf(v * 4), d = std::min(std::min(a, 1 - a), std::min(b, 1 - b)); C4 c = qxTone(u, v, 0x8C7E60, 0xAA9C7C, S); c = mulc(c, .88f + .20f * hashf((int)(u * 4), (int)(v * 4), S)); c = mulc(c, .92f + .12f * smooth(.05f, .4f, d)); if (d < .045f) c = mixc(hex(0x40342A), c, smooth(.020f, .045f, d) * .5f); return qxStain(c, u, v, S + 6, .55f); }
    case QX_CARPET: return qxStain(mulc(qxTone(u, v, 0x3E434C, 0x565A60, S), .82f + .36f * qn(u, v, 128, 128, S + 7)), u, v, S + 6, .8f);
    // ---- walls. One picture is as high as the room
    case QX_WALLA: {                                         // concrete, and olive paint up to the chest
        C4 up = qxTone(u, v, 0x66646A, 0x8C8884, S), c = up; const float edge = .420f + .010f * (qn(u, v, 20, 20, S + 7) - .5f), b = fractf(v * 5); up = qxPits(up, u, v, 16, S + 9, .12f, .22f); if (std::min(b, 1 - b) < .018f) up = mulc(up, .84f);
        if (v < edge) { c = qxTone(u, v, 0x46522F, 0x616C42, S + 20); if (qf(u, v, 9, 9, S + 30) > .665f) c = mulc(up, .80f); if (v > edge - .014f) c = mulc(c, 1.16f); } else c = v < edge + .010f ? mulc(up, .52f) : up; if (v < .050f) c = mulc(hex(0x34332F), v > .040f ? 1.3f : .85f + .3f * n);
        const float a = fractf(u * 2); c = qxCrack(c, u, v, S + 8); if (v > .05f) c = qxSeam(c, std::min(a, 1 - a) / 2, .0035f); return mulc(qxStain(c, u, v, S + 6, .85f), .74f + .26f * smooth(.03f, .20f, v) - .20f * smooth(.88f, 1, v)); }
    case QX_WALLB: {                                         // pale panels, bolted on, with a brown line around the building
        C4 c = qxTone(u, v, 0x8A8270, 0xAEA48C, S); if (v > .43f && v < .52f) c = qxTone(u, v, 0x6C5838, 0x84704C, S + 20); if (fabsf(v - .43f) < .004f || fabsf(v - .52f) < .004f) c = mulc(c, .66f); if (qf(u, v, 10, 10, S + 30) > .69f) c = mulc(c, .72f);
        const float a = fractf(u * 2), x = std::min(a, 1 - a) / 2, y = fractf(v * 6 + .5f) / 6 - 1 / 12.f; if (v < .060f) return mulc(hex(0x3A3834), v > .048f ? 1.35f : .8f + .35f * n); if (qxRivet(x - .030f, y, .0085f)) c = mulc(c, y > .001f ? 1.1f : .42f); if (fabsf(v - .905f) < .005f) c = mulc(c, .40f); return mulc(qxStain(qxCrack(qxSeam(c, x, .0040f), u, v, S + 8), u, v, S + 6, .80f), .76f + .24f * smooth(.05f, .22f, v)); }
    case QX_WALLC: {                                         // tall sheets of gray-green steel between two rows of heavy blotched plates
        const bool lowp = v < .20f, top = v > .76f; if (lowp || top) { const float a = fractf(u * 2 + (top ? .25f : 0.f)), b = lowp ? v / .20f : (v - .76f) / .24f; C4 c = qxTone(u, v, 0x4A4E60, 0x74767C, S); c = mixc(c, hex(0x6C6250), .5f * smooth(.52f, .70f, qf(u, v, 7, 7, S + 30))); c = qxRust(c, u, v, S + 40, .20f); if (lowp ? b > .80f && fabsf(a - .5f) < .07f : b < .16f && fabsf(a - .5f) < .07f) return mulc(c, hypotf(a - .5f, (lowp ? 1 - b : b) * .45f) < .05f ? .35f : 1.22f); return qxStain(qxPlate(c, a, b, .022f), u, v, S + 6, .6f); }
        const float a = fractf(u * 3), b = (v - .20f) / .56f; C4 c = qxTone(u, v, 0x4C5A54, 0x66726A, S + 20); c = qxPits(c, u, v, 9, S + 9, .05f, .15f); return qxStain(qxSeam(mulc(c, .80f + .28f * smooth(0, .8f, b)), std::min(a, 1 - a) / 3, .0045f), u, v, S + 6, .8f); }
    case QX_WALLD: {                                         // rusted sheets between concrete ribs, and a line that runs along the top
        const float a = fractf(u * 2), x = std::min(a, 1 - a) / 2; if (x < .055f) { const C4 c = qxTone(u, v, 0x625C50, 0x827A68, S); return qxStain(mulc(c, a < .5f ? x > .045f ? .55f : .92f : x > .045f ? 1.20f : 1.04f), u, v, S + 6, .8f); }
        C4 c = qxTone(u, v, 0x5C6054, 0x7C7A64, S + 20); c = qxRust(c, u, v, S + 40, .80f); if (x < .075f) c = mulc(c, .55f); if (fabsf(v - .82f) < .026f) { const float r = (v - .82f) / .026f; c = mulc(fabsf(a - .5f) < .10f ? hex(0x2C2A28) : hex(0x7A3C28), .62f + .55f * smooth(-1, .6f, r) - .2f * smooth(.6f, 1, r)); } else if (v > .770f && v < .794f) c = mulc(c, .58f); if (v < .05f) c = mulc(c, .45f); return qxStain(c, u, v, S + 6, .9f); }
    case QX_CONC: {                                          // poured between boards a long time ago
        const int j = (int)(v * 10); const float b = fractf(v * 10), a = fractf(u * 2 + .37f * j), y = std::min(b, 1 - b); C4 c = mulc(qxTone(u, v, 0x564E42, 0x7C7262, S), .88f + .22f * hashf(j, 3, S)); c = mulc(c, 1 + .16f * (qn(u, v, 6, 90, S + 7) - .5f)); c = qxPits(qxPits(c, u, v, 30, S + 9, .20f, .30f), u, v, 8, S + 10, .07f, .30f); if (y < .05f) c = mulc(c, b < .5f ? .60f : 1.12f); else if (std::min(a, 1 - a) < .006f) c = mulc(c, .60f); return qxCrack(qxStain(c, u, v, S + 6, 1.f), u, v, S + 8); }
    case QX_ROCK: {                                          // painted lumps, lit from above
        auto high = [&](float x, float y) { return qf(fractf(x + 1), fractf(y + 1), 4, 4, S + 7, 5); }; const float h = high(u, v), dy = high(u, v + .012f) - high(u, v - .012f), dx = high(u + .012f, v) - high(u - .012f, v); C4 c = mixc(hex(0x4A3830), hex(0x927660), smooth(.30f, .68f, h)); c = mixc(c, qxTone(u, v, 0x5C5248, 0x8C7060, S), .45f); return qxStain(mulc(c, clampv(.95f - dy * 4.2f - dx * 2.0f, .40f, 1.5f)), u, v, S + 6, .5f); }
    case QX_CEIL: {                                          // hardly any light gets there
        const float a = fractf(u * 2), b = fractf(v * 2); C4 c = qxTone(u, v, 0x44423F, 0x5C5853, S); c = mulc(c, .92f + .16f * hashf((int)(u * 2), (int)(v * 2), S)); return qxStain(qxSeam(c, std::min(std::min(a, 1 - a), std::min(b, 1 - b)) / 2, .0060f), u, v, S + 6, .8f); }
    // ---- what glows
    case QX_LAMP: { const float a = fabsf(fractf(u * 3) - .5f); return e < .05f ? qxGlow(u, v, 0, 0, false) : mixc(hex(0xFCFFF4), hex(0xA8BCAC), smooth(.16f, .48f, a)); }
    case QX_WARM: return qxGlow(u, v, 0xFFF0A8, 0xD07820, true); case QX_COOL: return qxGlow(u, v, 0xD4F8F4, 0x4090A0, false); case QX_RED: return qxGlow(u, v, 0xFFA080, 0xB02818, true);
    // ---- steel
    case QX_METAL: { const float a = fractf(u * 2), b = fractf(v * 2); C4 c = qxRust(qxTone(u, v, 0x44484A, 0x62645F, S), u, v, S + 40, .28f); c = qxPlate(c, a, b, .022f); if (qxRivet(std::min(a, 1 - a) - .09f, std::min(b, 1 - b) - .09f, .028f)) c = mulc(c, 1.35f); return qxStain(c, u, v, S + 6, .7f); }
    case QX_TREAD: { const float a = u * 10, b = v * 10, x = fractf(a) - .5f, y = fractf(b) - .5f; const bool odd = ((int)a + (int)b) & 1; const float p = odd ? x + y : x - y, q = odd ? x - y : x + y; C4 c = qxTone(u, v, 0x3E4040, 0x565650, S); if (fabsf(p) < .13f && fabsf(q) < .46f) c = mulc(c, p < 0 ? 1.32f : .74f); return qxStain(c, u, v, S + 6, .8f); }
    case QX_TRIM: { C4 c = qxTone(u, v, 0x34373A, 0x4A4C4C, S); if (v > .93f || u < .03f) c = mulc(c, 1.30f); if (v < .07f || u > .97f) c = mulc(c, .55f); return qxStain(qxRust(c, u, v, S + 40, .15f), u, v, S + 6, .5f); }
    case QX_DUCT: {                                          // folded sheets: every field is a flat pyramid
        const float a = fractf(u * 2) - .5f, b = fractf(v) - .5f; C4 c = qxTone(u, v, 0x66655F, 0x84817A, S); const bool side = fabsf(a) > fabsf(b); const float k = side ? a < 0 ? 1.02f : .84f : b > 0 ? 1.17f : .66f; const float d = .5f - std::max(fabsf(a), fabsf(b)); return qxStain(d < .012f ? mulc(c, .42f) : mulc(c, mixf(k, .95f, .35f * smooth(.1f, .45f, d))), u, v, S + 6, .7f); }
    case QX_VENT: { const float b = fractf(v * 7); if (e < .07f) return mulc(qxTone(u, v, 0x54544E, 0x6C6A62, S), e < .015f ? .5f : e > .055f ? .6f : 1.05f); return b < .45f ? hex(0x0C0B0A) : mulc(hex(0x5A5852), .5f + .8f * (b - .45f) / .55f); }
    case QX_RAIL: { C4 c = qxTone(u, v, 0x561C1A, 0x742A24, S); return qf(u, v, 14, 14, S + 30) > .69f ? hex(0x4C4640) : c; }
    case QX_PIPE: case QX_GREEN: { C4 c = t == QX_PIPE ? qxTone(u, v, 0x643A30, 0x86584A, S) : qxTone(u, v, 0x4A5A34, 0x667648, S); const float b = fractf(v * 2); c = qxStain(c, u, v, S + 6, .9f); if (b < .025f) return mulc(c, .45f); if (b < .09f && qxRivet(fractf(u * 8) - .5f, (b - .058f) * 5, .16f)) return mulc(c, 1.35f); return qxRust(c, u, v, S + 40, .25f); }
    case QX_HAZARD: {                                        // most of the yellow is still there
        const float a = fractf((u + v) * 4); C4 c = a < .5f ? qxTone(u, v, 0x86701E, 0xA68E30, S) : qxTone(u, v, 0x1E1D1B, 0x302E2A, S + 20); if (qf(u, v, 12, 12, S + 30) > .64f) c = mixc(c, hex(0x504A40), .75f); return qxStain(c, u, v, S + 6, 1.f); }
    case QX_GRATE: {                                         // one walks on it and sees through it: the holes are not there
        const float a = fractf(u * 6), b = fractf(v * 14); const bool bar = a < .22f, rod = b < .30f; C4 c = qxTone(u, v, 0x5A4C40, 0x7C6E5E, S); if (e < .035f) return mulc(c, e < .010f ? .5f : e > .028f ? .65f : 1.1f); if (!bar && !rod) return hex(0x100E0C, 0); return bar ? mulc(c, a < .06f ? 1.25f : a > .16f ? .6f : 1.f) : mulc(c, b > .20f ? .60f : .9f); }
    case QX_TRACK: { C4 c = qxStain(qxTone(u, v, 0x46413A, 0x625A50, S), u, v, S + 6, .8f); if (fractf(u * 4) < .28f) c = mulc(qxTone(u, v, 0x36302A, 0x4C443C, S + 20), 1.05f); for (float y : { .30f, .70f }) { const float d = v - y; if (fabsf(d) < .024f) c = hex(d > .004f ? 0x86847E : 0x5C5852); else if (d < 0 && d > -.045f) c = mulc(c, .5f); } if (fabsf(v - .5f) < .03f) c = hex(0x2C2E30); return c; }
    // ---- doors
    case QX_DOOR: {                                          // red, heavy, and it goes up
        C4 c = qxTone(u, v, 0x6C211C, 0x8C3228, S); if (v < .075f) return qxPaint(QX_HAZARD, u, fractf(v * .7f), W); if (e < .035f) return mulc(c, .45f); const float b = fractf(v * 5); if (b < .05f) c = mulc(c, .45f); else if (b < .10f) c = mulc(c, .72f); else if (b > .93f) c = mulc(c, 1.28f);
        if (v > .22f && v < .38f && fabsf(fabsf(u - .5f) - .26f) < .13f) { const float x = (fabsf(fabsf(u - .5f) - .26f)) / .13f, y = (v - .22f) / .16f; c = mulc(c, x > .88f || y < .10f || y > .90f ? .50f : .80f); } if (rmInk(W.sector, u, v, .10f, .63f, .90f, .77f) && qf(u, v, 18, 18, S + 30) < .70f) c = mixc(c, hex(0xB8A89C), .75f); return qxStain(c, u, v, S + 6, .9f); }
    case QX_SHUT: {                                          // a plain steel door with bars in front of a hole
        C4 c = qxTone(u, v, 0x484E50, 0x666A68, S); if (e < .035f) return mulc(c, e < .010f ? .5f : 1.25f); if (e < .050f) return mulc(c, .42f); if (v > .70f && v < .84f && u > .26f && u < .74f) { const float a = fractf((u - .26f) / .48f * 7); return v < .715f ? mulc(c, 1.2f) : a < .40f ? mulc(hex(0x5C5E5C), a < .15f ? 1.25f : .8f) : hex(0x0E0E0E); }
        const float k = hypotf((u - .86f) * .45f, v - .46f); if (k < .024f) c = k > .015f ? mulc(c, .4f) : hex(v > .463f ? 0x9C988C : 0x5C5850); c = qxRust(c, u, v, S + 40, .18f + .4f * smooth(.25f, 0, v)); return qxStain(c, u, v, S + 6, 1.1f); }
    case QX_WOOD: return qxStain(mixc(hvWood(v, u, 0x4E3828, 0x7C6246, S), hex(0x6C6050), .25f), u, v, S + 6, .6f);
    // ---- what hangs on the walls and stands around
    case QX_LOGO: {                                          // a flat mountain in the evening
        C4 c = qxTone(u, v, 0x34393F, 0x484C50, S); if (e < .02f) return hex(0x1C1E20); const float x = fabsf(u - .5f) * 1.33f, y = v - .66f, r = hypotf(x, y); if (r < .285f) { c = hex(0xBCB4A0); if (r < .255f) { const float top = x < .10f ? .07f : x < .125f ? .07f - (x - .10f) * 5 : -.055f - (x - .125f) * .55f; c = y < top ? hex(0x202838) : mixc(hex(0xBC8850), hex(0x44607C), smooth(-.02f, .22f, y)); if (y < top && y > top - .016f) c = hex(0xC89C70); if (y < -.13f) c = fabsf(y + .155f) < .008f ? hex(0xBCB4A0) : hex(0x44607C); } }
        if (rmInk(W.blue, u, v, .16f, .13f, .84f, .34f)) c = hex(0xBCB4A0); if (rmInk(W.mesa, u, v, .22f, .045f, .78f, .115f)) c = hex(0xA07C4C); return qxStain(mulc(c, .92f + .16f * n), u, v, S + 6, .7f); }
    case QX_LAMBDA: { const int s = qlLambda(u * 2.3f - 1.15f, v * 2.3f - 1.15f); C4 c = s ? qxTone(u, v, 0xA86C20, 0xC08434, S) : qxTone(u, v, 0x363A3E, 0x484A4A, S + 20); if (s && qf(u, v, 14, 14, S + 30) > .66f) c = hex(0x58503F); return qxStain(e < .02f ? hex(0x1C1E20) : c, u, v, S + 6, .7f); }
    case QX_HEAL: case QX_POWER: {                           // the boxes on the wall. One is for the knees, one for the suit
        const bool heal = t == QX_HEAL; C4 c = heal ? qxTone(u, v, 0xA8A498, 0xC0BCB0, S) : qxTone(u, v, 0x8A5E30, 0xA0733C, S); if (e < .05f) return mulc(c, .45f); if (e < .08f) return mulc(c, 1.2f); if (v > .56f && v < .88f && u > .18f && u < .82f) { if (heal) { const float a = fabsf(u - .5f), b = fabsf(v - .72f) * 1.5f; c = std::min(a, b) < .055f && std::max(a, b) < .18f ? hex(0xE8E0D0) : hex(0xA82C24); } else { const float q = fabsf(fractf(u * 6) - .5f); c = v < .60f || v > .84f || q > .32f ? hex(0x282018) : mixc(hex(0xE8D080), hex(0xC06C18), q * 3); } }
        if (v > .14f && v < .44f && fabsf(u - .5f) < .24f) { c = hex(0x24282C); if (hypotf(u - .5f, (v - .29f) * 1.5f) < .13f) c = heal ? hex(0x4C90B0) : hex(0xC08028); if (hypotf(u - .46f, (v - .33f) * 1.5f) < .035f) c = hex(0xF0F0E8); } return c; }
    case QX_POSTER1: { if (e < .02f) return hex(0x303030); C4 c = hex(0xB8A45C); if (v > .32f && v < .90f) { const float a = hypotf(u - .38f, (v - .78f)); if (a < .055f || (fabsf(u - .38f - .10f * sat((.74f - v) * 4)) < .045f && v > .56f && v < .73f) || (fabsf(u - .42f) < .035f && v > .38f && v < .57f)) c = hex(0x282624); if (u > .56f && u < .80f && v > .38f && v < .56f) c = hex(0x8A5C30); } if (rmInk(W.lift, u, v, .10f, .17f, .90f, .29f) || rmInk(W.knees, u, v, .08f, .04f, .92f, .16f)) c = hex(0x8C2820); return qxStain(mulc(c, .90f + .2f * n), u, v, S, .7f); }
    case QX_POSTER2: { if (e < .02f) return hex(0x303030); C4 c = hex(0x3C5C78); for (float x : { .33f, .67f }) { const float a = hypotf(u - x, (v - .62f) * 1.2f); if (a < .15f) c = a < .12f ? mixc(hex(0xA0C0B4), hex(0x5C8878), fractf(u * 3 + v * 3)) : hex(0xC8C8BC); } if (fabsf(v - .64f) < .025f && (fabsf(u - .5f) < .03f || fabsf(u - .5f) > .32f)) c = hex(0xC8C8BC); if (rmInk(W.eyes, u, v, .06f, .22f, .94f, .34f) || rmInk(W.have, u, v, .06f, .08f, .94f, .20f)) c = hex(0xCCC8B0); return qxStain(mulc(c, .90f + .2f * n), u, v, S, .7f); }
    case QX_OFFICES: { if (e < .05f) return hex(0xB4B4AC); C4 c = hex(0x34507C); if (rmInk(W.offices, u, v, .06f, .20f, .70f, .84f)) c = hex(0xD0D0C8); const float a = u - .76f, b = fabsf(v - .5f); if (a > 0 && a < .18f && ((a < .09f && b < .12f) || (a >= .09f && b < (.18f - a) * 3.4f))) c = hex(0xD0D0C8); return qxStain(mulc(c, .92f + .16f * n), u, v, S, .8f); }
    case QX_VENDING: { if (e < .02f) return hex(0x2C1010); C4 c = qxTone(u, v, 0x7C2620, 0x923428, S); if (v > .74f) return rmInk(W.soup, u, v, .14f, .77f, .86f, .95f) ? hex(0xD0C49C) : c; if (u < .70f && u > .06f && v > .22f && v < .72f) { const float a = fractf((u - .06f) / .16f), b = fractf((v - .22f) / .125f); c = hex(0x24282C); if (a > .2f && a < .8f && b > .1f && b < .8f) { static const u32 T[] = { 0xA89444, 0x903430, 0x4C7C50, 0xA86C38 }; c = mulc(b > .35f && b < .6f ? hex(0xB8B8AC) : hex(T[((int)((u - .06f) / .16f) + (int)((v - .22f) / .125f)) & 3]), a > .65f ? .6f : 1.f); } } if (u > .76f && u < .92f && v > .40f && v < .60f) c = fractf(u * 18) > .4f && fractf(v * 15) > .4f ? hex(0xB0B0A8) : hex(0x202020); if (v > .06f && v < .16f && u > .1f && u < .66f) c = hex(0x181818); return qxStain(c, u, v, S + 6, .5f); }
    case QX_SCREEN: { if (e < .06f) return hex(0x303030); const float row = fractf(v * 11); C4 c = hex(0x06140A); if (row > .35f && row < .75f && fractf(u * 23 + (int)(v * 11) * .37f) > .3f && u < .3f + .6f * hashf((int)(v * 11), 3, 529)) c = hex(0x50D070); return c; }
    case QX_GOO: { const float a = qf(u, v, 4, 4, 531); C4 c = mixc(hex(0x24340E), hex(0x74882C), smooth(.3f, .72f, a)); return a > .68f ? hex(0xA8C050) : c; }
    case QX_BARREL: { C4 c = qxTone(u, v, 0x7E6A28, 0x9C843A, S); const float r = std::min(fabsf(v - .33f), fabsf(v - .67f)); if (r < .012f) c = mulc(c, 1.3f); else if (r < .028f || v < .03f || v > .97f) c = mulc(c, .5f); if (hypotf(fractf(u * 3) - .5f, (v - .5f) * 1.4f) < .22f) c = hex(0x24221E); return qxStain(qxRust(c, u, v, S + 40, .5f), u, v, S + 6, .8f); }
    case QX_CLEAR: return hex(0, 0);
    case QX_BURNT: {                                         // soot over whatever is behind it, thinner towards the outside, and a hole that still glows
        const float d = hypotf(u - .5f, (v - .48f) * 1.1f) + .26f * (qf(u, v, 6, 6, 533) - .5f); if (d > .13f && smooth(.44f, .16f, d) < .12f + .88f * qn(u, v, 100, 100, 534)) return hex(0x14100E, 0); return d < .13f ? mixc(hex(0x60E070), hex(0x0C2010), smooth(0, .13f, d)) : hex(d < .15f ? 0x6C6458 : 0x14100E); }
    case QX_CABINET: { const float b = fractf(v * 3); C4 c = qxTone(u, v, 0x5C6258, 0x787C6E, S); if (std::min(b, 1 - b) < .03f || std::min(u, 1 - u) < .03f) c = mulc(c, .45f); else if (b > .93f || u < .06f) c = mulc(c, 1.18f); if (fabsf(u - .5f) < .12f && fabsf(b - .45f) < .04f) c = hex(b > .45f ? 0xB0ACA0 : 0x605C54); if (fabsf(u - .5f) < .16f && b > .62f && b < .82f) c = hex(0xBCB49C); return qxStain(c, u, v, S + 6, .6f); }
    case QX_SEAT: return qxStain(mulc(qxTone(u, v, 0x6C3426, 0x844838, S), fractf(u * 5) < .06f ? .6f : 1.f), u, v, S + 6, .7f);
    case QX_BOARD: { if (e < .03f) return hex(0x6C5038); C4 c = mulc(hex(0x8C7450), .8f + .4f * n); static const float P[][5] = { { .08f, .55f, .24f, .30f, 0 }, { .36f, .60f, .20f, .28f, 1 }, { .62f, .50f, .28f, .36f, 0 }, { .12f, .12f, .30f, .32f, 1 }, { .50f, .12f, .22f, .26f, 0 }, { .76f, .14f, .16f, .24f, 1 } }; for (auto& q : P) if (u > q[0] && u < q[0] + q[2] && v > q[1] && v < q[1] + q[3]) { c = q[4] ? hex(0xBCB070) : hex(0xC4C0B0); if (fractf(v * 26) < .35f && u > q[0] + .03f && u < q[0] + q[2] - .04f) c = mulc(c, .6f); if (hypotf(u - q[0] - q[2] / 2, v - q[1] - q[3] + .02f) < .013f) c = hex(0x9C2820); } return mulc(c, .92f + .1f * n); }
    default: {                                               // a crate: pale boards in a dark frame with bolts
        if (e < .13f) { C4 c = mulc(qxTone(u, v, 0x3A3630, 0x545044, S), e > .115f || e < .012f ? .5f : 1.f); if (qxRivet(std::min(u, 1 - u) - .065f, std::min(v, 1 - v) - .065f, .022f)) c = hex(0x7C766C); return qxStain(c, u, v, S + 6, .6f); }
        const float b = fractf(v * 5); C4 c = mulc(mixc(hvWood(v, u, 0x5C442C, 0x8C7050, 535), hex(0x746650), .3f), b < .06f ? .4f : b < .12f ? 1.15f : 1.f); return qxStain(c, u, v, 552, 1.f); }
    }
}

// ------------------------------------------------------------------ 256 colors for every picture
struct QlPalette {
    std::vector<u32> pal; std::unordered_map<u32, u32> known;   // known: what a color, in steps of 4, becomes
    static u32 key(u32 c) { return (c >> 18 & 63) << 12 | (c >> 10 & 63) << 6 | (c >> 2 & 63); }
    explicit QlPalette(const std::vector<u32>& px) {
        struct One { int c[3]; int n; }; std::unordered_map<u32, int> many; for (u32 c : px) many[key(c)]++; std::vector<One> all; for (auto& m : many) all.push_back({ { (int)(m.first >> 12 & 63), (int)(m.first >> 6 & 63), (int)(m.first & 63) }, m.second });
        struct Part { size_t a, b; int axis, wide; }; auto part = [&](size_t a, size_t b) { Part p = { a, b, 0, -1 }; for (int k = 0; k < 3; k++) { int lo = 64, hi = 0; for (size_t i = a; i < b; i++) { lo = std::min(lo, all[i].c[k]); hi = std::max(hi, all[i].c[k]); } if (hi - lo > p.wide) { p.wide = hi - lo; p.axis = k; } } return p; };
        std::vector<Part> P = { part(0, all.size()) }; while (P.size() < 256) {   // the widest group of colors is cut in the middle
            size_t w = 0; for (size_t i = 1; i < P.size(); i++) if (P[i].wide > P[w].wide) w = i; const Part p = P[w]; if (p.wide < 1) break; std::sort(all.begin() + p.a, all.begin() + p.b, [&](const One& x, const One& y) { return x.c[p.axis] < y.c[p.axis]; }); const size_t mid = (p.a + p.b) / 2; P[w] = part(p.a, mid); P.push_back(part(mid, p.b)); }
        for (auto& p : P) { double s[3] = {}, n = 0; for (size_t i = p.a; i < p.b; i++) { for (int k = 0; k < 3; k++) s[k] += (all[i].c[k] * 4 + 2) * (double)all[i].n; n += all[i].n; } if (n > 0) pal.push_back((u32)(s[0] / n) << 16 | (u32)(s[1] / n) << 8 | (u32)(s[2] / n)); }
    }
    u32 at(u32 c) {
        const auto f = known.find(key(c)); if (f != known.end()) return f->second | (c & 0xFF000000u); int best = 1 << 30; u32 o = 0;
        for (u32 p : pal) { const int r = (int)(p >> 16 & 255) - (int)(c >> 16 & 255), g = (int)(p >> 8 & 255) - (int)(c >> 8 & 255), b = (int)(p & 255) - (int)(c & 255), d = 3 * r * r + 5 * g * g + 2 * b * b; if (d < best) { best = d; o = p; } } known[key(c)] = o; return o | (c & 0xFF000000u);
    }
};
static const int QX_BITS = 8, QX_LEVELS = 4;                  // 256 x 256, and three smaller ones
static void qxMake(HvTex& T, int t, const QlSigns& W) {
    const float fade = t >= QX_LAMP && t <= QX_RED ? 0.f : .20f; T.make([&](float u, float v) { const C4 c = satc(qxPaint(t, u, v, W)); const float g = .3f * c.r + .59f * c.g + .11f * c.b; const C4 q = mixc(c, { g, g, g, c.a }, fade); return q; }, t == QX_CLEAR ? 3 : QX_BITS);
    QlPalette P(T.m[0]); for (int l = 0; l < QX_LEVELS; l++) for (auto& c : T.m[l]) c = P.at(c);
}

// ------------------------------------------------------------------ grain for what is close. 128 changes nothing
struct QlDetail {
    static const int BITS = 7, N = 1 << BITS; enum { STONE, STEEL, NONE }; std::vector<u8> px[2];
    static int of(int t) { return t >= QX_LAMP && t <= QX_RED ? NONE : t >= QX_METAL && t <= QX_SHUT ? STEEL : t == QX_CLEAR || t == QX_SCREEN || t == QX_GOO ? NONE : STONE; }
    void make() {
        for (int k = 0; k < 2; k++) { px[k].resize(N * N); for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            const float u = (x + .5f) / N, v = (y + .5f) / N; float g = k == STONE ? .55f * (qf(u, v, 14, 14, 901, 3) - .5f) + .55f * (qn(u, v, 60, 60, 902) - .5f) - (qn(u, v, 34, 34, 903) > .80f ? .22f : 0.f) : .50f * (qn(u, v, 90, 8, 904) - .5f) + .35f * (qn(u, v, 64, 64, 905) - .5f) - (fabsf(qn(u, v, 7, 5, 906) - .5f) < .010f ? .14f : 0.f);
            px[k][(size_t)y * N + x] = (u8)clampv(128 + 72 * g, 0.f, 255.f); } }
    }
};
