#pragma once
// 192 candidate suits in six tabs of 32, all drawn here. Each has a 25x25 picture for the ace, given as shapes, and a 9x9
// one for the pips, mostly set by hand.
// Shapes: d x y r = disc, e x y rx ry = ellipse, o x y r w = ring, l x y x y w = line, t n x y ... = polygon,
// z n w x y ... = bent line, a x y r from to w = arc in degrees, clockwise from the right, r x y rx ry deg w = tilted
// elliptic ring, s x y n R r deg = star. A capital letter draws the mirror image too, a minus in front cuts out instead.
// 12,12 is the middle.
struct Symbol { const char* name; const char* big; const char* small_; };
static const int NSYM = 192, NCAT = 6, PERCAT = 32, BIG = 25, PIP = 9;
static const char* const CATS[NCAT] = { "Tarot", "Sky", "Omens", "Witch", "Alchemy", "Runes" };
// the first 32 were drawn before there were tabs and keep their numbers, so saved picks stay right
static const int FIRSTCAT[32] = { 2, 1, 1, 1, 1, 2, 2, 2, 2, 0, 0, 0, 0, 0, 3, 3, 3, 3, 3, 0, 0, 0, 3, 3, 3, 4, 4, 4, 5, 5, 5, 5 };
static int g_tab[NCAT][PERCAT];   // which symbol sits where
static const Symbol SYMS[NSYM] = {
    { "Eye", "t 12 0 12 4 8 8 5.5 12 4.8 16 5.5 20 8 24 12 20 16 16 18.5 12 19.2 8 18.5 4 16 -t 8 4 12 8 8.8 12 7.8 16 8.8 20 12 16 15.2 12 16.2 8 15.2 d 12 12 3.6 -d 10.8 10.8 1 l 12 0 12 2.2 2 L 5 1.5 6 4 2",
      ".........|..#####..|.##...##.|##..#..##|#..###..#|##..#..##|.##...##.|..#####..|........." },
    { "Sun", "d 12 12 5.4 -o 12 12 2.8 1.2 t 3 10 5.4 14 5.4 12 -.4 t 3 10 18.6 14 18.6 12 24.4 T 3 5.4 10 5.4 14 -.4 12 L 5.6 5.6 3.4 3.4 2.6 L 5.6 18.4 3.4 20.6 2.6",
      "....#....|.#.....#.|...###...|..#####..|#.#####.#|..#####..|...###...|.#.....#.|....#...." },
    { "Eclipse", "d 12 12 11.8 -d 13.8 10.2 8.7 d 14.6 9.4 5.6",
      "..#####..|.##...##.|##..##..#|##.####.#|##.####.#|##..##..#|###....##|.#######.|..#####.." },
    { "Comet", "t 7 11 21.4 1 8.4 8 11 .2 .2 11 8 8.4 1 21.4 11 -d 17 17 6.9 d 17 17 5.4 -d 15.4 15.6 1.3 -d 18.8 18.4 1",
      "#..#.....|.#..#....|..#..#...|#..#.....|.#..####.|..#.#####|....#####|....#####|.....###." },
    { "Triad", "d 12 12 4.2 D .5 12 6.8 -D -3 12 6.8 d 12 3.5 1.7 d 12 20.5 1.7",
      "#.......#|##.....##|.##.#.##.|.#.###.#.|.#.###.#.|.#.###.#.|.##.#.##.|##.....##|#.......#" },
    { "Skull", "e 12 9.5 9.8 9.2 t 4 7 15 17 15 17 23.4 7 23.4 -D 7.8 10.5 2.7 -t 3 12 13 10.2 16.4 13.8 16.4 -l 12 20 12 24 .9 -L 9 20 9 24 .9",
      "..#####..|.#######.|#########|#..###..#|#..###..#|####.####|.#######.|.#.#.#.#.|.#.#.#.#." },
    { "Moth", "l 12 6 12 20 2.6 T 5 11.5 9 1 3 0 8 3 14 11.5 13 T 5 11.5 13 4 15 4 20 7 22.6 11.5 17 L 11.6 5 8 1 1.3 -D 5 8.4 1.5",
      "..#...#..|...#.#...|##..#..##|###.#.###|.#######.|..#####..|.###.###.|.##.#.##.|........." },
    { "Serpent", "o 12 13 9 3.6 -l 11.5 0 11.8 8 2.4 e 16.4 4.8 4.4 3.2 -d 17.4 4 .9 l 20.5 5.5 23 3.5 1.1",
      "..##.###.|.##..####|##....###|#.......#|#.......#|#.......#|##.....##|.##...##.|..#####.." },
    { "Hand", "t 5 5.2 12 19.2 12 19 18 16.5 23.4 8 23.4 l 6.5 5 6.5 13 2.7 l 10.3 1.6 10.3 13 2.7 l 14.1 2 14.1 13 2.7 l 17.9 5 17.9 13 2.7 l 1.8 13 7 20 2.8 -d 12 17 3 d 12 17 1.3",
      "...#.#...|.#.#.#...|.#.#.#.#.|.#.#.#.#.|.#######.|#.##.###.|###...##.|.###.###.|..#####.." },
    { "Crown", "t 7 1 6 6.5 12 12 3 17.5 12 23 6 21 18 3 18 l 4 21.8 20 21.8 2.6 D 1.5 5 1.7 d 12 2.2 1.9 -d 12 13.5 1.6",
      "....#....|#...#...#|#..###..#|##.###.##|#########|#########|.#######.|.........|.#######." },
    { "Cup", "e 12 5 9 9.6 -t 4 0 -6 24 -6 24 1.4 0 1.4 -l 6.4 4.6 17.6 4.6 1.1 l 12 14 12 21 2.8 d 12 17 2.3 t 4 5.5 23.6 18.5 23.6 15 20.4 9 20.4",
      "#########|.#.....#.|.#######.|.#######.|..#####..|....#....|....#....|...###...|.#######." },
    { "Sword", "t 5 8.5 4 12 -.6 15.5 4 15.5 16 8.5 16 -l 12 4 12 14 1 t 4 4.5 15.5 19.5 15.5 19.5 17.5 4.5 17.5 l 12 18 12 22 2.4 d 12 22.6 1.8",
      "....#....|...###...|...###...|...###...|...###...|...###...|.#######.|....#....|...###..." },
    { "Wand", "l 2.6 21.6 14 10 3.2 t 8 17.5 -.4 19.2 4.8 24.4 6.5 19.2 8.2 17.5 13.4 15.8 8.2 10.6 6.5 15.8 4.8 d 7.5 4.5 1.5 d 20.5 17.5 1.5 d 3.5 10.5 1",
      "......#..|.....###.|.#..#####|.....###.|....#.#..|...##....|..##...#.|.##......|##......." },
    { "Pentacle", "o 12 12 11 1.9 l 12 2.4 17.6 19.8 1.6 l 17.6 19.8 2.9 9 1.6 l 2.9 9 21.1 9 1.6 l 21.1 9 6.4 19.8 1.6 l 6.4 19.8 12 2.4 1.6",
      "..#####..|.#..#..#.|#..###..#|#.#####.#|#..###..#|#..#.#..#|#.......#|.#.....#.|..#####.." },
    { "Key", "o 12 5.6 4.4 3 l 12 11 12 22.8 2.8 l 13 21.6 17.8 21.6 2.6 l 13 17 16.8 17 2.4",
      "...###...|..##.##..|..#...#..|..##.##..|...###...|....#....|....###..|....#....|....###.." },
    { "Sands","l 4 1.6 20 1.6 3 l 4 22.4 20 22.4 3 t 4 5 3 19 3 13 12 11 12 t 4 11 12 13 12 19 21 5 21 -t 4 8 4.4 16 4.4 14.4 7 9.6 7 -t 3 12 13.6 8.4 18.8 15.6 18.8 t 3 12 16.6 9.6 19.4 14.4 19.4",
      "#########|.#.....#.|..#...#..|...###...|....#....|...#.#...|..#.#.#..|.#.###.#.|#########" },
    { "Candle", "t 4 8 11 16 11 16 21.5 8 21.5 e 12 5.8 2.8 3.4 t 3 12 -.4 9.6 4.8 14.4 4.8 l 12 8 12 11 1.1 l 4 22.5 20 22.5 2.6 -l 10.2 13.8 10.2 18.6 1",
      "....#....|...###...|...###...|....#....|..#####..|..#####..|..#####..|..#####..|#########" },
    { "Flame", "t 11 12 -.4 14 5 18.5 9 20.5 14.5 18.5 20 12 24.4 5.5 20 3.5 14.5 5.2 9.4 8 11.5 8.8 6 -t 4 12.4 12 15.6 17.4 12 21.6 8.6 17.8",
      "....#....|....##...|...###...|.#.####..|.######..|.#######.|.###.###.|.##...##.|..##.##.." },
    { "Drop", "d 12 15.8 8.2 t 3 12 -.6 4.8 12 19.2 12 -l 7.8 15.6 10.6 20 1.6",
      "....#....|....#....|...###...|..#####..|.#######.|.#######.|.#.#####.|.##..###.|..#####.." },
    { "Tower", "t 4 6 8 18 8 19.4 24.4 4.6 24.4 t 4 3.6 .6 20.4 .6 20.4 8.4 3.6 8.4 -L 9 0 9 3 2 -d 12 19.6 2.2 -t 4 9.8 19.6 14.2 19.6 14.2 25 9.8 25 -l 12 11 12 13 1.6",
      "##.###.##|#########|.#######.|..#####..|..##.##..|..#####..|..#####..|..##.##..|.###.###." },
    { "Wheel", "o 12 12 10.4 2.7 l 12 2 12 22 1.7 l 2 12 22 12 1.7 l 5 5 19 19 1.7 l 19 5 5 19 1.7 d 12 12 3.6 -d 12 12 1.4",
      "..#####..|.#..#..#.|#.#.#.#.#|#..###..#|#########|#..###..#|#.#.#.#.#|.#..#..#.|..#####.." },
    { "Scales", "l 12 3 12 21 2.2 l 7 22.6 17 22.6 2.6 l 3.8 5.4 20.2 5.4 2.2 d 12 2.4 2.2 L 4 5.4 1 13 1.1 L 4 5.4 7 13 1.1 T 5 -.2 13 8.2 13 6.8 16.4 4 17.6 1.2 16.4",
      "....#....|.#######.|.#..#..#.|#.#.#.#.#|###.#.###|.#..#..#.|....#....|....#....|..#####.." },
    { "Rose", "d 12 7.4 7.4 -o 12 7.4 4.7 1.2 l 10 2 11 5 1.8 l 16 11 13.5 9 1.8 -d 12 7.4 1.1 l 12 14 12 24 2 T 4 11.5 21.4 4 14.6 4.6 19.4 9 22",
      "..##.##..|.##.#.##.|.#.###.#.|.##...##.|..#####..|....#....|.##.#.##.|..#####..|....#...." },
    { "Potion", "d 12 16 8.3 t 4 9 2 15 2 15 9 9 9 l 8.4 1.4 15.6 1.4 2.6 -t 4 10.8 4 13.2 4 13.2 10.4 10.8 10.4 -d 9 15.4 1.5 -d 14 18.8 1.9 -d 14.8 13.6 1",
      "..#####..|...#.#...|...#.#...|..#...#..|.#######.|.##.####.|.####.##.|.#######.|..#####.." },
    { "Ankh", "e 12 6 5.8 6.4 -e 12 6.4 2.7 3.4 l 4 14 20 14 3.2 l 12 12 12 22.8 3.2",
      "...###...|..#...#..|..#...#..|...#.#...|.#######.|.#######.|...###...|...###...|...###..." },
    { "Mercury", "o 12 10.6 4.6 2.6 o 12 1 4.8 2.4 -t 4 0 -7 24 -7 24 .4 0 .4 l 12 15.5 12 23.2 2.5 l 7.8 19.6 16.2 19.6 2.5",
      "..#...#..|..#...#..|...###...|..#...#..|..#...#..|...###...|....#....|..#####..|....#...." },
    { "Saturn", "l 8.5 1.4 8.5 20 2.8 l 4.4 5.6 13.6 5.6 2.6 l 8.5 13 12.5 10.6 2.7 l 12.5 10.6 16.4 12 2.7 l 16.4 12 16.6 15.8 2.7 l 16.6 15.8 14 20 2.7 l 14 20 17.6 22.6 2.6",
      "...#.....|.#####...|...#.....|...####..|...#...#.|...#...#.|...#..#..|.....#...|......##." },
    { "Sulfur", "L 12 1.8 3.4 13.8 2.7 l 3.4 13.8 20.6 13.8 2.7 l 12 14 12 23.2 2.6 l 7.4 19.2 16.6 19.2 2.5",
      "....#....|...#.#...|..#...#..|.#.....#.|#########|....#....|..#####..|....#....|....#...." },
    { "Fehu", "l 7.5 1.6 7.5 22.6 3.1 l 7.5 9.4 16 2.4 2.9 l 7.5 16 18 7.6 2.9",
      ".##..##..|.##.##.##|.####.##.|.###.##..|.##.##...|.####....|.###.....|.##......|.##......" },
    { "Raidho", "l 6.5 1.8 6.5 22.6 3.1 l 6.5 2 16.5 7.4 2.9 l 16.5 7.4 7.5 12.8 2.9 l 8 12.8 17.6 22.6 2.9",
      ".#####...|.######..|.##..##..|.##.###..|.#####...|.####....|.##.##...|.##..##..|.##...##." },
    { "Ingwaz", "L 5 1.2 18.6 12 2.9 L 18.6 12 5 22.8 2.9",
      ".##...##.|..##.##..|...###...|..##.##..|.##...##.|..##.##..|...###...|..##.##..|.##...##." },
    { "Dagaz", "L 3 2.6 3 21.4 3.1 l 3 3 21 21 2.8 l 21 3 3 21 2.8",
      "##.....##|###...###|####.####|##.###.##|##..#..##|##.###.##|####.####|###...###|##.....##" },
#include "symbols_more.h"
};
static u8 g_big[NSYM][BIG * BIG], g_small[NSYM][PIP * PIP];
static std::vector<std::pair<int, int>> g_pips[10];   // where the pack puts its pips on ace to ten, taken from the diamonds
static int g_cornerX = 38, g_cornerY = 8;

static bool inShape(char k, const std::vector<float>& a, float x, float y) {
    switch (k) {
    case 'd': return (x - a[0]) * (x - a[0]) + (y - a[1]) * (y - a[1]) <= a[2] * a[2];
    case 'e': { float u = (x - a[0]) / a[2], v = (y - a[1]) / a[3]; return u * u + v * v <= 1; }
    case 'o': return fabsf(sqrtf((x - a[0]) * (x - a[0]) + (y - a[1]) * (y - a[1])) - a[2]) <= a[3] / 2;
    case 'l': { float dx = a[2] - a[0], dy = a[3] - a[1], t = tclamp(((x - a[0]) * dx + (y - a[1]) * dy) / tmax(.001f, dx * dx + dy * dy), 0.f, 1.f), u = x - a[0] - t * dx, v = y - a[1] - t * dy; return u * u + v * v <= a[4] * a[4] / 4; }
    case 't': { bool in = false; int n = (int)a[0]; for (int i = 0, j = n - 1; i < n; j = i++) { float xi = a[1 + i * 2], yi = a[2 + i * 2], xj = a[1 + j * 2], yj = a[2 + j * 2]; if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in; } return in; }
    case 'z': { int n = (int)a[0]; for (int i = 0; i + 1 < n; i++) { std::vector<float> b = { a[2 + i * 2], a[3 + i * 2], a[4 + i * 2], a[5 + i * 2], a[1] }; if (inShape('l', b, x, y)) return true; } return false; }
    case 'a': { float dx = x - a[0], dy = y - a[1]; if (fabsf(sqrtf(dx * dx + dy * dy) - a[2]) > a[5] / 2) return false; float g = atan2f(dy, dx) * 57.29578f; while (g < a[3]) g += 360; return g <= a[4]; }
    case 'r': { float c = cosf(a[4] / 57.29578f), s = sinf(a[4] / 57.29578f), u = (x - a[0]) * c + (y - a[1]) * s, v = (y - a[1]) * c - (x - a[0]) * s, f = sqrtf(u * u / (a[2] * a[2]) + v * v / (a[3] * a[3])), gu = u / (a[2] * a[2]), gv = v / (a[3] * a[3]); return f > .01f && fabsf(f - 1) * f / sqrtf(gu * gu + gv * gv) <= a[5] / 2; }
    case 's': { int n = (int)a[2]; std::vector<float> b(1, (float)(n * 2)); for (int i = 0; i < n * 2; i++) { float r = i & 1 ? a[4] : a[3], g = (a[5] - 90 + i * 180.f / n) / 57.29578f; b.push_back(a[0] + r * cosf(g)); b.push_back(a[1] + r * sinf(g)); } return inShape('t', b, x, y); }
    }
    return false;
}
struct Shape { char k; bool cut, two; std::vector<float> a; };
static bool parseShapes(const char* p, std::vector<Shape>& out) {
    while (*p) {
        while (*p == ' ') p++; if (!*p) break; Shape q; q.cut = *p == '-'; if (q.cut) p++; char c = *p++; q.two = c < 'a'; q.k = q.two ? (char)(c + 32) : c; if (!strchr("deoltzars", q.k)) return false; int need = q.k == 'd' ? 3 : q.k == 'e' || q.k == 'o' ? 4 : q.k == 'l' ? 5 : q.k == 't' || q.k == 'z' ? 1 : 6;
        for (int i = 0; i < need; i++) { char* e; q.a.push_back(strtof(p, &e)); if (e == p) return false; p = e; if (!i && q.k == 't') need = 1 + 2 * (int)q.a[0]; if (!i && q.k == 'z') need = 2 + 2 * (int)q.a[0]; }
        out.push_back(q);
    }
    return true;
}
// size pixels square, scale k. Pips get lines at least a pixel wide and lose cuts too fine to see
static void rasterShapes(const std::vector<Shape>& list, int size, float k, u8* out) {
    const int Q = 4, F = size * Q; std::vector<u8> fine(F * F, 0); float mid = (size - 1) / 2.f;
    for (const Shape& q : list) {
        std::vector<float> a = q.a; if (k < 1) {
            int w = q.k == 'o' ? 3 : q.k == 'l' ? 4 : q.k == 'z' ? 1 : q.k == 'a' || q.k == 'r' ? 5 : q.k == 'd' ? 2 : -1;
            if (w >= 0) { bool disc = q.k == 'd'; if (q.cut && a[w] < (disc ? 1.35f : 1.6f)) continue; a[w] = tmax(a[w], (disc ? .7f : q.cut ? 1.f : 1.15f) / k); }
        }
        for (int j = 0; j < F; j++) for (int i = 0; i < F; i++) { float x = ((i + .5f) / Q - .5f - mid) / k + 12, y = ((j + .5f) / Q - .5f - mid) / k + 12; if (inShape(q.k, a, x, y) || (q.two && inShape(q.k, a, 24 - x, y))) fine[j * F + i] = !q.cut; }
    }
    for (int j = 0; j < size; j++) for (int i = 0; i < size; i++) { int n = 0; for (int v = 0; v < Q; v++) for (int u = 0; u < Q; u++) n += fine[(j * Q + v) * F + i * Q + u]; out[j * size + i] = n * 2 >= Q * Q; }
}
static bool initSymbols() {
    bool ok = true; int fill[NCAT] = {}, next = 32; for (int s = 0; s < 32; s++) g_tab[FIRSTCAT[s]][fill[FIRSTCAT[s]]++] = s; for (int c = 0; c < NCAT; c++) while (fill[c] < PERCAT) g_tab[c][fill[c]++] = next++; ok = next == NSYM;
    for (int s = 0; s < NSYM; s++) {
        std::vector<Shape> list; if (!SYMS[s].name || !parseShapes(SYMS[s].big, list)) { LOG("bad shapes in suit %d", s); return false; } rasterShapes(list, BIG, 1, g_big[s]);
        const char* m = SYMS[s].small_; if (!*m) rasterShapes(list, PIP, .36f, g_small[s]); else if (strlen(m) != PIP * 10 - 1) { LOG("bad pip in %s", SYMS[s].name); ok = false; } else for (int i = 0; i < PIP * PIP; i++) g_small[s][i] = m[i / PIP * 10 + i % PIP] == '#';
    }
    for (int r = 0; r < 10; r++) {
        std::vector<u8> seen(CW * CH, 0); auto ink = [&](int x, int y) { return g_sheet[0][(3 * CH + y) * SHW + r * CW + x] == g_ink[0][3]; }; g_pips[r].clear();
        for (int y = 3; y < CH - 3; y++) for (int x = 3; x < CW - 3; x++) {
            if (seen[y * CW + x] || !ink(x, y) || (y < 17 && x < 32)) continue; int x0 = x, x1 = x, y0 = y, y1 = y; std::vector<int> st(1, y * CW + x); seen[y * CW + x] = 1;
            while (!st.empty()) { int q = st.back(); st.pop_back(); int qx = q % CW, qy = q / CW; x0 = tmin(x0, qx); x1 = tmax(x1, qx); y0 = tmin(y0, qy); y1 = tmax(y1, qy); for (int d = 0; d < 9; d++) { int nx = qx + d % 3 - 1, ny = qy + d / 3 - 1; if (nx < 3 || ny < 3 || nx >= CW - 3 || ny >= CH - 3 || seen[ny * CW + nx] || !ink(nx, ny)) continue; seen[ny * CW + nx] = 1; st.push_back(ny * CW + nx); } }
            int cx = (x0 + x1 + 1) / 2, cy = (y0 + y1 + 1) / 2; if (cy < 17) { g_cornerX = cx; g_cornerY = cy; } else g_pips[r].push_back({ cx, cy });
        }
        ok = ok && (int)g_pips[r].size() == r + 1;
    }
    return ok;
}
static void drawBig(int x, int y, int s, u32 c) { for (int i = 0; i < BIG * BIG; i++) if (g_big[s][i]) put(x + i % BIG, y + i / BIG, c); }
static void drawSmall(int x, int y, int s, u32 c) { for (int i = 0; i < PIP * PIP; i++) if (g_small[s][i]) put(x + i % PIP, y + i / PIP, c); }
// a whole card in a candidate suit: the pack's diamond card with its pips swapped
static void drawSymCard(int x, int y, int s, int rank, u32 ink) {
    const u32* src = &g_sheet[g_theme][3 * CH * SHW + rank * CW];
    for (int j = 0; j < CH; j++) for (int i = 0; i < CW; i++) { u32 c = src[j * SHW + i]; if (c == g_ink[g_theme][3] && i >= 2 && j >= 2 && i < CW - 2 && j < CH - 2) c = (j < 17 ? i >= 32 : rank < 10) ? g_face[g_theme] : ink; put(x + i, y + j, c); }
    drawSmall(x + g_cornerX - 4, y + g_cornerY - 4, s, ink); if (rank > 9) return;
    for (auto& p : g_pips[rank]) if (!rank) drawBig(x + p.first - 12, y + p.second - 12, s, ink); else drawSmall(x + p.first - 4, y + p.second - 4, s, ink);
}
