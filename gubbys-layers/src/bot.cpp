// bot.cpp - plays the whole game by the real rules and prints when things happen. Not part of the game; build.bat runs it when there is a bot.req.
// "plan 60" hangs planets as soon as the orders are served, whatever the bites, and prints how many bites there were.
// "80": the good player for 80 hours. "foe 80": all the bad ones (foe.h). "endless 120": the good one, and on into the ball after the ending.
#include "sim.h"
#include "foe.h"
#include <time.h>
void logf_(const char*, ...) {}
void fatal(const char* f, ...) { puts(f); exit(1); }

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "foe")) return foeAll(argc > 2 ? atof(argv[2]) : 80, argc > 3 ? argv[3] : "");
    const bool plan = argc > 1 && !strcmp(argv[1], "plan"), endless = argc > 1 && !strcmp(argv[1], "endless"); const double hours = endless || plan ? (argc > 2 ? atof(argv[2]) : 120) : argc > 1 ? atof(argv[1]) : 80; const clock_t c0 = clock(); int starSeen = 0, quarter = 0;
    Sim s; double t = 0; int tierSeen = 0, layerSeen = 0, brokeSeen = 0, wishSeen = 0, eats = 0, lastEat = 0; double lastNews = 0, worst = 0, worstAt = 0, organT = 0, nextSteer = 0, dishT = 0; u32 autoSeen = 0; bool firstFire = false; u32 rng = 7; int fails = 0; double nextTry[ORGANS] = {};
    auto say = [&](const char* f, ...) { char b[600]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); const double gap = t - lastNews; if (gap > worst) { worst = gap; worstAt = t; } lastNews = t; printf("%-9s %s\n", fmtT(t).c_str(), b); };
    while (t < hours * 3600 && (!s.ended || endless)) {
        const double dt = t < 1800 ? 0.1 : 0.25; const int before = s.planets; s.step(dt); t += dt; const int n = (int)s.w.size(); const double hands = t < 7200 ? 6 : 1.5;    // tufts a second: keen at first, then only now and then
        if (s.planets != before && s.squashes < 4) say("inside the ball, planet %d hangs itself", s.planets);
        if (t >= nextSteer) { nextSteer = t + 5; steer(s, 0, true, true, true, -1); }
        for (int i = 0; i < n; i++) {
            World& q = s.w[i]; Rates r; s.rates(i, r); if (i == 0 && !(q.organ == 0 && q.dug > 1.2)) s.earn(q, s.tuft(q, r) + lg(hands * dt));
            for (int k = TIERS - 1; k >= 0; k--) s.buyTier(i, k, true, r); for (int l = 0; l < LAYERS; l++) s.buyCol(i, l, true); s.buyBrick(i, true); for (int k = 0; k < TREES; k++) if (s.buyTree(i, k)) { if (s.planets == 1 && s.totEats == 0) say("shards: %s", TREE[k].name); }
            if (i == 0 && s.planets == 1 && !s.totEats) { while (tierSeen < TIERS && q.b[tierSeen]) say("first %s", T_NAME[tierSeen++]); if (q.broke > brokeSeen) { brokeSeen = q.broke; say("crust %d broken, %s hands", brokeSeen, cnt(q.hands()).c_str()); } if (q.layer > layerSeen) { layerSeen = q.layer; say("cleared layer %d, dug %s, %d fires, pots %s", layerSeen, fmt(q.dug).c_str(), q.fires, fmt(q.pots).c_str()); } }
            const Lg g = s.fireGain(i, r); const bool batch = s.cooking(i) && s.wish().type == 1 && s.wishPart(i) < 1; if (!s.automat(4) && s.canFire(i, r) && q.tFire > (batch ? 5 : 20)) { const Lg rt = g - lg(q.tFire + 20); const bool peak = rt < q.pkF - 0.02 && q.pkF != 0; if (rt > q.pkF || q.pkF == 0) q.pkF = rt; if ((batch || g > q.pots + 0.1 || (peak && g > q.pots - 0.6)) && s.fire(i, r)) { if (!firstFire) { firstFire = true; say("first fire: %s pots", fmt(q.bakeP).c_str()); } continue; } }
            if (s.canEat(i) && !s.waits(i) && (s.wishDone(i) || q.organ >= 0 || s.totEats < 1 || s.wantEat(i, r))) { const int o = q.organ, w0 = s.wishNo; const double tk = q.tEat; const Lg b = s.mealGain(i, r); const std::string lv = cnt(q.cl[0]) + "/" + cnt(q.cl[2]) + "/" + cnt(q.cl[3]) + "/" + cnt(q.cl[5]), hd = cnt(q.hands()), dg = fmt(q.dug); s.eat(i, r); eats++; if (o >= 0) say("organ done: %s, took %s", O_NAME[o], fmtT(tk).c_str()); else if (s.wishNo > w0 && (s.planets < 3 || s.dishes == s.dishNeed()) && !s.ended) say("order %d (kind %d), %d of %d, on %s: %s bites, took %s, %s hands, dug %s, levels %s, %s in all", s.wishNo, (w0 % 5), s.dishes, s.dishNeed(), K_NAME[q.kind], fmt(b).c_str(), fmtT(tk).c_str(), hd.c_str(), dg.c_str(), lv.c_str(), fmt(s.bitTot).c_str()); else if (eats <= 6) say("meal %d on %s: %s bites, took %s, %s in all", eats, K_NAME[q.kind], fmt(b).c_str(), fmtT(tk).c_str(), fmt(s.bitTot).c_str()); else if (t - lastEat > 3600 * 2 && !s.ended) { lastEat = (int)t; printf("          at %s: %s bites, %d of %d orders, %s shards, %s bricks\n", fmtT(t).c_str(), fmt(s.bitTot).c_str(), s.dishes, s.dishNeed(), fmt(s.w[0].shards).c_str(), cnt(s.w[0].brick).c_str()); } }
        }
        if (s.wishNo != wishSeen) { wishSeen = s.wishNo; lastNews = tmax(lastNews, t); dishT = t; }
        for (int a = 0; a < AUTOS; a++) if (s.buyAuto(a)) { autoSeen |= 1u << a; say("bites: %s", AUTO[a].name); } if (autoSeen > 0xf || s.planets > 1) for (int i = REPS - 1; i >= 0; i--) s.buyRep(i, true);
        if (s.stars() > starSeen) { starSeen = s.stars(); lastNews = tmax(lastNews, t); }
        if (s.marks() != quarter) { quarter = s.marks(); if (quarter && !s.ended) say("mark %d of 3 on the way", quarter); }
        World& q = s.w[0]; if (q.organ < 0 && q.tEat < 2 && s.totEats > 3) for (int o = 0; o < ORGANS; o++) if (!s.org(o) && s.organOpen(o) && t > nextTry[o] && s.bitEver > lg(O_OPEN[o] * 1.5)) { s.startOrgan(0, o); organT = t; break; }
        if (q.organ >= 0 && t - organT > 2400) { fails++; nextTry[q.organ] = t + 5400; say("gave up on %s at %s", O_NAME[q.organ], fmt(q.dug).c_str()); s.quitOrgan(0); }
        static int hr = 0; if (plan) { if ((int)(s.tOrbit / 3600) != hr) { hr = (int)(s.tOrbit / 3600); printf("          %4.1fh on %d planets: %s bites, %d orders, %d stars\n", hr * 1.0,s.planets, fmt(s.bitTot).c_str(), s.dishes, s.stars()); } if (s.dishes >= s.dishNeed()) { say("planet %d would cost %s bites", s.planets + 1, fmt(s.bitTot).c_str()); s.bitTot = tmax(s.bitTot, lg(ORBIT[s.planets - 1])); hr = 0; } }
        if (s.canOrbit()) {
            const int p = s.planets; const double to = s.tOrbit; if (!s.ended) { printf("          best digs:"); for (const World& z : s.w) printf(" %s", fmt(z.best).c_str()); printf(", stars"); for (int x : s.star) printf(" %d", x); printf(", shards %s, bricks %s\n", fmt(s.w[0].shards).c_str(), cnt(s.w[0].brick).c_str()); }
            const Lg b = s.bitTot, dug = s.homeDug(); s.orbit(); if (p < KINDS) { if (s.squashes < 4) say("---- planet %d: %s, after %s", s.planets, K_NAME[p], fmtT(to).c_str()); } else if (s.squashes < 25 || s.squashes % 100 == 0) say("THE BIG SQUASH number %d after %s. Home dug %s, bites %s, dough now %s", s.squashes, fmtT(to).c_str(), fmt(dug).c_str(), fmt(b).c_str(), fmt(s.dough).c_str());
        }
        if (!soundWorld(s)) { puts("BROKEN NUMBERS"); return 1; }
        // saving and loading must not change anything
        if (rnd32(rng) % 200000 == 0) { FILE* f = fopen("obj/bot.sav", "w"); s.write(f); fclose(f); Sim z; size_t at = 0; char b[4096]; f = fopen("obj/bot.sav", "r"); while (fgets(b, sizeof b, f)) z.readLine(b, at); fclose(f); const World &A = z.w.back(), &B = s.w.back(); if (z.w.size() != s.w.size() || z.w[0].clay != s.w[0].clay || z.bites != s.bites || z.dough != s.dough || z.squashes != s.squashes || z.wishNo != s.wishNo || z.wishP != s.wishP || z.topH != s.topH || z.sun != s.sun || A.cl[3] != B.cl[3] || z.w[0].b[7] != s.w[0].b[7] || A.brick != B.brick || A.crust != B.crust || A.broke != B.broke || A.wt[3] != B.wt[3] || A.bakeT != B.bakeT || A.bakeP != B.bakeP || A.made[5] != B.made[5]) { puts("SAVE BROKEN"); return 1; } }
    }
    World& q = s.w[0]; printf("end: %s, planets %d, bites %s, home dug %s layer %d pots %s, organs %x, %d meals, %d orders, %d fires, %d stars, %d organ runs given up, %d ms\nlongest time without anything new: %s, at %s\n", s.ended ? "finished" : "NOT finished", s.planets, fmt(s.bitTot).c_str(), fmt(q.best).c_str(), q.layer, fmt(q.pots).c_str(), s.organs, eats, s.wishNo, s.totFires, s.stars(), fails, (int)((clock() - c0) * 1000.0 / CLOCKS_PER_SEC), fmtT(worst).c_str(), fmtT(worstAt).c_str()); return 0;
}
