// courts.h - the suits, and the jacks, queens and kings of Spider Solitaire: two heads each, in the five inks of a printed card.
// Heads are drawn dot by dot below; robes, belts and what they hold are painted by the functions after them.
#pragma once

// ------------------------------------------------------------------ the suits: spades, hearts, clubs, diamonds
static const char* const PIP9[4][9] = {
    { "....#....", "...###...", "..#####..", ".#######.", "#########", "#########", ".##.#.##.", "....#....", "...###..." },
    { ".##...##.", "####.####", "#########", "#########", "#########", ".#######.", "..#####..", "...###...", "....#...." },
    { "...###...", "...###...", "...###...", ".##.#.##.", "#########", "#########", ".##.#.##.", "....#....", "...###..." },
    { "....#....", "...###...", "..#####..", ".#######.", "#########", ".#######.", "..#####..", "...###...", "....#...." } };
static const char* const PIP13[4][13] = {
    { "......#......", ".....###.....", "....#####....", "...#######...", "..#########..", ".###########.", "#############", "#############", "#############", ".####.#.####.", "......#......", ".....###.....", "....#####...." },
    { "..###...###..", ".#####.#####.", "#############", "#############", "#############", "#############", ".###########.", "..#########..", "...#######...", "....#####....", ".....###.....", "......#......", "............." },
    { ".....###.....", "....#####....", "....#####....", "....#####....", ".###.###.###.", "#####.#.#####", "#############", "#####.#.#####", ".###..#..###.", "......#......", "......#......", ".....###.....", "....#####...." },
    { "......#......", ".....###.....", "....#####....", "...#######...", "..#########..", ".###########.", "#############", ".###########.", "..#########..", "...#######...", "....#####....", ".....###.....", "......#......" } };
// The large heart, row by row from the top: how far from the middle its right half begins and ends
static const int HEART_ROWS = 29;
static const signed char HEART31[HEART_ROWS][2] = {
    { 5, 10 }, { 3, 12 }, { 2, 13 }, { 1, 14 }, { 1, 14 }, { 0, 15 }, { 0, 15 }, { 0, 15 }, { 0, 15 }, { 0, 15 }, { 0, 15 }, { 0, 15 }, { 0, 14 }, { 0, 14 }, { 0, 13 },
    { 0, 13 }, { 0, 12 }, { 0, 11 }, { 0, 10 }, { 0, 9 }, { 0, 8 }, { 0, 7 }, { 0, 6 }, { 0, 5 }, { 0, 4 }, { 0, 3 }, { 0, 2 }, { 0, 1 }, { 0, 0 } };
static bool heartIn(int i, int j) { j += HEART_ROWS / 2; return j >= 0 && j < HEART_ROWS && i >= HEART31[j][0] && i <= HEART31[j][1]; }
static bool pipIn(int s, float u, float v) {                 // the other large ones, for the aces. -1..1 both ways
    auto ci = [](float a, float b, float r) { return a * a + b * b < r * r; };
    if (s == 3) return fabsf(u) + fabsf(v) < 1;              // 45 degrees, so every step of its edge is one dot
    if (s == 2) {                                            // three round leaves with air between them, on a stem that gets wide at the ground
        const float t = sat((v - .30f) / .68f);
        return ci(u, v + .55f, .44f) || ci(fabsf(u) - .555f, v - .16f, .44f) || ci(u, v + .10f, .30f) || (v > 0 && v < .99f && fabsf(u) < .075f + .33f * t * t * t);
    }
    const float foot = sat((v - .5f) / .48f); if (v > .2f && v < .98f && fabsf(u) < .07f + .36f * foot * foot) return true;
    return ci(fabsf(u) - .46f, v - .20f, .47f) || (v > -1 && v < .28f && fabsf(u) < .92f * powf((v + 1) / 1.28f, 1.2f));
}
static void pip(int cx, int cy, int r, int s, bool flip = false) {   // r: 4 for a corner, 6 for a number card, 15 for an ace
    const u32 ink = s & 1 ? 0xC81420 : 0x101014;
    for (int j = -r; j <= r; j++) for (int i = 0; i <= r; i++) {     // only the right half is worked out. The left one is its mirror, to the dot
        const int v = flip ? -j : j;
        const bool on = r == 4 ? PIP9[s][v + 4][i + 4] == '#' : r == 6 ? PIP13[s][v + 6][i + 6] == '#' : s == 1 ? heartIn(i, v) : pipIn(s, i / (r + .3f), v / (r + .3f));
        if (on) { dot1(cx + i, cy + j, ink); dot1(cx - i, cy + j, ink); }
    }
}

// ------------------------------------------------------------------ the heads. K black, W white, R red, Y yellow, B blue
// The left half with the middle column at its end; the right half is its mirror
static const char* const HEAD_KING[] = {
    "...........K", "..K.......KY", ".KYK.....KYY", ".KYYK...KYYR", ".KYRYK.KYYRR", "..KYRYKYYRRR", "..KYYRYYRRRY", "..KKKKKKKKKK", "..KYBYYRYYBY", "..KKKKKKKKKK",
    ".KYYKWWWWWWW", "KYYKYKWWWWWW", "KYKYYKWKKKWW", "KYYKYKWWWWWW", ".KYYKWWKKWWW", "KYKYYKWWWWWW", "KYYKYKWWWWWW", ".KYYKWWWWWWW", "KYKYYKWKKKKW", "KYYKYKKYYYKK",
    ".KYYKYYYYKRR", "..KKYYKYYYKK", "...KKYYKYYKY", ".....KYYKYYK", "......KYYKYY", ".......KKYYK", ".........KKK", nullptr };
static const char* const HEAD_QUEEN[] = {
    "...........K", "......K...KY", ".....KRK.KYR", ".....KYYKYYR", "......KYYYYY", "......KKKKKK", "....KKYYYYYY", "...KYYYYYKKK", "..KYYKYKKWWW", "..KYKYKWWWWW",
    ".KYYKYKWWWWW", ".KYKYKWKKKWW", ".KYKYKWWWWWW", ".KYKYKWWKKWW", ".KYYKKWWWWWW", ".KYYKKWWWWWW", ".KYKYKWWWWWW", ".KYKYYKWWWWW", "KYYKYYKWWWRR", "KYKYYKYKWWWR",
    "KYKYYKYYKWWW", "KYYKYYKYKKKK", ".KYKYKYKWWWW", ".KYYKYKWWWWW", "..KKKYKWWWWW", "....KKWWWWWW", nullptr };
static const char* const HEAD_JACK[] = {
    "............", "......KKKKKK", "....KKRRRRRR", "...KRRRRYRRR", "..KRRYRRRRRY", "..KRRRRRRYRR", "..KKKKKKKKKK", "..KYYKYYKYYK", "..KKKKKKKKKK", "...KYYKWWWWW",
    "..KYYKKWWWWW", "..KYKYKKKKWW", ".KYYKYKWWWWW", ".KYKYYKWKKWW", ".KYYKYKWWWWW", "KYYKYYKWWWWW", "KYKYYKKWWWWW", "KYYKYYKWWWWW", "KYKYYKYKWWRR", "KYYKYYYKWWWW",
    ".KKYYKK.KWWW", "...KKK...KKK", "........KWWW", "........KWWW", nullptr };
// From the side, below the same cap: the jacks of spades and hearts have only ever shown one eye
static const char* const SIDE_JACK[] = {
    "......KWWWWWWWWKYYYK", "......KWWWWWWWKYYKYYK", ".....KWKKKWWWWKYKYYYK", ".....KWWWWWWWKYYYKYYK", ".....KWKKWWWWKYKYYYKYK", "....KWWKWWWWWKYYYKYYYK", "...KWWWWWWWWWWKYKYYKYK", "..KWWWWWWWWWWWKYYYKYYK",
    "...KKWWWWWWWWWKYKYYYKK", "....KWWWWWWWWKYYYKYYK", "...KRRRWWWWWWKYKYYKYYK", "....KWWWWWWWKYYYKYYYK", "....KRRWWWWWKYYKYYKK", "....KWWWWWWWWKKKKK", ".....KWWWWWWWK", "......KKKWWWWK", "........KWWWWK", nullptr };

// ------------------------------------------------------------------ one figure, larger than the half that will be seen of it
struct Court {
    static const int W = 43, H = 86, TALL = 62, MID = 21;    // W x H: the picture in its frame
    enum { JACK, QUEEN, KING };
    char b[TALL][W];
    int who, su; char robe, vest;

    void put(int x, int y, char c) { if (x >= 0 && y >= 0 && x < W && y < TALL && c != '.') b[y][x] = c; }
    void row(int x, int y, const char* s) { for (int i = 0; s[i]; i++) put(x + i, y, s[i]); }
    void line(int x0, int y0, int x1, int y1, char c) { const int n = std::max({ abs(x1 - x0), abs(y1 - y0), 1 }); for (int i = 0; i <= n; i++) put(x0 + (int)floorf((x1 - x0) * i / (float)n + .5f), y0 + (int)floorf((y1 - y0) * i / (float)n + .5f), c); }
    void ball(int cx, int cy, float r, char c) { for (int j = -9; j <= 9; j++) for (int i = -9; i <= 9; i++) { const float l = hypotf((float)i, (float)j); if (l < r + .4f) put(cx + i, cy + j, l > r - .7f ? 'K' : c); } }

    char cloth(int x, int y) const {                         // what the robe looks like at one dot
        const int d = abs(x - MID);
        if (d <= 4) return d + abs(y % 8 - 4) == 3 ? 'K' : d + abs(y % 8 - 4) < 3 ? 'Y' : vest;
        if (d == 5 || d == 9) return 'K';
        if (d < 9) return d == 7 && y % 3 == 0 ? 'R' : 'Y';
        const int p = (x + y + 60) % 8, q = (x - y + 120) % 8;
        if (who == KING) return p == 0 || q == 0 ? 'K' : p == 4 && q == 4 ? 'Y' : robe;
        if (who == QUEEN) return (p == 3 && q >= 2 && q <= 4) || (q == 3 && p >= 2 && p <= 4) ? 'W' : robe;
        const int s = (d + y) % 9; return s == 0 || s == 5 ? 'K' : s < 5 ? robe : 'Y';
    }
    void body() {
        for (int y = 21; y < TALL; y++) for (int x = 0; x < W; x++) {
            const int d = abs(x - MID), wide = 9 + (int)((y - 21) * 2.1f); if (d > wide) continue;
            b[y][x] = d >= wide - 1 && y < 33 ? 'K' : cloth(x, y);
        }
        for (int y = 14; y < 36; y++) for (int x = 0; x < W; x++) {   // the collar
            const float l = hypotf((x - MID) * .86f, y - 15.f); const int d = abs(x - MID), wide = 9 + (int)((y - 21) * 2.1f); if (y < 21 || l < 10 || l > 15 || d > wide) continue;
            const bool rim = l < 11 || l > 14 || d >= wide - 1; const int a = (int)floorf(atan2f(y - 15.f, (float)(x - MID)) * 7 + 40);
            b[y][x] = rim ? 'K' : who == KING ? (a % 2 && l > 12 && l < 13.2f ? 'K' : 'W') : who == QUEEN ? (a % 2 ? 'W' : vest) : 'Y';
        }
        if (who != KING) for (int y = 21; y < 26; y++) for (int x = MID - 6; x <= MID + 6; x++) if (hypotf((x - MID) * .86f, y - 15.f) < 10) b[y][x] = 'W';   // the neck
    }
    void head() {
        const char* const* a = who == KING ? HEAD_KING : who == QUEEN ? HEAD_QUEEN : HEAD_JACK; const bool side = who == JACK && su < 2;
        for (int y = 0; a[y] && !(side && y > 8); y++) for (int i = 0; i < 12; i++) { put(MID - 11 + i, y + 1, a[y][i]); put(MID + 11 - i, y + 1, a[y][i]); }
        if (side) { for (int y = 0; SIDE_JACK[y]; y++) row(MID - 11, y + 10, SIDE_JACK[y]); }
        else { const int y = who == KING ? 14 : 13; line(MID + 1, y, MID + 1, y + 2, 'K'); put(MID + 2, y + 3, 'K'); put(MID + 1, y + 4, 'K'); put(MID, y + 4, 'K'); }   // the nose, a little to one side
    }
    void hand(int x, int y) {                                // the cuff, and four fingers around something
        for (int j = 0; j < 5; j++) for (int i = 0; i < 11; i++) put(x - 5 + i, y + 7 + j, j == 0 || j == 4 || i == 0 || i == 10 ? 'K' : i % 3 == 2 ? 'R' : 'Y');
        for (int j = 0; j < 8; j++) for (int i = 0; i < 9; i++) if (!((i == 0 || i == 8) && (j == 0 || j == 7))) put(x - 4 + i, y + j, j == 0 || j == 7 || i == 0 || i == 8 || (j % 2 == 0 && i > 3) ? 'K' : 'W');
    }
    void sword(int x, int y0, int y1) {
        for (int y = y0; y < y1; y++) for (int i = -2; i <= 2; i++) if (y - y0 >= abs(i)) put(x + i, y, abs(i) == 2 || y - y0 == abs(i) ? 'K' : i ? 'W' : 'B');
        for (int i = -5; i <= 5; i++) for (int j = 0; j < 4; j++) put(x + i, y1 + j, j == 0 || j == 3 || abs(i) == 5 ? 'K' : 'Y');
    }
    void staff(int x, int y0) { for (int y = y0; y < 48; y++) row(x - 1, y, "KYK"); }
    // A blade that gets wider away from the staff, with a round edge. half: half its height at the staff
    void axe(int x, int y, int half) {
        for (int i = 0; i < 6; i++) {
            const int h = i < 5 ? half + i * 2 / 3 : half;
            for (int j = -h; j <= h; j++) put(x + i, y + j, abs(j) == h || i == 5 || (i == 4 && abs(j) >= half) ? 'K' : i == 1 ? 'B' : 'W');
        }
    }
    void held() {
        const bool blade = (who == KING || who == JACK) && (su == 3 || (who == JACK && su == 0));
        const int x = blade ? 35 : 36, y = 23;               // y: the hand, just above the belt
        if (who == KING) {
            if (su == 3) {                                   // the axe
                staff(x, 3); axe(x + 2, 11, 3);
            } else sword(x, su == 1 ? 6 : 1, 19);
            if (su == 2) { ball(6, 32, 5, 'R'); line(2, 32, 10, 32, 'Y'); line(6, 23, 6, 27, 'K'); line(4, 25, 8, 25, 'K'); }   // the orb
        } else if (who == QUEEN) {
            if (su == 0) { staff(x, 14); ball(x, 11, 4, 'R'); put(x - 1, 10, 'W'); line(x, 4, x, 6, 'K'); line(x - 1, 5, x + 1, 5, 'K'); }   // a scepter
            else {                                           // a flower
                line(x, 16, x, 47, 'K'); line(x - 1, 24, x - 4, 21, 'K'); line(x + 1, 22, x + 4, 19, 'K');
                const char c = su == 1 ? 'W' : 'R'; for (int i = 0; i < 5; i++) { const float a = i * TAU / 5 - TAU / 4; ball(x + (int)floorf(3.6f * cosf(a) + .5f), 12 + (int)floorf(3.6f * sinf(a) + .5f), 2.4f, c); } ball(x, 12, 1.9f, 'Y');
            }
        } else if (su == 1) {                                // a leaf
            line(x, 12, x, 47, 'K'); for (int j = 0; j < 14; j++) { const int l = (int)(4.4f * sinf((j + .6f) / 14.f * TAU / 2)); for (int i = -l; i <= l; i++) put(x + i, 4 + j, abs(i) == l ? 'K' : i == 0 ? 'K' : 'Y'); }
        } else if (su == 2) {                                // an arrow
            staff(x, 10); for (int j = 0; j < 9; j++) { const int l = j * 5 / 9; for (int i = -l; i <= l; i++) put(x + i, 3 + j, abs(i) == l || j == 8 ? 'K' : 'W'); }
        } else {                                             // a halberd
            staff(x, 8); for (int j = 0; j < 8; j++) { const int l = j < 2 ? 0 : 1; for (int i = -l; i <= l; i++) put(x + i, 1 + j, abs(i) == l ? 'K' : 'W'); }
            axe(x + 2, 13, 2);
        }
        hand(x, y);
    }
    Court(int who_, int su_) : who(who_), su(su_) {
        static const char ROBE[4] = { 'B', 'R', 'B', 'R' }, VEST[4] = { 'R', 'B', 'R', 'B' }; robe = ROBE[su]; vest = VEST[su];
        memset(b, '.', sizeof b); body(); held(); head();
    }
    // Both of them, with a belt between that looks the same when the card is turned. X, Y: the corner of the picture
    void paint(int X, int Y) const {
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            const float e = y - (H - 1) * .5f + (x - MID) * .38f; char c;
            if (fabsf(e) < 4) c = fabsf(e) > 3 ? 'K' : (x - MID) % 6 == 0 && fabsf(e) < 1.6f ? 'R' : abs(x - MID) % 6 == 3 ? 'K' : 'Y';
            else c = e < 0 ? b[y][x] : b[H - 1 - y][W - 1 - x];
            const u32 ink = c == 'K' ? 0x101014 : c == 'R' ? 0xC81420 : c == 'Y' ? 0xF4C430 : c == 'B' ? 0x2848A8 : 0xFFFFFF; dot1(X + x, Y + y, ink);
        }
    }
};
