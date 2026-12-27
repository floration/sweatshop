// simp_icons.h - twelve ideas for the desktop icon of SimpCity 2027, to choose from. Same rules as in icons98.h. The one that is
// chosen moves into SET98 there. "simp" in obj\autotest paints them all into test_results\simp_icons.png.
#pragma once

// a tower as SimCity 2000 stood them there: two walls and a roof, two dots to the side for each one down. hw: half its width, even
static void tower98(Pen98& p, int cx, int top, int hw, int h, Dye left, Dye right, Dye roof, u32 lit, u32 unlit, u32 seed = 1) {
    auto wall = [&](int i) { return top + hw / 2 + std::min(i, 2 * hw - 1 - i) / 2; };
    for (int i = 0; i < 2 * hw; i++) {
        const int m = std::min(i, 2 * hw - 1 - i), x = cx - hw + i;
        for (int y = top + hw / 2 - 1 - m / 2; y < wall(i); y++) p.px(x, y, roof);
        for (int y = 0; y < h; y++) p.px(x, wall(i) + y, i < hw ? left : right);
    }
    p.end(ID, IK); if (lit == INO) return;
    Rng g(seed); for (int i = 1; i < 2 * hw - 1; i += 2) { const int c = i < hw ? i : i + (hw & 1); for (int y = 2; y + 2 < h; y += 3) p.rc(cx - hw + c, wall(c) + y, 1, 2, g.ch(.6f) ? lit : unlit); }
    p.flat();
}
static bool inHeart(float u, float v) { const float a = u * u + v * v - 1; return a * a * a - u * u * v * v * v <= 0; }
static void heart98(Pen98& p, float cx, float cy, float s) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const float u = (x - cx) / s, v = (cy - y) / s; if (!inHeart(u, v)) continue; const float t = u - v; p.px(x, y, t < .25f ? Dye(IR) : t < .85f ? Dye(IR, IM) : Dye(IM)); }
    p.end(IM, IK);
}
static void ringLight98(Pen98& p, float cx, float cy, float r, float hole) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const float d = hypotf(x - cx, y - cy); if (d <= r && d >= hole) p.px(x, y, d > r - 1 || d < hole + 1 ? Dye(IY, IW) : Dye(IW)); }
    p.end(IO, IK);
}
static void rows98(Pen98& p, int x, int y, std::initializer_list<const char*> l) { for (auto* s : l) p.row(x, y++, s); }
// houses from the side, as high as the digits say, three dots wide each
static void skyline98(Pen98& p, int x0, int ground, const char* high, int unit = 2) {
    static const u32 C[] = { IB, IU, ID, IM }; Rng g(5);
    for (int k = 0; high[k]; k++) for (int x = 0; x < 4; x++) for (int y = 0; y < (high[k] - '0') * unit; y++) p.px(x0 + k * 4 + x, ground - y, x == 3 ? Dye(IK) : (x & 1) && y % 3 == 1 && y > 1 && g.ch(.75f) ? Dye(IY) : Dye(C[k % 4]));
}

static const struct { const char* name; Draw98 f; } SIMP_ICONS[] = {
    { "Heart Tower", [](Pen98& p) {
        tower98(p, 15, 10, 10, 10, IB, IN9, IS, IY, IC, 4); p.rc(14, 9, 2, 6, ID); p.end(ID, IK); heart98(p, 14.5f, 7, 5.6f); p.rc(11, 4, 2, 2, IW); p.flat(); } },
    { "City Block", [](Pen98& p) {
        p.pg({ { 0, 23 }, { 15, 16 }, { 16, 16 }, { 31, 23 }, { 16, 30 }, { 15, 30 } }, IO); p.pg({ { 0, 22 }, { 15, 15 }, { 16, 15 }, { 31, 22 }, { 16, 29 }, { 15, 29 } }, Dye(IG, IE)); p.flat(); p.ln(8, 18, 23, 26, ID, 2); p.ln(23, 18, 8, 26, ID, 2); p.flat();
        tower98(p, 16, 8, 6, 9, IC, IB, IW, IN9, IW, 3); p.rc(15, 6, 2, 5, IK); p.flat(); rows98(p, 12, 1, { ".RR.RR.", "RWRRRRM", "RRRRRRM", ".RRRRM.", "..RRM..", "...M..." }); p.end(IK, IK); tower98(p, 7, 14, 4, 6, IR, IM, IS, IY, IW, 2); tower98(p, 24, 12, 4, 8, IW, IS, ID, IB, IY, 6); tower98(p, 16, 21, 4, 3, IY, IO, IR, INO, INO); } },
    { "Gillian", [](Pen98& p) {   // the fish of the title picture
        p.el(15.5f, 15.5f, 12, 12, IN9); p.flat(); ringLight98(p, 15.5f, 15.5f, 14.6f, 11.6f); const Dye fin(IR, IY);
        p.pg({ { 11, 11 }, { 9, 5 }, { 13, 7 }, { 15, 3 }, { 16, 3 }, { 18, 7 }, { 22, 5 }, { 20, 11 } }, fin); p.end(IM, IK); p.pg({ { 10, 14 }, { 5, 11 }, { 6, 15 }, { 4, 18 }, { 10, 20 } }, fin); p.end(IM, IK); p.pg({ { 21, 14 }, { 26, 11 }, { 25, 15 }, { 27, 18 }, { 21, 20 } }, fin); p.end(IM, IK);
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const float u = (x - 15.5f) / 7, v = (y - 16.5f) / 8.4f; if (u * u + v * v <= 1) p.px(x, y, u + v < -.75f ? Dye(IC, IW) : u + v < .35f ? Dye(IC) : u + v < .8f ? Dye(IC, IT) : Dye(IT)); } p.end(IT, IK);
        for (int x : { 11, 17 }) { p.rc(x, 12, 4, 4, IY); p.rc(x + 1, 11, 2, 6, IY); p.end(IK, IK); p.rc(x + 1, 13, 2, 2, IK); p.px(x + 1, 13, IW); p.flat(); } p.px(10, 10, IK); p.px(9, 9, IK); p.px(21, 10, IK); p.px(22, 9, IK); p.flat();
        rows98(p, 12, 19, { "..RR.RR.", ".RRRRRRR", "KKKKKKKK", ".MRRRRM.", "..MMMM.." }); p.flat(); } },
    { "Insert Coin", [](Pen98& p) {
        heart98(p, 15.5f, 18.5f, 12); p.ln(5, 13, 8, 9, IW, 2); p.flat();
        for (int y = 0; y < 16; y++) for (int x = 0; x < 32; x++) { const float d = hypotf(x - 15.5f, y - 8.5f); if (d <= 5.8f || (y > 8 && fabsf(x - 15.5f) < 5.6f)) p.px(x, y, d > 4.6f ? Dye(IO) : x + y < 20 ? Dye(IY, IW) : Dye(IY)); } p.end(IO, IK);
        rows98(p, 13, 5, { "..K..", ".KKKK", "K.K..", ".KKK.", "..K.K", "KKKK.", "..K.." }); p.rc(6, 15, 20, 3, IK); p.rc(6, 18, 20, 1, IP); p.flat(); } },
    { "City of Love", [](Pen98& p) {   // the night, seen through a heart
        skyline98(p, 0, 31, "7879:978", 2); u32 town[1024]; std::copy_n(p.l, 1024, town); std::fill_n(p.l, 1024, INO); auto in = [](int x, int y, float s) { return inHeart((x - 15.5f) / s, (17 - y) / s); };
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) if (in(x, y, 13.2f)) p.px(x, y, IR); p.end(IM, IK);
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) if (in(x, y, 10.6f)) p.px(x, y, town[y * 32 + x] != INO ? Dye(town[y * 32 + x]) : Dye(IN9)); p.flat(); p.px(9, 8, IW); p.px(13, 10, IW); p.px(22, 7, IW); p.px(19, 10, IW); p.ln(4, 10, 6, 6, IW); p.px(7, 5, IW); p.flat(); } },
    { "LIVE", [](Pen98& p) {   // the sign on the roof
        for (int x : { 6, 23 }) { p.rc(x, 17, 2, 9, ID); p.end(ID, IK); } p.rc(1, 25, 30, 6, IM); p.end(ID, IK, true); for (int x = 4; x < 29; x += 5) p.rc(x, 27, 3, 3, x == 14 ? IK : IY); p.flat();
        auto lean = [](int x) { return (31 - x) / 6; };                             // it leans, like the one of the title
        for (int y = 0; y < 16; y++) for (int x = 0; x < 30; x++) p.px(x + 1, y + 1 + lean(x), y < 2 || y > 13 || x < 2 || x > 27 ? Dye(IK) : Dye(IR)); p.end(ID, IK);
        for (int x = 0; x < 30; x += 3) for (int y : { 0, 14 }) p.rc(x, y + 1 + lean(x + 1), 2, 2, (x / 3 + y / 7) & 1 ? IY : IO); for (int y = 4; y < 13; y += 4) { p.rc(1, y + 1 + lean(1), 2, 2, IY); p.rc(29, y + 1 + lean(29), 2, 2, IY); } p.flat();
        static const char* const A[] = { "WW...WW.WW..WW.WWWW", "WW...WW.WW..WW.WW..", "WW...WW.WW..WW.WW..", "WW...WW.WW..WW.WWW.", "WW...WW.WW..WW.WW..", "WW...WW..WWWW..WW..", "WWWW.WW...WW...WWWW" };
        for (int y = 0; y < 7; y++) for (int x = 0; A[y][x]; x++) if (A[y][x] == 'W') p.px(x + 6, y + 6 + (x < 5 ? 4 : x < 7 ? 3 : x < 15 ? 2 : 1), IW);   // each letter stands straight
        p.end(IM, IM); } },
    { "The Walker", [](Pen98& p) {   // the light of the title, on its way through town
        tower98(p, 9, 25, 2, 3, IY, IO, IR, INO, INO); tower98(p, 22, 24, 2, 4, IW, IS, IB, INO, INO);
        const int legs[3][4] = { { 4, 13, 1, 28 }, { 26, 13, 29, 28 }, { 15, 21, 15, 28 } };
        for (auto& l : legs) { p.ln(15, 20, l[0], l[1], ID, 2); p.end(ID, IK); p.ln(l[0], l[1], l[2], l[3], IS, 2); p.end(ID, IK); p.rc(l[0], l[1], 2, 2, IR); p.end(IM, IK); }
        p.rc(12, 18, 8, 4, IS); p.end(ID, IK, true); p.rc(15, 19, 2, 2, IR); p.flat();
        ringLight98(p, 15.5f, 9, 8.6f, 5.4f); p.el(15.5f, 9, 4.4f, 4.4f, IU); p.flat(); rows98(p, 13, 7, { ".R.R..", "RRRRR.", ".RRR..", "..R..." }); p.flat(); } },
    { "Pocket City", [](Pen98& p) {   // it all happens on a telephone
        p.pg({ { 1, 21 }, { 17, 13 }, { 30, 19 }, { 14, 28 } }, ID); p.pg({ { 1, 20 }, { 17, 12 }, { 30, 18 }, { 14, 27 } }, ID); p.end(ID, IK); p.pg({ { 1, 19 }, { 17, 11 }, { 30, 17 }, { 14, 26 } }, IS); p.end(IW, IK); p.pg({ { 4, 19 }, { 17, 13 }, { 27, 17 }, { 14, 24 } }, Dye(IG, IE)); p.flat(); p.el(25, 20, 1, 1, IK); p.flat();
        tower98(p, 17, 2, 4, 10, IC, IB, IW, IN9, IW, 8); tower98(p, 10, 8, 4, 7, IP, IU, IW, IY, IW, 3); tower98(p, 21, 11, 4, 4, IY, IO, IR, IK, IW, 9); tower98(p, 14, 17, 2, 3, IW, IS, IR, INO, INO); heart98(p, 26, 5, 3.6f); } },
    { "Bulldozer", [](Pen98& p) {   // and what it clears away
        heart98(p, 25.5f, 21, 6); p.rc(4, 3, 9, 2, IY); p.end(IO, IK); p.rc(5, 6, 7, 8, Dye(IC, IW)); p.rc(8, 6, 1, 8, IY); p.end(IO, IK); p.rc(14, 8, 2, 6, ID); p.end(ID, IK);
        p.pg({ { 2, 14 }, { 17, 14 }, { 18, 16 }, { 18, 21 }, { 2, 21 } }, IY); p.end(IO, IK, true); p.rc(3, 19, 15, 2, IO); for (int i = 0; i < 3; i++) p.rc(12 + i * 2, 16, 1, 3, IK); p.flat();
        p.rc(2, 22, 17, 7, ID); p.rc(1, 23, 19, 5, ID); p.end(IK, IK); p.rc(3, 24, 15, 3, IK); for (int x = 2; x < 19; x += 3) { p.px(x, 22, IS); p.px(x, 28, IK); } for (int i = 0; i < 4; i++) { p.rc(3 + i * 4, 24, 3, 3, IS); p.px(4 + i * 4, 25, IK); } p.flat();
        p.ln(12, 24, 20, 24, IO, 2); p.end(IO, IK); p.pg({ { 19, 14 }, { 21, 14 }, { 20, 20 }, { 24, 29 }, { 20, 29 }, { 18, 22 } }, IS); p.end(ID, IK, true); } },
    { "Always Watching", [](Pen98& p) {   // a camera over the roofs
        p.ln(15, 20, 15, 27, ID, 2); p.end(ID, IK); p.ball(15.5f, 12, 11.4f, IW, IS, ID); p.end(ID, IK); p.el(15.5f, 12, 7, 7, ID); p.end(IK, IW); p.el(15.5f, 12, 5.6f, 5.6f, IK); p.flat(); p.el(15.5f, 12, 3.6f, 3.6f, IN9); p.el(16.5f, 13, 1.8f, 1.8f, IB); p.rc(12, 9, 3, 2, IW); p.px(12, 11, IW); p.flat(); p.rc(22, 4, 2, 2, IR); p.end(IM, IK);
        skyline98(p, 0, 30, "56322365", 2); for (int i = 0; i < 1024; i++) { const int y = i / 32; if (p.l[i] != INO && y > 0 && p.l[i - 32] == INO) p.l[i] = IS; } p.flat(); p.ln(0, 31, 31, 31, IK); p.flat(); } },
    { "Payday", [](Pen98& p) {   // the money leaves
        for (int s = 0; s < 2; s++) { auto X = [&](int x) { return (float)(s ? 31 - x : x); }; p.pg({ { X(9), 10 }, { X(7), 4 }, { X(1), 1 }, { X(1), 4 }, { X(3), 6 }, { X(2), 8 }, { X(5), 9 }, { X(5), 11 } }, IW); p.end(ID, IK); }
        p.rc(7, 5, 18, 10, IG); p.end(IE, IK); p.rc(8, 6, 16, 8, Dye(IG, IW)); p.rc(8, 6, 16, 1, IE); p.rc(8, 13, 16, 1, IE); p.rc(8, 6, 1, 8, IE); p.rc(23, 6, 1, 8, IE); p.flat(); rows98(p, 12, 7, { ".RR.RR.", "RRRRRRR", "RRRRRRM", ".RRRRM.", "..RRM..", "...M..." }); p.flat();
        p.pg({ { 3, 18 }, { 27, 18 }, { 28, 20 }, { 28, 29 }, { 3, 29 } }, Dye(IM)); p.end(IM, IK, true); p.rc(3, 18, 24, 3, IK); p.rc(4, 27, 23, 1, IO); for (int x = 4; x < 27; x += 2) { p.px(x, 23, IO); } p.flat(); p.rc(21, 22, 9, 4, IO); p.end(IO, IK); p.rc(23, 23, 2, 2, IY); p.flat(); } },
    { "Ring Light Moon", [](Pen98& p) {
        p.rc(1, 1, 29, 29, IN9); p.end(IS, IK); p.rc(1, 15, 29, 6, Dye(IN9, IU)); p.rc(1, 21, 29, 9, IU); for (auto& s : { Pt{ 4, 4 }, Pt{ 27, 5 }, Pt{ 5, 13 }, Pt{ 26, 14 }, Pt{ 3, 9 } }) p.px((int)s.x, (int)s.y, IW); p.flat(); ringLight98(p, 15.5f, 10.5f, 8, 5); rows98(p, 13, 9, { ".R.R..", "RRRRR.", ".RRR..", "..R..." }); p.flat();
        skyline98(p, 1, 29, "4635264", 2); for (int i = 0; i < 1024; i++) if (i % 32 > 29 || i % 32 < 1) p.l[i] = INO; p.flat(); } },
};
static const int SIMP_ICON_N = (int)(sizeof SIMP_ICONS / sizeof *SIMP_ICONS);
