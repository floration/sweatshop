// simp_town.h - SimpCity 2027: its rules and its map. No window and no sound in here, so the self test can play whole years.
// The money comes from work, and from what is sold at home. It goes to twelve streamers, whose homes grow. The newspaper reports it.
#pragma once
#include "simp_words.h"

static const int SC_START = 2027, SC_WAGE = 160, SC_RENT = 280, SC_WEEK = 7;   // dollars, and the days between two rents

// ------------------------------------------------------------------ the map. Lots of 2 x 2 tiles, always four of them between the roads
// 0 to 9, x and y are the lots of the streamers. The other letters are explained in SC_QUERY
static const int SC_LOTS = 12, SC_MAP = 40, SC_EDGE = 3;
static const char* const SC_PLAN[SC_LOTS] = {
    "ii0hAhsh1hhp",
    "iihphAoshph2",
    "Pihhoossp3hh",
    "PiAsOOosAhhh",
    "4hsoOCoAsh5h",
    "hAosMpOOshhp",
    "hhsApSOosA6h",
    "7hAoscooAshh",
    "phsAooshhh8h",
    "hp9hsAsh@hhp",
    "hhhGhsAhhyhh",
    "tphhxhphhhhp",
};
static int scLotAt(int i) { return SC_EDGE + 1 + i / 2 * 5 + i % 2 * 2; }     // the first tile of a lot
static int scGirl(char c) { return c >= '0' && c <= '9' ? c - '0' : c == 'x' ? 10 : c == 'y' ? 11 : -1; }
static bool scInTown(int x, int y) { return x >= SC_EDGE && y >= SC_EDGE && x <= SC_EDGE + 30 && y <= SC_EDGE + 30; }
static bool scRoad(int x, int y) { return scInTown(x, y) && ((x - SC_EDGE) % 5 == 0 || (y - SC_EDGE) % 5 == 0); }
static char scTile(int x, int y, int* lx = nullptr, int* ly = nullptr) {       // what is there, and which lot it belongs to
    if (x < 0 || y < 0 || x >= SC_MAP || y >= SC_MAP) return '*';
    if (scRoad(x, y)) return '#';
    if (!scInTown(x, y)) return x > SC_EDGE + 31 ? '~' : '.';
    const int u = x - SC_EDGE - 1, v = y - SC_EDGE - 1, i = u / 5 * 2 + u % 5 / 2, j = v / 5 * 2 + v % 5 / 2;
    if (lx) *lx = i;
    if (ly) *ly = j;
    return SC_PLAN[j][i];
}

// ------------------------------------------------------------------ one copy of the newspaper
struct ScIssue { int day = 0, react = SR_NONE, story = 0, who = 0, amount = 0, thing = 0, politics = 0, pop = 0, weather = 0, poll = 0, ad = 0, paper = 0; };

// The n-th of k things in an order that looks random and has nothing twice before everything was there once
static int scTurn(int n, int k, int salt) {
    Rng g(n / k * 977 + salt); std::vector<int> v(k); for (int i = 0; i < k; i++) v[i] = i;
    for (int i = k - 1; i > 0; i--) std::swap(v[i], v[g.i(i + 1)]);
    return v[n % k];
}

struct ScTown {
    int day = 0, money = SC_START, given[SC_GIRLS] = {}, sold = 0, season = 1, all = 0, idle = 0, leads = 0, reacts = 0, left = 0;   // left: 1 the towers have taken off, 2 back tomorrow
    int today[SC_GIRLS] = {}, best = 0, grew = -1, thing = -1, lastReact = SR_NONE; bool first = false, was0 = false;               // only since this morning
    ScIssue paper;

    static int stageOf(int dollars) { int s = 0; while (s + 1 < SC_STAGES && dollars >= SC_STEP[s + 1]) s++; return s; }
    int stage(int who) const { return stageOf(given[who]); }
    int missing(int who) const { const int s = stage(who); return s + 1 < SC_STAGES ? SC_STEP[s + 1] - given[who] : 0; }   // for the next home
    bool ready() const { for (int g : given) if (stageOf(g) < SC_STAGES - 1) return false; return true; }                   // all twelve have their tower
    int homeless() const { int n = 0; for (int i = 0; i < SC_THINGS; i++) n += sold >> i & 1; return n; }                   // how much is gone at the player's own home
    bool has_(int i) const { return !(sold >> i & 1); }

    bool give(int who, int dollars) {                        // true: she has moved
        if (dollars <= 0 || dollars > money || left) return false;
        const int s = stage(who); first |= all == 0; money -= dollars; given[who] += dollars; today[who] += dollars; all += dollars;
        if (today[who] > today[best]) best = who;
        if (stage(who) == s) return false;
        if (grew < 0 || stage(who) >= stage(grew)) grew = who;
        return true;
    }
    void sell(int i) { if (!has_(i)) return; sold |= 1 << i; money += SC_STUFF[i].price; thing = i; }
    bool rentDay() const { return day % SC_WEEK == SC_WEEK - 1; }

    void sleep() {                                           // the day is over. What was it like?
        int sum = 0; for (int t : today) sum += t;
        idle = sum ? 0 : idle + 1;
        ScIssue p; p.day = ++day; p.who = best; p.amount = today[best]; p.thing = std::max(0, thing);
        // a big thing is always in the paper, a normal one not on two days in a row
        const bool rest = lastReact != SR_NONE;
        if (left == 1) p.react = SR_LEFT;
        else if (left == 2) { p.react = SR_BACK; p.who = day % SC_GIRLS; }
        else if (first) p.react = SR_FIRST;
        else if (grew >= 0 && stage(grew) == SC_STAGES - 1) { p.react = SR_TOWER; p.who = grew; }
        else if (rest) p.react = SR_NONE;
        else if (grew >= 0) { p.react = SR_HOME; p.who = grew; p.amount = stage(grew); }
        else if (thing >= 0) p.react = SR_SOLD;
        else if (today[best] >= 100) p.react = SR_BIG;
        else if (sum > 0 && sum <= 10) p.react = SR_SMALL;
        else if (money < 5 && sum) p.react = SR_BROKE;
        else if (idle >= 3) { p.react = SR_LAZY; p.amount = idle; }
        if (p.react) p.story = reacts++; else p.story = scTurn(leads++, SC_LEADS, 5);
        lastReact = p.react;
        p.politics = scTurn(day, SC_POLN, 11); p.pop = scTurn(day, SC_POPN, 13); p.weather = scTurn(day, sizeof SC_WEATHER / sizeof *SC_WEATHER, 17);
        p.poll = scTurn(day, sizeof SC_POLLS / sizeof *SC_POLLS, 19); p.ad = day * 2; p.paper = day % (int)(sizeof SC_PAPERS / sizeof *SC_PAPERS);
        paper = p;
        // the night: work has paid, the landlord has been there, and what flies comes down again
        money += SC_WAGE; if (day % SC_WEEK == 0) money = std::max(0, money - SC_RENT);
        if (left == 2) left = 0;
        if (left == 1) { left = 2; for (int& g : given) g = 0; sold = 0; season++; }
        std::fill_n(today, SC_GIRLS, 0); best = 0; grew = thing = -1; first = false;
    }

    // ---- between two visits
    std::vector<int> pack() const { std::vector<int> v = { day, money, sold, season, all, idle, leads, reacts, left, lastReact }; v.insert(v.end(), given, given + SC_GIRLS); return v; }
    bool unpack(const std::vector<int>& v) {
        if (v.size() < 10 + SC_GIRLS) return false;
        day = clampv(v[0], 0, 99999); money = clampv(v[1], 0, 99999999); sold = v[2] & ((1 << SC_THINGS) - 1); season = clampv(v[3], 1, 9999); all = std::max(0, v[4]); idle = std::max(0, v[5]); leads = std::max(0, v[6]); reacts = std::max(0, v[7]); left = clampv(v[8], 0, 2); lastReact = clampv(v[9], 0, SR_N - 1);
        for (int i = 0; i < SC_GIRLS; i++) given[i] = std::max(0, v[10 + i]);
        return true;
    }
};

static str scDate(int day, bool all = true) {                 // day 0 is January 1, 2027
    static const char* const M[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" }; static const int N[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int y = 2027, m = 0; for (;;) { const int n = N[m] + (m == 1 && y % 4 == 0); if (day < n) break; day -= n; if (++m == 12) { m = 0; y++; } }
    return str(M[m]) + " " + num(day + 1) + (all ? " " + num(y) : "");
}
static str scDollars(long long v) { str s = num(v); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ","); return "$" + s; }

struct ScText { str head, cap, body; int photo; };
static ScText scStory(const ScIssue& p, const str& player) {   // the story at the top, with the names in it
    const auto& R = scReact(p.react); const ScStory& s = p.react ? R[p.story % R.size()] : SC_LEAD[p.story % SC_LEADS];
    const str amount = p.react == SR_SOLD ? swapAll(SC_STUFF[p.thing].name, "your ", "a ") : p.react == SR_HOME ? SC_HOME[clampv(p.amount, 0, SC_STAGES - 1)] : scDollars(p.amount);
    auto fill = [&](str t, bool caps) { t = swapAll(t, "{N}", caps ? upper(player) : player); t = swapAll(t, "{S}", caps ? upper(SC_CAST[p.who].name) : SC_CAST[p.who].name); t = swapAll(t, "{A}", caps ? upper(amount) : amount); return swapAll(t, "{D}", num(p.amount)); };
    return { fill(s.head, true), fill(s.cap, false), fill(s.body, false), s.photo };
}
