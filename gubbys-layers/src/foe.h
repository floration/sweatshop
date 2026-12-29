// foe.h - players who are out to break the game: they skip whole systems, spam buttons, never touch the mouse or only look in once a day.
// Every row is one stubborn habit; everything else is played like the good bot. Run with "foe 80" in bot.req, or "foe 80 tick" for only the rows with that word. Used by bot.cpp only.
#pragma once
#include "sim.h"
struct Foe { const char* name; double hands = 6, handsLate = 1.5; int heat = -1; bool shelf = true, layers = true, reps = true, organs = true, tree = true, autos = true; double fireGap = 20; bool spamFire = false, neverFire = false, eatNow = false; double away = 0, patient = 0; double dt = 0; int order = 0; int split = 0; bool wishes = true, sun = true, hold = true; };
struct FoeRes { double layer1 = 0, fire1 = 0, eat1 = 0, p[8] = {}, end = 0; int fires = 0, eats = 0, organs = 0, dishes = 0; double lastNew = 0, gap = 0, gapAt = 0; bool bad = false; };
static bool soundWorld(const Sim& s) { for (const World& q : s.w) { if (q.clay != q.clay || q.dug != q.dug || q.pots != q.pots || q.crust != q.crust || q.clay > q.dug + 1e-6) return false; for (int i = 0; i < TIERS; i++) if (q.n[i] != q.n[i] || q.b[i] != q.b[i]) return false; for (int i = 0; i < LAYERS; i++) if (q.col[i] != q.col[i] || q.cl[i] != q.cl[i] || q.cl[i] < 0) return false; } return s.bites == s.bites && s.dough == s.dough; }

// the choices on the pages. split: 0 the hands go where they do most good right now, 1 the Layers page is only opened for the very first crusts, 2 all on the crust, 3 the same everywhere, 4 set once and forgotten
static void steer(Sim& s, int split, bool wishes, bool shelf, bool sun, int heat) {
    if (wishes && s.plain) s.otherWish(); const Wish o = s.wish(); const bool ask = wishes && s.wishing();
    if (sun && s.planets > 1) { static const int BEST[4][3] = { { 3, 1, 0 }, { 2, 4, 0 }, { 4, 3, 0 }, { 5, 0, 1 } }; bool set = false; for (int k : BEST[ask ? o.type : 3]) for (int i = 0; i < (int)s.w.size() && !set; i++) if (s.w[i].kind == k) { s.sun = i; set = true; } }
    for (int i = 0; i < (int)s.w.size(); i++) {
        World& q = s.w[i]; const bool cook = ask && i == s.sun, open = cook && s.wishPart(i) < 1; int t[LAYERS + 1] = {}; const bool all = q.broke >= LAYERS;
        if (split == 1) t[0] = s.totEats == 0 ? 1 : 0; else if (split == 2) t[0] = 3; else if (split == 3) for (int& x : t) x = 1; else if (split == 4) { t[0] = 3; t[3] = t[4] = 1; }
        else { t[0] = 3; if (q.broke >= 2) t[2] = 1; if (q.broke >= 3) t[3] = 2; if (q.broke >= 4) t[4] = 3; if (all) t[6] = 1; if (open && o.type == 0) { if (all) for (int& x : t) x = 0; if (s.wishPart(i, 0) < 1) t[o.a + 1] = 3; if (s.wishPart(i, 1) < 1) t[o.b + 1] = 3; } }
        for (int k = 0; k <= LAYERS; k++) q.wt[k] = t[k]; q.heat = heat >= 0 ? heat : open && o.type == 1 ? o.a : q.allTree() ? 0 : 1;
        if (shelf) { q.mine = false; s.bestShelf(q); if (cook && o.type == 2 && q.glaze(o.a) && q.glaze(o.b) && !s.sideBySide(q, o.a, o.b)) { s.place(i, 0, o.a); s.place(i, 1, o.b); } } else for (int& x : q.shelf) x = -1;
    }
}
static FoeRes foePlay(const Foe& f, double hours) {
    Sim s; s.hold = f.hold; FoeRes o; int starSeen = 0, quarter = 0; double t = 0, organT = 0, nextTry[ORGANS] = {}, nextLook = 0, nextSteer = 0; auto nw = [&]() { if (t - o.lastNew > o.gap) { o.gap = t - o.lastNew; o.gapAt = t; } o.lastNew = t; };
    while (t < hours * 3600 && !s.ended) {
        const double dt = f.dt ? f.dt : t < 1800 ? 0.1 : 0.25; s.step(dt); t += dt; bool here = true; if (f.away && t > 7200) { if (t > nextLook + 120) nextLook = t + f.away; here = t >= nextLook; }          // two minutes of play, then gone again
        if (!soundWorld(s)) { o.bad = true; break; } if (!o.eat1 && s.totEats) { o.eat1 = t; nw(); } if (!o.layer1 && s.w[0].layer) { o.layer1 = t; nw(); } if (s.stars() > starSeen) { starSeen = s.stars(); nw(); } if (s.wishNo > o.dishes) { o.dishes = s.wishNo; nw(); } if (s.marks() != quarter) { quarter = s.marks(); if (quarter) nw(); } if (!here) continue; double hands = t < 7200 ? f.hands : f.handsLate;
        if (t >= nextSteer) { nextSteer = t + 5; steer(s, f.split, f.wishes, f.shelf, f.sun, f.heat); }
        for (int i = 0; i < (int)s.w.size(); i++) {
            World& q = s.w[i]; Rates r; s.rates(i, r); if (hands == 0 && q.dug < 1.5 && !s.totFires && !s.totEats) hands = 2; if (i == 0 && hands > 0 && !(q.organ == 0 && q.dug > 1.2)) s.earn(q, s.tuft(q, r) + lg(hands * dt)); for (int k = TIERS - 1; k >= 0; k--) s.buyTier(i, k, true, r); if (f.layers) for (int l = 0; l < LAYERS; l++) s.buyCol(i, l, true); if (f.tree) { s.buyBrick(i, true); for (int k = 0; k < TREES; k++) s.buyTree(i, k); }
            const Lg g = s.fireGain(i, r); const bool batch = f.wishes && s.cooking(i) && s.wish().type == 1 && s.wishPart(i) < 1; bool go = false; if (s.canFire(i, r) && !f.neverFire) { if (f.spamFire || (batch && q.tFire > 5)) go = true; else if (!s.automat(4) && q.tFire > f.fireGap) { const Lg rt = g - lg(q.tFire + 20); const bool peak = rt < q.pkF - 0.02 && q.pkF != 0; if (rt > q.pkF || q.pkF == 0) q.pkF = rt; go = g > q.pots + 0.1 || (peak && g > q.pots - 0.6); } } if (go && s.fire(i, r)) { if (!o.fire1) { o.fire1 = t; nw(); } continue; }
            if (f.patient) { s.off |= 128; if (q.tEat < f.patient && q.organ < 0) continue; } if (f.wishes && !f.eatNow && s.waits(i)) continue; if (s.canEat(i) && (f.patient || f.eatNow || (f.wishes && s.wishDone(i)) || q.organ >= 0 || s.totEats < 1 || s.wantEat(i, r))) { const u32 was = s.organs; s.eat(i, r); if (s.organs != was) { nw(); o.organs++; } }
        }
        if (f.autos) for (int a = 0; a < AUTOS; a++) if (s.buyAuto(a)) nw(); if (f.reps && (s.autos > 0xf || s.planets > 1 || !f.autos)) for (int i = REPS - 1; i >= 0; i--) s.buyRep(i, true);
        World& q = s.w[0]; if (f.organs && q.organ < 0 && q.tEat < 2 && s.totEats > 3) for (int k = 0; k < ORGANS; k++) if (!s.org(k) && s.organOpen(k) && t > nextTry[k] && s.bitEver > lg(O_OPEN[k] * 1.5)) { s.startOrgan(0, k); organT = t; break; } if (q.organ >= 0 && t - organT > 2400) { nextTry[q.organ] = t + 5400; s.quitOrgan(0); }
        if (s.canOrbit()) { s.orbit(); nw(); if (s.ended) o.end = t; else o.p[s.planets - 1] = t; if (f.order == 1) for (int i = (int)s.w.size() - 1; i > 0; i--) s.swapOrbit(i - 1); }
    }
    nw(); o.fires = s.totFires; o.eats = s.totEats; o.dishes = s.wishNo; return o;
}
static int foeAll(double hours, const char* only) {
    std::vector<Foe> L; auto add = [&](const char* n) -> Foe& { Foe f; f.name = n; L.push_back(f); return L.back(); };
    add("the good bot"); add("never opens Layers").split = 1; add("all hands on crusts").split = 2; add("the same everywhere").split = 3; add("hands set once").split = 4; add("ignores his orders").wishes = false; L.back().hold = false; add("ignores them, waits").wishes = false; add("never moves the sun").sun = false; add("never waits for orders").hold = false;
    add("never scrapes").hands = 0; L.back().handsLate = 0; add("scrapes 15 a second").hands = 15; L.back().handsLate = 15; add("gentle heat only").heat = 0; add("roaring heat only").heat = 2; add("empty shelf").shelf = false; add("no layer upgrades").layers = false; add("no shard upgrades").tree = false; add("no belly/oven/teeth").reps = false; add("no organs").organs = false; add("no helpers").autos = false; add("never fires by hand").neverFire = true;
    add("fires at once, always").fireGap = 0.5; add("spams the fire button").spamFire = true; add("eats at once, always").eatNow = true; add("patient, 5 min a meal").patient = 300; add("patient, 1 h a meal").patient = 3600; add("looks in every hour").away = 3600; L.back().handsLate = 0; add("looks in every 8 h").away = 28800; L.back().handsLate = 0; add("newest planet first").order = 1; add("ticks of 0.05 s").dt = 0.05; add("ticks of 1 s").dt = 1; add("ticks of 4 s").dt = 4;
    printf("%-22s %8s %8s %8s %8s %8s %8s %8s %8s %8s  %6s %5s %5s org  longest gap\n", "habit", "layer 1", "fire", "meal", "planet2", "planet3", "planet4", "planet5", "planet6", "END", "fires", "meals", "order"); auto T = [](double x) { return x ? fmtT(x) : std::string("-"); };
    for (const Foe& f : L) { if (!strstr(f.name, only)) continue; const FoeRes o = foePlay(f, hours); printf("%-22s %8s %8s %8s %8s %8s %8s %8s %8s %8s  %6d %5d %5d %d    %s at %s%s\n", f.name, T(o.layer1).c_str(), T(o.fire1).c_str(), T(o.eat1).c_str(), T(o.p[1]).c_str(), T(o.p[2]).c_str(), T(o.p[3]).c_str(), T(o.p[4]).c_str(), T(o.p[5]).c_str(), T(o.end).c_str(), o.fires, o.eats, o.dishes, o.organs, fmtT(o.gap).c_str(), fmtT(o.gapAt).c_str(), o.bad ? "  BROKEN NUMBERS" : ""); fflush(stdout); }
    return 0;
}
