// recipe.h - what a city is made from. The numbers below are the ones the city creator turns; as they stand here they give the standard
// city. layout() turns them into the measures everything else is built on: how many blocks there are, and which streets have roads above.
#pragma once
#include "base.h"

struct Recipe {
    int w = 25, l = 40;                  // downtown, in blocks
    int deep[4] = { 14, 14, 14, 14 };    // the zones west, east, north and south of it. 0: there is none
    int kind[4] = { 1, 2, 3, 4 };        // what each of them is: 1 homes, 2 works, 3 shops, 4 offices
    int ultra = 3;
    int mega[5] = { 5, 3, 3, 3, 3 }, huge[5] = { 8, 5, 5, 5, 5 }, wide[5] = { 2, 5, 5, 5, 5 }, large[5] = { 0, 8, 8, 8, 8 }; // downtown, then the four sides
    int fUltra = 1310, fMega = 500, fHuge = 190, fLarge = 74; // floors of the tallest of each
    int tall[5] = { 100, 100, 100, 100, 100 }; // all the others, in percent
    int poor = 3, rich = 3, parks = 100, cars = 100, people = 100, skyport = 1;
};

// every number has a name for the save file and the creator, the least and the most it can be, and how far one press goes
enum RecipeKey { RK_W, RK_L, RK_DEEP, RK_KIND = RK_DEEP + 4, RK_ULTRA = RK_KIND + 4, RK_MEGA, RK_HUGE = RK_MEGA + 5, RK_WIDE = RK_HUGE + 5, RK_LARGE = RK_WIDE + 5, RK_FULTRA = RK_LARGE + 5, RK_FMEGA, RK_FHUGE, RK_FLARGE, RK_TALL, RK_POOR = RK_TALL + 5, RK_RICH, RK_PARKS, RK_CARS, RK_PEOPLE, RK_SKYPORT, RECIPE_KEYS };
static_assert(sizeof(Recipe) == RECIPE_KEYS * sizeof(int), "the recipe and its keys must match");
struct RecipeRange { int lo, hi, step; };
static RecipeRange usual(int k) { // what SURPRISE ME stays within
    if (k == RK_W) return { 9, 41, 1 };
    if (k == RK_L) return { 12, 64, 1 };
    if (k < RK_KIND) return { 0, 20, 1 };
    if (k < RK_ULTRA) return { 1, 4, 1 };
    if (k == RK_ULTRA) return { 0, 9, 1 };
    if (k < RK_HUGE) return { 0, 20, 1 };
    if (k < RK_WIDE) return { 0, 40, 1 };
    if (k < RK_LARGE) return { 0, 12, 1 };
    if (k < RK_FULTRA) return { 0, 60, 1 };
    if (k == RK_FULTRA) return { 400, 2000, 10 };
    if (k == RK_FMEGA) return { 200, 1000, 10 };
    if (k == RK_FHUGE) return { 95, 570, 5 };
    if (k == RK_FLARGE) return { 30, 222, 2 };
    if (k < RK_POOR) return { 30, 300, 10 };
    if (k < RK_PARKS) return { 0, 3, 1 };
    if (k == RK_PARKS) return { 0, 600, 50 };
    if (k < RK_SKYPORT) return { 0, 200, 10 };
    return { 0, 1, 1 };
}
static RecipeRange rangeOf(int k) { // what the creator takes: nothing in the engine has a fixed size any more, this is only where a computer gives in
    RecipeRange q = usual(k);
    if (k == RK_W || k == RK_L) q.hi = 160;
    else if (k < RK_KIND) q.hi = 48;
    else if (k < RK_ULTRA) return q;
    else if (k == RK_ULTRA) q.hi = 64;
    else if (k < RK_HUGE) q.hi = 200;
    else if (k < RK_WIDE) q.hi = 800;
    else if (k < RK_LARGE) q.hi = 100;
    else if (k < RK_FULTRA) q.hi = 1000;
    else if (k == RK_FULTRA) q.hi = 10000;
    else if (k == RK_FMEGA) q.hi = 5000;
    else if (k == RK_FHUGE) q.hi = 3000;
    else if (k == RK_FLARGE) q.hi = 1000;
    else if (k < RK_POOR) q.hi = 1000;
    else if (k < RK_PARKS) return q;
    else if (k == RK_PARKS) q.hi = 2000;
    else if (k < RK_SKYPORT) q.hi = 500;
    return q;
}
static int& dial(Recipe& r, int k) { return ((int*)&r)[k]; }
static bool alike(const Recipe& a, const Recipe& b) { return !memcmp(&a, &b, sizeof a); }
static void tidy(Recipe& r) { for (int k = 0; k < RECIPE_KEYS; k++) { const RecipeRange q = rangeOf(k); dial(r, k) = tmax(q.lo, tmin(q.hi, dial(r, k))); } for (int& d : r.deep) if (d && d < 4) d = d < 2 ? 0 : 4; }

static Recipe anything(u32 s) { // some city nobody asked for. Numbers near the standard come up more often than the very ends
    Recipe r; auto rn = [&] { s = s * 1664525u + 1013904223u; const u32 x = (s ^ s >> 15) * 2246822519u; return (float)((x ^ x >> 13) >> 8) / 16777216.f; };
    for (int k = 0; k < RECIPE_KEYS; k++) { const RecipeRange q = usual(k); int& v = dial(r, k); if (q.hi - q.lo < 5) { v = q.lo + (int)(rn() * (q.hi - q.lo + .999f)); continue; } const float a = rn(), b = rn(), to = a < .5f ? (float)q.lo : (float)q.hi; v = (int)(v + (to - v) * b * b); v = q.lo + (v - q.lo) / q.step * q.step; }
    if (rn() < .7f) r.skyport = 1; r.ultra = tmax(1, r.ultra); for (int& d : r.deep) if (rn() < .15f) d = 0; tidy(r); return r;
}

template <class T> struct Field { // one of something for every block, however many blocks there are. [j][i], and all of them in a row for a loop
    std::vector<T> a; int w = 1;
    void make(int gx, int gz, const T& v = T()) { w = gx; a.clear(); a.resize((size_t)gx * gz, v); }
    T* operator[](int j) { return a.data() + (size_t)j * w; } const T* operator[](int j) const { return a.data() + (size_t)j * w; }
    typename std::vector<T>::iterator begin() { return a.begin(); } typename std::vector<T>::iterator end() { return a.end(); }
    typename std::vector<T>::const_iterator begin() const { return a.begin(); } typename std::vector<T>::const_iterator end() const { return a.end(); }
};

static const int CELL = 96, NONE = -1000;                                            // a street that is not there
static int GX = 53, GZ = 68, I0 = 14, J0 = 14, DGX = 25, DGZ = 40;                  // all of it; where downtown begins; how large it is
static int HC = 26, IW = 22, IE = 30, JX = 38, JN = 7, JS = 61, RT = 33, RAILS = 8; // the column of the interstate, the streets with roads above them, how many stations there are
static float CITY_X = 5088, CITY_Z = 6528, HWY_X = 2544, HALL_Z0 = 2974, HALL_Z1 = 3458, AIR_X = 5388, AIR_Z0 = 1898, AIR_Z1 = 5398;
static const float HWY_W = 27, DECK = 8, DECK2 = 17, AIR_W = 1260;
static bool TRIO = true;                                                             // room for all three of the famous ones where they belong, and for what hangs between them
static float SKY_H = 5600, TOP_H = 5300;                                             // how far up the shade under the open sky is known (see City::levelY); how high the tallest thing is, at least 5300

static bool trioFits(const Recipe& r) { return r.w >= 21 && r.l >= 34 && r.ultra >= 3; }
static void layout(const Recipe& r) {
    I0 = r.deep[0]; J0 = r.deep[2]; DGX = r.w; DGZ = r.l; GX = I0 + DGX + r.deep[1]; GZ = J0 + DGZ + r.deep[3];
    HC = I0 + DGX / 2; IW = HC - 4; IE = HC + 4; JX = J0 + DGZ * 3 / 5; RT = JX - 5;
    JN = r.deep[2] ? J0 - r.deep[2] / 2 : NONE; JS = r.deep[3] ? J0 + DGZ + r.deep[3] / 2 : NONE;
    RAILS = 0; for (int i = 4; i < GX - 4; i += 6) RAILS++; if (RAILS < 3) RAILS = 0;
    CITY_X = (float)GX * CELL; CITY_Z = (float)GZ * CELL; HWY_X = (HC + .5f) * CELL;
    HALL_Z0 = r.ultra ? (JX - 7) * CELL - 2.f : -1e6f; HALL_Z1 = r.ultra ? HALL_Z0 + 484 : -1e6f + 1;
    AIR_X = CITY_X + 300; AIR_Z0 = JX * CELL - 1750.f; AIR_Z1 = JX * CELL + 1750.f; TRIO = trioFits(r);
}

// Downtown without an end: it is made in tiles of so many blocks, and so many of them each way stand at a time. The rest is made as one gets there
static const int TILE = 14, SPAN = 7;
static bool g_endless = false; static int WTI = 0, WTJ = 0; // is it on, and which tile the corner of what stands now is (main thread only, for the names of the streets)
static int fdiv(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
static void layoutEndless() {
    I0 = J0 = 0; GX = GZ = DGX = DGZ = TILE * SPAN; HC = IW = IE = JX = JN = JS = RT = NONE; RAILS = 0; CITY_X = CITY_Z = (float)GX * CELL; TRIO = false;
    HWY_X = -1e6f; HALL_Z0 = -1e6f; HALL_Z1 = -1e6f + 1; AIR_X = -1e6f; AIR_Z0 = AIR_Z1 = -1e6f;
}
