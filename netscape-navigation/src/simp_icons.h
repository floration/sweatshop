// simp_icons.h - 32 ideas for the desktop icon of SimpCity 2027. Number 30, the Fishy Bank, was chosen and is in icons98.h now.
// Nothing includes this file. It is only kept in case somebody wants one of the others: then copy it into SET98.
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

// ---- what the second round is made of
static void tile98(Pen98& p, Dye ground = Dye(IG, IE), bool roads = true) {
    p.pg({ { 0, 23 }, { 15, 16 }, { 16, 16 }, { 31, 23 }, { 16, 30 }, { 15, 30 } }, IO); p.pg({ { 0, 22 }, { 15, 15 }, { 16, 15 }, { 31, 22 }, { 16, 29 }, { 15, 29 } }, ground); p.flat(); if (roads) { p.ln(8, 18, 23, 26, ID, 2); p.ln(23, 18, 8, 26, ID, 2); p.flat(); }
}
static void phone98(Pen98& p, Dye screen) {                // it lies on its back
    p.pg({ { 1, 21 }, { 17, 13 }, { 30, 19 }, { 14, 28 } }, ID); p.pg({ { 1, 20 }, { 17, 12 }, { 30, 18 }, { 14, 27 } }, ID); p.end(ID, IK); p.pg({ { 1, 19 }, { 17, 11 }, { 30, 17 }, { 14, 26 } }, IS); p.end(IW, IK); p.pg({ { 4, 19 }, { 17, 13 }, { 27, 17 }, { 14, 24 } }, screen); p.flat(); p.el(25, 20, 1, 1, IK); p.flat();
}
static void smallHeart98(Pen98& p, int x, int y) { rows98(p, x, y, { ".RR.RR.", "RWRRRRM", "RRRRRRM", ".RRRRM.", "..RRM..", "...M..." }); p.end(IK, IK); }
static void smallFish98(Pen98& p, int x, int y) {          // Gillian, 13 x 12
    rows98(p, x, y, { "....R.Y.R....", "...RYRYRYR...", "...CWCCCCC...", "R.CWCCCCCCT.R", "YRYYYCCCYYYRY", "RYYKYCCCYKYYR", "YRYKYCCCYKYRY", "R.CCCCCCCTT.R", "..CCRRRRRTT..", "...CKKKKKT...", "...CMRRRMT...", "....TTTTT...." }); p.end(IK, IK);
}
static void bigFish98(Pen98& p, int dy, bool inLove) {     // Gillian, as large as she fits
    const Dye fin(IR, IY); auto poly = [&](std::vector<Pt> v) { for (auto& q : v) q.y += dy; p.pg(v, fin); p.end(IM, IK); };
    poly({ { 11, 11 }, { 9, 5 }, { 13, 7 }, { 15, 3 }, { 16, 3 }, { 18, 7 }, { 22, 5 }, { 20, 11 } }); poly({ { 10, 14 }, { 5, 11 }, { 6, 15 }, { 4, 18 }, { 10, 20 } }); poly({ { 21, 14 }, { 26, 11 }, { 25, 15 }, { 27, 18 }, { 21, 20 } });
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const float u = (x - 15.5f) / 7, v = (y - dy - 16.5f) / 8.4f; if (u * u + v * v <= 1) p.px(x, y, u + v < -.75f ? Dye(IC, IW) : u + v < .35f ? Dye(IC) : u + v < .8f ? Dye(IC, IT) : Dye(IT)); } p.end(IT, IK);
    if (inLove) { for (int x : { 10, 17 }) { rows98(p, x, 12 + dy, { "RR.RR", "RWRRR", "RRRRR", ".RRR.", "..R.." }); p.end(IK, IK); } }
    else for (int x : { 11, 17 }) { p.rc(x, 12 + dy, 4, 4, IY); p.rc(x + 1, 11 + dy, 2, 6, IY); p.end(IK, IK); p.rc(x + 1, 13 + dy, 2, 2, IK); p.px(x + 1, 13 + dy, IW); p.flat(); }
    for (int x : { 10, 21 }) p.px(x, 10 + dy, IK); for (int x : { 9, 22 }) p.px(x, 9 + dy, IK); p.flat(); rows98(p, 12, 19 + dy, { "..RR.RR.", ".RRRRRRR", "KKKKKKKK", ".MRRRRM.", "..MMMM.." }); p.flat();
}

static void coin98(Pen98& p, float cx, float cy, float r, int from = 0, int to = 32) {   // only the rows from..to: the rest is in the slot
    auto in = [&](int y) { return y >= from && y < to; };
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const float d = hypotf(x - cx, y - cy); if (d <= r && in(y)) p.px(x, y, d > r - 1.3f ? Dye(IO) : x - cx + y - cy < -r * .35f ? Dye(IY, IW) : Dye(IY)); } p.end(IO, IK);
    static const char* const S[] = { "..K..", ".KKKK", "K.K..", ".KKK.", "..K.K", "KKKK.", "..K.." }; if (r > 4.4f) for (int i = 0; i < 7; i++) if (in((int)(cy - 3) + i)) p.row((int)(cx - 2), (int)(cy - 3) + i, S[i]);
    p.flat();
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
    // ---- the second round: goochie liked 2, 3 and 8
    { "Gillian's Block", [](Pen98& p) {
        tile98(p); tower98(p, 7, 17, 4, 4, IR, IM, IS, IY, IW, 2); tower98(p, 24, 16, 4, 5, IW, IS, ID, IB, IY, 6); tower98(p, 16, 15, 4, 7, IB, IN9, IS, IY, IC, 3);
        ringLight98(p, 15, 8.5f, 8.6f, 6.4f); p.el(15, 8.5f, 6.4f, 6.4f, IN9); p.flat(); smallFish98(p, 9, 3); } },
    { "Video Call", [](Pen98& p) { phone98(p, Dye(IN9, IB)); tower98(p, 5, 15, 2, 3, IY, IO, IR, INO, INO); tower98(p, 27, 14, 2, 3, IW, IS, IR, INO, INO); bigFish98(p, -3, false); } },
    { "On Screen", [](Pen98& p) {
        p.rc(6, 1, 19, 30, ID); p.rc(5, 2, 21, 28, ID); p.end(ID, IK, true); p.rc(7, 4, 17, 19, IN9); p.end(IK, IW); for (int i = 0; i < 9; i++) p.px(8 + i * 5 % 15, 5 + i * 7 % 17, IB); p.rc(8, 5, 3, 2, IR); p.flat(); smallFish98(p, 9, 8);
        for (int x : { 8, 21 }) p.rc(x, 26, 2, 2, IS); p.flat(); smallHeart98(p, 12, 24); smallHeart98(p, 24, 11); rows98(p, 27, 4, { "R.R", "RRR", ".R." }); p.end(IK, IK); } },
    { "She Looms", [](Pen98& p) {
        bigFish98(p, -3, false); tower98(p, 6, 16, 4, 9, IB, IN9, IS, IY, IC, 2); tower98(p, 26, 15, 4, 10, IP, IU, IW, IY, IW, 5); tower98(p, 12, 22, 4, 4, IR, IM, IS, IY, IW, 3); tower98(p, 20, 22, 4, 4, IW, IS, ID, IB, IY, 4); } },
    { "City in the Light", [](Pen98& p) {   // the toy city where her face was
        p.el(15.5f, 15.5f, 12, 12, IN9); p.flat(); ringLight98(p, 15.5f, 15.5f, 14.6f, 11.6f); p.pg({ { 6, 20 }, { 15, 15 }, { 16, 15 }, { 25, 20 }, { 16, 25 }, { 15, 25 } }, Dye(IG, IE)); p.end(IK, IK);
        tower98(p, 16, 11, 4, 7, IC, IB, IW, IN9, IW, 3); tower98(p, 10, 15, 2, 4, IR, IM, IS, INO, INO); tower98(p, 21, 15, 2, 4, IW, IS, ID, INO, INO); tower98(p, 16, 20, 2, 2, IY, IO, IR, INO, INO); smallHeart98(p, 12, 5); } },
    { "Snow Globe", [](Pen98& p) {
        p.pg({ { 7, 24 }, { 24, 24 }, { 27, 30 }, { 4, 30 } }, IM); p.end(IM, IK, true); p.rc(12, 26, 8, 3, IY); p.flat(); p.el(15.5f, 13, 13, 12.4f, IN9); p.end(IW, IK); p.pg({ { 5, 19 }, { 15, 14 }, { 16, 14 }, { 26, 19 }, { 18, 24 }, { 13, 24 } }, Dye(IW, IC)); p.flat();
        tower98(p, 16, 7, 4, 9, IC, IB, IW, IN9, IW, 3); tower98(p, 9, 13, 4, 4, IR, IM, IW, IY, IW, 2); tower98(p, 22, 12, 4, 5, IW, IS, IW, IB, IY, 6); smallHeart98(p, 12, 2);
        for (auto& s : { Pt{ 6, 9 }, Pt{ 9, 6 }, Pt{ 22, 6 }, Pt{ 25, 9 }, Pt{ 20, 9 }, Pt{ 11, 10 }, Pt{ 27, 14 }, Pt{ 12, 21 } }) p.px((int)s.x, (int)s.y, IW); p.ln(4, 11, 7, 5, IC); p.flat(); } },
    { "Crush", [](Pen98& p) { heart98(p, 15.5f, 17, 13.4f); p.ln(3, 12, 6, 7, IW, 2); p.flat(); bigFish98(p, -1, true); } },
    { "Heart Island", [](Pen98& p) {
        for (int k = 3; k >= 0; k--) for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) if (inHeart((x - 15.5f) / 13.2f, (21 + k - y) / 7.4f)) p.px(x, y, k ? Dye(IR, IM) : Dye(IG, IE)); p.end(IM, IK);
        tower98(p, 8, 4, 4, 13, IC, IB, IW, IN9, IW, 3); tower98(p, 23, 9, 4, 8, IW, IS, ID, IB, IY, 6); tower98(p, 16, 19, 4, 3, IY, IO, IR, INO, INO); } },
    { "Downtown, Live", [](Pen98& p) {
        tile98(p); tower98(p, 16, 7, 4, 9, IC, IB, IW, IN9, IW, 3); tower98(p, 10, 11, 4, 8, IP, IU, IW, IY, IW, 8); tower98(p, 23, 9, 4, 10, IB, IN9, IS, IY, IC, 4); tower98(p, 5, 18, 2, 4, IY, IO, IR, INO, INO); tower98(p, 15, 17, 4, 5, IR, IM, IS, IY, IW, 2); tower98(p, 22, 20, 4, 3, IW, IS, IR, INO, INO);
        p.rc(1, 1, 22, 7, IR); p.end(IM, IK); p.rc(3, 3, 3, 3, IW); rows98(p, 8, 2, { "W..W.W.W.WWW", "W..W.W.W.W..", "W..W.W.W.WW.", "W..W.W.W.W..", "WW.W..W..WWW" }); p.flat(); } },
    { "Phone Tower", [](Pen98& p) {   // the tallest building in town
        tile98(p); tower98(p, 6, 17, 4, 4, IR, IM, IS, IY, IW, 2); for (int x = 0; x < 13; x++) for (int y = 0; y < 21; y++) p.px(9 + x, 1 + x / 2 + y, x < 1 || x > 11 || y < 2 || y > 18 ? Dye(IS) : Dye(IN9)); for (int x = 0; x < 3; x++) for (int y = 0; y < 21; y++) p.px(22 + x, 6 - x / 2 + y, ID); p.end(ID, IK);
        static const char* const H[] = { ".RR.RR.", "RRRRRRR", "RRRRRRR", ".RRRRR.", "..RRR..", "...R..." }; for (int y = 0; y < 6; y++) for (int x = 0; x < 7; x++) if (H[y][x] == 'R') p.px(12 + x, 7 + (x + 3) / 2 + y, IR); p.flat(); p.rc(14, 21, 3, 1, ID); p.flat();
        tower98(p, 26, 17, 4, 4, IW, IS, ID, IB, IY, 6); tower98(p, 9, 23, 2, 2, IY, IO, IR, INO, INO); } },
    { "Lake Gillian", [](Pen98& p) {
        tile98(p, Dye(IG, IE), false); p.pg({ { 4, 22 }, { 15, 17 }, { 16, 17 }, { 27, 22 }, { 16, 27 }, { 15, 27 } }, IB); p.flat(); tower98(p, 5, 14, 4, 4, IR, IM, IS, IY, IW, 2); tower98(p, 26, 13, 4, 5, IW, IS, ID, IB, IY, 6); smallFish98(p, 9, 10); p.rc(9, 21, 14, 2, IB); p.ln(9, 21, 22, 21, IC); p.ln(7, 23, 24, 23, IC); p.ln(11, 25, 20, 25, IC); p.ln(12, 22, 19, 22, IW); p.flat(); smallHeart98(p, 12, 1); } },
    { "Her House", [](Pen98& p) {   // the architect was a fan
        tile98(p); const Dye fin(IR, IY); p.pg({ { 8, 10 }, { 6, 3 }, { 12, 6 }, { 15, 0 }, { 16, 0 }, { 19, 6 }, { 25, 3 }, { 23, 10 } }, fin); p.end(IM, IK); tower98(p, 16, 7, 8, 12, IC, IT, fin, INO, INO);
        for (int x : { 9, 18 }) { p.rc(x, 14, 5, 5, IY); p.end(IK, IK); p.rc(x + 2, 16, 2, 2, IK); p.px(x + 2, 16, IW); p.flat(); } rows98(p, 12, 21, { "..RR.RR.", ".RRRRRRR", "KKKKKKKK", ".MRRRRM." }); p.end(IK, IK); } },
    // ---- the third round: goochie liked the coin slot of 4 too
    { "Coin-Op City", [](Pen98& p) {
        tile98(p); tower98(p, 16, 11, 8, 10, IC, IB, IW, IN9, IW, 3); p.rc(9, 14, 14, 3, IK); p.flat(); coin98(p, 15.5f, 8, 7, 0, 15); p.rc(9, 15, 14, 1, IK); p.flat(); tower98(p, 5, 19, 2, 4, IR, IM, IS, INO, INO); tower98(p, 27, 19, 2, 4, IY, IO, IR, INO, INO); } },
    { "Feed Gillian", [](Pen98& p) {
        bigFish98(p, -2, false); p.el(15.5f, 19, 5.4f, 3.4f, IR); p.end(IM, IK); p.el(15.5f, 19, 4.6f, 2.4f, IK); p.rc(13, 16, 2, 1, IW); p.flat(); coin98(p, 15.5f, 24.5f, 5.4f, 20); } },
    { "Phone Slot", [](Pen98& p) {
        phone98(p, Dye(IN9)); tower98(p, 5, 14, 2, 4, IR, IM, IS, INO, INO); p.rc(7, 16, 18, 4, IS); p.end(IW, IK); p.rc(8, 17, 16, 2, IK); p.flat(); coin98(p, 15.5f, 9.5f, 7.4f, 0, 18); p.rc(8, 18, 16, 1, IK); p.flat(); smallHeart98(p, 24, 3); } },
    { "Arcade", [](Pen98& p) {
        p.rc(5, 1, 21, 30, IU); p.end(IU, IK, true); p.rc(6, 2, 19, 4, IR); for (int x = 7; x < 25; x += 3) p.px(x, 2, IY), p.px(x + 1, 5, IY); p.rc(8, 6, 16, 13, IN9); p.flat(); smallFish98(p, 9, 7);
        p.rc(3, 20, 25, 3, IS); p.end(ID, IK, true); p.rc(7, 18, 1, 3, IK); p.rc(6, 16, 3, 3, IR); p.rc(17, 21, 2, 1, IR); p.rc(20, 21, 2, 1, IY); p.rc(23, 21, 2, 1, IG); p.flat(); p.rc(9, 25, 13, 5, IK); for (int x : { 11, 17 }) { p.rc(x, 26, 3, 3, IR); p.rc(x + 1, 26, 1, 3, IY); } p.flat(); } },
    { "Gumball City", [](Pen98& p) {
        p.pg({ { 10, 20 }, { 21, 20 }, { 25, 30 }, { 6, 30 } }, IR); p.end(IM, IK, true); p.el(15.5f, 11, 11.4f, 9.8f, IN9); p.end(IW, IK); p.pg({ { 6, 15 }, { 15, 11 }, { 16, 11 }, { 25, 15 }, { 17, 20 }, { 14, 20 } }, Dye(IG, IE)); p.flat();
        tower98(p, 16, 5, 4, 7, IC, IB, IW, IN9, IW, 3); tower98(p, 10, 10, 2, 5, IR, IM, IW, INO, INO); tower98(p, 22, 9, 2, 6, IW, IS, ID, INO, INO); p.ln(6, 9, 9, 4, IC); p.flat(); p.rc(12, 1, 8, 1, IR); p.end(IM, IK);
        p.rc(11, 23, 9, 6, IS); p.end(IW, IK); p.rc(15, 24, 1, 4, IK); p.rc(13, 25, 5, 2, ID); p.rc(15, 25, 1, 2, IK); p.flat(); coin98(p, 26, 25, 4.3f); } },
    { "Fishy Bank", [](Pen98& p) {   // the piggy bank of this town
        const Dye fin(IR, IY); p.pg({ { 24, 18 }, { 30, 11 }, { 29, 18 }, { 30, 25 } }, fin); p.end(IM, IK); for (int x : { 9, 19 }) { p.rc(x, 26, 3, 4, IT); p.end(IT, IK); }
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const float u = (x - 14.5f) / 11.6f, v = (y - 19.f) / 8.4f, t = u * .6f + v; if (u * u + v * v <= 1) p.px(x, y, t < -.65f ? Dye(IC, IW) : t < .3f ? Dye(IC) : t < .7f ? Dye(IC, IT) : Dye(IT)); } p.end(IT, IK);
        p.pg({ { 15, 19 }, { 21, 17 }, { 21, 23 } }, fin); p.end(IM, IK); p.rc(6, 14, 4, 5, IY); p.end(IK, IK); p.rc(6, 16, 2, 2, IK); p.px(6, 16, IW); p.rc(2, 20, 4, 2, IR); p.rc(2, 22, 5, 1, IK); p.rc(2, 23, 4, 2, IR); p.flat();
        p.rc(10, 11, 11, 2, IK); p.flat(); coin98(p, 15, 6.5f, 6, 0, 12); p.rc(10, 12, 11, 1, IK); p.flat(); } },
    { "Gillian Dollar", [](Pen98& p) {
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const float a = x - 15.f, b = y - 15.f, d = hypotf(a, b); if (d <= 14.4f) p.px(x, y, d > 13 ? Dye(IY) : d > 12 ? Dye(IO) : a + b < -6 ? Dye(IY, IW) : a + b > 10 ? Dye(IY, IO) : Dye(IY)); } p.end(IO, IK);
        for (int i = 0; i < 20; i++) p.px((int)floorf(15.5f + 10.6f * cosf(i * TAU / 20)), (int)floorf(15.5f + 10.6f * sinf(i * TAU / 20)), IO); p.flat(); smallFish98(p, 9, 9); } },
    { "Donation Heart", [](Pen98& p) {   // 4 again, with the town in front
        heart98(p, 15.5f, 17, 12.6f); p.ln(3, 13, 6, 8, IW, 2); p.rc(8, 13, 16, 3, IK); p.flat(); coin98(p, 15.5f, 8.5f, 5.4f, 0, 14); p.rc(8, 14, 16, 2, IK); p.rc(8, 16, 16, 1, IP); p.flat();
        tower98(p, 4, 20, 2, 8, IC, IB, IW, IN9, IW, 2); tower98(p, 9, 24, 2, 5, IY, IO, IR, INO, INO); tower98(p, 27, 19, 2, 9, IW, IS, ID, IB, IY, 6); tower98(p, 22, 24, 2, 5, IP, IU, IW, INO, INO); } },
};
static const int SIMP_ICON_N = (int)(sizeof SIMP_ICONS / sizeof *SIMP_ICONS);
