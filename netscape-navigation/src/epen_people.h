// epen_people.h - everybody in Epenstein3D as 3D models: the servants, the top models, the owner, and the telephone in his hand.
// They stand at 0, 0 on z = 0 and look along -y, so their right hand is at -x. Meters. All of them are invented.
#pragma once
#include "epen_play.h"

enum { EM_SKIN = 1, EM_TOP, EM_BOTTOM, EM_TRIM, EM_HAIR, EM_SHOE, EM_METAL, EM_GLASS, EM_DARK, EM_FUR, EM_WHITE, EM_GOLD, EM_FEATHER, EM_WINE,
    EH_SKIN = 30, EH_HAIR, EH_EYE, EH_PUPIL, EH_LIP, EH_TOOTH, EH_FACE, EH_BROW, EH_JACKET, EH_SHIRT, EH_PANTS, EH_CHAIN, EH_LENS, EH_PHONE, EH_PANEL, EH_KEY, EH_LED, EH_RUBBER, EH_ZIP, EH_CORD, EH_STOP };
enum { WR_TAILS, WR_MAID, WR_COOK, WR_VEST, WR_GOWN, WR_COAT, WR_SUIT, WR_ARMOR,
    WR_LEATHER, WR_BALL, WR_KNIT, WR_JUMP, WR_RAIN, WR_DENIM };   // a biker jacket, a ball gown with long gloves, a sweater with a plaid skirt, a jumpsuit, a raincoat, dungarees: only ladies wear these
enum { HA_SLICK, HA_BUN, HA_TOQUE, HA_BALD, HA_LONG, HA_BOB, HA_AFRO, HA_UPDO, HA_WAVY, HA_HELMET, HA_MOHAWK, HA_BUZZ, HA_PONY, HA_BRAIDS, HA_RAINHAT, HA_SCARF, HA_ROSE, HA_BERET, HA_CURLS, HA_PIXIE };
enum { AR_HANG, AR_HIP, AR_TRAY, AR_PHONE, AR_GLASS, AR_BACK, AR_DUSTER };

struct EpLook { int wear, hair, right, left; bool shades; u32 top, bottom, trim, hairC, skin, lip; };   // right, left: what their arms do
static const int EP_RED = 19, EP_KNIGHT = 20;                // the lady on the title, and the suit of armor
static const EpLook EP_CAST[] = {
    { WR_TAILS, HA_SLICK, AR_TRAY, AR_BACK, false, 0x20202C, 0x383844, 0xF4F0E8, 0xA8A8B0, 0xE8B090, 0xA06050 },     // the butler
    { WR_MAID, HA_BUN, AR_DUSTER, AR_HIP, false, 0x4C5C80, 0x4C5C80, 0xF8F8F4, 0x603818, 0xE0A880, 0xB05048 },       // the maid, 56
    { WR_COOK, HA_TOQUE, AR_HANG, AR_HANG, false, 0xF0F0EC, 0x586878, 0xC83028, 0x382818, 0xC88860, 0x904840 },      // the cook
    { WR_VEST, HA_BALD, AR_BACK, AR_BACK, false, 0xA82028, 0x282830, 0xF0E8D8, 0xE8E8E8, 0xE8B498, 0xA06050 },       // the footman. He has been here the longest
    { WR_GOWN, HA_LONG, AR_HIP, AR_HANG, false, 0xD8A020, 0xD8A020, 0xFFE890, 0x100C10, 0xB87850, 0xA02030 },        // gold
    { WR_COAT, HA_BOB, AR_HANG, AR_HANG, true, 0xF0ECE4, 0x181820, 0xD0C8C0, 0xE8D8A0, 0xF0C8A8, 0xC02030 },         // the coat with the insurance
    { WR_SUIT, HA_AFRO, AR_PHONE, AR_HIP, false, 0xE8E4DC, 0xE8E4DC, 0x20A090, 0x180C08, 0x6C4028, 0x902838 },       // on the telephone
    { WR_SUIT, HA_SLICK, AR_HIP, AR_HANG, true, 0x18A0A8, 0x18A0A8, 0xF87098, 0x301C0C, 0xD89868, 0xA05848 },        // he is one, too
    { WR_GOWN, HA_UPDO, AR_GLASS, AR_HIP, false, 0x7030A0, 0x7030A0, 0xC890F0, 0xB03810, 0xF0C4A8, 0xB01840 },       // purple
    // the ten with a name (EP_NAMES in epen_words.h). Grown women, all of them with a second job
    { WR_LEATHER, HA_MOHAWK, AR_HIP, AR_HANG, false, 0x24242C, 0xB01020, 0xF0F0F0, 0xF02080, 0xF0C8B0, 0x601030 },   // Dagmar
    { WR_BALL, HA_BUZZ, AR_HANG, AR_HIP, false, 0x088848, 0x088848, 0xF0E8D0, 0x100C0C, 0x542C1C, 0x981840 },        // Yewande
    { WR_KNIT, HA_PONY, AR_BACK, AR_HANG, false, 0xE8D0A0, 0x9C2430, 0x183828, 0x8C3C14, 0xF0C4A4, 0xB04048 },       // Priscilla
    { WR_JUMP, HA_BRAIDS, AR_HIP, AR_HIP, false, 0xF07818, 0xF07818, 0xF8F0E0, 0xE8C870, 0xF0C0A0, 0xC05048 },       // Oksana
    { WR_RAIN, HA_RAINHAT, AR_HANG, AR_HANG, false, 0xF8D018, 0x204078, 0xF8D018, 0x14101C, 0xE8B888, 0xB83040 },    // Mei-Lin
    { WR_DENIM, HA_SCARF, AR_HIP, AR_BACK, false, 0x3860A0, 0x3860A0, 0xD02838, 0x482010, 0xDCA078, 0xC02030 },      // Bettina
    { WR_BALL, HA_ROSE, AR_HIP, AR_HANG, false, 0xD81878, 0xD81878, 0x18141C, 0x140C0C, 0xC08458, 0xB01028 },        // Soledad
    { WR_KNIT, HA_BERET, AR_PHONE, AR_HIP, false, 0x18181E, 0x202028, 0x484858, 0xE8D8B0, 0xF4D0B8, 0x901828 },      // Ingrid
    { WR_LEATHER, HA_CURLS, AR_HANG, AR_HIP, true, 0xF0ECE4, 0x2850B0, 0xF0A020, 0x341808, 0xB07848, 0xA02840 },     // Farida
    { WR_JUMP, HA_PIXIE, AR_GLASS, AR_HIP, false, 0xB8C4D8, 0xB8C4D8, 0x3050C0, 0x40A8E8, 0xF0C8B0, 0x7840A0 },      // Gwen
    { WR_GOWN, HA_WAVY, AR_HIP, AR_HANG, false, 0xD81020, 0xD81020, 0xFF6050, 0xF0C850, 0xF0BC98, 0xC01020 },        // the lady in red
    { WR_ARMOR, HA_HELMET, AR_HANG, AR_HANG, false, 0xA0A8B4, 0xA0A8B4, 0x707884, 0, 0xA0A8B4, 0 },
};
static_assert(EpGame::SERVANTS + EpGame::MODELS == EP_RED && sizeof EP_CAST / sizeof *EP_CAST == EP_KNIGHT + 1, "everybody has a row");

struct EpBody {
    const EpLook& L; float stride = 0;                       // stride: how far the legs are apart, -1 to 1
    bool lady() const { return L.wear == WR_GOWN || L.wear == WR_COAT || L.wear == WR_MAID || L.hair == HA_AFRO || L.wear >= WR_LEATHER; }
    bool gown() const { return L.wear == WR_GOWN || L.wear == WR_BALL; }
    bool skirt() const { return gown() || L.wear == WR_MAID || L.wear == WR_KNIT; }

    void hand(RmForm& f, V3 q, V3 wrist, V3 to) const {      // a palm with four fingers next to each other, and a thumb
        const V3 d = norm(to - wrist), a = wrist + d * .015f, b = wrist + d * .10f;
        if (&L == &EP_CAST[EP_RED]) {                        // she is seen from close up, so all five are there
            const V3 o = norm(hvCross(d, { 1, 0, 0 })); float k = sdCaps(q, a, wrist + d * .060f, .020f); k = pSmin(k, sdCaps(q, wrist + d * .055f + o * .014f, wrist + d * .055f + o * -.014f, .013f), .01f);
            static const float LONG[] = { .066f, .076f, .072f, .056f }; for (int i = 0; i < 4; i++) { const V3 s = wrist + d * .058f + o * ((1.5f - i) * .0145f); k = pSmin(k, sdCaps(q, s, s + d * LONG[i] + o * ((1.5f - i) * .004f) + V3{ -.006f, 0, 0 }, .0066f), .003f); }
            f.add(pSmin(k, sdCaps(q, wrist + d * .022f + o * .014f, wrist + d * .072f + o * .040f, .0078f), .008f), EM_SKIN); return;
        }
        const int m = L.wear == WR_ARMOR ? EM_TOP : L.wear == WR_BALL ? EM_TRIM : EM_SKIN; f.add(sdCaps(q, a, b, .024f), m); f.add(sdCaps(q, wrist + d * .02f, wrist + d * .06f + V3{ -.034f, -.012f, .0f }, .011f), m);
    }
    void arm(RmForm& f, V3 q, int pose, float swing) const { // q.x: away from the body
        const float w = lady() ? .150f : .195f; const V3 s = { w, .01f, 1.385f }; V3 e, h, to;
        switch (pose) {
        case AR_HIP: e = { w + .165f, .06f, 1.175f }; h = { .180f, -.005f, 1.035f }; to = { .10f, -.075f, .985f }; break;
        case AR_TRAY: case AR_DUSTER: case AR_GLASS: e = { w + .05f, -.02f, 1.13f }; h = { w + .01f, -.24f, 1.17f }; to = { w - .02f, -.40f, 1.20f }; break;
        case AR_PHONE: e = { w + .13f, -.09f, 1.20f }; h = { .150f, -.080f, 1.46f }; to = { .115f, -.050f, 1.60f }; break;
        case AR_BACK: e = { w + .07f, .10f, 1.14f }; h = { .09f, .175f, 1.02f }; to = { -.02f, .185f, 1.0f }; break;
        default: e = { w + .055f, .03f + .04f * swing, 1.12f }; h = { w + .055f, -.03f - .14f * swing, .885f }; to = { w + .045f, -.05f - .18f * swing, .78f };
        }
        const bool bare = gown(); const float r = L.wear == WR_COAT ? .070f : L.wear == WR_RAIN ? .056f : bare ? .034f : .047f, r2 = L.wear == WR_COAT ? .064f : L.wear == WR_RAIN ? .050f : bare ? .026f : .036f;
        float d = pSmin(rmTube(q, s, e, r, (r + r2) / 2), rmTube(q, e, h, (r + r2) / 2, r2), .02f); if (L.wear == WR_COAT) d -= .008f * sinf(q.z * 90 + q.x * 60);
        if (L.wear == WR_BALL) { const V3 up = e + (s - e) * .35f; f.add(pSmin(rmTube(q, up, e, .036f, .034f), rmTube(q, e, h, .034f, .029f), .02f), EM_TRIM); }   // gloves, past the elbow
        f.add(d, bare ? EM_SKIN : L.wear == WR_VEST || L.wear == WR_DENIM ? EM_TRIM : L.wear == WR_COAT ? EM_FUR : EM_TOP); if (!bare && L.wear != WR_COAT && L.wear != WR_DENIM) f.add(rmTube(q, h - norm(h - e) * .012f, h, r2 + .003f, r2 + .003f), L.wear == WR_TAILS || L.wear == WR_MAID || L.wear == WR_SUIT ? EM_WHITE : EM_TOP);
        hand(f, q, h, to); const V3 p = h + norm(to - h) * .085f;
        if (pose == AR_TRAY) { const V3 t = q - V3{ p.x - .03f, p.y - .05f, p.z + .045f }; f.add(slab(hypotf(t.x, t.y) - .165f, t.z, .008f, .004f), EM_METAL); f.add(std::max(pEl(t, { 0, 0, .005f }, { .115f, .115f, .10f }), -t.z), EM_METAL); f.add(len(t - V3{ 0, 0, .115f }) - .016f, EM_GOLD); }
        if (pose == AR_DUSTER) { f.add(sdCaps(q, p + V3{ 0, .01f, -.09f }, p + V3{ 0, -.03f, .16f }, .010f), EM_GOLD); f.add(pEl(q, p + V3{ 0, -.05f, .27f }, { .065f, .065f, .13f }) + .012f * sinf(q.z * 95) * sinf(q.x * 80), EM_FEATHER); }
        if (pose == AR_GLASS) { const V3 g = q - p - V3{ 0, -.01f, 0 }; f.add(sdCaps(g, { 0, 0, -.05f }, { 0, 0, .055f }, .005f), EM_GLASS); f.add(slab(hypotf(g.x, g.y) - .032f, g.z + .055f, .004f, .002f), EM_GLASS); f.add(rmTube(g, { 0, 0, .075f }, { 0, 0, .16f }, .020f, .026f), g.z > .13f ? EM_GLASS : EM_WINE); }
        if (pose == AR_PHONE) { const V3 g = q - V3{ .105f, -.055f, 1.575f }; f.add(sdBox(g, { .017f, .026f, .085f }) - .006f, EM_DARK); f.add(sdCaps(g, { 0, .015f, .08f }, { 0, .015f, .22f }, .006f), EM_DARK); }   // it is 1997: with an antenna
    }
    void head(RmForm& f, V3 p) const {
        const V3 c = { 0, -.012f, 1.60f }, s = { fabsf(p.x), p.y, p.z };
        if (L.hair == HA_HELMET) { f.add(pEl(p, c + V3{ 0, 0, .01f }, { .105f, .125f, .145f }), fabsf(p.z - 1.625f) < .011f && p.y < -.03f && fabsf(p.x) < .075f ? EM_DARK : EM_TOP); f.add(sdCaps(p, { 0, .08f, 1.74f }, { 0, .16f, 1.78f }, .025f), EM_FEATHER); f.add(sdCaps(p, { 0, .16f, 1.78f }, { 0, .22f, 1.62f }, .035f), EM_FEATHER); return; }
        float d = pEl(p, c + V3{ 0, .01f, .018f }, { .077f, .094f, .102f }); d = pSmin(d, pEl(p, c + V3{ 0, -.022f, -.058f }, { lady() ? .052f : .060f, .064f, .062f }), .035f);
        d = pSmin(d, sdCaps(p, c + V3{ 0, -.092f, .012f }, c + V3{ 0, lady() ? -.102f : -.110f, lady() ? -.012f : -.018f }, lady() ? .0065f : .010f), .012f); d = pSmin(d, pEl(s, c + V3{ .078f, .015f, .0f }, { .012f, .020f, .028f }), .008f);
        d = pSmin(d, sdCaps(p, { 0, .015f, 1.40f }, { 0, .005f, 1.52f }, lady() ? .042f : .054f), .03f); f.add(d, EM_SKIN);
        if (L.shades) { for (float x : { -.034f, .034f }) f.add(pEl(p, c + V3{ x, -.088f, .024f }, { .029f, .020f, .020f }), EM_DARK); f.add(sdCaps(s, c + V3{ .055f, -.07f, .028f }, c + V3{ .082f, .01f, .024f }, .005f), EM_DARK); }
        const float open = std::min(c.y - .028f - p.y, c.z + (L.hair == HA_WAVY ? .078f - .35f * fabsf(p.x + .02f) : .064f) - p.z); auto cap = [&](float a, float b, float h) { return std::max(pEl(p, c + V3{ 0, .018f, .032f }, { a, b, h }), open); }; float k = 9;
        switch (L.hair) {
        case HA_SLICK: k = cap(.086f, .104f, .102f); break;
        case HA_BUN: k = pSmin(cap(.087f, .104f, .102f), len(p - c - V3{ 0, .085f, .095f }) - .048f, .01f); f.add(std::max(hypotf(p.x / 1.0f, p.z - c.z - .115f) - .055f, fabsf(p.y - c.y + .045f + (p.z - c.z) * .1f) - .008f) * .8f, EM_WHITE); break;
        case HA_TOQUE: k = cap(.084f, .102f, .090f); f.add(slab(hypotf(p.x, p.y - c.y - .015f) - .088f, p.z - c.z - .125f, .045f, .01f), EM_WHITE); f.add(pEl(p, c + V3{ .01f, .02f, .215f }, { .122f, .122f, .075f }) + .008f * sinf(atan2f(p.y, p.x) * 10), EM_WHITE); break;
        case HA_BALD: k = std::max(cap(.090f, .106f, .085f), p.z - c.z - .035f); f.add(sdCaps(s, c + V3{ 0, -.100f, -.035f }, c + V3{ .045f, -.080f, -.055f }, .012f), EM_HAIR); break;
        case HA_LONG: k = cap(.090f, .106f, .106f); k = pSmin(k, rmBlock(p, { 0, .055f, 1.40f }, { .085f, .034f, .215f }, .03f), .04f); break;
        case HA_BOB: k = pSmin(cap(.094f, .110f, .108f), std::max(pEl(p, c + V3{ 0, .02f, -.025f }, { .106f, .100f, .095f }), c.y - .032f - p.y), .02f); break;
        case HA_AFRO: k = std::max(pEl(p, c + V3{ 0, .035f, .055f }, { .165f, .150f, .155f }), std::min(c.y - .020f - p.y, c.z + .055f - p.z)) + .006f * sinf(p.x * 120) * sinf(p.z * 120); break;
        case HA_UPDO: k = pSmin(cap(.088f, .106f, .104f), pEl(p, c + V3{ .01f, .045f, .155f }, { .070f, .075f, .085f }), .03f); break;
        case HA_WAVY: { k = cap(.092f, .108f, .108f); const float wave = .012f * sinf(p.z * 48); k = pSmin(k, sdCaps(s, { .083f + wave, -.005f, 1.61f }, { .108f + wave, .0f, 1.41f }, .034f), .03f); k = pSmin(k, rmBlock(p, { 0, .060f, 1.46f }, { .100f, .034f, .150f }, .03f), .03f); break; }
        case HA_MOHAWK: f.add(cap(.079f, .096f, .101f), EM_DARK); k = std::max(std::max(hypotf((p.y - c.y - .015f) / .135f, (p.z - c.z - .05f) / .150f) * .14f - .14f, fabsf(p.x) - .017f - .004f * sinf(atan2f(p.z - c.z, p.y - c.y) * 26)), std::min(c.y + .02f - p.y, c.z + .078f - p.z)); break;
        case HA_BUZZ: k = cap(.080f, .097f, .102f); { const V3 q = s - c - V3{ .092f, .010f, -.058f }; f.add(hypotf(hypotf(q.x, q.z) - .027f, q.y) - .006f, EM_GOLD); } break;
        case HA_PONY: k = pSmin(cap(.087f, .104f, .102f), rmTube(p, c + V3{ 0, .10f, .070f }, c + V3{ 0, .165f, .030f }, .030f, .036f), .015f); k = pSmin(k, rmTube(p, c + V3{ 0, .165f, .030f }, c + V3{ 0, .150f, -.170f }, .036f, .014f), .02f); f.add(sdCaps(p, c + V3{ 0, .105f, .070f }, c + V3{ 0, .118f, .062f }, .033f), EM_TRIM); break;
        case HA_BRAIDS: { k = cap(.088f, .105f, .103f); const float rope = .021f + .005f * sinf(p.z * 150); k = pSmin(k, sdCaps(s, { .082f, .0f, 1.58f }, { .100f, -.075f, 1.36f }, rope), .012f); f.add(sdCaps(s, { .100f, -.076f, 1.350f }, { .100f, -.077f, 1.340f }, .018f), EM_TRIM); break; }
        case HA_RAINHAT: { k = cap(.090f, .106f, .100f); k = pSmin(k, rmBlock(p, { 0, .060f, 1.45f }, { .080f, .030f, .150f }, .03f), .04f); const float r = hypotf(p.x, p.y - c.y - .015f); f.add((fabsf(p.z - c.z - .086f + .42f * std::max(0.f, r - .09f)) - .006f + std::max(0.f, r - .175f) * 3) * .6f, EM_TOP); f.add(std::max(pEl(p, c + V3{ 0, .015f, .070f }, { .104f, .118f, .108f }), c.z + .078f - p.z), EM_TOP); break; }
        case HA_SCARF: f.add(cap(.090f, .107f, .106f), EM_TRIM); f.add(pEl(s, c + V3{ .030f, -.060f, .122f }, { .036f, .020f, .024f }), EM_TRIM); f.add(len(p - c - V3{ 0, -.066f, .112f }) - .017f, EM_TRIM); k = sdCaps(p, c + V3{ -.045f, -.076f, .066f }, c + V3{ .030f, -.084f, .070f }, .016f); break;
        case HA_ROSE: { k = pSmin(cap(.087f, .104f, .103f), len(p - c - V3{ 0, .110f, -.020f }) - .052f, .015f); const V3 q = p - c - V3{ .082f, -.015f, .072f }; f.add(len(q) - .034f - .006f * sinf(atan2f(q.z, q.y) * 5 + len(q) * 90), EM_FEATHER); break; }
        case HA_BERET: k = pSmin(cap(.091f, .108f, .100f), std::max(pEl(p, c + V3{ 0, .02f, -.015f }, { .102f, .098f, .080f }), c.y - .034f - p.y), .02f); f.add(pEl(p, c + V3{ .030f, .012f, .104f }, { .124f, .120f, .042f }), EM_TOP); f.add(sdCaps(p, c + V3{ .030f, .012f, .14f }, c + V3{ .034f, .012f, .165f }, .006f), EM_TOP); break;
        case HA_CURLS: k = std::max(pEl(p, c + V3{ 0, .035f, -.020f }, { .150f, .120f, .175f }), std::min(c.y - .018f - p.y, c.z + .060f - p.z)) + .010f * sinf(p.x * 75) * sinf(p.z * 70 + p.y * 30); k = std::min(k, cap(.094f, .110f, .110f)); break;
        case HA_PIXIE: k = pSmin(cap(.088f, .106f, .106f), sdCaps(p, c + V3{ -.052f, -.066f, .062f }, c + V3{ .040f, -.082f, .082f }, .017f), .015f) + .003f * sinf(p.x * 130 + p.z * 60); break;
        }
        f.add(k * .9f, EM_HAIR);
    }
    PHit map(V3 p) const {
        const float out = std::max(hypotf(p.x, p.y) - .56f, p.z - 2.12f); if (out > .10f) return { out, EM_TOP };
        RmForm f; const V3 s = { fabsf(p.x), p.y, p.z }; const bool her = lady();
        // chest, waist and hips
        float d = pEl(p, { 0, .005f, 1.255f }, { her ? .130f : .165f, her ? .100f : .110f, .175f }); d = pSmin(d, pEl(p, { 0, .01f, 1.06f }, { her ? .098f : .140f, her ? .080f : .105f, .15f }), .05f);
        d = pSmin(d, pEl(p, { 0, .015f, .925f }, { her ? .138f : .142f, .112f, .125f }), .05f); d = pSmin(d, sdCaps(s, { 0, .01f, 1.375f }, { her ? .125f : .165f, .01f, 1.375f }, her ? .042f : .058f), .04f);
        const float turn = atan2f(p.y, p.x); int m = EM_TOP;
        if (L.wear == WR_LEATHER) m = p.z < .97f ? EM_BOTTOM : EM_TRIM; else if (L.wear == WR_JUMP) m = p.y < 0 && p.z > 1.20f && s.x < (p.z - 1.20f) * .32f ? EM_TRIM : EM_TOP; else if (L.wear == WR_DENIM) m = p.z < 1.0f ? EM_BOTTOM : EM_TRIM;
        else if (gown()) m = p.z > 1.335f + .02f * cosf(p.x * 40) && !(fabsf(s.x - .085f) < .011f) ? EM_SKIN : EM_TOP; else if (L.wear == WR_TAILS || L.wear == WR_SUIT) m = p.y < 0 && s.x < .012f + .16f * sat(p.z - 1.06f) ? EM_TRIM : p.z < .90f ? EM_BOTTOM : EM_TOP; else if (L.wear == WR_VEST) m = p.z < .97f ? EM_BOTTOM : s.x > .15f ? EM_TRIM : EM_TOP;
        f.add(d, m);
        if (L.wear == WR_TAILS) { f.add(std::max(std::max(pEl(p, { 0, .02f, .98f }, { .160f, .135f, .34f }), .02f - p.y), std::max(.55f - p.z, .012f * smooth(.95f, .6f, p.z) - s.x)) * .8f, EM_TOP); f.add(pEl(s, { .022f, -.105f, 1.425f }, { .024f, .012f, .015f }), EM_DARK); }
        if (L.wear == WR_SUIT) f.add(std::max(pEl(p, { 0, .012f, .97f }, { .160f, .130f, .21f }), p.z - 1.0f) * .9f, EM_TOP);
        switch (L.wear) {
        case WR_LEATHER: f.add(std::max(std::max(d - .014f, .965f - p.z), p.y < .02f ? .030f + .14f * sat(p.z - 1.0f) - s.x : -1.f) * .8f, EM_TOP); f.add(sdCaps(s, { .045f, -.088f, 1.375f }, { .078f, .010f, 1.450f }, .019f), EM_TOP); f.add(std::max(d - .004f, fabsf(p.z - .962f) - .014f), EM_DARK); break;
        case WR_KNIT: f.add(slab(hypotf(p.x, p.y - .010f) - .056f - .002f * sinf(turn * 26), p.z - 1.448f, .034f, .012f), EM_TOP); f.add(std::max(d - .007f, fabsf(p.z - .995f) - .015f), EM_DARK); break;
        case WR_JUMP: f.add(std::max(d - .009f, fabsf(p.z - 1.055f) - .020f), EM_DARK); f.add(sdBox(p - V3{ 0, -.082f, 1.055f }, { .020f, .010f, .016f }) - .003f, EM_GOLD); f.add(sdCaps(s, { .012f, -.098f, 1.245f }, { .062f, -.030f, 1.440f }, .013f), EM_TOP); break;
        case WR_RAIN: {
            const float R = .150f + .085f * smooth(1.06f, .55f, p.z) + .030f * smooth(1.08f, 1.26f, p.z) - .085f * smooth(1.24f, 1.38f, p.z), q = hypotf(p.x, p.y * 1.15f) - R - .006f * sinf(turn * 9) * smooth(1.0f, .6f, p.z); f.add(pSmin(std::max(q * .85f, fabsf(p.z - .91f) - .45f), sdCaps(s, { 0, .01f, 1.385f }, { .125f, .01f, 1.375f }, .058f), .04f), EM_TOP);
            f.add(std::max(q - .007f, fabsf(p.z - 1.06f) - .018f) * .85f, EM_DARK); f.add(sdBox(p - V3{ 0, -.142f, 1.06f }, { .018f, .008f, .018f }) - .003f, EM_GOLD); if (p.y < 0) for (float z : { .84f, .95f, 1.17f, 1.27f }) f.add(len(p - V3{ .045f, -sqrtf(std::max(0.f, (R + .006f) * (R + .006f) - .002f)) / 1.15f, z }) - .011f, EM_DARK);
            f.add(sdCaps(s, { .030f, -.090f, 1.375f }, { .075f, .0f, 1.455f }, .022f), EM_TOP); break; }
        case WR_DENIM: f.add(std::max(d - .009f, std::max(std::max(s.x - .080f, p.y), fabsf(p.z - 1.13f) - .15f)) * .9f, EM_BOTTOM); f.add(std::max(d - .009f, std::max(fabsf(s.x - .070f) - .014f, 1.25f - p.z)) * .9f, EM_BOTTOM); f.add(std::max(d - .010f, fabsf(p.z - .995f) - .016f) * .9f, EM_BOTTOM); f.add(len(s - V3{ .070f, -.108f, 1.262f }) - .012f, EM_GOLD); f.add(std::max(d - .014f, std::max(std::max(s.x - .042f, p.y), fabsf(p.z - 1.17f) - .040f)) * .9f, EM_BOTTOM); break;
        }
        if (L.wear == WR_COOK) f.add(sdCaps(s, { 0, -.075f, 1.435f }, { .05f, -.045f, 1.455f }, .020f), EM_TRIM);
        // legs, or what covers them
        if (skirt()) {
            const bool ball = L.wear == WR_BALL; const float wide = L.wear == WR_MAID ? .235f : ball ? .385f : L.wear == WR_KNIT ? .185f : .205f, R = mixf(wide, .128f, smooth(ball ? .22f : .05f, .98f, p.z)) + .010f * sinf(turn * 11) * smooth(.9f, .3f, p.z), y = p.y - .012f, o = std::max((hypotf(p.x, y * 1.12f) - R) * .8f, fabsf(p.z - .53f) - .47f); f.add(pSmin(o, d + .004f, .02f), p.z > 1.335f ? EM_SKIN : EM_BOTTOM);
            if (L.wear == WR_MAID) f.add(std::max(std::max((hypotf(p.x, y * 1.12f) - R - .008f) * .8f, fabsf(p.z - .66f) - .33f), std::max(s.x - .115f, p.y)), EM_WHITE), f.add(std::max(d - .008f, std::max(std::max(s.x - .070f, p.y), fabsf(p.z - 1.15f) - .17f)), EM_WHITE);
            for (float x : { -.07f, .07f }) f.add(pEl(p, { x, -.16f - x * stride * .5f, .035f }, { .034f, .070f, .030f }), EM_SHOE);
        } else for (float x : { -1.f, 1.f }) {
            const float a = x * stride; const V3 hip = { x * .078f, .01f, .90f }, knee = { x * .084f, -.03f - .11f * a, .50f }, foot = { x * .088f, .02f - .20f * a, .075f + .03f * std::max(0.f, -a) };
            const bool slim = L.wear >= WR_LEATHER || L.wear == WR_COAT; const float r = L.wear == WR_DENIM ? .064f : slim ? .054f : .068f, hem = L.wear == WR_JUMP ? .072f : r - .016f; f.add(pSmin(rmTube(p, hip, knee, r + .012f, r - .010f), rmTube(p, knee, foot, r - .010f, hem), .02f), EM_BOTTOM); if (L.wear == WR_LEATHER || L.wear == WR_RAIN) f.add(rmTube(p, knee + (foot - knee) * .35f, foot, .052f, .044f), EM_SHOE);   // boots
 f.add(pEl(p, foot + V3{ 0, -.055f, -.035f }, { .046f, .110f, .042f }), L.wear == WR_ARMOR ? EM_TOP : EM_SHOE);
        }
        if (L.wear == WR_COAT) { const float R = .195f + .05f * smooth(1.2f, .5f, p.z), o = std::max((hypotf(p.x, p.y * 1.2f) - R) * .85f, fabsf(p.z - .93f) - .47f); f.add(pSmin(o, sdCaps(s, { 0, .01f, 1.40f }, { .12f, .0f, 1.38f }, .085f), .05f) + .010f * sinf(p.z * 80 + 3 * sinf(turn * 9)) * sinf(turn * 23), p.y < 0 && s.x < .012f ? EM_DARK : EM_FUR); }
        if (L.wear == WR_ARMOR) { f.add(pEl(s, { .195f, .01f, 1.40f }, { .080f, .080f, .070f }), EM_TOP); f.add(slab(hypotf(p.x, p.y * 1.1f) - .165f, p.z - .93f, .035f, .01f), EM_TRIM); f.add(sdCaps(p, { -.29f, -.09f, .02f }, { -.29f, -.09f, 1.95f }, .013f), EM_GOLD); f.add(std::max(fabsf(p.y + .09f) - .012f, fabsf(p.x + .29f) * 2.2f + fabsf(p.z - 1.98f) - .15f) * .5f, EM_METAL); }
        // from far away an arm or the head is only a ball: that is what makes it fast
        auto near_ = [&](V3 c, float r) { const float b = len(p - c) - r; if (b < .10f) return true; f.add(b, EM_TOP); return false; };
        auto limb = [&](V3 q, int pose, float swing) {       // an arm that holds nothing stays close to the body
            if (pose == AR_HANG || pose == AR_HIP) { const float b = sdCaps(q, { .235f, -.03f, .80f }, { .175f, .01f, 1.38f }, .25f); if (b > .08f) { f.add(b, EM_TOP); return; } } else if (!near_({ q.x == p.x ? .24f : -.24f, -.08f, 1.20f }, .50f)) return; arm(f, q, pose, swing);
        };
        limb({ -p.x, p.y, p.z }, L.right, stride); limb(p, L.left, -stride); if (near_({ 0, .02f, 1.62f }, .27f)) head(f, p); f.o.d *= .85f; return f.o;
    }
};

// ------------------------------------------------------------------ the owner
struct EpFace { float look = 0, lids = .45f; bool glad = false; };   // look: -1 to 1, to his right and to his left
static float epLine(float x, float z, float ax, float az, float bx, float bz) { const float dx = bx - ax, dz = bz - az, t = sat(((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz)); return hypotf(x - ax - dx * t, z - az - dz * t); }
static float epFold(V3 p) { const float x = fabsf(p.x); return std::min(epLine(x, p.z, .098f, -.115f, .134f, -.190f), epLine(x, p.z, .134f, -.190f, .146f, -.250f)); }   // how far it is to the fold from his nose past his mouth
static PHit epHead(V3 p, const EpFace& s) {                 // about one unit from chin to hair
    RmForm f; const V3 m = { fabsf(p.x), p.y, p.z };
    auto dent = [&](float dist, float wide, float deep) { return deep * expf(-dist * dist / (wide * wide)); };
    float d = pEl(p, { 0, .03f, .08f }, { .385f, .43f, .45f }); d = pSmin(d, pEl(p, { 0, -.09f, -.20f }, { .265f, .285f, .25f }), .10f);
    // the jaw: down from the ear, a corner, and straight to a square chin
    d = pSmin(d, sdCaps(m, { .318f, .03f, -.06f }, { .272f, -.02f, -.275f }, .046f), .09f); d = pSmin(d, sdCaps(m, { .272f, -.02f, -.275f }, { .090f, -.315f, -.440f }, .052f), .085f); d = pSmin(d, rmBlock(p, { 0, -.325f, -.440f }, { .095f, .055f, .055f }, .04f), .04f);
    d = pSmin(d, pEl(p, { 0, -.285f, -.27f }, { .135f, .105f, .115f }), .06f);
    // the nose: a straight narrow bridge, a small tip that points down a little, and the wings
    d = pSmin(d, sdCaps(p, { 0, -.385f, .12f }, { 0, -.474f, -.070f }, .041f), .045f); d = pSmin(d, sdCaps(p, { 0, -.482f, -.088f }, { 0, -.476f, -.128f }, .040f), .025f); d = pSmin(d, pEl(m, { .052f, -.430f, -.108f }, { .034f, .048f, .032f }), .022f);
    d = pSmin(d, sdCaps(m, { .215f, -.275f, -.035f }, { .335f, -.09f, .0f }, .040f), .06f); d = pSmin(d, pEl(m, { .15f, -.33f, .205f }, { .13f, .07f, .035f }), .05f); d = pSmin(d, pEl(m, { .395f, .05f, .01f }, { .055f, .10f, .135f }), .03f); d = pSmin(d, sdCaps(p, { 0, .06f, -.4f }, { 0, .10f, -.85f }, .20f), .035f);
    d = pSmin(d, pEl(m, { .200f, -.150f, -.170f }, { .105f, .150f, .180f }), .07f);   // cheeks: flat and firm
    // heavy lids that hang down on the outside, and a bag under each eye. He is about 45
    d = pSmin(d, sdCaps(m, { .085f, -.405f, .142f }, { .240f, -.345f, .092f }, .024f), .02f);
    const float bow = 1 - std::min(1.6f, (m.x - .155f) * (m.x - .155f) / .0064f); const V3 b = { m.x, m.y + .022f * bow, m.z + .024f * bow };   // straight here is a hanging arc on his face
    d = pSmin(d, sdCaps(b, { .085f, -.385f, .012f }, { .218f, -.342f, .012f }, .020f), .022f);
    // creases, seen from the front: how far it is to a line there
    if (p.y < -.15f) {
        d += dent(epFold(m), .012f, .017f);
        d += dent(epLine(b.x, b.z, .080f, -.018f, .225f, -.012f), .007f, .007f) + dent(epLine(b.x, b.z, .100f, -.042f, .205f, -.036f), .010f, .004f);
        d += dent(epLine(m.x, m.z, .024f, .165f, .030f, .235f), .009f, .006f);   // a frown
    }
    // a crease above the chin
    d += dent(sdCaps(m, { 0, -.385f, -.375f }, { .06f, -.365f, -.370f }, 0), .022f, .012f);
    // the mouth is a part of the skin: two lips and the line between them
    const float mw = s.glad ? .135f : .110f, mz = p.z + .285f - (s.glad ? 2.2f : .5f) * p.x * p.x, mr = hypotf(p.x / mw, mz / (s.glad ? .046f : .034f)); const bool mouth = mr < 1 && p.y < -.2f;
    if (mouth) d += (s.glad && mr < .72f ? .006f : -.012f * (1 - mr * mr)) + (s.glad ? 0 : dent(mz, .006f, .014f));
    d += .0018f * sinf((p.z + .12f * p.x * p.x) * 85) * smooth(.24f, .29f, p.z) * smooth(.46f, .40f, p.z) * smooth(-.2f, -.3f, p.y); f.add(d, !mouth ? EH_FACE : s.glad && mr < .72f ? EH_TOOTH : EH_LIP);
    for (float x : { -.150f, .150f }) { const V3 c = { x, -.335f, .085f }; f.add(pEl(p, c, { .085f, .075f, .062f }), EH_EYE); f.add(len(p - c - V3{ s.look * .042f, -.060f, -.004f }) - .032f, EH_PUPIL); f.add(std::max(pEl(p, c, { .098f, .098f, .078f }), c.z + .066f - .115f * s.lids - .38f * (m.x - .150f) - p.z), EH_SKIN); f.add(std::max(pEl(p, c, { .096f, .094f, .074f }), p.z - c.z + .042f), EH_SKIN); }
    // eyebrows: low, dark and almost straight, thin at the outer end
    const float up = s.glad ? .04f : 0; f.add((pSmin(rmTube(m, { .058f, -.400f, .180f + up }, { .175f, -.402f, .208f + up }, .023f, .027f), rmTube(m, { .175f, -.402f, .208f + up }, { .290f, -.338f, .188f + up * .5f }, .027f, .014f), .01f) + .0022f * sinf(m.x * 210 - p.z * 130)) * .8f, EH_BROW);
    // going gray, combed back, all of it his own
    { const float front = std::min(-.235f - p.y, .375f - p.z); float k = std::max(pEl(p, { 0, .09f, .17f }, { .435f, .47f, .465f }), front); k = pSmin(k, sdCaps(m, { 0, -.24f, .47f }, { .20f, -.12f, .50f }, .085f), .07f); k = std::max(k, -.12f - p.z); f.add((k + .008f * sinf(p.x * 60 + p.z * 9)) * .85f, EH_HAIR); f.add(sdCaps(m, { .385f, -.07f, .12f }, { .365f, -.11f, -.12f }, .035f), EH_HAIR); }
    // his sunglasses are up there. It is night
    for (float x : { -.155f, .155f }) { const V3 q = p - V3{ x, -.375f, .485f }; const float a = .75f, y = q.y * cosf(a) - q.z * sinf(a), z = q.y * sinf(a) + q.z * cosf(a); const float r = hypotf(q.x / .135f, z / .105f); f.add(std::max((r - 1) * .10f, fabsf(y) - .014f), r > .86f ? EH_CHAIN : EH_LENS); }
    f.add(sdCaps(p, { -.04f, -.40f, .49f }, { .04f, -.40f, .49f }, .014f), EH_CHAIN); f.add(sdCaps(m, { .27f, -.31f, .49f }, { .43f, -.02f, .20f }, .013f), EH_CHAIN);
    return f.o;
}
// The phone where he holds it: half its width and half its depth. It is much deeper than wide, as they were
static const float EP_WIDE = .024f, EP_DEEP = .030f;
// His right hand around it, 0, 0, 0 is the middle: the palm at -x, four fingers around the back (-y), the thumb on the keys (+y)
struct EpFist {
    static const int BENDS = 8; V3 finger[4][BENDS + 1], thumb[4];
    static V3 on(float deg, float z, float off) {            // the point in this direction that is so far away from the phone
        const float c = cosf(deg * PI_ / 180), s = sinf(deg * PI_ / 180); float r = .12f; for (int i = 0; i < 30; i++) r -= sdBox({ c * r, s * r, 0 }, { EP_WIDE - .006f, EP_DEEP - .006f, 1 }) - .006f - off; return { c * r, s * r, z };
    }
    EpFist() {
        for (int i = 0; i < 4; i++) { const float z = .033f - i * .0222f, end = i == 3 ? 322.f : i == 0 ? 334.f : 342.f; for (int j = 0; j <= BENDS; j++) finger[i][j] = on(mixf(196, end, j / (float)BENDS), z - .006f * j / BENDS, .0095f); }
        static const float T[4][2] = { { 168, .004f }, { 140, .010f }, { 118, .017f }, { 88, .024f } }; for (int j = 0; j < 4; j++) thumb[j] = on(T[j][0], T[j][1], .0110f);
    }
    float at(V3 p) const {
        float d = pEl(p, { -EP_WIDE - .012f, .004f, -.004f }, { .019f, .036f, .044f });
        for (auto& F : finger) { float g = 9; for (int j = 0; j < BENDS; j++) g = std::min(g, sdCaps(p, F[j], F[j + 1], .0112f - .0003f * j)); d = pSmin(d, g, .0035f); }
        float t = 9; for (int j = 0; j < 3; j++) t = std::min(t, sdCaps(p, thumb[j], thumb[j + 1], .0135f - .001f * j)); return pSmin(d, t, .010f);
    }
};
static float epFist(V3 p) { static const EpFist F; return F.at(p); }
// The first one there was: a long deep box, the ear and the chin stand out and the keys lie in between. Standing up, the keys look along +y
static void epPhone(RmForm& f, V3 p) {
    const float out = sat((p.z - .098f) / .026f) + sat((-.012f - p.z) / .026f), front = EP_DEEP + .015f * out, back = -EP_DEEP - .004f, mid = p.z - .060f;
    float d = (sdBox({ p.x, p.y - (front + back) / 2, mid }, { EP_WIDE - .005f, (front - back) / 2 - .005f, .120f }) - .005f) * .84f; const float cup = pEl(p, { 0, .049f, .153f }, { .015f, .012f, .020f }); d = std::max(d, -cup);
    const bool face_ = p.y > front - .014f && fabsf(p.x) < EP_WIDE - .0045f && p.z > -.058f && p.z < .178f, seam = fabsf(p.x) > EP_WIDE - .003f && (fabsf(p.y - .012f) < .0010f || fabsf(p.y + .020f) < .0010f);
    const bool holes = face_ && fabsf(p.z - .153f) < .010f && fabsf(p.x) < .008f && hypotf(fractf(p.x / .005f + .5f) - .5f, fractf(p.z / .005f) - .5f) < .27f;
    f.add(d, holes || seam ? EM_DARK : face_ ? EH_PANEL : EH_PHONE);
    if (p.y > .02f) {
        const float col = clampv(roundf(p.x / .0132f), -1.f, 1.f), row = clampv(roundf((.088f - p.z) / .0142f), 0.f, 6.f); f.add(sdBox({ p.x - col * .0132f, p.y - EP_DEEP - .0005f, p.z - .088f + row * .0142f }, { .0030f, .0018f, .0030f }) - .0008f, row == 3 && col < 0 ? EH_STOP : EH_KEY);
        const V3 q = { p.x, p.y - front, p.z - .110f }; f.add(sdBox(q, { .0165f, .0006f, .0060f }) * .8f - .0006f, EM_DARK); const float n = clampv(roundf(p.x / .0055f), -2.f, 2.f); f.add(sdBox({ p.x - n * .0055f, q.y - .0008f, q.z }, { .0013f, .0004f, .0030f }) * .8f - .0004f, EH_LED);   // the number
        f.add(sdBox({ p.x, p.y - front, p.z + .040f }, { .0110f, .0004f, .0016f }) - .0005f, EH_KEY); f.add(sdBox({ p.x, p.y - front, p.z + .051f }, { .0045f, .0004f, .0012f }) - .0006f, EM_DARK);
    }
    // the antenna: on the far corner, thick at first
    const V3 a = { -.009f, -.017f, 0 }; f.add(slab(hypotf(p.x - a.x, p.y - a.y) - .0115f, p.z - .188f, .007f, .002f), EM_DARK); f.add(rmTube(p, a + V3{ 0, 0, .19f }, a + V3{ 0, 0, .205f }, .0105f, .0082f), EH_RUBBER); f.add(rmTube(p, a + V3{ 0, 0, .205f }, a + V3{ 0, 0, .250f }, .0082f, .0080f), EH_RUBBER); f.add(rmTube(p, a + V3{ 0, 0, .250f }, a + V3{ 0, 0, .262f }, .0080f, .0050f), EH_RUBBER); f.add(sdCaps(p, a + V3{ 0, 0, .26f }, a + V3{ 0, 0, .335f }, .0048f), EH_RUBBER);
}
struct EpHost {                                              // on the title: his back at the wall, the phone beside his face
    static constexpr float HEAD = .245f, LOOKS = 1.05f, TURN = -.86f;   // TURN: the keys look at him, we get the side of the phone
    static V3 phone() { return { -.125f, -.265f, 1.375f }; }
    static V3 head(V3 p) { return hvSpin(p - V3{ .015f, -.015f, 1.665f }, LOOKS) * (1 / HEAD); }
    static bool isHead(int m) { return m >= EH_SKIN && m <= EH_BROW; }
    static PHit map(V3 p) {
        RmForm f; const V3 s = { fabsf(p.x), p.y, p.z };
        float d = pEl(p, { 0, .0f, 1.07f }, { .185f, .160f, .20f }); d = pSmin(d, pEl(p, { 0, .02f, 1.29f }, { .205f, .135f, .19f }), .07f); d = pSmin(d, sdCaps(s, { 0, .03f, 1.425f }, { .165f, .03f, 1.405f }, .072f), .05f); d = pSmin(d, pEl(p, { 0, .01f, .90f }, { .180f, .140f, .15f }), .05f);
        const float body = d, neck = len(p - V3{ 0, -.030f, 1.505f }) - .088f;   // a white T-shirt with a round neck, and jeans
        f.add(d + (p.z > .98f ? .0025f * sinf(p.z * 60 + p.x * 34) * smooth(1.40f, 1.2f, p.z) : 0) - (neck > 0 && neck < .016f ? .004f : 0), p.z < .955f ? EH_PANTS : neck < 0 ? EH_SKIN : EH_SHIRT); f.add(std::max(d - .006f, fabsf(p.z - .955f) - .020f), EM_DARK); f.add(sdBox(p - V3{ 0, -.158f, .955f }, { .030f, .012f, .022f }) - .004f, EH_CHAIN);
        const float gap = .050f + .20f * sat(p.z - 1.05f), fold = p.z < .945f ? .004f + .0025f * sinf(atan2f(p.y, p.x) * 64) : .005f * sinf(p.z * 42 + p.x * 18); f.add(std::max(std::max(d - .024f + fold, .895f - p.z), p.y < .05f ? gap - s.x : -1.f) * .75f, EH_JACKET);
        f.add(rmTube(s, { .165f, .02f, 1.40f }, { .215f, .02f, 1.37f }, .082f, .080f), EH_JACKET); for (float x : { -1.f, 1.f }) f.add(std::max(pSmin(rmTube(p, { x * .095f, .01f, .88f }, { x * .115f, -.02f, .45f }, .098f, .080f), body, .06f), p.z - .900f), EH_PANTS);
        // the hood lies around his neck and hangs down behind, with a string on each side
        { float k = pSmin(sdCaps(s, { .125f, -.090f, 1.385f }, { .135f, .005f, 1.462f }, .032f), sdCaps(s, { .135f, .005f, 1.462f }, { .0f, .125f, 1.475f }, .046f), .03f); k = pSmin(k, pEl(p, { 0, .165f, 1.36f }, { .150f, .065f, .130f }), .04f); f.add((k + .004f * sinf(p.z * 70 + s.x * 40)) * .8f, EH_JACKET); }
        if (p.y < 0) {
            const float side = gap + .030f, low = p.x < 0 ? 1.205f : 1.235f, end = std::max(low - p.z, p.z - 1.395f); f.add(std::max(hypotf(s.x - side, body - .028f) - .0045f, end) * .6f, EH_CORD); f.add(std::max(hypotf(s.x - side, body - .028f) - .0070f, fabsf(p.z - low) - .014f) * .6f, EH_CORD);
            f.add(std::max(hypotf(s.x - gap, body - .020f) - .0040f - .0006f * sinf(p.z * 700),std::max(.900f - p.z, p.z - 1.400f)) * .5f, EH_ZIP);   // it is open
        }
        // his right arm: bent, the phone is up. His left one ends in his pocket
        const V3 c = phone(), wrist = { c.x - .052f, c.y + .055f, c.z - .055f }, elbow = { -.285f, -.080f, 1.125f }; d = pSmin(rmTube(p, { -.225f, .02f, 1.375f }, elbow, .078f, .066f), rmTube(p, elbow, wrist - norm(wrist - elbow) * .040f, .066f, .050f), .03f) + .004f * sinf(p.z * 55 + p.x * 30); f.add(d * .9f, EH_JACKET);
        const float off_ = len(p - c - V3{ 0, 0, .10f }) - .28f; if (off_ > .15f) f.add(off_, EH_PHONE); else f.add(rmTube(p, wrist - norm(wrist - elbow) * .050f, wrist - norm(wrist - elbow) * .022f, .045f, .043f) + .002f * sinf(atan2f(p.y - wrist.y, p.x - wrist.x) * 18), EH_JACKET), f.add(pSmin(rmTube(p, wrist - norm(wrist - elbow) * .05f, c + hvSpin({ -EP_WIDE - .014f, .004f, -.022f }, -TURN), .031f, .028f), epFist(hvSpin(p - c, TURN)), .012f), EH_SKIN), epPhone(f, hvSpin(p - c, TURN));
        const V3 e2 = { .300f, .02f, 1.125f }; f.add((pSmin(rmTube(p, { .225f, .02f, 1.375f }, e2, .078f, .064f), rmTube(p, e2, { .222f, -.090f, .985f }, .064f, .052f), .03f) + .004f * sinf(p.z * 55 - p.x * 30)) * .9f, EH_JACKET);
        f.add(rmTube(p, { .222f, -.090f, .985f }, { .211f, -.092f, .950f }, .044f, .040f) + .002f * sinf(atan2f(p.y + .091f, p.x - .216f) * 18), EH_JACKET); f.add(rmTube(p, { .213f, -.092f, .960f }, { .165f, -.090f, .865f }, .031f, .036f), EH_SKIN);   // into the pocket of his jeans
        f.add(std::max(pSmin(pEl(p, { .158f, -.082f, .830f }, { .066f, .054f, .095f }), rmTube(p, { .095f, .01f, .88f }, { .115f, -.02f, .45f }, .098f, .080f), .03f), p.z - .888f), EH_PANTS);
        const V3 h = head(p); const float away = len(h - V3{ 0, 0, 0 }) - .95f; if (away > .4f) f.add(away * HEAD, EH_SKIN); else { const PHit g = epHead(h, { 1, .42f, false }); f.add(g.d * HEAD, g.m); }
        f.o.d *= .9f; return f.o;
    }
};
// the lower right corner of the game: the phone again, seen by the one who holds it, so the keys are on this side
static const V3 EP_HELD_MID = { -.055f, .02f, .070f }; static const float EP_HELD_SIZE = .54f;   // what the picture of it shows
static PHit epHeld(V3 p) {
    p = hvSpin(p, .40f); RmForm f; epPhone(f, p); const V3 a = { -EP_WIDE - .014f, .010f, -.020f }, b = { -.105f, .10f, -.085f }, c = { -.23f, .26f, -.24f };
    f.add(pSmin(rmTube(p, a, b, .028f, .032f), epFist(p), .012f), EH_SKIN); f.add(rmTube(p, b, b + (c - b) * .18f, .045f, .045f) + .002f * sinf(atan2f(p.z - b.z, p.x - b.x) * 16), EH_JACKET); f.add(rmTube(p, b + (c - b) * .12f, c, .052f, .075f) + .003f * sinf(p.z * 70), EH_JACKET); f.o.d *= .9f; return f.o;
}

// ------------------------------------------------------------------ what everybody is made of
// L: who it is, or nothing for the owner. h: for his head, the place in the coordinates of the head
static HvSkin epSkin(int m, V3 p, V3 n, const EpLook* L) {
    const float g = bNoise(p.x * 30, p.z * 30 + p.y * 24, 301);
    if (L) switch (m) {
    case EM_SKIN: {                                          // the face is painted onto it
        C4 c = mixc(hex(L->skin), hex(0xFFFFFF), .06f * g); const float x = fabsf(p.x), z = p.z - 1.60f; if (p.y > -.05f || z < -.09f || z > .12f) return { c, 14, .10f, 0 };
        if (hypotf((x - .044f) / .024f, (z + .028f) / .020f) < 1) c = mixc(c, hex(L->lip), .25f); if (hypotf((x - .032f) / .0175f, (z - .020f) / .0095f) < 1) c = hypotf(x - .032f, z - .020f) < .008f ? hex(0x100C10) : hex(0xF8F4F0); if (fabsf(z - .031f + (x - .032f) * .12f) < .004f && x > .013f && x < .054f) c = hex(0x201410); if (fabsf(z - .047f) < .005f && x > .012f && x < .054f) c = mulc(hex(L->hairC), .6f);
        if (hypotf(x / .0245f, (z + .056f) / .0105f) < 1) c = fabsf(z + .056f) < .002f ? mulc(hex(L->lip), .45f) : hex(L->lip); return { c, 14, .10f, 0 };
    }
    case EM_TOP: case EM_BOTTOM: { C4 c = mulc(hex(m == EM_TOP ? L->top : L->bottom), .86f + .22f * g);
        switch (L->wear) {
        case WR_LEATHER: return { c, 28, m == EM_TOP ? .55f : .08f, 0 }; case WR_RAIN: return { c, 34, m == EM_TOP ? .45f : .05f, .04f }; case WR_JUMP: return { c, 30, .40f, .04f };
        case WR_BALL: return { hashf((int)floorf(atan2f(p.y, p.x) * 26 + 200), (int)floorf(p.z * 105), 311) > .91f ? mixc(c, hex(0xFFFFFF), .55f) : c, 26, .35f, .03f };   // sequins
        case WR_KNIT: if (m == EM_BOTTOM) { const float t = atan2f(p.y, p.x) * .20f, a = fractf(t * 9 + 5), b = fractf(p.z * 9); if (a < .30f) c = mixc(c, hex(L->trim), .6f); if (b < .30f) c = mixc(c, hex(L->trim), .6f); if (fabsf(a - .65f) < .05f || fabsf(b - .65f) < .05f) c = mixc(c, hex(0xF0E0A0), .6f); } else c = mulc(c, .82f + .22f * fabsf(sinf(p.z * 110)) + .10f * fabsf(sinf(atan2f(p.y, p.x) * 20))); return { c, 5, .03f, .03f };
        case WR_DENIM: c = mulc(c, .80f + .35f * bNoise(p.x * 220, p.z * 60, 312)); return { c, 5, .03f, 0 };
        }
        if (L->wear == WR_ARMOR) return { c, 30, .8f, 0 }; if (L->wear == WR_COOK && m == EM_BOTTOM && (((int)floorf(p.x * 40 + 99) + (int)floorf(p.z * 40)) & 1)) c = hex(0xE8E8E8); if (L->wear == WR_COOK && m == EM_TOP && p.y < 0 && hypotf(fabsf(p.x) - .045f, fractf(p.z * 11) / 11 - .045f) < .009f) c = hex(0x303038); if (L->wear == WR_VEST && m == EM_TOP && p.y < 0 && hypotf(p.x, fractf(p.z * 12) / 12 - .04f) < .009f) c = hex(0xF0D060); return { c, L->wear == WR_GOWN ? 26.f : 6.f, L->wear == WR_GOWN ? .38f : .04f, 0 }; }
    case EM_TRIM: if (L->wear == WR_DENIM) return { p.z > 1.5f ? (hypotf(fractf(p.x * 22 + .5f * ((int)floorf(p.z * 22) & 1)) - .5f, fractf(p.z * 22) - .5f) < .26f ? hex(0xFFFFFF) : hex(L->trim)) : fractf(p.z * 16) < .5f ? hex(0xF4F0E8) : hex(L->trim), 8, .05f, .03f };   // dots on the scarf, stripes on the shirt
        return { L->wear == WR_TAILS && p.y < 0 && fabsf(p.x) < .007f && fractf(p.z * 14) < .22f ? hex(0x202020) : hex(L->trim), 10, .08f, 0 };
    case EM_HAIR: return { mixc(mulc(hex(L->hairC), .62f), mixc(hex(L->hairC), hex(0xFFFFFF), .12f), bNoise(p.x * 70, p.z * 14, 302)), 20, .28f, 0 };
    case EM_SHOE: return { hex(L->wear == WR_GOWN ? L->top : 0x18141C), 24, .4f, 0 }; case EM_METAL: return { hex(0xC8D0DC), 40, 1, 0 }; case EM_GLASS: return { hex(0xD8ECF4), 50, .7f, .4f }; case EM_WINE: return { hex(0xF0C850), 50, .6f, .5f };
    case EM_DARK: return { hex(0x101018), 40, .6f, 0 }; case EM_FUR: return { mixc(mulc(hex(L->top), .60f), hex(L->top), bNoise(p.x * 60, p.z * 45, 303)), 4, 0, .05f }; case EM_WHITE: return { mixc(hex(0xF8F8F4), hex(0xD8D8DC), g * .5f), 5, 0, .05f };
    case EM_GOLD: return { hex(0xE0A838), 26, .6f, 0 }; case EM_FEATHER: return { mixc(hex(0xA01828), hex(0xF05058), bNoise(p.x * 50, p.z * 70, 304)), 4, 0, .05f };
    }
    switch (m) {
    case EH_FACE: {                                          // the last shave was three days ago. In the coordinates of the head
        C4 c = mixc(hex(0xC87440), hex(0xE09860), g); const float x = fabsf(p.x), front = sat((-.05f - p.y) / .28f);
        float k = smooth(.04f, -.04f, p.z + .10f + .13f * front) * smooth(-.66f, -.54f, p.z); if (p.y < -.30f && x < .15f) k = std::max(k, smooth(-.145f, -.175f, p.z) * smooth(.15f, .12f, x)); if (p.y < -.435f && p.z > -.175f) k = 0;
        const float hair = bNoise(atan2f(p.x, .05f - p.y) * 60 + 200, p.z * 150 + (p.z < -.47f ? p.y * 150 : 0), 309); if (p.y < -.15f) { const float q = epFold(p) / .012f; c = mixc(c, hex(0x5C2C18), .28f * expf(-q * q)); } c = mixc(c, hex(0x5C5858), k * (.24f + .50f * smooth(.45f, .75f, hair))); if (hair < .22f) c = mixc(c, hex(0xD8D8D8), k * .35f);
        if (p.y < -.25f && hypotf((x - .155f) / .095f, (p.z + .015f) / .040f) < 1) c = mixc(c, hex(0x8C4840), .16f);   // and he has not slept either
        return { c, 18, .16f * (1 - k), 0 };
    }
    case EH_BROW: return { mixc(hex(0x38302C), hex(0x8C8680), bNoise(p.x * 60, p.z * 90, 310)), 10, .08f, 0 };
    case EH_SKIN: { C4 c = mixc(hex(0xC87440), hex(0xE09860), g); return { c, 18, .20f, 0 }; }   // he is from Florida, and it shows
    case EH_HAIR: return { mixc(hex(0x50545C), hex(0xC4C8CC), bNoise(p.x * 26, p.z * 5 + p.y * 5, 305)), 16, .25f, 0 }; case EH_EYE: return { hex(0xF0E8D8), 40, .3f, .2f }; case EH_PUPIL: return { hex(0x100804), 40, .5f, 0 }; case EH_LIP: return { hex(0x90483C), 10, .1f, 0 }; case EH_TOOTH: return { hex(0xFFFFFF), 30, .4f, .4f };
    case EH_JACKET: return { mulc(hex(0xCCBC98), .92f + .1f * bNoise(p.x * 220, p.z * 220 + p.y * 150, 306)), 4, 0, 0 };
    case EH_PANTS: {                                         // jeans: worn pale on the front, with a yellow seam along the pocket
        C4 c = mixc(hex(0x24406C), hex(0x6C94C4), sat(.25f + .45f * g * sat(-n.y) + .25f * bNoise(p.x * 260, p.z * 70, 307))); if (p.x > .085f && p.y < 0 && (fabsf(p.z - .872f) < .0025f || fabsf(p.z - .880f) < .0025f)) c = hex(0xE0A040); return { c, 5, .03f, 0 };
    }
    case EH_SHIRT: return { hex(0xF8F8FC), 5, .02f, .06f }; case EH_ZIP: return { hex(0xC8CCD8), 40, .8f, 0 }; case EH_CORD: return { hex(0xF4F0E4), 5, .05f, .05f };
    case EH_CHAIN: return { hex(0xF0B838), 30, .8f, 0 }; case EH_LENS: return { hex(0x382048), 50, .9f, 0 }; case EH_PHONE: return { mixc(hex(0xA4A498), hex(0xBCBCB0), g), 16, .18f, 0 }; case EH_PANEL: return { hex(0x383A42), 24, .3f, 0 }; case EH_STOP: return { hex(0xE02818), 20, .3f, .2f }; case EH_KEY: return { hex(0xF0F0E8), 20, .2f, .12f }; case EH_LED: return { hex(0xFF2818), 20, .3f, .7f }; case EH_RUBBER: return { hex(0x28282E), 14, .3f, 0 }; case EM_DARK: return { hex(0x2C1C14), 20, .3f, 0 };
    }
    return { hex(0xFF00FF), 5, 0, 0 };
}
